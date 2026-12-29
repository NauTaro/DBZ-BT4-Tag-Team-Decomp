#include "common.h"
#ifdef BT4_TAG_TEAM_EXPANDED
#include "battle/bt4_balance.h"
#include "bt4_goku_costumes.h"
#include "bt4_damage.h"
#endif
#include "port_variant.h"
#include "battle/view_a.h"
#include "battle/orbit_cam.h"
#include "sys/common.h"
#include "sys/fade.h"
#include "sys/file.h"
#include "sys/heap.h"

/*
 * ChrView, 0x25D468..0x25DE68: the character model viewer of the menus. It runs the battle's object, stage and
 * scene modules without a battle: one character model at a time on a backdrop (file 0x197), turned with the
 * orbit camera. All callers of the public functions are in the menu overlay. See battle/view_a.h.
 *
 * A new model is loaded by a job (ChrView_StepLoad) into the buffer that is not on screen; the old model is
 * destroyed when the new one has been set up, three frames after its object was created.
 */

extern void *memset(void *dst, s32 c, u32 n);

/* local views of the battle modules used here */
typedef struct ChrViewBattleWork {
    /* 0x0000 */ u8 unk0[0x19F0];
    /* 0x19F0 */ u64 flags; /* 0x100 = paused */
} ChrViewBattleWork;

typedef struct ChrViewStage {
    /* 0x00 */ s32 unk0[2];
    /* 0x08 */ s32 flags;   /* bit 0: not ready */
} ChrViewStage;

/* gCommonRes->unk20: the viewer keeps its backdrop file there */
typedef struct ChrViewCommon {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ void *stage;
} ChrViewCommon;

extern ChrViewBattleWork *Battle_GetWork(void);
extern void BtlRes_LoadSingle(s32 fromHeap, void *slot, s32 model);
extern s32 BtlObj_Create(s32 type, void *res, s32 active);
extern u8 *BtlObj_Get(s32 id);
extern s32 BtlObj_Destroy(s32 id);
extern void BtlObjAnim_PlayModel(u8 *obj, s32 anim, s32 mode);
extern void BtlObj_SetPartVisible(u8 *obj, u32 part, s32 on);
extern void BtlObj_Init(s32 prealloc);
extern void BtlObj_Term(void);
extern void BtlObj_SetUnk44FC4(f32 value);
extern void BtlObj_UpdateAll(void);
extern void BtlObj_UpdateVisibility(s32 view);
extern void BtlObj_FinishVisibility(s32 split);
extern void BtlStage_Update(void);
extern void BtlStage_Term(void);
extern void BtlScene_Init(s32 layerMask);
extern void BtlScene_Term(void);
extern void BtlScene_Update(void);
extern void BtlScene_Draw(s32 first);
extern void StgAmb_Init(void);
extern void StgAmb_Term(void);
extern void StgModel_InitStage(void);
extern void StgFx_Init(void);
extern void StgFx_Term(void);
extern void StgFx_DrawPreNoCheck(void);
extern void Gfx_MarkPass(s32 pass);
extern void Gfx_AddDefaultEnv(void);
extern void Ot_Init(void);
extern void Ot_Term(void);
extern s32 Ot_Draw(void);
extern void Dma_ResetBuffers(void);
extern void Adx_StopAll(void);
extern void Load_RunBlocking(void);
extern void Dbg_ProfMark(void *prof);
extern void Dbg_ProfColor(void *prof, u32 color);
extern void StgModel_Cull(void *view);
extern void StgModel_Draw(void *view);
extern void BtlObjDraw_Draw(void);

extern u8 gBattleProf[];
extern ChrViewStage *gBtlStage;

/* sys/file.h declares two parameters; the call passes a third (0), which File_Request ignores */
extern void *File_Request3(s32 id, void *buf, s32 unused) __asm__("File_Request");

/* Defined here: this object's .sdata (0x2FF108). */
ChrView *gChrView = NULL;
#ifdef PORT
/* BT4's encyclopedia poses live outside the model's battle animation bank.
 * Keep one allocation per model slot: a replacement is prepared while the old
 * object can still be drawn, and cancelling a load must release only its slot. */
static void *sBt4ViewerMotion[CHRVIEW_SLOT_COUNT];
static s32 sViewerBufferSize[CHRVIEW_SLOT_COUNT];
extern unsigned Port_GameBigAlloc(int);
int gArenaViewer,gArenaStale,gArenaPublished;
extern void *Port_ArenaPose(int);
int gArenaStage = -1;

