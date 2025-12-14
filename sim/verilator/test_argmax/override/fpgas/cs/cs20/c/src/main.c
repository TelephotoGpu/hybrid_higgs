#include "xbaseband.h"
#include "vmem.h"
#include "csr_control.h"
#include "bootloader.h"
#include "pass_fail.h"
#include "ringbus.h"
#include "platform.h"
#include "argmax.h"

#include "ringbus2_pre.h"
#define OUR_RING_ENUM RING_ENUM_CS20
#include "ringbus2_post.h"

#ifndef PLATFORM_HAS_DP_ARGMAX
#error "this datapath has no argmax"
#endif

#define ROWS 4
#define SEARCHES 5

VMEM_SECTION unsigned short cfg_enable[PLATFORM_DP_CFG_SHORTS] =
    DP_CONFIG_INIT_ARGMAX(MAGSQ, OFF, 0, DP_ARGMAX_ENABLE);
VMEM_SECTION unsigned short cfg_flush[PLATFORM_DP_CFG_SHORTS] =
    DP_CONFIG_INIT_ARGMAX(MAGSQ, OFF, 0, DP_ARGMAX_ENABLE | DP_ARGMAX_FLUSH);

VMEM_SECTION unsigned int k8_rows[ROWS * 16];
VMEM_SECTION unsigned int k9_rows[ROWS * 16];
VMEM_SECTION unsigned int out_rows[ROWS * 16];
VMEM_SECTION unsigned int zero_row[16];
VMEM_SECTION unsigned int result_row[16];

#define BUF_ROWS 64
VMEM_SECTION unsigned int buf[BUF_ROWS * 16];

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

static unsigned int lcg_state = 12345;
static int lcg(void)
{
  lcg_state = lcg_state * 1103515245u + 12345u;
  return (int)((lcg_state >> 16) % 601) - 300;
}

static unsigned int pack(int re, int im)
{
  return ((unsigned int)im << 16) | ((unsigned int)re & 0xffff);
}

static void fill_noise(void)
{
  for(int i = 0; i < ROWS * 16; i++)
    {
      k8_rows[i] = pack(lcg(), lcg());
      k9_rows[i] = pack(lcg(), lcg());
    }
}

// two beats per row; each beat is 8 K8 lanes then 8 K9 lanes
static int stream_index(int row, int src, int j)
{
  return (row * 2 + (j >> 3)) * 16 + src * 8 + (j & 7);
}

static int expected(int *max_mag)
{
  int best = -1;
  int best_idx = 0;
  for(int row = 0; row < ROWS; row++)
    for(int src = 0; src < 2; src++)
      for(int j = 0; j < 16; j++)
        {
          unsigned int w = (src ? k9_rows : k8_rows)[row * 16 + j];
          int re = (short)(w & 0xffff);
          int im = (short)(w >> 16);
          int mag = re * re + im * im;
          int idx = stream_index(row, src, j);
          if(mag > best || (mag == best && idx < best_idx))
            {
              best = mag;
              best_idx = idx;
            }
        }
  *max_mag = best;
  return best_idx;
}

static void run_search(void)
{
  unsigned int cfg_en = VMEM_ADDRESS(cfg_enable);
  unsigned int cfg_fl = VMEM_ADDRESS(cfg_flush);
  unsigned int k8 = VMEM_ADDRESS(k8_rows);
  unsigned int k9 = VMEM_ADDRESS(k9_rows);
  unsigned int out = VMEM_ADDRESS(out_rows);
  unsigned int zero = VMEM_ADDRESS(zero_row);
  unsigned int res = VMEM_ADDRESS(result_row);

  MVXV_KNOP(V0, cfg_en);
  VNOP_LK14(V0);
  STALL(10);
  STALL(10);
  STALL(10);

  for(int r = 0; r < ROWS; r++)
    {
      MVXV_KNOP(V1, k8 + r);
      MVXV_KNOP(V2, k9 + r);
      MVXV_KNOP(V3, out + r);
      VNOP_LK8(V1);
      VNOP_LK9(V2);
      VNOP_SK1(V3);
      STALL(10);
      STALL(10);
    }
  STALL(10);
  STALL(10);
  STALL(10);

  MVXV_KNOP(V0, cfg_fl);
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
  STALL(10);
  STALL(10);
  STALL(10);
}

int main(void)
{
  int pass = 1;

  report_test_results(0xdeadbeef);

  for(int s = 0; s < SEARCHES; s++)
    {
      fill_noise();
      if(s == 0)
        {
          k8_rows[2 * 16 + 11] = pack(1000, -700);
        }
      else if(s == 1)
        {
          k9_rows[3 * 16 + 5] = pack(-900, 900);
        }
      else if(s == 3)
        {
          k9_rows[1 * 16 + 13] = pack(800, 800);
        }
      else if(s == 4)
        {
          k8_rows[0 * 16 + 7] = pack(-1100, 0);
        }
      else
        {
          // tie between K9 row 0 sample 2 and K8 row 3 sample 0: lowest index wins
          k9_rows[0 * 16 + 2] = pack(1200, 0);
          k8_rows[3 * 16 + 0] = pack(0, -1200);
        }

      int max_mag;
      int idx_expect = expected(&max_mag);
      run_search();

      unsigned int base = VMEM_ADDRESS(result_row) * 16;
      unsigned int rest = 0;
      for(int i = 3; i < 16; i++)
        {
          rest |= vector_memory[base + i];
        }
      unsigned int idx = vector_memory[base + 2];
      if(vector_memory[base + 0] != (unsigned int)max_mag ||
         vector_memory[base + 1] != 0 || rest != 0 ||
         idx != (unsigned int)idx_expect)
        {
          pass = 0;
        }
      report_test_results(idx);
    }

  // helper on one contiguous buffer of arbitrary vectors
  static const int peaks[3] = {0, 517, 1023};
  for(int t = 0; t < 4; t++)
    {
      for(int i = 0; i < BUF_ROWS * 16; i++)
        {
          buf[i] = pack(lcg(), lcg());
        }
      int at = (t < 3) ? peaks[t] : 700;
      buf[at] = (t < 3) ? pack(-1500, 2000) : pack(-32768, -32768);

      unsigned int best = 0;
      int best_at = 0;
      for(int i = 0; i < BUF_ROWS * 16; i++)
        {
          int re = (short)(buf[i] & 0xffff);
          int im = (short)(buf[i] >> 16);
          unsigned int mag = (unsigned int)(re * re) + (unsigned int)(im * im);
          if(mag > best)
            {
              best = mag;
              best_at = i;
            }
        }

      xbb_argmax_result r;
      unsigned int sample = xbb_argmax_buffer(VMEM_ADDRESS(buf), BUF_ROWS, &r);
      if(sample != (unsigned int)best_at || r.max_lo != best || r.max_hi != 0)
        {
          pass = 0;
        }
      report_test_results(sample);
    }

  report_test_results(pass ? 0xf : 0x0);
  while(1) {}
}
