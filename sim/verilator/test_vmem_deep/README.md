# Test
Exercises the deep vector memory: vector registers carry a full row address
(rowBits wide), so vector loads/stores reach every row without paging.
Eth firmware writes scalar patterns into low, deep (>4095) and top-of-memory
rows, does vector load/store row copies, then DMAs out four rows. The testbench
checks every copy landed in the right row with no aliasing.

# FPGA
* Just eth

# Jenkins
* Under Jenkins Test
