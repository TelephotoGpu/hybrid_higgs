#ifndef __FFT_64_3914_H__
#define __FFT_64_3914_H__

#include <stdint.h>

#include "config_word_cmul_rx4_0f.h"
#include "csr_control.h"
#include "pass_fail.h"
#include "vmem.h"
#include "xbaseband.h"

#define FFT_64_LENGTH 64

typedef struct fft64_struct {
  int cfg_location;
  int data_location;
  int data_location_0;
  int twiddle_location;
  int stage_0_address_location;
  int stage_1_address_location;
  int stage_2_address_location;
  int final_address_location;
  int stage_0_address_mode;
} fft64_t;

VMEM_SECTION unsigned int fft64_twiddles[192];
VMEM_SECTION unsigned int fft64_stage_0_addresses[64];
VMEM_SECTION unsigned int fft64_stage_1_addresses[64];
VMEM_SECTION unsigned int fft64_stage_2_addresses[64];
VMEM_SECTION unsigned int fft64_final_addresses[64];
VMEM_SECTION unsigned int fft64_address_masks[48];
VMEM_SECTION unsigned int fft64_inverse_address_correction[16];

static const int16_t fft64_cos_q14[17] = {
  16384, 16305, 16069, 15679, 15137, 14449, 13623, 12665,
  11585, 10394, 9102, 7723, 6270, 4756, 3196, 1606, 0
};

static unsigned int fft64_pack_complex(int real, int imag)
{
  return ((unsigned int)(uint16_t)imag << 16)
       | (unsigned int)(uint16_t)real;
}

static unsigned int fft64_twiddle_word(unsigned int index)
{
  const unsigned int wrapped = index & (FFT_64_LENGTH - 1);
  const unsigned int quadrant = wrapped >> 4;
  const unsigned int offset = wrapped & 15;
  const int cosine = fft64_cos_q14[offset];
  const int sine = fft64_cos_q14[16 - offset];

  if(quadrant == 0) {
    return fft64_pack_complex(cosine, -sine);
  }
  if(quadrant == 1) {
    return fft64_pack_complex(-sine, -cosine);
  }
  if(quadrant == 2) {
    return fft64_pack_complex(-cosine, sine);
  }
  return fft64_pack_complex(sine, cosine);
}

static unsigned int fft64_reverse_base4(unsigned int value)
{
  return ((value & 3) << 4) | (value & 12) | ((value >> 4) & 3);
}

static void fft64_set_address(unsigned int *addresses,
                              unsigned int transaction,
                              unsigned int destination_lane,
                              unsigned int source_row,
                              unsigned int source_lane)
{
  addresses[transaction * 16 + destination_lane] |=
      ((source_lane - destination_lane) & 15) << VREG_PERM_SHIFT;
  addresses[transaction * 16 + source_lane] |= source_row;
}

static unsigned int fft64_packed_logical(unsigned int stage,
                                         unsigned int packed_index)
{
  const unsigned int span = 1u << ((stage + 1) * 2);
  const unsigned int quarter = span >> 2;
  const unsigned int butterfly = packed_index >> 2;
  const unsigned int lane = packed_index & 3;
  const unsigned int butterflies_per_span = quarter;
  const unsigned int start =
      (butterfly / butterflies_per_span) * span;
  const unsigned int offset = butterfly % butterflies_per_span;
  return start + offset + quarter * lane;
}

static unsigned int fft64_packed_position(unsigned int stage,
                                          unsigned int logical_index)
{
  for(unsigned int packed_index = 0; packed_index < FFT_64_LENGTH;
      packed_index++) {
    if(fft64_packed_logical(stage, packed_index) == logical_index) {
      return packed_index;
    }
  }
  return 0;
}

