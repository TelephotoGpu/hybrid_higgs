#ifndef __IFFT_512_3914_H__
#define __IFFT_512_3914_H__

#include "fft_512_3914.h"

typedef fft512_t ifft512_t;

static ifft512_t get_ifft512_plan(unsigned int input_row,
                                  unsigned int output_row)
{
  return get_fft512_negated_plan(input_row, output_row);
}

static void ifft_512_run(ifft512_t *plan)
{
  fft_512_run(plan);
}

#ifdef IFFT_512_INCLUDE_VERIFICATION
static int ifft_512_result_check(int benchmark_start_row,
                                 int result_start_row,
                                 int total_sample)
{
  return fft_512_result_check(
      benchmark_start_row, result_start_row, total_sample);
}
#endif

#endif