#endif

#define BTL_OBJ_FLAGS(obj) (*(u32 *)((obj) + 0xA40))

static s32 Bt4_Costumes(s32 chara) {
    ChrViewInfo *info = ChrView_GetCharaInfo(chara);
    return info != NULL ? *(u16 *)((u8 *)info + 0x28) : 0;
}
s32 Bt4_CostumeCount(s32 chara) { return Bt4_Costumes(chara); }
s32 Bt4_RosterReady(void) {
    return gCommonRes != NULL && gCommonRes->data[2] != NULL;
}
s32 Bt4_DiosTubeValidOutfit(s32 chara,s32 costume) {
    return chara>=0 && chara<250 && costume>=0 && costume<Bt4_Costumes(chara) &&
           !(chara>=161 && chara<=164);
}
s32 Bt4_ModelFile(s32 chara, s32 costume, s32 damaged) {
    s32 i, file = 0x1612;
#ifdef PORT
    int base=Bt4_DamageBase(chara,costume);
    if(base>=0){costume=base;damaged=1;}else if(costume<0)costume=0;
    const unsigned grant = Bt4Costume_Grant(chara,costume);
    if (grant && (Bt4Costume_Allowed(0,chara,costume) || Bt4Costume_Allowed(1,chara,costume))) {
        if (grant == BT4_COSTUME_GRANT_VIDEL) return 0x20000 + BT4_VIDEL_EXCLUSIVE_PART_INDEX + (damaged != 0);
        s32 form = Bt4Costume_GohanFormIndex(chara);
        if (form >= 0) {
            return 0x20000 + BT4_GOHAN_SAIYAMAN_PART_INDEX + form * 2 + (damaged != 0);
        }
    }
    if (grant || (costume == BT4_GOHAN_SAIYAMAN_SLOT && chara == BT4_GOHAN_GREAT_SAIYAMAN)) costume = 0;
#endif
#ifdef BT4_TAG_TEAM_EXPANDED
    /* Super Saiyan 1–3 already have all six outfits on disc, including their
     * damaged textures, facial tracks and transformation lighting. */
    if ((chara == BT4_GOKU_INSTINCT_SIGN || chara == BT4_GOKU_MASTERED_INSTINCT) &&
        costume >= 0 && costume < BT4_GOKU_OUTFIT_COUNT &&
        Bt4_ExtraFormsAllowed() && Port_GokuCostumesReady()) {
        return BT4_GOKU_COSTUME_FILE_FIRST + costume * 4 +
               (chara == BT4_GOKU_MASTERED_INSTINCT ? 2 : 0) + (damaged != 0);
    }
#endif
    for (i = 0; i < chara; i++) file += 2 * Bt4_Costumes(i);
    return file + costume + (damaged ? Bt4_Costumes(chara) : 0);
}

s32 Bt4_CharaFromModelFile(s32 id) {
    s32 c, base = 0x1612;
#ifdef PORT
    if (id >= 0x20000 + BT4_VIDEL_EXCLUSIVE_PART_INDEX && id <= 0x20000 + BT4_VIDEL_EXCLUSIVE_PART_INDEX + 1)
        return BT4_VIDEL;
    if (id >= 0x20000 + BT4_GOHAN_SAIYAMAN_PART_INDEX &&
        id < 0x20000 + BT4_GOHAN_SAIYAMAN_PART_INDEX + BT4_GOHAN_SAIYAMAN_FILE_COUNT) {
        return Bt4Costume_GohanFormAt((id - 0x20000 - BT4_GOHAN_SAIYAMAN_PART_INDEX) / 2);
    }
#endif
#ifdef BT4_TAG_TEAM_EXPANDED
    if (id >= BT4_GOKU_COSTUME_FILE_FIRST && id < BT4_GOKU_COSTUME_FILE_FIRST + BT4_GOKU_COSTUME_FILE_COUNT) {
        static const s32 forms[] = {BT4_GOKU_END, BT4_GOKU_INSTINCT_SIGN, BT4_GOKU_MASTERED_INSTINCT};
        s32 outfit = (id - BT4_GOKU_COSTUME_FILE_FIRST) / 4;
        s32 source = outfit < 6 ? 0 : outfit < 10 ? 1 : 2;
        s32 target = ((id - BT4_GOKU_COSTUME_FILE_FIRST) / 2) % 2;
        return forms[target + (target >= source)];
    }
#endif
    for (c = 0; c < 250; c++) {
        s32 end = base + 2 * Bt4_Costumes(c);
        if (id >= base && id < end) return c;
        base = end;
    }
    return -1;
}
/* File id of a character's model: costume n, or its damaged version. */
s32 ChrView_GetModelFile(s32 chara, s32 costume, s32 damaged) {
#ifdef PORT
    if (costume >= 8) {
        extern s32 Port_SkinFile(s32, s32, s32, s32);
        return Port_SkinFile(chara, costume, 0, damaged != 0);
    }
    if (gPortVariant != 0) {
        /* Authored previews use the native archive layout. Special UI Goku
           costumes outside that archive bypass the mod file redirect. */
        extern s32 Port_ModPreviewIsWarrior(void);
        if (Port_ModPreviewIsWarrior() && (u32)chara < 250 && costume == 0) {
            s32 file = 0x1612;
            for (s32 i = 0; i < chara; ++i) file += 2 * Bt4_Costumes(i);
            return file + (damaged ? Bt4_Costumes(chara) : 0);
        }
        return Bt4_ModelFile(chara, costume, damaged != 0);
    }
#endif
    if (damaged != 0) {
        return chara * 10 + costume + (CHRVIEW_FILE_FIRST + 4);
    }
    return chara * 10 + costume + CHRVIEW_FILE_FIRST;
}

