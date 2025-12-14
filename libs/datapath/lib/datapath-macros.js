'use strict';

const reqack = require('reqack');
const range = require('lodash.range');
const forkCtrl = reqack.ctrl.fork;
const deconcat = reqack.macros.deconcat;
const argmaxTaps = [];
let bsCtrlCount = 0;

// Simulation-only random stall of the K8 half, K9 half and K1 output,
// enabled with +ARGMAX_STALL_SEED=<n>. Without the plusarg every go is 1.
const stallGen = () => `
`+'`ifdef VERILATE'+`
reg amx_stall_en = 1'b0;
reg [31:0] amx_lfsr = 32'h1;
integer amx_seed;
initial if ($value$plusargs("ARGMAX_STALL_SEED=%d", amx_seed)) begin
    amx_stall_en = 1'b1;
    amx_lfsr = amx_seed | 1;
end
always @(posedge clk) amx_lfsr <= {amx_lfsr[30:0], amx_lfsr[31] ^ amx_lfsr[21] ^ amx_lfsr[1] ^ amx_lfsr[0]};
wire amx_go_k8 = ~amx_stall_en | (amx_lfsr[3:2] != 2'd0);
wire amx_go_k9 = ~amx_stall_en | (amx_lfsr[9:8] != 2'd0);
wire amx_go_k1 = ~amx_stall_en | (amx_lfsr[15:14] != 2'd0);
`+'`else'+`
wire amx_go_k8 = 1'b1;
wire amx_go_k9 = 1'b1;
wire amx_go_k1 = 1'b1;
`+'`endif'+`
`;

