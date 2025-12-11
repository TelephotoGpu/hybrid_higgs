#ifndef __FFT_512_3914_H__
#define __FFT_512_3914_H__

#ifndef FFT512_LEGACY_STAGE2
#define FFT512_EXPERIMENTAL_NATIVE_STAGE2
#endif

#include <stdint.h>

#include "fft_256_3914.h"
#ifdef FFT512_EXPERIMENTAL_NATIVE_STAGE2
#include "fft_512_native_stage2.h"
#endif

#define FFT_512_LENGTH 512
#define FFT_512_RADIX2_TRANSACTIONS 64

typedef struct fft512_struct {
  int cfg_location;
  int data_location;
  int data_location_0;
  int input_copy_location;
  int radix2_input_address_location;
  int radix2_output_address_location;
  int radix2_input_unit_delta_location;
  int radix2_output_delta_location;
  int radix2_unpack_address_location;
  int radix2_packed_location;
  int stage0_address_location;
  int final_address_location;
  int final_address_delta_location;
  int negate_input;
  fft256_t even_plan;
  fft256_t odd_plan;
} fft512_t;

VMEM_SECTION unsigned int fft512_twiddle_0[16] = {
  0x00004000, 0x00004000, 0x00004000, 0x00004000,
  0x00004000, 0x00004000, 0x00004000, 0x00004000,
  0x00004000, 0x00004000, 0x00004000, 0x00004000,
  0x00004000, 0x00004000, 0x00004000, 0x00004000
};
VMEM_SECTION unsigned int fft512_zero[16];
VMEM_SECTION unsigned int fft512_input_copy[512];
VMEM_SECTION unsigned int fft512_negate_input_addresses[32];
VMEM_SECTION unsigned int fft512_negate_input_first_delta[16];
VMEM_SECTION unsigned int fft512_radix2_input_addresses[1024];
VMEM_SECTION unsigned int fft512_radix2_output_addresses[1024];
VMEM_SECTION unsigned int fft512_radix2_input_unit_deltas[64];
VMEM_SECTION unsigned int fft512_radix2_output_deltas[384];
VMEM_SECTION unsigned int fft512_radix2_unpack_addresses[32];
VMEM_SECTION unsigned int fft512_radix2_packed[1024];
VMEM_SECTION unsigned int fft512_stage0_addresses[512];
VMEM_SECTION unsigned int fft512_final_addresses[512];
VMEM_SECTION unsigned int fft512_final_address_delta[16];
VMEM_SECTION unsigned int fft512_even_workspace[1024];
VMEM_SECTION unsigned int fft512_odd_workspace[1024];
VMEM_SECTION unsigned int fft512_even_output[256];
VMEM_SECTION unsigned int fft512_odd_output[256];
VMEM_SECTION unsigned int fft512_odd_twiddle_0[16];
VMEM_SECTION unsigned int fft512_odd_twiddle_1[16];
VMEM_SECTION unsigned int fft512_odd_twiddle_2[64];
VMEM_SECTION unsigned int fft512_odd_twiddle_3[256];
#ifdef RECORD_FFT_512_STAGE_TIMES
VMEM_SECTION unsigned int fft512_stage_cycles[16];
#ifdef TRACE_FFT_512_PHASES
#define FFT512_TRACE_PHASE(index) SET_REG(x3, 0xf5121000u | (index))
#else
#define FFT512_TRACE_PHASE(index) do {} while(0)
#endif
#define FFT512_STAGE_TIME(index, statement) do { \
  unsigned int fft512_stage_start; \
  unsigned int fft512_stage_end; \
  FFT512_TRACE_PHASE(index); \
  CSR_READ(TIMER_VALUE, fft512_stage_start); \
  statement; \
  CSR_READ(TIMER_VALUE, fft512_stage_end); \
  fft512_stage_cycles[index] = fft512_stage_end - fft512_stage_start; \
} while(0)
#else
#ifdef TRACE_FFT_512_PHASES
#define FFT512_TRACE_PHASE(index) SET_REG(x3, 0xf5121000u | (index))
#define FFT512_STAGE_TIME(index, statement) do { \
  FFT512_TRACE_PHASE(index); \
  statement; \
} while(0)
#else
#define FFT512_STAGE_TIME(index, statement) do { statement; } while(0)
#endif
#endif
#ifndef FFT512_TRACE_PHASE
#define FFT512_TRACE_PHASE(index) do {} while(0)
#endif

static const int16_t fft512_cos_q14[129] = {
  16384, 16383, 16379, 16373, 16364, 16353, 16340, 16324,
  16305, 16284, 16261, 16235, 16207, 16176, 16143, 16107,
  16069, 16029, 15986, 15941, 15893, 15843, 15791, 15736,
  15679, 15619, 15557, 15493, 15426, 15357, 15286, 15213,
  15137, 15059, 14978, 14896, 14811, 14724, 14635, 14543,
  14449, 14354, 14256, 14155, 14053, 13949, 13842, 13733,
  13623, 13510, 13395, 13279, 13160, 13039, 12916, 12792,
  12665, 12537, 12406, 12274, 12140, 12004, 11866, 11727,
  11585, 11442, 11297, 11151, 11003, 10853, 10702, 10549,
  10394, 10238, 10080, 9921, 9760, 9598, 9434, 9269,
  9102, 8935, 8765, 8595, 8423, 8250, 8076, 7900,
  7723, 7545, 7366, 7186, 7005, 6823, 6639, 6455,
  6270, 6084, 5897, 5708, 5520, 5330, 5139, 4948,
  4756, 4563, 4370, 4176, 3981, 3786, 3590, 3393,
  3196, 2999, 2801, 2603, 2404, 2205, 2006, 1806,
  1606, 1406, 1205, 1005, 804, 603, 402, 201, 0
};

static unsigned int fft512_pack_complex(int real, int imag)
{
  return ((unsigned int)(uint16_t)imag << 16)
       | (unsigned int)(uint16_t)real;
}

static unsigned int fft512_twiddle_word(unsigned int index)
{
  const unsigned int wrapped = index & (FFT_512_LENGTH - 1);
  const unsigned int quadrant = wrapped >> 7;
  const unsigned int offset = wrapped & 127;
  const int cosine = fft512_cos_q14[offset];
  const int sine = fft512_cos_q14[128 - offset];

  if(quadrant == 0) {
    return fft512_pack_complex(cosine, -sine);
  }
  if(quadrant == 1) {
    return fft512_pack_complex(-sine, -cosine);
  }
  if(quadrant == 2) {
    return fft512_pack_complex(-cosine, sine);
  }
  return fft512_pack_complex(sine, cosine);
}

static void fft512_set_load_address(unsigned int *addresses,
                                    unsigned int transaction,
                                    unsigned int destination_lane,
                                    unsigned int source_row,
                                    unsigned int source_lane)
{
  addresses[transaction * 16 + destination_lane] |=
      ((source_lane - destination_lane) & 15) << VREG_PERM_SHIFT;
  addresses[transaction * 16 + source_lane] |= source_row;
}

static void fft512_set_store_address(unsigned int *addresses,
                                     unsigned int transaction,
                                     unsigned int source_lane,
                                     unsigned int destination_row,
                                     unsigned int destination_lane)
{
  addresses[transaction * 16 + destination_lane] |=
      ((source_lane - destination_lane) & 15) << VREG_PERM_SHIFT;
  addresses[transaction * 16 + destination_lane] |= destination_row;
}

static unsigned int fft512_fft256_skew(unsigned int row,
                                       unsigned int lane)
{
  return (lane + 4 * row + (row >> 2)) & 15;
}

static unsigned int fft512_reverse_base4_256(unsigned int value)
{
  return ((value & 3) << 6)
       | ((value & 12) << 2)
       | ((value & 48) >> 2)
       | ((value >> 6) & 3);
}

static unsigned int fft512_address_delta(unsigned int before,
                                         unsigned int after)
{
  return (((after & VREG_BADDR_MASK) - (before & VREG_BADDR_MASK)) & VREG_BADDR_MASK)
       | (((((after >> VREG_PERM_SHIFT) - (before >> VREG_PERM_SHIFT)) & 15)) << VREG_PERM_SHIFT);
}

static void fft512_prepare_odd_twiddles(void)
{
  for(unsigned int offset = 0; offset < 4; offset++) {
    for(unsigned int lane = 0; lane < 4; lane++) {
      fft512_odd_twiddle_0[offset * 4 + lane] =
          fft512_twiddle_word(lane * 64);
      fft512_odd_twiddle_1[offset * 4 + lane] =
          fft512_twiddle_word((2 * offset + 1) * lane * 16);
    }
  }
  for(unsigned int row = 0; row < 4; row++) {
    for(unsigned int group = 0; group < 4; group++) {
      const unsigned int offset = row + group * 4;
      for(unsigned int lane = 0; lane < 4; lane++) {
        fft512_odd_twiddle_2[row * 16 + group * 4 + lane] =
            fft512_twiddle_word((2 * offset + 1) * lane * 4);
      }
    }
  }
  for(unsigned int row = 0; row < 16; row++) {
    const unsigned int row_offset = (row & 3) * 4 + (row >> 2);
    for(unsigned int group = 0; group < 4; group++) {
      const unsigned int offset = row_offset + group * 16;
      for(unsigned int lane = 0; lane < 4; lane++) {
        fft512_odd_twiddle_3[row * 16 + group * 4 + lane] =
            fft512_twiddle_word((2 * offset + 1) * lane);
      }
    }
  }
}

