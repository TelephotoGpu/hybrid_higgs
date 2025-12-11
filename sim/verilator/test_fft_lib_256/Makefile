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
SEED ?= 256
TOLERANCE_LSB ?= 0
MAX_SIM_TICKS ?= 200000
STAGES ?= 4

.NOTPARALLEL:

.PHONY: generate equivalence compare compare_only capture_only regression \
	stage_regression trace

generate:
	$(PYTHON) generate.py --vector $(VECTOR) --seed $(SEED) --stages $(STAGES)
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
	  FFT_STAGES=$(STAGES) FFT_MAX_SIM_TICKS=$(MAX_SIM_TICKS) \
	  ./obj_dir/$(VER_BINARY)

compare: run

compare_only:
	$(PYTHON) compare.py --stimulus generated/stimulus.json \
	  --capture $(ARTIFACT_DIR)/capture.csv --tolerance $(TOLERANCE_LSB)

compare: compare_only
	$(call vmem_trace_analyze,256)

equivalence:
	$(MAKE) cleanall
	$(MAKE) compare

trace:
	$(MAKE) cleanall compare VMEM_TRACE=1

regression: compile
	@set -e; \
	for vector in zeros impulse_real_0 impulse_real_17 dc dc_full random_low random_bounded random_full; do \
	  echo "=== $$vector ==="; \
	  $(MAKE) generate compilehex capture_only compare_only VECTOR=$$vector \
	    SEED=256 ARTIFACT_DIR=artifacts/$$vector TOLERANCE_LSB=0; \
	done

stage_regression:
	@set -e; \
	for stages in 1 2 3 4; do \
	  echo "=== FFT256 through stage $$stages ==="; \
	  $(MAKE) generate compilehex capture_only compare_only STAGES=$$stages \
	    VECTOR=random_low SEED=256 ARTIFACT_DIR=artifacts/stage_$$stages \
	    TOLERANCE_LSB=0; \
	done

test_dependencies: cleanall generate compilehex verilate verilator_parse_syms compile run compare

test_post_check: compare_only
