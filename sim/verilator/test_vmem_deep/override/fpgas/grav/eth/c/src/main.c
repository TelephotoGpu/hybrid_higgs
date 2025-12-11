#include "xbaseband.h"
#include "vmem.h"
#include "csr_control.h"

#include "ringbus2_pre.h"
#define OUR_RING_ENUM RING_ENUM_ETH
#include "ringbus2_post.h"

#define ROW_WORDS (NSLICES)
// rows beyond the 12-bit row range of the previous generation, and the very last rows
#define DEEP_ROW(r) (4096 + (r))
#define TOP_ROW(r) (VMEM_DEPTH - 32 + (r))

static void settle(void)
{
  for(volatile unsigned int i = 0; i < 400; i++) {
    asm volatile("nop");
  }
}

static void row_fill(unsigned int global_row, unsigned int base)
{
  volatile unsigned int* vm = (volatile unsigned int*)VMEM_START_ADDRESS;
  for(unsigned int i = 0; i < ROW_WORDS; i++) {
    vm[global_row * ROW_WORDS + i] = base + i;
  }
}

// copies one row with a vector load/store; rows are full vreg row addresses
static void row_copy(unsigned int in_row, unsigned int out_row)
{
  MVXV_KNOP(V2, in_row);
  MVXV_KNOP(V3, out_row);
  MVXV_KNOP(V4, 0x1);
  ADD_LK13(V2, V2, V4, 0x0);
  ADD_SK13(V3, V3, V4, 0x0);
}

static void dma_row_out(unsigned int global_row)
{
  CSR_WRITE(DMA_1_START_ADDR, global_row * ROW_WORDS);
  CSR_WRITE(DMA_1_LENGTH, ROW_WORDS);
  CSR_WRITE(DMA_1_TIMER_VAL, 0xffffffff);
  CSR_WRITE(DMA_1_PUSH_SCHEDULE, 0);
}

int main(void)
{
  row_fill(10, 0xA0);
  row_fill(12, 0xC0);
  row_fill(14, 0x00);
  row_fill(DEEP_ROW(10), 0xB0);
  row_fill(DEEP_ROW(12), 0xD0);
  row_fill(TOP_ROW(10), 0xE0);
  row_fill(TOP_ROW(12), 0x00);
  settle();

  row_copy(10, 14);
  row_copy(DEEP_ROW(10), DEEP_ROW(12));
  row_copy(TOP_ROW(10), TOP_ROW(12));
  settle();

  dma_row_out(DEEP_ROW(12));
  dma_row_out(12);
  dma_row_out(14);
  dma_row_out(TOP_ROW(12));

  while(1) {}
}
