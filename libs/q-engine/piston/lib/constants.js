'use strict';

// Single source of truth for the vector platform geometry.
// div=2 -> XBB16 (16 slices), div=1 -> XBB32 (32 slices).
const div = 2;
const divlog2 = Math.log2(div);

// THE knob: row-address bits carried in a vector register. Every slice memory
// has 2^rowBits words (vmem rows), so this sets the vmem depth. Everything
// below (and the generated HDL, platform.h, linker symbols, Scala window) is
// derived from it.
const rowBits = 16;

const slices = 32 / div;
const log2slices = Math.log2(slices);

// Permutation-select bits per slice and the resulting vreg layout:
//   vreg = {perm[permBits], row[rowBits]}
const permBits = 5 - divlog2;
const vregBits = rowBits + permBits;
const permShift = rowBits;

const vmemDepth = 2 ** rowBits;
const vmemAddrBits = rowBits;
// DMA/scalar word address = {row, bank}
const dmaAddrBits = rowBits + log2slices;

// Scalar address map (must match scala/XbbRiscv.scala vmemBus window).
// vmemBase must be naturally aligned to the vmem window (next power of two of
// its byte size) so q_engine.v can use addr[log2(bytes)-1:2] with no subtractor.
const vmemBase = 0x400000;
const vmemWindowBytes = 2 ** Math.ceil(Math.log2(slices * vmemDepth * 4));
if (vmemBase % vmemWindowBytes !== 0) {
  throw new Error(`vmemBase 0x${vmemBase.toString(16)} is not aligned to vmem window 0x${vmemWindowBytes.toString(16)}`);
}

// Scalar SRAM layout (bytes): imem + dmem + bootloader + pass/fail = 32 KiB.
const imemBytes = 0x6400;
const dmemBytes = 0x1800;
const bootBytes = 0x03f8;
const passFailBytes = 0x0008;

// Scalar core entry points (byte addresses in imem).
const resetVector = 0x00;
const trapVector = 0x20;

// Heap-like memory-mapped area base used by software (vmem.h MEM_MAP_START).
// Must sit above the vmem window.
const memMapStart = 0x800000;
const memMapBump = 0x400;

module.exports = {div, divlog2, slices, log2slices, rowBits, permBits, vregBits,
  permShift, vmemDepth, vmemAddrBits, dmaAddrBits, vmemBase,
  resetVector, trapVector, imemBytes, dmemBytes, bootBytes, passFailBytes, memMapStart, memMapBump};