#ifdef FFT512_EXPERIMENTAL_NATIVE_STAGE2
static void fft512_prepare_native_stage2_twiddles(void)
{
  for(unsigned int group = 0; group < 4; group++) {
    for(unsigned int lane = 0; lane < 16; lane++) {
      const unsigned int old_row = lane >> 2;
      const unsigned int old_lane = group * 4 + (lane & 3);
      const unsigned int source = old_row * 16 + old_lane;
      fft512_native_even_twiddle_2[group * 16 + lane] =
          fft256_twiddle_2[source];
      fft512_native_odd_twiddle_2[group * 16 + lane] =
          fft512_odd_twiddle_2[source];
    }
  }
}
#endif

static void fft512_prepare_addresses(unsigned int input_row,
                                     unsigned int negate_input)
{
  const unsigned int copy_row = VMEM_ROW_ADDRESS(fft512_input_copy);
  const unsigned int even_row = VMEM_ROW_ADDRESS(fft512_even_workspace);
  const unsigned int odd_row = VMEM_ROW_ADDRESS(fft512_odd_workspace);
  const unsigned int even_output_row = VMEM_ROW_ADDRESS(fft512_even_output);
  const unsigned int odd_output_row = VMEM_ROW_ADDRESS(fft512_odd_output);

  for(unsigned int index = 0; index < 1024; index++) {
    fft512_radix2_input_addresses[index] = 0;
    fft512_radix2_output_addresses[index] = 0;
  }
  for(unsigned int index = 0; index < 512; index++) {
    fft512_final_addresses[index] = 0;
    fft512_stage0_addresses[index] = 0;
  }
  for(unsigned int index = 0; index < 64; index++) {
    fft512_radix2_input_unit_deltas[index] = 0;
  }
  for(unsigned int index = 0; index < 32; index++) {
    fft512_radix2_unpack_addresses[index] = 0;
    fft512_negate_input_addresses[index] = 0;
  }
  unsigned int negate_next_addresses[16] = {0};
  for(unsigned int lane = 0; lane < 16; lane++) {
    const unsigned int first_source = (-lane) & 511;
    const unsigned int first_next_source = (-(16 + lane)) & 511;
    const unsigned int second_source = (-(256 + lane)) & 511;
    fft512_set_load_address(
        fft512_negate_input_addresses, 0, lane,
        input_row + (first_source >> 4), first_source & 15);
    fft512_set_load_address(
        negate_next_addresses, 0, lane,
        input_row + (first_next_source >> 4), first_next_source & 15);
    fft512_set_load_address(
        fft512_negate_input_addresses, 1, (lane + 8) & 15,
        input_row + (second_source >> 4), second_source & 15);
  }
  for(unsigned int lane = 0; lane < 16; lane++) {
    fft512_negate_input_first_delta[lane] =
        fft512_address_delta(
            fft512_negate_input_addresses[lane],
            negate_next_addresses[lane]);
  }

  for(unsigned int row = 0; row < 16; row++) {
    const unsigned int skew = fft512_fft256_skew(row, 0);
    for(unsigned int chunk = 0; chunk < 4; chunk++) {
      const unsigned int transaction = row * 4 + chunk;
      unsigned int used_destination_banks = 0;

      for(unsigned int group = 0; group < 4; group++) {
        const unsigned int branch_index =
            row * 16 + chunk * 4 + group;
        unsigned int first_source = branch_index;
        unsigned int second_source = branch_index + 256;
        const unsigned int first_source_row =
            negate_input ? copy_row : input_row;

        fft512_set_load_address(
            fft512_radix2_input_addresses, transaction, group * 4,
            first_source_row + (first_source >> 4), first_source & 15);
        fft512_set_load_address(
            fft512_radix2_input_addresses, transaction, group * 4 + 1,
            copy_row + (second_source >> 4),
            ((second_source & 15) + 8) & 15);

        const unsigned int even_lane =
            (chunk * 4 + group + skew) & 15;
        const unsigned int odd_lane = (even_lane + 8) & 15;
        fft512_set_store_address(
            fft512_radix2_output_addresses, transaction, group * 4,
            even_row + row, even_lane);
        fft512_set_store_address(
            fft512_radix2_output_addresses, transaction, group * 4 + 2,
            odd_row + row, odd_lane);
        used_destination_banks |= (1u << even_lane) | (1u << odd_lane);
      }

      unsigned int unused_lane = 0;
      for(unsigned int group = 0; group < 4; group++) {
        for(unsigned int source_offset = 1; source_offset <= 3;
            source_offset += 2) {
          while(used_destination_banks & (1u << unused_lane)) {
            unused_lane++;
          }
          fft512_set_store_address(
              fft512_radix2_output_addresses, transaction,
              group * 4 + source_offset, even_row + 63, unused_lane);
          used_destination_banks |= 1u << unused_lane;
        }
      }

      unsigned int used_source_banks = 0;
      for(unsigned int group = 0; group < 4; group++) {
        const unsigned int assigned_lanes[2] = {
          group * 4, group * 4 + 1
        };
        for(unsigned int assigned = 0; assigned < 2; assigned++) {
          const unsigned int lane = assigned_lanes[assigned];
        const unsigned int word =
            fft512_radix2_input_addresses[transaction * 16 + lane];
        const unsigned int source_lane =
            (lane + ((word >> VREG_PERM_SHIFT) & 15)) & 15;
        used_source_banks |= 1u << source_lane;
        }
      }
      unsigned int zero_bank = 0;
      for(unsigned int group = 0; group < 4; group++) {
        for(unsigned int destination_offset = 2;
            destination_offset < 4; destination_offset++) {
          while(used_source_banks & (1u << zero_bank)) {
            zero_bank++;
          }
          fft512_set_load_address(
              fft512_radix2_input_addresses, transaction,
              group * 4 + destination_offset,
              VMEM_ROW_ADDRESS(fft512_zero), zero_bank);
          used_source_banks |= 1u << zero_bank;
        }
      }
    }
  }

  for(unsigned int parity = 0; parity < 2; parity++) {
    for(unsigned int chunk = 0; chunk < 4; chunk++) {
      for(unsigned int group = 0; group < 4; group++) {
        const unsigned int destination_lane = chunk * 4 + group;
        const unsigned int source_lane =
            (group * 4 + parity * 2 + chunk) & 15;
        fft512_set_load_address(
            fft512_radix2_unpack_addresses, parity, destination_lane,
            VMEM_ROW_ADDRESS(fft512_radix2_packed) + chunk * 16,
            source_lane);
      }

    }
  }

  for(unsigned int parity = 0; parity < 2; parity++) {
    for(unsigned int transaction = 0; transaction < 16; transaction++) {
      for(unsigned int lane = 0; lane < 16; lane++) {
        const unsigned int branch_index =
            fft512_reverse_base4_256(transaction * 16 + lane);
        const unsigned int branch_row = branch_index >> 4;
        const unsigned int chunk = (branch_index >> 2) & 3;
        const unsigned int group = branch_index & 3;
        const unsigned int source_lane =
            (group * 4 + parity * 2 + branch_row) & 15;
        fft512_set_load_address(
            fft512_stage0_addresses, parity * 16 + transaction, lane,
            VMEM_ROW_ADDRESS(fft512_radix2_packed) + chunk * 16 + branch_row,
            source_lane);
      }
    }
  }

  for(unsigned int transaction = 0; transaction < 32; transaction++) {
    for(unsigned int lane = 0; lane < 16; lane++) {
      const unsigned int output_index = transaction * 16 + lane;
      const unsigned int branch_index = output_index >> 1;
      const unsigned int branch_row = branch_index >> 4;
      unsigned int source_lane =
          fft512_fft256_skew(branch_row, branch_index & 15);
      unsigned int source_row;
      if(output_index & 1) {
        source_row = odd_output_row + branch_row;
        source_lane = (source_lane + 8) & 15;
      } else {
        source_row = even_output_row + branch_row;
      }
      fft512_set_load_address(
          fft512_final_addresses, transaction, lane,
          source_row, source_lane);
    }
  }
  for(unsigned int lane = 0; lane < 16; lane++) {
    fft512_final_address_delta[lane] =
        fft512_address_delta(
            fft512_final_addresses[(lane + 15) & 15],
            fft512_final_addresses[8 * 16 + lane]);
  }

  for(unsigned int chunk = 0; chunk < 4; chunk++) {
    for(unsigned int lane = 0; lane < 16; lane++) {
      fft512_radix2_input_unit_deltas[chunk * 16 + lane] =
          fft512_address_delta(
              fft512_radix2_input_addresses[chunk * 16 + lane],
              fft512_radix2_input_addresses[(4 + chunk) * 16 + lane]);
    }
    for(unsigned int lane = 0; lane < 16; lane++) {
      for(unsigned int block = 0; block < 3; block++) {
        const unsigned int first_row = block * 4;
        fft512_radix2_output_deltas[
            chunk * 96 + block * 32 + lane] =
            fft512_address_delta(
                fft512_radix2_output_addresses[
                    (first_row * 4 + chunk) * 16
                    + ((lane + 15) & 15)],
                fft512_radix2_output_addresses[
                    ((first_row + 4) * 4 + chunk) * 16 + lane]);
        fft512_radix2_output_deltas[
            chunk * 96 + block * 32 + 16 + lane] =
            fft512_address_delta(
                fft512_radix2_output_addresses[
                    ((first_row + 1) * 4 + chunk) * 16
                    + ((lane + 15) & 15)],
                fft512_radix2_output_addresses[
                    ((first_row + 5) * 4 + chunk) * 16 + lane]);
      }
    }
  }
}

