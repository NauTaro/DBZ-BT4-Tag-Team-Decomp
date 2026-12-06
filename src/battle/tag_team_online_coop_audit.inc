/* Hidden loopback regression. Scripted input travels over the actual room
 * transport; setup is applied on identical delivered simulation frames. */
static s32 sCoopAuditClash,sCoopAuditFailed,sCoopAuditPlaced,sCoopAuditJoint,sCoopAuditFusion,sCoopAuditRevived,sCoopAuditIndex=-1,sResponseTarget36=-1;
#include "../../port/include/tag_team.h"
static s32 sCoopDestructNative,sCoopDestructSlot=-1;
static void TagCoop_Check(const char *name,s32 ok){
    fprintf(stderr,"tag online coop check: %s=%s seat=%d\n",name,ok?"PASS":"FAIL",Port_TagSeat());
    if(!ok)sCoopAuditFailed=1;
}
static void TagCoop_Place(s32 a,s32 allied){
    f32 p[4],r[4];BtlStage_GetStartPlace(allied?0:1,(Vec4*)p,(Vec4*)r,0);
    if(a==2)p[0]+=24;else if(a>2)p[0]+=300;
    BtlChar_Place((BtlCtlChr*)BtlChar_Get(a),(Vec4*)p,(Vec4*)r,BtlStage_FindZoneNear(-1,(Vec4*)p));
}
static s32 sAssaultOnlineDamage[2], sAssaultOnlineKi[2];

static s32 TagCoop_AssaultFixture(void) {
    return getenv("BT4_RENDER_TEST") && getenv("BT4_ASSAULT_ONLINE_TEST") &&
           TagBattle_Network() && BtlSeq_IsFighting();
}

static void TagCoop_AssaultSetup(void) {
    const s32 setupAt = getenv("BT4_VOLLEY_ONLINE_TEST") ? 630 : 530;
    if (sTagOnlineFrame != setupAt && sTagOnlineFrame != setupAt + 200) return;
    const s32 attacker = sTagOnlineFrame == setupAt ? 0 : 1;
    const s32 victim = attacker ^ 1;
    TagCoop_Check("assault_two_online_players", !Port_TagCPU(0) && !Port_TagCPU(1));
    Vec4 pos, rot;
    BtlStage_GetStartPlace(0,&pos,&rot,0);
    BtlChar_Place((BtlCtlChr*)BtlChar_Get(attacker),&pos,&rot,BtlStage_FindZoneNear(-1,&pos));
    pos.z += 35.0f;
    BtlChar_Place((BtlCtlChr*)BtlChar_Get(victim),&pos,&rot,BtlStage_FindZoneNear(-1,&pos));
    for (s32 actor=0; actor<2; ++actor) {
        s32 *g=BtlMember_GetActiveGauge(BtlChar_Get(actor));
        g[0]=g[1]=200000;
        g[3]=g[4];
        BtlAct_ClearQueue(BtlChar_Get(actor));
        BtlAct_Request(BtlChar_Get(actor),0xB);
        TagBattle_SetTarget(actor,actor^1);
        BtlChar_SetFlag(BtlChar_Get(actor),5);
    }
    sAssaultOnlineKi[attacker]=BtlSide_GetKi(attacker);
    sAssaultOnlineDamage[attacker]=BtlCharApi_GetHp(victim);
}

static void TagCoop_AssaultAfter(void) {
    const s32 checkAt = getenv("BT4_VOLLEY_ONLINE_TEST") ? 735 : 620;
    if (sTagOnlineFrame != checkAt && sTagOnlineFrame != checkAt + 200) return;
    const s32 attacker = sTagOnlineFrame == checkAt ? 0 : 1;
    TagCoop_Check(attacker ? "guest_assault_hit" : "host_assault_hit",
        BtlCharApi_GetHp(attacker^1)<sAssaultOnlineDamage[attacker]);
    TagCoop_Check(attacker ? "guest_assault_spent_ki" : "host_assault_spent_ki",
        BtlSide_GetKi(attacker)<sAssaultOnlineKi[attacker]);
    if (getenv("BT4_VOLLEY_ONLINE_TEST")) {
        const s32 cost = sAssaultOnlineKi[attacker] - BtlSide_GetKi(attacker);
        const s32 damage = sAssaultOnlineDamage[attacker] - BtlCharApi_GetHp(attacker^1);
        TagCoop_Check("volley_ssj2_roster",BtlCharApi_GetChara(BattleSide_GetObjId(attacker)) == 16);
        TagCoop_Check("volley_native_cost",cost == 40000);
        TagCoop_Check("volley_damage_delivered",damage >= 4000);
        fprintf(stderr,"online volley actor=%d damage=%d cost=%d\n",attacker,damage,cost);
    }
    if (attacker) {
        fprintf(stderr,"tag online coop result: %s seat=%d\n",sCoopAuditFailed?"FAIL":"PASS",Port_TagSeat());
        fflush(NULL);
        exit(sCoopAuditFailed?3:0);
    }
}

