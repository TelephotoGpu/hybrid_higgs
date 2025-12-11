# 256-point FFT C library test

This test runs the standalone C implementation in
`libs/riscv-baseband/c/inc/fft_256_3914.h` on CS20 and compares all 256 packed
complex output words with the Python model in
`test_fft_model_equivalence/fft_model/fft256.py`.

```sh
make equivalence VECTOR=random_low SEED=256 TOLERANCE_LSB=0
make stage_regression
make regression
```

`stage_regression` stops after each of the four radix-4 stages and compares its
256-word VMEM result with the matching intermediate Python model output. This
keeps q-engine address, lane-permutation, and twiddle-row errors isolated to
one stage.

The C API follows the existing 1024-point header-only style:

```c
fft256_t plan = get_fft256_plan(input_row, output_row);
fft_256_run(&plan);
```

Input and output must occupy distinct VMEM allocations. The implementation is
a q-engine vector-instruction schedule for a forward four-stage radix-4 DIT
transform. All butterfly arithmetic, Q14 complex multiplication, 36-bit
intermediate saturation, shift-15 rounding, and signed 16-bit output
saturation are performed by q-engine. Q-engine memory-address permutations
perform the base-4 ordering and all inter-stage layout conversion; scalar CS20
code does not reorder, pack, or scatter samples. Output is in natural order
with an overall gain of 1/16. The 64-row input allocation is reused for the
first three stage outputs, so it is destroyed by the transform.

For `random_low`, seed 256, the original scalar-mediated implementation took
74,370 `TIMER_VALUE` cycles. The q-engine-native schedule takes 918
uninstrumented cycles and remains exact at 0 LSB tolerance, an 81.0x speedup
(98.8% fewer cycles). It is 1,822 cycles faster than the current 2,740-cycle
FFT1024 schedule. At 3.59 cycles per point, it is 106 cycles below the
1,024-cycle real-time ceiling of four cycles per point.

The instrumented phase breakdown is:

| Phase | Cycles |
|---|---:|
| Input low-order-to-skew layout | 55 |
| Stage 0 | 216 |
| Stage 1 | 90 |
| Stage 2 | 218 |
| Stage-2-to-3 skew layout | 81 |
| Stage 3 | 195 |
| Output skew-to-low-order layout | 52 |
| **Instrumented transform** | **969** |

The fixed 16-row input and output layouts use specialized unrolled schedules
instead of parameterized scalar loops. Their stores prepare the following
address where possible, and row-boundary corrections are folded into the store
increments. Stage 0 folds two required bank-address rotations into its
q-engine load and store instructions. It now primes four butterflies before
issuing any stores, overlaps the next twelve loads with the four delayed
stores, and drains the final four stores. This removes the per-butterfly
result wait and reduces the phase from 301 to 216 cycles.
Stage 1 preloads its twiddle and permuted input/output address vectors, primes
four q-engine butterflies, overlaps the next twelve butterflies with stores,
and drains the final four stores; its instrumented phase takes 90 cycles
instead of 321. The span-64 stage primes four q-engine loads, overlaps the
following loads with stores, and drains the final four stores using the
FFT1024 stage-2 pipeline.
Its four input groups share one continuous permutation pipeline instead of
priming and draining four separate 4-row conversions; the instrumented stage-2
phase takes 218 cycles instead of 524.
The stage-2 output remains in q-engine skew order and a single pipelined
skew-to-skew pass prepares stage 3, avoiding a redundant skew-to-natural then
natural-to-skew round trip. Its fixed transpose is explicitly unrolled, and
each store prepares the next address. The span-256 stage folds address
rotations into the q-engine load/store operations, preloads its input/output
base rows, and advances its twiddle address as part of the twiddle load. Its
input and output base registers carry the changing skew offsets directly,
removing two intermediate address adds from every butterfly row. The unused
final group rotation and output address update are also omitted. It primes four
butterflies, retains their output address vectors in four registers, overlaps
the following twelve loads with delayed stores, and drains the four saved
addresses. Together these changes reduce stage 3 from 565 to 195 cycles
without changing its memory layout.

Creating the plan takes about 10,370 cycles because it generates and writes
all 352 VMEM twiddle words; a plan should therefore be reused across
transforms. Plan creation plus one uninstrumented transform takes about 11,289
cycles.
Separate timers bracket
`get_fft256_plan` and `fft_256_run_stages`; the testbench reads both deltas
directly from CS20 instruction memory and writes
`artifacts/<run>/performance.csv`, so ringbus serialization is excluded.
With `RECORD_FFT_256_EXECUTION_TIME`, x3 emits `0xf256c001` followed by the
cycle count. The firmware brackets the call with `0xdead0000` and
`0xdeadffff`.

Defining `RECORD_FFT_256_STAGE_TIMES` records seven phases. After each phase,
x3 is set to `0xf2565100 | phase_index` and x4 is set to that phase's timer
delta. The Verilator harness also writes the mirrored VMEM values to
`artifacts/<run>/stage_performance.csv`. The phase timers add instrumentation
overhead, so use the ordinary transform timer for uninstrumented total cost.
The timer reads include compiler memory barriers so the start read cannot be
moved after the q-engine operations it is intended to measure.

The Verilator test has a default 200,000-tick completion bound. Override it
with `MAX_SIM_TICKS=<ticks>` when debugging an intentionally longer run.

VMEM instrumentation is on by default in the FFT tests (256, 512 and
`test_fft_model_equivalence`) and `make compare` summarises it automatically.
`make VMEM_TRACE=0 ...` compiles it out of the verilated model entirely (the
`HIGGS_VMEM_TRACE` macro in `memory_slice.v`); at runtime `VMEM_TRACE=0` in the
environment only disables sampling. Other tests never define the macro, so
their models carry no trace logic. Switching the knob rebuilds the model
automatically. `make trace` forces a clean traced run. It writes
`vmem_trace.csv` with every accepted or stalled vector/DMA access for all
16 physical memory slices, `vmem_summary.csv` with per-slice counters, and
`vmem_analysis.csv` with access density and idle-gap summaries. A conflict is
reported only when both dual-port requests target the same slice address and
at least one request is a write; simultaneous accesses to different addresses
are legal dual-port activity. The trace is a Verilator-only diagnostic and
does not change synthesized hardware.

For `random_low`, seed 256, the current traces show:

| Transform | Active cycles | VMEM access cycles | Accesses/sample | Issue utilization | Longest idle gap |
|---|---:|---:|---:|---:|---:|
| FFT256 | 1,005 | 325 | 1.270 | 32.3% | 19 |
| FFT1024 | 2,994 | 1,352 | 1.320 | 45.2% | 25 |

Both transforms have zero vector stalls, zero same-address hazards, and exactly
balanced access counts across all 16 slices. This means skewed layouts are
successfully making the issued operations conflict-free; the remaining FFT256
headroom is still limited by idle issue time rather than VMEM contention.
Approximate phase-marker utilization is 25.0% for stage 0, 50.6% for stage 1,
38.5% for stage 2, and 23.5% for stage 3. Address/rotation scheduling remains
a stronger optimization target than conflict handling. The
input, inter-stage, and output layout windows are 63.4%, 36.8%, and 55.3%
utilized after specializing and unrolling them. Marker windows include
q-engine pipeline drain into the next window and are intended for comparative
diagnosis, not replacement timing.

The new library does not alter or modularize `fft_1024_3914.h`.
