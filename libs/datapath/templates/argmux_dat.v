<%
    const range = require('lodash.range');
    const lanes = 16;
    const groups = 4;
%>
// Argmax over the 36-bit values tapped in front of the barrel shifters.
// Passes the K1 row through unchanged, except when the FLUSH bit of the
// argmax control byte is set: then the row is replaced by
//   word 0: max[31:0]   word 1: sign extension of max[35:32]
//   word 2: raw stream index = beat * 16 + lane   words 3..15: 0
// Lane order is K8 lanes 0..7 then K9 lanes 0..7; ties keep the lowest index.
// Control byte is t_cfg_dat[15:8]: bit 0 ENABLE, bit 1 FLUSH.
// ENABLE low clears the search state.
module argmux_dat_${local.join('_')} (
    input         [511:0] t_0_dat,
    input          [15:0] t_cfg_dat,
    output        [511:0] i_0_dat,
    input   [${lanes * 36 - 1}:0] tap_dat,
    input          [15:0] tap_vld,
    input                 xfer,
    input clk, reset_n
);

wire en        = t_cfg_dat[8];
wire flush     = t_cfg_dat[9];
wire flush_sel = en & flush;
wire clr       = ~en | (xfer & flush_sel);

// The K8 lanes (0..7) and K9 lanes (8..15) of a beat do not transfer in the
// same cycle, so each half is queued and the halves are paired in order.
wire push0 = tap_vld[0] & en & ~flush;
wire push1 = tap_vld[8] & en & ~flush;
reg [287:0] q0 [0:3];
reg [287:0] q1 [0:3];
reg   [1:0] wp0, rp0, wp1, rp1;
reg   [2:0] n0, n1;
wire pair_v = (n0 != 0) & (n1 != 0);
wire [287:0] h0 = q0[rp0];
wire [287:0] h1 = q1[rp1];

<% range(lanes).forEach(i => { %>
wire signed [35:0] v${i} = <%= i < 8 ? 'h0[' + (i * 36 + 35) + ':' + (i * 36) + ']' : 'h1[' + ((i - 8) * 36 + 35) + ':' + ((i - 8) * 36) + ']' %>;
<% }); %>

// stage 1: best of each group of four lanes
<% range(groups).forEach(g => { const a = g * 4; %>
wire gt${g}_01 = v${a + 1} > v${a};
wire gt${g}_23 = v${a + 3} > v${a + 2};
wire signed [35:0] m${g}_01 = gt${g}_01 ? v${a + 1} : v${a};
wire signed [35:0] m${g}_23 = gt${g}_23 ? v${a + 3} : v${a + 2};
wire gt${g} = m${g}_23 > m${g}_01;
wire signed [35:0] m1_${g}_nxt = gt${g} ? m${g}_23 : m${g}_01;
wire         [3:0] i1_${g}_nxt = gt${g} ? (gt${g}_23 ? ${a + 3} : ${a + 2}) : (gt${g}_01 ? ${a + 1} : ${a});
<% }); %>

reg signed [35:0] s1_m [0:${groups - 1}];
reg         [3:0] s1_i [0:${groups - 1}];
reg        [27:0] s1_c, cnt;
reg               s1_v;

// stage 2: best of the four group winners
wire gt_a = s1_m[1] > s1_m[0];
wire gt_b = s1_m[3] > s1_m[2];
wire signed [35:0] m_a = gt_a ? s1_m[1] : s1_m[0];
wire signed [35:0] m_b = gt_b ? s1_m[3] : s1_m[2];
wire         [3:0] i_a = gt_a ? s1_i[1] : s1_i[0];
wire         [3:0] i_b = gt_b ? s1_i[3] : s1_i[2];
wire gt_f = m_b > m_a;
wire signed [35:0] m2_nxt = gt_f ? m_b : m_a;
wire         [3:0] i2_nxt = gt_f ? i_b : i_a;

reg signed [35:0] s2_m;
reg         [3:0] s2_i;
reg        [27:0] s2_c;
reg               s2_v;

// stage 3: running maximum
reg signed [35:0] acc_max;
reg        [31:0] acc_idx;
reg               acc_have;

always @(posedge clk or negedge reset_n)
    if (~reset_n) begin
        wp0 <= 0; rp0 <= 0; n0 <= 0; wp1 <= 0; rp1 <= 0; n1 <= 0;
        cnt <= 0; s1_v <= 0; s1_c <= 0; s2_v <= 0; s2_c <= 0;
        s2_m <= 0; s2_i <= 0;
        acc_max <= 0; acc_idx <= 0; acc_have <= 0;
<% range(groups).forEach(g => { %>
        s1_m[${g}] <= 0; s1_i[${g}] <= 0;
<% }); %>
    end else if (clr) begin
        wp0 <= 0; rp0 <= 0; n0 <= 0; wp1 <= 0; rp1 <= 0; n1 <= 0;
        cnt <= 0; s1_v <= 0; s2_v <= 0;
        acc_max <= 0; acc_idx <= 0; acc_have <= 0;
    end else begin
        if (push0) begin q0[wp0] <= tap_dat[287:0];   wp0 <= wp0 + 1'b1; end
        if (push1) begin q1[wp1] <= tap_dat[575:288]; wp1 <= wp1 + 1'b1; end
        if (pair_v) begin rp0 <= rp0 + 1'b1; rp1 <= rp1 + 1'b1; cnt <= cnt + 1'b1; end
        n0 <= n0 + push0 - pair_v;
        n1 <= n1 + push1 - pair_v;
        s1_v <= pair_v;
        s1_c <= cnt;
<% range(groups).forEach(g => { %>
        s1_m[${g}] <= m1_${g}_nxt; s1_i[${g}] <= i1_${g}_nxt;
<% }); %>
        s2_v <= s1_v;
        s2_c <= s1_c;
        s2_m <= m2_nxt;
        s2_i <= i2_nxt;
        if (s2_v && (!acc_have || s2_m > acc_max)) begin
            acc_have <= 1'b1;
            acc_max  <= s2_m;
            acc_idx  <= {s2_c, s2_i};
        end
    end

wire [511:0] result_row = {
    {13{32'd0}},
    acc_idx,
    {{28{acc_max[35]}}, acc_max[35:32]},
    acc_max[31:0]
};

assign i_0_dat = flush_sel ? result_row : t_0_dat;

endmodule
