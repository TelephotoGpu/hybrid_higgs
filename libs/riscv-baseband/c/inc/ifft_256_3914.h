#ifndef __IFFT_256_3914_H__
#define __IFFT_256_3914_H__

#include "fft_256_3914.h"

#define IFFT_256_LENGTH FFT_256_LENGTH

typedef fft256_t ifft256_t;

// Lane d selects source lane d + descriptor[d], so -d uses -2d mod 16.
VMEM_SECTION unsigned int ifft256_reverse_address_0[16] = {
  0x0000, 0xe00f, 0xc00f, 0xa00f,
  0x800f, 0x600f, 0x400f, 0x200f,
  0x000f, 0xe00f, 0xc00f, 0xa00f,
  0x800f, 0x600f, 0x400f, 0x200f
};

VMEM_SECTION unsigned int ifft256_reverse_address_delta[16] = {
  0x000f, 0x0fff, 0x0fff, 0x0fff,
  0x0fff, 0x0fff, 0x0fff, 0x0fff,
  0x0fff, 0x0fff, 0x0fff, 0x0fff,
  0x0fff, 0x0fff, 0x0fff, 0x0fff
};

static ifft256_t get_ifft256_plan(unsigned int input_row,
                                  unsigned int output_row)
{
  return get_fft256_plan(input_row, output_row);
}

static void ifft256_reverse_copy(unsigned int input_row,
                                 unsigned int output_row)
{
  MVXV_KNOP(V6, VMEM_ROW_ADDRESS(ifft256_reverse_address_0));
  VNOP_LK15(V6);
  MVK15V_KNOP(V0, 0);
  MVXV_KNOP(V6, input_row);
  ADD_KNOP(V0, V0, V6, 0);

  MVXV_KNOP(V6, VMEM_ROW_ADDRESS(ifft256_reverse_address_delta));
  VNOP_LK15(V6);
  MVK15V_KNOP(V4, 0);
  MVXV_KNOP(V1, 1);
  MVXV_KNOP(V2, output_row);

  ADD_LK13(V0, V0, V4, 0);
  SUB_LK13(V0, V0, V1, 0);
  SUB_LK13(V0, V0, V1, 0);
  SUB_LK13(V0, V0, V1, 0);

  SUB_LK13(V0, V0, V1, 0);
  ADD_SK13(V2, V2, V1, 0);
  SUB_LK13(V0, V0, V1, 0);
  ADD_SK13(V2, V2, V1, 0);
  SUB_LK13(V0, V0, V1, 0);
  ADD_SK13(V2, V2, V1, 0);
  SUB_LK13(V0, V0, V1, 0);
  ADD_SK13(V2, V2, V1, 0);
  SUB_LK13(V0, V0, V1, 0);
  ADD_SK13(V2, V2, V1, 0);
  SUB_LK13(V0, V0, V1, 0);
  ADD_SK13(V2, V2, V1, 0);
  SUB_LK13(V0, V0, V1, 0);
  ADD_SK13(V2, V2, V1, 0);
  SUB_LK13(V0, V0, V1, 0);
  ADD_SK13(V2, V2, V1, 0);
  SUB_LK13(V0, V0, V1, 0);
  ADD_SK13(V2, V2, V1, 0);
  SUB_LK13(V0, V0, V1, 0);
  ADD_SK13(V2, V2, V1, 0);
  SUB_LK13(V0, V0, V1, 0);
  ADD_SK13(V2, V2, V1, 0);
  VNOP_LK13(V0);
  ADD_SK13(V2, V2, V1, 0);

  ADD_SK13(V2, V2, V1, 0);
  ADD_SK13(V2, V2, V1, 0);
  ADD_SK13(V2, V2, V1, 0);
  VNOP_SK13(V2);
}

static void ifft_256_run(ifft256_t *plan)
{
  fft256_t fft_plan = *plan;
  const unsigned int output_row = plan->data_location_0;
  unsigned int start_clk;
  unsigned int end_clk;

  fft_plan.data_location = output_row;
  fft_plan.data_location_0 = output_row;

  CSR_READ(TIMER_VALUE, start_clk);
  ifft256_reverse_copy(plan->data_location, output_row);
  fft_256_run_stages(&fft_plan, 4);
  CSR_READ(TIMER_VALUE, end_clk);
  *pass_fail_1 = end_clk - start_clk;
}

#endif
