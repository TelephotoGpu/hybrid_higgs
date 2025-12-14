#include "xbaseband.h"
#include "vmem.h"
#include "csr_control.h"
#include "bootloader.h"
#include "pass_fail.h"
#include "ringbus.h"
#include "config_word_cmul_eq_00.h"
#include "stall.h"

#include "ringbus2_pre.h"
#define OUR_RING_ENUM RING_ENUM_CS20
#include "ringbus2_post.h"

// A stalling Xbaseband instruction (SK1 waiting for the datapath result,
// LK9 waiting for a VMEM row) back-pressures writeBack. A scalar `lw` issued
// right behind it can get its bus response while the memory stage is stuck, and
// the data is lost (or the core hangs). Each phase below puts a `lw` behind a
// stalling Xbaseband instruction in ONE asm block so the compiler cannot
// reorder or separate them, and checks the loaded value.

#define ITERATIONS 64
#define NPROBE 8
#define NPHASE 10

// Xbaseband opcode followed by NOPS nops and then `lw dst, 0(addr)`
#define XBB_NOP0 ""
#define XBB_NOP1 "nop\n\t"
#define XBB_NOP2 "nop\n\tnop\n\t"
#define XBB_WORD(KOP, S1)                                                      \
  ".word(((" _XSTR(S1) ") << " _XSTR(OPCODE_S1_SHIFT) ") | (" _XSTR(KOP)        \
  " << " _XSTR(OPCODE_K_SHIFT) ") | (0x0b))\n\t"
#define XBB_THEN_LW(KOP, S1, NOPS, dst, addr)                                  \
  asm volatile(XBB_WORD(KOP, S1) NOPS "lw %0, 0(%1)"                           \
               : "=r"(dst) : "r"(addr) : "memory")
// ADD_KNOP(ds, s1, s2) as a raw word so it can share an asm block with a lw
#define ADD_WORD(ds, S1, S2)                                                   \
  ".word(((" _XSTR(S1) ") << " _XSTR(OPCODE_S1_SHIFT) ") | ((" _XSTR(S2)       \
  ") << " _XSTR(OPCODE_S2_SHIFT) ") | (1 << " _XSTR(OPCODE_OP_SHIFT)           \
  ") | ((" _XSTR(ds) ") << " _XSTR(OPCODE_DS_SHIFT) ") | (0x0b))\n\t"
#define LOAD_ADDR(reg, row)                                                    \
  do { MVXV_KNOP(V6, (row)); VNOP_LK15(V6); MVK15V_KNOP((reg), 0); } while(0)
// The instruction pair GCC 16 produced in fft_512_3914.h:1083-1086:
// ADD_KNOP(V4..), ADD_KNOP(V5..), ADD_KNOP(V7..) immediately followed by a stack
// reload `lw`. Written by hand so every compiler emits it.
#define ADD3_THEN_LW(dst, addr)                                                \
  asm volatile(ADD_WORD(V4, V4, V6) ADD_WORD(V5, V5, V6) ADD_WORD(V7, V7, V6)  \
               "lw %0, 0(%1)" : "=r"(dst) : "r"(addr) : "memory")
// two back-to-back Xbaseband words, then the lw
#define XBB2_THEN_LW(K1, S1, K2, S2, dst, addr)                                \
  asm volatile(XBB_WORD(K1, S1) XBB_WORD(K2, S2) "lw %0, 0(%1)"                \
               : "=r"(dst) : "r"(addr) : "memory")

VMEM_SECTION unsigned int a_row[16];
VMEM_SECTION unsigned int b_row[16];
VMEM_SECTION unsigned int o_row[16];

// scalar data memory, read with lw
VMEM_SECTION volatile unsigned int vprobe[NPROBE];

volatile unsigned int probe[NPROBE] = {
    0xA5000000, 0xA5000001, 0xA5000002, 0xA5000003,
    0xA5000004, 0xA5000005, 0xA5000006, 0xA5000007};

void report_test_results(unsigned int data)
{
  unsigned int occupancy;

  while(1)
    {
      CSR_READ(RINGBUS_SCHEDULE_OCCUPANCY, occupancy);
      if(occupancy < RINGBUS_SCHEDULE_DEPTH)
        {
          break;
        }
    }

  CSR_WRITE(RINGBUS_WRITE_ADDR, RING_ADDR_PC);
  CSR_WRITE(RINGBUS_WRITE_DATA, data);
  CSR_WRITE(RINGBUS_WRITE_EN, 0);
}

