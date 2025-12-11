#ifndef __FFT_256_3914_H__
#define __FFT_256_3914_H__

#include <stdint.h>

#include "config_word_cmul_rx4_0f.h"
#include "csr_control.h"
#include "pass_fail.h"
#include "vmem.h"
#include "xbaseband.h"

#define FFT_256_LENGTH 256
#define FFT_256_RADIX4_ROWS 16

typedef struct fft256_struct {
  int cfg_location;
  int twiddle_location_0;
  int twiddle_location_1;
  int twiddle_location_2;
  int twiddle_location_3;
  int bank_address_location_0;
  int permutation_address_location_1;
  int bank_address_location_2;
  int data_location;
  int data_location_0;
} fft256_t;

VMEM_SECTION unsigned int fft256_twiddle_0[16];
VMEM_SECTION unsigned int fft256_twiddle_1[16];
VMEM_SECTION unsigned int fft256_twiddle_2[64];
VMEM_SECTION unsigned int fft256_twiddle_3[256];
VMEM_SECTION unsigned int fft256_bank_address_0[16] = {
  0x0, 0x4, 0x8, 0xc, 0x1, 0x5, 0x9, 0xd,
  0x2, 0x6, 0xa, 0xe, 0x3, 0x7, 0xb, 0xf
};
VMEM_SECTION unsigned int fft256_permutation_address_1[16] = {
  VREG_PERM(0x0), VREG_PERM(0x3), VREG_PERM(0x6), VREG_PERM(0x9),
  VREG_PERM(0xd), VREG_PERM(0x0), VREG_PERM(0x3), VREG_PERM(0x6),
  VREG_PERM(0xa), VREG_PERM(0xd), VREG_PERM(0x0), VREG_PERM(0x3),
  VREG_PERM(0x7), VREG_PERM(0xa), VREG_PERM(0xd), VREG_PERM(0x0)
};
VMEM_SECTION unsigned int fft256_bank_address_2[16] = {
  0x0, 0x1, 0x2, 0x3, 0x0, 0x1, 0x2, 0x3,
  0x0, 0x1, 0x2, 0x3, 0x0, 0x1, 0x2, 0x3
};

#ifdef RECORD_FFT_256_STAGE_TIMES
#define FFT256_STAGE_COUNT 7
VMEM_SECTION unsigned int fft256_stage_cycles[16];
#define FFT256_STAGE_TIMER_START() do { \
  asm volatile("csrr %0, " _XSTR(TIMER_VALUE) \
      : "=r" (fft256_stage_start_clk) : : "memory"); \
} while(0)
#define FFT256_STAGE_TIMER_END(index) do { \
  asm volatile("csrr %0, " _XSTR(TIMER_VALUE) \
      : "=r" (fft256_stage_end_clk) : : "memory"); \
  fft256_stage_cycles[index] = \
      fft256_stage_end_clk - fft256_stage_start_clk; \
  SET_REG(x3, 0xf2565100u | (index)); \
  SET_REG(x4, fft256_stage_cycles[index]); \
} while(0)
#else
#define FFT256_STAGE_TIMER_START() do {} while(0)
#define FFT256_STAGE_TIMER_END(index) do {} while(0)
#endif

static const int16_t fft256_cos_q14[65] = {
  16384, 16379, 16364, 16340, 16305, 16261, 16207, 16143,
  16069, 15986, 15893, 15791, 15679, 15557, 15426, 15286,
  15137, 14978, 14811, 14635, 14449, 14256, 14053, 13842,
  13623, 13395, 13160, 12916, 12665, 12406, 12140, 11866,
  11585, 11297, 11003, 10702, 10394, 10080, 9760, 9434,
  9102, 8765, 8423, 8076, 7723, 7366, 7005, 6639,
  6270, 5897, 5520, 5139, 4756, 4370, 3981, 3590,
  3196, 2801, 2404, 2006, 1606, 1205, 804, 402,
  0
};

static unsigned int fft256_pack_complex(int real, int imag)
{
  return ((unsigned int)(uint16_t)imag << 16)
       | (unsigned int)(uint16_t)real;
}