static void fft64_prepare_twiddles(void)
{
  for(unsigned int stage = 0; stage < 3; stage++) {
    const unsigned int span = 1u << ((stage + 1) * 2);
    const unsigned int quarter = span >> 2;
    const unsigned int stride = FFT_64_LENGTH / span;
    for(unsigned int packed_index = 0;
        packed_index < FFT_64_LENGTH; packed_index++) {
      const unsigned int butterfly = packed_index >> 2;
      const unsigned int lane = packed_index & 3;
      const unsigned int offset = butterfly % quarter;
      fft64_twiddles[stage * FFT_64_LENGTH + packed_index] =
          fft64_twiddle_word(offset * lane * stride);
    }
  }
}

static void fft64_prepare_layout_addresses(unsigned int input_row,
                                           unsigned int negate_input)
{
  const unsigned int stage_0_row = input_row + 16;
  const unsigned int stage_1_row = input_row + 24;
  const unsigned int stage_2_row = input_row + 32;

  for(unsigned int index = 0; index < FFT_64_LENGTH; index++) {
    fft64_stage_0_addresses[index] = 0;
    fft64_stage_1_addresses[index] = 0;
    fft64_stage_2_addresses[index] = 0;
    fft64_final_addresses[index] = 0;
  }
  for(unsigned int transaction = 1; transaction < 4; transaction++) {
    for(unsigned int lane = 0; lane < 16; lane++) {
      const unsigned int base_row = lane & 3;
      const unsigned int shifted_row = (base_row - transaction) & 3;
      fft64_address_masks[(transaction - 1) * 16 + lane] =
          ((shifted_row - base_row) & VREG_BADDR_MASK)
          | (transaction << VREG_PERM_SHIFT);
    }
  }
  for(unsigned int lane = 0; lane < 16; lane++) {
    /* All three inverse stage-0 address deltas share this high-field fixup. */
    const unsigned int correction =
        lane == 0 ? 15 : (lane < 4 ? 11 : 12);
    fft64_inverse_address_correction[lane] = correction << VREG_PERM_SHIFT;
  }

  for(unsigned int row = 0; row < 4; row++) {
    for(unsigned int lane = 0; lane < 16; lane++) {
      const unsigned int index = row * 16 + lane;
      const unsigned int stage_0_logical =
          fft64_packed_logical(0, index);
      unsigned int stage_0_source =
          fft64_reverse_base4(stage_0_logical);
      if(negate_input) {
        stage_0_source = (-stage_0_source) & (FFT_64_LENGTH - 1);
      }
      const unsigned int stage_0_source_row = stage_0_source >> 4;
      const unsigned int stage_0_source_lane =
          ((stage_0_source & 15) + stage_0_source_row) & 15;
      fft64_set_address(
          fft64_stage_0_addresses, row, lane,
          input_row + stage_0_source_row, stage_0_source_lane);

      const unsigned int stage_1_logical =
          fft64_packed_logical(1, index);
      const unsigned int stage_1_source =
          fft64_packed_position(0, stage_1_logical);
      fft64_set_address(
          fft64_stage_1_addresses, row, lane,
          stage_0_row + (stage_1_source >> 4),
          stage_1_source & 15);

      const unsigned int stage_2_logical =
          fft64_packed_logical(2, index);
      const unsigned int stage_2_source =
          fft64_packed_position(1, stage_2_logical);
      const unsigned int stage_2_source_row = stage_2_source >> 4;
      const unsigned int stage_2_source_lane =
          ((stage_2_source & 15) + stage_2_source_row) & 15;
      fft64_set_address(
          fft64_stage_2_addresses, row, lane,
          stage_1_row + stage_2_source_row, stage_2_source_lane);

      const unsigned int final_logical = index;
      const unsigned int final_source =
          fft64_packed_position(2, final_logical);
      const unsigned int final_source_row = final_source >> 4;
      const unsigned int final_source_lane =
          ((final_source & 15) + final_source_row) & 15;
      fft64_set_address(
          fft64_final_addresses, row, lane,
          stage_2_row + final_source_row, final_source_lane);
    }
  }

}

