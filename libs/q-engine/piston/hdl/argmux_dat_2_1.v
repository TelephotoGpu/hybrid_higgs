
// Argmax over the 36-bit values tapped in front of the barrel shifters.
// Passes the K1 row through unchanged, except when the FLUSH bit of the
// argmax control byte is set: then the row is replaced by
//   word 0: max[31:0]   word 1: sign extension of max[35:32]
//   word 2: raw stream index = beat * 16 + lane   words 3..15: 0
// Lane order is K8 lanes 0..7 then K9 lanes 0..7; ties keep the lowest index.
// Control byte is t_cfg_dat[15:8]: bit 0 ENABLE, bit 1 FLUSH.
// ENABLE low clears the search state.
module argmux_dat_2_1 (
    input         [511:0] t_0_dat,
    input          [15:0] t_cfg_dat,
    output        [511:0] i_0_dat,
    input   [575:0] tap_dat,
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


wire signed [35:0] v0 = h0[35:0];

wire signed [35:0] v1 = h0[71:36];

wire signed [35:0] v2 = h0[107:72];

wire signed [35:0] v3 = h0[143:108];

wire signed [35:0] v4 = h0[179:144];

wire signed [35:0] v5 = h0[215:180];

wire signed [35:0] v6 = h0[251:216];

wire signed [35:0] v7 = h0[287:252];

wire signed [35:0] v8 = h1[35:0];

wire signed [35:0] v9 = h1[71:36];

wire signed [35:0] v10 = h1[107:72];

wire signed [35:0] v11 = h1[143:108];

wire signed [35:0] v12 = h1[179:144];

wire signed [35:0] v13 = h1[215:180];

wire signed [35:0] v14 = h1[251:216];

wire signed [35:0] v15 = h1[287:252];


// stage 1: best of each group of four lanes

wire gt0_01 = v1 > v0;
wire gt0_23 = v3 > v2;
wire signed [35:0] m0_01 = gt0_01 ? v1 : v0;
wire signed [35:0] m0_23 = gt0_23 ? v3 : v2;
wire gt0 = m0_23 > m0_01;
wire signed [35:0] m1_0_nxt = gt0 ? m0_23 : m0_01;
wire         [3:0] i1_0_nxt = gt0 ? (gt0_23 ? 3 : 2) : (gt0_01 ? 1 : 0);

wire gt1_01 = v5 > v4;
wire gt1_23 = v7 > v6;
wire signed [35:0] m1_01 = gt1_01 ? v5 : v4;
wire signed [35:0] m1_23 = gt1_23 ? v7 : v6;
wire gt1 = m1_23 > m1_01;
wire signed [35:0] m1_1_nxt = gt1 ? m1_23 : m1_01;
wire         [3:0] i1_1_nxt = gt1 ? (gt1_23 ? 7 : 6) : (gt1_01 ? 5 : 4);

wire gt2_01 = v9 > v8;
wire gt2_23 = v11 > v10;
wire signed [35:0] m2_01 = gt2_01 ? v9 : v8;
wire signed [35:0] m2_23 = gt2_23 ? v11 : v10;
wire gt2 = m2_23 > m2_01;
wire signed [35:0] m1_2_nxt = gt2 ? m2_23 : m2_01;
wire         [3:0] i1_2_nxt = gt2 ? (gt2_23 ? 11 : 10) : (gt2_01 ? 9 : 8);

wire gt3_01 = v13 > v12;
wire gt3_23 = v15 > v14;
wire signed [35:0] m3_01 = gt3_01 ? v13 : v12;
wire signed [35:0] m3_23 = gt3_23 ? v15 : v14;
wire gt3 = m3_23 > m3_01;
wire signed [35:0] m1_3_nxt = gt3 ? m3_23 : m3_01;
wire         [3:0] i1_3_nxt = gt3 ? (gt3_23 ? 15 : 14) : (gt3_01 ? 13 : 12);


reg signed [35:0] s1_m [0:3];
reg         [3:0] s1_i [0:3];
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

        s1_m[0] <= 0; s1_i[0] <= 0;

        s1_m[1] <= 0; s1_i[1] <= 0;

        s1_m[2] <= 0; s1_i[2] <= 0;

        s1_m[3] <= 0; s1_i[3] <= 0;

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

        s1_m[0] <= m1_0_nxt; s1_i[0] <= i1_0_nxt;

        s1_m[1] <= m1_1_nxt; s1_i[1] <= i1_1_nxt;

        s1_m[2] <= m1_2_nxt; s1_i[2] <= i1_2_nxt;

        s1_m[3] <= m1_3_nxt; s1_i[3] <= i1_3_nxt;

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
