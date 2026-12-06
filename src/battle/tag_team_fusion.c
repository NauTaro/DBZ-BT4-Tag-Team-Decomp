#include "../../port/include/tag_team_handoff59.h"
#include "../../port/include/tag_team.h"
/* GPL-3.0-or-later. Cooperative fusion for local and shared private-room play. Native form parameters,
 * animation and streaming are retained. Ten fixed records hold member state,
 * not copies of fighter models. Online consent uses delivered shared inputs. */
#ifdef BT4_TAG_TEAM_EXPANDED
#include "common.h"
#include "battle/btl_char_mgr.h"
#include "battle/tag_team_native.h"
#include "battle/tag_team_fusion.h"
#include "battle/tag_team_revive.h"
#include "battle/tag_team_assist.h"
#include "../../port/include/tag_team_fusion_policy32.h"
#include "sys/pad.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

enum { F_IDLE,F_INVITE,F_PARTNER,F_NATIVE,F_FUSED,F_SEPARATE,F_LOADING,F_READY,F_LOADED,F_DONE };
enum { F_INVITE_TICKS = 90, F_CPU_INTERVAL = 30, F_CPU_RETRY = 300, F_CPU_AFTER_FUSION = 1200 };
enum {
    F_CPU_SPLIT_HEALTH_PERCENT = 30,
    F_CPU_SPLIT_CRITICAL_PERCENT = 10,
    F_CPU_SPLIT_DAMAGE_WINDOW = 60,
};
/* Shared native BTLB values; BtlMgrChr intentionally keeps its input opaque. */
enum {F_INPUT_BLAST=4,F_INPUT_RUSH=8,F_INPUT_CIRCLE=0x08000000,
      F_INPUT_CROSS=0x10000000,F_INPUT_TRIANGLE=0x20000000,F_INPUT_SQUARE=0x40000000};
typedef struct TagFusionSlot {
    s32 state,peer,index,ticks,total,press,consume,originalCount,originalActive,result;
    BtlMgrMember original,shadow;
    s32 health,maximum,ki,blast,pad,inject,controller,accepted,startup,partnerForm,automaticPartner;
    s32 recentDamage; u32 damageWindowStart;
    s32 prepare,swapTicks,lastHealth,multiplierBase,multiplierNative,maxPreset,cancelHold,cancelArmed,requestChara,partnerChara,response,splitRequest,splitHold,splitReply,splitTimeout,koSettled,splitCost,splitAccepted,sparkingStock,handoffHold,handoffNext,handoffWait,separationWait,handoffCooldown,offerKind; F32Hp hp;
} TagFusionSlot;
static TagFusionSlot sFusion[10];
static u32 sFusionClock, sCpuNextInvite[10];
static s32 sFusionHandoffFraction,sFusionEnabled,sFusionDuration,sFusionPotaraDuration,sFusionEternal,sFusionControl,sFusionSwap,sFusionPrep,sFusionPrepEnabled,sFusionRadius,sFusionPotaraPrep;
static void fusion_test_pads(void),fusion_test_after(void),fusion_engine35(void);
static s32 fusion_test_allows_cpu(void);
static void fusion_test_cpu_place(s32 actor,f32 offset);
static void fusion_restore(s32 a);
static void fusion_menu_reset(void);
static void fusion_choice_invite(s32 a);
static void fusion_choice_close(s32 a);
static void fusion_choice_open_partners(s32 actor,s32 candidates,s32 recipe);
static void fusion_feedback(s32 a,s32 status);
extern BtlMgrChr *BtlChar_Get(s32);
extern BtlMgrMember *BtlMember_GetActive(BtlMgrChr *);
extern s32 BtlAct_CanFuse(BtlMgrChr *,s32,s32,s32,s32 *),BtlAct_QueueFusion(BtlMgrChr *,s32,s32);
extern s32 BtlAct_CanTransform(BtlMgrChr *,u32,s32,s32),BtlAct_QueueTransform(BtlMgrChr *,s32),BtlParam_GetSlotId(BtlMgrChr *,s32);
extern s32 TagBattle_AllowsTransformation(s32);
extern s32 BtlAct_GetCurrent(BtlMgrChr *),BtlAct_GetRequested(BtlMgrChr *),BtlAct_GetQueued(BtlMgrChr *);
extern s32 BtlChar_IsFree(BtlMgrChr *),BtlChar_IsFrozen(BtlMgrChr *),BtlChar_TestFlag(BtlMgrChr *,s32);
extern void BtlChar_SetFlag(BtlMgrChr *,s32),BtlChar_ClearFlag(BtlMgrChr *,s32);
extern void BtlChar_SetHeldFlag(BtlMgrChr *,s32),BtlAct_Request(BtlMgrChr *,s32),BtlAct_ClearQueue(BtlMgrChr *);
extern void BtlChar_SavePlacement(BtlMgrChr *),BtlMember_ClearQueuedDamage(BtlMgrChr *),BtlAct_SetFormCurrent(BtlMgrChr *);
extern s32 BtlChange_TryRequestChara(s32,s32,s32,s32,s32,s32,s32),BtlChange_IsLoadedFor(s32);
extern void BtlChange_SetReady(s32),BtlChange_SetDone(s32),BtlAnim_Request(BtlMgrChr *,s32,f32);
extern void BtlMember_LoadParams(BtlMgrChr *,s32,s32,f32,s32);
extern BtlMgrObj *BtlChar_GetObj(BtlMgrChr *);
extern void BtlObj_BindCommonTables(BtlMgrObj *);
extern s32 BtlSeq_IsFighting(void),BattleSide_GetControl(s32),BattleSide_GetPad(s32),BattleSide_GetObjId(s32);
extern void BtlCharApi_GetBasePos(s32,f32 *);
extern s32 Port_Setting(const char *,s32),BtlParam_GetUnkB1(BtlMgrChr *,s32),BtlParam_GetUnkB4(BtlMgrChr *,s32);
extern s32 BtlParam_GetCostAE(BtlMgrChr *,s32);
extern s32 BtlCharApi_GetHp(s32);
extern s32 BtlGame_IsPaused(void);
/* Access the same pause flags as the battle update without another partial
 * declaration of BattleWork. The helper is implemented in battle.c. */
extern s32 TagFusion_Ticking(void);
extern u32 BtlChar_Rand(void);
extern s32 BtlMember_NativeMaximum(BtlMgrChr *,s32);
extern void BtlInput_BuildMaskTable(BtlMgrChr *);
extern s32 BtlInput_TestAction(BtlMgrChr *,s32,s32),BtlInput_IsPressed(BtlMgrChr *,u32);

static s32 fusion_valid(s32 a){return a>=0&&a<(TagBattle_Active()?TagBattle_Count():2)&&a<10;}
static s32 fusion_clamp(s32 n,s32 max){return n<0?0:n>max?max:n;}
s32 TagFusion_Local(void){return sFusionEnabled&&TagBattle_Active()&&TagBattle_Local()&&!TagBattle_FreeForAll();}
s32 TagFusion_Busy(s32 a){return TagFusion_Local()&&fusion_valid(a)&&sFusion[a].state!=F_IDLE;}
s32 TagFusion_Absent(s32 a){return TagFusion_Local()&&fusion_valid(a)&&sFusion[a].state==F_PARTNER;}
s32 TagFusion_IsFusedBody(s32 a){return TagFusion_Busy(a)&&sFusion[a].state==F_FUSED;}
s32 TagFusion_ViewActor(s32 a){return TagFusion_Absent(a)?sFusion[a].peer:a;}
s32 TagFusion_Pad(s32 a,s32 fallback){return TagFusion_Busy(a)&&(sFusion[a].state>=F_FUSED||TagFusion_Absent(a))?BtlChar_Get(a)->pad:fallback;}
s32 TagFusion_Controller(s32 a){
    a=TagFusion_ViewActor(a);
    return TagFusion_Busy(a) && sFusion[a].state >= F_NATIVE ? sFusion[a].controller : a;
}
s32 TagFusion_InputActor(s32 a){
    if(!TagFusion_Busy(a))return a;
    if(sFusion[a].state==F_FUSED)return sFusion[a].controller;
    if(sFusion[a].state==F_PARTNER){s32 peer=sFusion[a].peer;
        if(fusion_valid(peer)&&sFusion[peer].state==F_FUSED)return sFusion[peer].controller==a?peer:a;}
    return a;
}
s32 TagFusion_ReservesCpuForm(s32 actor){
    return TagFusion_Busy(actor)&&sFusion[actor].state==F_INVITE&&
        BattleSide_GetControl(actor)==BTL_CONTROL_CPU;
}
static s32 fusion_clash_partner(s32 a){
    if(!TagFusion_Busy(a)||sFusion[a].state!=F_FUSED)return -1;
    s32 b=sFusion[a].peer;
    return fusion_valid(b) && BattleSide_GetControl(a)==BTL_CONTROL_PAD &&
        BattleSide_GetControl(b)==BTL_CONTROL_PAD ? b : -1;
}
static u32 fusion_other_pressed(s32 a,s32 b){
    if(TagBattle_Network()){
        extern u32 TagBattle_SourcePressed(s32);
        return TagBattle_SourcePressed(sFusion[a].controller==a?b:a);
    }
    BtlMgrChr *other=BtlChar_Get(b);Pad *pad=&gPad[other->pad];
    extern u32 BtlInput_GetKeyMask(BtlMgrChr*,s32);
    u32 raw=pad->pressed;
    return (raw&BtlInput_GetKeyMask(other,0)?F_INPUT_RUSH:0)|
           (raw&BtlInput_GetKeyMask(other,3)?F_INPUT_BLAST:0)|
           (raw&PAD_CIRCLE?F_INPUT_CIRCLE:0)|(raw&PAD_CROSS?F_INPUT_CROSS:0)|
           (raw&PAD_TRIANGLE?F_INPUT_TRIANGLE:0)|(raw&PAD_SQUARE?F_INPUT_SQUARE:0);
}
s32 TagFusion_ClashExtra(s32 a,s32 input){
    s32 b=fusion_clash_partner(a),action;
    if(b<0)return 0;action=BtlAct_GetCurrent(BtlChar_Get(a));
    if(!((action>=0x130&&action<=0x132)||action==0xFA))return 0;
    return (fusion_other_pressed(a,b)&(input==0x50?F_INPUT_BLAST:F_INPUT_RUSH))!=0;
}
s32 TagFusion_ClashChoice(s32 a,s32 pick,s32 previous){
    s32 b=fusion_clash_partner(a);u32 expected=0x8000000u<<pick,all=0x78000000;
    if(b<0||BtlAct_GetCurrent(BtlChar_Get(a))!=0xFC)return 0;
    u32 pressed=fusion_other_pressed(a,b);
    if(!(pressed&all))return 0;
    if((pressed&expected)&&!(pressed&(all^expected)))return 1;
    return previous<0||!(pressed&(0x8000000u<<previous))?-1:0;
}
s32 TagFusion_SplitPending(s32 a){return TagFusion_Busy(a)&&sFusion[a].state==F_SEPARATE;}
s32 TagFusion_Separating(s32 a){return TagFusion_Busy(a)&&sFusion[a].state>=F_SEPARATE;}
s32 TagFusion_KoSplitPending(void){
    if(!TagFusion_Local())return 0;
    for(s32 a=0;a<TagBattle_Count();++a)
        if(sFusion[a].state>=F_FUSED&&
           (sFusion[a].hp.knockedOut||
            (sFusion[a].state==F_FUSED&&BtlMember_GetActive(BtlChar_Get(a))->gauge.health<=0)))return 1;
    return 0;
}
void TagFusion_Reset(void){
    fusion_menu_reset();
    memset(sFusion,0,sizeof(sFusion));
    memset(sCpuNextInvite,0,sizeof(sCpuNextInvite));
    sFusionClock=0;
    sFusionEnabled=Port_TagOption("tag_off_fusion",1)!=0;
    sFusionDuration=Port_TagOption("tag_fusion_seconds",150);
    if(sFusionDuration<1||sFusionDuration>3599)sFusionDuration=150;
    sFusionControl=Port_TagOption("tag_fusion_control",0)==1;
    /* Values 0 and 1 are the old Temporary Potara preference. */
    s32 durationRule=Port_TagOption("tag_fusion_temporary",0);
    sFusionHandoffFraction=TtHandoff_Index(durationRule,TagBattle_Network());
    sFusionEternal=(durationRule&4096)?3:((durationRule>>13)&3);
    sFusionPotaraDuration=durationRule>1?(durationRule&4095)-1:sFusionDuration;
    if(sFusionPotaraDuration<1)sFusionPotaraDuration=sFusionDuration;
    sFusionSwap=Port_TagOption("tag_fusion_swap",20);
    if(sFusionSwap<1||sFusionSwap>3599)sFusionSwap=20;
    sFusionPrep=Port_TagOption("tag_fusion_prep",4);
    if(sFusionPrep<1||sFusionPrep>20)sFusionPrep=4;
    sFusionPrepEnabled=Port_TagOption("tag_fusion_prep_enabled",0)!=0;
    sFusionRadius=Port_TagOption("tag_fusion_radius",40);
    if(sFusionRadius<20||sFusionRadius>100)sFusionRadius=40;
    sFusionPotaraPrep=Port_TagOption("tag_potara_prep",0);
    if(sFusionPotaraPrep<1||sFusionPotaraPrep>20)sFusionPotaraPrep=sFusionPrep;
}
void TagFusion_End(void){fusion_menu_reset();memset(sFusion,0,sizeof(sFusion));}
static s32 fusion_idle(s32 a){
    BtlMgrChr *c; s32 action,request;
    if(!fusion_valid(a))return 0;
    if(TagBattle_Active()&&(TagBattle_IsActorLoading(a)||TagBattle_Pair(a)>=0||TagRevive_Busy(a)||TagAssist_Busy(a)))return 0;
    c=BtlChar_Get(a);if(!c||BtlMember_GetActive(c)->gauge.health<=0||!BtlChar_IsFree(c)||BtlChar_IsFrozen(c))return 0;
    action=BtlAct_GetCurrent(c);request=BtlAct_GetRequested(c);
    if(!((action>=0xB&&action<=0x1A)||action==0x37))return 0;
    return BtlAct_GetQueued(c)<0&&(request<0||request==action||request==0xB);
}
static f32 fusion_distance(s32 a,s32 b){
    f32 p[4],q[4],x,y,z;BtlCharApi_GetBasePos(BattleSide_GetObjId(a),p);BtlCharApi_GetBasePos(BattleSide_GetObjId(b),q);
    x=p[0]-q[0];y=p[1]-q[1];z=p[2]-q[2];return x*x+y*y+z*z;
}
/* Preparation reuses native neutral/charge states; passive HP regeneration
 * is deliberately irrelevant. No positions or gauges are written. */