static void TagCoop_NetworkSetup(void){
    if (TagCoop_AssaultFixture()) {
        for (s32 i=2;i<TagBattle_Count();++i)
            BtlCharApi_SetInjectedInput(BattleSide_GetObjId(i),0,0,0);
        TagCoop_AssaultSetup();
        return;
    }
    const char *test=getenv("BT4_RENDER_TEST")?getenv("BT4_TAG_COOP_TEST"):NULL;
    if(!test||!TagBattle_Network()||!BtlSeq_IsFighting())return;
    s32 mode=atoi(test);if(mode==4)mode=2;
    for(s32 i=0;i<TagBattle_Count();++i)if(Port_TagCPU(i))BtlCharApi_SetInjectedInput(BattleSide_GetObjId(i),0,0,0);
    if(!sCoopAuditPlaced&&sTagOnlineFrame>=500){
        sCoopAuditPlaced=1;
        TagCoop_Check("human_allies_in_independent_seats",!Port_TagCPU(0)&&!Port_TagCPU(2)&&TagBattle_Allied(0,2));
        if(getenv("BT4_SWAP43")){
            extern s32 Battle_GetTimeLimit(void);
            TagCoop_Check("online_room_90_seconds",Port_TagTime()==1&&Battle_GetTimeLimit()==90);
            TagCoop_Check("host_swap_configuration_reaches_both",Port_TagOption("tag_fusion_control",0)==1&&Port_TagOption("tag_fusion_swap",0)==2);
        }
        const TagHealthRule *health=TagBattle_HealthRule(0);
        TagCoop_Check("host_health_reaches_guest",health&&health->maximum==80000&&health->starting==40000&&BtlCharApi_GetHpMax(0)==80000);
        TagCoop_Check("host_gameplay_options",Port_TagOption("tag_off_senzu",0)==3&&Port_TagOption("tag_revive_team1",0)==1);
        if(mode==5){
            extern s32 TagBattle_Boss(s32),TagBattle_CombatDamage(s32,s32,s32);
            extern int Port_TagRulesV2(void);
            TagCoop_Check("host_boss_rules_reach_guest",Port_TagRulesV2()&&TagBattle_Boss(0)&&!TagBattle_Boss(2));
            TagCoop_Check("independent_damage_and_resistance",TagBattle_CombatDamage(0,1,200)==300&&
                TagBattle_CombatDamage(1,0,200)==100&&TagBattle_CombatDamage(2,1,200)==200);
        }
        for(s32 i=0;i<TagBattle_Count();++i){
            s32 *g=BtlMember_GetActiveGauge(BtlChar_Get(i));g[0]=g[1]=200000;g[3]=g[4];g[5]=g[6]=500000;
            BtlAct_ClearQueue(BtlChar_Get(i));BtlAct_Request(BtlChar_Get(i),0xB);BtlChar_SetFlag(BtlChar_Get(i),5);
            TagCoop_Place(i,TagBattle_Allied(0,i));TagBattle_SetTarget(i,TagBattle_Allied(0,i)?1:0);
        }
        if(mode==3){
            s32 *g=BtlMember_GetActiveGauge(BtlChar_Get(0));
            g[0]=0;BtlAct_Request(BtlChar_Get(0),0xD8);

        }
        if(mode==8){
            extern s32 BtlKiBlast_GetKiCostOf(void *,u32);
            void *fighter=BtlChar_Get(0);
            const s32 cost=BtlKiBlast_GetKiCostOf(fighter,0);
            s32 *g=BtlMember_GetActiveGauge(fighter);
            g[3]=24*cost;
        }
        if(mode==7){
            extern s32 BtlMember_NativeMaximum(void *,s32),BtlMember_CanSelfDestruct(void *);
            extern s32 BtlMember_CombatDamage(void *,s32,s32);
            extern void BtlMember_CommitSelfDestruct(void *),BtlMember_AddHealth(void *,s32);
            void *fighter=BtlChar_Get(0);
            s32 *g=BtlMember_GetActiveGauge(fighter);
            const s32 native=BtlMember_NativeMaximum(fighter,0);
            g[0]=g[1]=3*native;
            TagCoop_Check("self_destruct_ready_at_three_lives",BtlMember_CanSelfDestruct(fighter));
            BtlMember_CommitSelfDestruct(fighter);
            TagCoop_Check("self_destruct_keeps_lower_lives",g[0]==2*native+1&&!BtlMember_CanSelfDestruct(fighter));
            BtlMember_CommitSelfDestruct(fighter);
            TagCoop_Check("self_destruct_no_double_application",g[0]==2*native+1);
            s32 first=native/2;
            s32 loss=BtlMember_CombatDamage(fighter,first,0x1FB);
            BtlMember_AddHealth(fighter,first);
            TagCoop_Check("combat_loss_counts_and_healing_preserves_debt",loss==first&&!BtlMember_CanSelfDestruct(fighter));
            loss=BtlMember_CombatDamage(fighter,native-first,0x1FB);
            TagCoop_Check("native_life_combat_damage_unlocks_reuse",loss==native-first&&BtlMember_CanSelfDestruct(fighter));
            BtlMember_CommitSelfDestruct(fighter);
            TagCoop_Check("self_destruct_reuse_only_spends_current_life",g[0]==native+1&&!BtlMember_CanSelfDestruct(fighter));
        }
    }
    if(getenv("BT4_SPLIT47")){
        s32 *g=BtlMember_GetActiveGauge(BtlChar_Get(0));
        if(sTagOnlineFrame>=1153&&sTagOnlineFrame<=1163)g[5]=0;
        if(sTagOnlineFrame==1164){
            extern void BtlAct_SetQueue(void *,u32,s32);
            if(getenv("BT4_SPLIT_SPARKING45")){
                extern s32 TagFusion_SplitCostStatus(s32,s32 *,s32 *,s32 *);
                extern void BtlChar_SetHeldFlag(void *,s32),TagFusion_RecordSparkingStock(s32);
                s32 cost,waiting,stock;
                TagFusion_SplitCostStatus(0,&cost,&waiting,&stock);
                g[5]=cost-100000;
                BtlChar_SetHeldFlag(BtlChar_Get(0),6);
                TagCoop_Check("free_sparking_does_not_pay_split",
                    TagFusion_SplitCostStatus(0,&cost,&waiting,&stock)==-1);
                TagFusion_RecordSparkingStock(0);
                TagCoop_Check("paid_sparking_counts_one_stock",
                    TagFusion_SplitCostStatus(0,&cost,&waiting,&stock)==1&&stock==cost);
            }else g[5]=g[6];
            g[0]/=2;
            BtlAct_SetQueue(BtlChar_Get(0),0,0xB);
        }
    }
    if(mode==9&&sTagOnlineFrame==550){
        extern s32 BtlMember_NativeMaximum(void*,s32),BtlSuper_GetFlags(void*,s32);
        extern s32 BtlAct_QueueTechnique(void*,s32),BtlAct_GetQueued(void*);
        extern void BtlMember_SetMaxPower(void*,s32);
        void *fighter=BtlChar_Get(0);
        for(s32 slot=2;slot<=4;++slot)if(BtlSuper_GetFlags(fighter,slot)&0x2000){
            sCoopDestructSlot=slot;break;
        }
        TagCoop_Check("fighter_has_native_self_destruct",sCoopDestructSlot>=2);
        if(sCoopDestructSlot>=2){
            s32 *g=BtlMember_GetActiveGauge(fighter);
            sCoopDestructNative=BtlMember_NativeMaximum(fighter,0);
            g[0]=g[1]=sCoopDestructNative*3;
            g[3]=g[4];
            BtlMember_SetMaxPower(fighter,30000);
            BtlChar_SetFlag(fighter,5);BtlChar_SetFlag(fighter,6);
            const s32 queued=BtlAct_QueueTechnique(fighter,sCoopDestructSlot);
            TagCoop_Check("native_self_destruct_queued",queued>0);
            if(queued>0)BtlAct_Request(fighter,BtlAct_GetQueued(fighter));
        }
    }
    if(mode==8&&sTagOnlineFrame>=1501&&sTagOnlineFrame<=1560){
        /* Hold Ki at zero in the fixture to isolate the native cost gate
         * from passive Ki recovery. The production path still regenerates Ki. */
        s32 *g=BtlMember_GetActiveGauge(BtlChar_Get(0));
        g[3]=0;
    }
    if(mode==2&&sTagOnlineFrame==600){
        extern s32 BtlParam_GetUnkBA(void*,s32,s32),BtlParam_GetUnkB4(void*,s32),BtlParam_GetUnkB1(void*,s32);
        for(s32 i=0;i<3;++i){
            s32 compatible=0;for(s32 j=0;j<4;++j)if(BtlParam_GetUnkBA(BtlChar_Get(0),i,j)==Port_TagPlayerChara(2))compatible=1;
            if(compatible&&BtlParam_GetUnkB1(BtlChar_Get(0),i)==1)sCoopAuditIndex=i;
        }
        if(sCoopAuditIndex>=0&&!getenv("BT4_RADIAL36_NET"))TagFusion_Request(0,sCoopAuditIndex);
        if(!getenv("BT4_RADIAL36_NET"))TagCoop_Check("native_fusion_request",sCoopAuditIndex>=0&&TagFusion_Busy(0)&&TagFusion_Busy(2));
    }
}
/* Both peers start the same two native Supremes. A deterministic camera
 * track makes film progression and ownership assertions independent of assets. */
