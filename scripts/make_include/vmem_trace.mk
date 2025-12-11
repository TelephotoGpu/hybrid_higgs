# Include after tb_common.mk in tests that use inc/vmem_access_trace.hpp.
# VMEM_TRACE=1 (default) compiles the VMEM trace logic into the verilated model
# (HIGGS_VMEM_TRACE) and the C++ sampler, and the tracer is on at runtime.
# VMEM_TRACE=0 compiles it out entirely. Other tests never include this file,
# so their models carry no trace logic.
VMEM_TRACE ?= 1
ifneq ($(VMEM_TRACE),0)
VER_FLAGS += -DHIGGS_VMEM_TRACE
ADDCFLAGS += -CFLAGS -DHIGGS_VMEM_TRACE
endif

# Switching the knob invalidates the verilated model. This runs while the
# makefile is parsed, before make decides what is up to date.
VMEM_TRACE_STAMP := .vmem_trace_$(if $(filter 0,$(VMEM_TRACE)),off,on)
ifeq ($(wildcard $(VMEM_TRACE_STAMP)),)
$(shell rm -rf .vmem_trace_on .vmem_trace_off obj_dir; touch $(VMEM_TRACE_STAMP))
endif

# Summarise the trace after a compare, when one was produced.
define vmem_trace_analyze
@if [ -f $(ARTIFACT_DIR)/vmem_trace.csv ]; then \
	  $(PYTHON) ../analyze_vmem_trace.py \
	    --trace $(ARTIFACT_DIR)/vmem_trace.csv \
	    --summary $(ARTIFACT_DIR)/vmem_summary.csv --fft-length $(1) \
	    --output $(ARTIFACT_DIR)/vmem_analysis.csv; \
	fi
endef
