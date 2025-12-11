## Status: not runnable, not in CI

Stopped working when the system moved to Grav3: it overrides the cs21 and cs30 firmware, and those FPGAs were removed from the top-level testbench, so the cs21 memory images are never built and the simulation aborts on the missing `scalar0.mif`. It was a compile-only test and was dropped from the automated list during the Grav3 transition. Use `test_fft_lib_*`.

# Test
On board verification of Optimized fft

# Instructions

* In a new window, run `scripts/dump_ringbus.py`
* make vall
* make bootload_cs20

# Passing output:
`0xf0000003` is the passing ringbus message

```
0xf0000001
0x228d
0xf0000003
```

# Failing output:
`0xf0000004` is the failing ringbus message

```
0xf0000001
0x228d
0xf0000004
```

