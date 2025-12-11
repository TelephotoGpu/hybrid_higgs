#define VERILATE_TESTBENCH

#include <stdlib.h>
#include <iostream>
#include <vector>
#include <assert.h>
#include <verilated.h>
#include <sys/stat.h>
#include "Vtb_higgs_top.h"
#include "Vtb_higgs_top__Syms.h"

#include "cpp_utils.hpp"
#include <verilated_vcd_c.h>
#include "higgs_helper.hpp"

typedef Vtb_higgs_top top_t;
typedef HiggsHelper<top_t> helper_t;



VerilatedVcdC* tfp = NULL;
// Construct the Verilated model, from Vtop.h generated from Verilating "top.v"
// Or use a const unique_ptr, or the VL_UNIQUE_PTR wrapper
top_t* top = new top_t;
// Current simulation time (64-bit unsigned)
uint64_t main_time = 0;
// Called by $time in Verilog
double sc_time_stamp () {
  return main_time; // Note does conversion to real, to match SystemC
}

int main(int argc, char** argv, char** env) {

  STANDARD_TB_START();

  HiggsHelper<top_t>* t = new HiggsHelper<top_t>(top,&main_time,tfp); 

  srand(1);

  preReset(top);

  t->reset(40);


  postReset(top);

  // Boot the processors
  t->tick(300000);

  assert(t->outs["ringbusout"]->data.size() != 0 && "Didn't get any output");

  t->print_ringbus_out();

  assert(t->outs["ringbusout"]->data.size() == 64 &&
         "Got wrong number of dma items");

  // row 4108: written by a vector store above the old 12-bit row range
  // row 12: untouched by that store (no aliasing)
  // row 14: written by a low-row vector store
  // row VMEM_DEPTH-20: written by a vector store at the top of memory
  const uint32_t expect_base[4] = {0xB0, 0xC0, 0xA0, 0xE0};
  for(auto r = 0; r < 4; r++) {
    for(auto i = 0; i < 16; i++) {
      assert(t->outs["ringbusout"]->data[r*16+i] == expect_base[r]+i &&
             "Got wrong value in DMA");
    }
  }

  std::cout << "All Tests Passed\n";


  // Final model cleanup
  top->final();

  // Close trace if opened

  if (tfp) { tfp->close(); }

  // Destroy model
  delete top; top = NULL;

  exit(0);
}