static fft512_t get_fft512_plan_internal(unsigned int input_row,
                                         unsigned int output_row,
                                         unsigned int negate_input)
{
  fft256_t even_plan = get_fft256_plan(
      VMEM_ROW_ADDRESS(fft512_even_workspace),
      VMEM_ROW_ADDRESS(fft512_even_output));
  fft256_t odd_plan = get_fft256_plan(
      VMEM_ROW_ADDRESS(fft512_odd_workspace),
      VMEM_ROW_ADDRESS(fft512_odd_output));

  fft512_prepare_odd_twiddles();
#ifdef FFT512_EXPERIMENTAL_NATIVE_STAGE2
  fft512_prepare_native_stage2_twiddles();
#endif
  fft512_prepare_addresses(input_row, negate_input);
  odd_plan.twiddle_location_0 = VMEM_ROW_ADDRESS(fft512_odd_twiddle_0);
  odd_plan.twiddle_location_1 = VMEM_ROW_ADDRESS(fft512_odd_twiddle_1);
  odd_plan.twiddle_location_2 = VMEM_ROW_ADDRESS(fft512_odd_twiddle_2);
  odd_plan.twiddle_location_3 = VMEM_ROW_ADDRESS(fft512_odd_twiddle_3);

  return (fft512_t) {
    VMEM_ROW_ADDRESS(config_word_cmul_rx4_0f),
    input_row,
    output_row,
    VMEM_ROW_ADDRESS(fft512_input_copy),
    VMEM_ROW_ADDRESS(fft512_radix2_input_addresses),
    VMEM_ROW_ADDRESS(fft512_radix2_output_addresses),
    VMEM_ROW_ADDRESS(fft512_radix2_input_unit_deltas),
    VMEM_ROW_ADDRESS(fft512_radix2_output_deltas),
    VMEM_ROW_ADDRESS(fft512_radix2_unpack_addresses),
    VMEM_ROW_ADDRESS(fft512_radix2_packed),
    VMEM_ROW_ADDRESS(fft512_stage0_addresses),
    VMEM_ROW_ADDRESS(fft512_final_addresses),
    VMEM_ROW_ADDRESS(fft512_final_address_delta),
    negate_input,
    even_plan,
    odd_plan
  };
}

static fft512_t get_fft512_plan(unsigned int input_row,
                                unsigned int output_row)
{
  return get_fft512_plan_internal(input_row, output_row, 0);
}

static fft512_t get_fft512_negated_plan(unsigned int input_row,
                                        unsigned int output_row)
{
  return get_fft512_plan_internal(input_row, output_row, 1);
}

static void fft512_shift_16_rows(unsigned int source_row,
                                 unsigned int destination_row,
                                 unsigned int shift)
{
  MVXV_KNOP(V0, source_row + (((16 - shift) & 15) << VREG_PERM_SHIFT));
  MVXV_KNOP(V1, 1);
  MVXV_KNOP(V2, destination_row);

  ADD_LK13(V0, V0, V1, 0);
  ADD_LK13(V0, V0, V1, 0);
  ADD_LK13(V0, V0, V1, 0);
  ADD_LK13(V0, V0, V1, 0);

#define FFT512_SHIFT_OVERLAP() do { \
    ADD_LK13(V0, V0, V1, 0); \
    ADD_SK13(V2, V2, V1, 0); \
  } while(0)
  FFT512_SHIFT_OVERLAP();
  FFT512_SHIFT_OVERLAP();
  FFT512_SHIFT_OVERLAP();
  FFT512_SHIFT_OVERLAP();
  FFT512_SHIFT_OVERLAP();
  FFT512_SHIFT_OVERLAP();
  FFT512_SHIFT_OVERLAP();
  FFT512_SHIFT_OVERLAP();
  FFT512_SHIFT_OVERLAP();
  FFT512_SHIFT_OVERLAP();
  FFT512_SHIFT_OVERLAP();
  FFT512_SHIFT_OVERLAP();
#undef FFT512_SHIFT_OVERLAP

  ADD_SK13(V2, V2, V1, 0);
  ADD_SK13(V2, V2, V1, 0);
  ADD_SK13(V2, V2, V1, 0);
  ADD_SK13(V2, V2, V1, 0);
}

#define FFT512_LOAD_ADDRESS(register_name, address_row) do { \
  MVXV_KNOP(V6, (address_row)); \
  VNOP_LK15(V6); \
  MVK15V_KNOP((register_name), 0); \
} while(0)

static void fft512_negate_input_to_copy(fft512_t *plan)
{
  const unsigned int addresses =
      VMEM_ROW_ADDRESS(fft512_negate_input_addresses);
  FFT512_LOAD_ADDRESS(V0, addresses);
  FFT512_LOAD_ADDRESS(
      V1, VMEM_ROW_ADDRESS(fft512_negate_input_first_delta));
  MVXV_KNOP(V2, plan->input_copy_location);
  MVXV_KNOP(V3, VREG_BADDR_MASK);
  MVXV_KNOP(V4, 1);

  ADD_LK13(V0, V0, V1, 0);
  ADD_LK13(V0, V0, V3, 0);
  ADD_LK13(V0, V0, V3, 0);
  ADD_LK13(V0, V0, V3, 0);

#define FFT512_NEGATE_INPUT_OVERLAP(address) do { \
    ADD_LK13((address), (address), V3, 0); \
    ADD_SK13(V2, V2, V4, 0); \
  } while(0)
  FFT512_NEGATE_INPUT_OVERLAP(V0);
  FFT512_NEGATE_INPUT_OVERLAP(V0);
  FFT512_NEGATE_INPUT_OVERLAP(V0);
  FFT512_NEGATE_INPUT_OVERLAP(V0);
  FFT512_NEGATE_INPUT_OVERLAP(V0);
  FFT512_NEGATE_INPUT_OVERLAP(V0);
  FFT512_NEGATE_INPUT_OVERLAP(V0);
  FFT512_NEGATE_INPUT_OVERLAP(V0);
  FFT512_NEGATE_INPUT_OVERLAP(V0);
  FFT512_NEGATE_INPUT_OVERLAP(V0);
  FFT512_NEGATE_INPUT_OVERLAP(V0);
  FFT512_NEGATE_INPUT_OVERLAP(V0);

  ADD_SK13(V2, V2, V4, 0);
  ADD_SK13(V2, V2, V4, 0);
  ADD_SK13(V2, V2, V4, 0);
  ADD_SK13(V2, V2, V4, 0);

  FFT512_LOAD_ADDRESS(V1, addresses + 1);
  ADD_LK13(V1, V1, V3, 0);
  ADD_LK13(V1, V1, V3, 0);
  ADD_LK13(V1, V1, V3, 0);
  ADD_LK13(V1, V1, V3, 0);
  FFT512_NEGATE_INPUT_OVERLAP(V1);
  FFT512_NEGATE_INPUT_OVERLAP(V1);
  FFT512_NEGATE_INPUT_OVERLAP(V1);
  FFT512_NEGATE_INPUT_OVERLAP(V1);
  FFT512_NEGATE_INPUT_OVERLAP(V1);
  FFT512_NEGATE_INPUT_OVERLAP(V1);
  FFT512_NEGATE_INPUT_OVERLAP(V1);
  FFT512_NEGATE_INPUT_OVERLAP(V1);
  FFT512_NEGATE_INPUT_OVERLAP(V1);
  FFT512_NEGATE_INPUT_OVERLAP(V1);
  FFT512_NEGATE_INPUT_OVERLAP(V1);
  FFT512_NEGATE_INPUT_OVERLAP(V1);
#undef FFT512_NEGATE_INPUT_OVERLAP

  ADD_SK13(V2, V2, V4, 0);
  ADD_SK13(V2, V2, V4, 0);
  ADD_SK13(V2, V2, V4, 0);
  ADD_SK13(V2, V2, V4, 0);
}

