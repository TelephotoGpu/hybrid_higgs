# Platform unification plan

Goal: one header, `libs/riscv-baseband/c/inc/platform.h`, owns every system-wide
hardware parameter. Parts of it are generated from the piston generator
(`libs/q-engine/piston/lib/constants.js`), so regenerating the hardware also
regenerates a matching header.

## Stage one: unify under platform.h (no hardware change)
1. [x] Baseline: run the full Jenkins test flow (`make -C sim/verilator clean test`) on an untouched copy and record results.
2. [x] Inventory stale definitions (VLEN, NSLICES, MEM_SIZE, address masks, VMEM start/size, SRAM sizes, literals like 4094*NSLICES).
3. [x] Create `platform.h` plus the generator for its hardware-derived part.
4. [x] Linker scripts take sizes from a generated `platform.ld`.
5. [x] Replace stale definitions in `c/inc` headers/sources, tests and testbenches (NSLICES, GARBAGE_ADDR, SCRATCH_ADDR, perm shifts).
6. [x] Re-run all tests; all match baseline (43 + 40 + 12 shunit tests OK, same as pristine tree).

## Stage two (branch widevreg): widen the vector register
Branch `widevreg` starts from the stage-one commit and goes with a wider vreg: `{perm[permBits], row[rowBits]}`.
1. [x] Single knob `rowBits` in `constants.js` (16 -> 65536 rows per slice, vreg 20 bits for XBB16). Derived: `vmemDepth`, `permBits`, `vregBits`, `permShift`, DMA/scalar address width, scalar window.
2. [x] Generator-driven HDL: `vector_slice` (VLEN, ADD/SUB split at row width), `vector_dat`, `vmem_dat`, `memory_slice` (DEPTH/address widths), `piston.js` bus widths all come from `constants.js`. Hand edits previously lost on regeneration were folded into `datapath-macros.js`.
3. [x] Generator npm dependencies pinned exactly (reqack 1.3.1 and others); no lockfile committed.
4. [x] No page register; scalar window is exactly `vmemBytes` (generated Scala constant).
5. [x] `platform.h` exports the perm shift (`VREG_PERM_SHIFT`, `VREG_PERM(p)`); FFT/IFFT/power permutation tables use `VREG_PERM(0xN)` instead of `0xN000`.
6. [x] `test_vmem_deep` (vector copies at rows above 4095 and at the top of memory).
7. [x] Full Jenkins flow passes.

## Rules
- Commit at each milestone.
- Keep PLAN.md, README.md and NOTES.md current. No dates in these files.
