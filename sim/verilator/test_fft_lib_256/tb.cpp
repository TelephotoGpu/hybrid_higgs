#define VERILATE_TESTBENCH

#include <algorithm>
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
#include "vmem_access_trace.hpp"
#include "Vtb_higgs_top_tb_higgs_top.h"

#define CAPTURE_START 0xf2560001u
#define CAPTURE_DONE  0xf2560002u
#define CAPTURE_PASS  0xf2560003u
#define VMEM_TRACE_START 0xdead0000u
#define VMEM_TRACE_END   0xdeadffffu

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

static uint64_t simulation_tick_budget() {
  const char* value = std::getenv("FFT_MAX_SIM_TICKS");
  if(!value) {
    return 200000;
  }

  char* end = NULL;
  const unsigned long long parsed = std::strtoull(value, &end, 10);
  if(*value == '\0' || *end != '\0' || parsed == 0) {
    throw std::runtime_error("FFT_MAX_SIM_TICKS must be a positive integer");
  }
  return parsed;
}

int main(int argc, char** argv, char** env) {
  STANDARD_TB_START();
  HiggsHelper<top_t> helper(top, &main_time, tfp);
  const char* artifact_env = std::getenv("FFT_ARTIFACT_DIR");
  const char* vector_env = std::getenv("FFT_VECTOR");
  const char* seed_env = std::getenv("FFT_SEED");
  const char* stages_env = std::getenv("FFT_STAGES");
  const std::string artifact_dir =
      artifact_env ? artifact_env : "artifacts/current";
  const std::string vector_name = vector_env ? vector_env : "unknown";
  const std::string seed = seed_env ? seed_env : "unknown";
  const std::string stages = stages_env ? stages_env : "unknown";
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
  const uint64_t max_sim_ticks = simulation_tick_budget();
  uint64_t elapsed_ticks = 0;
  while(elapsed_ticks < max_sim_ticks) {
    if(vmem_trace.enabled()) {
      helper.tickHigh();
      elapsed_ticks++;
      const uint32_t marker =
          q_engine->__PVT__VexRiscv__DOT__VexRiscv__DOT__system_cpu__DOT__RegFilePlugin_regFile[3];
      vmem_trace.sample(main_time, marker, node);
      helper.tickLow();
      const auto& words = helper.outs["ringbusout"]->data;
      if(!words.empty() && words.back() == CAPTURE_PASS) {
        completed = true;
        break;
      }
      continue;
    }
    const unsigned chunk = static_cast<unsigned>(
        std::min<uint64_t>(500, max_sim_ticks - elapsed_ticks));
    helper.tick(chunk);
    elapsed_ticks += chunk;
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
    std::cerr << "CS20 instruction bus at timeout: 0x" << std::hex
              << helper.get_ibus("cs20") << std::dec << '\n';
    throw std::runtime_error(
        "FFT256 firmware timeout after " + std::to_string(elapsed_ticks) +
        " simulation ticks");
  }
  if(ring.size() != 7 || ring[0] != CAPTURE_START ||
     ring[5] != CAPTURE_DONE || ring[6] != CAPTURE_PASS) {
    throw std::runtime_error("malformed FFT256 completion sequence");
  }

  const uint32_t input_dma = ring[1];
  const uint32_t output_dma = ring[2];
  const uint32_t workspace_dma = ring[3];
  const uint32_t stage_cycles_dma = ring[4];
  std::ofstream capture(artifact_dir + "/capture.csv");
  if(!capture) {
    throw std::runtime_error("unable to open FFT256 capture.csv");
  }
  std::ofstream stage0_capture(artifact_dir + "/stage0.csv");
  if(!stage0_capture) {
    throw std::runtime_error("unable to open FFT256 stage0.csv");
  }
  const uint32_t plan_cycle_count =
      helper.readImemWords("cs20", 0x7ff8u / 4u, 1).at(0);
  const uint32_t transform_cycle_count =
      helper.readImemWords("cs20", 0x7ffcu / 4u, 1).at(0);
  std::ofstream performance(artifact_dir + "/performance.csv");
  if(!performance) {
    throw std::runtime_error("unable to open FFT256 performance.csv");
  }
  performance << "schema,vector,seed,stages,plan_cycles,transform_cycles,"
                 "total_cycles\n"
              << "higgs-fft256-performance-v1," << vector_name << ','
              << seed << ',' << stages << ',' << plan_cycle_count << ','
              << transform_cycle_count << ','
              << plan_cycle_count + transform_cycle_count << '\n';
  static const char* stage_names[] = {
    "input_layout",
    "stage_0",
    "stage_1",
    "stage_2",
    "stage_2_to_3_layout",
    "stage_3",
    "output_layout"
  };
  std::ofstream stage_performance(
      artifact_dir + "/stage_performance.csv");
  if(!stage_performance) {
    throw std::runtime_error(
        "unable to open FFT256 stage_performance.csv");
  }
  stage_performance << "schema,fft_length,phase,cycles\n";
  for(uint32_t stage = 0; stage < 7; stage++) {
    const uint32_t stage_cycles =
        vmem_T<cs20_node_t>(node, stage_cycles_dma + stage);
    stage_performance << "higgs-fft-stage-performance-v1,256,"
                      << stage_names[stage] << ',' << stage_cycles << '\n';
  }

  capture << "schema,vector,seed,index,input_word,input_real,input_imag,"
             "output_word,output_real,output_imag\n";
  stage0_capture << "schema,vector,seed,index,input_word,stage0_word,"
                    "stage0_real,stage0_imag\n";
  for(uint32_t index = 0; index < 256; index++) {
    const uint32_t input = vmem_T<cs20_node_t>(node, input_dma + index);
    const uint32_t output = vmem_T<cs20_node_t>(node, output_dma + index);
    const uint32_t stage0 =
        vmem_T<cs20_node_t>(node, workspace_dma + 256 + index);
    capture << "higgs-fft256-capture-v1," << vector_name << ',' << seed
            << ',' << index << ",0x" << HEX32_STRING(input)
            << ',' << signed_lane(input) << ',' << signed_lane(input >> 16)
            << ",0x" << HEX32_STRING(output)
            << ',' << signed_lane(output) << ',' << signed_lane(output >> 16)
            << '\n';
    stage0_capture << "higgs-fft256-stage0-v1," << vector_name << ','
                   << seed << ',' << index << ",0x" << HEX32_STRING(input)
                   << ",0x" << HEX32_STRING(stage0)
                   << ',' << signed_lane(stage0)
                   << ',' << signed_lane(stage0 >> 16) << '\n';
  }

  top->final();
  if(tfp) {
    tfp->close();
  }
  delete top;
  top = NULL;
  std::cout << "Captured 256 FFT input/output words to "
            << artifact_dir << "/capture.csv; plan took " << plan_cycle_count
            << " and transform took " << transform_cycle_count
            << " timer cycles\n";
  return 0;
}
