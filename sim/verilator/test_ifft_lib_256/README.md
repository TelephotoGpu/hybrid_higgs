# 256-point IFFT C library test

This test runs the standalone C implementation in
`libs/riscv-baseband/c/inc/ifft_256_3914.h` on CS20 and compares all 256
packed complex output words with the Python model in
`test_fft_model_equivalence/fft_model/ifft256.py`.

```sh
make equivalence VECTOR=random_low SEED=256 TOLERANCE_LSB=0
make regression
```

The complete transform takes **1,001 cycles**, or **3.91 cycles per point**,
on the current Verilated CS20 model. This is 23 cycles below the 1,024-cycle
real-time ceiling used for FFT256.

The C API follows the existing header-only transform style:

```c
ifft256_t plan = get_ifft256_plan(input_row, output_row);
ifft_256_run(&plan);
```

Input and output must occupy distinct 1,024-word VMEM allocations. The
q-engine first gathers `input[-n mod 256]` into the output allocation with a
conflict-free 16-lane permutation, then runs the optimized FFT256 pipeline
in-place there. Reversing before the FFT is required for exact fixed-point
equivalence: reversing a completed FFT is mathematically equivalent but can
round differently at intermediate radix-4 stages.

The IFFT reuses FFT256's specialized layouts, merged address updates, and
four-deep prime/overlap/drain butterfly schedules. Scalar CS20 code no longer
reorders, packs, or scatters transform data. `artifacts/<vector>/performance.csv`
records the complete transform time, including the input index-negation pass.

The result is the unnormalized inverse DFT with overall gain 1/16, equivalent
to sixteen times a conventionally normalized 256-point IFFT. The input
allocation is preserved; the output allocation is used as in-place workspace
and contains the final result.
