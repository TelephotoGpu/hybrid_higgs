#include "xbaseband.h"
#include "vmem.h"
#include "csr_control.h"
#include "bootloader.h"
#include "pass_fail.h"
#include "ringbus.h"
#include "platform.h"
#include "dma.h"
#include "tb_inject_mem.h"
#include "argmax.h"

#include "ringbus2_pre.h"
#define OUR_RING_ENUM RING_ENUM_CS31
#include "ringbus2_post.h"

#ifndef PLATFORM_HAS_DP_ARGMAX
#error "this datapath has no argmax"
#endif

#define ITERATIONS 12
#define DMA_ROWS 8
#define DMA_WORDS (DMA_ROWS * 16)
#define BUF_ROWS 16
#define HALF_ROWS (BUF_ROWS / 2)
#define SENTINEL 0xdeadc0deu
#define POLL_LIMIT 400000

// words arriving on the DMA-in stream are DMA_IN_BASE + running index
#define DMA_IN_BASE 0xC0000000u
#define DMA_OUT_BASE 0xB0000000u

VMEM_SECTION unsigned int dma_in_buf[DMA_WORDS];
VMEM_SECTION unsigned int dma_out_buf[DMA_WORDS];
VMEM_SECTION unsigned int search_buf[BUF_ROWS * 16];
VMEM_SECTION unsigned int scratch_rows[HALF_ROWS * 16];

#define VM(arr) (vector_memory + VMEM_ADDRESS(arr) * 16)

void report_test_results(unsigned int data)
{
  unsigned int occupancy;

  while(1)
    {
      CSR_READ(RINGBUS_SCHEDULE_OCCUPANCY, occupancy);
      if(occupancy < RINGBUS_SCHEDULE_DEPTH)
        {
          break;
        }
    }

  CSR_WRITE(RINGBUS_WRITE_ADDR, RING_ADDR_PC);
  CSR_WRITE(RINGBUS_WRITE_DATA, data);
  CSR_WRITE(RINGBUS_WRITE_EN, 0);
}

static unsigned int rng_state = 1;
static unsigned int rng(void)
{
  rng_state ^= rng_state << 13;
  rng_state ^= rng_state >> 17;
  rng_state ^= rng_state << 5;
  return rng_state;
}

static unsigned int pack(int re, int im)
{
  return ((unsigned int)im << 16) | ((unsigned int)re & 0xffff);
}

static int noise(void)
{
  return (int)(rng() % 601) - 300;
}

// random instruction pacing, 0 means the next instruction issues back to back
static void rnd_stall(void)
{
  unsigned int n = rng();
  unsigned int mode = n & 3;
  n = (n >> 2) & 0x1f;
  if(mode == 0)
    {
      return;
    }
  if(mode != 1)
    {
      n &= 3;
    }
  while(n--)
    {
      STALL(1);
    }
}

static int wait_for_change(volatile unsigned int *p)
{
  for(unsigned int i = 0; i < POLL_LIMIT; i++)
    {
      if(*p != SENTINEL)
        {
          return 1;
        }
    }
  return 0;
}

// Paced argmax over search_buf (first half on K8, second half on K9).
// Returns 0 on a timeout. Result is the sample number.
static unsigned int stage_it;
static int search_paced(unsigned int *sample, unsigned int *max_lo)
{
  unsigned int cfg_search = VMEM_ADDRESS(xbb_argmax_cfg_search);
  unsigned int cfg_flush = VMEM_ADDRESS(xbb_argmax_cfg_flush);
  unsigned int zero = VMEM_ADDRESS(xbb_argmax_zero_row);
  unsigned int res = VMEM_ADDRESS(xbb_argmax_result_row);
  unsigned int k8 = VMEM_ADDRESS(search_buf);
  unsigned int k9 = k8 + HALF_ROWS;
  unsigned int scr = VMEM_ADDRESS(scratch_rows);

  for(unsigned int r = 0; r < HALF_ROWS; r++)
    {
      VM(scratch_rows)[r * 16] = SENTINEL;
    }
  VM(xbb_argmax_result_row)[2] = SENTINEL;

  MVXV_KNOP(V0, cfg_search);
  VNOP_LK14(V0);
  STALL(10);
  STALL(10);
  STALL(10);

  for(unsigned int r = 0; r < HALF_ROWS; r++)
    {
      MVXV_KNOP(V1, k8 + r);
      MVXV_KNOP(V2, k9 + r);
      MVXV_KNOP(V3, scr + r);
      VNOP_LK8(V1);
      VNOP_LK9(V2);
      VNOP_SK1(V3);
      rnd_stall();
    }

  report_test_results(0x3000 + stage_it);
  // the last SK1 lands last; once it is visible every row has gone through
  if(!wait_for_change(VM(scratch_rows) + (HALF_ROWS - 1) * 16))
    {
      return 0;
    }

  report_test_results(0x4000 + stage_it);
  MVXV_KNOP(V0, cfg_flush);
  VNOP_LK14(V0);
  STALL(10);
  STALL(10);
  STALL(10);

  MVXV_KNOP(V1, zero);
  MVXV_KNOP(V2, zero);
  MVXV_KNOP(V3, res);
  VNOP_LK8(V1);
  VNOP_LK9(V2);
  VNOP_SK1(V3);

  if(!wait_for_change(VM(xbb_argmax_result_row) + 2))
    {
      return 0;
    }
  STALL(10);
  STALL(10);

  volatile unsigned int *r = VM(xbb_argmax_result_row);
  unsigned int idx = r[2];
  *max_lo = r[0];
  *sample = xbb_argmax_stream_to_sample(idx, HALF_ROWS);
  return 1;
}

