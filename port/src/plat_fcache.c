/*
 * The host's open files behind the game's file handles (plat_file.c).
 *
 * A handle the game holds says only which file it is and where its read position is: things that can be saved and
 * restored with the game's state. The operating system's file objects are kept here, outside that state, found by
 * the file's relative path and opened when first needed; a read always says where in the file it reads. So a frame
 * that is run again after a restore (online play rewinds and replays frames) opens and reads the same files and
 * gets the same data, and nothing is opened or closed twice. A few dozen files stay open; the one unused longest
 * is closed when another is needed.
 * (Its variables must NOT be part of the saved state: port/tools/make_state.py leaves this file out.)
 */
#include <stdint.h>
#include <limits.h>
#include "bt4_goku_costumes.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "port_asset_bank.h"
extern void Port_StateTouch(void *p, unsigned long n); /* gs/state.c */

extern const char *Port_FileRoot(void); /* plat_file.c: BT3_DATA or "gamedata" */

enum { SLOTS = 32 };
static struct { char rel[128]; FILE *fp; uint8_t *packed; long size, next; unsigned long used; } sSlot[SLOTS];
static unsigned long sClock;
static volatile int sLock;

/* Opens the host file the game gets for `rel` (its path under the data root) and says which it is: a stage or a
   song added from outside the disc (the stage / song list names the file), else the file under mods/, else the
   original. NULL if there is none; `path` then holds the last place looked at. This is the ONE place that
   decides which file is loaded: the gameplay fingerprint (plat_fprint.c) hashes what this opens. */
static FILE *open_loose(const char *rel, char *path, size_t n) {
    extern int PortStages_Alias(const char *rel, char *out, unsigned n); /* plat_stages.c */
    extern int PortSongs_Alias(const char *rel, char *out, unsigned n);  /* plat_songs.c: the same for a song */
    char target[256];
    FILE *fp = NULL;
    extern int R5_ModernPath(const char *,char *,int);
    extern int Port_NetSession(void); if (!Port_NetSession() && !strcmp(rel,"pzs4us1/03379.bin")) {snprintf(path,n,"gamedata/roster/daima/Scream.bin");return fopen(path,"rb");}
    if(R5_ModernPath(rel,path,(int)n))return fopen(path,"rb");

    if (strncmp(rel, BT4_GOKU_COSTUME_PATH, sizeof(BT4_GOKU_COSTUME_PATH) - 1) == 0 ||
        strncmp(rel, BT4_EXCLUSIVE_MODEL_PATH, sizeof(BT4_EXCLUSIVE_MODEL_PATH) - 1) == 0) {
        Port_GokuCostumePath(rel, path, n);
        return fopen(path, "rb");
    }

    /* a stage added from outside the disc: the game asks for a file id past the disc's own, and the file is
       the one the stage list names (plat_stages.c), under the data folder */
    if (PortStages_Alias(rel, target, (unsigned)sizeof(target)) || PortSongs_Alias(rel, target, (unsigned)sizeof(target))) {
        snprintf(path, n, "%s", target); /* as it is (the stages / songs folder), or in the data */
        fp = fopen(path, "rb");
        if (fp == NULL) {
            snprintf(path, n, "%s/%s", Port_FileRoot(), target);
            fp = fopen(path, "rb");
        }
    }
    if(fp==NULL&&getenv("BT4_PTBR_ROOT")){
        snprintf(path,n,"%s/gamedata/mods/%s",getenv("BT4_PTBR_ROOT"),rel);fp=fopen(path,"rb");
    }
    if (fp == NULL) { /* a file under mods/ wins over the original */
        snprintf(path, n, "%s/mods/%s", Port_FileRoot(), rel);
        fp = fopen(path, "rb");
    }
    if (fp == NULL) {
        snprintf(path, n, "%s/%s", Port_FileRoot(), rel);
        fp = fopen(path, "rb");
    }
    return fp;
}

FILE *Port_FileOpenHost(const char *rel, char *path, size_t n) {
    FILE *fp = open_loose(rel, path, n);
    return fp ? fp : Port_BankFopen(path, "rb");
}

