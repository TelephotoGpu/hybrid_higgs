#define VERILATE_TESTBENCH

#include <cstdlib>
#include <fstream>
#include <iomanip>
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
#include "vmem_access_trace.hpp"
#include "Vtb_higgs_top_tb_higgs_top.h"

#include "platform.h"
#define CAPTURE_START 0xf1000001u
#define CAPTURE_DONE  0xf1000002u
#define CAPTURE_PASS  0xf1000003u
#define VMEM_TRACE_START 0xf1020000u
#define VMEM_TRACE_END   0xf102ffffu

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
  const char* artifact_env = std::getenv("FFT_ARTIFACT_DIR");
  const char* vector_env = std::getenv("FFT_VECTOR");
  const char* seed_env = std::getenv("FFT_SEED");
  const std::string artifact_dir = artifact_env ? artifact_env : "artifacts/current";
  const std::string vector_name = vector_env ? vector_env : "unknown";
  const std::string seed = seed_env ? seed_env : "unknown";
  mkdir("artifacts", 0777);
  mkdir(artifact_dir.c_str(), 0777);

  preReset(top);
  helper.reset(40);
  postReset(top);

  cs20_node_t* node =
      top->tb_higgs_top->cs20_top->vex_machine_top_inst->
      q_engine_inst->piston_inst->UNODE_NAME;
  auto* q_engine =
      top->tb_higgs_top->cs20_top->vex_machine_top_inst->q_engine_inst;
  VmemAccessTracer vmem_trace(
      artifact_dir, VMEM_TRACE_START, VMEM_TRACE_END, true);
  bool completed = false;
  for(unsigned int ticks = 0; ticks < 10000000; ticks++) {
    if(vmem_trace.enabled()) {
      helper.tickHigh();
      const uint32_t marker =
          q_engine->__PVT__VexRiscv__DOT__VexRiscv__DOT__system_cpu__DOT__RegFilePlugin_regFile[3];
      vmem_trace.sample(main_time, marker, node);
      helper.tickLow();
    } else {
      helper.tick(500);
      ticks += 499;
    }
    const auto& words = helper.outs["ringbusout"]->data;
    if(!words.empty() && words.back() == CAPTURE_PASS) {
      completed = true;
      break;
    }
  }
  helper.tick(2000);
  vmem_trace.finish();

  const auto& ring = helper.outs["ringbusout"]->data;
  if(!completed) {
    throw std::runtime_error("firmware timeout: completion marker not received");
  }
  if(ring.size() < 6 || ring[0] != CAPTURE_START) {
    throw std::runtime_error("malformed or duplicate firmware completion sequence");
  }
  const uint32_t transforms = ring[1];
  if(transforms == 0 || transforms > 2 || ring.size() != 2 * transforms + 5 ||
     ring[ring.size() - 2] != CAPTURE_DONE ||
     ring[ring.size() - 1] != CAPTURE_PASS) {
    throw std::runtime_error("malformed transform address/completion sequence");
  }
  std::ofstream capture(artifact_dir + "/capture.csv");
  if(!capture) {
    throw std::runtime_error("unable to open capture.csv");
  }
  const uint32_t plan_cycle_count =
      helper.readImemWords("cs20", 0x7ff8u / 4u, 1).at(0);
  const uint32_t transform_cycle_count =
      helper.readImemWords("cs20", 0x7ffcu / 4u, 1).at(0);
  std::ofstream performance(artifact_dir + "/performance.csv");
  if(!performance) {
    throw std::runtime_error("unable to open performance.csv");
  }
  performance << "schema,vector,seed,plan_cycles,transform_cycles,total_cycles\n"
              << "higgs-fft1024-performance-v1," << vector_name << ','
              << seed << ',' << plan_cycle_count << ','
              << transform_cycle_count << ','
              << plan_cycle_count + transform_cycle_count << '\n';
  static const char* stage_names[] = {
    "input_layout",
    "reorder",
    "stage_0",
    "stage_1",
    "stage_2",
    "stage_3",
    "stage_4",
    "output_layout"
  };
  const uint32_t stage_cycles_dma = ring[2];
  std::ofstream stage_performance(
      artifact_dir + "/stage_performance.csv");
  if(!stage_performance) {
    throw std::runtime_error(
        "unable to open FFT1024 stage_performance.csv");
  }
  stage_performance << "schema,fft_length,phase,cycles\n";
  for(uint32_t stage = 0; stage < 8; stage++) {
    const uint32_t stage_cycles =
        vmem_T<cs20_node_t>(node, stage_cycles_dma + stage);
    stage_performance << "higgs-fft-stage-performance-v1,1024,"
                      << stage_names[stage] << ',' << stage_cycles << '\n';
  }

  capture << "schema,vector,seed,fft_config,ordering,transform,vector_length,input_dma,"
             "output_dma,index,input_word,input_real,input_imag,output_word,output_real,"
             "output_imag\n";
  for(uint32_t transform = 0; transform < transforms; transform++) {
    const uint32_t input_dma = ring[3 + 2 * transform];
    const uint32_t output_dma = ring[4 + 2 * transform];
    for(uint32_t i = 0; i < 1024; i++) {
      const uint32_t input = vmem_T<cs20_node_t>(node, input_dma + i);
      const uint32_t output = vmem_T<cs20_node_t>(node, output_dma + i);
      capture << "higgs-fft-capture-v1," << vector_name << ',' << seed
              << ",config_word_cmul_rx4_0f,natural-output," << transform << ",1024,"
              << input_dma << ',' << output_dma << ',' << i
              << ",0x" << HEX32_STRING(input)
              << ',' << signed_lane(input) << ',' << signed_lane(input >> 16)
              << ",0x" << HEX32_STRING(output)
              << ',' << signed_lane(output) << ',' << signed_lane(output >> 16) << '\n';
    }
  }

  top->final();
  if(tfp) {
    tfp->close();
  }
  delete top;
  top = NULL;
  std::cout << "Captured " << transforms * 1024
            << " FFT input/output words to " << artifact_dir
            << "/capture.csv; plan took " << plan_cycle_count
            << " and transform took " << transform_cycle_count
            << " timer cycles\n";
  return 0;
}
