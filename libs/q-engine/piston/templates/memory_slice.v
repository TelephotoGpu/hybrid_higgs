<%
  const range = require('lodash.range');
%>

    module memory_slice #(parameter MEMINIT = "vmem0.mif",parameter DEPTH=<%= vmemDepth %>)
   (
    input              clk, reset_n,
    //Port 0
    input wire [<%= oAddrWidth-1 %>:0]  t0_addr,
    input wire [31:0]  t0_data,
    input              t0_we,
    input wire         t0_valid,
    output wire        t0_ready,
    output reg [<%= oAddrWidth-1 %>:0]  i0_addr,
    output wire [31:0] i0_data,
    output reg         i0_valid,
    input wire         i0_ready,
    //Port 1
    input wire [<%= oAddrWidth-1 %>:0]  t1_addr,
    input wire [31:0]  t1_data,
    input wire         t1_we,
    input wire         t1_valid,
    output wire        t1_ready,
    output reg [<%= oAddrWidth-1 %>:0]  i1_addr,
    output reg [31:0]  i1_data,
    output reg         i1_valid,
    input wire         i1_ready
    );

   wire [31:0]         i1_data_nxt;
   reg                 i1_valid_nxt;
   reg [<%= oAddrWidth-1 %>:0]          i1_addr_nxt;
   wire                re_0;

`ifdef HIGGS_VMEM_TRACE
   reg [63:0]           trace_t0_reads;
   reg [63:0]           trace_t0_writes;
   reg [63:0]           trace_t0_stalls;
   reg [63:0]           trace_t1_reads;
   reg [63:0]           trace_t1_writes;
   reg [63:0]           trace_t1_stalls;
   reg [63:0]           trace_same_addr_hazards;
   reg [63:0]           trace_write_write_hazards;

   function [63:0] trace_state; // @@PLATFORM_MAGIC(VMEM_ADDR_BITS)@@
      // verilator public
      begin
         trace_state = {
            t0_valid && t0_ready && t0_we &&
                t1_valid && t1_ready && t1_we && t0_addr == t1_addr,
            t0_valid && t0_ready && t1_valid && t1_ready &&
                t0_addr == t1_addr && (t0_we || t1_we),
            t1_ready, t1_valid, t1_we,
            t0_ready, t0_valid, t0_we,
            {12'b0, t1_addr}, {12'b0, t0_addr} // @@PLATFORM_MAGIC(VMEM_ADDR_BITS)@@
         };
      end
   endfunction

   always @(posedge clk) begin
      if(!reset_n) begin
         trace_t0_reads <= 0;
         trace_t0_writes <= 0;
         trace_t0_stalls <= 0;
         trace_t1_reads <= 0;
         trace_t1_writes <= 0;
         trace_t1_stalls <= 0;
         trace_same_addr_hazards <= 0;
         trace_write_write_hazards <= 0;
      end else begin
         if(t0_valid && t0_ready && !t0_we)
           trace_t0_reads <= trace_t0_reads + 1;
         if(t0_valid && t0_ready && t0_we)
           trace_t0_writes <= trace_t0_writes + 1;
         if(t0_valid && !t0_ready)
           trace_t0_stalls <= trace_t0_stalls + 1;
         if(t1_valid && t1_ready && !t1_we)
           trace_t1_reads <= trace_t1_reads + 1;
         if(t1_valid && t1_ready && t1_we)
           trace_t1_writes <= trace_t1_writes + 1;
         if(t1_valid && !t1_ready)
           trace_t1_stalls <= trace_t1_stalls + 1;
         if(t0_valid && t0_ready && t1_valid && t1_ready &&
            t0_addr == t1_addr && (t0_we || t1_we))
           trace_same_addr_hazards <= trace_same_addr_hazards + 1;
         if(t0_valid && t0_ready && t0_we &&
            t1_valid && t1_ready && t1_we && t0_addr == t1_addr)
           trace_write_write_hazards <= trace_write_write_hazards + 1;
      end
   end
`endif
   
   
   dpram
     #(.MEMINIT(MEMINIT),.DEPTH(DEPTH))
   dpram_inst
     (.clk(clk),
      .addr_0(t0_addr),
      .din_0(t0_data),
      .we_0(t0_we),
      .re_0(re_0),
      .dout_0(i0_data),
      .addr_1(t1_addr),
      .din_1(t1_data),
      .we_1(t1_we),
      .dout_1(i1_data_nxt)
      );

   
   
   assign t0_ready=~i0_valid|i0_ready;
   assign t1_ready=~i1_valid|i1_ready;
   assign re_0 = (~t0_we && t0_valid)&t0_ready;
   
   always @(posedge clk) begin
      i0_valid <= (~t0_we && t0_valid)|~t0_ready;
      i1_valid_nxt <= (~t1_we && t1_valid)|~t1_ready;
      i1_valid <= i1_valid_nxt;
      i1_data <= i1_data_nxt;
      i0_addr <= t0_addr;
      i1_addr_nxt <= t1_addr;
      i1_addr <= i1_addr_nxt;
   end

