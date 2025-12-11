# platform.h

Single source of truth for system-wide parameters.

## Flow
- `libs/q-engine/piston/lib/constants.js` holds the geometry: slice divider
  (`div` 2 = XBB16, 1 = XBB32), `rowBits` (vmem depth and vreg row field; perm shift follows), scalar SRAM sizes, address map.
- `libs/q-engine/piston/bin/gen_platform.js` (also `make -C libs/riscv-baseband genplatform`)
  emits:
  - `c/inc/platform_generated.h` (PLATFORM_* macros)
  - `c/inc/platform.ld` (linker symbols, `INCLUDE`d by `ld_*` scripts)
  - `scala/PlatformGenerated.scala` (vmem window base, used by `XbbRiscv.scala`)
- `c/inc/platform.h` (hand written) derives NSLICES, VMEM_DEPTH, VREG_* field
  layout, GARBAGE_ADDR/SCRATCH_ADDR, SRAM sizes from the generated header.
- `xbaseband.h`, `vmem.h`, `vmalloc.h`, `feedback_bus.h`, `bootloader.c`, the FFT
  libraries and tests include `platform.h` instead of hardcoding values.

## Changing the platform
Edit `constants.js`, run `gen_platform.js`, regenerate HDL (`make build` in piston,
`make genriscv` in riscv-baseband), then rebuild and run the tests.

## Regenerating the vreg diagram

`libs/riscv-baseband/assets/vreg-format16.svg` is rendered from
`assets/vreg-format.wd.js` (WaveDrom bit-field source). Update the field widths
there when `rowBits` or `permBits` change, then re-render. The tool is not in
the repo and is not part of any build; install it outside the tree and pin it:

    mkdir /tmp/wd && cd /tmp/wd && echo '{"name":"wd","private":true}' > package.json
    npm i --no-package-lock --no-save wavedrom-cli@3.2.0
    cd libs/riscv-baseband/assets
    /tmp/wd/node_modules/.bin/wavedrom-cli -i vreg-format.wd.js -s vreg-format16.svg

Pinned: wavedrom-cli 3.2.0 (pulls wavedrom 3.5.0), Node v24. Pinning matters
because the SVG geometry is emitted by the library; re-running with the pinned
version reproduces the committed SVG byte for byte (verified). Do not commit a
package-lock.json or node_modules. The XBB32 diagram (vreg-format32.svg) is
historical and has no source file of its own in this flow.

## Hand-coded platform values (`@@PLATFORM_MAGIC(NAME)@@`)

Some hand-written HDL/C still hard-codes values that derive from `platform.h`
(VMEM depth, slice/DMA address widths, DMA word and `ka` bus widths). Each such
line carries a trailing comment `@@PLATFORM_MAGIC(NAME)@@`, where NAME is a
`PLATFORM_<NAME>` macro in `platform_generated.h` (e.g. `VMEM_DEPTH`,
`VMEM_ADDR_BITS`, `DMA_ADDR_BITS`, `DMA_WORD_BITS`, `KA_BUS_BITS`). The token
is plain ASCII, inert in every language used. When the platform changes,
`git grep '@@PLATFORM_MAGIC('` lists everything to update. Generated files are
not tagged.

`node libs/q-engine/piston/bin/check_magic.js` (run manually) fails on unknown
NAME and reports `REVIEW` for tagged lines whose literal value does not appear
on the line (bit ranges such as `[15:0]` are checked by hand).
