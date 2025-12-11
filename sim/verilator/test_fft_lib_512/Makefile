HIGGS_ROOT=../../..

OVERRIDE_CS20_C=1
TB_USE_CS20=1

EXTRA_CPP_FILES=$(RISCV_BASEBAND_REPO)/c/inc/feedback_bus.c

HIGGS_TEST_DIR=.
include $(HIGGS_ROOT)/scripts/make_include/tb_common.mk
include $(HIGGS_ROOT)/scripts/make_include/vmem_trace.mk

PYTHON ?= python3
ARTIFACT_DIR ?= artifacts/current
VECTOR ?= random_low
SEED ?= 512
TOLERANCE_LSB ?= 0
MAX_SIM_TICKS ?= 500000
TRACE_FFT512 ?= 0
STAGE2_CAPTURE ?= 0
STAGE1_CAPTURE ?= 0
NATIVE_STAGE2 ?= 1

.NOTPARALLEL:

.PHONY: generate equivalence compare compare_only capture_only regression trace \
	stage1_capture stage2_capture stage2_compare

generate:
	$(PYTHON) generate.py --vector $(VECTOR) --seed $(SEED)
	@if [ "$(TRACE_FFT512)" = "1" ]; then \
	  printf '%s\n' '#define TRACE_FFT_512_PHASES' > generated/trace_config.h; \
	else \
	  : > generated/trace_config.h; \
	fi
	@if [ "$(STAGE2_CAPTURE)" = "1" ]; then \
	  printf '%s\n' '#define CAPTURE_FFT512_STAGE2' >> generated/trace_config.h; \
	fi
	@if [ "$(STAGE1_CAPTURE)" = "1" ]; then \
	  printf '%s\n' '#define CAPTURE_FFT512_STAGE1' >> generated/trace_config.h; \
	fi
	@if [ "$(NATIVE_STAGE2)" = "1" ]; then \
	  printf '%s\n' '#define FFT512_EXPERIMENTAL_NATIVE_STAGE2' >> generated/trace_config.h; \
	else \
	  printf '%s\n' '#define FFT512_LEGACY_STAGE2' >> generated/trace_config.h; \
	fi
	rm -rf override/fpgas/cs/cs20/c/build

compilehex: generate
verilate: compilehex
obj_dir/Vtb_higgs_top__Syms.h: verilate
verilator_parse_syms: verilate
compile: verilator_parse_syms

run: compile
	$(MAKE) capture_only

capture_only:
	rm -rf $(ARTIFACT_DIR)
	mkdir -p $(ARTIFACT_DIR)
	FFT_ARTIFACT_DIR=$(ARTIFACT_DIR) FFT_VECTOR=$(VECTOR) FFT_SEED=$(SEED) \
	  FFT_MAX_SIM_TICKS=$(MAX_SIM_TICKS) ./obj_dir/$(VER_BINARY)

compare: run

compare_only:
	$(PYTHON) compare.py --stimulus generated/stimulus.json \
	  --capture $(ARTIFACT_DIR)/capture.csv --tolerance $(TOLERANCE_LSB)

compare: compare_only
	$(call vmem_trace_analyze,512)

equivalence:
	$(MAKE) cleanall
	$(MAKE) compare

trace:
	$(MAKE) cleanall compare VMEM_TRACE=1 TRACE_FFT512=1

stage2_capture:
	$(MAKE) cleanall run STAGE2_CAPTURE=1 NATIVE_STAGE2=$(NATIVE_STAGE2)

stage1_capture:
	$(MAKE) cleanall run STAGE1_CAPTURE=1 NATIVE_STAGE2=$(NATIVE_STAGE2)

stage2_compare:
	$(PYTHON) compare_stage2.py --reference $(REFERENCE) \
	  --capture $(ARTIFACT_DIR)/capture.csv

regression: compile
	@set -e; \
	for vector in zeros impulse_real_0 impulse_real_17 dc dc_full random_low random_bounded random_full; do \
	  echo "=== $$vector ==="; \
	  $(MAKE) generate compilehex capture_only compare_only VECTOR=$$vector \
	    SEED=512 ARTIFACT_DIR=artifacts/$$vector TOLERANCE_LSB=0; \
	done

test_dependencies: cleanall generate compilehex verilate verilator_parse_syms compile run compare

test_post_check: compare_only
