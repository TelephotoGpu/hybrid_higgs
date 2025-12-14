# Purpose

Runs the custom RISC-V `ATAN` instruction on CS20's normal q-engine.
Checks magnitude and wrapping phase against Cartesian
reference calculations for iterations 4, 8, 10, 12, 14, and 15, then eight
axis/quadrant inputs including signed 16-bit extrema.

The test fails on missing reports, incorrect results, or an iteration
operand that has no effect. Tolerances account for finite CORDIC iterations,
fixed-point rounding, and the uncorrected CORDIC magnitude gain.

Run `make test COMPILE_JOBS=2` in this directory.
