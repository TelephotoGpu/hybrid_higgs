#ifndef __VMEM_ACCESS_TRACE_HPP__
#define __VMEM_ACCESS_TRACE_HPP__

#include <array>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <stdexcept>
#include <string>

// The VMEM trace logic only exists in the verilated model when it is built
// with HIGGS_VMEM_TRACE (see scripts/make_include/vmem_trace.mk). Without it enabled() is false.
// At runtime VMEM_TRACE=0 disables, any other value enables, and when unset
// the tracer follows default_on.
class VmemAccessTracer {
 public:
  VmemAccessTracer(const std::string& artifact_dir,
                   uint32_t start_marker,
                   uint32_t end_marker,
                   bool default_on = false)
      : enabled_(runtime_enabled(default_on)),
        active_(false),
        start_marker_(start_marker),
        end_marker_(end_marker),
        active_cycles_(0) {
    if(!enabled_) {
      return;
    }
    events_.open(artifact_dir + "/vmem_trace.csv");
    if(!events_) {
      throw std::runtime_error("unable to open vmem_trace.csv");
    }
    summary_path_ = artifact_dir + "/vmem_summary.csv";
    events_ << "schema,cycle,marker,slice,port,operation,address,accepted,"
               "stalled,same_address_hazard,write_write_hazard\n";
  }

  static bool runtime_enabled(bool default_on) {
#ifdef HIGGS_VMEM_TRACE
    const char* env = std::getenv("VMEM_TRACE");
    if(env == NULL) {
      return default_on;
    }
    return std::string(env) != "0";
#else
    (void)default_on;
    return false;
#endif
  }

  bool enabled() const {
    return enabled_;
  }

  template <typename Node>
  void sample(uint64_t cycle, uint32_t marker, Node* node) {
#ifndef HIGGS_VMEM_TRACE
    (void)cycle; (void)marker; (void)node;
    return;
#else
    if(!enabled_) {
      return;
    }
    if(marker == start_marker_) {
      active_ = true;
    }
    if(!active_) {
      return;
    }

    active_cycles_++;
#define VMEM_TRACE_SLICE(index) \
    sample_slice(cycle, marker, index, node->mem_slice_##index)
    VMEM_TRACE_SLICE(0);
    VMEM_TRACE_SLICE(1);
    VMEM_TRACE_SLICE(2);
    VMEM_TRACE_SLICE(3);
    VMEM_TRACE_SLICE(4);
    VMEM_TRACE_SLICE(5);
    VMEM_TRACE_SLICE(6);
    VMEM_TRACE_SLICE(7);
    VMEM_TRACE_SLICE(8);
    VMEM_TRACE_SLICE(9);
    VMEM_TRACE_SLICE(10);
    VMEM_TRACE_SLICE(11);
    VMEM_TRACE_SLICE(12);
    VMEM_TRACE_SLICE(13);
    VMEM_TRACE_SLICE(14);
    VMEM_TRACE_SLICE(15);
#undef VMEM_TRACE_SLICE

    if(marker == end_marker_) {
      active_ = false;
    }
#endif
  }

  void finish() {
    if(!enabled_) {
      return;
    }
    events_.close();
    std::ofstream summary(summary_path_);
    if(!summary) {
      throw std::runtime_error("unable to open vmem_summary.csv");
    }
    summary << "schema,slice,active_cycles,vector_reads,vector_writes,"
               "vector_stalls,dma_reads,dma_writes,dma_stalls,"
               "same_address_hazards,write_write_hazards\n";
    for(unsigned int slice = 0; slice < stats_.size(); slice++) {
      const SliceStats& stats = stats_[slice];
      summary << "higgs-vmem-summary-v1," << slice << ',' << active_cycles_
              << ',' << stats.vector_reads << ',' << stats.vector_writes
              << ',' << stats.vector_stalls << ',' << stats.dma_reads
              << ',' << stats.dma_writes << ',' << stats.dma_stalls
              << ',' << stats.same_address_hazards << ','
              << stats.write_write_hazards << '\n';
    }
  }

 private:
  struct SliceStats {
    uint64_t vector_reads = 0;
    uint64_t vector_writes = 0;
    uint64_t vector_stalls = 0;
    uint64_t dma_reads = 0;
    uint64_t dma_writes = 0;
    uint64_t dma_stalls = 0;
    uint64_t same_address_hazards = 0;
    uint64_t write_write_hazards = 0;
  };

  template <typename Slice>
  void sample_slice(uint64_t cycle,
                    uint32_t marker,
                    unsigned int index,
                    Slice* slice) {
#ifdef HIGGS_VMEM_TRACE
    const uint64_t state = slice->trace_state();
    const uint32_t vector_addr = state & 0xfffffffu; // @@PLATFORM_MAGIC(VMEM_ADDR_BITS)@@
    const uint32_t dma_addr = (state >> 28) & 0xfffffffu; // @@PLATFORM_MAGIC(VMEM_ADDR_BITS)@@
    const bool vector_write = (state >> 56) & 1u; // @@PLATFORM_MAGIC(VMEM_ADDR_BITS)@@
    const bool vector_valid = (state >> 57) & 1u;
    const bool vector_ready = (state >> 58) & 1u;
    const bool dma_write = (state >> 59) & 1u;
    const bool dma_valid = (state >> 60) & 1u;
    const bool dma_ready = (state >> 61) & 1u;
    const bool vector_accepted = vector_valid && vector_ready;
    const bool dma_accepted = dma_valid && dma_ready;
    const bool same_address_hazard = (state >> 62) & 1u;
    const bool write_write_hazard = (state >> 63) & 1u;

    SliceStats& stats = stats_[index];
    if(vector_accepted) {
      if(vector_write) {
        stats.vector_writes++;
      } else {
        stats.vector_reads++;
      }
    }
    if(vector_valid && !vector_ready) {
      stats.vector_stalls++;
    }
    if(dma_accepted) {
      if(dma_write) {
        stats.dma_writes++;
      } else {
        stats.dma_reads++;
      }
    }
    if(dma_valid && !dma_ready) {
      stats.dma_stalls++;
    }
    if(same_address_hazard) {
      stats.same_address_hazards++;
    }
    if(write_write_hazard) {
      stats.write_write_hazards++;
    }

    if(vector_valid) {
      write_event(cycle, marker, index, "vector",
                  vector_write ? "write" : "read",
                  vector_addr, vector_accepted,
                  !vector_ready, same_address_hazard, write_write_hazard);
    }
    if(dma_valid) {
      write_event(cycle, marker, index, "dma",
                  dma_write ? "write" : "read",
                  dma_addr, dma_accepted,
                  !dma_ready, same_address_hazard, write_write_hazard);
    }
#else
    (void)cycle; (void)marker; (void)index; (void)slice;
#endif
  }

  void write_event(uint64_t cycle,
                   uint32_t marker,
                   unsigned int slice,
                   const char* port,
                   const char* operation,
                   uint32_t address,
                   bool accepted,
                   bool stalled,
                   bool same_address_hazard,
                   bool write_write_hazard) {
    events_ << "higgs-vmem-trace-v1," << cycle << ",0x" << std::hex
            << marker << std::dec << ',' << slice << ',' << port << ','
            << operation << ',' << address << ',' << accepted << ','
            << stalled << ',' << same_address_hazard << ','
            << write_write_hazard << '\n';
  }

  bool enabled_;
  bool active_;
  uint32_t start_marker_;
  uint32_t end_marker_;
  uint64_t active_cycles_;
  std::array<SliceStats, 16> stats_;
  std::ofstream events_;
  std::string summary_path_;
};

#endif
