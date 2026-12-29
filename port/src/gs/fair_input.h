#ifndef BT4_FAIR_INPUT_H
#define BT4_FAIR_INPUT_H
#include <stdint.h>
#include <string.h>
/* Validate a whole datagram before it can update timing, checks or input.
   During initial warp peers can be at different positions. Do not reject
   gaps or old retransmits as cheating. Never compare against prediction. */
static int fair_packet(const uint8_t *pkt, int bytes, uint32_t first, uint32_t count,
                       uint32_t have, uint32_t tick, const uint8_t history[RING][PAD]) {
    if (!count || count > REDUNDANT || bytes != (int)(IN_HEAD + count * PAD) ||
        first > UINT32_MAX - count) return 0;
    uint32_t end = first + count;
    if (end > tick && end - tick > RING / 2) return 0;
    if (end <= have || first > have) return 1;
    for (uint32_t i = 0; first+i < have; ++i) {
        if (memcmp(history[(first+i)%RING],pkt+IN_HEAD+i*PAD,PAD)) return 0;
    }
    return 1;
}
#endif