static void fft512_radix2_stage_forward(fft512_t *plan)
{
  const unsigned int input_addresses = plan->radix2_input_address_location;
  const unsigned int packed_output = plan->radix2_packed_location;

  FFT512_LOAD_ADDRESS(V14, plan->radix2_input_unit_delta_location);
  FFT512_LOAD_ADDRESS(V3, plan->radix2_input_unit_delta_location + 1);
  MVXV_KNOP(V2, (VREG_PERM(0xc)|0x004));

#define FFT512_RADIX2_FORWARD_INPUTS() do { \
    VNOP_LK8(V0); \
    VNOP_LK9(V4); \
    VNOP_LK8(V0); \
    VNOP_LK9(V5); \
    VNOP_LK8(V0); \
    VNOP_LK9(V7); \
    VNOP_LK8(V0); \
    VNOP_LK9(V8); \
  } while(0)
#define FFT512_RADIX2_FORWARD_STORES() do { \
    ADD_SK1(V9, V9, V2, 0); \
    ADD_SK1(V10, V10, V2, 0); \
    ADD_SK1(V11, V11, V2, 0); \
    ADD_SK1(V12, V12, V2, 0); \
    ADD_KNOP(V4, V4, V13, 0); \
    ADD_KNOP(V5, V5, V13, 0); \
    ADD_KNOP(V7, V7, V13, 0); \
    ADD_KNOP(V8, V8, V13, 0); \
  } while(0)
#define FFT512_RADIX2_FORWARD_SETUP(chunk, unit_delta) do { \
    FFT512_LOAD_ADDRESS(V4, input_addresses + (chunk)); \
    MV_KNOP(V13, (unit_delta), 0); \
    ADD_KNOP(V5, V4, V13, 0); \
    ADD_KNOP(V7, V5, V13, 0); \
    ADD_KNOP(V8, V7, V13, 0); \
    ADD_KNOP(V6, V13, V13, 0); \
    ADD_KNOP(V13, V6, V6, 0); \
  } while(0)
#define FFT512_RADIX2_FORWARD_INTERLEAVED() do { \
    VNOP_LK8(V0); \
    VNOP_LK9(V4); \
    ADD_SK1(V9, V9, V2, 0); \
    VNOP_LK8(V0); \
    VNOP_LK9(V5); \
    ADD_SK1(V10, V10, V2, 0); \
    VNOP_LK8(V0); \
    VNOP_LK9(V7); \
    ADD_SK1(V11, V11, V2, 0); \
    VNOP_LK8(V0); \
    VNOP_LK9(V8); \
    ADD_SK1(V12, V12, V2, 0); \
  } while(0)

  MVXV_KNOP(V0, VMEM_ROW_ADDRESS(fft512_twiddle_0));
  FFT512_RADIX2_FORWARD_SETUP(0, V14);
  MVXV_KNOP(V9, packed_output);
  MVXV_KNOP(V10, packed_output + 1 + (15 << VREG_PERM_SHIFT));
  MVXV_KNOP(V11, packed_output + 2 + (14 << VREG_PERM_SHIFT));
  MVXV_KNOP(V12, packed_output + 3 + (13 << VREG_PERM_SHIFT));
  FFT512_RADIX2_FORWARD_INPUTS();
  FFT512_RADIX2_FORWARD_STORES();
  FFT512_RADIX2_FORWARD_INPUTS();
  FFT512_RADIX2_FORWARD_STORES();
  FFT512_RADIX2_FORWARD_INPUTS();
  FFT512_RADIX2_FORWARD_STORES();
  FFT512_RADIX2_FORWARD_INPUTS();

#define FFT512_RADIX2_FORWARD_FUSED_CHUNK(chunk, unit_delta) do { \
    FFT512_RADIX2_FORWARD_SETUP((chunk), (unit_delta)); \
    FFT512_RADIX2_FORWARD_INTERLEAVED(); \
    ADD_KNOP(V4, V4, V13, 0); \
    ADD_KNOP(V5, V5, V13, 0); \
    ADD_KNOP(V7, V7, V13, 0); \
    ADD_KNOP(V8, V8, V13, 0); \
    FFT512_RADIX2_FORWARD_INTERLEAVED(); \
    ADD_KNOP(V4, V4, V13, 0); \
    ADD_KNOP(V5, V5, V13, 0); \
    ADD_KNOP(V7, V7, V13, 0); \
    ADD_KNOP(V8, V8, V13, 0); \
    FFT512_RADIX2_FORWARD_INTERLEAVED(); \
    ADD_KNOP(V4, V4, V13, 0); \
    ADD_KNOP(V5, V5, V13, 0); \
    ADD_KNOP(V7, V7, V13, 0); \
    ADD_KNOP(V8, V8, V13, 0); \
    FFT512_RADIX2_FORWARD_INTERLEAVED(); \
  } while(0)

  FFT512_RADIX2_FORWARD_FUSED_CHUNK(1, V3);
  FFT512_RADIX2_FORWARD_FUSED_CHUNK(2, V14);
  FFT512_RADIX2_FORWARD_FUSED_CHUNK(3, V3);
  VNOP_SK1(V9);
  VNOP_SK1(V10);
  VNOP_SK1(V11);
  VNOP_SK1(V12);

#undef FFT512_RADIX2_FORWARD_FUSED_CHUNK
#undef FFT512_RADIX2_FORWARD_INTERLEAVED
#undef FFT512_RADIX2_FORWARD_SETUP
#undef FFT512_RADIX2_FORWARD_STORES
#undef FFT512_RADIX2_FORWARD_INPUTS
}

static void fft512_radix2_stage(fft512_t *plan)
{
  fft512_radix2_stage_forward(plan);
}

static void fft512_direct_stage0_branch(unsigned int address_row,
                                        unsigned int twiddle_row,
                                        unsigned int output_row)
{
  MVXV_KNOP(V13, 16);
  MVXV_KNOP(V0, twiddle_row);
#define FFT512_STAGE0_GROUP(transaction) do { \
    FFT512_LOAD_ADDRESS(V4, address_row + (transaction)); \
    ADD_KNOP(V5, V4, V13, 0); \
    ADD_KNOP(V7, V5, V13, 0); \
    ADD_KNOP(V8, V7, V13, 0); \
    VNOP_LK8(V0); \
    VNOP_LK9(V4); \
    VNOP_LK8(V0); \
    VNOP_LK9(V5); \
    VNOP_LK8(V0); \
    VNOP_LK9(V7); \
    VNOP_LK8(V0); \
    VNOP_LK9(V8); \
    MVXV_KNOP(V9, output_row + (transaction)); \
    MVXV_KNOP(V10, output_row + (transaction) + 1); \
    MVXV_KNOP(V11, output_row + (transaction) + 2); \
    MVXV_KNOP(V12, output_row + (transaction) + 3); \
    VNOP_SK1(V9); \
    VNOP_SK1(V10); \
    VNOP_SK1(V11); \
    VNOP_SK1(V12); \
  } while(0)

  FFT512_STAGE0_GROUP(0);
  FFT512_STAGE0_GROUP(4);
  FFT512_STAGE0_GROUP(8);
  FFT512_STAGE0_GROUP(12);

#undef FFT512_STAGE0_GROUP
}

static void fft512_direct_stage0(fft512_t *plan)
{
  fft512_direct_stage0_branch(
      plan->stage0_address_location,
      plan->even_plan.twiddle_location_0,
      plan->even_plan.data_location + 16);
  fft512_direct_stage0_branch(
      plan->stage0_address_location + 16,
      plan->odd_plan.twiddle_location_0,
      plan->odd_plan.data_location + 16);
}

static void fft512_unpack_radix2_branch(unsigned int address_row,
                                        unsigned int output_row)
{
  const unsigned int latency = 4;
  FFT512_LOAD_ADDRESS(V0, address_row);
  MVXV_KNOP(V1, 1);
  MVXV_KNOP(V2, output_row);
  MVXV_KNOP(V3, 1 - (4 << VREG_PERM_SHIFT));
  MVXV_KNOP(V4, 1 - (5 << VREG_PERM_SHIFT));

  for(unsigned int row = 0; row < latency; row++) {
    ADD_LK13(V0, V0, V1, 0);
  }
  for(unsigned int row = 0; row < 16 - latency; row++) {
    ADD_LK13(V0, V0, V1, 0);
    if((row & 3) == 3) {
      ADD_SK13(V2, V2, V4, 0);
    } else {
      ADD_SK13(V2, V2, V3, 0);
    }
  }
  for(unsigned int row = 16 - latency; row < 16; row++) {
    if((row & 3) == 3) {
      ADD_SK13(V2, V2, V4, 0);
    } else {
      ADD_SK13(V2, V2, V3, 0);
    }
  }
}

static void fft512_unpack_radix2(fft512_t *plan)
{
  fft512_unpack_radix2_branch(
      plan->radix2_unpack_address_location,
      plan->even_plan.data_location);
  fft512_unpack_radix2_branch(
      plan->radix2_unpack_address_location + 1,
      plan->odd_plan.data_location);
}