// one random search with a unique planted peak; returns 1 on pass
static int run_one_search(void)
{
  volatile unsigned int *b = VM(search_buf);
  for(unsigned int i = 0; i < BUF_ROWS * 16; i++)
    {
      b[i] = pack(noise(), noise());
    }
  unsigned int at = rng() % (BUF_ROWS * 16);
  int re = 1000 + (int)(rng() % 20000);
  int im = (int)(rng() % 20000);
  if(rng() & 1)
    {
      re = -re;
    }
  if(rng() & 1)
    {
      im = -im;
    }
  b[at] = pack(re, im);

  unsigned int best = 0;
  unsigned int best_at = 0;
  for(unsigned int i = 0; i < BUF_ROWS * 16; i++)
    {
      int x = (short)(b[i] & 0xffff);
      int y = (short)(b[i] >> 16);
      unsigned int mag = (unsigned int)(x * x) + (unsigned int)(y * y);
      if(mag > best)
        {
          best = mag;
          best_at = i;
        }
    }

  unsigned int sample;
  unsigned int max_lo;
  if(!search_paced(&sample, &max_lo))
    {
      return 0;
    }
  return sample == best_at && max_lo == best;
}

int main(void)
{
  int pass = 1;
  unsigned int searches = 0;

  CSR_WRITE(DMA_0_FLUSH_SCHEDULE, 0);
  CSR_WRITE(DMA_1_FLUSH_SCHEDULE, 0);

  report_test_results(0xdeadbeef);

  rng_state = get_tb_seed() | 1;
  for(int i = 0; i < 8; i++)
    {
      rng();
    }

  volatile unsigned int *in = VM(dma_in_buf);
  volatile unsigned int *out = VM(dma_out_buf);

  // constant, so a DMA-out still draining never sees changing data
  for(unsigned int i = 0; i < DMA_WORDS; i++)
    {
      out[i] = DMA_OUT_BASE + i;
    }

  for(unsigned int it = 0; it < ITERATIONS; it++)
    {
      stage_it = it;
      for(unsigned int i = 0; i < DMA_WORDS; i++)
        {
          in[i] = SENTINEL;
        }

      // two different VMEM buffers move while the argmax runs
      dma_block_get(VMEM_DMA_ADDRESS(dma_in_buf), DMA_WORDS);
      dma_block_send(VMEM_DMA_ADDRESS(dma_out_buf), DMA_WORDS);

      do
        {
          if(!run_one_search())
            {
              pass = 0;
            }
          searches++;
        }
      while(in[DMA_WORDS - 1] == SENTINEL && searches < 100000);

      if(!wait_for_change(in + DMA_WORDS - 1))
        {
          pass = 0;
        }
      for(unsigned int i = 0; i < DMA_WORDS; i++)
        {
          if(in[i] != DMA_IN_BASE + it * DMA_WORDS + i)
            {
              pass = 0;
            }
        }
      report_test_results(pass ? 0x100 + it : 0xbad00000 + it);
    }

  // let the last DMA-out drain before the testbench inspects the stream
  for(int i = 0; i < 2000; i++)
    {
      STALL(100);
    }

  report_test_results(pass ? 0xf : 0x0);
  while(1) {}
}