module.exports = {
    funnel: {
        // ctrl: p => `funnel_ctrl unode${p.id} ();`,
        ctrl2data: p => [
            ['sel',  'nsel'  + p.id,  8],
            ['mode', 'nmode' + p.id, -8]
        ]
    },
    defunnel: {
        // ctrl: p => `defunnel_ctrl unode${p.id} ();`,
        ctrl2data: p => [
            ['enable',  'enable'  + p.id,  8],
            ['mode', 'mode' + p.id, -8]
        ]
    },
    // The bs input (36-bit |x|^2 in magsq mode) is also tapped, passively, for
    // the argmax node; taps are collected in creation order.
    bs: {
        ctrl: p => {
            const n = bsCtrlCount++;
            const go = (n % 2 === 0) ? 'amx_go_k8' : 'amx_go_k9';
            return `${n === 0 ? stallGen() : ''}// node:${p.id} bs
assign req${p.i[0]} = req${p.t[0]} & ${go};
assign ack${p.t[0]} = ack${p.i[0]} & ${go};
assign ack${p.t[1]} = 1'b1;
assign amx_bsv${p.id} = req${p.t[0]} & ack${p.t[0]};`;
        },
        ctrl2data: p => [['amx_bsv', 'amx_bsv' + p.id, 1]],
        data: p => {
            argmaxTaps.push({wire: p.t[0].wire, vld: 'amx_bsv' + p.id});
            const ports = p.t.map(b => [b.port, b.wire])
                .concat(p.i.map(b => [b.port, b.wire]))
                .concat([['clk', 'clk'], ['reset_n', 'reset_n']]);
            return `wire amx_bsv${p.id};
bs_dat_${p.t.length}_${p.i.length} unode${p.id} (
${ports.map(pair => `    .${pair[0]}(${pair[1]})`).join(',\n')}
);`;
        }
    },
    // Pass-through of the K1 row; replaced by (max, index) when flushed.
    argmux: {
        ctrl: p => `// node:${p.id} argmux
assign req${p.i[0]} = req${p.t[0]} & amx_go_k1;
assign ack${p.t[0]} = ack${p.i[0]} & amx_go_k1;
assign ack${p.t[1]} = 1'b1;
assign amx_xfer${p.id} = req${p.t[0]} & ack${p.t[0]};`,
        ctrl2data: p => [['xfer', 'amx_xfer' + p.id, 1]],
        data: p => {
            if (argmaxTaps.length !== 16) {
                throw new Error('argmux expects 16 bs taps, got ' + argmaxTaps.length);
            }
            // lane order: K8 (re) 0..7 then K9 (im) 0..7
            const order = [0, 2, 4, 6, 8, 10, 12, 14, 1, 3, 5, 7, 9, 11, 13, 15]
                .map(i => argmaxTaps[i].wire);
            const vld = order.map((_, i) => [0, 2, 4, 6, 8, 10, 12, 14, 1, 3, 5, 7, 9, 11, 13, 15][i])
                .map(i => argmaxTaps[i].vld);
            return `wire amx_xfer${p.id};
argmux_dat_${p.t.length}_${p.i.length} unode${p.id} (
    .t_0_dat(${p.t[0].wire}),
    .t_cfg_dat(${p.t[1].wire}),
    .i_0_dat(${p.i[0].wire}),
    .tap_dat({${order.slice().reverse().join(', ')}}),
    .tap_vld({${vld.slice().reverse().join(', ')}}),
    .xfer(amx_xfer${p.id}),
    .clk(clk),
    .reset_n(reset_n)
);`;
        }
    },
    round_sat: {
    },
    addsub: {
        ctrl: p => `// node:${p.id} addsub
assign ack${p.t[1]} = 1'b1;
reg req${p.i[0]}_r;
assign req${p.i[0]} = req${p.i[0]}_r;
assign n${p.id}_en = req${p.t[0]} & ack${p.t[0]}; //${p.t.valid} & ${p.t.ready};
assign ack${p.t[0]} = ~req${p.i[0]}_r | ack${p.i[0]};
always @(posedge clk or negedge reset_n) if (~reset_n) req${p.i[0]}_r <= 1'b0; else req${p.i[0]}_r <= ~ack${p.t[0]} | req${p.t[0]};`,
        data: p => {
            const width = p.t[0].width;
            const lhs = `${p.t[0].wire}[${width - 1}:${width / 2}]`;
            const rhs = `${p.t[0].wire}[${width / 2 - 1}:0]`;
            // should map to ALU54B primitive
            return `
// assign ${p.i[0].wire} = ${p.t[1].wire}[0] ? (${lhs} - ${rhs}) : (${lhs} + ${rhs});
wire n${p.id}_en;
alu54b_wrapper addsub${p.id} (
    .a(${lhs}),
    .b(${rhs}),
    .c(${p.i[0].wire}),
    .subadd(${p.t[1].wire}),
    .ce(n${p.id}_en),
    .clk(clk),
    .rst(~reset_n)
);
`;
            // return `assign ${p.i[0].wire} = (${lhs} - ${rhs});`;
        },
        ctrl2data: p => [
            ['ene',  'n' + p.id + '_en', 1]
        ]
    },
    muladdsub: {
        // cfg_valid / addsub_detect: when the ADDNSUB config (t[1]) changes,
        // clock the 3 DSP stages for a few cycles so the new mode reaches the
        // pipeline even without data beats.
        ctrl: p => `// node: ${p.id} muladdsub
reg[3:0] cfg_valid_${p.id};

always @(posedge clk) cfg_valid_${p.id} <= {cfg_valid_${p.id}[2:0],req${p.t[1]}};

assign ack${p.t[1]}=1'b1;

//stage 1
reg req${p.i[0]}_s1_r;
wire req${p.i[0]}_s1,ack${p.i[0]}_s1;

assign req${p.i[0]}_s1 = req${p.i[0]}_s1_r;
assign n${p.id}s1_en = req${p.t[0]} & ack${p.t[0]} | cfg_valid_${p.id}[3];
assign ack${p.t[0]} = ~req${p.i[0]}_s1_r | ack${p.i[0]}_s1;
always @(posedge clk or negedge reset_n) if(~reset_n) req${p.i[0]}_s1_r <= 1'b0; else req${p.i[0]}_s1_r <= ~ack${p.t[0]} | req${p.t[0]};

//stage 2
reg req${p.i[0]}_s2_r;
wire req${p.i[0]}_s2,ack${p.i[0]}_s2;

assign req${p.i[0]}_s2 = req${p.i[0]}_s2_r;
assign n${p.id}s2_en = req${p.i[0]}_s1 & ack${p.i[0]}_s1 | cfg_valid_${p.id}[3];
assign ack${p.i[0]}_s1 = ~req${p.i[0]}_s2_r | ack${p.i[0]}_s2;
always @(posedge clk or negedge reset_n) if(~reset_n) req${p.i[0]}_s2_r <= 1'b0; else req${p.i[0]}_s2_r <= ~ack${p.i[0]}_s1 | req${p.i[0]}_s1;

//stage 3
reg req${p.i[0]}_s3_r;

assign req${p.i[0]} = req${p.i[0]}_s3_r;
assign n${p.id}s3_en = req${p.i[0]}_s2 & ack${p.i[0]}_s2 | cfg_valid_${p.id}[3];
assign ack${p.i[0]}_s2 = ~req${p.i[0]}_s3_r | ack${p.i[0]};
always @(posedge clk or negedge reset_n) if(~reset_n) req${p.i[0]}_s3_r <= 1'b0; else req${p.i[0]}_s3_r <= ~ack${p.i[0]}_s2 | req${p.i[0]}_s2;
`,
        data: p => {
            const width = p.t[0].width;
            const a0 = `n${p.id}_a0`;
            const b0 = `n${p.id}_a1`;
            const a1 = `n${p.id}_b0`;
            const b1 = `n${p.id}_b1`;

            return `
wire n${p.id}s1_en;
wire n${p.id}s2_en;
wire n${p.id}s3_en;

wire [${width / 4 - 1}:0] ${a0}, ${a1}, ${b0}, ${b1};
assign {${b1}, ${a1}, ${b0}, ${a0}} = ${p.t[0].wire};

reg[3:0] addsub_shiftreg_${p.id};
reg[3:0] addsub_detect_${p.id};

wire n${p.id}s1_ce;
wire n${p.id}s2_ce;
wire n${p.id}s3_ce;

always @(posedge clk) addsub_shiftreg_${p.id}<={addsub_shiftreg_${p.id}[2:0],${p.t[1].wire}[0]};
always @(posedge clk)
if(addsub_shiftreg_${p.id}[3]^addsub_shiftreg_${p.id}[2]) addsub_detect_${p.id}<=4'hF;
else addsub_detect_${p.id} <=addsub_detect_${p.id}>>1;

assign n${p.id}s1_ce=n${p.id}s1_en|addsub_detect_${p.id}[0];
assign n${p.id}s2_ce=n${p.id}s2_en|addsub_detect_${p.id}[0];
assign n${p.id}s3_ce=n${p.id}s3_en|addsub_detect_${p.id}[0];

muladdsub muladdsub${p.id} (
    .CLK0(clk),
    .RST0(~reset_n),
    .CE0(n${p.id}s1_en),
    .CE1(n${p.id}s2_en),
    .CE2(n${p.id}s3_en),
    .ADDNSUB(${p.t[1].wire}[0]),
    .A0(${a0}),
    .A1(${a1}),
    .B0(${b0}),
    .B1(${b1}),
    .SUM(${p.i[0].wire})
);
`;
        },
        ctrl2data: p => [
            ['ene1', 'n' + p.id + 's1_en', 1],
            ['ene2', 'n' + p.id + 's2_en', 1],
            ['ene3', 'n' + p.id + 's3_en', 1]
        ]
    },

    deconcat: deconcat,
    slice16: {
        data: p => {
            const rhs = p.t[0].wire;
            const step = 16;
            return p.i.map((sig, sigi) => `assign ${sig.wire} = {{${sig.width - step + 1}{${rhs}[${step * sigi + step - 1}]}}, ${rhs}[${step * sigi + step - 2}:${step * sigi}]};`).join('\n');
        },
        ctrl: forkCtrl // p => JSON.stringify(p, null, 4)
    },
    m2c: {
        data: p => {
            const inputs = p.t.length - 1;
            const selector = p.t[inputs].wire;
            const iw = [0, 1, 2, 3].map(idx =>
                (idx < inputs) ? p.t[idx].wire : '1'
            );
            return `
wire [1:0] n${p.id}sel; assign n${p.id}sel = ${selector};
assign ${p.i[0].wire} =
    (n${p.id}sel == 2'b00) ? ${iw[0]} :
    (n${p.id}sel == 2'b01) ? ${iw[1]} :
    (n${p.id}sel == 2'b10) ? ${iw[2]} : ${iw[3]};
`;
        },
        ctrl: p => {
            const inputs = p.t.length - 1;
            const selector = p.t[inputs];
            const iw = [0, 1, 2, 3].map(idx =>
                (idx < inputs) ? 'req' + p.t[idx] : '1'
            );
            const acks = range(inputs).map(idx =>
`assign ack${p.t[idx]} = (n${p.id}sel != ${idx}) | ack${p.i[0]};`
            );
            return `// node:${p.id} m2c
assign req${p.i[0]} =
    (n${p.id}sel == 2'b00) ? ${iw[0]} :
    (n${p.id}sel == 2'b01) ? ${iw[1]} :
    (n${p.id}sel == 2'b10) ? ${iw[2]} : ${iw[3]};
${acks.join('\n')}
assign ack${selector} = 1'b1;
`;
        },
        ctrl2data: p => [
            ['sel', 'n' + p.id + 'sel', -2]
        ]
    }
};
