# 512-point FFT C library test

This test runs the standalone C implementation in
`libs/riscv-baseband/c/inc/fft_512_3914.h` on CS20 and compares all 512 packed
complex output words with the Python model in
`test_fft_model_equivalence/fft_model/fft512.py`.

```sh
make equivalence VECTOR=random_low SEED=512 TOLERANCE_LSB=0
make regression
make trace VECTOR=random_low ARTIFACT_DIR=artifacts/trace
make stage1_capture ARTIFACT_DIR=artifacts/stage1
make stage2_capture ARTIFACT_DIR=artifacts/stage2
```

The native stage-1/stage-2 layout is the default. Set `NATIVE_STAGE2=0` in
this test, or define `FFT512_LEGACY_STAGE2` for a library build, to run the
legacy transpose-based schedule.

The stage capture targets stop after the selected boundary and write the even
branch followed by the odd branch to `capture.csv`. Stage 2 is captured in the
layout consumed by stage 3. Compare two stage-2 implementations exactly with:

```sh
make stage2_compare \
  REFERENCE=artifacts/stage2-reference/capture.csv \
  ARTIFACT_DIR=artifacts/stage2-candidate
```

The C API follows the existing 1024-point header-only style:

```c
fft512_t plan = get_fft512_plan(input_row, output_row);
fft_512_run(&plan);
```

Input and output must occupy distinct VMEM allocations. The implementation
uses the exact mixed-radix identity

```text
FFT512(x)[2k]     = FFT256(x[n] + x[n + 256])[k]
FFT512(x)[2k + 1] = odd-twiddle FFT256(x[n] - x[n + 256])[k]
```

with the q-engine's shift-15 rounding applied at the radix-2 split and after
each of the four radix-4 stages. The even branch reuses the optimized FFT256
kernel. The odd branch uses the same address schedule with FFT512-specific
twiddles, preserving the Python model's staged fixed-point arithmetic exactly.

The radix-2 split stores q-engine results in a packed intermediate layout and
fuses adjacent chunk drains and primes into one continuous schedule. Radix-4
stage 0 gathers directly from that layout, avoiding separate even and odd
branch input transposes. Native stage 1 preserves complete four-lane radix-4
butterflies while regrouping transactions for stage 2. Native stage 2 writes
the layout consumed by stage 3 directly, removing both stage-2 input-skew
passes and the stage-2-to-stage-3 transpose. The even/odd boundaries in stages
1 and 3 are also fused, and stage 2 reuses the even branch's advanced input
addresses for the odd branch.

Plan creation generates immutable gather/store address vectors and twiddles
outside the timed transform. The final layout uses eight initial address
patterns, loads four of them, derives four more with a shared row delta, and
then uses a reusable rotate-and-delta recurrence instead of loading all 32
vectors independently. Address rotations are issued with the corresponding
VMEM loads rather than in separate vector instructions.

`make trace` records accepted VMEM operations and summarizes issue density,
idle gaps, stalls, and hazards. The current trace confirms that optimization
is limited by issue spacing rather than physical VMEM contention:

| Phase | Active cycles | VMEM access cycles | Issue utilization | Longest idle gap |
| --- | ---: | ---: | ---: | ---: |
| Radix-2 | 441 | 195 | 44.2% | 25 |
| Direct stage 0 | 354 | 111 | 31.4% | 11 |
| Stage 1 | 209 | 90 | 43.1% | 20 |
| Stage 2 | 306 | 105 | 34.3% | 41 |
| Stage 3 branches | 377 | 94 | 24.9% | 14 |
| Odd output shift | 56 | 30 | 53.6% | 4 |
| Final layout | 194 | 72 | 37.1% | 14 |

The trace reports zero vector stalls and zero same-address or write/write
hazards. The remaining idle gaps are issue-scheduling gaps rather than physical
VMEM contention.

All eight regression vectors pass at `TOLERANCE_LSB=0`. The complete timed
transform takes **2,031 cycles**, or **3.97 cycles per point**, on the
`random_low` equivalence vector. Output is natural order with overall gain
1/32. The caller's input is preserved; internal static VMEM workspaces are
destroyed and reused by each transform.
