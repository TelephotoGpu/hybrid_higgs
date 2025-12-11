# Notes

## Environment
- Toolchain: `/opt/riscv/bin` (set `RISCV=/opt/riscv`), Verilator 4.016 in `/usr/local/bin`.
- Jenkins test entry: `make -C sim/verilator clean && make -C sim/verilator test`.
- Baseline run is done in a separate copy of the tree so edits do not disturb it.

## Findings so far
- The piston generator (`libs/q-engine/piston/lib/constants.js`) already has `div`
  (2 gives 16 slices, 1 gives 32 slices); `bin/gen.js` derives slices, perm width
  (`5-divlog2`) and baddr width (`11+divlog2`) from it.
- Per-slice vreg is 16 bits: `{perm[15:12], baddr[11:0]}`. The permutation network only
  sees the perm bits; depth only affects baddr, memory slice and DMA address paths.
- Stale C definitions: `xbaseband.h` (MEM_SIZE=2048, MEMORY_ADDR_MASK=0x7FF, perm shift 11),
  `vmem.h`, `vmalloc.h`, `feedback_bus.h` (NSLICES), `ld_*` linker scripts, testbenches.

## Stage one results
- `gen.js` in piston reproduces the committed HDL except small hand edits
  (memory_slice DEPTH parameter, vmem_dat, piston.v formatting, k15_op, eb_fifo_ctrl).
  Regenerating HDL needs `npm i` in `libs/datapath` and `libs/q-engine/piston`.
- Stale values fixed: MEMORY_ADDR_MASK (was 11 bit, hardware is 12), perm shift
  (was 11, hardware is 12), perm mask (was 5 bit, hardware is 4), MEM_SIZE (was 2048, hardware is 4096).
- FFT hex tables (`fft_*_3914.h` data arrays) embed perm values for 16 slices; not parameterised.
- Test data buffers sized 4096 words are test sizes, not vmem depth; left alone.
- `& 15` lane masks in FFT code assume 16 slices; XBB32 is out of scope.
- `libs/riscv-baseband/verilator/vector_slice/model` keeps its own `slice_constants.hpp`.
- Tests sharing `fpgas/grav/eth/c` build dirs must not be run in parallel.

## Linker and startup feeding
- `ld_*` scripts `INCLUDE platform.ld` (generated): vmem start/length, SRAM section sizes, reset vector.
- `crt_standard.S` includes `platform.h` (asm-safe part: `RESET_VECTOR`, `TRAP_VECTOR`, SRAM sizes);
  C-only macros in `platform.h` are guarded by `__ASSEMBLER__`.
- `piston/bin/check_platform.js` cross-checks HDL `VMEM_DEPTH` values against `constants.js`.

## Stage two (branch widevreg): wide vreg
Design
- `rowBits` (constants.js) is the one knob. vreg = `{perm[4], row[rowBits]}`; with 16 it is 20 bits. `permShift = rowBits`. All HDL widths (ka bus 4+16*16 = 260 bits, kap bus, vmem address ports, VLEN, idma bus) come from it.
- Vector registers address every row. Instruction encodings are unchanged (vreg values arrive via `MVXV_KNOP` from the scalar core, 32-bit).
- Scalar and DMA addresses are `{row[rowBits], bank[log2slices]}` (20 bits). Scalar window `[0x400000, 0x800000)` (base aligned to the window size so q_engine.v masks instead of subtracting); `MEM_MAP_START` is `0x800000`.
- The vector_slice ADD/SUB keeps separate carry chains for the perm field and the row field, split at `rowBits`.
- Verilator `trace_state` is 64 bits (28-bit address fields) so 16-bit row addresses are not truncated; `vmem_access_trace.hpp` decodes it.
- `readVmemUnode`/file dump helpers use `VMEM_DEPTH`. The bootloader wipes only `BOOT_WIPE_BYTES` (min of vmem and 256 KiB, `platform.h`) because a full wipe of the deep vmem exceeds the bootload handshake time (test_bootloader failed).
- vmalloc keeps 64 chunks of 4 KiB (node table lives in dmem; 16384 nodes overflowed dmem); it manages the start of vmem only.
- Row-wrap masks (`& 0xfff`) became `VREG_BADDR_MASK`; hand-written perm tables and `<< 12` in tests/schedules became `VREG_PERM*` / `VREG_PERM_SHIFT`; packed native FFT-512 stage-2 tables use `VREG_PERM(p)|row`.
- `uint16_t` holders of vreg values were widened (vmem_copy perm).
- `schedule_maker.py` emits `VREG_PERM_SHIFT` rather than `<< 12`.

