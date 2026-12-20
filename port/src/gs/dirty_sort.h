#ifndef BT4_DIRTY_SORT_H
#define BT4_DIRTY_SORT_H
/* Page indices, not guest state. Called only during single-threaded rearm.
   Keep a bounded scratch buffer off the simulation stack. */
static void dirty_sort(uint32_t *a, uint32_t n, uint32_t pages) {
    static uint32_t work[4096];
    if (n < 64 || n > 4096 || pages > 65536u) {
        qsort(a, n, sizeof(*a), cmp_u32);
        return;
    }
    uint32_t lo[256]={0}, hi[256]={0}, i;
    for (i=0;i<n;i++) {
        ++lo[a[i]&255u];
        ++hi[(a[i]>>8)&255u];
    }
    uint32_t l=0,h=0;
    for (i=0;i<256;i++) {
        uint32_t x=lo[i],y=hi[i];
        lo[i]=l; hi[i]=h; l+=x; h+=y;
    }
    for (i=0;i<n;i++) work[lo[a[i]&255u]++]=a[i];
    for (i=0;i<n;i++) a[hi[(work[i]>>8)&255u]++]=work[i];
}
#endif
