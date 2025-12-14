# Q-engine and VMEM programming guide

This document describes the current 16-slice q-engine as implemented by the
Piston HDL and exercised by the CS20 FFT tests. It combines architectural facts
from the RTL with behavior verified in Verilator. Where older documentation or
generated headers disagree with the active implementation, the discrepancy is
called out explicitly.

The most useful source files are:

- `libs/q-engine/piston/hdl/vector_slice.v`
- `libs/q-engine/piston/hdl/memory_slice.v`
- `libs/q-engine/piston/hdl/perm_addr_dat_1_1.v`
- `libs/q-engine/piston/hdl/iperm_dat_2_1.v`
- `libs/q-engine/piston/hdl/operm_dat_2_1.v`
- `libs/riscv-baseband/c/inc/xbaseband.h`
- `libs/riscv-baseband/vector-memory.md`
- `libs/riscv-baseband/permutator.md`
- `sim/verilator/inc/vmem_access_trace.hpp`
- `sim/verilator/analyze_vmem_trace.py`
- `libs/riscv-baseband/c/inc/fft_256_3914.h`

## Mental model

A q-engine instruction is a bundle of two independent operations:

1. A vector-register operation such as `ADD`, `SUB`, `MV`, `ROL`, or `ROR`.
2. A K-path operation such as a VMEM load, VMEM store, datapath
   configuration load, or K15 transfer.

The vector operation and K operation are encoded in the same custom RISC-V
instruction and issue together. This is the central scheduling feature of the
machine. Useful address arithmetic or rotation should be paired with a memory
operation whenever their operands are compatible.

Each of the 16 vector slices owns one element of every vector register. A
logical vector register therefore contains 16 lanes. Neighbor connections
between slices implement `ROL` and `ROR`.

The K paths connect VMEM, the input and output permutation networks, scratch
storage, and the configured datapath. Loads feed a K register or datapath input;
stores consume a K register or datapath output.

## Instruction encoding

The custom instruction uses the RISC-V custom opcode `0x0b`.

| Bits | Field | Width |
|---|---|---:|
| 6:0 | custom opcode | 7 |
| 10:7 | vector destination `ds` | 4 |
| 14:11 | vector operation | 4 |
| 19:15 | scalar RISC-V source register | 5 |
| 23:20 | vector source `s2` | 4 |
| 27:24 | K operation | 4 |
| 31:28 | vector source/address `s1` | 4 |

The internal instruction stream also carries the selected 32-bit scalar
register value. `MVXV` uses this value to broadcast a scalar into all vector
lanes. Predicate bits are taken from that scalar value for ordinary vector
operations; `MVXV` is not suppressed by that predicate.

`xbaseband.h` generates combined macros for the useful Cartesian product of
vector and K operations. For example:

```c
ADD_LK9(V1, V1, V3, 0);
ROL_SK1(V0, V2, V0, 0);
MVXV_SK13(V2, next_address, V2);
```

The first source register, `s1`, is also the K-path address register. The
vector ALU result is written to `ds` after the instruction is accepted.
Therefore, when `ds == s1`, the K operation observes the old `s1` value while
the vector operation prepares the value for a later instruction.

This makes the following idioms valid and important:

```c
ADD_SK13(V2, V2, V3, 0);
```

stores through the current address in `V2`, then updates `V2` for the next
store.

```c
MVXV_SK13(V2, next_address, V2);
```

stores through the current address in `V2`, then replaces `V2` with
`next_address`.

## Vector operations

| Code | Operation | Meaning |
|---:|---|---|
| `0x0` | `NOP` | No vector-register write |
| `0x1` | `ADD` | Add the address fields independently |
| `0x2` | `SUB` | Subtract the address fields independently |
| `0x3` | `AND` | Bitwise AND |
| `0x4` | `OR` | Bitwise OR |
| `0x5` | `XOR` | Bitwise XOR |
| `0x6` | `MV` | Copy `s2` |
| `0x8` | `ROL` | Copy `s2` from the left neighboring slice |
| `0x9` | `ROR` | Copy `s2` from the right neighboring slice |
| `0xa` | `MV_X_V` / `MVXV` | Broadcast a scalar RISC-V value |
| `0xb` | `MV_K15_V` / `MVK15V` | Move the K15 receive value into a vector register |
| `0xf` | `MV_V_K15` / `MVVK15` | Send a vector-register value through K15 |

For the current Piston implementation, `ADD` and `SUB` operate separately on:

