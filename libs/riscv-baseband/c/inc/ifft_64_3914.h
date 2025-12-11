#ifndef __IFFT_64_3914_H__
#define __IFFT_64_3914_H__

#include "fft_64_3914.h"

#define IFFT_64_LENGTH FFT_64_LENGTH

typedef fft64_t ifft64_t;

static ifft64_t get_ifft64_plan(unsigned int input_row,
                                unsigned int output_row)
{
  return get_fft64_negated_plan(input_row, output_row);
}

static void ifft_64_run(ifft64_t *plan)
{
  fft_64_run(plan);
}

#endif