static void fft512_stage1_branch(unsigned int input_row,
                                 unsigned int output_row,
                                 unsigned int twiddle_row)
{
  MVXV_KNOP(V0, twiddle_row);
  MVXV_KNOP(V5, input_row);
  ADD_KNOP(V1, V5, V4, 0);
  MVXV_KNOP(V5, output_row);
  ADD_KNOP(V2, V5, V4, 0);

#define FFT512_STAGE1_PRIME() do { \
    VNOP_LK8(V0); \
    ADD_LK9(V1, V1, V3, 0); \
  } while(0)
#define FFT512_STAGE1_OVERLAP() do { \
    VNOP_LK8(V0); \
    ADD_LK9(V1, V1, V3, 0); \
    ADD_SK1(V2, V2, V3, 0); \
  } while(0)
#define FFT512_STAGE1_DRAIN() do { \
    ADD_SK1(V2, V2, V3, 0); \
  } while(0)

  FFT512_STAGE1_PRIME();
  FFT512_STAGE1_PRIME();
  FFT512_STAGE1_PRIME();
  FFT512_STAGE1_PRIME();
  FFT512_STAGE1_OVERLAP();
  FFT512_STAGE1_OVERLAP();
  FFT512_STAGE1_OVERLAP();
  FFT512_STAGE1_OVERLAP();
  FFT512_STAGE1_OVERLAP();
  FFT512_STAGE1_OVERLAP();
  FFT512_STAGE1_OVERLAP();
  FFT512_STAGE1_OVERLAP();
  FFT512_STAGE1_OVERLAP();
  FFT512_STAGE1_OVERLAP();
  FFT512_STAGE1_OVERLAP();
  FFT512_STAGE1_OVERLAP();
  FFT512_STAGE1_DRAIN();
  FFT512_STAGE1_DRAIN();
  FFT512_STAGE1_DRAIN();
  FFT512_STAGE1_DRAIN();

#undef FFT512_STAGE1_DRAIN
#undef FFT512_STAGE1_OVERLAP
#undef FFT512_STAGE1_PRIME
}

static void fft512_stage1(fft256_t *even_plan, fft256_t *odd_plan)
{
  MVXV_KNOP(V5, even_plan->permutation_address_location_1);
  VNOP_LK15(V5);
  MVK15V_KNOP(V4, 0);
  MVXV_KNOP(V3, 1);
  fft512_stage1_branch(
      even_plan->data_location + 16, even_plan->data_location + 32,
      even_plan->twiddle_location_1);
  fft512_stage1_branch(
      odd_plan->data_location + 16, odd_plan->data_location + 32,
      odd_plan->twiddle_location_1);
}

#ifdef FFT512_EXPERIMENTAL_NATIVE_STAGE2
static void fft512_native_stage1_branch(unsigned int input_row,
                                        unsigned int twiddle_row)
{
  MVXV_KNOP(V0, twiddle_row);
  MVXV_KNOP(V1, input_row);
  ADD_KNOP(V1, V1, V14, 0);

#define FFT512_NATIVE_STAGE1_PRIME() do { \
    VNOP_LK8(V0); \
    ADD_LK9(V1, V1, V3, 0); \
  } while(0)
#define FFT512_NATIVE_STAGE1_OVERLAP(address) do { \
    VNOP_LK8(V0); \
    ADD_LK9(V1, V1, V3, 0); \
    ADD_SK1(address, address, V13, 0); \
  } while(0)

  FFT512_NATIVE_STAGE1_PRIME();
  FFT512_NATIVE_STAGE1_PRIME();
  FFT512_NATIVE_STAGE1_PRIME();
  FFT512_NATIVE_STAGE1_PRIME();
  FFT512_NATIVE_STAGE1_OVERLAP(V4);
  FFT512_NATIVE_STAGE1_OVERLAP(V5);
  FFT512_NATIVE_STAGE1_OVERLAP(V7);
  FFT512_NATIVE_STAGE1_OVERLAP(V8);
  FFT512_NATIVE_STAGE1_OVERLAP(V4);
  FFT512_NATIVE_STAGE1_OVERLAP(V5);
  FFT512_NATIVE_STAGE1_OVERLAP(V7);
  FFT512_NATIVE_STAGE1_OVERLAP(V8);
  FFT512_NATIVE_STAGE1_OVERLAP(V4);
  FFT512_NATIVE_STAGE1_OVERLAP(V5);
  FFT512_NATIVE_STAGE1_OVERLAP(V7);
  FFT512_NATIVE_STAGE1_OVERLAP(V8);
  VNOP_SK1(V4);
  VNOP_SK1(V5);
  VNOP_SK1(V7);
  VNOP_SK1(V8);

#undef FFT512_NATIVE_STAGE1_OVERLAP
#undef FFT512_NATIVE_STAGE1_PRIME
}

static void fft512_native_stage1(fft256_t *even_plan, fft256_t *odd_plan)
{
  const unsigned int bases = VMEM_ROW_ADDRESS(fft512_native_stage1_bases);
  FFT512_LOAD_ADDRESS(V4, bases);
  FFT512_LOAD_ADDRESS(V5, bases + 1);
  FFT512_LOAD_ADDRESS(V7, bases + 2);
  FFT512_LOAD_ADDRESS(V8, bases + 3);
  MVXV_KNOP(V6, 3);
  SUB_KNOP(V14, V8, V6, 0);
  MVXV_KNOP(V13, 4);
  MVXV_KNOP(V3, 1);
  MVXV_KNOP(V6, even_plan->data_location + 32);
  ADD_KNOP(V4, V4, V6, 0);
  ADD_KNOP(V5, V5, V6, 0);
  ADD_KNOP(V7, V7, V6, 0);
  ADD_KNOP(V8, V8, V6, 0);

#define FFT512_NATIVE_STAGE1_FUSED_PRIME(output_address) do { \
    VNOP_LK8(V0); \
    ADD_LK9(V1, V1, V3, 0); \
    ADD_SK1((output_address), (output_address), V6, 0); \
  } while(0)
#define FFT512_NATIVE_STAGE1_FUSED_OVERLAP(output_address) do { \
    VNOP_LK8(V0); \
    ADD_LK9(V1, V1, V3, 0); \
    ADD_SK1((output_address), (output_address), V13, 0); \
  } while(0)

  MVXV_KNOP(V0, even_plan->twiddle_location_1);
  MVXV_KNOP(V1, even_plan->data_location + 16);
  ADD_KNOP(V1, V1, V14, 0);
  VNOP_LK8(V0);
  ADD_LK9(V1, V1, V3, 0);
  VNOP_LK8(V0);
  ADD_LK9(V1, V1, V3, 0);
  VNOP_LK8(V0);
  ADD_LK9(V1, V1, V3, 0);
  VNOP_LK8(V0);
  ADD_LK9(V1, V1, V3, 0);
  FFT512_NATIVE_STAGE1_FUSED_OVERLAP(V4);
  FFT512_NATIVE_STAGE1_FUSED_OVERLAP(V5);
  FFT512_NATIVE_STAGE1_FUSED_OVERLAP(V7);
  FFT512_NATIVE_STAGE1_FUSED_OVERLAP(V8);
  FFT512_NATIVE_STAGE1_FUSED_OVERLAP(V4);
  FFT512_NATIVE_STAGE1_FUSED_OVERLAP(V5);
  FFT512_NATIVE_STAGE1_FUSED_OVERLAP(V7);
  FFT512_NATIVE_STAGE1_FUSED_OVERLAP(V8);
  FFT512_NATIVE_STAGE1_FUSED_OVERLAP(V4);
  FFT512_NATIVE_STAGE1_FUSED_OVERLAP(V5);
  FFT512_NATIVE_STAGE1_FUSED_OVERLAP(V7);
  FFT512_NATIVE_STAGE1_FUSED_OVERLAP(V8);

  MVXV_KNOP(V0, odd_plan->twiddle_location_1);
  MVXV_KNOP(V1, odd_plan->data_location + 16);
  ADD_KNOP(V1, V1, V14, 0);
  MVXV_KNOP(
      V6, (odd_plan->data_location - even_plan->data_location - 12) & VREG_BADDR_MASK);
  FFT512_NATIVE_STAGE1_FUSED_PRIME(V4);
  FFT512_NATIVE_STAGE1_FUSED_PRIME(V5);
  FFT512_NATIVE_STAGE1_FUSED_PRIME(V7);
  FFT512_NATIVE_STAGE1_FUSED_PRIME(V8);
  FFT512_NATIVE_STAGE1_FUSED_OVERLAP(V4);
  FFT512_NATIVE_STAGE1_FUSED_OVERLAP(V5);
  FFT512_NATIVE_STAGE1_FUSED_OVERLAP(V7);
  FFT512_NATIVE_STAGE1_FUSED_OVERLAP(V8);
  FFT512_NATIVE_STAGE1_FUSED_OVERLAP(V4);
  FFT512_NATIVE_STAGE1_FUSED_OVERLAP(V5);
  FFT512_NATIVE_STAGE1_FUSED_OVERLAP(V7);
  FFT512_NATIVE_STAGE1_FUSED_OVERLAP(V8);
  FFT512_NATIVE_STAGE1_FUSED_OVERLAP(V4);
  FFT512_NATIVE_STAGE1_FUSED_OVERLAP(V5);
  FFT512_NATIVE_STAGE1_FUSED_OVERLAP(V7);
  FFT512_NATIVE_STAGE1_FUSED_OVERLAP(V8);
  VNOP_SK1(V4);
  VNOP_SK1(V5);
  VNOP_SK1(V7);
  VNOP_SK1(V8);