static s32 fusion_stationary(s32 a){
    BtlMgrChr *c=BtlChar_Get(a);s32 act=BtlAct_GetCurrent(c);
    if(!fusion_idle(a)||(act!=0xB&&act!=0x37))return 0;
    return !BtlInput_IsHeld(c,0xF0); /* btl_input.h: BTLB_UP/DOWN/LEFT/RIGHT */
}
static s32 fusion_preparation_ready(s32 a,s32 b){
    return fusion_stationary(a)&&fusion_stationary(b)&&
        fusion_distance(a,b)<=(f32)sFusionRadius*sFusionRadius;
}
/* The native validator sees a temporary roster alias. No gauge, equipment or
 * present bit survives this read-only check. A separate ally is never made
 * selectable as a reserve or switched into the initiator's body. */
static s32 fusion_compatible_as(s32 a,s32 b,s32 index,s32 form){
    BtlMgrChr *c=BtlChar_Get(a),*other=BtlChar_Get(b);BtlMgrMember saved;
    s32 count=c->memberCount,member=-1,result;
    if(index<0||index>2||a==b||!TagBattle_Allied(a,b)||c->curMember!=0||other->curMember!=0||count!=1||other->memberCount!=1)return 0;
    if((BtlParam_GetUnkB1(c,index)!=1&&BtlParam_GetUnkB1(c,index)!=2)||BtlParam_GetUnkB4(c,index)==BtlMember_GetActive(c)->chara)return 0;
    if(BtlMember_GetActive(c)->gauge.unk34||BtlMember_GetActive(other)->gauge.unk34)return 0;
    /* Mixed frozen/mortal components need individual damage allocation, not
     * an implicit invulnerable fusion. Do not silently change either rule. */
    {const TagHealthRule *x=TagBattle_HealthRule(a),*y=TagBattle_HealthRule(b);
     if((x&&x->frozen)!=(y&&y->frozen))return 0;}
    saved=c->members[1];c->members[1]=*BtlMember_GetActive(other);c->memberCount=2;
    if(form>=0)c->members[1].chara=form;
    result=BtlAct_CanFuse(c,index,1,!BtlChar_TestFlag(c,0x10F),&member)&&member==1;
    c->members[1]=saved;c->memberCount=count;return result;
}
static s32 fusion_compatible(s32 actor,s32 partner,s32 index){
    return fusion_compatible_as(actor,partner,index,-1);
}

static s32 fusion_partner_form(s32 actor,s32 partner,s32 recipe){
    BtlMgrChr *fighter=BtlChar_Get(partner);
    const s32 current=BtlMember_GetActive(fighter)->chara;
    if(fusion_compatible(actor,partner,recipe))return current;
    if(BattleSide_GetControl(partner)!=BTL_CONTROL_CPU||!TagBattle_AllowsTransformation(partner))
        return -1;
    for(s32 slot=0;slot<4;++slot){
        const s32 form=BtlParam_GetSlotId(fighter,slot);
        if(form>=0&&form!=255&&form!=current&&BtlAct_CanTransform(fighter,slot,0,0)&&
           fusion_compatible_as(actor,partner,recipe,form))return form;
    }
    return -1;
}

s32 TagFusion_PartnerDistance(s32 actor,s32 partner){
    extern f32 sqrtf(f32);
    if(!fusion_valid(actor)||!fusion_valid(partner))return 0;
    return (s32)(sqrtf(fusion_distance(actor,partner))+.5f);
}
static void fusion_cancel(s32 a){
    s32 b=sFusion[a].peer;
    memset(&sFusion[a],0,sizeof(sFusion[a]));fusion_choice_close(a);
    sFusion[a].consume=BattleSide_GetControl(a)==BTL_CONTROL_PAD;
    if(fusion_valid(b)&&sFusion[b].peer==a&&sFusion[b].state==F_INVITE){
        memset(&sFusion[b],0,sizeof(sFusion[b]));fusion_choice_close(b);
        sFusion[b].consume=BattleSide_GetControl(b)==BTL_CONTROL_PAD;
    }
}
static void fusion_invite(s32 actor,s32 partner,s32 index){
    sFusion[actor].state=F_INVITE;
    sFusion[actor].peer=partner;
    sFusion[actor].index=index;
    sFusion[actor].ticks=F_INVITE_TICKS;
    sFusion[actor].requestChara=BtlMember_GetActive(BtlChar_Get(actor))->chara;
    sFusion[actor].partnerChara=BtlMember_GetActive(BtlChar_Get(partner))->chara;
    sFusion[actor].partnerForm=fusion_partner_form(actor,partner,index);
    sFusion[actor].result=BtlParam_GetUnkB4(BtlChar_Get(actor),index);
    sFusion[partner].state=F_INVITE;
    sFusion[partner].peer=actor;
    sFusion[partner].index=-1;
    sFusion[partner].response=0;
    fusion_choice_invite(partner);
    fusion_feedback(actor,1);
    if(getenv("BT4_RENDER_TEST"))fprintf(stderr,"tag fusion: invited actors=%d,%d index=%d\n",actor,partner,index);
}
/* Called by the native directional R3 gesture. Its caller must not dequeue a
 * native fusion until consent has been obtained on the next simulation tick. */
static s32 fusion_select_partner(s32 actor,s32 index,s32 excluded,s32 *candidates){
    s32 i,best=-1;f32 nearest=3.402823466e+38f;
    *candidates=0;
    for(i=0;i<TagBattle_Count();++i){f32 d;
        if(i==excluded||i==actor||sFusion[i].state||!TagBattle_Allied(actor,i))continue;
        d=fusion_distance(actor,i);
        if(fusion_partner_form(actor,i,index)<0)continue;
        *candidates|=1<<i;
        if(d<nearest){nearest=d;best=i;}
    }
    return best;
}

/* A completed request opens the partner wheel or invites the selected fighter. */
static s32 fusion_request_partner(s32 actor,s32 index){
    extern unsigned Port_TagBattleRules(void);
    if(!TagFusion_Local()||!TagFusion_Ticking()||!fusion_idle(actor)||sFusion[actor].state)return 0;
    s32 candidates,best=fusion_select_partner(actor,index,-1,&candidates);
    const s32 manual=TagBattle_Network()?(Port_TagBattleRules()&TT_RULE_MANUAL_FUSION_PARTNER)!=0:
        Port_Setting("tag_fusion_partner_selection",0)!=0;
    if(manual&&(candidates&(candidates-1)))fusion_choice_open_partners(actor,candidates,index);
    else if(best>=0){
        fusion_invite(actor,best,index);
        sFusion[actor].automaticPartner=!manual;
    }
    return best>=0 && !(manual&&(candidates&(candidates-1)));
}

s32 TagFusion_Request(s32 actor,s32 index){
    fusion_request_partner(actor,index);
    return 0;
}

static void fusion_replace_unavailable_partner(s32 actor){
    TagFusionSlot *request=&sFusion[actor];
    const s32 retry=request->automaticPartner&&BtlCharApi_GetHp(actor)>0&&
        BtlMember_GetActive(BtlChar_Get(actor))->chara==request->requestChara;
    const s32 recipe=request->index, lost=request->peer;
    fusion_cancel(actor);
    if(retry){
        s32 candidates;
        const s32 alternative=fusion_select_partner(actor,recipe,lost,&candidates);
        if(alternative>=0){
            fusion_invite(actor,alternative,recipe);
            sFusion[actor].automaticPartner=1;
            return;
        }
    }
    fusion_feedback(actor,5);
}

static s32 fusion_cpu_safe(s32 actor){
    for(s32 enemy=0;enemy<TagBattle_Count();++enemy){
        if(!TagBattle_Allied(actor,enemy) && !TagBattle_IsActorLoading(enemy) && BtlCharApi_GetHp(enemy)>0 &&
           fusion_distance(actor,enemy)<150.f*150.f)return 0;
    }
    return 1;
}

static void fusion_cpu_try(s32 actor){
    s32 best=-1, bestIndex=-1;
    f32 nearest=(TagBattle_Network()||sFusionPrepEnabled)?120.f*120.f:3.402823466e+38f;
    if(sFusion[actor].state || sCpuNextInvite[actor]>sFusionClock ||
       !fusion_idle(actor) || !fusion_cpu_safe(actor))return;
    for(s32 ally=0;ally<TagBattle_Count();++ally){
        if(ally==actor || sFusion[ally].state || sCpuNextInvite[ally]>sFusionClock ||
           !TagBattle_Allied(actor,ally))continue;
        f32 distance=fusion_distance(actor,ally);
        if(distance>=nearest || !fusion_idle(ally) ||
           ((TagBattle_Network()||BattleSide_GetControl(ally)==BTL_CONTROL_CPU)&&!fusion_cpu_safe(ally)))continue;
        /* Prefer a temporary fusion when the same pair can perform both. */
        s32 index=-1;
        for(s32 i=0;i<3;++i){
            s32 kind=BtlParam_GetUnkB1(BtlChar_Get(actor),i);
            if((index<0 || kind==1) && fusion_partner_form(actor,ally,i)>=0){
                index=i;
                if(kind==1)break;
            }
        }
        if(index>=0){best=ally;bestIndex=index;nearest=distance;}
    }
    if(best>=0){
        sCpuNextInvite[actor]=sCpuNextInvite[best]=sFusionClock+F_CPU_RETRY;
        fusion_invite(actor,best,bestIndex);
    }
}