static int slot_of(const char *rel) {
    char path[512];
    int i, old = 0;
    FILE *fp;
    uint8_t *packed = NULL;
    long size = -1;
    static int last;
    if ((sSlot[last].fp || sSlot[last].packed) && strcmp(sSlot[last].rel, rel) == 0) {
        sSlot[last].used = ++sClock;
        return last;
    }

    for (i = 0; i < SLOTS; i++) {
        if ((sSlot[i].fp || sSlot[i].packed) && strcmp(sSlot[i].rel, rel) == 0) {
            sSlot[i].used = ++sClock;
            last = i;
            return i;
        }
    }
    fp = open_loose(rel, path, sizeof(path));
    if (!fp) packed = Port_BankLoad(path, &size);
    if (!fp && !packed) {
        fprintf(stderr, "bt3: file not found: %s\n", path);
        return -1;
    }
    for (i = 0; i < SLOTS; i++) {
        if (!sSlot[i].fp && !sSlot[i].packed) {
            old = i;
            break;
        }
        if (sSlot[i].used < sSlot[old].used) {
            old = i;
        }
    }
    if (sSlot[old].fp != NULL) {
        fclose(sSlot[old].fp);
    }
    snprintf(sSlot[old].rel, sizeof(sSlot[old].rel), "%s", rel);
    free(sSlot[old].packed);
    sSlot[old].fp = fp;
    sSlot[old].packed = packed;
    if (fp) {
        fseek(fp, 0, SEEK_END);
        size = ftell(fp);
    }
    sSlot[old].size = size;
    {
        extern int Port_StageFits(const char *rel, long size); /* plat_stages.c */
        extern int Port_StageBufSize(void);
        if (!Port_StageFits(rel, sSlot[old].size)) {
            fprintf(stderr, "bt3: the stage file %s is %ld bytes; the game has room for %d. It cannot be loaded.\n", path, sSlot[old].size,
                    Port_StageBufSize());
            exit(2);
        }
    }
    sSlot[old].used = ++sClock;
    last = old;
    sSlot[old].next = -1;
    return old;
}

/* A file that a mod which is on answers (plat_mods.c), opened; NULL = not one. These are not kept open and nothing
   about them is remembered: the Mod Manager and Create a Character switch them, write them again
   and delete them while the game runs. */
extern const char *Port_ModRedirect(const char *rel);

static FILE *mod_open(const char *rel) {
    const char *path = Port_ModRedirect(rel);

    return path != NULL ? fopen(path, "rb") : NULL;
}

/* The file's size in bytes, or -1 if there is no such file. */
extern long Bt4DuelRead(int,long,void *,size_t);
static int duelIndex(const char *rel){
    const char *p=rel+sizeof(BT4_EXCLUSIVE_MODEL_PATH)-1;
    if(p[0]<'0'||p[0]>'1'||p[1]<'0'||p[1]>'9'||strcmp(p+2,".bin"))return 6;
    return (10*(p[0]-'0')+p[1]-'0')/2;
}
long Port_FileSize(const char *rel) {
    if(!strncmp(rel,BT4_EXCLUSIVE_MODEL_PATH,sizeof(BT4_EXCLUSIVE_MODEL_PATH)-1))
        return Bt4DuelRead(duelIndex(rel),0,NULL,0);
    long size;
    int i;
    FILE *fp;
    while (__sync_lock_test_and_set(&sLock, 1)) {
    }
    fp = mod_open(rel);
    if (fp != NULL) {
        fseek(fp, 0, SEEK_END);
        size = ftell(fp);
        fclose(fp);
        __sync_lock_release(&sLock);
        return size;
    }
    i = slot_of(rel);
    size = i < 0 ? -1 : sSlot[i].size;
    __sync_lock_release(&sLock);
    return size;
}

/* Reads `bytes` bytes at `offset`; returns how many there were. */
size_t Port_FileReadAt(const char *rel, long offset, void *buf, size_t bytes) {
    if(!strncmp(rel,BT4_EXCLUSIVE_MODEL_PATH,sizeof(BT4_EXCLUSIVE_MODEL_PATH)-1)){
        Port_StateTouch(buf,bytes);
        long n=Bt4DuelRead(duelIndex(rel),offset,buf,bytes);
        return n>0?(size_t)n:0;
    }
    size_t got = 0;
    int i;
    FILE *fp;
    while (__sync_lock_test_and_set(&sLock, 1)) {
    }
    fp = mod_open(rel);
    if (fp != NULL) {
        if (fseek(fp, offset, SEEK_SET) == 0) {
            Port_StateTouch(buf, bytes);
            got = fread(buf, 1, bytes, fp);
        }
        fclose(fp);
        __sync_lock_release(&sLock);
        return got;
    }
    i = slot_of(rel);
    if (i >= 0 && offset >= 0) {
        if (sSlot[i].packed && offset < sSlot[i].size) {
            size_t remaining = (size_t)(sSlot[i].size - offset);
            got = bytes < remaining ? bytes : remaining;
            Port_StateTouch(buf, got);
            memcpy(buf, sSlot[i].packed + offset, got);
        } else if (sSlot[i].fp) {
            /* Only reuse the cursor after a complete read. A rewind, failed seek,
               short read or slot replacement always forces a real seek. */
            fp = sSlot[i].fp;
            int sequential = sSlot[i].next == offset;
            sSlot[i].next = -1;
            if (sequential || fseek(fp, offset, SEEK_SET) == 0) {
                Port_StateTouch(buf, bytes);
                got = fread(buf, 1, bytes, fp);
                if (got == bytes && got <= (size_t)(LONG_MAX - offset) && !ferror(fp))
                    sSlot[i].next = offset + (long)got;
            }
        }
    }
    __sync_lock_release(&sLock);
    return got;
}
