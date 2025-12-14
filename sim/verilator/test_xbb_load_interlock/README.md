Regression test for the scalar-load hazard behind back-pressured Xbaseband instructions (cs20).

The DBusSimple data bus returns a load response for one cycle and cannot hold it while the memory stage is stalled. An Xbaseband instruction waiting for the datapath stalls writeBack, so a `lw` issued directly behind it can get its response while the memory stage is stuck. The core then prints `ERROR DBusSimplePlugin doesn't allow memory stage stall when read happend` and hangs.

Phases 0-7 put a `lw` (scalar dmem or VMEM) behind SK1 / LK8 / LK9 groups in one `asm volatile` block, with varying datapath backlog. Phases 8-9 emit the exact sequence that hangs `test_fft_lib_512` when built with GCC 16.1 (`LOAD_ADDRESS` x3, `ADD_KNOP` x3, then a `lw`), hand-written so every compiler produces it.

Results (core as in `fix-atan`, GCC 7.2 `/opt/riscv`):
- Unpatched core: phase 8 hangs the core with the ERROR above; the tb fails on `MAX_US`.
- With the decode-stage load interlock (`libs/riscv-baseband/scala/Xbaseband.scala`): all phases pass.
- Bypassing the `eb15` buffers in `vmem_dat_6_5_1_1.v` does not change either result.

The tb writes `wave_dump.vcd` (`+trace`); a hung run produces gigabytes, so delete it.
