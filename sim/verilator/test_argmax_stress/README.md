Stress test of the datapath argmax (cs31). 12 iterations of random 256-sample searches run while a DMA-in and a DMA-out move two other VMEM buffers.

Randomness, all derived from `TEST_SEED`:
- datapath: random stalls on the K8 half, K9 half and K1 output (`+ARGMAX_STALL_SEED`, Verilator only; `ARGMAX_NO_STALL=1` disables it)
- firmware: random instruction pacing between loads (seed injected with `InjectTestSeed`)
- DMA-in: `cs31in` data with random chunk sizes and gaps, released as the firmware schedules each block
- DMA-out: the snap port is a monitor, so contention comes from the DMA itself

The testbench stops at the final 0xF report, or fails after 4000 simulated us (`MAX_US`).
