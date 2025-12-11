## Status: not runnable, not in CI

Stopped working when the system moved to Grav3 and cs30 was removed from the top-level testbench; the cs30 firmware runs on nothing and the simulation produces no output, then segfaults. It had already been dropped from the automated tests as outdated once `test_fft_lib_1` replaced it. Use `test_fft_lib_*`.

# Test
This is a 1024 optimized fft test from zhen

# status
currently passes