#include "tag_team_choice35.inc"

enum { F_SPLIT_HOLD=18, F_SPLIT_TIMEOUT=150 };
static void fusion_handoff(s32 actor,s32 partner);
static s32 fusion_cinematic(void);
s32 TagFusion_OfferKind(s32 actor){
    s32 a=TagFusion_ViewActor(actor);
    return TagFusion_Busy(a)?sFusion[a].offerKind:0;
}
/* Only a stock actually spent on native charging counts toward a split. */
void TagFusion_RecordSparkingStock(s32 actor){
    if(TagFusion_IsFusedBody(actor))sFusion[actor].sparkingStock=100000;
}
static s32 fusion_split_stock_credit(const TagFusionSlot *s,BtlMgrChr *fighter){
    return BtlChar_TestFlag(fighter,6)?s->sparkingStock:0;
}
s32 TagFusion_SplitCostStatus(s32 actor,s32 *cost,s32 *waiting,s32 *stock){
    s32 a=TagFusion_ViewActor(actor);
    if(!TagFusion_Busy(a)||sFusion[a].state!=F_FUSED)return 0;
    *cost=sFusion[a].splitCost;*waiting=sFusion[a].splitAccepted;
    BtlMgrChr *fighter=BtlChar_Get(a);
    *stock=BtlMember_GetActive(fighter)->gauge.blast+fusion_split_stock_credit(&sFusion[a],fighter);
    if(*stock<*cost)return -1;
    return (!TagFusion_Ticking()||TagBattle_IsActorLoading(a)||fusion_cinematic())?-2:1;
}
s32 TagFusion_HandoffWait(s32 actor){
    return fusion_valid(actor)?sFusion[actor].handoffWait:0;
}
s32 TagFusion_SeparationWait(s32 actor){return fusion_valid(actor)?sFusion[actor].separationWait:0;}
static void fusion_close_offer(TagFusionSlot *s){
    s32 requester=s->splitRequest-1;
    if(!TagBattle_Network()&&s->offerKind==2&&BattleSide_GetControl(requester)==BTL_CONTROL_CPU){
        sFusion[requester].handoffWait=s->handoffCooldown;
        s->handoffNext=sFusionClock+600;
    }
    s->splitRequest=s->splitTimeout=0;
}
static void fusion_offer(s32 a,s32 who,s32 other,s32 kind){
    TagFusionSlot *s=&sFusion[a];
    if(s->splitRequest||s->splitAccepted)return;
    if(kind==2&&!sFusionControl&&(!TagBattle_Network()||BattleSide_GetControl(who)==BTL_CONTROL_PAD)){
        if(sFusion[who].handoffWait>0){
            if(BattleSide_GetControl(who)==BTL_CONTROL_PAD)fusion_feedback(who,8);
            return;
        }
        sFusion[who].handoffWait=s->handoffCooldown;
    }
    if(kind==1){
        if(sFusion[who].separationWait>0){fusion_feedback(who,9);return;}
        if(BtlMember_GetActive(BtlChar_Get(a))->gauge.blastMax<s->splitCost){
            fusion_feedback(who,7);return;
        }
        sFusion[who].separationWait=s->handoffCooldown;
    }
    s->handoffNext=sFusionClock+600;
    if(kind==2&&BattleSide_GetControl(other)==BTL_CONTROL_CPU){
        fusion_handoff(a,s->peer);fusion_feedback(who,2);return;
    }
    if(kind==1&&BattleSide_GetControl(other)==BTL_CONTROL_CPU){
        s->splitAccepted=1;fusion_feedback(who,2);return;
    }
    s->offerKind=kind;s->splitRequest=who+1;s->splitReply=0;s->splitTimeout=F_SPLIT_TIMEOUT;
    fusion_feedback(who,1);sChoiceFeedbackTicks[who]=F_SPLIT_TIMEOUT;
}
s32 TagFusion_SplitPanel(s32 actor,s32 *from,s32 *decline){
    s32 a=TagFusion_ViewActor(actor);
    if(!TagFusion_Busy(a)||sFusion[a].state!=F_FUSED||!sFusion[a].splitRequest)return 0;
    *from=sFusion[a].splitRequest-1;
    *decline=sFusion[a].splitReply;
    return *from!=actor;
}
static s32 fusion_split_inputs(s32 a){
    TagFusionSlot *s=&sFusion[a];
    s32 participants[]={a,s->peer};
    const u32 chord=PAD_L3|PAD_R3, directions=PAD_LEFT|PAD_RIGHT;
    s32 claimed=0;
    for(s32 i=0;i<2;++i){
        s32 who=participants[i],other=participants[1-i];
        if(!fusion_valid(who)||BattleSide_GetControl(who)!=BTL_CONTROL_PAD)continue;
        Pad *p=TagBattle_SourceCommandPad(who);
        TagFusionSlot *own=&sFusion[who];
        u32 held=p->held,pressed=p->pressed;
        if((held&chord)==chord){
            sChoiceLatch[who]=1;
            own->handoffHold=0;
            if(!s->splitAccepted&&++own->splitHold==F_SPLIT_HOLD)fusion_offer(a,who,other,1);
            fusion_capture(a,p,chord,PADG_L3|PADG_R3);
            continue;
        }
        own->splitHold=0;
        if(!(held&PAD_R3)){
            sChoiceLatch[who]=0;
            if(who==s->controller)sChoiceLatch[a]=0;
        }
        const s32 reclaim=who!=s->controller&&BattleSide_GetControl(s->controller)==BTL_CONTROL_CPU;
        if((who==s->controller||reclaim)&&!s->splitRequest&&!s->splitAccepted&&!sChoiceMode[a]&&
           !sChoiceLatch[who]&&s->lastHealth>0&&!fusion_cinematic()&&!TagBattle_IsActorLoading(a)){
            const s32 classic=fusion_classic(p);
            if(held&PAD_R3){
                if((classic&&(held&(directions|PAD_UP|PAD_DOWN)))||
                   (!own->handoffHold&&!(pressed&PAD_R3))){
                    own->handoffHold=0;
                }else{
                    ++own->handoffHold;
                    if(own->handoffHold>=F_SPLIT_HOLD){
                        const s32 swapTicks=s->swapTicks;
                        fusion_capture(a,p,PAD_R3,PADG_R3);
                        fusion_handoff(a,s->peer);
                        sChoiceLatch[who]=1;
                        s->swapTicks=swapTicks;
                        fusion_feedback(who,reclaim?11:10);
                        if(!reclaim)fusion_feedback(s->controller,11);
                        s->press=3;
                        return 1;
                    }
                    if(!classic){fusion_capture(a,p,PAD_R3,PADG_R3);claimed=2;}
                }
            }else if(own->handoffHold){
                own->handoffHold=0;
                if(!classic&&!reclaim&&fusion_idle(a)){
                    sChoiceMode[a]=1;sChoiceArmed[a]=0;sChoiceFocus[a]=-1;
                    claimed=2;
                }
            }
        }else own->handoffHold=0;
        if(s->splitRequest&&s->splitRequest-1!=who){
            if((pressed&directions)==PAD_LEFT)s->splitReply=0;
            if((pressed&directions)==PAD_RIGHT)s->splitReply=1;
            if(pressed&PAD_R3){
                fusion_feedback(s->splitRequest-1,s->splitReply?3:2);
                if(!s->splitReply){
                    if(s->offerKind==2)fusion_handoff(a,s->peer);
                    else s->splitAccepted=1;
                }
                fusion_close_offer(s);
            }
            fusion_capture(a,p,directions|PAD_R3,PADG_LEFT|PADG_RIGHT|PADG_LEFT2|PADG_RIGHT2|PADG_R3);
        }
    }
    return claimed;
}
void TagFusion_ReadPads(void){
    s32 a;fusion_test_pads();fusion_engine35();if(!TagBattle_Active()||!TagFusion_Ticking())return;
    for(a=0;a<TagBattle_Count();++a){
        TagFusionSlot *s=&sFusion[a];s->press=0;
        if(s->state==F_FUSED||s->state==F_PARTNER){
            if(sChoiceFeedbackTicks[a]>0)--sChoiceFeedbackTicks[a];
            if(s->state==F_FUSED){
                Pad *control=TagBattle_SourceCommandPad(s->controller);
                s32 chord=(control->held&(PAD_L3|PAD_R3))==(PAD_L3|PAD_R3);
                s32 responding=s->splitRequest&&s->splitRequest-1!=s->controller;
                s32 transferred=fusion_split_inputs(a);
                if(chord||responding||transferred==1||s->press==2){
                    fusion_choice_close(a);sChoiceLatch[a]=1;
                }else if(!transferred&&s->lastHealth>0)fusion_menu_read(a);
            }
            continue;
        }
        if(fusion_menu_read(a))continue;
        if(s->state!=F_INVITE && s->state!=F_FUSED && !s->consume)continue;
        s32 n=BattleSide_GetPad(a), owner=s->state==F_FUSED?s->controller:a;
        if(BattleSide_GetControl(owner)!=BTL_CONTROL_PAD || (!TagBattle_Network()&&(n<0||n>=PAD_COUNT)))continue;
        Pad *p=TagBattle_SourceCommandPad(owner);if(!(p->held&PAD_R3))s->consume=0;
        /* Cooperative responses are handled by the D-pad panel. */
        /* Closed L3+R3 retains native character switching, not separation. */
        if(s->consume){TagBattle_ConsumeCommand(a,s->consume==2?PAD_R3|PAD_L3:PAD_R3);u32 mask=s->consume==2?PAD_R3|PAD_L3:PAD_R3,gameMask=s->consume==2?PADG_R3|PADG_L3:PADG_R3;
            p->held&=~mask;p->pressed&=~mask;p->repeat&=~mask;
            p->gameHeld&=~gameMask;p->gamePressed&=~gameMask;p->gameRepeat&=~gameMask;}
    }
}
static void fusion_hold_partner(s32 a){
    BtlMgrChr *c=BtlChar_Get(a);s32 bit;
    c->freeze=2;c->freezeNext=c->freezeDelay=0;
    BtlMember_GetActive(c)->gauge.health=0;
    BtlChar_SetFlag(c,0xB);BtlChar_SetFlag(c,0x136);BtlChar_ClearFlag(c,0x125);
    for(bit=0x42;bit<=0x46;++bit)BtlChar_SetFlag(c,bit);
}
static s32 fusion_streaming(void){s32 a;for(a=0;a<10;++a)if(sFusion[a].state==F_NATIVE||sFusion[a].state>=F_SEPARATE)return 1;return 0;}
static s32 fusion_begin(s32 a,s32 b){
    BtlMgrChr *c=BtlChar_Get(a),*other=BtlChar_Get(b);TagFusionSlot *s=&sFusion[a],*p=&sFusion[b];
    s32 index=s->index;
    if(fusion_streaming()||!fusion_idle(a)||!fusion_idle(b)||!fusion_compatible(a,b,index))return 0;
    s->original=*BtlMember_GetActive(c);p->original=*BtlMember_GetActive(other);
    s->multiplierNative=BtlMember_NativeMaximum(c,c->curMember);
    p->multiplierNative=BtlMember_NativeMaximum(other,other->curMember);
    s->originalCount=c->memberCount;s->originalActive=c->curMember;s->shadow=c->members[1];
    s->splitCost=BtlParam_GetCostAE(c,index);
    s->result=BtlParam_GetUnkB4(c,index);
    s->health=s->original.gauge.health+p->original.gauge.health;
    s->maximum=s->original.gauge.healthMax+p->original.gauge.healthMax;
    s->ki=s->original.gauge.ki;s->blast=s->original.gauge.blast-s->splitCost;
    s->pad=c->pad;p->pad=other->pad;s->inject=c->injectOn;p->inject=other->injectOn;
    s->controller=a;s->handoffNext=sFusionClock+600;
    /* Deterministic requester ownership. Alternation starts only in playable state. */
    s->swapTicks=0;
    s32 potara=BtlParam_GetUnkB1(c,index)==2;
    s32 duration=30*(potara?sFusionPotaraDuration:sFusionDuration);
    s->total=s->ticks=(sFusionEternal&(potara?2:1))?0:duration;
    s->handoffCooldown=TtHandoff_Ticks(duration,sFusionHandoffFraction);
    s->handoffWait=p->handoffWait=s->separationWait=p->separationWait=0;
    c->members[1]=p->original;c->memberCount=2;
    if(!BtlAct_QueueFusion(c,index,1)){c->members[1]=s->shadow;c->memberCount=s->originalCount;return 0;}
    s->state=F_NATIVE;p->state=F_PARTNER;s->startup=0;
    BtlAct_ClearQueue(other);BtlMember_ClearQueuedDamage(other);fusion_hold_partner(b);
    BtlAct_Request(c,BtlAct_GetQueued(c));
    if(getenv("BT4_RENDER_TEST"))fprintf(stderr,"tag fusion: native start actors=%d,%d result=%d hp=%d max=%d\n",a,b,s->result,s->health,s->maximum);
    return 1;
}
static void fusion_distribute(s32 total,s32 initialA,s32 initialB,s32 maxA,s32 maxB,s32 *outA,s32 *outB){
    s32 maximum=maxA+maxB,left;
    total=fusion_clamp(total,maximum);
    left=maximum?(s32)(initialA+(s64)(total-initialA-initialB)*maxA/maximum):0;
    left=fusion_clamp(left,maxA);*outB=fusion_clamp(total-left,maxB);*outA=total-*outB;
}
void TagFusion_HealthEvent(s32 a,s32 before,s32 after){
    if(sFusionPrepEnabled&&after<before&&TagFusion_Busy(a)&&sFusion[a].state==F_INVITE&&sFusion[a].accepted){
        s32 leader=sFusion[a].index<0?sFusion[a].peer:a;
        if(fusion_valid(leader))sFusion[leader].prepare=0;
    }
    if(!TagFusion_Local()||!fusion_valid(a)||
       (sFusion[a].state!=F_FUSED&&sFusion[a].state!=F_NATIVE)||sFusion[a].hp.base<=0)return;
    TagFusionSlot *slot = &sFusion[a];
    if (slot->state == F_FUSED && after < before) {
        if (!slot->recentDamage || sFusionClock - slot->damageWindowStart >= F_CPU_SPLIT_DAMAGE_WINDOW) {
            slot->recentDamage = 0;
            slot->damageWindowStart = sFusionClock;
        }
        const s64 damage = (s64)slot->recentDamage + before - after;
        slot->recentDamage = damage > 0x7FFFFFFF ? 0x7FFFFFFF : (s32)damage;
    }
    F32_Event(&sFusion[a].hp,before,after);sFusion[a].lastHealth=after;
}
s32 TagFusion_FusedKnockedOut(s32 a){
 return TagFusion_Local()&&fusion_valid(a)&&(sFusion[a].state==F_FUSED||sFusion[a].state==F_NATIVE)&&sFusion[a].hp.knockedOut;
}
static s32 fusion_swap_interval(const TagFusionSlot *slot){
    s32 interval=sFusionSwap*30;
    if(slot->total>30&&interval>=slot->total)interval=slot->total-30;
    return interval;
}
/* Side assignment stays fixed. Only the fused fighter's input source changes. */
static s32 fusion_can_swap(s32 actor,s32 partner){
    return sFusionControl && fusion_valid(actor) && fusion_valid(partner);
}
static void fusion_handoff(s32 actor,s32 partner){
    extern void BtlAiMgr_ResetSide(s32),BtlAiMgr_SetLevel(s32,s32);
    extern void BtlCharApi_SetInjectedInput(s32,u32,f32,f32);
    extern s32 BtlAiMgr_GetLevel(s32);
    TagFusionSlot *slot=&sFusion[actor],*ally=&sFusion[partner];
    BtlMgrChr *fighter=BtlChar_Get(actor),*hidden=BtlChar_Get(partner);
    s32 toPartner=slot->controller==actor;
    slot->controller=toPartner?partner:actor;
    slot->handoffHold=ally->handoffHold=0;
    fusion_choice_close(actor);sChoiceLatch[actor]=1;
    slot->swapTicks=0;
    fighter->pad=toPartner?ally->pad:slot->pad;
    hidden->pad=toPartner?slot->pad:ally->pad;
    s32 inject=toPartner?ally->inject:slot->inject;
    if(inject!=fighter->injectOn){
        BtlCharApi_SetInjectedInput(actor,0,0,0);
        if(inject){
            s32 level=BtlAiMgr_GetLevel(slot->controller);
            BtlAiMgr_ResetSide(actor);
            BtlAiMgr_SetLevel(actor,level);
        }
    }
    fighter->injectOn=inject;
    BtlInput_BuildMaskTable(fighter);
    BtlInput_BuildMaskTable(hidden);
}
s32 TagFusion_SwapRemaining(s32 actor){
    s32 a=TagFusion_ViewActor(actor);
    if(!sFusionControl||!TagFusion_Busy(a)||sFusion[a].state!=F_FUSED)return -1;
    if(!fusion_can_swap(a,sFusion[a].peer))return -1;
    const TagFusionSlot *slot=&sFusion[a];
    s32 remaining=fusion_swap_interval(slot)-slot->swapTicks;
    return slot->total&&remaining>=slot->ticks-1?-1:remaining;
}
s32 TagFusion_SwapInterval(s32 actor){
    s32 a=TagFusion_ViewActor(actor);
    return TagFusion_Busy(a)?fusion_swap_interval(&sFusion[a]):0;
}
/* Re-evaluate the risk until the native split can start. Recovery, a control
 * handoff or the damage window expiring releases the CPU's stock reservation. */