static unsigned int fft256_twiddle_word(unsigned int index)
{
  const unsigned int wrapped = index & (FFT_256_LENGTH - 1);
  const unsigned int quadrant = wrapped >> 6;
  const unsigned int offset = wrapped & 63;
  const int cosine = fft256_cos_q14[offset];
  const int sine = fft256_cos_q14[64 - offset];

  if(quadrant == 0) {
    return fft256_pack_complex(cosine, -sine);
  }
  if(quadrant == 1) {
    return fft256_pack_complex(-sine, -cosine);
  }
  if(quadrant == 2) {
    return fft256_pack_complex(-cosine, sine);
  }
  return fft256_pack_complex(sine, cosine);
}

static void fft256_prepare_twiddles(void)
{
  for(unsigned int offset = 0; offset < 4; offset++) {
    for(unsigned int lane = 0; lane < 4; lane++) {
      fft256_twiddle_0[offset * 4 + lane] = fft256_twiddle_word(0);
      fft256_twiddle_1[offset * 4 + lane] =
          fft256_twiddle_word(offset * lane * 16);
    }
  }
  for(unsigned int row = 0; row < 4; row++) {
    for(unsigned int group = 0; group < 4; group++) {
      const unsigned int offset = row + group * 4;
      for(unsigned int lane = 0; lane < 4; lane++) {
        fft256_twiddle_2[row * 16 + group * 4 + lane] =
            fft256_twiddle_word(offset * lane * 4);
      }
    }
  }
  for(unsigned int row = 0; row < 16; row++) {
    const unsigned int row_offset = (row & 3) * 4 + (row >> 2);
    for(unsigned int group = 0; group < 4; group++) {
      const unsigned int offset = row_offset + group * 16;
      for(unsigned int lane = 0; lane < 4; lane++) {
        fft256_twiddle_3[row * 16 + group * 4 + lane] =
            fft256_twiddle_word(offset * lane);
      }
    }
  }
}

static fft256_t get_fft256_plan(unsigned int input_row,
                                unsigned int output_row)
{
  fft256_prepare_twiddles();
  return (fft256_t) {
    VMEM_ROW_ADDRESS(config_word_cmul_rx4_0f),
    VMEM_ROW_ADDRESS(fft256_twiddle_0),
    VMEM_ROW_ADDRESS(fft256_twiddle_1),
    VMEM_ROW_ADDRESS(fft256_twiddle_2),
    VMEM_ROW_ADDRESS(fft256_twiddle_3),
    VMEM_ROW_ADDRESS(fft256_bank_address_0),
    VMEM_ROW_ADDRESS(fft256_permutation_address_1),
    VMEM_ROW_ADDRESS(fft256_bank_address_2),
    input_row,
    output_row
  };
}

static void fft256_loworder_to_skew(unsigned int start_row,
                                    unsigned int num_rows,
                                    unsigned int row_stride)
{
  const unsigned int latency = 4;
  MVXV_KNOP(V0, start_row);
  MVXV_KNOP(V1, 1);
  MV_KNOP(V2, V0, 0);
  MVXV_KNOP(V3, 1 - (row_stride << VREG_PERM_SHIFT));
  MVXV_KNOP(V5, 1 - ((row_stride + 1) << VREG_PERM_SHIFT));

  for(unsigned int row = 0; row < latency; row++) {
    ADD_LK13(V0, V0, V1, 0);
  }
  for(unsigned int row = 0; row < num_rows - latency; row++) {
    ADD_LK13(V0, V0, V1, 0);
    if((row & 3) == 3) {
      ADD_SK13(V2, V2, V5, 0);
    } else {
      ADD_SK13(V2, V2, V3, 0);
    }
  }
  for(unsigned int row = num_rows - latency; row < num_rows; row++) {
    if((row & 3) == 3) {
      ADD_SK13(V2, V2, V5, 0);
    } else {
      ADD_SK13(V2, V2, V3, 0);
    }
  }
}

static void fft256_skew_to_loworder(unsigned int start_row,
                                    unsigned int num_rows,
                                    unsigned int row_stride)
{
  const unsigned int latency = 4;
  MVXV_KNOP(V0, start_row);
  MVXV_KNOP(V1, 1);
  MV_KNOP(V2, V0, 0);
  MVXV_KNOP(V3, 1 + (row_stride << VREG_PERM_SHIFT));
  MVXV_KNOP(V5, 1 + ((row_stride + 1) << VREG_PERM_SHIFT));

  for(unsigned int row = 0; row < latency; row++) {
    ADD_LK13(V0, V0, V1, 0);
  }
  for(unsigned int row = 0; row < num_rows - latency; row++) {
    ADD_LK13(V0, V0, V1, 0);
    if((row & 3) == 3) {
      ADD_SK13(V2, V2, V5, 0);
    } else {
      ADD_SK13(V2, V2, V3, 0);
    }
  }
  for(unsigned int row = num_rows - latency; row < num_rows; row++) {
    if((row & 3) == 3) {
      ADD_SK13(V2, V2, V5, 0);
    } else {
      ADD_SK13(V2, V2, V3, 0);
    }
  }
}