#undef FFT512_NATIVE_STAGE1_FUSED_OVERLAP
#undef FFT512_NATIVE_STAGE1_FUSED_PRIME
}

#define FFT512_NATIVE_STAGE2_PRIME(input_address) do { \
    ADD_LK8(V0, V0, V3, 0); \
    ADD_LK9(input_address, input_address, V13, 0); \
  } while(0)
#define FFT512_NATIVE_STAGE2_OVERLAP(input_address, output_address) do { \
    ADD_LK8(V0, V0, V3, 0); \
    ADD_LK9(input_address, input_address, V13, 0); \
    ROL_SK1(output_address, output_address, output_address, 0); \
    ADD_KNOP(output_address, output_address, V14, 0); \
  } while(0)

static __attribute__((always_inline)) inline void fft512_native_stage2_kernel(
    unsigned int twiddle_row, unsigned int late_input_address,
    unsigned int late_input_row)
{
  MVXV_KNOP(V0, twiddle_row);
  MVXV_KNOP(V3, 1);
  MVXV_KNOP(V13, 4);
  MVXV_KNOP(V14, (VREG_PERM(0xf)|0x004));

  FFT512_NATIVE_STAGE2_PRIME(V4);
  FFT512_NATIVE_STAGE2_PRIME(V5);
  FFT512_NATIVE_STAGE2_PRIME(V7);
  if(late_input_address) {
    FFT512_LOAD_ADDRESS(V8, late_input_address);
    MVXV_KNOP(V6, late_input_row);
    ADD_KNOP(V8, V8, V6, 0);
  }
  FFT512_NATIVE_STAGE2_PRIME(V8);
  SUB_KNOP(V0, V0, V13, 0);

  FFT512_NATIVE_STAGE2_OVERLAP(V4, V9);
  FFT512_NATIVE_STAGE2_OVERLAP(V5, V10);
  FFT512_NATIVE_STAGE2_OVERLAP(V7, V11);
  FFT512_NATIVE_STAGE2_OVERLAP(V8, V12);
  SUB_KNOP(V0, V0, V13, 0);
  FFT512_NATIVE_STAGE2_OVERLAP(V4, V9);
  FFT512_NATIVE_STAGE2_OVERLAP(V5, V10);
  FFT512_NATIVE_STAGE2_OVERLAP(V7, V11);
  FFT512_NATIVE_STAGE2_OVERLAP(V8, V12);
  SUB_KNOP(V0, V0, V13, 0);
  FFT512_NATIVE_STAGE2_OVERLAP(V4, V9);
  FFT512_NATIVE_STAGE2_OVERLAP(V5, V10);
  FFT512_NATIVE_STAGE2_OVERLAP(V7, V11);
  FFT512_NATIVE_STAGE2_OVERLAP(V8, V12);

  VNOP_SK1(V9);
  VNOP_SK1(V10);
  VNOP_SK1(V11);
  VNOP_SK1(V12);
}

static void fft512_native_stage2(fft256_t *even_plan, fft256_t *odd_plan)
{
  const unsigned int input_bases =
      VMEM_ROW_ADDRESS(fft512_native_stage2_input_bases);
  const unsigned int even_input = even_plan->data_location + 32;
  const unsigned int odd_input = odd_plan->data_location + 32;
  const unsigned int even_output = even_plan->data_location + 48;
  const unsigned int odd_output = odd_plan->data_location + 48;

  FFT512_LOAD_ADDRESS(
      V9, VMEM_ROW_ADDRESS(fft512_native_stage2_output_bases));
  MV_KNOP(V10, V9, 0);
  ROL_KNOP(V10, V10, 0);
  ROL_KNOP(V10, V10, 0);
  ROL_KNOP(V10, V10, 0);
  ROL_KNOP(V10, V10, 0);
  MVXV_KNOP(V6, VREG_PERM(0xc));
  ADD_KNOP(V10, V10, V6, 0);
  MV_KNOP(V11, V10, 0);
  ROL_KNOP(V11, V11, 0);
  ROL_KNOP(V11, V11, 0);
  ROL_KNOP(V11, V11, 0);
  ROL_KNOP(V11, V11, 0);
  ADD_KNOP(V11, V11, V6, 0);
  MV_KNOP(V12, V11, 0);
  ROL_KNOP(V12, V12, 0);
  ROL_KNOP(V12, V12, 0);
  ROL_KNOP(V12, V12, 0);
  ROL_KNOP(V12, V12, 0);
  ADD_KNOP(V12, V12, V6, 0);
  MVXV_KNOP(V6, even_output);
  ADD_KNOP(V9, V9, V6, 0);
  ADD_KNOP(V10, V10, V6, 0);
  ADD_KNOP(V11, V11, V6, 0);
  ADD_KNOP(V12, V12, V6, 0);

  FFT512_LOAD_ADDRESS(V4, input_bases);
  FFT512_LOAD_ADDRESS(V5, input_bases + 1);
  FFT512_LOAD_ADDRESS(V7, input_bases + 2);
  MVXV_KNOP(V6, even_input);
  ADD_KNOP(V4, V4, V6, 0);
  ADD_KNOP(V5, V5, V6, 0);
  ADD_KNOP(V7, V7, V6, 0);

  fft512_native_stage2_kernel(
      VMEM_ROW_ADDRESS(fft512_native_even_twiddle_2),
      input_bases + 3, even_input);

  MVXV_KNOP(V6, (odd_input - even_input - 16) & VREG_BADDR_MASK);
  ADD_KNOP(V4, V4, V6, 0);
  ADD_KNOP(V5, V5, V6, 0);
  ADD_KNOP(V7, V7, V6, 0);
  ADD_KNOP(V8, V8, V6, 0);

  FFT512_LOAD_ADDRESS(
      V9, VMEM_ROW_ADDRESS(fft512_native_stage2_output_bases));
  MV_KNOP(V10, V9, 0);
  ROL_KNOP(V10, V10, 0);
  ROL_KNOP(V10, V10, 0);
  ROL_KNOP(V10, V10, 0);
  ROL_KNOP(V10, V10, 0);
  MVXV_KNOP(V6, VREG_PERM(0xc));
  ADD_KNOP(V10, V10, V6, 0);
  MV_KNOP(V11, V10, 0);
  ROL_KNOP(V11, V11, 0);
  ROL_KNOP(V11, V11, 0);
  ROL_KNOP(V11, V11, 0);
  ROL_KNOP(V11, V11, 0);
  ADD_KNOP(V11, V11, V6, 0);
  MV_KNOP(V12, V11, 0);
  ROL_KNOP(V12, V12, 0);
  ROL_KNOP(V12, V12, 0);
  ROL_KNOP(V12, V12, 0);
  ROL_KNOP(V12, V12, 0);
  ADD_KNOP(V12, V12, V6, 0);
  MVXV_KNOP(V6, odd_output);
  ADD_KNOP(V9, V9, V6, 0);
  ADD_KNOP(V10, V10, V6, 0);
  ADD_KNOP(V11, V11, V6, 0);
  ADD_KNOP(V12, V12, V6, 0);

  fft512_native_stage2_kernel(
      VMEM_ROW_ADDRESS(fft512_native_odd_twiddle_2),
      0, 0);
}

#undef FFT512_NATIVE_STAGE2_OVERLAP
#undef FFT512_NATIVE_STAGE2_PRIME
#endif

static void fft512_stage2_branch(unsigned int input_row,
                                 unsigned int output_row,
                                 unsigned int twiddle_row)
{
  MVXV_KNOP(V8, input_row);
  MVXV_KNOP(V10, twiddle_row);
  MVXV_KNOP(V12, output_row);
  ADD_KNOP(V13, V8, V0, 0);
  MV_KNOP(V1, V13, 0);
  ADD_KNOP(V2, V7, V12, 0);

#define FFT512_STAGE2_PRIME() do { \
    ADD_LK8(V10, V10, V9, 0); \
    ROL_LK9(V1, V1, V1, 0); \
    ADD_KNOP(V1, V1, V5, 0); \
  } while(0)
#define FFT512_STAGE2_OVERLAP() do { \
    ADD_LK8(V10, V10, V9, 0); \
    ROL_LK9(V1, V1, V1, 0); \
    ADD_KNOP(V1, V1, V5, 0); \
    ROL_SK1(V2, V2, V2, 0); \
    SUB_KNOP(V2, V2, V5, 0); \
  } while(0)