int main(void)
{

  report_test_results(0xdeadbeef);

  for(int i = 0; i < 16; i++)
    {
      a_row[i] = (unsigned int)((i + 1) | ((i + 2) << 16));
      b_row[i] = (unsigned int)((i + 3) | ((i + 4) << 16));
    }

  unsigned int cfg = VMEM_ADDRESS(config_word_cmul_eq_00);
  unsigned int a = VMEM_ADDRESS(a_row);
  unsigned int b = VMEM_ADDRESS(b_row);
  unsigned int o = VMEM_ADDRESS(o_row);

  MVXV_KNOP(V0, cfg);
  VNOP_LK14(V0);
  STALL(10);
  STALL(10);
  STALL(10);

  MVXV_KNOP(V1, a);
  MVXV_KNOP(V2, b);
  MVXV_KNOP(V3, o);

  for(int k = 0; k < NPROBE; k++)
    {
      vprobe[k] = 0x5A000000u + k;
    }

  unsigned int bad[NPHASE] = {0};
  unsigned int total = 0;

  // burst = number of back-to-back LK8/LK9/SK1 groups issued before the group
  // that ends in "xbb op + lw"; a longer burst means a bigger datapath backlog
  static const unsigned char burst_len[NPHASE] = {0, 4, 8, 8, 8, 8, 16, 16, 0, 0};
  // 0: SK1,lw dmem  1: SK1,lw vmem  2: LK9,lw dmem  3: LK9,lw vmem
  // 4: SK1,LK8,lw dmem  5: SK1,LK8,lw vmem   (an LK8 right behind an SK1 stalls
  // for many cycles while the datapath drains)
  // 6/7: LOAD_ADDRESS x3, then ADD x3 with the lw fused behind the last ADD
  // (the exact sequence that hangs test_fft_lib_512 built with GCC 16)
  static const unsigned char kind[NPHASE]      = {0, 0, 0, 2, 4, 5, 4, 5, 6, 7};

  for(int ph = 0; ph < NPHASE; ph++)
    {
      for(int i = 0; i < ITERATIONS; i++)
        {
          const unsigned int k = i % NPROBE;
          const volatile unsigned int* dp = &probe[k];
          const volatile unsigned int* vp = &vprobe[k];
          unsigned int v;
          unsigned int exp = 0xA5000000u + k;

          for(int g = 0; g < burst_len[ph]; g++)
            {
              VNOP_LK8(V1);
              VNOP_LK9(V2);
              VNOP_SK1(V3);
            }
          switch(kind[ph])
            {
            case 0: VNOP_LK8(V1); VNOP_LK9(V2);
                    XBB_THEN_LW(1, V3, XBB_NOP0, v, dp); break;
            case 1: exp = 0x5A000000u + k; VNOP_LK8(V1); VNOP_LK9(V2);
                    XBB_THEN_LW(1, V3, XBB_NOP0, v, vp); break;
            case 2: VNOP_LK8(V1);
                    XBB_THEN_LW(9, V2, XBB_NOP0, v, dp);
                    VNOP_SK1(V3); break;
            case 3: exp = 0x5A000000u + k; VNOP_LK8(V1);
                    XBB_THEN_LW(9, V2, XBB_NOP0, v, vp);
                    VNOP_SK1(V3); break;
            case 4: VNOP_LK8(V1); VNOP_LK9(V2);
                    XBB2_THEN_LW(1, V3, 8, V1, v, dp);           // SK1, LK8, lw dmem
                    VNOP_LK9(V2); VNOP_SK1(V3); break;
            case 5: exp = 0x5A000000u + k; VNOP_LK8(V1); VNOP_LK9(V2);
                    XBB2_THEN_LW(1, V3, 8, V1, v, vp);           // SK1, LK8, lw vmem
                    VNOP_LK9(V2); VNOP_SK1(V3); break;
            case 6: LOAD_ADDR(V4, 5); LOAD_ADDR(V5, 6); LOAD_ADDR(V7, 7);
                    MVXV_KNOP(V6, 0x40);
                    ADD3_THEN_LW(v, dp); break;
            default: exp = 0x5A000000u + k;
                    LOAD_ADDR(V4, 5); LOAD_ADDR(V5, 6); LOAD_ADDR(V7, 7);
                    MVXV_KNOP(V6, 0x40);
                    ADD3_THEN_LW(v, vp); break;
            }
          if(v != exp)
            {
              bad[ph]++;
              total++;
            }
        }
    }

  for(int ph = 0; ph < NPHASE; ph++)
    {
      report_test_results(bad[ph]);
    }
  report_test_results(total == 0 ? 0x600DF00Du : 0x0BADF00Du);
  while(1) {}
}
