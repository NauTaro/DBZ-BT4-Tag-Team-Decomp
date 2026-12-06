/* Per-fighter simulation state. Native forced actions still own interruptions. */
#include "battle/bt4_combat_development.h"
#include "battle/tag_team_fusion.h"

enum { ASSAULT_IDLE, ASSAULT_PREPARE, ASSAULT_STRIKE, ASSAULT_RECOVER };
typedef struct BtlAssault {
    s32 phase, age, target, side, attack, recovery, guardReady, resolved, direction;
} BtlAssault;

static BtlAssault sAssault[10];

void BtlAssault_Reset(void) {
    memset(sAssault, 0, sizeof(sAssault));
}

s32 BtlAssault_ModelHidden(s32 actor) {
    return actor >= 0 && actor < 10 && sAssault[actor].phase == ASSAULT_PREPARE;
}

u32 BtlAssault_Hash(u32 hash) {
    for (s32 i = 0; i < TagBattle_Count() && i < 10; ++i) {
        const BtlAssault *a = &sAssault[i];
        const s32 state[] = { a->phase, a->age, a->target,
                              a->side, a->attack, a->recovery, a->guardReady, a->resolved, a->direction };
        for (u32 j = 0; j < sizeof(state) / sizeof(state[0]); ++j)
            hash = (hash ^ (u32)state[j]) * 16777619u;
    }
    return hash;
}

/* Defence is sampled from the already synchronized native battle input.
   The saved press belongs to the target of this one visible attack. */
static void BtlAssault_SampleDefense(BtlActChr *chr) {
    extern s32 BtlInput_IsPressed(BtlActChr *,u32),BattleSide_GetControl(s32),BtlAiMgr_GetLevel(s32);
    extern u32 Rand_Range(u32);
    const s32 begin=BT4_ASSAULT_VANISH_FRAMES+BT4_ASSAULT_PREPARE_FRAMES-BT4_ASSAULT_GUARD_FRAMES;
    const s32 end=BT4_ASSAULT_VANISH_FRAMES+BT4_ASSAULT_PREPARE_FRAMES;
    if(!BtlChar_IsFree(chr))return;
    const s32 controller = TagFusion_Controller(chr->player);
    const s32 level = BattleSide_GetControl(controller) == 2 ? BtlAiMgr_GetLevel(controller) : 0;
    for(s32 i=0;i<TagBattle_Count()&&i<10;++i){
        BtlAssault *a=&sAssault[i];
        if((a->phase!=ASSAULT_PREPARE&&a->phase!=ASSAULT_STRIKE)||
           a->target!=chr->player||a->guardReady||
           a->age<begin||a->age>=end)continue;
        if(BtlInput_IsPressed(chr,1)||
           (level>0&&a->age==begin+2&&Rand_Range(100)<(u32)(level+5)))
            a->guardReady=1;
    }
}

/* Keep the original target through the strike and record the first defence
   outcome. Later collision passes cannot renew the recovery timer. */
enum {
    ASSAULT_CONTACT_FRAME = BT4_ASSAULT_VANISH_FRAMES + BT4_ASSAULT_PREPARE_FRAMES,
    ASSAULT_END_FRAME = ASSAULT_CONTACT_FRAME + BT4_ASSAULT_ACTIVE_FRAMES,
};

s32 BtlAssault_TestRecovery(s32 actor) {
    return sAssault[actor].resolved ? sAssault[actor].recovery : -1;
}

s32 BtlAssault_AllowsTarget(s32 actor,s32 target,s32 action) {
    if(actor<0||actor>=10)return 1;
    const BtlAssault *a=&sAssault[actor];
    return a->phase!=ASSAULT_STRIKE||a->attack!=action||(!a->resolved&&a->target==target&&
        a->age >= ASSAULT_CONTACT_FRAME && a->age < ASSAULT_END_FRAME);
}

