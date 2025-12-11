# 1024-point FFT C library test

This is the consistently named entry point for the existing bit-accurate
1024-point FFT regression in `../test_fft_model_equivalence`.

```sh
make equivalence VECTOR=random_low SEED=1024 TOLERANCE_LSB=0
make regression
make trace VECTOR=random_low SEED=256 ARTIFACT_DIR=artifacts/vmem_trace
```

The delegated test runs `fft_1024_3914.h` on CS20, captures all 1024 packed
complex output words, and compares them component by component with the Python
fixed-point model.

For `random_low`, seed 1024, plan creation takes 83 `TIMER_VALUE` cycles and
the FFT1024 transform takes 2,740 cycles, for a combined first-transform cost
of 2,823 cycles. The testbench reads both timer deltas directly from CS20
instruction memory and writes them to
`../test_fft_model_equivalence/artifacts/current/performance.csv`; ringbus and
capture time are excluded.

Defining `RECORD_FFT_1024_STAGE_TIMES` records input layout, reorder, five
radix-4 stages, and output layout separately. After each phase, x3 is set to
`0xf1025100 | phase_index` and x4 is set to the phase's `TIMER_VALUE` delta.
The Verilator harness mirrors these values into
`artifacts/current/stage_performance.csv`. Stage timing adds instrumentation
overhead and does not replace the uninstrumented 2,740-cycle transform total.

`make trace` enables transform-scoped VMEM instrumentation and writes
`vmem_trace.csv`, `vmem_summary.csv`, and `vmem_analysis.csv` under
`../test_fft_model_equivalence/artifacts/vmem_trace`. The trace records every
physical memory-slice access, response stall, and same-address dual-port write
hazard.