- bits 15:0, the bank-local word address (`VREG_BADDR_MASK`);
- bits 19:16, the permutation descriptor (`VREG_PERM_SHIFT`).

There is no carry or borrow between these fields. This is intentional: adding
an address increment can update the bank address and permutation descriptor as
two independent modular quantities.

The vector slice forwards a just-produced destination value when the following
instruction reads that register. Back-to-back dependent address operations are
therefore supported by the register-file bypass in `vector_slice.v`.

### Rotation direction

`ROL` takes the value from the left neighboring slice. `ROR` takes the value
from the right neighboring slice. A rotation changes the vector-register lane
placement; it does not perform arithmetic on the descriptor.

Rotations are frequently used on address vectors. Rotating an address vector
changes which physical slice receives each lane's bank address and permutation
descriptor. This is different from incrementing the permutation field.

## K operations

| Code | Name | Operation |
|---:|---|---|
| `0x0` | `KNOP` | No K-path transaction |
| `0x1` | `SK1` | Store datapath output K1 to VMEM |
| `0x5` | `SK13` | Store bypass value K13 to VMEM |
| `0x7` | `SK15` | Store K15 transmit value to VMEM |
| `0x8` | `LK8` | Load VMEM into datapath input K8 |
| `0x9` | `LK9` | Load VMEM into datapath input K9 |
| `0xd` | `LK13` | Load VMEM through the bypass path K13 |
| `0xe` | `LK14` | Load the datapath configuration word |
| `0xf` | `LK15` | Load VMEM into the K15 receive path |

The common radix-4 configuration uses K8 and K9 as datapath inputs and K1 as
the result stream. K13 is the raw memory-to-memory bypass used by layout and
transpose passes. K14 configures the datapath. K15 bridges VMEM and the vector
register file.

The K-path operation is not a side effect that happens after the vector
operation. It is part of the same issued instruction and uses `s1` as it
existed when the instruction was accepted.

## Datapath configuration word (K14)