/* The character's entry in the table of common file 4, NULL for an id that is not a character. */
ChrViewInfo *ChrView_GetCharaInfo(u32 chara) {
    ChrViewInfo *table = PACK_AT(gCommonRes->data[2], 1);
    if (chara >= CHRVIEW_CHARA_COUNT) {
        return NULL;
    }
    return &table[chara];
}

/* Takes a model buffer off the free list. */
ChrViewSlot *ChrView_AllocSlot(void) {
    ChrViewSlot *slot = (ChrViewSlot *)SList_PopFront(&gChrView->free);

    if (slot == NULL) {
        return NULL;
    }
    return slot;
}

/* Puts a model buffer back on the free list. */
s32 ChrView_FreeSlot(ChrViewSlot *slot) {
    if (slot != NULL) {
#ifdef PORT
        s32 index = slot - gChrView->slot;
        if (index >= 0 && index < CHRVIEW_SLOT_COUNT && sBt4ViewerMotion[index] != NULL) {
            Heap_Free(sBt4ViewerMotion[index]);
            sBt4ViewerMotion[index] = NULL;
        }
#endif
        SList_PushFront(&gChrView->free, &slot->node);
        return 1;
    }
    return 0;
}

/* The viewer, which starts with its load job. */
ChrView *ChrView_Get(void) {
    return gChrView;
}

/* The model on screen. */
ChrViewSlot *ChrView_GetCur(void) {
    return gChrView->cur;
}

#ifdef PORT
void ChrView_AngleProbe(f32 yaw) {
    OrbitCam_SetAngles(0.0f, yaw, 0.0f);
}

void ChrView_MouthProbe(s32 shape) {
    extern void BtlObj_SetSubState(u8 *obj, s32 mode, s32 arg);
    extern s32 BtlObj_GetSubState(u8 *obj);
    ChrViewSlot *slot = ChrView_GetCur();
    if (slot != NULL) {
        u8 *obj = BtlObj_Get(slot->obj);
        BtlObj_SetSubState(obj, 4 + shape, 0);
        printf("mouth probe: shape index %d\n", BtlObj_GetSubState(obj));
    }
}
#endif

void ChrView_SetCur(ChrViewSlot *slot) {
    gChrView->cur = slot;
}

/* 1 while a model is being loaded. */
s32 ChrView_IsLoading(void) {
    return gChrView->loading;
}

void ChrView_SetLoading(s32 loading) {
    gChrView->loading = loading;
}

