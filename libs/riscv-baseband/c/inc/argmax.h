#ifndef __ARGMAX_H__
#define __ARGMAX_H__

// Find the loudest complex sample (largest re^2+im^2) of a VMEM buffer using
// the datapath argmax. Header-only so only users pay for its VMEM tables.
#include "platform.h"
#include "vmem.h"
#include "xbaseband.h"

#ifndef PLATFORM_HAS_DP_ARGMAX
#error "this platform's datapath has no argmax"
#endif

typedef struct {
    unsigned int max_lo;       // max re^2+im^2, bits 31:0
    unsigned int max_hi;       // sign extension of max bits 35:32
    unsigned int stream_index; // beat*16 + src*8 + lane, see q-engine-programming.md
} xbb_argmax_result;

static VMEM_SECTION unsigned short xbb_argmax_cfg_search[PLATFORM_DP_CFG_SHORTS] =
    DP_CONFIG_INIT_ARGMAX(MAGSQ, OFF, 0, DP_ARGMAX_ENABLE);
static VMEM_SECTION unsigned short xbb_argmax_cfg_flush[PLATFORM_DP_CFG_SHORTS] =
    DP_CONFIG_INIT_ARGMAX(MAGSQ, OFF, 0, DP_ARGMAX_ENABLE | DP_ARGMAX_FLUSH);
static VMEM_SECTION unsigned int xbb_argmax_zero_row[16];
static VMEM_SECTION unsigned int xbb_argmax_scratch_row[16];
static VMEM_SECTION unsigned int xbb_argmax_result_row[16];

// Search nrows rows from K8 (starting at VMEM row k8_row) and nrows rows from
// K9 (starting at k9_row). Samples are 16-bit re (low) / im (high) pairs.
static inline xbb_argmax_result xbb_argmax_rows(unsigned int k8_row, unsigned int k9_row, unsigned int nrows)
{
    unsigned int cfg_search = VMEM_ADDRESS(xbb_argmax_cfg_search);
    unsigned int cfg_flush = VMEM_ADDRESS(xbb_argmax_cfg_flush);
    unsigned int zero = VMEM_ADDRESS(xbb_argmax_zero_row);
    unsigned int scratch = VMEM_ADDRESS(xbb_argmax_scratch_row);
    unsigned int res = VMEM_ADDRESS(xbb_argmax_result_row);

    MVXV_KNOP(V0, cfg_search);
    VNOP_LK14(V0);
    STALL(10);
    STALL(10);
    STALL(10);

    for(unsigned int r = 0; r < nrows; r++)
    {
        MVXV_KNOP(V1, k8_row + r);
        MVXV_KNOP(V2, k9_row + r);
        MVXV_KNOP(V3, scratch);
        VNOP_LK8(V1);
        VNOP_LK9(V2);
        VNOP_SK1(V3);
        STALL(10);
        STALL(10);
    }
    STALL(10);
    STALL(10);
    STALL(10);

    MVXV_KNOP(V0, cfg_flush);
    VNOP_LK14(V0);
    STALL(10);
    STALL(10);
    STALL(10);

    MVXV_KNOP(V1, zero);
    MVXV_KNOP(V2, zero);
    MVXV_KNOP(V3, res);
    VNOP_LK8(V1);
    VNOP_LK9(V2);
    VNOP_SK1(V3);
    STALL(10);
    STALL(10);
    STALL(10);

    xbb_argmax_result out;
    out.max_lo = vector_memory[res * 16 + 0];
    out.max_hi = vector_memory[res * 16 + 1];
    out.stream_index = vector_memory[res * 16 + 2];
    return out;
}

// Sample number (row-major from the buffer start, 16 samples per row) of a
// stream index returned by xbb_argmax_rows(k8, k8 + nrows_per_src, nrows_per_src).
static inline unsigned int xbb_argmax_stream_to_sample(unsigned int stream_index, unsigned int nrows_per_src)
{
    unsigned int pair = stream_index >> 5;
    unsigned int half = (stream_index >> 4) & 1;
    unsigned int src = (stream_index >> 3) & 1;
    unsigned int lane = stream_index & 7;
    return (src * nrows_per_src + pair) * 16 + half * 8 + lane;
}

// Search a contiguous buffer of total_rows rows (even); the first half goes to
// K8, the second half to K9. Returns the sample number of the loudest sample.
static inline unsigned int xbb_argmax_buffer(unsigned int first_row, unsigned int total_rows, xbb_argmax_result *result)
{
    unsigned int half_rows = total_rows >> 1;
    *result = xbb_argmax_rows(first_row, first_row + half_rows, half_rows);
    return xbb_argmax_stream_to_sample(result->stream_index, half_rows);
}

#endif
