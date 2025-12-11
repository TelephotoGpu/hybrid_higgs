# 1024-point IFFT C library test

This test runs the standalone C implementation in
`libs/riscv-baseband/c/inc/ifft_1024_3914.h` on CS20 and compares all 1024
packed complex output words with the Python model in
`test_fft_model_equivalence/fft_model/ifft1024.py`.

```sh
make equivalence VECTOR=random_low SEED=1024 TOLERANCE_LSB=0
make regression
```

The complete transform takes **2,771 cycles**, or **2.71 cycles per point**,
on the current Verilated CS20 model. This is 15,451 cycles faster than the
original 18,222-cycle implementation, only 31 cycles slower than FFT1024, and
1,325 cycles below a four-cycles-per-point real-time ceiling.

The C API follows the existing header-only transform style:

```c
ifft1024_t plan = get_ifft1024_plan(input_row, output_row);
ifft_1024_run(&plan);
```

Input and output must occupy distinct 1,024-word VMEM allocations. The
implementation is a direct copy of the FFT1024 flow. Its first
low-order-to-skew-one-plus layout is replaced by a fixed, fully unrolled
q-engine gather that simultaneously applies `input[-n mod 1024]`. The reorder,
five radix-4 stages, twiddle tables, and final layout otherwise follow
FFT1024 directly.

The forward twiddle tables are intentionally retained. Conjugating only the
twiddles produced a 2,743-cycle transform, but it did not implement an exact
IFFT because the datapath's radix-4 butterfly has a fixed forward output
ordering. Merging index negation into FFT1024's first layout preserves the
existing bit-accurate fixed-point IFFT definition without adding a separate
memory pass. `artifacts/<vector>/performance.csv` records the complete time.

The result is the unnormalized inverse DFT with overall gain 1/32, equivalent
to thirty-two times a conventionally normalized 1024-point IFFT. The input
allocation is workspace and is destroyed; the output allocation contains the
final result.
