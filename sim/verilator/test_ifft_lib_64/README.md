# 64-point IFFT C library test

This test runs the standalone C implementation in
`libs/riscv-baseband/c/inc/ifft_64_3914.h` on CS20 and compares all 64 packed
complex output words with the Python model in
`test_fft_model_equivalence/fft_model/ifft64.py`.

```sh
make equivalence VECTOR=random_low SEED=64 TOLERANCE_LSB=0
make regression
```

The C API follows the existing header-only transform style:

```c
ifft64_t plan = get_ifft64_plan(input_row, output_row);
ifft_64_run(&plan);
```

Input and output must occupy distinct VMEM allocations. The q-engine schedule
uses the FFT64 native four-row implementation. It merges index negation
directly into the first conflict-free gather, then executes the same three
forward radix-4 stages. This preserves the historical fixed-point identity
`IFFT64(x) = FFT64(x[-n mod 64])` without a separate reversal pass. All
butterfly arithmetic, Q14 complex multiplication, 36-bit intermediate
saturation, shift-15 rounding, and signed 16-bit output saturation are
performed by q-engine.

The result is the unnormalized inverse DFT with overall gain 1/8, equivalent
to eight times a conventionally normalized 64-point IFFT. The complete
transform takes **249 cycles**, or **3.89 cycles per point**, in the Verilated
CS20 model. The input allocation is workspace and is destroyed by the
transform.