static void TagCoop_CameraRegression(void){
    static s32 armed,checked;
    extern s32 BtlCharApi_IsInTechnique(s32),BtlAct_QueueTechnique(void *,s32),BtlAct_GetQueued(void *);
    extern s32 BtlCam_TestSupremeTrack(s32,s32),DemoCam_IsActive(void);
    const s32 actor=TagBattle_ViewActor(),own=BattleSide_GetObjId(actor);
    if(sTagOnlineFrame==550){
        extern void BtlMember_SetMaxPower(void *,s32);
        for(s32 i=0;i<=2;i+=2){
            void *fighter=BtlChar_Get(i);
            BtlMember_SetMaxPower(fighter,30000);
            BtlChar_SetFlag(fighter,5);BtlChar_SetFlag(fighter,6);
        }
        const s32 a=BtlAct_QueueTechnique(BtlChar_Get(0),4);
        const s32 b=BtlAct_QueueTechnique(BtlChar_Get(2),4);
        TagCoop_Check("both_native_supremes_queued",a&&b);
        if(a)BtlAct_Request(BtlChar_Get(0),BtlAct_GetQueued(BtlChar_Get(0)));
        if(b)BtlAct_Request(BtlChar_Get(2),BtlAct_GetQueued(BtlChar_Get(2)));
    }
    if(!armed&&sTagOnlineFrame>550&&BtlCharApi_IsInTechnique(own)){
        const s32 other=BattleSide_GetObjId(actor==0?2:0);
        armed=1;
        TagCoop_Check("unrelated_supreme_cannot_stop_local_camera",BtlCam_TestSupremeTrack(own,other));
    }
    if(armed&&!checked&&!BtlCharApi_IsInTechnique(own)){
        checked=1;
        TagCoop_Check("supreme_releases_camera_back_to_fighter",!DemoCam_IsActive());
    }
    if(sTagOnlineFrame==1700)TagCoop_Check("supreme_camera_lifecycle_observed",armed&&checked);
}
static void TagCoop_NetworkAfter(void){
    if (TagCoop_AssaultFixture()) {
        TagCoop_AssaultAfter();
        return;
    }
    const char *test=getenv("BT4_RENDER_TEST")?getenv("BT4_TAG_COOP_TEST"):NULL;
    if(!test||!TagBattle_Network())return;s32 mode=atoi(test);if(mode==4)mode=2;
    if(sTagAssist[0].active&&sTagAssist[2].active)sCoopAuditJoint=1;
    s32 otherActor,fusionTicks,fusionTotal;
    if(getenv("BT4_HANDOFF56")){
        extern s32 TagFusion_HandoffWait(s32),TagFusion_SplitPanel(s32,s32 *,s32 *),TagFusion_OfferKind(s32);
        s32 from,decline;
        if(sTagOnlineFrame==1050)TagCoop_Check("first_handoff_sets_requester_quarter_cooldown",
            TagFusion_SplitPanel(0,&from,&decline)&&from==2&&TagFusion_OfferKind(0)==2&&
            TagFusion_HandoffWait(2)>=(getenv("BT4_FRACTION59")?85:60)&&TagFusion_HandoffWait(2)<=(getenv("BT4_FRACTION59")?100:75)&&TagFusion_HandoffWait(0)==0);
        if(sTagOnlineFrame==1085)TagCoop_Check("handoff_retry_blocked_during_requester_cooldown",
            !TagFusion_SplitPanel(0,&from,&decline)&&TagFusion_HandoffWait(2)>0&&TagFusion_Controller(0)==0);
    }
    if(getenv("BT4_SPLIT47")){
        extern s32 TagFusion_SplitPanel(s32,s32 *,s32 *);
        s32 from,decline;
        if(sTagOnlineFrame==1152)TagCoop_Check("split_offer_requires_acceptance",TagFusion_SplitPanel(2,&from,&decline)&&from==0&&!decline);
        extern s32 TagFusion_SplitCostStatus(s32,s32 *,s32 *,s32 *);
        if(sTagOnlineFrame==1160){
            s32 price,waiting,stock;
            TagCoop_Check("accepted_split_waits_for_blast_stocks",TagFusion_SplitCostStatus(0,&price,&waiting,&stock)==-1&&stock<price&&price>0&&waiting);
        }
        if(sTagOnlineFrame==1165)TagCoop_Check("full_cost_split_starts_without_second_confirmation",TagFusion_Separating(0)||!TagFusion_Busy(0));
        if(sTagOnlineFrame==1450)TagCoop_Check("split_restores_pre_fusion_health",BtlCharApi_GetHp(0)==200000&&BtlCharApi_GetHp(2)==200000);
    }
    if(TagFusion_Hud(0,&otherActor,&fusionTicks,&fusionTotal)==3&&!sCoopAuditFusion){s32 c=TagFusion_Controller(0);sCoopAuditFusion=1;
        TagCoop_Check("fused_controller_input_mapping",TagOnline_InputActor(0)==c&&TagOnline_InputActor(2)==(c==0?2:0));
        if(getenv("BT4_CUSTOM35_COOP"))TagCoop_Check("custom35_requester_controls",c==0);}
    if(mode==2&&sTagOnlineFrame>980&&sTagOnlineFrame<1080&&sCoopAuditFusion&&TagFusion_Busy(0)&&!TagFusion_Separating(0)){
        s32 controller=TagFusion_Controller(0),other=controller==0?2:0;
        if(TagBattle_SourcePressed(other)&BTLB_CIRCLE){
            s32 *current=(s32*)((u8*)BtlChar_Get(0)+0x948),action=*current;
            *current=0x130;TagCoop_Check("spectator_shared_beam_input",TagFusion_ClashExtra(0,0x50));
            *current=0xFA;TagCoop_Check("spectator_shared_melee_input",TagFusion_ClashExtra(0,0x4F));
            *current=0xFC;TagCoop_Check("spectator_shared_aerial_input",TagFusion_ClashChoice(0,0,-1)==1);
            *current=action;sCoopAuditClash=1;
        }
    }
    if(getenv("BT4_MANUAL_HANDOFF_TEST")&&sTagOnlineFrame==1065){
        extern s32 BtlModern36_Wheel(s32,s32 *);
        s32 armed;
        TagCoop_Check("short_r3_release_opens_transformations",BtlModern36_Wheel(0,&armed)==1&&TagFusion_Controller(0)==0);
    }
    if(getenv("BT4_MANUAL_HANDOFF_TEST")&&sTagOnlineFrame==1090){
        extern s32 BtlModern36_Wheel(s32,s32 *);
        s32 armed;
        TagCoop_Check("held_r3_below_threshold_does_not_open_wheel",!BtlModern36_Wheel(0,&armed)&&TagFusion_Controller(0)==0);
    }
    if(getenv("BT4_MANUAL_HANDOFF_TEST")&&sTagOnlineFrame==1100)
        TagCoop_Check("long_r3_transfers_before_release",TagFusion_Controller(0)==2&&TagOnline_InputActor(0)==2);
    if(getenv("BT4_MANUAL_HANDOFF_TEST")&&sTagOnlineFrame==1120)
        TagCoop_Check("release_keeps_guest_in_control",TagFusion_Controller(0)==2);
    if(getenv("BT4_MANUAL_HANDOFF_TEST")&&sTagOnlineFrame==1155){
        extern s32 BtlModern36_Feedback(s32);
        TagCoop_Check("second_handoff_while_held_shows_feedback",
            TagFusion_Controller(0)==0&&BtlModern36_Feedback(0)==11&&BtlModern36_Feedback(2)==10);
    }
    if(getenv("BT4_SWAP43")){
        extern s32 BtlModern43_Response(s32),BtlModern36_Request(s32,s32*,s32*,s32*),TagFusion_SwapRemaining(s32);
        static s32 toGuest,toHost,last=-1;
        if(sTagOnlineFrame==610){s32 from,result,ticks;
            TagCoop_Check("direction_highlights_without_submitting",BtlModern36_Request(2,&from,&result,&ticks)&&BtlModern43_Response(2)==1);}
        if(TagFusion_Hud(0,&otherActor,&fusionTicks,&fusionTotal)==3){
            s32 controller=TagFusion_Controller(0),remaining=TagFusion_SwapRemaining(0);
            if(last<0)TagCoop_Check("fused_timer_total_and_remaining",fusionTotal==300&&fusionTicks>0&&fusionTicks<=fusionTotal);
            if(controller==2&&last!=2&&toGuest==0){
                extern void Port_TagUiCapture(s32);Port_TagUiCapture(44);
            }
            if(controller==2&&last!=2){++toGuest;TagCoop_Check("handoff_to_guest_routes_game_input",TagOnline_InputActor(0)==2&&TagBattle_NetPad(0)[4]==sTagOnlinePads[2][4]);}
            if(controller==0&&last==2){++toHost;TagCoop_Check("handoff_back_to_host_routes_game_input",TagOnline_InputActor(0)==0&&TagBattle_NetPad(0)[4]==sTagOnlinePads[0][4]);}
            if(remaining>=0&&remaining>=fusionTicks)TagCoop_Check("swap_never_outlasts_fusion",0);
            last=controller;
        }
        if(sTagOnlineFrame==2050)TagCoop_Check("both_handoffs_observed",toGuest>0&&toHost>0);
    }
    if(mode==2&&getenv("BT4_RADIAL36_NET")){
        const char*which=getenv("BT4_RADIAL36_NET");
        if(getenv("BT4_DUP42")&&sTagOnlineFrame==607&&(Port_TagBattleRules()&TT_RULE_MANUAL_FUSION_PARTNER)){
            extern s32 BtlModern42_Partner(s32,s32,s32*);
            s32 ready=0;
            TagCoop_Check("two_duplicate_online_slots_offered",BtlModern42_Partner(0,1,&ready)==2&&ready&&BtlModern42_Partner(0,2,&ready)==3&&ready);
        }
        if(getenv("BT4_DUP42")&&sTagOnlineFrame==607&&!(Port_TagBattleRules()&TT_RULE_MANUAL_FUSION_PARTNER))
            TagCoop_Check("automatic_nearest_invited_without_picker",TagFusion_Busy(0)&&TagFusion_Busy(2)&&!TagFusion_Busy(3));
        if(getenv("BT4_DUP42")&&sTagOnlineFrame==608)
            TagCoop_Check("only_chosen_online_slot_invited",TagFusion_Busy(0)&&TagFusion_Busy(2)&&!TagFusion_Busy(3));
        if(sTagOnlineFrame==608){TagCoop_Check("radial_raw_input_created_request",TagFusion_Busy(0)&&TagFusion_Busy(2));}
        if(getenv("BT4_PANEL_ONLY")&&sTagOnlineFrame==655){
            extern void Port_TagUiCapture(s32);
            extern s32 BtlModern36_Request(s32,s32*,s32*,s32*);
            s32 from,result,ticks;
            TagCoop_Check("invitation_still_open",BtlModern36_Request(2,&from,&result,&ticks));
            Port_TagUiCapture(39);
        }
        if(sTagOnlineFrame==609)sResponseTarget36=TagBattle_Target(2);
        if(sTagOnlineFrame==612&&(which[0]=='a'||which[0]=='r'||which[0]=='c')){
            s32 p,t,total;TagCoop_Check("r3_accepted_shared_preparation",TagFusion_Hud(0,&p,&t,&total)==5);
        }
        if(sTagOnlineFrame==612){
            extern s32 BtlModern36_Wheel(s32,s32*);s32 armed;
            fprintf(stderr,"radial36 recipient target before=%d after=%d\n",sResponseTarget36,TagBattle_Target(2));
            TagCoop_Check("response_preserves_recipient_target",sResponseTarget36>=0&&TagBattle_Target(2)==sResponseTarget36);
            TagCoop_Check("response_does_not_open_wheel",!BtlModern36_Wheel(2,&armed));
        }
        if(sTagOnlineFrame==680&&which[0]=='c'){
            extern s32 BtlModern36_Wheel(s32,s32*);s32 armed;
            TagCoop_Check("cancel_hold_tail_does_not_open_wheel",!BtlModern36_Wheel(2,&armed));
        }
        if(sTagOnlineFrame==720&&which[0]!='a'&&which[0]!='r'){
            extern s32 BtlModern36_Feedback(s32);
            TagCoop_Check(which[0]=='d'||which[0]=='l'?"dpad_declined_no_fusion":which[0]=='c'?"precommit_hold_cancelled_no_fusion":"timeout_cancelled_no_fusion",
                !TagFusion_Busy(0)&&!TagFusion_Busy(2)&&!sCoopAuditFusion);
            fprintf(stderr,"tag online coop result: %s seat=%d\n",sCoopAuditFailed?"FAIL":"PASS",Port_TagSeat());fflush(stderr);exit(sCoopAuditFailed?3:0);
        }
    }
    if(mode==3&&getenv("BT4_REVIVE_VOID_TEST")&&sTagOnlineFrame==559)BtlAct_Request(BtlChar_Get(0),0xD9);
    if(mode==3&&getenv("BT4_REVIVE_VOID_TEST")&&sTagOnlineFrame==560){
        extern void BtlMove_ClampToStage(void *);
        extern f32 BtlStage_GetBottom(void);
        Vec4 pos,rotation={0};
        BtlCtlChr *corpse=(BtlCtlChr*)BtlChar_Get(0);
        BtlCharApi_GetBasePos(BattleSide_GetObjId(0),(f32*)&pos);
        const f32 expected=BtlStage_GetBottom()+BtlCharApi_GetHeight(BattleSide_GetObjId(0))*.5f;
        pos.y=expected+100.f;
        BtlChar_Place(corpse,&pos,&rotation,BtlStage_FindZoneNear(-1,&pos));
        BtlMove_ClampToStage(corpse);
        BtlChar_PoseToObj(corpse,0);
        Vec4 actual;
        BtlCharApi_GetBasePos(BattleSide_GetObjId(0),(f32*)&actual);
        TagCoop_Check("ko_clamped_at_live_boundary_without_horizontal_move",
            actual.x==pos.x&&actual.z==pos.z&&actual.y==expected&&BtlCharApi_GetHp(0)==0);
        TagCoop_Check("ko_contacts_lower_boundary_as_ground",
            BtlChar_TestFlag(corpse,0x16)&&BtlChar_TestFlag(corpse,0xF));
        TagCoop_Check("lower_boundary_requests_native_downed_action",
            BtlAct_GetCurrent(corpse)==0xD8||BtlAct_GetRequested(corpse)==0xD8);
    }
    if(mode==3&&getenv("BT4_REVIVE_VOID_TEST")&&sTagOnlineFrame==630){
        TagCoop_Check("ko_leaves_fall_for_stable_revival_pose",
            BtlAct_GetCurrent(BtlChar_Get(0))==0xD8&&sTagRevive[0].ready);
        TagCoop_Place(0,1);
    }
    if(mode==3&&sCoopAuditPlaced&&BtlCharApi_GetHp(0)>0)sCoopAuditRevived=1;
    if(mode==5){
        extern s32 TagBattle_Focus(s32);
        if (sTagOnlineFrame>=590 && (sTagOnlinePads[0][6] || sTagOnlinePads[0][17]))
            fprintf(stderr, "tag online coop input: frame=%u packet=%02x/%02x target=%d focus=%d pair=%d\n",
                sTagOnlineFrame,sTagOnlinePads[0][6],sTagOnlinePads[0][17],TagBattle_Target(0),TagBattle_Focus(0),TagBattle_Pair(0));
        if(sTagOnlineFrame==610)TagCoop_Check("select_leaves_target_unchanged",TagBattle_Focus(0)==-1&&TagBattle_Target(0)==1);
        if(sTagOnlineFrame==630)TagCoop_Check("l3_selects_next_enemy",TagBattle_Focus(0)==-1&&TagBattle_Target(0)==3);
        if(sTagOnlineFrame==650)TagCoop_Check("l3_selects_ally_while_charging",TagBattle_Focus(0)==2&&TagBattle_Target(0)==3);
        if(sTagOnlineFrame==665)TagCoop_Check("l3_wraps_from_ally_to_enemy",TagBattle_Focus(0)==-1&&TagBattle_Target(0)==1);
        if(sTagOnlineFrame==685)TagCoop_Check("l3_selects_enemy_with_dpad",TagBattle_Focus(0)==-1&&TagBattle_Target(0)==3);
        if(sTagOnlineFrame==695)TagCoop_Check("l3_works_with_right_stick_configuration",TagBattle_Focus(0)==2&&TagBattle_Target(0)==3);
        if(sTagOnlineFrame==715)TagCoop_Check("l3_r3_preserves_target",TagBattle_Focus(0)==2&&TagBattle_Target(0)==3);
        if(sTagOnlineFrame==720){
            fprintf(stderr,"tag online coop result: %s seat=%d\n",sCoopAuditFailed?"FAIL":"PASS",Port_TagSeat());
            fflush(stderr);exit(sCoopAuditFailed?3:0);
        }
    }
    if(mode==10&&sTagOnlineFrame==560){
        extern void BtlChars_UpdateSightFlag(void);
        extern s32 BtlHit_IsVoid(void *,void *);
        Vec4 base,rot={0},below,side;
        BtlCharApi_GetBasePos(BattleSide_GetObjId(0),(f32*)&base);
        below=base;below.y=BtlStage_GetBottom()+100.f;
        side=base;side.x+=20.f;
        BtlChar_Place((BtlCtlChr*)BtlChar_Get(1),&below,&rot,BtlStage_FindZoneNear(-1,&below));
        BtlChar_Place((BtlCtlChr*)BtlChar_Get(3),&side,&rot,BtlStage_FindZoneNear(-1,&side));
        extern void BtlObjPose_CalcMatrices(void *),BtlObjXf_Update(void *);
        for(s32 actor=1;actor<=3;actor+=2){
            void *obj=BtlChar_GetObj(BtlChar_Get(actor));
            BtlObjXf_Update(obj);BtlObjPose_CalcMatrices(obj);
        }
        TagBattle_SetTarget(0,3);
        BtlChar_SetHeldFlag(BtlChar_Get(0),0xBA);
        BtlChars_UpdateSightFlag();
        fprintf(stderr,"sight fixture: clear flag=%d target=%d void=%d\n",BtlChar_TestFlag(BtlChar_Get(0),0xBA),TagBattle_Target(0),BtlHit_IsVoid(BtlChar_Get(0),BtlChar_Get(3)));
        TagCoop_Check("unrelated_occlusion_does_not_make_enemy_immune",
            !BtlChar_TestFlag(BtlChar_Get(0),0xBA)&&!BtlHit_IsVoid(BtlChar_Get(0),BtlChar_Get(3)));
        TagBattle_SetTarget(0,1);
        BtlChars_UpdateSightFlag();
        fprintf(stderr,"sight fixture: blocked flag=%d target=%d void=%d\n",BtlChar_TestFlag(BtlChar_Get(0),0xBA),TagBattle_Target(0),BtlHit_IsVoid(BtlChar_Get(0),BtlChar_Get(1)));
        TagCoop_Check("real_stage_occlusion_still_blocks_hit",
            BtlChar_TestFlag(BtlChar_Get(0),0xBA)&&BtlHit_IsVoid(BtlChar_Get(0),BtlChar_Get(1)));
        TagBattle_SetTarget(0,3);
    }
    if(mode==11)TagCoop_CameraRegression();
    if(mode==9&&sTagOnlineFrame==1000){
        extern s32 BtlMember_CanSelfDestruct(void*);
        void *fighter=BtlChar_Get(0);
        fprintf(stderr,"self destruct activation audit: slot=%d native=%d remaining=%d\n",
            sCoopDestructSlot,sCoopDestructNative,BtlCharApi_GetHp(0));
        TagCoop_Check("native_action_sacrifices_one_life_once",
            sCoopDestructNative>0&&BtlCharApi_GetHp(0)==2*sCoopDestructNative+1&&
            !BtlMember_CanSelfDestruct(fighter));
    }
    static s32 shotsBeforeEmpty;
    if(mode==8&&sTagOnlineFrame==1500){
        extern s32 BtlAct_PlainSphereAudit(s32 *,s32 *,s32 *),BtlParam_GetCount80(void *);
        s32 failures,peak,extra,shots=BtlAct_PlainSphereAudit(&failures,&peak,&extra);
        shotsBeforeEmpty=shots;
        const s32 nativeLimit=BtlParam_GetCount80(BtlChar_Get(0));
        fprintf(stderr,"plain sphere audit: shots=%d original=%d peak=%d surcharged=%d cost_errors=%d\n",shots,nativeLimit,peak,extra,failures);
        TagCoop_Check("plain_sphere_stops_at_double_native_cap",nativeLimit>0&&peak==2*nativeLimit);
        TagCoop_Check("plain_sphere_two_cost_tiers_and_native_reset",extra>0&&shots-extra>nativeLimit&&!failures);
    }
    if(mode==8&&sTagOnlineFrame==1560){
        extern s32 BtlAct_PlainSphereAudit(s32 *,s32 *,s32 *);
        s32 failures,peak,extra;
        TagCoop_Check("plain_sphere_stops_when_native_ki_cost_is_unaffordable",
            BtlAct_PlainSphereAudit(&failures,&peak,&extra)==shotsBeforeEmpty&&!failures);
    }
    if(sTagOnlineFrame==(getenv("BT4_CUSTOM35_COOP")?2050:1450)){
        TagCoop_Check("native_joint_launch",mode!=1||sCoopAuditJoint);
        TagCoop_Check("native_fusion_and_separation",mode!=2||((getenv("BT4_CUSTOM35_COOP")||sCoopAuditClash)&&sCoopAuditFusion&&!TagFusion_Busy(0)&&!TagFusion_Busy(2)));
        TagCoop_Check("human_revives_human",mode!=3||sCoopAuditRevived);
        fprintf(stderr,"tag online coop result: %s seat=%d\n",sCoopAuditFailed?"FAIL":"PASS",Port_TagSeat());fflush(stderr);exit(sCoopAuditFailed?3:0);
    }
}
static void TagCoop_NetworkInput(void){
    if(!getenv("BT4_RENDER_TEST")||!getenv("BT4_TAG_COOP_TEST")||!TagBattle_Network())return;
    for(s32 i=0;i<TagBattle_Count();++i)if(Port_TagCPU(i))BtlCharApi_SetInjectedInput(BattleSide_GetObjId(i),0,0,0);
}