void BtlAssault_OnMiss(s32 actor,s32 action) {
    if(actor<0||actor>=10)return;
    BtlAssault *a=&sAssault[actor];
    if(a->phase==ASSAULT_STRIKE&&a->attack==action&&!a->resolved){
        a->resolved=1;
        a->recovery=BT4_ASSAULT_MISS_RECOVERY;
    }
}

s32 BtlAssault_Guard(s32 actor,s32 target,s32 action) {
    if(actor<0||actor>=10)return -1;
    BtlAssault *a=&sAssault[actor];
    if(a->phase!=ASSAULT_STRIKE||a->target!=target||a->attack!=action)return -1;
    if(!a->guardReady)return 0;
    a->resolved=1;
    a->recovery=BT4_ASSAULT_BLOCK_RECOVERY;
    extern void BtlAssault_AuditGuard(s32,s32);
    BtlAssault_AuditGuard(actor,target);
    return 1;
}

s32 BtlAssault_CloseHit(s32 actor, s32 target, s32 action) {
    if (actor < 0 || actor >= 10) return 0;
    const BtlAssault *a = &sAssault[actor];
    return a->phase == ASSAULT_STRIKE && a->target == target &&
           a->attack == 0x60 && action == a->attack;
}

void BtlAssault_ApplyDirection(s32 actor, f32 *yaw, f32 *pitch) {
    const s32 direction = sAssault[actor].direction;
    *yaw = BtlUtil_WrapAngle(*yaw +
        (direction == 2 ? -1.57079633f : direction == 3 ? 1.57079633f : 0.0f));
    *pitch = direction == 4 ? 1.04719755f : direction == 5 ? -1.04719755f : 0.0f;
}

static s32 BtlAssault_FindPlacement(BtlActChr *chr, s32 target, s32 side, Vec4 *point) {
    extern f32 BtlStage_GetInnerRadius(void), BtlCharApi_GetRadius(s32);
    extern s32 StgCol_TraceSegment(void *);
    const BtlActPose *own = BtlChar_GetPos(chr);
    BtlActChr *opp = BtlChar_Get(target);
    const BtlActPose *other = BtlChar_GetPos(opp);
    const f32 radius = BtlCharApi_GetRadius(chr->objId);
    const f32 clearance = radius + BtlCharApi_GetRadius(opp->objId);
    const f32 edge = BtlStage_GetInnerRadius() - radius;
    const f32 angles[] = { 0.87f, 0.75f, 1.00f, 0.62f, 1.13f };
    if (edge <= 0.0f)
        return 0;
    for (u32 i = 0; i < sizeof(angles) / sizeof(angles[0]); ++i) {
        const f32 yaw = other->facing + side * angles[i];
        const f32 x = Mathf_Sin(yaw), z = Mathf_Cos(yaw);
        const f32 distance = clearance + 4.0f;
        Vec4 candidate = other->pos;
        candidate.x += x * distance;
        candidate.z += z * distance;
        if (candidate.x*candidate.x + candidate.z*candidate.z > edge*edge) continue;
        s32 clear = 1;
        for(s32 fighter=0;fighter<TagBattle_Count()&&clear;++fighter){
            if(fighter==chr->player||fighter==target||TagBattle_IsActorLoading(fighter))continue;
            extern s32 BtlCharApi_GetHp(s32);
            if(BtlCharApi_GetHp(fighter)<=0)continue;
            BtlActChr *body=BtlChar_Get(fighter);
            const Vec4 occupied=BtlChar_GetPos(body)->pos;
            const f32 reach=radius+BtlCharApi_GetRadius(body->objId);
            const f32 dx=candidate.x-occupied.x,dz=candidate.z-occupied.z;
            if(dx*dx+dz*dz<reach*reach&&__builtin_fabsf(candidate.y-occupied.y)<
               BtlCharApi_GetHeight(chr->objId)+BtlCharApi_GetHeight(body->objId))clear=0;
        }
        for (s32 lane = -1; lane <= 1 && clear; ++lane) {
            for (s32 level = 1; level <= 2 && clear; ++level) {
                struct { Vec4 from, to; } ray = { own->pos, candidate };
                const f32 offset = lane * radius;
                const f32 y = BtlCharApi_GetHeight(chr->objId) * level * 0.32f;
                ray.from.x += z * offset;
                ray.to.x += z * offset;
                ray.from.z -= x * offset;
                ray.to.z -= x * offset;
                ray.from.y -= y;
                ray.to.y -= y;
                ray.from.w = ray.to.w = 1.0f;
                clear = !StgCol_TraceSegment(&ray);
            }
        }
        if (clear) {
            *point = candidate;
            return 1;
        }
    }
    return 0;
}

