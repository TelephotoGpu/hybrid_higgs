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

#define RESET MIB_MASTER_RESET

#include "higgs_helper.hpp"

#include "Vtb_higgs_top_tb_higgs_top.h"

using namespace std;

typedef Vtb_higgs_top top_t;

VerilatedVcdC* tfp = NULL;
top_t* top = new top_t;
uint64_t main_time = 0;
double sc_time_stamp () {
  return main_time;
}

// simulated-time limit (1 us = 500 ticks); a hung core fails here
#define MAX_US 400

int main(int argc, char** argv, char** env) {

  STANDARD_TB_START();

  HiggsHelper<top_t>* t = new HiggsHelper<top_t>(top,&main_time,tfp);

  srand(1);

  preReset(top);
  t->reset(40);
  postReset(top);

  unsigned int us = 0;
  for(; us < MAX_US; us++) {
    t->tick(500);

    const auto& rb = t->outs["ringbusout"]->data;
    if(rb.size() >= 3 && (rb.back() == 0x600DF00Du || rb.back() == 0x0BADF00Du)) {
      break;
    }
  }

  t->tick(500*4);

  const auto& rb = t->outs["ringbusout"]->data;
  cout << "Ring got out " << rb.size() << " items after " << us << " us." << endl;
  for(auto it = rb.begin(); it != rb.end(); it++) {
    cout << "0x" << HEX_STRING(*it) << endl;
  }

  assert( !rb.empty() && rb[0] == 0xdeadbeef && "Test did not start");
  assert( (rb.back() == 0x600DF00Du || rb.back() == 0x0BADF00Du) && "timeout: core hung, never reported" );
  const char* names[] = {"burst0 SK1,lw dmem", "burst4 SK1,lw dmem", "burst8 SK1,lw dmem", "burst8 LK9,lw dmem", "burst8 LK8,lw dmem", "burst8 LK8,lw vmem", "burst16 LK8,lw dmem", "burst16 LK8,lw vmem", "ADDx3,lw dmem", "ADDx3,lw vmem"};
  unsigned int total = 0;
  for(size_t i = 1; i + 1 < rb.size(); i++) {
    cout << "phase " << names[i-1] << ": bad loads " << rb[i] << endl;
    total += rb[i];
  }
  assert( total == 0 && "a lw behind a stalled Xbaseband instruction returned the wrong data" );
  assert( rb.back() == 0x600DF00Du && "One or more tests didn't pass");

  cout << "All Tests Passed" << endl;

  top->final();
  if (tfp) { tfp->close(); }
  delete top; top = NULL;
  exit(0);
}
