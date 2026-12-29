#ifndef BT4_NATIVE_BGM_H
#define BT4_NATIVE_BGM_H

/* TEST 20. Keep the selection/online IDs (227..249), append 250, but store the audio in
   archive 1 after its last stock entry. Do not redirect any non-BGM stream. */
#define BT4_UT_FIRST_SLOT 3400
static const unsigned utSizes[] = {
    7992946, 8009254, 8958430, 9214858, 7888870,
    8218342, 8562826, 9980326, 9204202, 9309502,
    8453098, 8786638, 9074422, 8732098, 8964694,
    9207946, 8861878, 9639298, 10074394, 7656886,
    10047430, 8147170, 9258094, 5225014
};
_Static_assert(sizeof(utSizes)/sizeof(utSizes[0]) == PORT_OST_COUNT, "UT bank size mismatch");

static int ut_index(int fid) {
    return fid - (PORT_BGM_FILE(PORT_OST_FIRST) - 1);
}

static int ut_path(int index, char *path, size_t capacity) {
    const char *root = getenv("BT3_DATA");
    if ((unsigned)index >= PORT_OST_COUNT) return 0;
    int len = snprintf(path, capacity, "%s/pzs4us1/%05d.bin",
                       root ? root : "gamedata", BT4_UT_FIRST_SLOT + index);
    if (len <= 0 || (size_t)len >= capacity) return 0;
    const long length = Port_BankSize(path);
    /* Legacy TEST 18/19 has the same IDs. A binary-only update must
       not hide all tracks while the old bank is still installed. */
    return length == (long)utSizes[index] || (index == 5 && length == 8146558L);
}

/* Query just the index. Never put audio files on disk at game startup. */
int Port_OstReady(void) {
    char path[512];
    for (int i = 0; i < PORT_UT_COUNT; ++i)
        if (!ut_path(i, path, sizeof path)) return 0;
    return PORT_UT_COUNT + ut_path(PORT_UT_COUNT, path, sizeof path);
}
#endif