#define FFT512_STAGE2_GROUP() do { \
    ADD_KNOP(V8, V8, V11, 0); \
    ADD_KNOP(V1, V0, V8, 0); \
    FFT512_STAGE2_OVERLAP(); \
    FFT512_STAGE2_OVERLAP(); \
    FFT512_STAGE2_OVERLAP(); \
    FFT512_STAGE2_OVERLAP(); \
    ADD_KNOP(V12, V12, V11, 0); \
    ADD_KNOP(V2, V7, V12, 0); \
    SUB_KNOP(V10, V10, V11, 0); \
  } while(0)
#define FFT512_STAGE2_DRAIN() do { \
    ROL_SK1(V2, V2, V2, 0); \
    SUB_KNOP(V2, V2, V5, 0); \
  } while(0)

  FFT512_STAGE2_PRIME();
  FFT512_STAGE2_PRIME();
  FFT512_STAGE2_PRIME();
  FFT512_STAGE2_PRIME();
  ADD_KNOP(V1, V1, V11, 0);
  SUB_KNOP(V10, V10, V11, 0);

  FFT512_STAGE2_GROUP();
  FFT512_STAGE2_GROUP();
  FFT512_STAGE2_GROUP();
  FFT512_STAGE2_DRAIN();
  FFT512_STAGE2_DRAIN();
  FFT512_STAGE2_DRAIN();
  FFT512_STAGE2_DRAIN();

#undef FFT512_STAGE2_DRAIN
#undef FFT512_STAGE2_GROUP
#undef FFT512_STAGE2_OVERLAP
#undef FFT512_STAGE2_PRIME
}

static void fft512_stage2(fft256_t *even_plan, fft256_t *odd_plan)
{
  FFT512_TRACE_PHASE(0x20);
  fft256_loworder_groups_to_skew(even_plan->data_location + 32);
  FFT512_TRACE_PHASE(0x21);
  fft256_loworder_groups_to_skew(odd_plan->data_location + 32);
  FFT512_TRACE_PHASE(0x22);
  MVXV_KNOP(V6, even_plan->bank_address_location_2);
  VNOP_LK15(V6);
  MVK15V_KNOP(V0, 0);
  MV_KNOP(V7, V0, 0);
  MVXV_KNOP(V5, 1 << VREG_PERM_SHIFT);
  MVXV_KNOP(V9, 1);
  MVXV_KNOP(V11, 4);
  fft512_stage2_branch(
      even_plan->data_location + 32, even_plan->data_location + 48,
      even_plan->twiddle_location_2);
  FFT512_TRACE_PHASE(0x23);
  fft512_stage2_branch(
      odd_plan->data_location + 32, odd_plan->data_location + 48,
      odd_plan->twiddle_location_2);
}

#ifdef FFT512_EXPERIMENTAL_NATIVE_STAGE2
static void fft512_stage3_branches_fused(
    unsigned int even_input_row, unsigned int even_output_row,
    unsigned int even_twiddle_row, unsigned int odd_input_row,
    unsigned int odd_output_row, unsigned int odd_twiddle_row)
{
#define FFT512_STAGE3_ADVANCE(row, input_row, output_row) do { \
    ADD_KNOP(V11, V11, V5, 0); \
    if(((row) & 3) == 3 && (row) != 15) { \
      ROL_KNOP(V0, V0, 0); \
    } \
    if((row) != 15) { \
      SUB_KNOP(V12, V12, V5, 0); \
    } \
    if(((row) & 3) == 3 && (row) != 15) { \
      MVXV_KNOP(V11, (input_row) + ((((row) + 1) >> 2) << VREG_PERM_SHIFT)); \
      MVXV_KNOP(V12, (output_row) + ((16 - (((row) + 1) >> 2)) << VREG_PERM_SHIFT)); \
    } \
  } while(0)
#define FFT512_STAGE3_PRIME(row, output_address, input_row, output_row) do { \
    ADD_LK8(V3, V3, V8, 0); \
    ADD_KNOP(V1, V0, V11, 0); \
    ADD_KNOP((output_address), V0, V12, 0); \
    ROL_LK9(V0, V1, V0, 0); \
    ROL_KNOP(V0, V0, 0); \
    ROL_KNOP(V0, V0, 0); \
    FFT512_STAGE3_ADVANCE((row), (input_row), (output_row)); \
    ROL_KNOP(V0, V0, 0); \
  } while(0)
#define FFT512_STAGE3_FUSED_PRIME( \
    row, output_address, input_row, output_row) do { \
    ADD_LK8(V3, V3, V8, 0); \
    ADD_KNOP(V1, V0, V11, 0); \
    ADD_KNOP(V2, V0, V12, 0); \
    ROL_LK9(V0, V1, V0, 0); \
    ROL_KNOP(V0, V0, 0); \
    ROL_KNOP(V0, V0, 0); \
    FFT512_STAGE3_ADVANCE((row), (input_row), (output_row)); \
    ROL_KNOP(V0, V0, 0); \
    MV_SK1((output_address), (output_address), V2); \
  } while(0)
#define FFT512_STAGE3_OVERLAP( \
    row, saved_address, input_row, output_row) do { \
    ADD_LK8(V3, V3, V8, 0); \
    ADD_KNOP(V1, V0, V11, 0); \
    ADD_KNOP(V2, V0, V12, 0); \
    ROL_LK9(V0, V1, V0, 0); \
    ROL_KNOP(V0, V0, 0); \
    ROL_KNOP(V0, V0, 0); \
    FFT512_STAGE3_ADVANCE((row), (input_row), (output_row)); \
    ROL_SK1(V0, (saved_address), V0, 0); \
    MV_KNOP((saved_address), V2, 0); \
  } while(0)
#define FFT512_STAGE3_BRANCH_BODY(input_row, output_row) do { \
    FFT512_STAGE3_OVERLAP(4, V4, (input_row), (output_row)); \
    FFT512_STAGE3_OVERLAP(5, V7, (input_row), (output_row)); \
    FFT512_STAGE3_OVERLAP(6, V9, (input_row), (output_row)); \
    FFT512_STAGE3_OVERLAP(7, V10, (input_row), (output_row)); \
    FFT512_STAGE3_OVERLAP(8, V4, (input_row), (output_row)); \
    FFT512_STAGE3_OVERLAP(9, V7, (input_row), (output_row)); \
    FFT512_STAGE3_OVERLAP(10, V9, (input_row), (output_row)); \
    FFT512_STAGE3_OVERLAP(11, V10, (input_row), (output_row)); \
    FFT512_STAGE3_OVERLAP(12, V4, (input_row), (output_row)); \
    FFT512_STAGE3_OVERLAP(13, V7, (input_row), (output_row)); \
    FFT512_STAGE3_OVERLAP(14, V9, (input_row), (output_row)); \
    FFT512_STAGE3_OVERLAP(15, V10, (input_row), (output_row)); \
  } while(0)

  MV_KNOP(V0, V14, 0);
  MVXV_KNOP(V11, even_input_row);
  MVXV_KNOP(V12, even_output_row);
  MVXV_KNOP(V3, even_twiddle_row);
  FFT512_STAGE3_PRIME(0, V4, even_input_row, even_output_row);
  FFT512_STAGE3_PRIME(1, V7, even_input_row, even_output_row);
  FFT512_STAGE3_PRIME(2, V9, even_input_row, even_output_row);
  FFT512_STAGE3_PRIME(3, V10, even_input_row, even_output_row);
  FFT512_STAGE3_BRANCH_BODY(even_input_row, even_output_row);

  MV_KNOP(V0, V14, 0);
  MVXV_KNOP(V11, odd_input_row);
  MVXV_KNOP(V12, odd_output_row);
  MVXV_KNOP(V3, odd_twiddle_row);
  FFT512_STAGE3_FUSED_PRIME(0, V4, odd_input_row, odd_output_row);
  FFT512_STAGE3_FUSED_PRIME(1, V7, odd_input_row, odd_output_row);
  FFT512_STAGE3_FUSED_PRIME(2, V9, odd_input_row, odd_output_row);
  FFT512_STAGE3_FUSED_PRIME(3, V10, odd_input_row, odd_output_row);
  FFT512_STAGE3_BRANCH_BODY(odd_input_row, odd_output_row);
  VNOP_SK1(V4);
  VNOP_SK1(V7);
  VNOP_SK1(V9);
  VNOP_SK1(V10);

#undef FFT512_STAGE3_BRANCH_BODY
#undef FFT512_STAGE3_OVERLAP
#undef FFT512_STAGE3_FUSED_PRIME
#undef FFT512_STAGE3_PRIME
#undef FFT512_STAGE3_ADVANCE
}
#endif