static void fft256_loworder_to_skew_16_stride4(unsigned int start_row)
{
  MVXV_KNOP(V0, start_row);
  MVXV_KNOP(V1, 1);
  MV_KNOP(V2, V0, 0);
  MVXV_KNOP(V3, 1 - (4 << VREG_PERM_SHIFT));
  MVXV_KNOP(V5, 1 - (5 << VREG_PERM_SHIFT));

  ADD_LK13(V0, V0, V1, 0);
  ADD_LK13(V0, V0, V1, 0);
  ADD_LK13(V0, V0, V1, 0);
  ADD_LK13(V0, V0, V1, 0);

  ADD_LK13(V0, V0, V1, 0);
  ADD_SK13(V2, V2, V3, 0);
  ADD_LK13(V0, V0, V1, 0);
  ADD_SK13(V2, V2, V3, 0);
  ADD_LK13(V0, V0, V1, 0);
  ADD_SK13(V2, V2, V3, 0);
  ADD_LK13(V0, V0, V1, 0);
  ADD_SK13(V2, V2, V5, 0);
  ADD_LK13(V0, V0, V1, 0);
  ADD_SK13(V2, V2, V3, 0);
  ADD_LK13(V0, V0, V1, 0);
  ADD_SK13(V2, V2, V3, 0);
  ADD_LK13(V0, V0, V1, 0);
  ADD_SK13(V2, V2, V3, 0);
  ADD_LK13(V0, V0, V1, 0);
  ADD_SK13(V2, V2, V5, 0);
  ADD_LK13(V0, V0, V1, 0);
  ADD_SK13(V2, V2, V3, 0);
  ADD_LK13(V0, V0, V1, 0);
  ADD_SK13(V2, V2, V3, 0);
  ADD_LK13(V0, V0, V1, 0);
  ADD_SK13(V2, V2, V3, 0);
  ADD_LK13(V0, V0, V1, 0);
  ADD_SK13(V2, V2, V5, 0);

  ADD_SK13(V2, V2, V3, 0);
  ADD_SK13(V2, V2, V3, 0);
  ADD_SK13(V2, V2, V3, 0);
  ADD_SK13(V2, V2, V5, 0);
}

static void fft256_skew_to_loworder_16_stride4(unsigned int start_row)
{
  MVXV_KNOP(V0, start_row);
  MVXV_KNOP(V1, 1);
  MV_KNOP(V2, V0, 0);
  MVXV_KNOP(V3, 1 + (4 << VREG_PERM_SHIFT));
  MVXV_KNOP(V5, 1 + (5 << VREG_PERM_SHIFT));

  ADD_LK13(V0, V0, V1, 0);
  ADD_LK13(V0, V0, V1, 0);
  ADD_LK13(V0, V0, V1, 0);
  ADD_LK13(V0, V0, V1, 0);

  ADD_LK13(V0, V0, V1, 0);
  ADD_SK13(V2, V2, V3, 0);
  ADD_LK13(V0, V0, V1, 0);
  ADD_SK13(V2, V2, V3, 0);
  ADD_LK13(V0, V0, V1, 0);
  ADD_SK13(V2, V2, V3, 0);
  ADD_LK13(V0, V0, V1, 0);
  ADD_SK13(V2, V2, V5, 0);
  ADD_LK13(V0, V0, V1, 0);
  ADD_SK13(V2, V2, V3, 0);
  ADD_LK13(V0, V0, V1, 0);
  ADD_SK13(V2, V2, V3, 0);
  ADD_LK13(V0, V0, V1, 0);
  ADD_SK13(V2, V2, V3, 0);
  ADD_LK13(V0, V0, V1, 0);
  ADD_SK13(V2, V2, V5, 0);
  ADD_LK13(V0, V0, V1, 0);
  ADD_SK13(V2, V2, V3, 0);
  ADD_LK13(V0, V0, V1, 0);
  ADD_SK13(V2, V2, V3, 0);
  ADD_LK13(V0, V0, V1, 0);
  ADD_SK13(V2, V2, V3, 0);
  ADD_LK13(V0, V0, V1, 0);
  ADD_SK13(V2, V2, V5, 0);

  ADD_SK13(V2, V2, V3, 0);
  ADD_SK13(V2, V2, V3, 0);
  ADD_SK13(V2, V2, V3, 0);
  ADD_SK13(V2, V2, V5, 0);
}