Regeneration
- `make build` in `libs/q-engine/piston` regenerates `hdl/*` from templates. Output differs textually from the stage-one HDL (trailing whitespace, ka/kap widths); semantics checked by tests.
- Dependencies are pinned in `piston/package.json` and `datapath/package.json`; install with `npm i --no-package-lock`.
- `XbbRiscv*.v` was not regenerated: Spinal/VexRiscv naming drift gives ~1900 diff lines. Only the window upper bound constant in `_zz_62` was patched to match `PlatformGenerated.vmemBytes`.

Known leftovers
- `XbbRiscv.v` window patch should be replaced by a Spinal regeneration once the toolchain is pinned.

## Widen-vreg validation result

Full Jenkins flow on the widevreg branch: 43 OK, 41 OK (includes test_vmem_deep), 12 OK.
Packed {perm,row} constants in the FFT/IFFT headers now use VREG_PERM(p)|row,
with VREG_BADDR_MASK for the row-wrap value.

## Standalone C model

libs/riscv-baseband/verilator/vector_slice/model now includes platform_generated.h
for VLEN, NSLICES, MEM_SIZE and the perm/baddr field positions; its tests use the
derived masks. Build with cmake; test_slice and test_container pass.

## VexRiscv regeneration

Research VexRiscv regeneration:
- No checkout holds a byte-identical regeneration. All of them carry the same
  committed XbbRiscv.v (SpinalHDL 1.1.5)
- docs note that rebuilding the unchanged baseline reproduces a
  functionally identical netlist; only SpinalHDL's enum define ordering and the
  internal _zz_* decoder wire grouping and numbering differ (identity-hash
  iteration order, JVM dependent). compile-report-b records the same.
- Verified here: JDK 8 and JDK 17 both regenerate the same design. A sorted-line
  diff shows differences only in decoder _zz_* wires, enum define order and one
  synthesis attribute order. Sweeping -XX:hashCode and GC options did not
  reproduce the committed ordering, so near-perfect is the best achievable.
- Run-to-run randomness (randBoot on CsrPlugin mcycle/minstret, inputArea_target,
  jtag_tap_fsm_state) is pinned by the genriscv target, so repeated regeneration
  is stable apart from nothing else.

genriscv now owns everything: PlatformGenerated.scala (from constants.js) feeds
the scalar vmem window, the verilator public strip, date normalisation, boot
value pinning, and the NoEBR copy are all in the Makefile. The former hand patch
of the window bound in XbbRiscv.v / XbbRiscvNoEBR.v is gone; the regenerated
files contain the window bounds natively.

Full Jenkins flow on the regenerated VexRiscv (no hand patches): 43 OK, 41 OK, 12 OK.

VMEM trace switch: the memory_slice trace counters and the public trace_state
function are now guarded by HIGGS_VMEM_TRACE instead of verilator, so they are
absent from every model that does not define it. scripts/make_include/vmem_trace.mk
(included by the three FFT tests) defines it by default (VMEM_TRACE=1) and
VMEM_TRACE=0 removes it; the tracer env var VMEM_TRACE=0 only disables sampling.
trace_state is 64 bits with 28-bit address fields to match the sampler in
sim/verilator/inc/vmem_access_trace.hpp; the 12-bit row addresses are
zero-extended until the vreg is widened.

Xilinx xsim parity at the widened vreg (Vivado xsim, run from
fpgas/common/xilinx/sim/* and sim/verilator/test_*/ with `make xsim_compare`):
all harnesses and all 12 tb_higgs_top_xsim parity tests pass. Four stale spots
in the harnesses were fixed: the memory_slice_1_1 testbench still drove a 14-bit
port 1 address (now 18 bits), piston_test_top.sv and verilator_piston_parity.cpp
still used the 49-bit DMA word (now 53 bits, write bit at 52), the shared
memory_slice Verilator model printed 3-digit addresses against the testbench's 4
digits, and the q_engine/vex_machine_top firmware links lacked -L for
ld_standard, which now INCLUDEs platform.ld.

## Generated platform outputs for scripts and testbenches
`gen_platform.js` also emits `libs/riscv-baseband/c/inc/platform_generated.svh`
(SV `PLATFORM_VMEM_BASE`/`PLATFORM_VMEM_BYTES` defines) and
`libs/riscv-baseband/scripts/q_platform.py` (`VMEM_BASE`, `VMEM_BYTES`,
`VMEM_DEPTH`, `NSLICES`). `hex2mif_vmem.py` does a plain `import q_platform`;
the `q_` prefix avoids shadowing the stdlib `platform` module.