static s32 fusion_cpu_wants_split(const TagFusionSlot *slot, const BtlMgrGauge *g) {
    if (slot->splitRequest || (slot->total && slot->ticks <= 1) ||
        slot->separationWait > 0 || slot->splitCost > g->blastMax ||
        g->health <= 0 || g->healthMax <= 0 || !slot->recentDamage ||
        sFusionClock - slot->damageWindowStart >= F_CPU_SPLIT_DAMAGE_WINDOW)
        return 0;
    const s64 hpPercent = (s64)g->health * 100;
    return hpPercent < (s64)g->healthMax * F_CPU_SPLIT_HEALTH_PERCENT &&
        (hpPercent <= (s64)g->healthMax * F_CPU_SPLIT_CRITICAL_PERCENT ||
         (s64)slot->recentDamage * 2 >= g->health);
}

s32 TagFusion_CpuReservingSplitStocks(s32 actor){
    if(!TagFusion_IsFusedBody(actor))return 0;
    const TagFusionSlot *s=&sFusion[actor];
    if (BattleSide_GetControl(s->controller) != BTL_CONTROL_CPU)
        return 0;
    return s->splitAccepted || fusion_cpu_wants_split(s, &BtlMember_GetActive(BtlChar_Get(actor))->gauge);
}
s32 TagFusion_ShouldChargeForSplit(s32 actor){
    if(!TagFusion_CpuReservingSplitStocks(actor))return 0;
    const TagFusionSlot *s=&sFusion[actor];
    BtlMgrChr *c=BtlChar_Get(actor);
    const BtlMgrGauge *g=&BtlMember_GetActive(c)->gauge;
    const s32 action=BtlAct_GetCurrent(c);
    extern s32 BtlParam_GetUnk0(BtlMgrChr *);
    extern s32 BtlMove_IsBlastIncoming(BtlMgrChr *,s32,s32,s32,f32);
    /* Blast Stock grows on the regular gauge tick. Stop charging at full Ki,
     * where the native charge can spend a stock on MAX Power. */
    return g->health>0&&g->blast+fusion_split_stock_credit(s,c)<s->splitCost&&g->ki<g->kiMax&&
           !(BtlParam_GetUnk0(c)&0x80)&&!BtlChar_TestFlag(c,6)&&!BtlChar_TestFlag(c,0x98)&&
           (action==0x37||fusion_idle(actor))&&!fusion_cinematic()&&fusion_cpu_safe(actor)&&
           !BtlMove_IsBlastIncoming(c,1,1,1,90.0f);
}
s32 TagFusion_PrepareCpuInput(s32 actor){
    extern void BtlAi_TagRescueInput(s32,f32 *,s32,s32);
    if(!sFusionPrepEnabled||!TagFusion_Busy(actor))return 0;
    TagFusionSlot *s=&sFusion[actor];
    if(s->state!=F_INVITE||!s->accepted||!fusion_valid(s->peer)||
       BtlCharApi_GetHp(actor)<=0||BtlCharApi_GetHp(s->peer)<=0)return 0;
    s32 requester=s->index>=0?actor:s->peer;
    s32 partner=sFusion[requester].peer;
    s32 recipe=sFusion[requester].index;
    if(!fusion_idle(actor)||!fusion_idle(s->peer)||
       !fusion_compatible(requester,partner,recipe)||!fusion_cpu_safe(actor))return 0;
    f32 goal[4];BtlCharApi_GetBasePos(BattleSide_GetObjId(s->peer),goal);
    BtlAi_TagRescueInput(actor,goal,fusion_distance(actor,s->peer)<=(f32)sFusionRadius*sFusionRadius,0);
    return 1;
}
static void fusion_separate(s32 a){
    BtlMgrChr *c=BtlChar_Get(a);BtlMgrGauge *g=&BtlMember_GetActive(c)->gauge;
    TagFusionSlot *s=&sFusion[a],*p=&sFusion[s->peer];
    /* Damage and healing belong to the fused body. KO still restores both as KO. */
    F32_Event(&s->hp,s->lastHealth,g->health);
    s->health=s->hp.knockedOut?0:s->original.gauge.health;
    p->health=s->hp.knockedOut?0:p->original.gauge.health;
    s32 remaining;
    /* Spend/gain resources proportionally to original capacities. The
     * partner's stored gauge is part of the pool, never a free refill. */
    remaining=fusion_clamp(g->ki,g->kiMax)+p->original.gauge.ki;
    fusion_distribute(remaining,s->original.gauge.ki,p->original.gauge.ki,s->original.gauge.kiMax,p->original.gauge.kiMax,&s->ki,&p->ki);
    remaining=fusion_clamp(g->blast,g->blastMax)+p->original.gauge.blast;
    fusion_distribute(remaining,s->original.gauge.blast,p->original.gauge.blast,s->original.gauge.blastMax,p->original.gauge.blastMax,&s->blast,&p->blast);
    s->state=F_SEPARATE;BtlAct_ClearQueue(c);BtlAct_Request(c,0x103);
}
static s32 fusion_preparation_ticks(s32 actor,s32 index){
    return 30*(BtlParam_GetUnkB1(BtlChar_Get(actor),index)==2?sFusionPotaraPrep:sFusionPrep);
}
/* Use simulation cut state for every actor, not the local player's view. */
static s32 fusion_cinematic(void){
    extern s32 ChrCam_IsCutActive(void *);
    for(s32 a=0;a<TagBattle_Count();++a)
        if(TagBattle_Preparing(a)||ChrCam_IsCutActive(BtlChar_Get(a)))return 1;
    return 0;
}
void TagFusion_Update(void){
    s32 a;if(!TagFusion_Local()||!TagFusion_Ticking())return;
    s32 cinematic=fusion_cinematic();
    ++sFusionClock;
    for(a=0;a<TagBattle_Count();++a){
        TagFusionSlot *s=&sFusion[a];s32 b=s->peer;
        if(s->state==F_PARTNER){fusion_hold_partner(a);continue;}
        if(s->state==F_INVITE&&s->index>=0){
            if(!fusion_valid(b)||BtlCharApi_GetHp(a)<=0||BtlCharApi_GetHp(b)<=0||!TagBattle_Allied(a,b)||
               BtlMember_GetActive(BtlChar_Get(a))->chara!=s->requestChara){
                fusion_replace_unavailable_partner(a);continue;
            }
            BtlMgrChr *partner=BtlChar_Get(b);
            const s32 form=BtlMember_GetActive(partner)->chara;
            if(form!=s->partnerChara&&form!=s->partnerForm){
                fusion_replace_unavailable_partner(a);continue;
            }
            if(!s->accepted){
                if(s->partnerForm<0||
                   (BattleSide_GetControl(b)!=BTL_CONTROL_CPU&&!fusion_compatible(a,b,s->index))){
                    fusion_feedback(a,5);fusion_cancel(a);continue;
                }
                if(BattleSide_GetControl(b)==BTL_CONTROL_CPU||sFusion[b].press){
                    s->accepted=sFusion[b].accepted=1;s->prepare=0;s->cancelArmed=sFusion[b].cancelArmed=0;fusion_feedback(a,2);
                }
            }
            if(s->accepted){
                if(form!=s->partnerForm){
                    if(BattleSide_GetControl(b)!=BTL_CONTROL_CPU||!TagBattle_AllowsTransformation(b)){
                        fusion_feedback(a,5);fusion_cancel(a);continue;
                    }
                    if(!TagBattle_IsActorLoading(b)&&fusion_idle(b)&&fusion_cpu_safe(b)){
                        for(s32 slot=0;slot<4;++slot)if(BtlParam_GetSlotId(partner,slot)==s->partnerForm){
                            if(BtlAct_CanTransform(partner,slot,1,!BtlChar_TestFlag(partner,0x10F))&&
                               BtlAct_QueueTransform(partner,slot))
                                BtlAct_Request(partner,BtlAct_GetQueued(partner));
                            break;
                        }
                    }
                    continue;
                }
                s32 ready=fusion_idle(a)&&fusion_idle(b)&&fusion_compatible(a,b,s->index);
                if(!sFusionPrepEnabled){if(ready)fusion_begin(a,b);}
                else if(F32_Prepare(&s->prepare,1,ready&&fusion_preparation_ready(a,b),
                                    fusion_preparation_ticks(a,s->index)))fusion_begin(a,b);
            }
        }else if(s->state==F_NATIVE){
            BtlMgrChr *c=BtlChar_Get(a);
            if(BtlMember_GetActive(c)->chara==s->result&&BtlAct_GetCurrent(c)!=0xF1&&BtlAct_GetCurrent(c)!=0xF2){
                c->members[1]=s->shadow;c->memberCount=s->originalCount;s->state=F_FUSED;
                if(s->controller==b){
                    c->pad=sFusion[b].pad;BtlChar_Get(b)->pad=s->pad;
                    c->injectOn=sFusion[b].inject;
                    s->consume=sFusion[b].consume;
                    sFusion[b].consume=0;
                    BtlInput_BuildMaskTable(c);BtlInput_BuildMaskTable(BtlChar_Get(b));
                }
                if(getenv("BT4_RENDER_TEST"))fprintf(stderr,"tag fusion: playable actor=%d partner=%d controller=%d pad=%d ticks=%d\n",a,b,s->controller,c->pad,s->ticks);
            }else{
                /* A hit can win native action arbitration on the same tick
                 * as consent. Release the reserved ally if the fusion never
                 * enters its native action or loader, preserving actual damage. */
                s32 action=BtlAct_GetCurrent(c);
                if(action==0xF1||action==0xF2||TagBattle_IsActorLoading(a))s->startup=0;
                else if(++s->startup>=3){
                    TagFusionSlot *partner=&sFusion[b];
                    c->members[1]=s->shadow;c->memberCount=s->originalCount;
                    if(BtlAct_GetQueued(c)==0xF1||BtlAct_GetQueued(c)==0xF2)BtlAct_ClearQueue(c);
                    partner->health=partner->original.gauge.health;
                    partner->ki=partner->original.gauge.ki;partner->blast=partner->original.gauge.blast;
                    fusion_restore(b);BtlAct_Request(BtlChar_Get(b),0xB);
                    memset(partner,0,sizeof(*partner));memset(s,0,sizeof(*s));
                    if(getenv("BT4_RENDER_TEST"))fprintf(stderr,"tag fusion: interrupted start released actors=%d,%d\n",a,b);
                }
            }
        }else if(s->state==F_FUSED){
            BtlMgrChr *c=BtlChar_Get(a);
            F32_Event(&s->hp,s->lastHealth,BtlMember_GetActive(c)->gauge.health);
            s->lastHealth=BtlMember_GetActive(c)->gauge.health;
            if(s->hp.knockedOut||s->lastHealth<=0){
                extern f32 BtlAct_GetHeight(BtlMgrChr *);
                f32 height=BtlAct_GetHeight(c);
                if(BtlAct_GetCurrent(c)==0xD8&&height>=-1.0f&&height<=1.0f&&
                   TagBattle_Pair(a)<0&&!BtlChar_IsFrozen(c)&&!TagBattle_IsActorLoading(a)){
                    if(++s->koSettled>=3)fusion_separate(a);
                }else s->koSettled=0;
                continue;
            }
            if(!cinematic){
                if(s->handoffWait>0)--s->handoffWait;
                if(sFusion[b].handoffWait>0)--sFusion[b].handoffWait;
                if(s->separationWait>0)--s->separationWait;
                if(sFusion[b].separationWait>0)--sFusion[b].separationWait;
            }
            if(!cinematic&&s->press!=3&&fusion_can_swap(a,b)){
                s32 interval=fusion_swap_interval(s);
                if(s->swapTicks<interval)++s->swapTicks;
                /* Hand off input without waiting for the outgoing player's action to end. */
                if(s->swapTicks>=interval&&BtlMember_GetActive(c)->gauge.health>0&&(!s->total||s->ticks>1)){
                    fusion_handoff(a,b);
                }
            }
            if(s->splitRequest&&--s->splitTimeout<=0){
                fusion_feedback(s->splitRequest-1,4);fusion_close_offer(s);
            }
            if(!BtlChar_TestFlag(c,6))s->sparkingStock=0;
            BtlMgrGauge *g=&BtlMember_GetActive(c)->gauge;
            const s32 due=BtlUtil_Max(s->splitCost-fusion_split_stock_credit(s,c),0);
            extern s32 BtlMove_IsBlastIncoming(BtlMgrChr *,s32,s32,s32,f32);
            const s32 strategicSplit = !s->splitAccepted && !cinematic &&
                BattleSide_GetControl(s->controller) == BTL_CONTROL_CPU &&
                g->blast >= due && fusion_cpu_wants_split(s,g) && fusion_stationary(a) &&
                fusion_cpu_safe(a) && !BtlMove_IsBlastIncoming(c,1,1,1,90.0f);
            if(!cinematic&&(s->splitAccepted||strategicSplit)&&!TagBattle_IsActorLoading(a)&&g->blast>=due){
                g->blast-=due;
                s->sparkingStock=0;
                s->press=2;
            }
            if(!cinematic&&s->ticks>0)--s->ticks;
            if((s->total&&s->ticks==0)||s->press==2){
                extern void TagBattle_ReleasePair(s32);
                s32 peer=TagBattle_Pair(a);
                if(peer>=0){
                    BtlMgrChr *other=BtlChar_Get(peer);
                    TagBattle_ReleasePair(a);
                    BtlChar_ClearFlag(other,0xB);BtlChar_ClearFlag(other,0xE);
                    BtlMember_ClearQueuedDamage(other);BtlAct_ClearQueue(other);
                    BtlAct_Request(other,BtlMember_GetActive(other)->gauge.health>0?0xB:0xD8);
                }
                fusion_separate(a);
            }
        }
    }
    if(sFusionClock>=120 && sFusionClock%3==0 && !fusion_streaming() && fusion_test_allows_cpu()){
        a=sFusionClock%F_CPU_INTERVAL/3;
        if(fusion_valid(a)&&BattleSide_GetControl(a)==BTL_CONTROL_CPU)fusion_cpu_try(a);
    }
    fusion_test_after();
}
/* After the native merge, apply the cooperative fusion gauges and selected equipment. */
void TagFusion_AfterModelLoaded(void *fighter){
    BtlMgrChr *c=fighter;TagFusionSlot *s;BtlMgrGauge *g;
    if(!fusion_valid(c->side))return;s=&sFusion[c->side];
    if(s->state!=F_NATIVE&&s->state!=F_FUSED)return;
    if(s->state==F_NATIVE&&BtlMember_GetActive(c)->chara!=s->result)return;
    g=&BtlMember_GetActive(c)->gauge;
    if(s->state==F_NATIVE&&s->hp.base==0){
        TagFusionSlot *p=&sFusion[s->peer];const TagHealthRule *x=TagBattle_HealthRule(c->side),*y=TagBattle_HealthRule(s->peer);
        s32 native;
        BtlMgrMember *member=BtlMember_GetActive(c);
        s32 source=Port_TagOption("tag_fusion_potara",0);
        if(source>=1&&source<=3){
            extern const BattleItemSet *TagBattle_GetFusionCustom(s32,s32);
            extern void BtlMember_ApplyItems(BattleMember *),BtlMember_ClampBonus(BattleMember *,s32);
            const BattleItemSet *items=TagBattle_GetFusionCustom(member->chara,source-1);
            BattleMember equipped;
            memset(&equipped,0,sizeof(equipped));
            equipped.chara=member->chara;
            if(TagBattle_Network()){
                extern const u16 *Port_TagFusionItems(s32);
                const u16 *shared=Port_TagFusionItems(member->chara);
                if(shared)memcpy(equipped.items.id,shared,sizeof(equipped.items.id));
                if(getenv("BT4_RENDER_TEST")&&getenv("BT4_TAG_POTARA_FIXTURE"))
                    fprintf(stderr,"fusion potara source=%d item=%u fighter=%d\n",source,equipped.items.id[0],member->chara);
            }else if(items)equipped.items=*items;
            BtlMember_ApplyItems(&equipped);
            BtlMember_ClampBonus(&equipped,1);
            memcpy(member->ability,equipped.ability,sizeof(member->ability));
            memcpy(member->bonus,equipped.bonus+1,sizeof(member->bonus));
            member->aiType=equipped.aiType;
        }else{
            memcpy(member->ability,s->original.ability,sizeof(member->ability));
            memcpy(member->bonus,s->original.bonus,sizeof(member->bonus));
        }
        native=BtlMember_NativeMaximum(c,c->curMember);
        double mx=x&&x->maximum>0 ? (double)s->original.gauge.healthMax/s->multiplierNative :
                  x&&x->multiplier>1 ? x->multiplier : 1;
        double my=y&&y->maximum>0 ? (double)p->original.gauge.healthMax/p->multiplierNative :
                  y&&y->multiplier>1 ? y->multiplier : 1;
        s->maxPreset=(x&&x->maximum>=F32_MAX_PRESET)||(y&&y->maximum>=F32_MAX_PRESET);
        double multiplier=(mx+my)*0.5;
        s->maximum=F32_AssignedMaximum(native,multiplier,s->maxPreset);
        s->multiplierNative=native;
        s->multiplierBase=s->maximum;
        /* Preserve the configured half steps even if an unusually large
         * native gauge hits the hard cap. MAX uses the assigned HP ratio. */
        if(!s->maxPreset && (!x||!x->maximum) && (!y||!y->maximum)){
            s->multiplierBase=(x&&x->multiplier>1?x->multiplier:1)+(y&&y->multiplier>1?y->multiplier:1);
            s->multiplierNative=2;
        }
        if(s->maxPreset)multiplier=(double)s->maximum/native;
        s->health=F32_BeginDynamic(&s->hp,s->original.gauge.health,s->original.gauge.healthMax,
            p->original.gauge.health,p->original.gauge.healthMax,s->maximum,multiplier);
    }else if(BtlAct_GetCurrent(c)>=0xEC&&BtlAct_GetCurrent(c)<=0xF0){
        s->health=g->health;
        s->maximum=g->healthMax;
        F32_Maximum(&s->hp,s->maximum);
    }
    g->healthMax=s->maximum;g->health=s->health;s->lastHealth=s->health;
    g->ki=fusion_clamp(s->ki,g->kiMax);g->blast=fusion_clamp(s->blast,g->blastMax);g->unk1C=0;
    BtlChar_ClearFlag(c,6);
}
s32 TagFusion_TransformMaximum(s32 actor,s32 native){
    if(!TagFusion_Local()||!fusion_valid(actor))return 0;
    const TagFusionSlot *s=&sFusion[actor];
    if(s->state!=F_FUSED||s->multiplierNative<=0)return 0;
    return F32_AssignedMaximum(native,(double)s->multiplierBase / s->multiplierNative,s->maxPreset);
}
void TagFusion_BeforeModelLoaded(void *fighter){
    BtlMgrChr *c=fighter;TagFusionSlot *s;BtlMgrGauge *g;
    if(!fusion_valid(c->side))return;s=&sFusion[c->side];
    g=&BtlMember_GetActive(c)->gauge;
    if(s->state==F_NATIVE&&s->hp.base==0){
        /* At the actual native model-commit callback, before the native merge
         * overwrites the requester. The reserved partner's sealed snapshot is
         * held outside its temporarily hidden/zero-HP world body. */
        if(BtlMember_GetActive(c)->chara==s->original.chara){
            s->original.gauge.health=g->health;s->original.gauge.healthMax=g->healthMax;
        }
        return;
    }
    if(s->state!=F_FUSED&&s->state!=F_NATIVE)return;
    F32_Event(&s->hp,s->lastHealth,g->health);s->health=g->health;s->maximum=g->healthMax;s->ki=g->ki;s->blast=g->blast;
}
static void fusion_restore(s32 a){
    BtlMgrChr *c=BtlChar_Get(a);TagFusionSlot *s=&sFusion[a];BtlMgrMember *m=BtlMember_GetActive(c);s32 bit;
    *m=s->original;m->gauge.health=fusion_clamp(s->health,m->gauge.healthMax);
    m->gauge.ki=fusion_clamp(s->ki,m->gauge.kiMax);m->gauge.blast=fusion_clamp(s->blast,m->gauge.blastMax);
    m->gauge.unk1C=0;m->gauge.lowHealth=m->gauge.health<10000;
    c->pad=s->pad;c->injectOn=s->inject;BtlInput_BuildMaskTable(c);
    c->freeze=c->freezeNext=c->freezeDelay=0;BtlChar_ClearFlag(c,6);BtlChar_ClearFlag(c,0xB);
    BtlChar_ClearFlag(c,0x136);BtlChar_ClearFlag(c,0x125);BtlMember_ClearQueuedDamage(c);
    for(bit=0x42;bit<=0x46;++bit)BtlChar_ClearFlag(c,bit);
}
static void fusion_place_partner(s32 actor,s32 partner){
    extern f32 BtlCharApi_GetRadius(s32),BtlStage_GetRadius(void),Mathf_Sin(f32),Mathf_Cos(f32);
    extern s32 BtlStage_FindZoneNear(s32,f32 *),StgCol_TraceSegment(void *);
    extern void BtlChar_Place(BtlMgrChr *,f32 *,f32 *,s32);
    BtlMgrChr *c=BtlChar_Get(actor);f32 pos[4],rot[4],radius,limit; s32 i;
    struct {f32 from[4],to[4];} seg;
    memcpy(pos,&c->pose,16);memcpy(rot,(u8*)&c->pose+16,16);
    radius=BtlCharApi_GetRadius(BattleSide_GetObjId(actor))+BtlCharApi_GetRadius(BattleSide_GetObjId(partner))+8;
    if(radius<24)radius=24;
    limit=BtlStage_GetRadius()-BtlCharApi_GetRadius(BattleSide_GetObjId(partner))-4;
    for(i=0;i<8;++i){f32 angle=rot[1]+1.5707963f+i*.78539816f;
        memcpy(seg.from,pos,16);memcpy(seg.to,pos,16);
        seg.to[0]+=Mathf_Sin(angle)*radius;seg.to[2]+=Mathf_Cos(angle)*radius;
        if(seg.to[0]*seg.to[0]+seg.to[2]*seg.to[2]>limit*limit||StgCol_TraceSegment(&seg))continue;
        BtlChar_Place(BtlChar_Get(partner),seg.to,rot,BtlStage_FindZoneNear(-1,seg.to));return;
    }
    /* If no safe nearby position is found, retain the partner's previous
     * valid placement instead of teleporting through stage geometry. */
}
void TagFusion_Action(void *fighter,s32 phase){
    BtlMgrChr *c=fighter;TagFusionSlot *s=&sFusion[c->side];s32 bit;
    if(phase==0){BtlChar_SavePlacement(c);BtlMember_ClearQueuedDamage(c);BtlChar_ClearFlag(c,6);BtlChar_ClearFlag(c,0x125);}
    if(phase==1){
        if(s->state==F_SEPARATE){
            BtlAct_SetFormCurrent(c);c->newChara=s->original.chara;c->newCostume=s->original.costume;c->new20=s->original.gauge.unk20;
            /* Restore the fighter's model, animations, moves and voice bank.
             * Loading a costume alone leaves the merged fighter's tables bound. */
            if(BtlChange_TryRequestChara(c->side,c->newChara,c->newCostume,c->new20,
                                        c->newChara,c->newChara,c->newChara))
                s->state=F_LOADING;
        }else if(s->state==F_LOADING&&BtlChange_IsLoadedFor(c->side)){
            BtlChange_SetReady(c->side);BtlAnim_Request(c,0,0);s->state=F_READY;
        }else if(s->state==F_LOADED){BtlChange_SetDone(c->side);s->state=F_DONE;
        }else if(s->state==F_DONE){BtlChar_SetFlag(c,0xF5);BtlChar_SetFlag(c,0x55);BtlAct_Request(c,s->health>0?0xB:0xD8);}
        for(bit=0x42;bit<=0x46;++bit)BtlChar_SetFlag(c,bit);
        BtlChar_SetFlag(c,0x136);BtlChar_SetFlag(c,0xBB);BtlChar_SetFlag(c,0x128);
    }
    if(phase==3&&s->state==F_DONE){
        s32 b=s->peer;BtlMgrChr *other=BtlChar_Get(b);
        fusion_restore(b);BtlAct_ClearQueue(other);BtlAct_Request(other,sFusion[b].health>0?0xB:0xD8);
        fusion_place_partner(c->side,b);
        sCpuNextInvite[c->side]=sCpuNextInvite[b]=sFusionClock+F_CPU_AFTER_FUSION;
        memset(&sFusion[b],0,sizeof(sFusion[b]));memset(s,0,sizeof(*s));
        if(getenv("BT4_RENDER_TEST"))fprintf(stderr,"tag fusion: separated actors=%d,%d\n",c->side,b);
    }
}
s32 TagFusion_OnModelLoaded(void *fighter){
    BtlMgrChr *c=fighter;TagFusionSlot *s;
    if(!fusion_valid(c->side)||(s=&sFusion[c->side])->state!=F_READY||BtlAct_GetCurrent(c)!=0x103)return 0;
    fusion_restore(c->side);BtlObj_BindCommonTables(BtlChar_GetObj(c));
    BtlMember_LoadParams(c,c->curMember,0,0,0);
    /* The original equipment-derived limits and per-slot HP are authoritative. */
    fusion_restore(c->side);s->state=F_LOADED;return 1;
}
s32 TagFusion_Hud(s32 a,s32 *other,s32 *ticks,s32 *total){
    TagFusionSlot *s;if(!TagFusion_Busy(a))return 0;s=&sFusion[a];
    *other=s->peer;*ticks=s->ticks;*total=s->total;
    if(s->state==F_INVITE){
        TagFusionSlot *leader=s->index<0?&sFusion[s->peer]:s;
        if(leader->accepted){*total=fusion_preparation_ticks(s->index<0?s->peer:a,leader->index);*ticks=*total-leader->prepare;}
        else if(s->index<0)*ticks=sFusion[s->peer].ticks;
        return s->accepted?5:s->index<0?2:1;
    }
    if(s->state==F_PARTNER){s=&sFusion[s->peer];*ticks=s->ticks;*total=s->total;return 4;}
    return s->state==F_FUSED?3:0;
}
s32 TagFusion_Preparation(s32 actor,s32 *ticks,s32 *total,s32 *running){
    TagFusionSlot *s; s32 a,b;
    if(!sFusionPrepEnabled||!TagFusion_Busy(actor)||sFusion[actor].state!=F_INVITE||!sFusion[actor].accepted)return 0;
    a=sFusion[actor].index<0?sFusion[actor].peer:actor;s=&sFusion[a];b=s->peer;
    if(!fusion_valid(b))return 0;
    *total=fusion_preparation_ticks(a,s->index);*ticks=*total-s->prepare;
    *running=fusion_preparation_ready(a,b)&&fusion_compatible(a,b,s->index);
    return s->prepare>0||*running;
}
/* Read-only local HUD guidance. Consent and the optional preparation gate are
 * already shared; no new network field, target change or movement is needed. */