endmodule

module dpram
  #(parameter DEPTH=<%= vmemDepth %>,
    parameter MEMINIT="vmem0.mif")
   (input clk,
    input [<%= oAddrWidth-1 %>:0]      addr_0,
    input [31:0]      din_0,
    input             we_0,
    input             re_0,
    output wire [31:0] dout_0,
    input [<%= oAddrWidth-1 %>:0]      addr_1,
    input [31:0]      din_1,
    input             we_1,
    output wire [31:0] dout_1
    );
   
`ifdef HIGGS_FPGA_XILINX
   xpm_memory_tdpram #(
      .ADDR_WIDTH_A(<%= oAddrWidth %>),
      .ADDR_WIDTH_B(<%= oAddrWidth %>),
      .AUTO_SLEEP_TIME(0),
      .BYTE_WRITE_WIDTH_A(32),
      .BYTE_WRITE_WIDTH_B(32),
      .CLOCKING_MODE("common_clock"),
      .ECC_MODE("no_ecc"),
      .MEMORY_INIT_FILE("none"),
      .MEMORY_INIT_PARAM("0"),
      .MEMORY_OPTIMIZATION("true"),
      .MEMORY_PRIMITIVE("block"),
      .MEMORY_SIZE(DEPTH * 32),
      .MESSAGE_CONTROL(0),
      .READ_DATA_WIDTH_A(32),
      .READ_DATA_WIDTH_B(32),
      .READ_LATENCY_A(1),
      .READ_LATENCY_B(1),
      .READ_RESET_VALUE_A("0"),
      .READ_RESET_VALUE_B("0"),
      .RST_MODE_A("SYNC"),
      .RST_MODE_B("SYNC"),
      .SIM_ASSERT_CHK(0),
      .USE_EMBEDDED_CONSTRAINT(0),
      .USE_MEM_INIT(0),
      .WAKEUP_TIME("disable_sleep"),
      .WRITE_DATA_WIDTH_A(32),
      .WRITE_DATA_WIDTH_B(32),
      .WRITE_MODE_A("write_first"),
      .WRITE_MODE_B("write_first")
   ) xilinx_dpram (
      .douta(dout_0),
      .doutb(dout_1),
      .dbiterra(),
      .dbiterrb(),
      .sbiterra(),
      .sbiterrb(),
      .addra(addr_0),
      .addrb(addr_1),
      .clka(clk),
      .clkb(clk),
      .dina(din_0),
      .dinb(din_1),
      .ena(re_0 | we_0),
      .enb(1'b1),
      .injectdbiterra(1'b0),
      .injectdbiterrb(1'b0),
      .injectsbiterra(1'b0),
      .injectsbiterrb(1'b0),
      .regcea(1'b1),
      .regceb(1'b1),
      .rsta(1'b0),
      .rstb(1'b0),
      .sleep(1'b0),
      .wea(we_0),
      .web(we_1)
   );
`else
   reg [31:0]         mem [DEPTH-1:0] /* synthesis syn_ramstyle = block_ram */ ;
   reg [31:0]         dout_0_reg;
   reg [31:0]         dout_1_reg;

   assign dout_0 = dout_0_reg;
   assign dout_1 = dout_1_reg;
`ifdef LOAD_VMEM
   initial       $readmemh(MEMINIT,mem);
`endif

`ifdef verilator
   function[31:0] rtn_mem;
      //verilator public
      input [31:0]    index;
      begin
         rtn_mem = mem[index];
      end
   endfunction
`endif
   
   always @(posedge clk) begin
      if(re_0)
        dout_0_reg<= mem[addr_0];
      if (we_0) begin
         mem[addr_0] <= din_0;
         dout_0_reg <= din_0;
      end
   end

   always @(posedge clk) begin
      dout_1_reg<= mem[addr_1];
      if (we_1) begin
         mem[addr_1] <= din_1;
         dout_1_reg <= din_1;
      end
   end
`endif

endmodule