/* Points the orbit camera at a character: target height and distance come from the character table. */
void ChrView_SetupCamera(s32 chara) {
    ChrViewInfo *info = ChrView_GetCharaInfo(chara);

    if (info != NULL) {
        f32 targetY = info->targetY;
        f32 dist = info->dist;
#ifdef PORT
        if (getenv("BT4_RENDER_TEST") && getenv("BT4_CHARREF_NECK_TEST")) {
            targetY -= 5.0f;
            dist *= 0.46f;
        }
#endif
        OrbitCam_Reset();
        OrbitCam_SetFloorClamp(1);
        OrbitCam_SetTarget(0.0f, targetY, 0.0f);
#ifdef PORT
        if (getenv("BT4_RENDER_TEST") && getenv("BT4_CHARREF_VIEW_BACK")) {
            OrbitCam_SetAngles(0.0f, 0.0f, 0.0f);
        } else if (getenv("BT4_RENDER_TEST") && getenv("BT4_CHARREF_MOUTH_TEST")) {
            OrbitCam_SetTarget(0.0f, info->targetY + 0.48f, 0.0f);
            OrbitCam_SetAngles(0.0f, 3.14159265f, 0.0f);
        } else if (getenv("BT4_RENDER_TEST") && getenv("BT4_CHARREF_VIEW_SIDE")) {
            OrbitCam_SetAngles(0.0f, 2.09439510f, 0.0f);
        } else
#endif
            OrbitCam_SetAngles(0.0f, 3.14159265f, 0.0f);
        OrbitCam_SetDist(dist);
        if (gChrView->zoom != 0) {
            OrbitCam_SetDistRange(PORT_V(3.0f, *(f32 *)((u8 *)info + 0x38)), 100.0f);
        } else {
            OrbitCam_SetDistRange(dist, dist);
        }
        OrbitCam_SetPitchLimit(0.78539816f);
    }
}

