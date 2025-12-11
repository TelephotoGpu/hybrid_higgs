#include "xbaseband.h"
#include "vmem.h"
#include "csr_control.h"
#include "pass_fail.h"
#include "ringbus.h"
#include "flush_config_word_data.h"
#define RECORD_FFT_1024_STAGE_TIMES
#include "fft_1024_3914.h"
#include "vmalloc.h"
#include "../../../../../../generated/stimulus.h"

#include "ringbus2_pre.h"
#ifndef OUR_RING_ENUM
#define OUR_RING_ENUM RING_ENUM_CS20
#endif
#include "ringbus2_post.h"

#define CAPTURE_START 0xf1000001
#define CAPTURE_DONE  0xf1000002
#define CAPTURE_PASS  0xf1000003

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

  unsigned int *output_ptr[FFT_STIMULUS_TRANSFORMS];
  unsigned int *input_ptr[FFT_STIMULUS_TRANSFORMS];
  unsigned int *input_capture_ptr[FFT_STIMULUS_TRANSFORMS];
  fft1024_t plans[FFT_STIMULUS_TRANSFORMS];

  for(unsigned int transform = 0; transform < FFT_STIMULUS_TRANSFORMS; transform++) {
    output_ptr[transform] = vmalloc_single(&mgr);
    input_ptr[transform] = vmalloc_single(&mgr);
    input_capture_ptr[transform] = vmalloc_single(&mgr);
    if(output_ptr[transform] == 0 || input_ptr[transform] == 0 ||
       input_capture_ptr[transform] == 0) {
      report_word(0xf1ff0001);
      return 1;
    }
    for(unsigned int i = 0; i < FFT_STIMULUS_LENGTH; i++) {
      input_ptr[transform][i] = fft_stimulus_words[transform][i];
      input_capture_ptr[transform][i] = fft_stimulus_words[transform][i];
    }
    unsigned int plan_start_clk;
    unsigned int plan_end_clk;
    CSR_READ(TIMER_VALUE, plan_start_clk);
    asm volatile("" ::: "memory");
    plans[transform] = get_fft1024_plan(
        VMEM_ROW_ADDRESS(input_ptr[transform]),
        VMEM_ROW_ADDRESS(output_ptr[transform]));
    asm volatile("" ::: "memory");
    CSR_READ(TIMER_VALUE, plan_end_clk);
    *pass_fail_0 = plan_end_clk - plan_start_clk;
  }

  report_word(CAPTURE_START);
  report_word(FFT_STIMULUS_TRANSFORMS);
  report_word(VMEM_DMA_ADDRESS(fft1024_stage_cycles));
  for(unsigned int transform = 0; transform < FFT_STIMULUS_TRANSFORMS; transform++) {
    report_word(VMEM_DMA_ADDRESS(input_capture_ptr[transform]));
    report_word(VMEM_DMA_ADDRESS(output_ptr[transform]));
  }

  for(unsigned int transform = 0; transform < FFT_STIMULUS_TRANSFORMS; transform++) {
    SET_REG(x3, 0xf1020000);
    fft_1024_run(&plans[transform]);
    STALL(20);
    SET_REG(x3, 0xf102ffff);
  }

  report_word(CAPTURE_DONE);
  report_word(CAPTURE_PASS);
  return 0;
}