static fft64_t get_fft64_plan_internal(unsigned int input_row,
                                       unsigned int output_row,
                                       unsigned int negate_input)
{
  fft64_prepare_twiddles();
  fft64_prepare_layout_addresses(input_row, negate_input);

  MVXV_KNOP(V6, VMEM_ROW_ADDRESS(fft64_address_masks));
  VNOP_LK15(V6);
  MVK15V_KNOP(V12, 0);
  MVXV_KNOP(V6, VMEM_ROW_ADDRESS(fft64_address_masks) + 1);
  VNOP_LK15(V6);
  MVK15V_KNOP(V13, 0);
  MVXV_KNOP(V6, VMEM_ROW_ADDRESS(fft64_address_masks) + 2);
  VNOP_LK15(V6);
  MVK15V_KNOP(V14, 0);
  MVXV_KNOP(V6, VMEM_ROW_ADDRESS(fft64_inverse_address_correction));
  VNOP_LK15(V6);
  MVK15V_KNOP(V15, 0);

  return (fft64_t) {
    VMEM_ROW_ADDRESS(config_word_cmul_rx4_0f),
    input_row,
    output_row,
    VMEM_ROW_ADDRESS(fft64_twiddles),
    VMEM_ROW_ADDRESS(fft64_stage_0_addresses),
    VMEM_ROW_ADDRESS(fft64_stage_1_addresses),
    VMEM_ROW_ADDRESS(fft64_stage_2_addresses),
    VMEM_ROW_ADDRESS(fft64_final_addresses),
    negate_input ? 3 : 2
  };
}

static fft64_t get_fft64_plan(unsigned int input_row,
                              unsigned int output_row)
{
  return get_fft64_plan_internal(input_row, output_row, 0);
}

static fft64_t get_fft64_negated_plan(unsigned int input_row,
                                      unsigned int output_row)
{
  return get_fft64_plan_internal(input_row, output_row, 1);
}

static void fft64_initial_skew(unsigned int input_row)
{
  MVXV_KNOP(V0, input_row);
  MVXV_KNOP(V1, input_row + 1 + (15 << VREG_PERM_SHIFT));
  MVXV_KNOP(V2, input_row + 2 + (14 << VREG_PERM_SHIFT));
  MVXV_KNOP(V3, input_row + 3 + (13 << VREG_PERM_SHIFT));

  VNOP_LK13(V0);
  VNOP_LK13(V1);
  VNOP_LK13(V2);
  VNOP_LK13(V3);

  MVXV_KNOP(V6, input_row);
  MVXV_KNOP(V5, 1);
  ADD_SK13(V6, V6, V5, 0);
  ADD_SK13(V6, V6, V5, 0);
  ADD_SK13(V6, V6, V5, 0);
  ADD_SK13(V6, V6, V5, 0);
}

static void fft64_final_layout(unsigned int address_row,
                               unsigned int output_row)
{
  MVXV_KNOP(V6, address_row);
  VNOP_LK15(V6);
  MVK15V_KNOP(V4, 0);
  ADD_KNOP(V7, V4, V12, 0);
  ADD_KNOP(V9, V4, V13, 0);
  ADD_KNOP(V10, V4, V14, 0);

  VNOP_LK13(V4);
  VNOP_LK13(V7);
  VNOP_LK13(V9);
  VNOP_LK13(V10);

  MVXV_KNOP(V2, output_row);
  MVXV_KNOP(V3, 1);
  ADD_SK13(V2, V2, V3, 0);
  ADD_SK13(V2, V2, V3, 0);
  ADD_SK13(V2, V2, V3, 0);
  ADD_SK13(V2, V2, V3, 0);
}

