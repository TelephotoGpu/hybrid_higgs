#ifndef __PLATFORM_H__
#define __PLATFORM_H__
// Single source of truth for system wide platform definitions.
// Hardware geometry comes from platform_generated.h, which is produced by
// libs/q-engine/piston/bin/gen_platform.js from piston/lib/constants.js.
// Every other header and test must derive from the macros below instead of
// hardcoding slice counts, memory depths, or vreg field positions.
#include "platform_generated.h"

// ---- vector slices (XBB16 / XBB32) ----
#define XBB_VARIANT PLATFORM_XBB_VARIANT
#define NSLICES PLATFORM_NSLICES
#define LOG2_NSLICES PLATFORM_LOG2_NSLICES

// ---- vector memory (VMEM / VRAM) ----
// words in each slice memory
#define VMEM_DEPTH PLATFORM_VMEM_DEPTH
#define VMEM_BYTES PLATFORM_VMEM_BYTES
#define VMEM_WORDS (VMEM_BYTES/4)
// the bootloader zeroes only the first BOOT_WIPE_BYTES of vmem (wiping all of a deep vmem
// takes too long for the bootload handshake); bootload payloads must fit inside it
#ifndef BOOT_WIPE_BYTES
#define BOOT_WIPE_BYTES ((VMEM_BYTES) < 0x40000 ? (VMEM_BYTES) : 0x40000)
#endif
// one row is one word per slice
#define VMEM_ROW_BYTES (NSLICES*4)
#define VMEM_ROW_SHIFT (LOG2_NSLICES+2)
#define VMEM_START_ADDRESS PLATFORM_VMEM_BASE

// ---- scalar core entry points ----
#define RESET_VECTOR PLATFORM_RESET_VECTOR
#define TRAP_VECTOR PLATFORM_TRAP_VECTOR

// ---- scalar memory (bytes) ----
#define IMEM_BYTES PLATFORM_IMEM_BYTES
#define DMEM_BYTES PLATFORM_DMEM_BYTES
#define BOOT_BYTES PLATFORM_BOOT_BYTES
#define PASSFAIL_BYTES PLATFORM_PASSFAIL_BYTES
#define SRAM_BYTES (IMEM_BYTES+DMEM_BYTES+BOOT_BYTES+PASSFAIL_BYTES)

#ifndef __ASSEMBLER__
// ---- vector register ({perm, baddr}) layout ----
#define VREG_BITS PLATFORM_VREG_BITS
#define VREG_BADDR_BITS PLATFORM_BADDR_BITS
#define VREG_PERM_BITS PLATFORM_PERM_BITS
#define VREG_BADDR_SHIFT (0)
#define VREG_BADDR_MASK ((1u<<VREG_BADDR_BITS)-1u)
#define VREG_PERM_SHIFT PLATFORM_VREG_PERM_SHIFT
#define VREG_PERM_MASK ((1u<<VREG_PERM_BITS)-1u)
// adding this to a vreg value advances the permutation by one slice
#define VREG_PERM_ONE (1u<<VREG_PERM_SHIFT)
#define VREG_PERM(p) (((unsigned int)(p))<<VREG_PERM_SHIFT)
#define VREG_PERM_FIELD(x) (((unsigned int)(x))&(VREG_PERM_MASK<<VREG_PERM_SHIFT))

// ---- scratch / garbage rows (last two rows of every slice memory) ----
#define GARBAGE_ROW (VMEM_DEPTH-2)
#define SCRATCH_ROW (VMEM_DEPTH-1)

// word offsets (in vmem DMA/word units) of those rows, one word per slice
#define GARBAGE_ADDR (GARBAGE_ROW*NSLICES)
#define SCRATCH_ADDR (SCRATCH_ROW*NSLICES)

#endif // __ASSEMBLER__

// ---- datapath functions (K14 config word) ----
// Everything comes from platform_generated.h (piston/lib/constants.js `datapath`):
//   PLATFORM_HAS_DP_<FN>   defined only if the datapath implements <FN>
//   DP_CONFIG_INIT(fn, rx4, bs)   initializer for an unsigned short[PLATFORM_DP_CFG_SHORTS] table
// C that needs a function should not hardcode config values. Guard with
//   #ifndef PLATFORM_HAS_DP_ARGMAX
//   #error "this platform's datapath has no argmax"
//   #endif
// or just use DP_CONFIG_INIT(<FN>,...): an absent <FN> is an undeclared identifier.

// ---- software address map ----
#define PLATFORM_MEM_MAP_START_ADDR PLATFORM_MEM_MAP_START

#endif
