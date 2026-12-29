/* Compatibility entry for the existing Worker build. The room kernel is shared
 * with participant-hosted P2P sessions, without a second state machine. */
#include "../shared/tag_kernel.c"

/* Clang can lower overlapping struct copies to memmove on wasm32. */
#include <stdint.h>
void *memmove(void *dst, const void *src, unsigned long n) {
    unsigned char *d = dst;
    const unsigned char *s = src;
    if (d == s || !n) return dst;
    if ((uintptr_t)d < (uintptr_t)s) {
        for (unsigned long i = 0; i < n; ++i) d[i] = s[i];
    } else {
        while (n) { --n; d[n] = s[n]; }
    }
    return dst;
}