static void fft64_stage_4(unsigned int address_row,
                          unsigned int twiddle_row,
                          unsigned int output_row,
                          unsigned int address_mode,
                          unsigned int skew_output)
{
  MVXV_KNOP(V6, address_row);
  VNOP_LK15(V6);
  MVK15V_KNOP(V4, 0);
  if(address_mode == 1) {
    MVXV_KNOP(V3, 1);
    ADD_KNOP(V7, V4, V3, 0);
    ADD_KNOP(V9, V7, V3, 0);
    ADD_KNOP(V10, V9, V3, 0);
  } else if(address_mode == 2) {
    ADD_KNOP(V7, V4, V12, 0);
    ADD_KNOP(V9, V4, V13, 0);
    ADD_KNOP(V10, V4, V14, 0);
  } else if(address_mode == 3) {
    ADD_KNOP(V7, V4, V14, 0);
    ADD_KNOP(V7, V7, V15, 0);
    ADD_KNOP(V9, V4, V13, 0);
    ADD_KNOP(V9, V9, V15, 0);
    ADD_KNOP(V10, V4, V12, 0);
    ADD_KNOP(V10, V10, V15, 0);
  } else {
    MVXV_KNOP(V6, address_row + 1);
    VNOP_LK15(V6);
    MVK15V_KNOP(V7, 0);
    MVXV_KNOP(V6, address_row + 2);
    VNOP_LK15(V6);
    MVK15V_KNOP(V9, 0);
    MVXV_KNOP(V6, address_row + 3);
    VNOP_LK15(V6);
    MVK15V_KNOP(V10, 0);
  }

  if(skew_output) {
    MVXV_KNOP(V1, output_row);
    MVXV_KNOP(V5, output_row + 1 + (15 << VREG_PERM_SHIFT));
    MVXV_KNOP(V6, output_row + 2 + (14 << VREG_PERM_SHIFT));
    MVXV_KNOP(V11, output_row + 3 + (13 << VREG_PERM_SHIFT));
  }

  MVXV_KNOP(V0, twiddle_row);
  MVXV_KNOP(V3, 1);
  ADD_LK8(V0, V0, V3, 0);
  VNOP_LK9(V4);
  ADD_LK8(V0, V0, V3, 0);
  VNOP_LK9(V7);
  ADD_LK8(V0, V0, V3, 0);
  VNOP_LK9(V9);
  ADD_LK8(V0, V0, V3, 0);
  VNOP_LK9(V10);

  if(skew_output) {
    VNOP_SK1(V1);
    VNOP_SK1(V5);
    VNOP_SK1(V6);
    VNOP_SK1(V11);
  } else {
    MVXV_KNOP(V2, output_row);
    MVXV_KNOP(V3, 1);
    ADD_SK1(V2, V2, V3, 0);
    ADD_SK1(V2, V2, V3, 0);
    ADD_SK1(V2, V2, V3, 0);
    ADD_SK1(V2, V2, V3, 0);
  }
}

static void fft_64_run(fft64_t *plan)
{
  const unsigned int stage_0_row = plan->data_location + 16;
  const unsigned int stage_1_row = plan->data_location + 24;
  const unsigned int stage_2_row = plan->data_location + 32;
  unsigned int start_clk;
  unsigned int end_clk;

  CSR_READ(TIMER_VALUE, start_clk);

  fft64_initial_skew(plan->data_location);

  MVXV_KNOP(V0, plan->cfg_location);
  VNOP_LK14(V0);
  fft64_stage_4(
      plan->stage_0_address_location,
      plan->twiddle_location,
      stage_0_row,
      plan->stage_0_address_mode,
      0);
  fft64_stage_4(
      plan->stage_1_address_location,
      plan->twiddle_location + 4,
      stage_1_row,
      1,
      1);
  fft64_stage_4(
      plan->stage_2_address_location,
      plan->twiddle_location + 8,
      stage_2_row,
      2,
      1);
  fft64_final_layout(
      plan->final_address_location, plan->data_location_0);

  CSR_READ(TIMER_VALUE, end_clk);
  *pass_fail_1 = end_clk - start_clk;
}

#endif
