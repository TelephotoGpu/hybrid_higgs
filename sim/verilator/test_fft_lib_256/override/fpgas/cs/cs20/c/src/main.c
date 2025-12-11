#include "xbaseband.h"
#include "vmem.h"
#include "csr_control.h"
#include "pass_fail.h"
#include "ringbus.h"
#define RECORD_FFT_256_EXECUTION_TIME
#define RECORD_FFT_256_STAGE_TIMES
#include "fft_256_3914.h"
#include "vmalloc.h"
#include "../../../../../../generated/stimulus.h"

#include "ringbus2_pre.h"
#ifndef OUR_RING_ENUM
#define OUR_RING_ENUM RING_ENUM_CS20
#endif
#include "ringbus2_post.h"

#define CAPTURE_START 0xf2560001
#define CAPTURE_DONE  0xf2560002
#define CAPTURE_PASS  0xf2560003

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

  SET_REG(x3, 0xaaaa0000);

  unsigned int *capture_ptr = vmalloc_single(&mgr);
  unsigned int *output_ptr = vmalloc_single(&mgr);
  unsigned int *input_ptr = vmalloc_single(&mgr);
  if(capture_ptr == 0 || output_ptr == 0 || input_ptr == 0) {
    return 1;
  }

  for(unsigned int index = 0; index < FFT_256_STIMULUS_LENGTH; index++) {
    input_ptr[index] = fft_256_stimulus_words[index];
    capture_ptr[index] = fft_256_stimulus_words[index];
  }

  unsigned int plan_start_clk;
  unsigned int plan_end_clk;
  CSR_READ(TIMER_VALUE, plan_start_clk);
  asm volatile("" ::: "memory");
  fft256_t plan = get_fft256_plan(
      VMEM_ROW_ADDRESS(input_ptr),
      VMEM_ROW_ADDRESS(output_ptr));
  asm volatile("" ::: "memory");
  CSR_READ(TIMER_VALUE, plan_end_clk);
  *pass_fail_0 = plan_end_clk - plan_start_clk;
  unsigned int *result_ptr = output_ptr;
  if(FFT_256_STAGE_COUNT < 4) {
    result_ptr = input_ptr + FFT_256_STAGE_COUNT * FFT_256_STIMULUS_LENGTH;
  }

  report_word(CAPTURE_START);
  report_word(VMEM_DMA_ADDRESS(capture_ptr));
  report_word(VMEM_DMA_ADDRESS(result_ptr));
  report_word(VMEM_DMA_ADDRESS(input_ptr));
  report_word(VMEM_DMA_ADDRESS(fft256_stage_cycles));

  SET_REG(x3, 0xdead0000);
  fft_256_run_stages(&plan, FFT_256_STAGE_COUNT);
  STALL(20);
  SET_REG(x3, 0xdeadffff);
  report_word(CAPTURE_DONE);
  report_word(CAPTURE_PASS);
  return 0;
}
