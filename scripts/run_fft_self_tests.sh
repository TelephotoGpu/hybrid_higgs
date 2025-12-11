#!/usr/bin/env bash

set -euo pipefail
trap 'exit 1' ERR

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"

cd "$ROOT_DIR/sim/verilator/test_fft_model_equivalence"
make unit
make numpy_compare

cd "$ROOT_DIR/sim/verilator/test_fft_lib_64"
make regression

cd "$ROOT_DIR/sim/verilator/test_fft_lib_256"
make regression

cd "$ROOT_DIR/sim/verilator/test_fft_lib_512"
make regression

cd "$ROOT_DIR/sim/verilator/test_fft_lib_1024"
make regression

cd "$ROOT_DIR/sim/verilator/test_ifft_lib_64"
make regression

cd "$ROOT_DIR/sim/verilator/test_ifft_lib_256"
make regression

cd "$ROOT_DIR/sim/verilator/test_ifft_lib_512"
make regression

cd "$ROOT_DIR/sim/verilator/test_ifft_lib_1024"
make regression
