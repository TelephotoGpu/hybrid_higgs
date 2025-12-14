#include "ringbus2_pre.h"
#include "ringbus2_post.h"
#include "xvcordic.h"

int main(void) {
    const unsigned int iterations[] = {4, 8, 10, 12, 14, 15};
    const unsigned int inputs[] = {
        0x00007fff, 0x7fff7fff, 0x7fff0000, 0x7fff8000,
        0x00008000, 0x80008000, 0x80000000, 0x80007fff
    };
    unsigned int output;

    for (unsigned int i = 0; i < sizeof(iterations) / sizeof(iterations[0]); i++) {
        ATAN(output, 0x80008000, iterations[i]);
        ring_block_send_eth(output);
    }

    ring_block_send_eth(15);
    for (unsigned int i = 0; i < sizeof(inputs) / sizeof(inputs[0]); i++) {
        ATAN(output, inputs[i], 15);
        ring_block_send_eth(output);
    }
    return 0;
}