s32 TagFusion_RadarPartner(s32 actor,s32 *phase){
    s32 peer;
    if(!phase||!sFusionPrepEnabled||!TagFusion_Busy(actor)||
       sFusion[actor].state!=F_INVITE||!sFusion[actor].accepted)return -1;
    peer=sFusion[actor].peer;
    if(!fusion_valid(peer)||!TagBattle_Allied(actor,peer)||
       BtlCharApi_GetHp(actor)<=0||BtlCharApi_GetHp(peer)<=0)return -1;
    *phase=sFusionClock%30;
    return peer;
}
u32 TagFusion_StateHash(u32 h){
    s32 a,k;for(a=0;a<TagBattle_Count();++a){TagFusionSlot *s=&sFusion[a];
        u32 v[]={s->state,s->peer,s->index,s->ticks,s->total,s->controller,s->accepted,s->prepare,s->swapTicks,
            s->cancelHold,s->cancelArmed,s->response,s->splitHold,s->splitRequest,s->splitReply,s->splitTimeout,s->koSettled,s->splitCost,s->splitAccepted,s->sparkingStock,s->handoffHold,s->handoffNext,s->handoffWait,s->separationWait,s->handoffCooldown,s->offerKind,sChoiceOpenHold[a],sChoiceTap[a],sChoiceArmed[a],sChoiceLatch[a],s->requestChara,s->partnerChara,s->partnerForm,s->automaticPartner,s->lastHealth,s->maximum,s->multiplierBase,s->multiplierNative,s->maxPreset,sChoiceMode[a],sChoiceFocus[a],sChoicePartners[a],sChoiceRecipe[a],
            s->recentDamage,s->damageWindowStart,s->original.gauge.health,s->original.gauge.healthMax,s->hp.maximum[0],s->hp.maximum[1],s->hp.hp[0],s->hp.hp[1],s->hp.base,s->hp.initialMaximum,s->hp.currentMaximum,s->hp.knockedOut,
            (u32)s->hp.buffer,(u32)((u64)s->hp.buffer>>32),(u32)s->hp.damage,(u32)((u64)s->hp.damage>>32)};
        for(k=0;k<sizeof(v)/sizeof(v[0]);++k)h=(h^v[k])*16777619u;
    }return h;
}

