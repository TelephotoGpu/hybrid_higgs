# 512-point IFFT C library test

This test runs the standalone C implementation in
`libs/riscv-baseband/c/inc/ifft_512_3914.h` on CS20 and compares all 512
packed complex output words with the Python model in
`test_fft_model_equivalence/fft_model/ifft512.py`.

```sh
make equivalence VECTOR=random_low SEED=512 TOLERANCE_LSB=0
make regression
```

The C API follows the existing header-only transform style:

```c
ifft512_t plan = get_ifft512_plan(input_row, output_row);
ifft_512_run(&plan);
```

IFFT512 implements the exact fixed-point identity

```text
IFFT512(x) = FFT512(x[-n mod 512])
```

The inverse-specific work is limited to an input-layout pass that materializes
`x[-n mod 512]` in the FFT512 copy workspace. The first 256 words are stored in
their natural banks and the second 256 words are shifted by eight banks. This
preserves the bank-disjoint operand layout required by the forward radix-2
transaction, so IFFT512 then runs the identical optimized FFT512 radix-2 and
native radix-4 schedule.

All eight regression vectors pass at `TOLERANCE_LSB=0`. The complete timed
transform takes **2,116 cycles**, or **4.13 cycles per point**, on every
regression vector. This is 85 cycles longer than FFT512, with the difference
coming from the negated-order input materialization. The result is the
unnormalized inverse DFT with overall gain 1/32, equivalent to thirty-two times
a conventionally normalized 512-point IFFT. The caller's input is preserved;
internal static VMEM workspaces are reused by each transform.
