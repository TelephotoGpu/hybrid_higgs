
VMEM trace switch: the memory_slice trace counters and the public trace_state
function are now guarded by HIGGS_VMEM_TRACE instead of verilator, so they are
absent from every model that does not define it. scripts/make_include/vmem_trace.mk
(included by the three FFT tests) defines it by default (VMEM_TRACE=1) and
VMEM_TRACE=0 removes it; the tracer env var VMEM_TRACE=0 only disables sampling.
trace_state is 64 bits with 28-bit address fields to match the sampler in
sim/verilator/inc/vmem_access_trace.hpp; the 12-bit row addresses are
zero-extended until the vreg is widened.