static void fft256_loworder_groups_to_skew(unsigned int start_row)
{
  MVXV_KNOP(V0, start_row);
  MVXV_KNOP(V1, 1);
  MV_KNOP(V2, V0, 0);
  MVXV_KNOP(V3, 1 - (1 << VREG_PERM_SHIFT));
  MVXV_KNOP(V5, 1 + (3 << VREG_PERM_SHIFT));

  for(unsigned int row = 0; row < 4; row++) {
    ADD_LK13(V0, V0, V1, 0);
  }
  ADD_LK13(V0, V0, V1, 0);
  ADD_SK13(V2, V2, V3, 0);
  ADD_LK13(V0, V0, V1, 0);
  ADD_SK13(V2, V2, V3, 0);
  ADD_LK13(V0, V0, V1, 0);
  ADD_SK13(V2, V2, V3, 0);
  ADD_LK13(V0, V0, V1, 0);
  ADD_SK13(V2, V2, V5, 0);
  ADD_LK13(V0, V0, V1, 0);
  ADD_SK13(V2, V2, V3, 0);
  ADD_LK13(V0, V0, V1, 0);
  ADD_SK13(V2, V2, V3, 0);
  ADD_LK13(V0, V0, V1, 0);
  ADD_SK13(V2, V2, V3, 0);
  ADD_LK13(V0, V0, V1, 0);
  ADD_SK13(V2, V2, V5, 0);
  ADD_LK13(V0, V0, V1, 0);
  ADD_SK13(V2, V2, V3, 0);
  ADD_LK13(V0, V0, V1, 0);
  ADD_SK13(V2, V2, V3, 0);
  ADD_LK13(V0, V0, V1, 0);
  ADD_SK13(V2, V2, V3, 0);
  ADD_LK13(V0, V0, V1, 0);
  ADD_SK13(V2, V2, V5, 0);
  for(unsigned int row = 0; row < 4; row++) {
    ADD_SK13(V2, V2, V3, 0);
  }
}

static void fft256_stage2_skew_to_stage3_skew(unsigned int start_row)
{
  MVXV_KNOP(V0, start_row);
  MVXV_KNOP(V1, 1);
  MVXV_KNOP(V2, start_row);

  ADD_LK13(V0, V0, V1, 0);
  ADD_LK13(V0, V0, V1, 0);
  ADD_LK13(V0, V0, V1, 0);
  ADD_LK13(V0, V0, V1, 0);

  ADD_LK13(V0, V0, V1, 0);
  MVXV_SK13(V2, start_row + 1 + (13 << VREG_PERM_SHIFT), V2);
  ADD_LK13(V0, V0, V1, 0);
  MVXV_SK13(V2, start_row + 2 + (10 << VREG_PERM_SHIFT), V2);
  ADD_LK13(V0, V0, V1, 0);
  MVXV_SK13(V2, start_row + 3 + (7 << VREG_PERM_SHIFT), V2);
  ADD_LK13(V0, V0, V1, 0);
  MVXV_SK13(V2, start_row + 4 + (15 << VREG_PERM_SHIFT), V2);
  ADD_LK13(V0, V0, V1, 0);
  MVXV_SK13(V2, start_row + 5 + (12 << VREG_PERM_SHIFT), V2);
  ADD_LK13(V0, V0, V1, 0);
  MVXV_SK13(V2, start_row + 6 + (9 << VREG_PERM_SHIFT), V2);
  ADD_LK13(V0, V0, V1, 0);
  MVXV_SK13(V2, start_row + 7 + (6 << VREG_PERM_SHIFT), V2);
  ADD_LK13(V0, V0, V1, 0);
  MVXV_SK13(V2, start_row + 8 + (14 << VREG_PERM_SHIFT), V2);
  ADD_LK13(V0, V0, V1, 0);
  MVXV_SK13(V2, start_row + 9 + (11 << VREG_PERM_SHIFT), V2);
  ADD_LK13(V0, V0, V1, 0);
  MVXV_SK13(V2, start_row + 10 + (8 << VREG_PERM_SHIFT), V2);
  ADD_LK13(V0, V0, V1, 0);
  MVXV_SK13(V2, start_row + 11 + (5 << VREG_PERM_SHIFT), V2);
  ADD_LK13(V0, V0, V1, 0);
  MVXV_SK13(V2, start_row + 12 + (13 << VREG_PERM_SHIFT), V2);

  MVXV_SK13(V2, start_row + 13 + (10 << VREG_PERM_SHIFT), V2);
  MVXV_SK13(V2, start_row + 14 + (7 << VREG_PERM_SHIFT), V2);
  MVXV_SK13(V2, start_row + 15 + (4 << VREG_PERM_SHIFT), V2);
  VNOP_SK13(V2);
}