#include "tag_team_hp37_audit.inc"
#include "tag_team_preparation39_audit.inc"
/* Explicitly assisted native-engine fixture; never called in normal gameplay. */
static void fusion_engine35(void){
    static s32 tick,invited,seen,damaged,splitAt; s32 i,index=-1;
    if(!getenv("BT4_RENDER_TEST")||!getenv("BT4_CUSTOM35_ENGINE")||!BtlSeq_IsFighting())return;
    if(getenv("BT4_PREP39_TEST")){fusion_engine39();return;}
    if(getenv("BT4_HP37_CASE")){fusion_hp37();return;}
    ++tick;
    if(tick==15){
        for(i=0;i<TagBattle_Count();++i){BtlMgrChr*c=BtlChar_Get(i);BtlMgrGauge*g=&BtlMember_GetActive(c)->gauge;
            g->health=g->healthMax=50000;g->ki=65000;g->blast=g->blastMax=500000;c->unk1300=1;
        }
        BtlMember_GetActive(BtlChar_Get(0))->gauge.health=30000;
        BtlMember_GetActive(BtlChar_Get(2))->gauge.health=20000;
    }


    if(getenv("BT4_KID_BUU63")){
        extern s32 BtlAct_GetTechniqueAction(BtlMgrChr *,s32),BtlSuper_GetType(BtlMgrChr *,s32);
        extern s32 BtlAct_GetCurrentClass(BtlMgrChr *),BtlChar_IsFrozen(BtlMgrChr *);
        extern s32 BtlHit_CheckRepel(BtlMgrChr *,BtlMgrChr *),BtlAnim_GetId(BtlMgrChr *);
        static s32 start,beamFrames;
        BtlMgrChr *c=BtlChar_Get(0);
        if(tick>30&&!start&&fusion_idle(0)){
            s32 id=BtlMember_GetActive(c)->chara, action=BtlAct_GetTechniqueAction(c,2);
            fprintf(stderr,"Kid Buu probe: id=%d slot2 type=%d action=%x; slot3 type=%d\n",id,BtlSuper_GetType(c,2),action,BtlSuper_GetType(c,3));
            if(id!=117)exit(71);
            BtlAct_Request(c,action);start=tick;
        }
        if(start&&BtlAct_GetCurrent(c)==BtlAct_GetTechniqueAction(c,2)){
            s32 flags=0;for(s32 i=0;i<5;i++)if(BtlChar_TestFlag(c,0x42+i))flags|=1<<i;
            if(!(beamFrames++%5))fprintf(stderr,"Kid Buu beam: frame=%d class=%d frozen=%d guard=%x protectionAA=%d\n",beamFrames,BtlAct_GetCurrentClass(c),BtlChar_IsFrozen(c),flags,BtlChar_TestFlag(c,0xAA));
            hp37_check("Kid Buu Kamehameha does not repel a melee hit",!BtlHit_CheckRepel(BtlChar_Get(1),c));
            if(BtlAnim_GetId(c)==0x107){fprintf(stderr,"Kid Buu charge and firing vulnerability PASS\n");exit(0);}
        }
        if(tick>400)exit(72);
        return;
    }
    if(getenv("BT4_RADIAL37_HOLD")){
        static s32 start,source,blast,ki;Pad*p=&gPad[0];
        if(!start&&tick>=30&&fusion_idle(0)){start=tick;source=BtlMember_GetActive(BtlChar_Get(0))->chara;blast=BtlMember_GetActive(BtlChar_Get(0))->gauge.blast;ki=BtlMember_GetActive(BtlChar_Get(0))->gauge.ki;}
        if(!start)return;s32 n=tick-start;
        p->data[17]&=~0x80;p->held=p->pressed=p->gameHeld=p->gamePressed=0;p->right[0]=p->right[1]=p->gameRight[0]=p->gameRight[1]=0;
        if(n<=28||n==33){p->held=PAD_R3;p->gameHeld=PADG_R3;}
        if(n==0||n==33){p->pressed=PAD_R3;p->gamePressed=PADG_R3;}
        if(n<=14)p->right[0]=p->gameRight[0]=-.9f;
        if(n==16){s32 armed;hp37_check("R3_held16frames_opens_only",BtlModern36_Wheel(0,&armed)==1&&BtlMember_GetActive(BtlChar_Get(0))->chara==source&&!sFusion[0].state);hp37_check("no_native_cost_leak",BtlMember_GetActive(BtlChar_Get(0))->gauge.blast==blast&&BtlMember_GetActive(BtlChar_Get(0))->gauge.ki>=ki);}
        if(n==18){p->held|=PAD_L3;p->pressed|=PAD_L3;p->gameHeld|=PADG_L3;p->gamePressed|=PADG_L3;}
        if(n==20){s32 armed;hp37_check("held_R3_L3_tabs_without_native_switch",BtlModern36_Wheel(0,&armed)==2&&BtlChar_Get(0)->curMember==0);p->held|=PAD_CIRCLE;p->pressed|=PAD_CIRCLE;p->gameHeld|=PADG_CIRCLE;p->gamePressed|=PADG_CIRCLE;}
        if(n==25){s32 armed;hp37_check("held_R3_after_cancel_does_not_reopen",!BtlModern36_Wheel(0,&armed));}
        if(n==35){s32 armed;hp37_check("release_then_R3_reopens",BtlModern36_Wheel(0,&armed)==1);fprintf(stderr,"hp37 held R3 native result PASS\n");exit(0);}
        return;
    }
    if(getenv("BT4_CLASSIC60")){
        static s32 start,dir=-1,expected=-1;Pad *p=&gPad[0];BtlMgrChr *c=BtlChar_Get(0);
        if(!start&&tick>=40&&fusion_idle(0)){
            start=tick;
            for(s32 i=0;i<4;i++)if(BtlAct_CanTransform(c,i,1,1)){
                dir=i;expected=BtlParam_GetSlotId(c,i);break;
            }
            if(dir<0)exit(61);
        }
        if(!start)return;
        s32 n=tick-start,armed;
        if(BtlModern36_Wheel(0,&armed))exit(62);
        if(n<=5){
            const u32 directions[]={PAD_LEFT,PAD_UP,PAD_RIGHT,PAD_DOWN};
            p->held=directions[dir]|(n<5?PAD_R3:0);
            p->pressed=n==0?p->held:0;
        }
        if(n>5&&BtlMember_GetActive(c)->chara==expected&&fusion_idle(0)){
            fprintf(stderr,"custom60 Classic native transformation=PASS\n");exit(0);
        }
        if(n>500)exit(63);
        return;
    }
    if(getenv("BT4_RADIAL36_TEST")){
        static s32 start,source,chosen=-1,expected=-1,opened,closed;
        Pad*p=&gPad[0];
        if(!start&&tick>=30&&fusion_idle(0)){
            start=tick;source=BtlMember_GetActive(BtlChar_Get(0))->chara;
        }
        if(!start)return;
        s32 n=tick-start;
        p->data[17]&=~0x80;p->held=p->pressed=p->gameHeld=p->gamePressed=0;p->right[0]=p->right[1]=p->gameRight[0]=p->gameRight[1]=0;
        if(n==0||n==5||n==21||n==24)p->held=p->pressed=PAD_R3;
        if(n>=7&&n<19){p->held=PAD_R3;if(n==7)p->pressed=PAD_R3;}
        if(n>=1&&n<=3)p->held=PAD_LEFT;
        if(n==3){s32 armed;opened=BtlModern36_Wheel(0,&armed)==1&&!armed;
            hp37_check("tap_opens_transformations",opened);}
        if(n==6){s32 armed;hp37_check("R3_closes_transformations",!BtlModern36_Wheel(0,&armed));}
        if(n==20){s32 armed;hp37_check("hold_opens_fusions",BtlModern36_Wheel(0,&armed)==2);}
        if(n==23){s32 armed;closed=!BtlModern36_Wheel(0,&armed);hp37_check("R3_closes_fusions",closed);}
        if(n==28){s32 partner,cost,available;
            for(s32 d=0;d<4;d++)if(BtlModern36_Entry(0,d,&expected,&partner,&cost,&available)&&available){chosen=d;break;}
            if(chosen<0){fprintf(stderr,"radial36 no legal native transform in fixture\n");exit(14);}
            fprintf(stderr,"radial36 native_choice direction=%d from=%d result=%d cost=%d\n",chosen,source,expected,cost);
        }
        if((n==28||n==30)&&chosen>=0){
            const u32 direction[]={PAD_LEFT,PAD_UP,PAD_RIGHT,PAD_DOWN};
            p->held=p->pressed=direction[chosen];
        }
        if(n>28&&chosen>=0&&BtlMember_GetActive(BtlChar_Get(0))->chara==expected&&fusion_idle(0)){
            fprintf(stderr,"radial36 actual_native_transformation=PASS actor=0 chara=%d hp=%d/%d\n",expected,BtlCharApi_GetHp(0),BtlCharApi_GetHpMax(0));exit(0);
        }
        if(n>500){fprintf(stderr,"radial36 transform incomplete action=%x requested=%x chara=%d expected=%d\n",BtlAct_GetCurrent(BtlChar_Get(0)),BtlAct_GetRequested(BtlChar_Get(0)),BtlMember_GetActive(BtlChar_Get(0))->chara,expected);exit(15);}
        return;
    }
    if(getenv("BT4_CUSTOM35_CHOICE")){
        if(tick==20){gPad[0].held=gPad[0].pressed=PAD_L3|PAD_DOWN;gPad[0].gameHeld=gPad[0].gamePressed=PADG_L3|PADG_DOWN;}
        if(tick==24){extern void Port_TagUiCapture(s32);Port_TagUiCapture(36);}
        if(tick==34){s32 focus,count,mode=TagFusion_Choice(0,&focus,&count);
            fprintf(stderr,"custom35 choice: mode=%d rows=%d current_first=%d\n",mode,count,focus==0);exit(mode==1&&count>1&&focus==0?0:7);}
        return;
    }
    if(tick>=30&&tick<600&&!invited&&fusion_idle(0)&&fusion_idle(2)){
        for(i=0;i<3;++i)if(fusion_compatible(0,2,i)){index=i;if(BtlParam_GetUnkB1(BtlChar_Get(0),i)==1)break;}
        fprintf(stderr,"custom35 engine: actors0/2 allied=%d native_recipe=%d assisted_resources=1\n",TagBattle_Allied(0,2),index);
        if(index>=0){fusion_invite(0,2,index);invited=1;}
    }
    if(getenv("BT4_FUSED_TRANSFORM49")&&sFusion[0].state==F_FUSED){
        static s32 start,choice=-1,result=-1,cutTicks=-1,cutSwap=-1,checked,playTicks=-1;
        Pad *p=TagBattle_SourceCommandPad(0);BtlMgrChr *c=BtlChar_Get(0);
        if(!start&&fusion_idle(0)){start=tick;BtlMgrGauge *g=&BtlMember_GetActive(c)->gauge;g->blast=g->blastMax;}
        if(!start)return;
        s32 n=tick-start;p->held=p->pressed=0;
        if(n==0||n==6||n==8)p->held=p->pressed=PAD_R3;
        if(n==2){
            hp37_check("fused_R3_opens_transform_wheel",sChoiceMode[0]==1&&sChoiceFocus[0]<0);
            for(s32 i=0;i<4;++i){s32 partner,cost,ready;
                if(BtlModern36_Entry(0,i,&result,&partner,&cost,&ready)&&ready){choice=i;break;}
            }
            if(choice<0){fprintf(stderr,"Custom49 fixture: fused character %d has no available transform\n",BtlMember_GetActive(c)->chara);exit(21);}
            const u32 dir[]={PAD_LEFT,PAD_UP,PAD_RIGHT,PAD_DOWN};
            p->held=p->pressed=dir[choice];
        }
        if(n==4||n==11||n==14){
            const u32 dir[]={PAD_LEFT,PAD_UP,PAD_RIGHT,PAD_DOWN};
            p->held=p->pressed=dir[n==4?(choice+2)&3:choice];
        }
        if(n==5)hp37_check("opposite_direction_highlights_opposite_choice",sChoiceFocus[0]==((choice+2)&3));
        if(n==7)hp37_check("R3_closes_with_highlighted_choice",sChoiceMode[0]==0);
        if(n==13)hp37_check("fused_Dpad_selects_without_starting",sChoiceFocus[0]==choice&&BtlMember_GetActive(c)->chara!=result);
        if(n>6&&fusion_cinematic()){
            if(cutTicks<0){cutTicks=sFusion[0].ticks;cutSwap=sFusion[0].swapTicks;}
            else{hp37_check("cinematic_freezes_fusion_and_swap",cutTicks==sFusion[0].ticks&&cutSwap==sFusion[0].swapTicks);checked=1;}
        }
        if(n>6&&BtlMember_GetActive(c)->chara==result&&fusion_idle(0)&&!fusion_cinematic()){
            if(playTicks<0){playTicks=sFusion[0].ticks;return;}
            hp37_check("fusion_clock_resumes_after_cut",checked&&sFusion[0].ticks<playTicks);

            hp37_check("fused_transform_keeps_cooperative_fusion",sFusion[0].state==F_FUSED&&sFusion[2].state==F_PARTNER);
            exit(0);
        }
        return;
    }
    if(getenv("BT4_OFFLINE_HANDOFF57")&&sFusion[0].state==F_FUSED){
        s32 wait=sFusion[0].handoffCooldown;
        fusion_handoff(0,2);
        fusion_offer(0,0,2,2);
        hp37_check("offline_manual_handoff_defaults_to_one_eighth",
            wait==38&&sFusion[0].controller==0&&TagFusion_HandoffWait(0)==wait);
        fusion_handoff(0,2);
        fusion_offer(0,0,2,2);
        hp37_check("offline_manual_handoff_retry_blocked",
            sFusion[0].controller==2&&TagFusion_HandoffWait(0)==wait);
        exit(0);
    }
    if(getenv("BT4_CPU_SWAP44")&&sFusion[0].state==F_FUSED){
        static s32 cpuTurn,observedAt;
        BtlMgrChr *fighter=BtlChar_Get(0);TagFusionSlot *slot=&sFusion[0];
        if((slot->controller==2)==cpuTurn)return;
        s32 other,ticks,total;
        hp37_check("fusion_duration_valid",TagFusion_Hud(0,&other,&ticks,&total)==3&&total>0&&ticks>0);
        hp37_check("same_fused_model",BtlMember_GetActive(fighter)->chara==slot->result);
        if(slot->controller==2&&!cpuTurn){
            hp37_check("cpu_controls_fused_slot",fighter->injectOn&&BattleSide_GetControl(2)==BTL_CONTROL_CPU);
            cpuTurn=1;observedAt=tick;
            extern void Port_TagUiCapture(s32);Port_TagUiCapture(44);
        }
        if(cpuTurn&&slot->controller==0){
            hp37_check("turn_returns_to_original_human_pad",!fighter->injectOn&&fighter->pad==slot->pad&&tick>observedAt);
            fprintf(stderr,"offline CPU swap PASS\n");exit(0);
        }
        return;
    }
    if (getenv("BT4_CPU_STRATEGIC_TEST")) {
        extern s32 BtlMember_Damage(BtlMgrChr *,s32,s32);
        static s32 start, expectedA, expectedB, activated;
        TagFusionSlot *slot = &sFusion[0];
        BtlMgrChr *fighter = BtlChar_Get(0);
        BtlMgrGauge *g = &BtlMember_GetActive(fighter)->gauge;
        if (!start && slot->state == F_FUSED && fusion_idle(0)) {
            start = tick;
            expectedA = slot->original.gauge.health;
            expectedB = sFusion[2].original.gauge.health;
            fusion_test_cpu_place(0, -180.0f);
            for (s32 enemy = 1; enemy < TagBattle_Count(); ++enemy)
                if (!TagBattle_Allied(0, enemy))
                    fusion_test_cpu_place(enemy, 180.0f);
            g->blast = slot->splitCost;
            BtlMember_Damage(fighter, g->health - g->healthMax / 5, 0x1FB);
            hp37_check("strategic_cpu_risk_detected", fusion_cpu_wants_split(slot, g));
            hp37_check("strategic_human_body_ignores_risk", !TagFusion_CpuReservingSplitStocks(0));
        }
        if (start && tick == start + 2) {
            hp37_check("strategic_human_still_fused", slot->state == F_FUSED);
            fusion_handoff(0, 2);
            g->blast = 0;
            hp37_check("strategic_cpu_reserves_missing_stock", TagFusion_CpuReservingSplitStocks(0));
        }
        if (start && tick == start + 4) {
            hp37_check("strategic_cpu_does_not_split_without_stock", slot->state == F_FUSED);
            g->blast = slot->splitCost;
            fighter->freeze = 10;
        }
        if (start && tick == start + 6)
            hp37_check("strategic_cpu_does_not_split_while_frozen", slot->state == F_FUSED);
        if (start && !activated && (slot->state == F_SEPARATE || slot->state == F_LOADING)) {
            hp37_check("strategic_cpu_pays_split_stock", g->blast < slot->splitCost);
            activated = 1;
        }
        if (activated && !TagFusion_Busy(0)) {
            hp37_check("strategic_cpu_restores_original_participants",
                BtlMember_GetActive(fighter)->gauge.health == expectedA &&
                BtlMember_GetActive(BtlChar_Get(2))->gauge.health == expectedB);
            exit(0);
        }
        if (tick >= 1400 || (start && tick >= start + 180))
            exit(38);
        return;
    }
    if(getenv("BT4_CPU_SPLIT42")){
        static s32 start,issued,charged;
        TagFusionSlot *slot=&sFusion[0];
        BtlMgrChr *fighter=BtlChar_Get(0);
        BtlMgrGauge *g=&BtlMember_GetActive(fighter)->gauge;
        if(!start&&slot->state==F_FUSED&&fusion_idle(0)){
            extern void BtlChar_Place(BtlMgrChr *,f32 *,f32 *,s32);
            extern s32 BtlStage_FindZoneNear(s32,f32 *);
            extern f32 BtlStage_GetRadius(void);
            f32 distance=BtlStage_GetRadius()*0.8f,rot[4]={0};
            for(s32 enemy=1;enemy<TagBattle_Count();++enemy)if(!TagBattle_Allied(0,enemy)){
                f32 pos[4]={distance,0,0,0};
                BtlChar_Place(BtlChar_Get(enemy),pos,rot,BtlStage_FindZoneNear(-1,pos));
            }
            fusion_handoff(0,2);
            g->ki=1000;g->blast=0;
            fusion_offer(0,0,2,1);
            hp37_check("cpu_accepted_split_and_reserves_stocks",slot->splitCost>0&&TagFusion_CpuReservingSplitStocks(0));
            start=tick;
        }
        if(start&&slot->state==F_FUSED){
            const s32 elapsed=tick-start;
            if(BtlAct_GetCurrent(fighter)==0x37&&g->ki>2000&&g->blast<slot->splitCost)charged=1;
            if(elapsed==50){
                hp37_check("cpu_used_native_charge_while_waiting_for_stocks",charged);
                hp37_check("native_stocks_grew_during_wait",g->blast>0);
                g->blast=slot->splitCost;issued=1;
            }
            if(elapsed>160)exit(38);
        }
        if(issued&&(TagFusion_Separating(0)||!TagFusion_Busy(0))){
            hp37_check("cpu_split_started_at_full_cost",g->blast<slot->splitCost||!TagFusion_Busy(0));
            exit(0);
        }
        if(tick>1600)exit(38);
        return;
    }
    if(!seen&&sFusion[0].state==F_FUSED){
        BtlMgrGauge*g=&BtlMember_GetActive(BtlChar_Get(0))->gauge;seen=1;splitAt=tick+(getenv("BT4_FUSION_KO48")?10:45);
        fprintf(stderr,"custom35 engine: native fusion actual=%d/%d expected_initial=%d controller=%d\n",g->health,g->healthMax,g->healthMax<50000?g->healthMax:50000,TagFusion_Controller(0));
        if(g->health<1||g->health>g->healthMax||TagFusion_Controller(0)!=0)exit(4);
    }
    if(seen&&!damaged&&tick==splitAt&&getenv("BT4_FUSION_KO48")){
        extern s32 BtlMember_Damage(BtlMgrChr*,s32,s32);
        extern void BtlChar_Place(BtlMgrChr*,f32*,f32*,s32);
        extern s32 BtlStage_FindZoneNear(s32,f32*);
        BtlMgrChr *fighter=BtlChar_Get(0);
        f32 pos[4],rot[4]={0};BtlCharApi_GetBasePos(BattleSide_GetObjId(0),pos);
        pos[1]-=80.f;BtlChar_Place(fighter,pos,rot,BtlStage_FindZoneNear(-1,pos));
        BtlMember_Damage(fighter,BtlMember_GetActive(fighter)->gauge.health,0x1FB);
    }
    if(seen&&!damaged&&tick==splitAt){
        if(getenv("BT4_CUSTOM35_DAMAGE")){
            extern s32 BtlMember_Damage(BtlMgrChr*,s32,s32);extern void BtlMember_AddHealth(BtlMgrChr*,s32);
            BtlMgrGauge*g=&BtlMember_GetActive(BtlChar_Get(0))->gauge;
            BtlMember_Damage(BtlChar_Get(0),g->health/2,0x1FB);BtlMember_AddHealth(BtlChar_Get(0),1000);
        }
        damaged=1;
    }
    if(seen&&!sFusion[0].state&&!sFusion[2].state){
        s32 a=BtlMember_GetActive(BtlChar_Get(0))->gauge.health,b=BtlMember_GetActive(BtlChar_Get(2))->gauge.health;
        fprintf(stderr,"custom35 engine: restored slots0/2 HP=%d/%d pads=%d/%d\n",a,b,BtlChar_Get(0)->pad,BtlChar_Get(2)->pad);
        if(getenv("BT4_FUSION_KO48")){
            extern s32 TagRevive_Hud(s32,s32*,s32*,s32*);
            s32 progress,total,helpers;
            if(a!=0||b!=0)exit(19);
            if(!TagRevive_Hud(0,&progress,&total,&helpers)||!TagRevive_Hud(2,&progress,&total,&helpers))return;
            fprintf(stderr,"fusion48: both original KO slots eligible for independent revive\n");
        }
        /* Other autonomous actors can deal native damage: no fabricated exact-return PASS. */
        fprintf(stderr,"custom35 engine: observed_native_fusion_and_split=PASS exact_hp_qualification=PENDING\n");exit(0);
    }
    if(tick>1600){fprintf(stderr,"custom35 engine: incomplete invited=%d fused=%d state=%d/%d\n",invited,seen,sFusion[0].state,sFusion[2].state);exit(5);}
}
#include "tag_team_fusion_audit.inc"
#endif