/* Load job: waits, reads the model into a free buffer, creates its object, and after three frames swaps it in. */
s32 ChrView_StepLoad(ChrViewJob *job) {
    s32 file;
    ChrViewSlot *old;

    switch (job->state) {
    case 0:
        ChrView_SetLoading(1);
        if (job->count++ >= gChrView->delay) {
            job->state++;
        }
        if (gChrView->delay != 0) {
            break;
        }
        /* fall through */
    case 1:
        file = ChrView_GetModelFile(job->chara, job->costume, job->damaged);
        job->slot = ChrView_AllocSlot();
        if (job->slot == NULL) {
#ifdef PORT
            if(gArenaViewer)ChrView_SetLoading(0);
#endif
            return 1;
        }
#ifdef PORT
        if (file > 0) {
            s32 index = job->slot - gChrView->slot;
            s32 size = File_GetSize(file);

            if (size > sViewerBufferSize[index]) {
                void *buffer = gArenaViewer ? (void *)Port_GameBigAlloc(size) : Heap_Alloc(size, 0x40, 0, HEAP_ANY);

                if (buffer == NULL) {
                    ChrView_FreeSlot(job->slot);
                    job->slot = NULL;
                    ChrView_SetLoading(0);
                    return 1;
                }
                Heap_Free(job->slot->file[0].buf);
                job->slot->file[0].buf = buffer;
                sViewerBufferSize[index] = size;
            }
        }
#endif
        BtlRes_LoadSingle(0, &job->slot->file, file);
        job->state++;
        break;
    case 2:
        if (File_UpdateRequests() == 0) {
            return 0;
        }
#ifdef PORT
        if(gArenaViewer && gArenaStale){
            ChrView_FreeSlot(job->slot);job->slot=NULL;ChrView_SetLoading(0);return 1;
        }
#endif
        job->slot->obj = BtlObj_Create(3, &job->slot->file, 1);
#ifdef PORT
        if (job->slot->obj < 0) {
            ChrView_FreeSlot(job->slot);
            job->slot = NULL;
            ChrView_SetLoading(0);
            return 1;
        }
#endif
        job->obj = BtlObj_Get(job->slot->obj);
#ifdef PORT
        if (gArenaViewer && gArenaStage >= 0) {
            /* Type 3 normally projects on a flat plane. Use the stage triangle pool. */
            extern void ObjShadow_Alloc(void *);
            BTL_OBJ_FLAGS(job->obj) = (BTL_OBJ_FLAGS(job->obj) & ~0x20000000u) | 0x10000000u;
            ObjShadow_Alloc(job->obj);
            if (!*(void **)(job->obj + 0x1668)) BTL_OBJ_FLAGS(job->obj) &= ~0x10000000u;
        }
        extern s32 Port_ModPreviewIsWarrior(void);
        extern s32 PortWarrior_IsBound(const void *obj);
        if (gPortVariant != 0 && (*(void **)(job->obj + 0x754) == NULL ||
            (!Port_ModPreviewIsWarrior() && !PortWarrior_IsBound(job->obj)))) {
            s32 index = job->slot - gChrView->slot;
            /* BT4 ELF 0x26BF0C: pose file 0xF3C + character, installed before
             * playing animation 7. File_LoadSync allocates the complete file;
             * its third parameter is unused, not a destination capacity. */
            sBt4ViewerMotion[index] = gArenaViewer ? Port_ArenaPose(job->chara) : File_LoadSync(0xF3C + job->chara, NULL, 0);
            if(gArenaViewer && !sBt4ViewerMotion[index]){
                BtlObj_Destroy(job->slot->obj);
                ChrView_FreeSlot(job->slot);
                job->slot=NULL;
                ChrView_SetLoading(0);
                return 1;
            }
            *(void **)(job->obj + 0x754) = sBt4ViewerMotion[index];
        }
#endif
        BtlObjAnim_PlayModel(job->obj, gChrView->anim, 2);
        BTL_OBJ_FLAGS(job->obj) &= ~0x02000000;
        BtlObj_SetPartVisible(job->obj, 0, 0);
        job->count = 0;
        job->state++;
        /* fall through */
    case 3:
#ifdef PORT
        if(gArenaViewer && gArenaStale){
            BtlObj_Destroy(job->slot->obj);ChrView_FreeSlot(job->slot);
            job->slot=NULL;ChrView_SetLoading(0);return 1;
        }
        if (job->count++ >= (gArenaViewer ? 1 : 3)) {
            if(gArenaViewer)gArenaPublished=1;
#else
        if (job->count++ >= 3) {
#endif
            ChrView_SetupCamera(job->chara);
            BtlObj_SetPartVisible(job->obj, 0, 1);
#ifdef PORT
            if (gPortVariant != 0) {
                s32 part;
                /* BT4's third Show argument includes visible costume parts. */
                for (part = 4; part >= 1; --part) {
                    if ((job->damaged >> part) & 1) BtlObj_SetPartVisible(job->obj, part, 1);
                }
            }
#endif
            old = ChrView_GetCur();
            if (old != NULL) {
                BtlObj_Destroy(old->obj);
                ChrView_FreeSlot(old);
            }
            ChrView_SetCur(job->slot);
            gChrView->stageOn = 1;
            gChrView->visible = 1;
            StgAmb_Init();
            ChrView_SetLoading(0);
            return 1;
        }
        break;
    default:
        return 1;
    }
    return 0;
}

/* Job run once by ChrView_Init: reads the backdrop file. */
s32 ChrView_StepLoadStage(ChrViewJob *job) {
    ChrViewCommon *res = (ChrViewCommon *)gCommonRes->unk20;

    switch (job->state) {
    case 0:
#ifdef PORT
        if(gArenaViewer) {
            /* Same full-detail stage bank as battle_work.h, never the preview image. */
            s32 id = gArenaStage >= 0 ? 0x5F3 + gArenaStage : CHRVIEW_FILE_STAGE;
            s32 size = File_GetSize(id);
            extern unsigned Port_GamePreviewAlloc(int);
            void *dst = (void *)Port_GamePreviewAlloc(size);
            if (!dst) {
                gArenaStage = -1;
                id = CHRVIEW_FILE_STAGE;
                /* Ordinary viewer backdrop. Keep the request externally owned even on cancel. */
                dst = Heap_Alloc(File_GetSize(id),0x40,0,HEAP_ANY);
            }
            res->stage = File_Request3(id,dst,0);
        } else
#endif
        res->stage = File_Request3(CHRVIEW_FILE_STAGE, NULL, 0);
        job->state++;
        break;
    case 1:
        return File_UpdateRequests() != 0;
    default:
        return 1;
    }
    return 0;
}

/* Stops a load in progress: frees its buffer (and its object, if it was created) and empties the job queue. */
s32 ChrView_CancelLoad(void) {
    if (ChrView_IsLoading() == 1) {
        if (gChrView->job.slot != NULL) {
            if (gChrView->job.state >= 3) {
                BtlObj_Destroy(gChrView->job.slot->obj);
            }
            ChrView_FreeSlot(gChrView->job.slot);
        }
        File_CancelRequests();
        Job_Clear();
        ChrView_SetLoading(0);
        return 1;
    }
    return 0;
}

/* Takes the model off the screen. Returns 1 if there was one. */
s32 ChrView_Hide(void) {
    ChrViewSlot *slot = ChrView_GetCur();

    gChrView->stageOn = 0;
    StgAmb_Term();
    gChrView->visible = 0;
    if (ChrView_IsLoading() == 1) {
        ChrView_CancelLoad();
    }
    if (slot != NULL) {
        BtlObj_Destroy(slot->obj);
        ChrView_FreeSlot(slot);
        ChrView_SetCur(NULL);
        return 1;
    }
    return 0;
}

/* Starts loading a character model; it replaces the one on screen when it is ready. */
s32 ChrView_Show(s32 chara, s32 costume, s32 damaged) {
    ChrViewJob *job;

    if (ChrView_IsLoading() == 1) {
        ChrView_CancelLoad();
    }
    job = &ChrView_Get()->job;
    memset(job, 0, sizeof(ChrViewJob));
    job->step = ChrView_StepLoad;
    job->chara = chara;
    job->costume = costume;
    job->damaged = damaged;
    Job_Push((Job *)job);
    return 1;
}

/* One frame of the viewer: camera from pad 0, objects, then the stage, the model and the scene are drawn. */
void ChrView_Update(void) {
    View *view;

    OrbitCam_Update(1);
    Dbg_ProfMark(gBattleProf);
    if (gChrView->stageOn != 0) {
        gBtlStage->flags &= ~1;
    } else {
        gBtlStage->flags |= 1;
    }
    BtlObj_UpdateAll();
    Dbg_ProfColor(gBattleProf, 0x80FFFFFF);
    if (ChrView_IsVisible()) {
        BtlObj_UpdateVisibility(0);
        BtlObj_FinishVisibility(0);
        BtlStage_Update();
        BtlScene_Update();
        view = gBtlCamView;
        Dbg_ProfMark(gBattleProf);
        Gfx_MarkPass(1);
        StgModel_Cull(view);
        StgModel_Draw(view);
        Dbg_ProfColor(gBattleProf, 0x80FF4040);
        Dbg_ProfMark(gBattleProf);
        Gfx_MarkPass(3);
        StgFx_DrawPreNoCheck();
        Dbg_ProfColor(gBattleProf, 0x80FFFFFF);
        Dbg_ProfMark(gBattleProf);
        Gfx_MarkPass(2);
        BtlObjDraw_Draw();
        Dbg_ProfColor(gBattleProf, 0x8040FF40);
        Gfx_MarkPass(0);
        Dbg_ProfMark(gBattleProf);
        Gfx_MarkPass(4);
        Gfx_AddDefaultEnv();
        BtlScene_Draw(1);
        Ot_Draw();
        Dbg_ProfColor(gBattleProf, 0x804040FF);
        Dbg_ProfMark(gBattleProf);
        Gfx_MarkPass(0);
        Dbg_ProfColor(gBattleProf, 0x804040FF);
    }
}

/* Non-zero once a model is on screen. */
s32 ChrView_IsVisible(void) {
    return gChrView->visible;
}

/* Starts the viewer: two model buffers, the battle object, stage and scene modules, the backdrop, a fade in. */
void ChrView_Init(void) {
    s32 i;
    ChrViewJob *job;
    s32 modelCapacity = CHRVIEW_MODEL_SIZE;
#ifdef BT4_TAG_TEAM_EXPANDED
    if (gPortVariant != 0) modelCapacity = BT4_WARDROBE_MODEL_CAPACITY;
#endif

    Battle_GetWork()->flags &= ~0x100;
    gChrView = Heap_Alloc(sizeof(ChrView), 0x20, 0, HEAP_ANY);
    memset(gChrView, 0, sizeof(ChrView));
#ifdef PORT
    memset(sBt4ViewerMotion, 0, sizeof(sBt4ViewerMotion));
#endif
    gChrView->anim = 7;
    for (i = 0; i < CHRVIEW_SLOT_COUNT; i++) {
        gChrView->slot[i].file[0].buf = Heap_Alloc(modelCapacity, 0x40, 0, HEAP_ANY);
#ifdef PORT
        sViewerBufferSize[i] = modelCapacity;
#endif
        gChrView->slot[i].file[0].size = 0;
        gChrView->slot[i].file[0].id = -1;
        if(gChrView->slot[i].file[0].buf)
            *(s32 *)gChrView->slot[i].file[0].buf = 0;
        else continue;
        SList_PushFront(&gChrView->free, &gChrView->slot[i].node);
    }
    BtlObj_Init(0);
    BtlObj_SetUnk44FC4(1.0f);
    OrbitCam_Init();
    Job_Clear();
    job = &ChrView_Get()->job;
    memset(job, 0, sizeof(ChrViewJob));
    job->step = ChrView_StepLoadStage;
    Job_Push((Job *)job);
    Load_RunBlocking();
    StgModel_InitStage();
    StgAmb_Term();
    StgFx_Init();
    Ot_Init();
    BtlScene_Init(8);
    Fade_Start(0, 1, 1.0f);
}

#ifdef PORT
static s32 sChrViewPortReady;
void ChrView_PortInitAsync(void) {
    s32 i;

    sChrViewPortReady = 0;
    ChrViewJob *job;

    Battle_GetWork()->flags &= ~0x100;
    gChrView = Heap_Alloc(sizeof(ChrView), 0x20, 0, HEAP_ANY);
    memset(gChrView, 0, sizeof(ChrView));
    gChrView->anim = 7;
    for (i = 0; i < CHRVIEW_SLOT_COUNT; i++) {
        gChrView->slot[i].file[0].buf = gArenaViewer ? (void *)Port_GameBigAlloc(CHRVIEW_MODEL_SIZE) : Heap_Alloc(CHRVIEW_MODEL_SIZE, 0x40, 0, HEAP_ANY);
        sViewerBufferSize[i] = CHRVIEW_MODEL_SIZE;
        gChrView->slot[i].file[0].size = 0;
        gChrView->slot[i].file[0].id = -1;
        *(s32 *)gChrView->slot[i].file[0].buf = 0;
        SList_PushFront(&gChrView->free, &gChrView->slot[i].node);
    }
    BtlObj_Init(0);
    BtlObj_SetUnk44FC4(1.0f);
    OrbitCam_Init();
    Job_Clear();
    job = &ChrView_Get()->job;
    memset(job, 0, sizeof(ChrViewJob));
    job->step = ChrView_StepLoadStage;
    Job_Push((Job *)job);
}

/* 1 once the backdrop is in and the viewer is set up (it then does the rest of what ChrView_Init does after its
   load); 0 while it is still being read. */
s32 ChrView_PortInitDone(void) {
    if (gChrView == NULL) {
        return 0;
    }
    if (sChrViewPortReady) {
        return 1;
    }
    if (Job_Run()) {
        return 0;
    }
    {
        StgModel_InitStage();
        StgAmb_Term();
        if(!gArenaViewer) StgFx_Init();
        Ot_Init();
        BtlScene_Init(8);
        sChrViewPortReady = 1;
    }
    return 1;
}
s32 ChrView_PortStageReady(void) { return gChrView && sChrViewPortReady; }
void ChrView_PortTermKeepMusic(void) { ChrView_Term(); }
#endif

/* Ends the viewer and frees everything ChrView_Init set up, the backdrop file included. */
void ChrView_Term(void) {
    s32 i;
#ifdef PORT
    s32 hasScene = !gArenaViewer || sChrViewPortReady;
    if (!gChrView) return;
    File_CancelRequests();
    Job_Clear();
#endif

    for (i = 0; i < CHRVIEW_SLOT_COUNT; i++) {
        Heap_Free(gChrView->slot[i].file[0].buf);
    }
    Heap_Free(gChrView);
#ifdef PORT
    gChrView = NULL;
    sChrViewPortReady = 0;
#else
    File_CancelRequests();
    Job_Clear();
#endif
    BtlObj_Term();
#ifdef PORT
    for (i = 0; i < CHRVIEW_SLOT_COUNT; i++) {
        if (sBt4ViewerMotion[i] != NULL) Heap_Free(sBt4ViewerMotion[i]);
        sBt4ViewerMotion[i] = NULL;
    }
#endif
    OrbitCam_Term();
#ifdef PORT
    /* A cancelled stage request never constructed these subsystems. */
    if (hasScene)
#endif
    {
#ifdef PORT
        if(!gArenaViewer)
#endif
        StgFx_Term();
        BtlStage_Term();
        BtlScene_Term();
        Ot_Term();
    }
    Dma_ResetBuffers();
#ifdef PORT
    extern int gArenaChangingStage;
    if(!gArenaChangingStage)
#endif
    Adx_StopAll();
    Heap_Free(((ChrViewCommon *)gCommonRes->unk20)->stage);
#ifdef PORT
    ((ChrViewCommon *)gCommonRes->unk20)->stage = NULL;
#endif
    Fade_ResetAll();
}