static void fft256_stage_0(unsigned int input_row,
                           unsigned int output_row,
                           unsigned int twiddle_row,
                           unsigned int bank_address_row)
{
  MVXV_KNOP(V6, bank_address_row);
  VNOP_LK15(V6);
  MVK15V_KNOP(V0, 0);
  MVXV_KNOP(V6, input_row);
  ADD_KNOP(V0, V0, V6, 0);
  MVXV_KNOP(V4, 0);
  MVXV_KNOP(V5, 4 << VREG_PERM_SHIFT);
  MVXV_KNOP(V3, twiddle_row);

  for(unsigned int row = 0; row < 4; row++) {
    VNOP_LK8(V3);
    ADD_KNOP(V1, V0, V4, 0);
    ROL_LK9(V0, V1, V0, 0);
    ROL_KNOP(V0, V0, 0);
    ROL_KNOP(V0, V0, 0);
    if((row & 3) == 3) {
      ROL_KNOP(V0, V0, 0);
      MVXV_KNOP(V4, ((row + 1) >> 2) << VREG_PERM_SHIFT);
    } else {
      ADD_KNOP(V4, V4, V5, 0);
    }
    ROL_KNOP(V0, V0, 0);
  }

  for(unsigned int row = 4; row < 16; row++) {
    VNOP_LK8(V3);
    ADD_KNOP(V1, V0, V4, 0);
    ROL_LK9(V0, V1, V0, 0);
    ROL_KNOP(V0, V0, 0);
    ROL_KNOP(V0, V0, 0);
    if((row & 3) == 3) {
      ROL_KNOP(V0, V0, 0);
      MVXV_KNOP(V4, ((row + 1) >> 2) << VREG_PERM_SHIFT);
    } else {
      ADD_KNOP(V4, V4, V5, 0);
    }
    MVXV_KNOP(V2, output_row + row - 4);
    ROL_SK1(V0, V2, V0, 0);
  }

  for(unsigned int row = 12; row < 16; row++) {
    MVXV_KNOP(V2, output_row + row);
    VNOP_SK1(V2);
  }
}

static void fft256_stage_1(unsigned int input_row,
                           unsigned int output_row,
                           unsigned int twiddle_row,
                           unsigned int permutation_address_row)
{
  MVXV_KNOP(V5, permutation_address_row);
  VNOP_LK15(V5);
  MVK15V_KNOP(V4, 0);
  MVXV_KNOP(V0, twiddle_row);
  MVXV_KNOP(V5, input_row);
  ADD_KNOP(V1, V5, V4, 0);
  MVXV_KNOP(V5, output_row);
  ADD_KNOP(V2, V5, V4, 0);
  MVXV_KNOP(V3, 1);

  for(unsigned int row = 0; row < 4; row++) {
    VNOP_LK8(V0);
    ADD_LK9(V1, V1, V3, 0);
  }
  for(unsigned int row = 0; row < 12; row++) {
    VNOP_LK8(V0);
    ADD_LK9(V1, V1, V3, 0);
    ADD_SK1(V2, V2, V3, 0);
  }
  for(unsigned int row = 0; row < 4; row++) {
    ADD_SK1(V2, V2, V3, 0);
  }
}