s32 BtlAssault_FullRelease(s32 actor) {
    return actor >= 0 && actor < 10 && sAssault[actor].phase == ASSAULT_STRIKE &&
           sAssault[actor].attack == 0x60;
}

s32 BtlAssault_TracksTarget(s32 actor, s32 action) {
    extern s32 TagBattle_Target(s32);
    if (actor < 0 || actor >= 10) return 0;
    const BtlAssault *a = &sAssault[actor];
    return a->phase == ASSAULT_STRIKE && a->attack == action && !a->resolved &&
           TagBattle_Target(actor) == a->target;
}

static s32 BtlAssault_Decide(BtlActChr *chr) {
    extern s32 BtlInput_IsHeld(BtlActChr *, u32), BtlInput_IsPressed(BtlActChr *, u32);
    extern s32 TagBattle_Target(s32), TagBattle_Pair(s32), BtlCharApi_GetHp(s32);
    extern s32 BattleSide_GetControl(s32), BtlSeq_IsFighting(void);
    extern u32 Rand_Range(u32);
    const s32 actor = chr->player;
    if (actor < 0 || actor >= TagBattle_Count() || !BtlSeq_IsFighting()) return 0;
    BtlAssault *a = &sAssault[actor];
    const s32 action = BtlAct_GetCurrent(chr);
    BtlAssault_SampleDefense(chr);
    if (a->phase == ASSAULT_STRIKE) {
        ++a->age;
        if (a->age <= ASSAULT_CONTACT_FRAME)
            a->direction = BtlInput_IsHeld(chr,0x40) ? 2 : BtlInput_IsHeld(chr,0x80) ? 3 :
                BtlInput_IsHeld(chr,0x10) ? 4 : BtlInput_IsHeld(chr,0x20) ? 5 : 1;
        if (a->resolved) {
            if (--a->recovery <= 0) {
                a->phase = ASSAULT_IDLE;
                if (action == a->attack)
                    BtlAct_Request(chr, 0xB);
            }
            return 1;
        }
        if (BtlChar_TestFlag(chr, 0x5B) && action == a->attack) {
            a->phase = ASSAULT_IDLE;
            return 0;
        }
        if (a->age >= ASSAULT_END_FRAME || action != a->attack) {
            BtlAssault_OnMiss(actor, a->attack);
            return 1;
        }
        return 1;
    }
    if (a->phase == ASSAULT_RECOVER) {
        if (--a->recovery > 0) return 1;
        a->phase = ASSAULT_IDLE;
        return 1;
    }
    if (a->phase == ASSAULT_PREPARE) {
        if (action != 0xB || !BtlChar_IsFree(chr)) {
            a->phase = ASSAULT_IDLE;
            return 0;
        }
        if (TagBattle_Target(actor) != a->target || BtlCharApi_GetHp(a->target) <= 0) {
            a->phase = ASSAULT_RECOVER;
            a->recovery = BT4_ASSAULT_MISS_RECOVERY;
            return 1;
        }
        const s32 lead = a->attack == 0x44 ? BT4_ASSAULT_RUSH_WINDUP_FRAMES :
            BtlParam_GetUnk2(chr) == 4 ? BT4_ASSAULT_GIANT_RELEASE_LEAD_FRAMES :
            BT4_ASSAULT_HEAVY_RELEASE_LEAD_FRAMES;
        if (++a->age == BT4_ASSAULT_VANISH_FRAMES + BT4_ASSAULT_PREPARE_FRAMES - lead) {
            Vec4 point;
            if (!BtlAssault_FindPlacement(chr, a->target, a->side, &point)) {
                a->phase = ASSAULT_RECOVER;
                a->recovery = BT4_ASSAULT_MISS_RECOVERY;
                return 1;
            }
            BtlActPose *pose = BtlChar_GetPos(chr);
            pose->pos = point;
            pose->speed = 0.0f;
            BtlChar_SetFxBit(chr, 0xD);
            a->phase = ASSAULT_STRIKE;
            BtlAct_Request(chr, a->attack);
        }
        return 1;
    }
    const u32 chord = 0xA; /* Native logical Rush + Dash. */
    const s32 controller = TagFusion_Controller(actor);
    const s32 control = BattleSide_GetControl(controller);
    const s32 startup = control == 0 && chr->actionFrame < BT4_ASSAULT_CHORD_GRACE &&
        (action == 0x44 || (action >= 0xD && action <= 0xF) ||
         action == 0x19 || action == 0x1A || action == 0x1E);
    if((action!=0xB && !startup)||!BtlChar_IsFree(chr)||TagBattle_Pair(actor)>=0||
       !BtlChar_TestFlag(chr,5)||!BtlMember_HasKi(chr,BT4_ASSAULT_KI))return 0;
    if(control==0){
        if(!BtlInput_IsHeld(chr,2)||!BtlInput_IsHeld(chr,8)||
           !BtlInput_IsPressed(chr,chord)||BtlInput_IsHeld(chr,0x205))return 0;
    }else if(control!=2||chr->actionFrame%BT4_ASSAULT_CPU_INTERVAL!=BT4_ASSAULT_CPU_INTERVAL-1)
        return 0;
    const s32 target = TagBattle_Target(actor);
    if (target < 0 || target >= TagBattle_Count() || target == actor ||
        TagBattle_IsActorLoading(target) || BtlCharApi_GetHp(target) <= 0) return 0;
    const BtlActPose *own = BtlChar_GetPos(chr);
    BtlActChr *opp = BtlChar_Get(target);
    const BtlActPose *other = BtlChar_GetPos(opp);
    extern f32 BtlCharApi_GetRadius(s32);
    const f32 clearance = BtlCharApi_GetRadius(chr->objId) + BtlCharApi_GetRadius(opp->objId);
    const f32 dx = own->pos.x-other->pos.x, dz = own->pos.z-other->pos.z;
    const f32 close = BT4_ASSAULT_SHORT_REACH + clearance;
    const f32 dy = own->pos.y-other->pos.y;
    const f32 distance = dx*dx + dy*dy + dz*dz;
    if(control==2){
        extern s32 BtlAiMgr_GetLevel(s32);
        if(Rand_Range(100)>=(u32)(2+BtlAiMgr_GetLevel(controller)/2))return 0;
    }
    const s32 side = Rand_Range(2) ? 1 : -1;
    Vec4 point;
    if (!BtlAssault_FindPlacement(chr, target, side, &point)) return 1;
    *a = (BtlAssault){
        .phase = ASSAULT_PREPARE, .target = target, .side = side,
        .attack = distance <= close*close ? 0x60 : 0x44
    };
    extern s32 BtlSide_GetKi(s32);
    extern void BtlAssault_AuditPayment(s32,s32);
    const s32 before=BtlSide_GetKi(actor);
    BtlMember_SpendKi(chr, BT4_ASSAULT_KI, 1);
    BtlAssault_AuditPayment(actor,before-BtlSide_GetKi(actor));
    if (startup)
        BtlAct_Request(chr, 0xB);
    BtlChar_SetFxBit(chr, 0xC);
    return 1;
}
