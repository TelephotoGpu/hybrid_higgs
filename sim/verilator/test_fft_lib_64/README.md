# 64-point FFT C library test

This test runs the standalone C implementation in
`libs/riscv-baseband/c/inc/fft_64_3914.h` on CS20 and compares all 64 packed
complex output words with the Python model in
`test_fft_model_equivalence/fft_model/fft64.py`.

```sh
make equivalence VECTOR=random_low SEED=64 TOLERANCE_LSB=0
make regression
```

The C API follows the existing header-only FFT style:

```c
fft64_t plan = get_fft64_plan(input_row, output_row);
fft_64_run(&plan);
```

Input and output must occupy distinct VMEM allocations. The implementation is
a q-engine vector-instruction schedule for a forward three-stage radix-4 DIT
transform. All butterfly arithmetic, Q14 complex multiplication, 36-bit
intermediate saturation, shift-15 rounding, and signed 16-bit output
saturation are performed by q-engine.

The native four-row schedule merges the base-4 reorder into the first
conflict-free gather, writes the middle stages directly into their required
skewed layouts, and returns the final stage to natural order without scalar
packing or scattering. Immutable address-delta masks are loaded by
`get_fft64_plan`; the plan remains reusable because the transform preserves
their reserved vector registers.

The complete transform takes **240 cycles**, or **3.75 cycles per point**, in
the Verilated CS20 model. Output has an overall gain of 1/8. The input
allocation is workspace and is destroyed by the transform.