static void fft256_stage_2(unsigned int input_row,
                           unsigned int output_row,
                           unsigned int twiddle_row,
                           unsigned int bank_address_row)
{
  fft256_loworder_groups_to_skew(input_row);

  MVXV_KNOP(V6, bank_address_row);
  VNOP_LK15(V6);
  MVK15V_KNOP(V0, 0);
  MV_KNOP(V7, V0, 0);
  MVXV_KNOP(V5, 1 << VREG_PERM_SHIFT);
  MVXV_KNOP(V8, input_row);
  MVXV_KNOP(V9, 1);
  MVXV_KNOP(V10, twiddle_row);
  MVXV_KNOP(V11, 4);
  MVXV_KNOP(V12, output_row);
  ADD_KNOP(V13, V8, V0, 0);
  MV_KNOP(V1, V13, 0);
  ADD_KNOP(V2, V7, V12, 0);

  for(unsigned int row = 0; row < 4; row++) {
    ADD_LK8(V10, V10, V9, 0);
    ROL_LK9(V1, V1, V1, 0);
    ADD_KNOP(V1, V1, V5, 0);
  }
  ADD_KNOP(V1, V1, V11, 0);
  SUB_KNOP(V10, V10, V11, 0);

  for(unsigned int group = 0; group < 3; group++) {
    ADD_KNOP(V8, V8, V11, 0);
    ADD_KNOP(V1, V0, V8, 0);
    for(unsigned int row = 0; row < 4; row++) {
      ADD_LK8(V10, V10, V9, 0);
      ROL_LK9(V1, V1, V1, 0);
      ADD_KNOP(V1, V1, V5, 0);
      ROL_SK1(V2, V2, V2, 0);
      SUB_KNOP(V2, V2, V5, 0);
    }
    ADD_KNOP(V12, V12, V11, 0);
    ADD_KNOP(V2, V7, V12, 0);
    SUB_KNOP(V10, V10, V11, 0);
  }

  for(unsigned int row = 0; row < 4; row++) {
    ROL_SK1(V2, V2, V2, 0);
    SUB_KNOP(V2, V2, V5, 0);
  }
}

static void fft256_stage_3_preloaded_common(unsigned int input_row,
                                             unsigned int output_row,
                                             unsigned int twiddle_row)
{
  MVXV_KNOP(V11, input_row);
  MVXV_KNOP(V12, output_row);
  MVXV_KNOP(V3, twiddle_row);

#define FFT256_STAGE3_ADVANCE_BASES(row) do { \
  ADD_KNOP(V11, V11, V5, 0); \
  if(((row) & 3) == 3 && (row) != 15) { \
    ROL_KNOP(V0, V0, 0); \
  } \
  if((row) != 15) { \
    SUB_KNOP(V12, V12, V5, 0); \
  } \
  if(((row) & 3) == 3 && (row) != 15) { \
    MVXV_KNOP(V11, input_row + ((((row) + 1) >> 2) << VREG_PERM_SHIFT)); \
    MVXV_KNOP(V12, output_row + ((16 - (((row) + 1) >> 2)) << VREG_PERM_SHIFT)); \
  } \
} while(0)

#define FFT256_STAGE3_PRIME(row, output_address) do { \
  ADD_LK8(V3, V3, V8, 0); \
  ADD_KNOP(V1, V0, V11, 0); \
  ADD_KNOP(output_address, V0, V12, 0); \
  ROL_LK9(V0, V1, V0, 0); \
  ROL_KNOP(V0, V0, 0); \
  ROL_KNOP(V0, V0, 0); \
  FFT256_STAGE3_ADVANCE_BASES(row); \
  ROL_KNOP(V0, V0, 0); \
} while(0)

#define FFT256_STAGE3_OVERLAP(row, saved_address) do { \
  ADD_LK8(V3, V3, V8, 0); \
  ADD_KNOP(V1, V0, V11, 0); \
  ADD_KNOP(V2, V0, V12, 0); \
  ROL_LK9(V0, V1, V0, 0); \
  ROL_KNOP(V0, V0, 0); \
  ROL_KNOP(V0, V0, 0); \
  FFT256_STAGE3_ADVANCE_BASES(row); \
  ROL_SK1(V0, saved_address, V0, 0); \
  MV_KNOP(saved_address, V2, 0); \
} while(0)

  FFT256_STAGE3_PRIME(0, V4);
  FFT256_STAGE3_PRIME(1, V7);
  FFT256_STAGE3_PRIME(2, V9);
  FFT256_STAGE3_PRIME(3, V10);

  FFT256_STAGE3_OVERLAP(4, V4);
  FFT256_STAGE3_OVERLAP(5, V7);
  FFT256_STAGE3_OVERLAP(6, V9);
  FFT256_STAGE3_OVERLAP(7, V10);
  FFT256_STAGE3_OVERLAP(8, V4);
  FFT256_STAGE3_OVERLAP(9, V7);
  FFT256_STAGE3_OVERLAP(10, V9);
  FFT256_STAGE3_OVERLAP(11, V10);
  FFT256_STAGE3_OVERLAP(12, V4);
  FFT256_STAGE3_OVERLAP(13, V7);
  FFT256_STAGE3_OVERLAP(14, V9);
  FFT256_STAGE3_OVERLAP(15, V10);

  VNOP_SK1(V4);
  VNOP_SK1(V7);
  VNOP_SK1(V9);
  VNOP_SK1(V10);

