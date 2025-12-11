## Status: not runnable, not in CI

Stopped working when the system moved to Grav3 and the FPGAs were renamed. This test drives the cs30 FPGA, which was removed from the top-level testbench, so `tb.cpp` no longer compiles (`cs30_top` does not exist). It had already been dropped from the automated tests as outdated once `test_fft_lib_1` (the cs20 version) replaced it. Use `test_fft_lib_1`.

# Test
Test older version of FFT that is NOT "in place".  It uses 4 temporary buffers in addition to in/put.

# status
Not in jenkisn test.
