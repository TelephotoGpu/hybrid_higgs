#define VERILATE_TESTBENCH

#include <cstdlib>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <sys/stat.h>

#include <verilated.h>
#include <verilated_vcd_c.h>

#include "Vtb_higgs_top.h"
#include "Vtb_higgs_top__Syms.h"
#include "cpp_utils.hpp"

#define RESET MIB_MASTER_RESET

#include "higgs_helper.hpp"
#include "vmem_types.h"
#include "Vtb_higgs_top_tb_higgs_top.h"

#define CAPTURE_START 0xf7240001u
#define CAPTURE_DONE  0xf7240002u
#define CAPTURE_PASS  0xf7240003u

using top_t = Vtb_higgs_top;

VerilatedVcdC* tfp = NULL;
top_t* top = new top_t;
uint64_t main_time = 0;

double sc_time_stamp() {
  return main_time;
}

static int16_t signed_lane(uint32_t value) {
  return static_cast<int16_t>(value & 0xffffu);
}

int main(int argc, char** argv, char** env) {
  STANDARD_TB_START();
  HiggsHelper<top_t> helper(top, &main_time, tfp);

  preReset(top);
  helper.reset(40);
  postReset(top);

  bool completed = false;
  for(unsigned int us = 0; us < 100000; us++) {
    helper.tick(500);
    const auto& words = helper.outs["ringbusout"]->data;
    if(!words.empty() && words.back() == CAPTURE_PASS) {
      completed = true;
      break;
    }
  }
  helper.tick(2000);

  const auto& ring = helper.outs["ringbusout"]->data;
  if(!completed) {
    throw std::runtime_error("IFFT1024 firmware timeout");
  }
  if(ring.size() != 5 || ring[0] != CAPTURE_START ||
     ring[3] != CAPTURE_DONE || ring[4] != CAPTURE_PASS) {
    throw std::runtime_error("malformed IFFT1024 completion sequence");
  }

  cs20_node_t* node =
      top->tb_higgs_top->cs20_top->vex_machine_top_inst->
      q_engine_inst->piston_inst->UNODE_NAME;
  const uint32_t input_dma = ring[1];
  const uint32_t output_dma = ring[2];
  const char* artifact_env = std::getenv("FFT_ARTIFACT_DIR");
  const char* vector_env = std::getenv("FFT_VECTOR");
  const char* seed_env = std::getenv("FFT_SEED");
  const std::string artifact_dir =
      artifact_env ? artifact_env : "artifacts/current";
  const std::string vector_name = vector_env ? vector_env : "unknown";
  const std::string seed = seed_env ? seed_env : "unknown";
  mkdir("artifacts", 0777);
  mkdir(artifact_dir.c_str(), 0777);
  const uint32_t transform_cycle_count =
      helper.readImemWords("cs20", 0x7ffcu / 4u, 1).at(0);
  std::ofstream performance(artifact_dir + "/performance.csv");
  if(!performance) {
    throw std::runtime_error("unable to open IFFT1024 performance.csv");
  }
  performance << "schema,vector,seed,transform_cycles,cycles_per_point\n"
              << "higgs-ifft1024-performance-v1," << vector_name << ','
              << seed << ',' << transform_cycle_count << ','
              << static_cast<double>(transform_cycle_count) / 1024.0 << '\n';
  std::ofstream capture(artifact_dir + "/capture.csv");
  if(!capture) {
    throw std::runtime_error("unable to open IFFT1024 capture.csv");
  }

  capture << "schema,vector,seed,index,input_word,input_real,input_imag,"
             "output_word,output_real,output_imag\n";
  for(uint32_t index = 0; index < 1024; index++) {
    const uint32_t input = vmem_T<cs20_node_t>(node, input_dma + index);
    const uint32_t output = vmem_T<cs20_node_t>(node, output_dma + index);
    capture << "higgs-ifft1024-capture-v1," << vector_name << ',' << seed
            << ',' << index << ",0x" << HEX32_STRING(input)
            << ',' << signed_lane(input) << ',' << signed_lane(input >> 16)
            << ",0x" << HEX32_STRING(output)
            << ',' << signed_lane(output) << ',' << signed_lane(output >> 16)
            << '\n';
  }

  top->final();
  if(tfp) {
    tfp->close();
  }
  delete top;
  top = NULL;
  std::cout << "Captured 1024 IFFT input/output words in "
            << transform_cycle_count << " cycles to "
            << artifact_dir << "/capture.csv\n";
  return 0;
}
