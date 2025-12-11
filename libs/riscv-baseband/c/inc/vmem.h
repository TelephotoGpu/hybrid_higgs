#ifndef __VMEM_H__
#define __VMEM_H__

#include "platform.h"

#define VECTOR_MEM_START (VMEM_START_ADDRESS)

#define MEM_MAP_START (PLATFORM_MEM_MAP_START)
#define MEM_MAP_BUMP (PLATFORM_MEM_MAP_BUMP)

#define vector_memory ((volatile unsigned int *) VECTOR_MEM_START)

// we have 4 byte words, and NSLICES vector slices, so memory must be VMEM_ROW_BYTES aligned
#define GCC_ALIGNED_64 __attribute__ ((aligned (64)))

#define VMEM_SECTION_OFFSET __attribute__((section(".vmem_offset.data"))) GCC_ALIGNED_64
#define VMEM_SECTION_CFG __attribute__((section(".vmem_cfg.data"))) GCC_ALIGNED_64
#define VMEM_SECTION __attribute__((section(".vmem_constant.data"))) GCC_ALIGNED_64


#define VMEM_SECTION_OFFSET_WORDS(x) \
VMEM_SECTION_OFFSET unsigned int __vmem_section_offset_words[x] = {}; \
unsigned int vmem_load_offset = x;

// this takes an address of a veriable declared with VMEM_SECTION
// and converts it to an address that vector slice can load
// we need to subtract the start of the vector memory
// from there we divide by 4 to convert from byte address to word address
// from there we divide by 16 for the number of vector slices
// this is a total divide of 64 or 6 bit shift.

// these should have been named _ROW_ originaly
//
#define VMEM_ADDRESS(x) VMEM_ROW_ADDRESS(x)
#define VMEM_ROW_ADDRESS(x) ((((unsigned int)(x))-VECTOR_MEM_START)>>VMEM_ROW_SHIFT)

#define REVERSE_VMEM_ADDRESS(x) REVERSE_VMEM_ROW_ADDRESS(x)
#define REVERSE_VMEM_ROW_ADDRESS(x) ((unsigned int *)((((unsigned int)(x)) << VMEM_ROW_SHIFT) + VECTOR_MEM_START))

// takes an riscv address, and converts it into a DMA address
#define VMEM_DMA_ADDRESS(x) ((((unsigned int)(x))-VECTOR_MEM_START)>>2)

#define REVERSE_VMEM_DMA_ADDRESS(x) ((unsigned int *)(((unsigned int)((x)<<2))+VECTOR_MEM_START))

#define VMEM_DMA_ADDRESS_TO_ROW(x) (((unsigned int)(x))>>LOG2_NSLICES)
#define VMEM_ROW_ADDRESS_TO_DMA(x) (((unsigned int)(x))<<LOG2_NSLICES)


#endif
