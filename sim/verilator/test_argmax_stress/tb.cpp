#define VERILATE_TESTBENCH

#include <stdlib.h>
#include <iostream>
#include <vector>
#include <string>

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
#include "platform.h"

using namespace std;

typedef Vtb_higgs_top top_t;

VerilatedVcdC* tfp = NULL;
top_t* top = new top_t;
uint64_t main_time = 0;
double sc_time_stamp () {
  return main_time;
}

// simulated-time limit (1 us = 500 ticks); a hung firmware or datapath fails here
#define MAX_US 4000

// must match main.c
#define ITERATIONS 12
#define DMA_WORDS 128
#define DMA_IN_BASE 0xC0000000u
#define DMA_OUT_BASE 0xB0000000u

// Stress test of the datapath argmax. One seed drives:
//  - random stalls inside the datapath (+ARGMAX_STALL_SEED, simulation only)
//  - random instruction pacing in the firmware (seed injected into imem)
//  - a DMA-in stream with random gaps and a simultaneous DMA-out (snap port is
//    a monitor, ready is driven by the DUT)
// all running against the argmax searches.
int main(int argc, char** argv, char** env) {

  unsigned int seed = 0x5eed1234;
  if(const char* env_p = std::getenv("TEST_SEED")) {
    seed = atoi(env_p);
  }
  if(seed == 0) {
    seed = 1;
  }

  string stall_arg = "+ARGMAX_STALL_SEED=" + to_string(seed * 2654435761u);
  vector<char*> av(argv, argv + argc);
  const char* nostall = std::getenv("ARGMAX_NO_STALL");
  if(!(nostall && atoi(nostall))) {
    av.push_back(const_cast<char*>(stall_arg.c_str()));
  }
  av.push_back(nullptr);
  argc = av.size() - 1;
  argv = av.data();

  STANDARD_TB_START();

  HiggsHelper<top_t>* t = new HiggsHelper<top_t>(top,&main_time,tfp);

  setup_random(seed);

  preReset(top);
  t->reset(40);
  postReset(top);

  t->InjectTestSeed(seed);


  const unsigned int total_words = ITERATIONS * DMA_WORDS;
  unsigned int sent = 0;
  unsigned int next_send_us = 20;

  const unsigned int expected_reports = 0;

  unsigned int us = 0;
  for(; us < MAX_US; us++) {
    // iteration k's words are released once the firmware reported k-1, so the
    // stream never runs ahead of the DMA-in schedule (it would be dropped)
    const unsigned int reports = t->outs["ringbusout"]->data.size();
    const unsigned int released = (reports < 1 ? 1 : reports) * DMA_WORDS;
    const unsigned int limit = released < total_words ? released : total_words;
    if(sent < limit && us >= next_send_us) {
      unsigned int n = 1 + (rand() % 48);
      if(n > limit - sent) {
        n = limit - sent;
      }
      vector<uint32_t> chunk;
      for(unsigned int i = 0; i < n; i++) {
        chunk.push_back(DMA_IN_BASE + sent + i);
      }
      t->inStreamAppend("cs31in", chunk);
      sent += n;
      next_send_us = us + 1 + (rand() % 12);
    }

    t->tick(500);

    const auto& rb = t->outs["ringbusout"]->data;
    if(!rb.empty() && (rb.back() == 0x0F || rb.back() == 0x00)) {
      break;
    }
  }

  t->tick(500*20);

  cout << "Ring got out " << t->outs["ringbusout"]->data.size() << " items." << endl;
  for(auto it = t->outs["ringbusout"]->data.begin(); it != t->outs["ringbusout"]->data.end(); it++) {
    cout << "0x" << HEX_STRING(*it) << endl;
  }
  cout << "DMA-out words seen: " << t->outs["cs31out"]->data.size() << " after " << us << " us" << endl;

  if(t->outs["ringbusout"]->data.empty() || t->outs["ringbusout"]->data.back() != 0x0F) {
    cout << "TIMEOUT: only " << t->outs["ringbusout"]->data.size() << " reports (no final 0xF) after " << MAX_US << " us" << endl;
  }
  assert( !t->outs["ringbusout"]->data.empty() && t->outs["ringbusout"]->data.back() == 0x0F && "timeout: firmware or datapath hung");
  assert( t->outs["ringbusout"]->data[0] == 0xdeadbeef && "Test did not start");
  assert( t->outs["ringbusout"]->data[t->outs["ringbusout"]->data.size()-1] == 0x0F && "One or more tests didn't pass");

  // every DMA-out sends the same constant buffer
  const auto& dout = t->outs["cs31out"]->data;
  assert( dout.size() == total_words && "wrong number of DMA-out words" );
  for(unsigned int i = 0; i < dout.size(); i++) {
    assert( dout[i] == DMA_OUT_BASE + (i % DMA_WORDS) && "DMA-out data corrupted" );
  }

  cout << "All Tests Passed" << endl;

  top->final();
  if (tfp) { tfp->close(); }
  delete top; top = NULL;
  exit(0);
}
