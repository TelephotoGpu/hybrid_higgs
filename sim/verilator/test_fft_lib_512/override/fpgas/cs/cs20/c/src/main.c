#include "xbaseband.h"
#include "vmem.h"
#include "csr_control.h"
#include "pass_fail.h"
#include "ringbus.h"
#include "../../../../../../generated/trace_config.h"
#include "fft_512_3914.h"
#include "vmalloc.h"
#include "../../../../../../generated/stimulus.h"

#include "ringbus2_pre.h"
#ifndef OUR_RING_ENUM
#define OUR_RING_ENUM RING_ENUM_CS20
#endif
#include "ringbus2_post.h"

#define CAPTURE_START 0xf5120001
#define CAPTURE_DONE  0xf5120002
#define CAPTURE_PASS  0xf5120003

VMalloc mgr;

static void report_word(unsigned int data)
{
  unsigned int occupancy;
  do {
    CSR_READ(RINGBUS_SCHEDULE_OCCUPANCY, occupancy);
  } while(occupancy >= RINGBUS_SCHEDULE_DEPTH);

  CSR_WRITE(RINGBUS_WRITE_ADDR, RING_ADDR_PC);
  CSR_WRITE(RINGBUS_WRITE_DATA, data);
  CSR_WRITE(RINGBUS_WRITE_EN, 0);
}

int main(void)
{
  init_VMalloc(&mgr);

  unsigned int *capture_ptr = vmalloc_single(&mgr);
  unsigned int *output_ptr = vmalloc_single(&mgr);
  unsigned int *input_ptr = vmalloc_single(&mgr);
  if(capture_ptr == 0 || output_ptr == 0 || input_ptr == 0) {
    return 1;
  }

  for(unsigned int index = 0; index < FFT_512_STIMULUS_LENGTH; index++) {
    input_ptr[index] = fft_512_stimulus_words[index];
    capture_ptr[index] = fft_512_stimulus_words[index];
  }

  fft512_t plan = get_fft512_plan(
      VMEM_ROW_ADDRESS(input_ptr),
      VMEM_ROW_ADDRESS(output_ptr));

  report_word(CAPTURE_START);
  report_word(VMEM_DMA_ADDRESS(capture_ptr));
  report_word(VMEM_DMA_ADDRESS(output_ptr));
#ifdef TRACE_FFT_512_PHASES
  SET_REG(x3, 0xf5120000);
#endif
#ifdef CAPTURE_FFT512_STAGE1
  fft_512_run_to_stage1(&plan);
  for(unsigned int index = 0; index < 256; index++) {
    output_ptr[index] = fft512_even_workspace[32 * 16 + index];
    output_ptr[256 + index] = fft512_odd_workspace[32 * 16 + index];
  }
#elif defined(CAPTURE_FFT512_STAGE2)
  fft_512_run_to_stage2(&plan);
  for(unsigned int index = 0; index < 256; index++) {
    output_ptr[index] = fft512_even_workspace[48 * 16 + index];
    output_ptr[256 + index] = fft512_odd_workspace[48 * 16 + index];
  }
#else
  fft_512_run(&plan);
#endif
#ifdef TRACE_FFT_512_PHASES
  SET_REG(x3, 0xf512ffff);
#endif
  STALL(20);
  report_word(CAPTURE_DONE);
  report_word(CAPTURE_PASS);
  return 0;
}