static void fft512_run_fft256_branches(fft512_t *plan)
{
  fft256_t *even_plan = &plan->even_plan;
  fft256_t *odd_plan = &plan->odd_plan;
  const unsigned int even_stage_2_row = even_plan->data_location + 48;
  const unsigned int odd_stage_2_row = odd_plan->data_location + 48;

  FFT512_STAGE_TIME(7, {
#ifdef FFT512_EXPERIMENTAL_NATIVE_STAGE2
    fft512_native_stage1(even_plan, odd_plan);
#else
    fft512_stage1(even_plan, odd_plan);
#endif
  });
  FFT512_STAGE_TIME(8, {
#ifdef FFT512_EXPERIMENTAL_NATIVE_STAGE2
    fft512_native_stage2(even_plan, odd_plan);
#else
    fft512_stage2(even_plan, odd_plan);
#endif
  });
  FFT512_STAGE_TIME(9, {
#ifndef FFT512_EXPERIMENTAL_NATIVE_STAGE2
    fft256_stage2_skew_to_stage3_skew(even_stage_2_row);
    fft256_stage2_skew_to_stage3_skew(odd_stage_2_row);
#endif
  });
  FFT512_STAGE_TIME(10, {
    MVXV_KNOP(V6, even_plan->bank_address_location_0);
    VNOP_LK15(V6);
    MVK15V_KNOP(V14, 0);
    MVXV_KNOP(V5, 4 << VREG_PERM_SHIFT);
    MVXV_KNOP(V8, 1);
    FFT512_TRACE_PHASE(0x30);
#ifdef FFT512_EXPERIMENTAL_NATIVE_STAGE2
    fft512_stage3_branches_fused(
        even_stage_2_row, even_plan->data_location_0,
        even_plan->twiddle_location_3, odd_stage_2_row,
        odd_plan->data_location_0, odd_plan->twiddle_location_3);
#else
    MV_KNOP(V0, V14, 0);
    fft256_stage_3_preloaded_common(
        even_stage_2_row, even_plan->data_location_0,
        even_plan->twiddle_location_3);
    FFT512_TRACE_PHASE(0x31);
    MV_KNOP(V0, V14, 0);
    fft256_stage_3_preloaded_common(
        odd_stage_2_row, odd_plan->data_location_0,
        odd_plan->twiddle_location_3);
#endif
  });
}

static void fft512_final_layout(fft512_t *plan)
{
  FFT512_LOAD_ADDRESS(V0, plan->final_address_location);
  FFT512_LOAD_ADDRESS(V1, plan->final_address_location + 1);
  FFT512_LOAD_ADDRESS(V2, plan->final_address_location + 2);
  FFT512_LOAD_ADDRESS(V3, plan->final_address_location + 3);
  MVXV_KNOP(V13, 2);
  ADD_KNOP(V4, V1, V13, 0);
  ADD_KNOP(V5, V0, V13, 0);
  ADD_KNOP(V7, V3, V13, 0);
  ADD_KNOP(V8, V2, V13, 0);
  FFT512_LOAD_ADDRESS(V9, plan->final_address_delta_location);
  MVXV_KNOP(V13, plan->data_location_0);
  MVXV_KNOP(V14, 1);

#define FFT512_FINAL_LAYOUT_BLOCK() do { \
    ROL_LK13(V0, V0, V0, 0); \
    ROL_LK13(V1, V1, V1, 0); \
    ROL_LK13(V2, V2, V2, 0); \
    ROL_LK13(V3, V3, V3, 0); \
    ROL_LK13(V4, V4, V4, 0); \
    ADD_SK13(V13, V13, V14, 0); \
    ROL_LK13(V5, V5, V5, 0); \
    ADD_SK13(V13, V13, V14, 0); \
    ROL_LK13(V7, V7, V7, 0); \
    ADD_SK13(V13, V13, V14, 0); \
    ROL_LK13(V8, V8, V8, 0); \
    ADD_SK13(V13, V13, V14, 0); \
    ADD_SK13(V13, V13, V14, 0); \
    ADD_SK13(V13, V13, V14, 0); \
    ADD_SK13(V13, V13, V14, 0); \
    ADD_SK13(V13, V13, V14, 0); \
    ADD_KNOP(V0, V0, V9, 0); \
    ADD_KNOP(V1, V1, V9, 0); \
    ADD_KNOP(V2, V2, V9, 0); \
    ADD_KNOP(V3, V3, V9, 0); \
    ADD_KNOP(V4, V4, V9, 0); \
    ADD_KNOP(V5, V5, V9, 0); \
    ADD_KNOP(V7, V7, V9, 0); \
    ADD_KNOP(V8, V8, V9, 0); \
  } while(0)

  FFT512_FINAL_LAYOUT_BLOCK();
  FFT512_FINAL_LAYOUT_BLOCK();
  FFT512_FINAL_LAYOUT_BLOCK();

#undef FFT512_FINAL_LAYOUT_BLOCK

  VNOP_LK13(V0);
  VNOP_LK13(V1);
  VNOP_LK13(V2);
  VNOP_LK13(V3);
  VNOP_LK13(V4);
  ADD_SK13(V13, V13, V14, 0);
  VNOP_LK13(V5);
  ADD_SK13(V13, V13, V14, 0);
  VNOP_LK13(V7);
  ADD_SK13(V13, V13, V14, 0);
  VNOP_LK13(V8);
  ADD_SK13(V13, V13, V14, 0);
  ADD_SK13(V13, V13, V14, 0);
  ADD_SK13(V13, V13, V14, 0);
  ADD_SK13(V13, V13, V14, 0);
  ADD_SK13(V13, V13, V14, 0);
}

#undef FFT512_LOAD_ADDRESS

static void fft_512_run(fft512_t *plan)
{
  unsigned int start_clk;
  unsigned int end_clk;

  CSR_READ(TIMER_VALUE, start_clk);

  FFT512_STAGE_TIME(0, {
    if(plan->negate_input) {
      fft512_negate_input_to_copy(plan);
    } else {
      fft512_shift_16_rows(
          plan->data_location + 16, plan->input_copy_location + 16, 8);
    }
  });

  FFT512_STAGE_TIME(1, {
    MVXV_KNOP(V0, plan->cfg_location);
    VNOP_LK14(V0);
    fft512_radix2_stage(plan);
  });

  FFT512_STAGE_TIME(2, fft512_direct_stage0(plan));

  FFT512_STAGE_TIME(
      3, fft512_run_fft256_branches(plan));

  FFT512_STAGE_TIME(4, {
    fft512_shift_16_rows(
        plan->odd_plan.data_location_0,
        plan->odd_plan.data_location_0, 8);
  });

  FFT512_STAGE_TIME(5, fft512_final_layout(plan));

  CSR_READ(TIMER_VALUE, end_clk);
  *pass_fail_1 = end_clk - start_clk;
}

static void fft_512_run_to_stage2(fft512_t *plan)
{
  unsigned int start_clk;
  unsigned int end_clk;
  CSR_READ(TIMER_VALUE, start_clk);

  if(plan->negate_input) {
    fft512_negate_input_to_copy(plan);
  } else {
    fft512_shift_16_rows(
        plan->data_location + 16, plan->input_copy_location + 16, 8);
  }

  MVXV_KNOP(V0, plan->cfg_location);
  VNOP_LK14(V0);
  fft512_radix2_stage(plan);
  fft512_direct_stage0(plan);
#ifdef FFT512_EXPERIMENTAL_NATIVE_STAGE2
  fft512_native_stage1(&plan->even_plan, &plan->odd_plan);
  fft512_native_stage2(&plan->even_plan, &plan->odd_plan);
#else
  fft512_stage1(&plan->even_plan, &plan->odd_plan);
  fft512_stage2(&plan->even_plan, &plan->odd_plan);
  fft256_stage2_skew_to_stage3_skew(plan->even_plan.data_location + 48);
  fft256_stage2_skew_to_stage3_skew(plan->odd_plan.data_location + 48);
#endif

  CSR_READ(TIMER_VALUE, end_clk);
  *pass_fail_1 = end_clk - start_clk;
}

static void fft_512_run_to_stage1(fft512_t *plan)
{
  unsigned int start_clk;
  unsigned int end_clk;
  CSR_READ(TIMER_VALUE, start_clk);

  if(plan->negate_input) {
    fft512_negate_input_to_copy(plan);
  } else {
    fft512_shift_16_rows(
        plan->data_location + 16, plan->input_copy_location + 16, 8);
  }

  MVXV_KNOP(V0, plan->cfg_location);
  VNOP_LK14(V0);
  fft512_radix2_stage(plan);
  fft512_direct_stage0(plan);
#ifdef FFT512_EXPERIMENTAL_NATIVE_STAGE2
  fft512_native_stage1(&plan->even_plan, &plan->odd_plan);
#else
  fft512_stage1(&plan->even_plan, &plan->odd_plan);
#endif

  CSR_READ(TIMER_VALUE, end_clk);
  *pass_fail_1 = end_clk - start_clk;
}

#undef FFT512_STAGE_TIME

#ifdef FFT_512_INCLUDE_VERIFICATION
static int fft_512_result_check(int benchmark_start_row,
                                int result_start_row,
                                int total_sample)
{
  int flag = 1;
  STALL(10);

  for(int index = 0; index < total_sample; index++) {
    if(vector_memory[benchmark_start_row * 16 + index] !=
       vector_memory[result_start_row * 16 + index]) {
      flag = 0;
    }
  }
  return flag;
}
#endif

#endif