#undef FFT256_STAGE3_OVERLAP
#undef FFT256_STAGE3_PRIME
#undef FFT256_STAGE3_ADVANCE_BASES
}

static void fft256_stage_3_preloaded(unsigned int input_row,
                                     unsigned int output_row,
                                     unsigned int twiddle_row)
{
  MVXV_KNOP(V5, 4 << VREG_PERM_SHIFT);
  MVXV_KNOP(V8, 1);
  fft256_stage_3_preloaded_common(input_row, output_row, twiddle_row);
}

static void fft256_stage_3(unsigned int input_row,
                           unsigned int output_row,
                           unsigned int twiddle_row,
                           unsigned int bank_address_row)
{
  MVXV_KNOP(V6, bank_address_row);
  VNOP_LK15(V6);
  MVK15V_KNOP(V0, 0);
  fft256_stage_3_preloaded(input_row, output_row, twiddle_row);
}

static void fft_256_run_stages(fft256_t *plan, unsigned int stage_count)
{
  const unsigned int stage_0_row = plan->data_location + 16;
  const unsigned int stage_1_row = plan->data_location + 32;
  const unsigned int stage_2_row = plan->data_location + 48;
  unsigned int start_clk;
  unsigned int end_clk;
#ifdef RECORD_FFT_256_STAGE_TIMES
  unsigned int fft256_stage_start_clk;
  unsigned int fft256_stage_end_clk;
#endif

  CSR_READ(TIMER_VALUE, start_clk);

  FFT256_STAGE_TIMER_START();
  fft256_loworder_to_skew_16_stride4(plan->data_location);
  FFT256_STAGE_TIMER_END(0);

  FFT256_STAGE_TIMER_START();
  MVXV_KNOP(V3, plan->cfg_location);
  VNOP_LK14(V3);
  fft256_stage_0(
      plan->data_location, stage_0_row, plan->twiddle_location_0,
      plan->bank_address_location_0);
  FFT256_STAGE_TIMER_END(1);

  if(stage_count >= 2) {
    FFT256_STAGE_TIMER_START();
    fft256_stage_1(
        stage_0_row, stage_1_row, plan->twiddle_location_1,
        plan->permutation_address_location_1);
    FFT256_STAGE_TIMER_END(2);
  }
  if(stage_count >= 3) {
    FFT256_STAGE_TIMER_START();
    fft256_stage_2(
        stage_1_row, stage_2_row, plan->twiddle_location_2,
        plan->bank_address_location_2);
    FFT256_STAGE_TIMER_END(3);

    FFT256_STAGE_TIMER_START();
    if(stage_count == 3) {
      for(unsigned int group = 0; group < 4; group++) {
        fft256_skew_to_loworder(stage_2_row + group * 4, 4, 1);
      }
    } else {
      fft256_stage2_skew_to_stage3_skew(stage_2_row);
    }
    FFT256_STAGE_TIMER_END(4);
  }
  if(stage_count >= 4) {
    FFT256_STAGE_TIMER_START();
    fft256_stage_3(
        stage_2_row, plan->data_location_0, plan->twiddle_location_3,
        plan->bank_address_location_0);
    FFT256_STAGE_TIMER_END(5);

    FFT256_STAGE_TIMER_START();
    fft256_skew_to_loworder_16_stride4(plan->data_location_0);
    FFT256_STAGE_TIMER_END(6);
  }

  CSR_READ(TIMER_VALUE, end_clk);
  *pass_fail_1 = end_clk - start_clk;
#ifdef RECORD_FFT_256_EXECUTION_TIME
  SET_REG(x3, 0xf256c001);
  SET_REG(x3, end_clk - start_clk);
#endif
}

static void fft_256_run(fft256_t *plan)
{
  fft_256_run_stages(plan, 4);
}

#endif
