# Purpose

Runs `ATAN(output, input, 15)` on CS20's normal q-engine, with 180 deterministic random packed complex samples.

Checks the input sequence, report count, magnitude, and wrapping phase
against Cartesian reference calculations. Tolerances account for
fixed-point rounding and the uncorrected CORDIC magnitude gain.

`ringbus_out.hex` contains alternating input/output words.

Run `make test COMPILE_JOBS=2` in this directory.
