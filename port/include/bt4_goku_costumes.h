#ifndef PORT_BT4_GOKU_COSTUMES_H
#define PORT_BT4_GOKU_COSTUMES_H

/* A range outside the disc and the port's added stage and song files. */
#define BT4_GOKU_COSTUME_PART_INDEX 131072
#define BT4_GOKU_COSTUME_FILE_FIRST (0x20000 + BT4_GOKU_COSTUME_PART_INDEX)
#define BT4_GOKU_COSTUME_FILE_COUNT 56
#define BT4_GOKU_OUTFIT_COUNT 6
#define BT4_GOKU_COSTUME_PATH "tbo/goku-costumes/"
/* Wardrobe assets can exceed the original 0xE7000-byte model buffers. */
#define BT4_WARDROBE_MODEL_CAPACITY 0x100000

int Port_GokuCostumesReady(void);
void Port_GokuCostumePath(const char *relative, char *path, unsigned capacity);

static inline int Bt4_GokuSharedOutfits(int chara) {
    return (chara >= 3 && chara <= 6) || chara == 64 || chara == 220;
}

static inline int Bt4_GokuOutfitLabelChara(int chara) {
#ifdef BT4_TAG_TEAM_EXPANDED
    extern int Port_RankedActive(void);
    if ((chara == 64 || chara == 220) && !Port_RankedActive() && Port_GokuCostumesReady()) return 3;
#endif
    return chara;
}


#define BT4_GOHAN_SAIYAMAN_SLOT 7
#define BT4_GOHAN_SAIYAMAN_PART_INDEX 150000
#define BT4_GOHAN_SAIYAMAN_FILE_COUNT 10
#define BT4_GOHAN_GREAT_SAIYAMAN 20

int Port_GohanSaiyamanReady(void);

static inline int Bt4Costume_GohanFormAt(int slot) {
    static const int forms[] = {17, 18, 19, 21, 205};
    return slot >= 0 && slot < BT4_GOHAN_SAIYAMAN_FILE_COUNT / 2 ? forms[slot] : -1;
}

static inline int Bt4Costume_GohanFormIndex(int chara) {
    int i;
    for (i = 0; i < BT4_GOHAN_SAIYAMAN_FILE_COUNT / 2; ++i) {
        if (Bt4Costume_GohanFormAt(i) == chara) return i;
    }
    return -1;
}

static inline int Bt4Costume_IsGohanSaiyaman(int chara, int costume) {
    return costume == BT4_GOHAN_SAIYAMAN_SLOT && Bt4Costume_GohanFormIndex(chara) >= 0;
}

#endif
