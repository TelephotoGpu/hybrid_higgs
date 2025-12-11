#include "xbaseband.h"
#include "vmem.h"
#include "csr_control.h"
#include "pass_fail.h"
#include "ringbus.h"
#include "ifft_1024_3914.h"
#include "vmalloc.h"
#include "../../../../../../generated/stimulus.h"

#include "ringbus2_pre.h"
#ifndef OUR_RING_ENUM
#define OUR_RING_ENUM RING_ENUM_CS20
#endif
#include "ringbus2_post.h"

#define CAPTURE_START 0xf7240001
#define CAPTURE_DONE  0xf7240002
#define CAPTURE_PASS  0xf7240003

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

  for(unsigned int index = 0; index < IFFT_1024_STIMULUS_LENGTH; index++) {
    input_ptr[index] = ifft_1024_stimulus_words[index];
    capture_ptr[index] = ifft_1024_stimulus_words[index];
  }

  ifft1024_t plan = get_ifft1024_plan(
      VMEM_ROW_ADDRESS(input_ptr),
      VMEM_ROW_ADDRESS(output_ptr));

  report_word(CAPTURE_START);
  report_word(VMEM_DMA_ADDRESS(capture_ptr));
  report_word(VMEM_DMA_ADDRESS(output_ptr));
  ifft_1024_run(&plan);
  STALL(20);
  report_word(CAPTURE_DONE);
  report_word(CAPTURE_PASS);
  return 0;
}