`LK14` loads a 512-bit row. The datapath consumes 328 of those bits, packed
LSB first (the generator's `deconcat` node in `piston.v` is authoritative):

| Bits | Field |
| --- | --- |
| 0-127 | 8 complex-multiply units, 16 bits each (function select) |
| 128-159 | 16 radix-4 bypass selectors, 2 bits each (`0x5555` = radix-4 on, 0 = bypass) |
| 160-287 | 16 barrel-shift bytes |
| 288, 296 | K8 and K9 funnel mode |
| 304 | K1 defunnel mode |
| 312-319 | unused |
| 320-327 | argmax control byte |

`libs/q-engine/piston/lib/constants.js` (`datapath`) describes these fields and
the supported functions; `platform.h` exposes them as `PLATFORM_HAS_DP_<FN>`,
`DP_UNIT_<FN>` and `DP_CONFIG_INIT(fn, rx4, bs)`. Using a function the
datapath lacks, for example `DP_CONFIG_INIT(FOO, OFF, 0)`, fails to compile.

### Argmax (loudest sample or FFT bin)

When `PLATFORM_HAS_DP_ARGMAX` is defined, the datapath tracks the largest
36-bit value it sees in front of the barrel shifters. With the `MAGSQ` function
that value is `re^2 + im^2` of every K8 and K9 sample, so no scalar loop is
needed to find the loudest sample.

Control byte (`DP_ARGMAX_ENABLE`, `DP_ARGMAX_FLUSH`, byte `DP_ARGMAX_CFG_BYTE`):

- `ENABLE` set: every K8/K9 beat is searched. Clearing it resets the search.
- `ENABLE | FLUSH`: beats are no longer searched and the next K1 row is
  replaced by the result. Build tables with `DP_CONFIG_INIT_ARGMAX(fn, rx4, bs, ctl)`.

Sequence: load the enable config, stream the rows through LK8/LK9/SK1, wait
until the last data store has been issued, load the flush config, stream one
dummy row of zeros and store K1 to the result row. Result row words (32 bit):

| Word | Content |
| --- | --- |
| 0 | max value, low 32 bits |
| 1 | sign extension of max bits 35:32 |
| 2 | stream index of the maximum |
| 3-15 | 0 |

Stream index is `beat * 16 + src * 8 + lane`: every row is two beats of eight
samples (`beat = 2 * row + (j >> 3)`), `src` is 0 for K8 and 1 for K9, and
`lane = j & 7`. Ties resolve to the lowest index. The index is a position in
the datapath input stream, not an FFT bin; map it through the layout the
stage used.

`argmax.h` wraps the whole sequence: `xbb_argmax_buffer(first_row, total_rows, &r)`
searches a contiguous buffer (first half on K8, second half on K9) and returns
the row-major sample number; `xbb_argmax_rows` and
`xbb_argmax_stream_to_sample` are the lower-level pieces. It fails to compile
when `PLATFORM_HAS_DP_ARGMAX` is absent. `sim/verilator/test_argmax` is a worked
example.

## Address descriptors and VMEM

The current 16-slice Piston implementation treats each vector-register lane as
a 20-bit VMEM address descriptor (`rowBits=16`, `permBits=4`; see `platform.h`):

```text
19          16 15                         0
+--------------+---------------------------+
| permutation  | bank-local word address   |
+--------------+---------------------------+
      4 bits                16 bits
```

The firmware updates the permutation field with `VREG_PERM(p)` and
`VREG_PERM_SHIFT` from `platform.h` instead of literal shifts.

Some older comments and constants still describe an 11-bit bank address and a
5-bit permutation field:

- `MEMORY_ADDR_MASK` and `MEMORY_PERMUTATION_SHIFT` in `xbaseband.h`;
- the `i0_data` comment in `vector_slice.v`;
- portions of `vector-memory.md`.

Those descriptions do not match the active Piston ALU split
(`t_alu_data[19:16]` and `t_alu_data[15:0]`) or the 16-bit ports in
`memory_slice.v`. New code should follow the active RTL and the
`platform.h` macros. Treat the old constants as compatibility artifacts until
they are corrected together with all generated macros and users.

### Physical organization

The configuration used by the current Verilator FFT tests has 16 physical
memory slices. A vector memory transaction contains one request per slice after
address permutation. Each physical slice is a dual-port RAM:

- port 0 is used by the vector/q-engine side;
- port 1 is used by DMA and other system-side access.

Each port has valid/ready back-pressure. A read response occupies output state
until its consumer accepts it. If that state is occupied, `ready` falls and
the request stalls.

### Address units and allocation

VMEM has two commonly used software address units:

- a q-engine row address counts groups of 16 words;
- a DMA address counts individual 32-bit words.

`VMEM_ROW_ADDRESS(pointer)` subtracts `VECTOR_MEM_START` and divides the byte
offset by 64. `VMEM_DMA_ADDRESS(pointer)` divides it by 4. Therefore:

```text
dma_address = row_address * 16
row_address = dma_address / 16
```

`VMEM_SECTION` aligns objects to 64 bytes, exactly one 16-word vector row.
Address and twiddle tables loaded as vectors must retain this alignment. The
`test_vmem_opt_order` regression exists specifically to catch loss of
16-word alignment when adjacent VMEM objects have unusual lengths.

### Low-order layout

In low-order layout, consecutive logical words are distributed across
consecutive physical slices. A stride-one 16-word vector is naturally
conflict-free. Power-of-two strides can converge on the same physical slice
and cannot be gathered by one conflict-free vector load.

This matters directly to FFT stage 0. Before skewing, the four samples required
by a radix-4 butterfly can map to the same physical slice. Merely changing the
logical address descriptor does not make that access possible as one `LK9`.
The data must be skewed, gathered by multiple transactions, or handled by a
different datapath organization.

### Skew and skew-plus-one layouts

Skew layouts change the mapping between logical rows and physical slices so
power-of-two FFT strides distribute across slices. For a memory with `M`
slices, one-skew uses:

```text
slice(i) = (i + floor(i / M)) mod M
```

Skew-plus schemes add higher-order row terms. The address descriptor and
permutation network synthesize these mappings without scalar data movement.

For the specialized FFT256 low-order-to-skew pass, observed physical row `r`
is rotated by:

```text
(-4*r - floor(r/4)) mod 16
```

This formula documents that specific 16-row, stride-4 schedule. It is not a
universal definition of every q-engine skew layout.

## Permutation networks

There are independent load and store permutation networks:

- input permutation: VMEM to K/datapath;
- output permutation: K/datapath to VMEM.

The current network is a four-stage 16-lane network. Each lane contributes a
4-bit descriptor. The generated address decoder converts destination
descriptors into source selections, and the data network routes one of the
reachable input words at each stage.

A descriptor may duplicate an input word into more than one output lane and
may omit other words. It does not create new data. Do not assume every
descriptor represents a one-to-one mathematical permutation.

The descriptor is interpreted in conjunction with the lane's physical
position. Consequently:

- the same numeric descriptor in two lanes need not select the same physical
  source;
- rotating an address vector changes the effective routing;
- K13 and K9 are not interchangeable merely because they use the same address
  vector—their destinations and downstream paths differ;
- a layout valid for a 64-row FFT schedule cannot be scaled to 16 rows by
  dividing address constants without re-deriving the complete recurrence.

## Pipeline timing and scheduling

### Four-cycle datapath latency

The radix-4 datapath schedules used by FFT256 have a four-result latency. The
reliable pattern is:

1. Prime four loads.
2. Issue later loads while storing results delayed by four operations.
3. Drain the final four stores.

Issuing a store immediately after each load is correct because back-pressure
holds the instruction until a result exists, but it serializes the pipeline.
In FFT256 this was the principal reason stages 0 and 3 were slow.

The retained stage-0 and stage-3 schedules explicitly prime four butterflies,
overlap twelve loads with delayed stores, and drain four stores. Stage 3 must
also retain four output address vectors because the address recurrence keeps
advancing while earlier results are in flight.

### Pipeline drain can move between measurements

Stage timer markers are instructions in the same stream. A local source change
can move q-engine drain time into the following timing window without changing
the full transform time. Phase timing is useful for diagnosis, but only the
timer around the complete operation is authoritative.

For the optimized FFT256:

- instrumented transform: 969 cycles;
- uninstrumented transform: 918 cycles;
- stage markers add 51 cycles in total.

Always accept or reject an optimization using the uninstrumented full-operation
timer, then use phase timers and VMEM traces to explain the result.

### Combined-operation scheduling

When possible:

- pair an address increment with a store;
- pair a rotation needed by the next butterfly with the current result store;
- prepare the next address in the destination register of the current store;
- omit final address updates and rotations whose values are dead;
- hoist constant address vectors outside loops;
- prime and drain once across a fixed group rather than once per subgroup.

The fixed layout loops should be explicitly unrolled when the compiler leaves
scalar loop and branch overhead. The 16-row FFT256 input and output layouts
dropped from roughly 144 cycles to 55-56 cycles after specialization and
unrolling.

## Stalls, conflicts, and hazards

### Instruction stalls

`vector_slice.v` holds an instruction when any required endpoint is not ready:

- the selected K memory path is back-pressured;
- an `MV_V_K15` send is not accepted;
- an `MV_K15_V` receive value is not valid.

Because the vector and K operations share one instruction, a K-path stall also
delays its paired vector-register update.

### VMEM conflicts

Two distinct concepts are often called a conflict:

1. Multiple lanes of one vector request target the same physical slice and
   cannot form one accepted vector transaction.
2. Vector port and DMA port access the same physical slice address in the same
   cycle and at least one access is a write.

The FFT trace instrumentation measures the second case at `memory_slice.v`.
It records:

- accepted vector and DMA reads/writes;
- valid requests blocked by `ready`;
- same-address read/write or write/read hazards;
- same-address write/write hazards.

Simultaneous accesses to different addresses of the same dual-port RAM are
legal. Simultaneous reads of the same address are also not counted as a write
hazard.

The optimized FFT256 trace has:

- 0 vector stalls;
- 0 same-address hazards;
- 0 write/write hazards;
- exactly balanced access counts across all 16 slices.
- 325 vector-access cycles: 197 reads and 128 writes.
- 1,005 active traced cycles, or 32.3% VMEM issue utilization.
- a longest VMEM idle gap of 19 cycles.

This proves that its skew layouts avoid contention for the issued accesses.
The remaining idle cycles are address-generation and pipeline-scheduling
slots, not VMEM conflict stalls.

### Back-pressure is correctness, not free performance

The ready/valid network allows compact schedules to remain correct when a
transaction cannot proceed. It does not make an over-serialized schedule fast.
If a store is issued before its result is ready, back-pressure can stall the
whole instruction stream. Prime/overlap/drain scheduling avoids relying on
that stall for normal operation.

## K15 behavior and limitations

The supported basic sequence is:

```c
VNOP_LK15(address);
MVK15V_KNOP(destination, 0);
```

This loads one vector from VMEM into a vector register through the K15 receive
path.

K15 must not be treated as a software-visible FIFO. Experiments that attempted
to stream several precomputed FFT address vectors through repeated
`LK15`/`MVK15V` operations observed the first or a stale value being reused.
The path has ready/valid state and elastic buffering, but the C macros do not
provide a general queue abstraction.

Rules:

- use K15 for isolated table-vector loads;
- do not assume repeated `MVK15V` consumes successive queued vectors;
- preserve a loaded address vector in ordinary vector registers when possible;
- validate every multi-load sequence with unique lane values before using it
  for an optimized schedule;
- do not infer K15 behavior from instruction count alone—inspect the handshake
  RTL if a new use is required.

## Lessons from FFT256 optimization

### What worked

- Replacing scalar data rearrangement with q-engine K13 layout passes.
- Folding address updates into `SK13` operations.
- Explicitly unrolling fixed 16-row layouts.
- Sharing one prime/drain sequence across stage-2 groups.
- Keeping stage-2 output skewed and using one skew-to-skew transpose.
- Carrying changing stage-3 skew offsets directly in base registers.
- Priming stages 0 and 3 before storing results.
- Saving four delayed stage-3 output addresses in vector registers.
- Measuring the complete uninstrumented transform after every change.

These changes reduced FFT256 from 74,370 scalar-mediated cycles to 918 cycles,
or 3.59 cycles per point, while remaining exact at 0 LSB.

### What did not work

- Direct stage-0 loads from low-order layout. The required radix-4 samples
  converge on the same physical slices.
- Treating K15 as a stream of precomputed address vectors.
- Precomputing stage-3 addresses when loading them costs more than deriving
  the retained recurrence.
- Beginning the final output transpose before stage 3 completes. Each final
  row depends on results distributed across the complete stage.
- Scaling the FFT1024 64-row permutation recurrence directly to FFT256. The
  lane, row, and descriptor recurrence must be derived as a whole.
- Optimizing a phase marker while ignoring total runtime. Pipeline drain can
  move to the next phase.

### Architectural limit versus schedule limit

The 1,223-cycle FFT256 schedule was not an architectural limit. VMEM tracing
showed no stalls or hazards, but stages 0 and 3 issued stores immediately and
waited for results. Reordering the same exact operations into a four-deep
software pipeline reached 918 cycles without changing the datapath or memory
layout.

Before proposing hardware changes, first determine whether idle cycles come
from:

- genuine VMEM back-pressure;
- datapath result latency;
- scalar loop overhead;
- unnecessary address updates;
- a missing prime/overlap/drain schedule;
- an avoidable layout pass.

## Instrumentation and debugging

### VMEM trace

FFT Verilator tests expose:

```sh
make trace VECTOR=random_low SEED=256 \
  ARTIFACT_DIR=artifacts/vmem_trace
```

The trace produces:

- `vmem_trace.csv`: each vector/DMA request by cycle and physical slice;
- `vmem_summary.csv`: per-slice reads, writes, stalls, and hazards;
- `vmem_analysis.csv`: transform and phase utilization summaries.

The trace is scoped by firmware marker values, so unrelated setup and capture
traffic is excluded.

`vmem_analysis.csv` reports access cycles rather than lane events: one
conflict-free 16-slice vector read counts as one read cycle, not 16 accesses.
Per-slice counts in `vmem_summary.csv` should be balanced for a symmetric FFT
schedule.

### Timing

Use `CSR_READ(TIMER_VALUE, ...)` immediately around the operation under test,
with compiler memory barriers around the call. The testbench reads the
resulting VMEM values directly; ringbus serialization is not part of the
measurement.

Use two builds:

1. Instrumented build with per-phase markers for diagnosis.
2. Uninstrumented build for the authoritative total.

### Correctness

Optimization experiments should use unique or random low-amplitude inputs and
compare every output word against the fixed-point Python model at 0 LSB.
Validate:

1. Each intermediate FFT stage.
2. Zero, impulse, DC, bounded-random, and full-range vectors.
3. The final uninstrumented build.
4. VMEM stalls and hazards after schedule changes.

When debugging a permutation, use unique input words and map captured words
back to source indices. This reveals row swaps, lane rotations, duplication,
and missing values that ordinary numeric FFT data can hide.

## Known documentation debt

The repository contains generated and historical descriptions for both 16- and
32-slice variants. Before changing field widths or regenerating
`xbaseband.h`, reconcile:

- the 16+4 split in the active Piston RTL (generated from `constants.js`);
- stale 11+5 constants and comments;
- VMEM depth parameters in top-level and slice modules;
- XBB16/XBB32 material in `README.md` and `vector-memory.md`;
- generated macro users that already encode permutation changes with
  literal shifts (now `VREG_PERM_SHIFT`).

Do not "fix" one constant in isolation. Address encoding is embedded in
firmware schedules and VMEM layouts.
