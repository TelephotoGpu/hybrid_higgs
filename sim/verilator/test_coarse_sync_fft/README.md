## Status: not runnable, not in CI

Never part of the automated tests. It is a Grav2 multi-FPGA bench (cs00, cs10, cs11, cs21, cs30, cs31) and stopped working when the FPGAs were renamed for Grav3: `tb.cpp` dereferences `cs00_top` and `cs10_top`, which no longer exist. Its firmware forks also stopped compiling when `SCHEDULE_CMD`/`SCHEDULE_RESET_CMD` were removed, and the current toolchain's stricter warnings (`strict-prototypes`, `maybe-uninitialized`) are errors there. Needs a Grav3 port.

# Purpose

Mover 3 project proves that reverse mover is working.  This project is copied from that but adds fft from `test_fixed_rx` and tries to put everything together

