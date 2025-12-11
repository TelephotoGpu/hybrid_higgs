# Higgs 1024-point FFT model equivalence

This test derives from `../test_fft_lib_1` but replaces its aggregate firmware
pass word with a canonical 1024-word stimulus, complete VMEM input/output
capture, and component-by-component comparison against a maintained Python
fixed-point model.

## Commands

```sh
# One directed vector, including Verilator compilation
make equivalence VECTOR=impulse_real_0 TOLERANCE_LSB=0

# Compare the same capture with the recovered Zn radix-4 model
make compare_only MODEL=zn ARTIFACT_DIR=artifacts/impulse_real_0 \
  TOLERANCE_LSB=0

# Reuse the compiled Verilator model for the complete deterministic suite
make regression

# Python packing, arithmetic, capture-validation, stale-artifact, ordering,
# and tolerance-boundary tests
make unit
```

Artifacts are recreated under `artifacts/<vector>/`. `capture.csv` uses schema
`higgs-fft-capture-v1` and records vector, seed, configuration, ordering, DMA
addresses, sample index, packed words, and decoded signed components. Missing,
short, reordered, stale, malformed, timed-out, or firmware-failed captures
cause a nonzero exit.

`MODEL=rtl` selects the model derived directly from the current RTL and is the
default. `MODEL=zn` selects the independently structured Python 3 adaptation
of the historical Zn fixed-point radix-4 model.

`fft_model/fft512.py` provides a Python-only 512-point extension. Since 512 is
`2 * 4^4`, it uses a mixed-radix DIT schedule with one radix-2 stage followed
by four radix-4 stages and the corresponding mixed-radix input permutation.
It intentionally has no Verilator, firmware, RTL, or Verilog integration.

## Numeric contract

- Length: 1024, forward FFT, radix-4 DIT, five stages.
- Input/output order: natural order. The model explicitly performs the
  five-digit base-4 input permutation used by the hardware schedule.
- Packed word: signed real in bits 15:0 and signed imaginary in bits 31:16.
- Twiddles: signed Q2.14, quantized by nearest integer, negative sine for the
  forward transform.
- Datapath: four complex products feed the radix-4 butterfly. Each stage then
  uses barrel-shift configuration `0x0f`, which selects a 15-bit arithmetic
  shift, discarded-bit rounding, and signed 16-bit saturation. This produces
  an overall gain of 1/32, not NumPy's unscaled forward-FFT gain.
- The firmware's working input is mutated by the FFT reorder. Firmware
  therefore writes the same canonical words to a separate capture allocation
  before execution; the comparator proves this immutable capture equals the
  generated stimulus before checking output.

The current measured tolerance is **0 LSB** for all regression vectors. The
comparator accepts at most 3 LSB only when explicitly requested and reports
exact and tolerated components separately.

## Vectors and configuration scope

`make regression` covers zeros; real and imaginary impulses at zero and a
nonzero index; positive/negative DC; positive/negative bin-7 tones; alternating
signed patterns; seeded low-level and bounded random inputs; a repeated
back-to-back random transform; and the three legacy input arrays from
`fft_1024_3914.h`. Random seed `123` is recorded in every capture.

The maintained scope is the configuration used by `fft_1024_3914.h`:
`config_word_cmul_rx4_0f`. Other modular/per-stage barrel-shift profiles are
not selected by this library path and are not claimed by this test.

## Historical provenance

Useful evidence was:

- `scripts/demod_file.py`: floating NumPy FFT/demodulation
  experiment and direct evidence for signed 16-bit real-low/imag-high packing.
- `scripts/convert_sc.py`: 1024-bin subcarrier-order helper,
  not FFT arithmetic.
- `sim/verilator/test_dyn_fft_1/eq.py`: explicitly scratch
  NumPy/equalization analysis, not a bit-accurate FFT.

Those files had local plotting/Sigmath dependencies; none implemented the
processor's fixed-point radix-4 pipeline. `fft_model/packing.py` preserves
the directly evidenced packed representation, while `fft_model/fixed.py` is a
new minimal implementation based on `fft_1024_3914.h`,
`config_word_cmul_rx4_0f.h`, and the RTL in
`libs/q-engine/piston/hdl/{bs_dat_2_1.v,round_sat_dat_1_1.v,piston.v}`.

An additional custom model was subsequently recovered.

Only the self-contained arithmetic needed here was referenced for
`fft_model/zn_radix4.py`. The historical comment identifying Q14 twiddles and
shift-15 stages was selected to match `config_word_cmul_rx4_0f`; its rounding
expression was made explicit using the directly verified RTL rule to remove
Python 2/3 `round()` ambiguity.

`fixtures/legacy_vectors.json` is a tracked canonical import of the three
legacy inputs. `tools/import_legacy_vectors.py` records the reproducible
one-time import procedure; normal tests consume JSON and never parse C arrays.

## Reproduced baseline

At repository (`master`, initially clean),
`make test` in `../test_fft_lib_1` passed with
ring output ending in `0x0000000f`. The environment was Python 3.12.3, GCC
13.3.0, and Verilator 4.016. NumPy was not installed and is not required.
The baseline firmware is the CS20 override in that test, includes
`fft_1024_3914.h`, boots `Vtb_higgs_top`, and previously checked only the
firmware's tolerance-9 expected arrays plus aggregate ringbus status.
