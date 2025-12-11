HIGGS_ROOT=../../..

OVERRIDE_CS20_C=1
TB_USE_CS20=1

EXTRA_CPP_FILES=$(RISCV_BASEBAND_REPO)/c/inc/feedback_bus.c

HIGGS_TEST_DIR=.
include $(HIGGS_ROOT)/scripts/make_include/tb_common.mk
include $(HIGGS_ROOT)/scripts/make_include/vmem_trace.mk

PYTHON ?= python3
ARTIFACT_DIR ?= artifacts/current
VECTOR ?= impulse_real_0
SEED ?= 1
TOLERANCE_LSB ?= 3
MODEL ?= rtl

.NOTPARALLEL:

# numpy.fft comparison of the Python models (no simulation needed)
NUMPY_CASES_ALL = fft64 fft256 fft512 fft1024 ifft64 ifft256 ifft512 ifft1024
NUMPY_TARGETS = $(addprefix numpy_,$(NUMPY_CASES_ALL))

numpy_compare:
	$(PYTHON) -m unittest tests.test_numpy_reference -v

numpy_fft:
	NUMPY_CASES=fft64,fft256,fft512,fft1024 $(PYTHON) -m unittest tests.test_numpy_reference -v

numpy_ifft:
	NUMPY_CASES=ifft64,ifft256,ifft512,ifft1024 $(PYTHON) -m unittest tests.test_numpy_reference -v

$(NUMPY_TARGETS): numpy_%:
	NUMPY_CASES=$* $(PYTHON) -m unittest tests.test_numpy_reference -v

.PHONY: numpy_compare numpy_fft numpy_ifft $(NUMPY_TARGETS) generate equivalence unit compare compare_only regression capture_only trace

generate:
	$(PYTHON) -m fft_model.generate --vector $(VECTOR) --seed $(SEED) --output generated/stimulus.json --header generated/stimulus.h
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
	FFT_ARTIFACT_DIR=$(ARTIFACT_DIR) FFT_VECTOR=$(VECTOR) FFT_SEED=$(SEED) ./obj_dir/$(VER_BINARY)

compare: run

compare_only:
	$(PYTHON) -m fft_model.compare --stimulus generated/stimulus.json --capture $(ARTIFACT_DIR)/capture.csv --tolerance $(TOLERANCE_LSB) --model $(MODEL)

compare: compare_only
	$(call vmem_trace_analyze,1024)

unit:
	$(PYTHON) -m unittest discover -s tests -v

equivalence:
	$(MAKE) cleanall
	$(MAKE) compare unit

trace:
	$(MAKE) cleanall compare VMEM_TRACE=1

regression: unit
	@set -e; \
	for vector in zeros impulse_real_0 impulse_imag_0 impulse_real_17 dc_positive dc_negative tone_pos_7 tone_neg_7 alternating random_low random_bounded random_low_back_to_back legacy_first legacy_second legacy_third; do \
	  echo "=== $$vector ==="; \
	  $(MAKE) generate compilehex capture_only compare_only VECTOR=$$vector SEED=123 ARTIFACT_DIR=artifacts/$$vector TOLERANCE_LSB=0; \
	done

test_dependencies: cleanall generate compilehex verilate verilator_parse_syms compile run compare unit

test_post_check: compare_only unit
