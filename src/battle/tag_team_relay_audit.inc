/* Opt-in integration fixtures. The full relay uses native homing strikes,
 * collisions, launched reactions and controller input, not synthetic credits. */
static s32 sRelayTestTick,sRelayTestCase,sRelayTestFailed,sRelayTestMax,sRelayTestBeam,sRelayTestDamage;
static s32 sRelayTestCost[2],sRelayTestKi[2],sRelayTestPause;
static s32 TagRelay_TestOn(void){return getenv("BT4_RENDER_TEST")&&getenv("BT4_TAG_RELAY_TEST")&&BtlSeq_IsFighting();}
static void TagRelay_Check(const char *key,s32 ok){
    fprintf(stderr,"tag relay check: %s=%s\n",key,ok?"PASS":"FAIL");if(!ok)sRelayTestFailed=1;
}
static s32 sAssaultTestGuard, sAssaultPayments, sVolleyTestStart;
void BtlAssault_AuditGuard(s32 actor,s32 target){
    if(actor==0&&target==1&&TagRelay_TestOn()&&getenv("BT4_ASSAULT_TEST"))
        sAssaultTestGuard=1;
}
void BtlAssault_AuditPayment(s32 actor,s32 paid){
    if(actor==0&&TagRelay_TestOn()&&getenv("BT4_ASSAULT_TEST")) {
        ++sAssaultPayments;
        TagRelay_Check("assault_half_bar_paid",paid==10000);
    }
}
static void TagRelay_TestPads(void){
    if(!TagRelay_TestOn())return;
    s32 i;sRelayTestCase=atoi(getenv("BT4_TAG_RELAY_TEST"));++sRelayTestTick;
    for(i=0;i<PAD_COUNT;++i){gPad[i].held=gPad[i].pressed=gPad[i].repeat=0;gPad[i].gameHeld=gPad[i].gamePressed=gPad[i].gameRepeat=0;}
    if(sRelayTestTick==10){
        f32 p[4],q[4],r[4]={0,0,0,0},dx,dz,n;
        for(i=0;i<TagBattle_Count();++i){
            s32 *g=BtlMember_GetActiveGauge(BtlChar_Get(i));g[0]=g[1]=200000;g[3]=g[4];
            BtlAct_Request(BtlChar_Get(i),0xB);
            if(TagBattle_Active())TagJoint_Place(i,0,0);
        }
        BtlCharApi_GetBasePos(BattleSide_GetObjId(0),p);BtlCharApi_GetBasePos(BattleSide_GetObjId(1),q);
        dx=q[0]-p[0];dz=q[2]-p[2];n=sqrtf(dx*dx+dz*dz);dx/=n;dz/=n;
        for(i=1;i<=2&&i<TagBattle_Count();++i){
            memcpy(q,p,sizeof(q));
            const char *testGap = getenv("BT4_ASSAULT_TEST_GAP");
            const f32 gap=i==1?(testGap ? (f32)atoi(testGap) : getenv("BT4_ASSAULT_MEDIUM_TEST")?100.f:35.f):85.f;
            q[0]+=dx*gap;q[2]+=dz*gap;
            BtlChar_Place((BtlCtlChr *)BtlChar_Get(i),(Vec4 *)q,(Vec4 *)r,BtlStage_FindZoneNear(-1,(Vec4 *)q));
        }
        if(TagBattle_Active()){TagBattle_SetTarget(0,1);TagBattle_SetTarget(2,1);TagBattle_SetTarget(1,0);}
        if(sRelayTestCase==7){
            BattleSide *ally=TagBattle_ExtraSide(2);ally->control=BTL_CONTROL_PAD;ally->pad=1;
            *(s32 *)((u8 *)BtlChar_Get(2)+4)=1;*(s32 *)((u8 *)BtlChar_Get(2)+0x1278)=0;
        }
    }
    if(sRelayTestCase==10){
        if (getenv("BT4_VOLLEY_TEST")) {
            const s32 donor = getenv("BT4_VOLLEY_DONOR_TEST") != NULL;
            const s32 transform = getenv("BT4_VOLLEY_TRANSFORM_TEST") != NULL;
            void *fighter = BtlChar_Get(0);
            if (transform && sRelayTestTick == 20) {
                extern s32 BtlParam_GetSlotId(void *,s32), BtlAct_QueueTransform(void *,s32);
                for (s32 index = 0; index < 4; ++index) {
                    if (BtlParam_GetSlotId(fighter,index) == 16 &&
                        BtlAct_QueueTransform(fighter,index)) {
                        BtlAct_Request(fighter,BtlAct_GetQueued(fighter));
                        break;
                    }
                }
            }
            if (!sVolleyTestStart && sRelayTestTick >= 20 && BtlAct_GetCurrent(fighter) == 0xB &&
                (!transform || BtlCharApi_GetChara(BattleSide_GetObjId(0)) == 16))
                sVolleyTestStart = sRelayTestTick;
            if (sVolleyTestStart && (sRelayTestTick == sVolleyTestStart ||
                (!donor && sRelayTestTick >= sVolleyTestStart + 145 &&
                 sRelayTestTick < sVolleyTestStart + 200 && (sRelayTestTick & 1) == 0))) {
                const s32 original = donor || sRelayTestTick > sVolleyTestStart;
                gPad[0].held = gPad[0].pressed = PAD_L2 | (original ? PAD_TRIANGLE : PAD_SQUARE);
                gPad[0].gameHeld = gPad[0].gamePressed = PADG_L2 |
                    (original ? PADG_TRIANGLE : PADG_SQUARE);
                if (original) {
                    gPad[0].held |= PAD_UP;
                    gPad[0].left[1] = -1.0f;
                }
            }
            return;
        }
        if(getenv("BT4_ASSAULT_TEST")){
            if (getenv("BT4_ASSAULT_MOVING_TEST") && sRelayTestTick == 38) {
                f32 pos[4], rot[4] = {0};
                BtlCharApi_GetBasePos(BattleSide_GetObjId(1),pos);
                pos[2] += 28.0f;
                BtlChar_Place((BtlCtlChr *)BtlChar_Get(1),(Vec4 *)pos,(Vec4 *)rot,
                    BtlStage_FindZoneNear(-1,(Vec4 *)pos));
            }
            if (getenv("BT4_ASSAULT_WHIFF_TEST") && sRelayTestTick == 38) {
                extern f32 BtlStage_GetRadius(void);
                f32 pos[4], attacker[4], rot[4] = {0};
                BtlCharApi_GetBasePos(BattleSide_GetObjId(0),attacker);
                BtlCharApi_GetBasePos(BattleSide_GetObjId(1),pos);
                const f32 offset = BtlStage_GetRadius() * 0.6f;
                pos[0] = attacker[0] > 0.0f ? -offset : offset;
                pos[2] = 0.0f;
                BtlChar_Place((BtlCtlChr *)BtlChar_Get(1),(Vec4 *)pos,(Vec4 *)rot,
                    BtlStage_FindZoneNear(-1,(Vec4 *)pos));
            }
            const s32 reuse = getenv("BT4_ASSAULT_REUSE_TEST") != NULL;
            if (reuse && sRelayTestTick == 72) {
                f32 pos[4], rot[4] = {0};
                BtlCharApi_GetBasePos(BattleSide_GetObjId(0),pos);
                pos[2] += 35.0f;
                BtlChar_Place((BtlCtlChr *)BtlChar_Get(1),(Vec4 *)pos,(Vec4 *)rot,
                    BtlStage_FindZoneNear(-1,(Vec4 *)pos));
                BtlAct_Request(BtlChar_Get(1),0xB);
            }
            const char *stagger = getenv("BT4_ASSAULT_STAGGER_TEST");
            const s32 activate = stagger ? 22 : 20;
            if (stagger && sRelayTestTick >= 20 && sRelayTestTick < activate) {
                gPad[0].held = *stagger == 'x' ? PAD_CROSS : PAD_SQUARE;
                gPad[0].gameHeld = *stagger == 'x' ? PADG_CROSS : PADG_SQUARE;
                if (sRelayTestTick == 20) {
                    gPad[0].pressed = gPad[0].held;
                    gPad[0].gamePressed = gPad[0].gameHeld;
                }
            }
            if(sRelayTestTick==activate || (reuse && sRelayTestTick>=74 &&
                 sRelayTestTick<110 && sRelayTestTick%2==0)){
                gPad[0].held=gPad[0].pressed=PAD_SQUARE|PAD_CROSS;
                gPad[0].gameHeld=gPad[0].gamePressed=PADG_SQUARE|PADG_CROSS;
            }
            const char *follow = getenv("BT4_ASSAULT_FOLLOW_TEST");
            if (follow && sRelayTestTick % 2 == 0 &&
                BtlAct_GetCurrent(BtlChar_Get(0)) == 0x60 &&
                BtlChar_TestFlag(BtlChar_Get(0),0x5B)) {
                gPad[0].held=gPad[0].pressed=*follow=='c'?PAD_CIRCLE:PAD_TRIANGLE;
                gPad[0].gameHeld=gPad[0].gamePressed=*follow=='c'?PADG_CIRCLE:PADG_TRIANGLE;
            }
            return;
        }
        if(getenv("BT4_SWAY_TEST")){
            void *fighter=BtlChar_Get(0);
            const s32 action=BtlAct_GetCurrent(fighter);
            if(getenv("BT4_SWAY_SPARKING")&&sRelayTestTick==19){
                extern void BtlMember_AddMaxPower(void *,s32);
                BtlMember_AddMaxPower(fighter,300000);
                BtlChar_SetHeldFlag(fighter,6);
            }
            if(sRelayTestTick==20)BtlAct_Request(fighter,0x6A);
            if(BtlChar_TestFlag(fighter,0x5B)&&((sRelayTestTick&1)==0)){
                if(action==0x6A){
                    gPad[0].held=gPad[0].pressed=PAD_TRIANGLE;
                    gPad[0].gameHeld=gPad[0].gamePressed=PADG_TRIANGLE;
                }else if(action>=0x9E&&action<=0xA2){
                    const s32 triangle=*getenv("BT4_SWAY_TEST")=='v';
                    gPad[0].held=gPad[0].pressed=triangle?PAD_TRIANGLE:PAD_SQUARE;
                    gPad[0].gameHeld=gPad[0].gamePressed=triangle?PADG_TRIANGLE:PADG_SQUARE;
                }else if((action>=0x5A&&action<=0x5D)||action==0x94||action==0xA4||action==0xA7||action==0xA8){
                    gPad[0].held=gPad[0].pressed=PAD_TRIANGLE;
                    gPad[0].gameHeld=gPad[0].gamePressed=PADG_TRIANGLE;
                }
            }
            return;
        }
        static s32 sent;
        if(getenv("BT4_PURSUIT_SPARKING_TEST")&&sRelayTestTick==19){
            extern void BtlMember_AddMaxPower(void *,s32);
            BtlMember_AddMaxPower(BtlChar_Get(0),300000);
            BtlChar_SetHeldFlag(BtlChar_Get(0),6);
        }
        const char *testHold=getenv("BT4_AIR_SMASH_HOLD");
        const s32 hold=testHold?atoi(testHold):18;
        if(sRelayTestTick>=20&&sRelayTestTick<20+hold){
            gPad[0].gameHeld=PADG_SQUARE;
            gPad[0].held=PAD_SQUARE;
            if(sRelayTestTick==20){
                gPad[0].gamePressed=PADG_SQUARE;
                gPad[0].pressed=PAD_SQUARE;
            }
        }
        const s32 early=getenv("BT4_AIR_SMASH_EARLY")!=NULL;
        const char *vanish=getenv("BT4_AIR_VANISH");
        if(getenv("BT4_WEAK_VANISH_TEST")&&sRelayTestTick==20)
            BtlAct_Request(BtlChar_Get(0),0x4B);
        if(getenv("BT4_WEAK_VANISH_TEST")&&(sRelayTestTick&1)==0){
            void *fighter=BtlChar_Get(0);
            const s32 action=BtlAct_GetCurrent(fighter);
            if(action>=0x47&&action<=0x52&&BtlChar_TestFlag(fighter,0x5B)){
                gPad[0].held=gPad[0].pressed=PAD_TRIANGLE;
                gPad[0].gameHeld=gPad[0].gamePressed=PADG_TRIANGLE;
            }
        }
        if (getenv("BT4_DRAGON_DASH_VANISH_TEST")) {
            void *fighter = BtlChar_Get(0);
            const s32 action = BtlAct_GetCurrent(fighter);
            if (action >= 0x47 && action <= 0x52 && BtlChar_TestFlag(fighter,0x5B)) {
                if ((sRelayTestTick & 1) == 0) {
                    gPad[0].held = gPad[0].pressed = PAD_CROSS;
                    gPad[0].gameHeld = gPad[0].gamePressed = PADG_CROSS;
                }
            } else if (action == 0x19) {
                gPad[0].held = gPad[0].pressed = PAD_SQUARE | PAD_UP;
                gPad[0].gameHeld = gPad[0].gamePressed = PADG_SQUARE;
                gPad[0].left[1] = -1.0f;
            } else if ((action >= 0x53 && action <= 0x59) ||
                       (action >= 0x6B && action <= 0x6F)) {
                if (BtlChar_TestFlag(fighter,0x5B) && (sRelayTestTick & 1) == 0) {
                    gPad[0].held = gPad[0].pressed = PAD_TRIANGLE;
                    gPad[0].gameHeld = gPad[0].gamePressed = PADG_TRIANGLE;
                }
            }
            return;
        }
        if (getenv("BT4_CIRCLE_DIRECT")) {
            void *fighter = BtlChar_Get(0);
            const s32 action = BtlAct_GetCurrent(fighter);
            if (action >= 0x47 && action <= 0x52 && BtlChar_TestFlag(fighter,0x5B) &&
                BtlAct_GetCurrent(BtlChar_Get(1)) == 0xD5) {
                gPad[0].held = gPad[0].pressed = PAD_CIRCLE;
                gPad[0].gameHeld = gPad[0].gamePressed = PADG_CIRCLE;
            }
            return;
        }
        if(vanish&&getenv("BT4_CHAIN_REPEAT")&&sent&&(sRelayTestTick&1)==0){
            void *fighter=BtlChar_Get(0);
            const s32 action=BtlAct_GetCurrent(fighter);
            extern s32 BtlCharApi_GetUnkD74Diff(s32);
            const char *circleAt = getenv("BT4_CHAIN_CIRCLE");
            const s32 finish = circleAt &&
                BtlCharApi_GetUnkD74Diff(BattleSide_GetObjId(0)) == atoi(circleAt);
            static s32 earlyCircleSent;
            const s32 earlyCircle = getenv("BT4_CHAIN_EARLY_CIRCLE") != NULL;
            if (action>=0x5A && action<=0x5D && (finish||BtlChar_TestFlag(fighter,0x5B)) &&
                (!finish || !earlyCircle || !earlyCircleSent)) {
                if (finish && earlyCircle) {
                    TagRelay_Check("circle_pressed_before_last_contact",!BtlChar_TestFlag(fighter,0x5B));
                    earlyCircleSent=1;
                }
                gPad[0].held=gPad[0].pressed=finish?PAD_CIRCLE:PAD_TRIANGLE;
                gPad[0].gameHeld=gPad[0].gamePressed=finish?PADG_CIRCLE:PADG_TRIANGLE;
            }
        }
        if(!sent&&((early&&!vanish)?sRelayTestTick==20+hold:
            sTagAirCombo[0].phase==AIR_CONTACT&&TagAirCombo_CanFollow(BtlAct_GetCurrent(BtlChar_Get(1))))){
            gPad[0].gameHeld=gPad[0].gamePressed=PADG_TRIANGLE;
            gPad[0].held=gPad[0].pressed=PAD_TRIANGLE;
            if(vanish){
                if(*vanish=='l')gPad[0].left[0]=-1.f;
                if(*vanish=='r')gPad[0].left[0]=1.f;
                if(*vanish=='u')gPad[0].left[1]=-1.f;
                if(*vanish=='d')gPad[0].left[1]=1.f;
            }else{
                gPad[0].gameHeld|=PADG_R1;gPad[0].gamePressed|=PADG_R1;
                gPad[0].held|=PAD_R1;gPad[0].pressed|=PAD_R1;
            }
            sent=1;
        }
        return;
    }
    if(sRelayTestTick==25){
        extern s32 BtlSuper_GetHitDirKind(void *,s32);
        for(i=0;i<3;++i)BtlChar_SetFlag(BtlChar_Get(i),5);
        for(i=0;i<2;++i){s32 a=i?2:0;
            sRelayTestKi[i]=BtlSide_GetKi(a);sRelayTestCost[i]=BtlSuper_GetKiCost(BtlChar_Get(a),2);
            fprintf(stderr,"tag relay fixture: actor=%d beam=%d type=%d kind=%d cost=%d\n",a,
                TagRelay_FirstBeam(a),BtlSuper_GetType(BtlChar_Get(a),2),BtlSuper_GetHitDirKind(BtlChar_Get(a),2),sRelayTestCost[i]);
        }
        if(sRelayTestCase==8){
#ifdef BT4_TAG_TEAM_PREVIEW
            extern void Port_DevRulesRequest(unsigned,s32);extern unsigned Port_DevRulesRequested(void);
            Port_DevRulesRequest(31,1);
            TagRelay_Check("test_build_rejects_dev_rule_requests",Port_DevRulesRequested()==0);
            TagRelay_Check("test_build_has_no_shared_cheats",!DevRules_Online()&&!DevRules_Flags());
#else
            TagRelay_Check("requires_normal_test_build",0);
#endif
            fprintf(stderr,"tag relay result: case=8 %s\n",sRelayTestFailed?"FAIL":"PASS");fflush(NULL);exit(sRelayTestFailed?3:0);
        }
        if(sRelayTestCase==6){
            TagRelay_Hit(0,1,3,0xB);TagRelay_Check("ordinary_hit_does_not_start_chain",!sTagRelay[1].state);
            TagRelay_Hit(0,2,17,0xD5);TagRelay_Check("friendly_hit_does_not_start_chain",!sTagRelay[2].state);
            TagRelay_Check("guard_and_armor_not_converted",TagRelay_Reaction(0,1,1,0xD5)==1&&TagRelay_Reaction(0,1,2,0xD5)==2);
            TagRelay_Reset();TagRelay_Check("restart_clears_all_cues",!sTagRelay[1].state&&sTagRelayAction[0]==-1&&sTagRelayStrike[0]==-1);
            fprintf(stderr,"tag relay result: case=6 %s\n",sRelayTestFailed?"FAIL":"PASS");fflush(NULL);exit(sRelayTestFailed?3:0);
        }
        BtlAct_Request(BtlChar_Get(0),0x52);
    }
    if(sRelayTestCase!=5&&sRelayTestTick>25&&TagRelay_Eligible(0,1)){
        gPad[0].gameHeld=gPad[0].gamePressed=PADG_CROSS;gPad[0].held=gPad[0].pressed=PAD_CROSS;
    }
    if(sRelayTestCase==7&&TagRelay_Eligible(2,1)&&sTagRelay[1].age>=3){
        gPad[1].gameHeld=gPad[1].gamePressed=PADG_CROSS;gPad[1].held=gPad[1].pressed=PAD_CROSS;
    }
    /* The first launcher follows the fight with an ordinary native dash,
     * rather than standing hundreds of units behind the travelling victim. */
    if(sRelayTestCase!=5&&sTagRelay[1].state==1&&sTagRelay[1].last==0&&TagAssist_Idle(0))
        BtlAct_Request(BtlChar_Get(0),0x19);
    if(sRelayTestCase==7&&sTagRelay[1].state==1&&sTagRelay[1].last==2&&TagAssist_Idle(2))
        BtlAct_Request(BtlChar_Get(2),0x19);
    if(sRelayTestCase==5&&sRelayTestTick==26){
        /* Expiry test uses a human ally who never accepts. */
        BattleSide *ally=TagBattle_ExtraSide(2);ally->control=BTL_CONTROL_PAD;ally->pad=1;
        *(s32 *)((u8 *)BtlChar_Get(2)+4)=1;*(s32 *)((u8 *)BtlChar_Get(2)+0x1278)=0;
    }
    if(sRelayTestCase==2&&sTagRelay[1].links==3)BtlMember_GetActiveGauge(BtlChar_Get(2))[3]=0;
    if(sRelayTestCase==4){
        if(sRelayTestTick==60){sRelayTestPause=sTagRelay[1].ticks;Battle_GetWork()->flags|=BATTLE_FLAG_PAUSE;}
        if(sRelayTestTick==90){TagRelay_Check("pause_freezes_window",sRelayTestPause==sTagRelay[1].ticks);Battle_GetWork()->flags&=~BATTLE_FLAG_PAUSE;}
    }
}
static void TagRelay_TestInput(void){
    if(!TagRelay_TestOn())return;
    extern void BtlCharApi_SetInjectedInput(s32,u32,f32,f32);
    for(s32 i=0;i<TagBattle_Count();++i)if(BattleSide_GetControl(i)!=BTL_CONTROL_PAD)
    {
        const char *guard=getenv("BT4_ASSAULT_GUARD_TEST");
        const s32 hold=i==1&&((guard&&(*guard=='t'?sRelayTestTick==45:sRelayTestTick>=24)) ||
            (getenv("BT4_SMASH_GUARD_TEST") && sRelayTestTick>=24));
        BtlCharApi_SetInjectedInput(BattleSide_GetObjId(i),hold?1:0,0,0);
    }
}
static void TagRelay_TestAfter(void){
    if(!TagRelay_TestOn())return;
    s32 i;
    if(sRelayTestCase==10){
        if (getenv("BT4_VOLLEY_TEST")) {
            static s32 entered, cost, beforeKi, oldHp, hits, damage;
            const s32 donor = getenv("BT4_VOLLEY_DONOR_TEST") != NULL;
            const s32 current = BtlAct_GetCurrent(BtlChar_Get(0));
            if (getenv("BT4_VOLLEY_CAPTURE")) {
                extern void Port_TagUiCapture(s32);
                if (sRelayTestTick == 48 || sRelayTestTick == 65 ||
                    sRelayTestTick == 73 || sRelayTestTick == 82)
                    Port_TagUiCapture(sRelayTestTick);
            }
            extern s32 BtlAnim_GetId(void *);
            if (sRelayTestTick % 8 == 0)
                fprintf(stderr,"volley trace tick=%d act=%x anim=%x victim=%x\n",sRelayTestTick,current,
                        BtlAnim_GetId(BtlChar_Get(0)),BtlAct_GetCurrent(BtlChar_Get(1)));
            const s32 hp = ((s32 *)BtlMember_GetActiveGauge(BtlChar_Get(1)))[0];
            if (!entered && current != 0x107) {
                beforeKi = BtlSide_GetKi(0);
                oldHp = hp;
            }
            if (current == 0x107 && !entered) {
                entered = 1;
                cost = beforeKi - BtlSide_GetKi(0);
                fprintf(stderr,"volley start tick=%d ki-cost=%d\n",sRelayTestTick,cost);
            }
            if (entered && hp < oldHp && sRelayTestTick < sVolleyTestStart + 145) {
                ++hits;
                damage += oldHp - hp;
                oldHp = hp;
            }
            const s32 restored = current == 0x11C && sVolleyTestStart &&
                sRelayTestTick >= sVolleyTestStart + 145;
            if ((donor && entered && current == 0xB && hits) || restored || sRelayTestTick >= 500) {
                fprintf(stderr,"volley outcome: hits=%d damage=%d ki-cost=%d\n",hits,damage,cost);
                TagRelay_Check("volley_native_action_and_cost",entered && cost == 40000);
                TagRelay_Check("volley_hits_target",hits > 0);
                if (getenv("BT4_VOLLEY_TRANSFORM_TEST"))
                    TagRelay_Check("volley_after_transform_to_ssj2",
                        sVolleyTestStart > 20 && BtlCharApi_GetChara(BattleSide_GetObjId(0)) == 16);
                if (!donor)
                    TagRelay_Check("quiet_rage_original_input_restored",restored);
                exit(sRelayTestFailed ? 3 : 0);
            }
            return;
        }
        static s32 buffered,lift,chase,punch,punchAction,landed;
        s32 a=BtlAct_GetCurrent(BtlChar_Get(0)),b=BtlAct_GetCurrent(BtlChar_Get(1));
        if(getenv("BT4_ASSAULT_TEST")){
            static s32 struck,landed;
            if (getenv("BT4_ASSAULT_SCOPE_TEST") && !TagBattle_Active()) {
                if (sRelayTestTick >= 120) {
                    TagRelay_Check("duel_chord_does_not_trigger_tag_assault",sAssaultPayments==0 && !sAssaultTestGuard);
                    exit(sRelayTestFailed ? 3 : 0);
                }
                return;
            }
            if (getenv("BT4_ASSAULT_STAGGER_TEST") && sRelayTestTick >= 19 && sRelayTestTick <= 25)
                fprintf(stderr,"assault chord tick=%d action=%x free=%d locked=%d\n",
                        sRelayTestTick,a,BtlChar_IsFree(BtlChar_Get(0)),BtlChar_TestFlag(BtlChar_Get(0),5));
            if(getenv("BT4_ASSAULT_PROFILE")&&a==0x60){
                extern s32 BtlAnim_GetId(void *);
                extern f32 BtlAnim_GetFrame(void *),BtlAct_GetChargeRate(void *);
                void *fighter=BtlChar_Get(0);
                fprintf(stderr,"assault profile tick=%d anim=%x frame=%.2f rate=%.2f gap=%.2f\n",
                    sRelayTestTick,BtlAnim_GetId(fighter),BtlAnim_GetFrame(fighter),
                    BtlAct_GetChargeRate(fighter),sqrtf(TagAssist_Distance(0,1)));
            }
            if(sAssaultPayments && a==(getenv("BT4_ASSAULT_MEDIUM_TEST")?0x44:0x60)){
                if(!struck){
                    const s32 delay = getenv("BT4_ASSAULT_STAGGER_TEST") ? 2 : 0;
                    TagRelay_Check("assault_native_windup_started_on_schedule",
                        sRelayTestTick==delay+(getenv("BT4_ASSAULT_MEDIUM_TEST")?46:
                           getenv("BT4_ASSAULT_GIANT_TEST")?41:45));
                    struck=1;
                }
                landed|=BtlChar_TestFlag(BtlChar_Get(0),0x5B)!=0;
            }
            if (getenv("BT4_ASSAULT_REUSE_TEST")) {
                if (sAssaultPayments >= 2 || sRelayTestTick >= 109) {
                    TagRelay_Check("assault_reused_before_old_cooldown",sAssaultPayments == 2);
                    exit(sRelayTestFailed ? 3 : 0);
                }
                return;
            }
            const char *follow = getenv("BT4_ASSAULT_FOLLOW_TEST");
            if (follow) {
                if (a==0x6E || (a>=0x5A && a<=0x5D) || sRelayTestTick >= 120) {
                    extern s32 BtlAct_SmashVanishDirection(void *,f32 *,f32 *);
                    f32 yaw,pitch;
                    const s32 direction = BtlAct_SmashVanishDirection(BtlChar_Get(0),&yaw,&pitch);
                    TagRelay_Check("assault_followup_uses_expected_action",landed &&
                        (*follow=='c' ? a==0x6E : direction==1));
                    exit(sRelayTestFailed ? 3 : 0);
                }
                return;
            }
            if (getenv("BT4_ASSAULT_RECOVERY_TEST")) {
                extern s32 BtlAssault_TestRecovery(s32);
                static s32 expected = -1, elapsed;
                const s32 remaining = BtlAssault_TestRecovery(0);
                if (expected < 0 && remaining > 0) {
                    expected = remaining;
                    fprintf(stderr,"assault recovery start tick=%d duration=%d\n",sRelayTestTick,expected);
                    if (getenv("BT4_ASSAULT_WHIFF_TEST"))
                        TagRelay_Check("assault_whiff_resolves_after_active_window",sRelayTestTick == 55);
                    TagRelay_Check("assault_recovery_initial",
                        expected == (getenv("BT4_ASSAULT_GUARD_TEST") ? 25 : 30));
                } else if (expected > 0) {
                    ++elapsed;
                    TagRelay_Check("assault_recovery_decrements_once", remaining == expected - elapsed);
                    if (remaining == 0) exit(sRelayTestFailed ? 3 : 0);
                }
                if (sRelayTestTick >= 120) {
                    TagRelay_Check("assault_recovery_completed", 0);
                    exit(3);
                }
                return;
            }
            const char *guard=getenv("BT4_ASSAULT_GUARD_TEST");
            if(landed||sAssaultTestGuard||sRelayTestTick>=120){
                if(landed||sAssaultTestGuard)
                    fprintf(stderr,"tag relay: assault outcome tick=%d activation=20\n",sRelayTestTick);
                if(getenv("BT4_ASSAULT_MEDIUM_TEST")&&(landed||sAssaultTestGuard))
                    TagRelay_Check("assault_medium_contact_at_frame_29",sRelayTestTick==49);
                if(guard&&*guard=='t')
                    TagRelay_Check("assault_timed_guard_blocked",struck&&sAssaultTestGuard&&!landed);
                else
                    TagRelay_Check("assault_native_strike_landed",struck&&landed&&!sAssaultTestGuard);
                exit(sRelayTestFailed?3:0);
            }
            return;
        }
        if(getenv("BT4_SWAY_TEST")){
            static s32 startHit, counterHit, continued, finished, neutral, powered, poweredHit, previous=-1;
            if(a!=previous){
                fprintf(stderr,"sway trace tick=%d action=%x victim=%x\n",sRelayTestTick,a,b);
                previous=a;
            }
            if(a==0x6A&&BtlChar_TestFlag(BtlChar_Get(0),0x5B))startHit=1;
            if(a>=0x9E&&a<=0xA2&&BtlChar_TestFlag(BtlChar_Get(0),0x5B))counterHit=1;
            if(counterHit&&a==0xB)neutral=1;
            if(counterHit&&!neutral&&(a==0x93||a==0xA3)){
                continued=1;
            }
            if(continued&&(a==0xA7||a==0xA8)){
                powered|=BtlChar_TestFlag(BtlChar_Get(0),6)!=0;
                poweredHit|=BtlChar_TestFlag(BtlChar_Get(0),0x5B)!=0;
            }
            if(getenv("BT4_SWAY_SPARKING")){
                if(poweredHit&&(a==0x115||a==0x116||a==0x118||a==0x119||a==0x127||a==0x128))
                    finished=1;
            }else if(*getenv("BT4_SWAY_TEST")=='v'){
                static s32 vanishHits, previousHp;
                const s32 hp = ((s32 *)BtlMember_GetActiveGauge(BtlChar_Get(1)))[0];
                if(counterHit&&!neutral&&a>=0x5A&&a<=0x5D){
                    continued=1;
                    if(hp<previousHp&&BtlChar_TestFlag(BtlChar_Get(0),0x5B)){
                        fprintf(stderr,"sway vanish impact tick=%d hp=%d\n",sRelayTestTick,hp);
                        ++vanishHits;
                    }
                }
                previousHp=hp;
                finished=vanishHits>=2;
            }else if(continued&&a==0x95)finished=1;
            if(finished||sRelayTestTick>=220){
                TagRelay_Check("sway_native_counter_start_landed",startHit);
                TagRelay_Check("sway_native_counter_finish_landed",counterHit);
                TagRelay_Check("sway_native_ki_blast_chain_started",continued);
                TagRelay_Check("sway_native_ki_blast_chain_finished",finished);
                if(getenv("BT4_SWAY_SPARKING")){
                    TagRelay_Check("sway_sparking_branch_landed",powered&&poweredHit);
                    TagRelay_Check("sway_sparking_technique_finisher_started",finished);
                }
                exit(sRelayTestFailed?3:0);
            }
            return;
        }
        if(getenv("BT4_WEAK_VANISH_TEST")){
            static s32 contacted,vanished,attempted;
            if(a>=0x47&&a<=0x52&&BtlChar_TestFlag(BtlChar_Get(0),0x5B)){
                contacted=1;
                attempted|=(gPad[0].pressed&PAD_TRIANGLE)!=0;
            }
            if(a>=0x5A&&a<=0x5D)vanished=1;
            if(sRelayTestTick==120){
                fprintf(stderr,"weak vanish contact=%d attempted=%d started=%d\n",contacted,attempted,vanished);
                TagRelay_Check("weak_smash_vanish_rejected",contacted&&attempted&&!vanished);
                exit(sRelayTestFailed?3:0);
            }
            return;
        }
        if (getenv("BT4_DRAGON_DASH_VANISH_TEST")) {
            static s32 pursued, upStrike, vanish, oldStrike, newStrike, previous = -1;
            extern s32 BtlAnim_GetId(void *);
            if (a != previous) {
                fprintf(stderr,"dash follow-up tick=%d action=%x target=%x\n",sRelayTestTick,a,b);
                previous = a;
            }
            pursued |= a == 0x19;
            upStrike |= pursued && ((a >= 0x53 && a <= 0x59) || (a >= 0x6B && a <= 0x6F));
            if (upStrike && a >= 0x5A && a <= 0x5D) {
                const s32 animation = BtlAnim_GetId(BtlChar_Get(0));
                vanish = 1;
                oldStrike |= animation == 0x64;
                newStrike |= animation == 0x4C;
            }
            const s32 hit = vanish && a >= 0x5A && a <= 0x5D &&
                BtlChar_TestFlag(BtlChar_Get(0),0x5B);
            if (hit || sRelayTestTick >= 240) {
                TagRelay_Check("dragon_dash_up_strike_started",upStrike);
                TagRelay_Check("dragon_dash_vanish_new_animation_only",newStrike && !oldStrike);
                TagRelay_Check("dragon_dash_vanish_hit",hit);
                exit(sRelayTestFailed ? 3 : 0);
            }
            return;
        }
        if (getenv("BT4_SMASH_GUARD_TEST")) {
            if (b == 0xC9 || sRelayTestTick >= 120) {
                TagRelay_Check("level_three_smash_breaks_guard",b == 0xC9);
                exit(sRelayTestFailed ? 3 : 0);
            }
            return;
        }
        if(getenv("BT4_WEAK_SMASH_TEST")){
            static s32 contacted,chased;
            if(BtlChar_TestFlag(BtlChar_Get(0),0x5B))contacted=1;
            if(a==0x19)chased=1;
            if(sRelayTestTick==120){
                TagRelay_Check("weak_smash_hit_without_heavy_pursuit",contacted&&!chased);
                exit(sRelayTestFailed?3:0);
            }
            return;
        }
        if(getenv("BT4_CHAIN_REPEAT")){
            static s32 first,second,previous=-1;
            extern s32 BtlAct_SmashVanishDirection(void *,f32 *,f32 *);
            extern s32 BtlCharApi_GetUnkD74Diff(s32);
            const s32 remaining=BtlCharApi_GetUnkD74Diff(BattleSide_GetObjId(0));
            if (getenv("BT4_CHAIN_CIRCLE")) {
                static s32 atRequestedLink, firstLead, secondLead, finisher, slam;
                const s32 direct = getenv("BT4_CIRCLE_DIRECT") != NULL;
                if ((sRelayTestTick % 8) == 0)
                    fprintf(stderr,"circle trace tick=%d action=%x victim=%x remaining=%d gap=%d hit=%d\n",
                        sRelayTestTick,a,b,remaining,(s32)sqrtf(TagAssist_Distance(0,1)),
                        BtlChar_TestFlag(BtlChar_Get(0),0x5B)!=0);
                if (direct || (a >= 0x5A && a <= 0x5D &&
                    remaining == atoi(getenv("BT4_CHAIN_CIRCLE"))))
                    atRequestedLink = 1;
                if (atRequestedLink && a == 0x2B)
                    firstLead = 1;
                if (firstLead && a == 0x30)
                    secondLead = 1;
                if (secondLead && a == 0x9B)
                    finisher = 1;
                if (finisher && a == 0xBE && (b == 0xBF || b == 0xDE))
                    slam = 1;
                if ((slam && b == 0xDE) || sRelayTestTick >= 275) {
                    TagRelay_Check("circle_native_lightning_sequence",firstLead && secondLead && finisher);
                    TagRelay_Check("circle_native_slam_landed",slam && b == 0xDE);
                    exit(sRelayTestFailed?3:0);
                }
                return;
            }
            static s32 observed[2], sampleAt[2];
            static f32 launchOrigin[2][4];
            if (a>=0x5A && a<=0x5D && BtlChar_TestFlag(BtlChar_Get(0),0x5B) &&
                remaining>=1 && remaining<=2 && b==0xD5) {
                f32 yaw,pitch;
                const s32 link = 2-remaining;
                if (!observed[link] &&
                    BtlAct_SmashVanishDirection(BtlChar_Get(0),&yaw,&pitch)==1) {
                    observed[link]=1;
                    sampleAt[link]=sRelayTestTick;
                    BtlCharApi_GetBasePos(BattleSide_GetObjId(1),launchOrigin[link]);
                }
            }
            for (s32 link=0; link<2; ++link) if (observed[link] && sRelayTestTick==sampleAt[link]+7) {
                f32 pos[4];
                BtlCharApi_GetBasePos(BattleSide_GetObjId(1),pos);
                const f32 dx = pos[0]-launchOrigin[link][0];
                const f32 dz = pos[2]-launchOrigin[link][2];
                const f32 traveled = sqrtf(dx*dx+dz*dz);
                fprintf(stderr,"straight vanish link=%d traveled=%.1f victim=%x\n",link+1,traveled,b);
                if (link==0) first=traveled>12.0f;
                else second=traveled>12.0f;
            }
            if((first&&second)||sRelayTestTick==220){
                TagRelay_Check("straight_direction_first_and_second_launch",first&&second);
                exit(sRelayTestFailed?3:0);
            }
            previous=a;
            return;
        }
        if(getenv("BT4_PURSUIT_AUDIT")){
            static s32 initial,usedChecked;
            extern s32 BtlCharApi_GetUnkD74Diff(s32),BtlParam_GetUnk72(void *);
            const s32 remaining=BtlCharApi_GetUnkD74Diff(BattleSide_GetObjId(0));
            if(sRelayTestTick==19&&!getenv("BT4_PURSUIT_SPARKING_TEST")){
                initial=remaining;
                TagRelay_Check("shared_pursuit_normal_limit",initial==3);
            }
            if(sRelayTestTick==21&&getenv("BT4_PURSUIT_SPARKING_TEST")){
                const s32 native=BtlParam_GetUnk72(BtlChar_Get(0));
                initial=remaining;
                TagRelay_Check("shared_pursuit_sparking_limit",BtlChar_TestFlag(BtlChar_Get(0),6)&&
                    remaining==(native<2?3:native+1));
            }
            if(!usedChecked&&(a==0x19||(a>=0x5A&&a<=0x5D))){
                usedChecked=1;
                TagRelay_Check("new_combo_pursuit_limit_restored",remaining==initial);
            }
        }
        const char *vanish=getenv("BT4_AIR_VANISH");
        if(vanish){
            static s32 entered,hit;
            extern s32 BtlAct_SmashVanishDirection(void *,f32 *,f32 *);
            if(!entered&&a>=0x5A&&a<=0x5D){
                const s32 expect=*vanish=='l'?0x5A:*vanish=='r'?0x5B:*vanish=='u'?0x5C:0x5D;
                TagRelay_Check("solo_smash_vanish_selected_direction",a==expect);
                f32 yaw,pitch;
                const s32 direction=*vanish=='l'?2:*vanish=='r'?3:*vanish=='u'?4:*vanish=='d'?5:1;
                TagRelay_Check("solo_smash_vanish_hit_direction",
                    BtlAct_SmashVanishDirection(BtlChar_Get(0),&yaw,&pitch)==direction&&
                    (direction==4?pitch<0.0f:direction==5?pitch>0.0f:pitch==0.0f));
                entered=1;

            }
            if(entered&&a>=0x5A&&a<=0x5D){
                hit|=BtlChar_TestFlag(BtlChar_Get(0),0x5B)!=0;
                if(sRelayTestTick%4==0)fprintf(stderr,"vanish trace tick=%d gap=%d action=%x victim=%x lock=%d\n",
                    sRelayTestTick,(s32)sqrtf(TagAssist_Distance(0,1)),a,b,BtlChar_TestFlag(BtlChar_Get(0),5)!=0);
            }
            if (getenv("BT4_VANISH_TRAVEL_TEST")) {
                static s32 at;
                static f32 origin[4], expectedYaw;
                if (!at && hit) {
                    f32 pitch;
                    at=sRelayTestTick;
                    BtlAct_SmashVanishDirection(BtlChar_Get(0),&expectedYaw,&pitch);
                    BtlCharApi_GetBasePos(BattleSide_GetObjId(1),origin);
                }
                if ((at && sRelayTestTick==at+5)||sRelayTestTick>=200) {
                    f32 pos[4];
                    BtlCharApi_GetBasePos(BattleSide_GetObjId(1),pos);
                    const f32 y=pos[1]-origin[1];
                    const f32 horizontal=(pos[0]-origin[0])*sinf(expectedYaw)+
                        (pos[2]-origin[2])*cosf(expectedYaw);
                    fprintf(stderr,"directional vanish travel y=%.1f horizontal=%.1f victim=%x\n",y,horizontal,b);
                    TagRelay_Check("directional_vanish_actual_travel",at &&
                        (*vanish=='u'?y<-5.0f:*vanish=='d'?(y>5.0f||b==0xDD):horizontal>10.0f));
                    exit(sRelayTestFailed?3:0);
                }
                return;
            }
            if(hit||sRelayTestTick>=200){
                TagRelay_Check("solo_smash_vanish_hit",hit);
                if(hit){
                    extern s32 BtlHit_SmashVanishHeadingMatches(void *,f32,f32);
                    f32 yaw,pitch;
                    BtlAct_SmashVanishDirection(BtlChar_Get(0),&yaw,&pitch);
                    const s32 match=BtlHit_SmashVanishHeadingMatches(BtlChar_Get(1),yaw,pitch);
                    fprintf(stderr,"tag relay: vanish hit heading result=%d\n",match);
                    TagRelay_Check("solo_smash_vanish_applied_heading",match==1);
                }
                exit(sRelayTestFailed?3:0);
            }
            return;
        }
        if(sTagAirCombo[0].phase==AIR_BUFFERED)buffered=1;
        if(sTagAirCombo[0].phase==AIR_CONTACT||sTagAirCombo[0].phase==AIR_REQUESTED)lift=1;
        if(lift&&a==0x19&&!chase) {
            chase=1;
            if (getenv("BT4_COMBO_RESET_TEST")) {
                extern s32 BtlSide_GetComboHits(s32);
                TagRelay_Check("heavy_chase_resets_combo_hits",BtlSide_GetComboHits(0) == 0);
            }
        }
        if(chase&&sTagAirCombo[0].phase==AIR_PUNCH&&a==sTagAirCombo[0].punch&&!punch){
            TagRelay_Check("solo_air_combo_native_heavy_finish_action",a==0x60);
            punch=1;
            punchAction=a;
            fprintf(stderr,"tag air combo: punch entered gap=%d victim=%x\n",(int)sqrtf(TagAssist_Distance(0,1)),b);
        }
        if(punch&&a==punchAction&&BtlChar_TestFlag(BtlChar_Get(0),0x5B))landed=1;
        const s32 heavyReaction = landed && b == 0xCB;
        if(heavyReaction||sRelayTestTick>=200){
            TagRelay_Check("solo_air_combo_native_heavy_finish_reaction",heavyReaction);
            if (getenv("BT4_COMBO_RESET_TEST")) {
                extern s32 BtlSide_GetComboHits(s32);
                TagRelay_Check("heavy_finish_first_hit_of_new_combo",BtlSide_GetComboHits(0) == 1);
            }
            if(getenv("BT4_AIR_NATIVE"))
                TagRelay_Check("solo_air_combo_native_mode",!TagBattle_Active()&&
                    Battle_GetMode()==atoi(getenv("BT4_AIR_NATIVE"))&&
                    BtlCharApi_GetChara(BattleSide_GetObjId(0))==
                    (getenv("BT4_AIR_CHARA")?atoi(getenv("BT4_AIR_CHARA")):19));
            if(getenv("BT4_AIR_SMASH_EARLY"))
                TagRelay_Check("solo_air_combo_input_buffered_before_contact",buffered);
            TagRelay_Check("solo_air_combo_square_smash_contact",lift);
            TagRelay_Check("solo_air_combo_native_pursuit",chase);
            TagRelay_Check("solo_air_combo_native_heavy_hit",landed);
            exit(sRelayTestFailed?3:0);
        }
        return;
    }
    if(sRelayTestTick==150||sRelayTestTick==210){extern void Port_TagUiCapture(s32);Port_TagUiCapture(sRelayTestTick==150?101:102);}
    if(sTagRelay[1].links>sRelayTestMax){sRelayTestMax=sTagRelay[1].links;
        fprintf(stderr,"tag relay debug: idle=%d,%d distance=%d,%d target=%d,%d eligible=%d,%d pair=%d,%d\n",
            TagAssist_Idle(0),TagAssist_Idle(2),(s32)sqrtf(TagAssist_Distance(0,1)),(s32)sqrtf(TagAssist_Distance(2,1)),TagBattle_Target(0),TagBattle_Target(2),TagRelay_Eligible(0,1),TagRelay_Eligible(2,1),TagBattle_Pair(0),TagBattle_Pair(2));
        extern void Port_TagUiCapture(s32);Port_TagUiCapture(97+sRelayTestMax);}
    if(sRelayTestTick%30==0)fprintf(stderr,"tag relay trace: tick=%d actions=%X,%X,%X links=%d state=%d age=%d time=%d\n",
        sRelayTestTick,BtlAct_GetCurrent(BtlChar_Get(0)),BtlAct_GetCurrent(BtlChar_Get(1)),BtlAct_GetCurrent(BtlChar_Get(2)),
        sTagRelay[1].links,sTagRelay[1].state,sTagRelay[1].age,sTagRelay[1].ticks);
    if(sRelayTestTick%15==0&&sRelayTestTick<150){
        extern s32 BtlAtk_GetId(void *);extern f32 BtlOpp_GetYawFromFacing(void *);
        f32 p[4],q[4];BtlCharApi_GetBasePos(BattleSide_GetObjId(0),p);BtlCharApi_GetBasePos(BattleSide_GetObjId(1),q);
        fprintf(stderr,"tag relay positions: tick=%d own=%.0f,%.0f,%.0f target=%.0f,%.0f,%.0f gap=%d travel=%d free=%d frozen=%d\n",sRelayTestTick,p[0],p[1],p[2],q[0],q[1],q[2],(s32)sqrtf(TagAssist_Distance(0,1)),sTagRelayTravel[0],BtlChar_IsFree(BtlChar_Get(0)),BtlChar_IsFrozen(BtlChar_Get(0)));
        fprintf(stderr,"tag relay contact gates: id=%X handled=%d contact=%d hit=%d miss=%d atkvoid=%d defvoid=%d yaw=%.2f marker=%d\n",
            BtlAtk_GetId(BtlChar_Get(0)),BtlChar_TestFlag(BtlChar_Get(0),0x60),BtlChar_TestFlag(BtlChar_Get(0),0x65),BtlChar_TestFlag(BtlChar_Get(0),0x5B),BtlChar_TestFlag(BtlChar_Get(0),0x5C),BtlChar_TestFlag(BtlChar_Get(0),0xBA),BtlChar_TestFlag(BtlChar_Get(1),0x42),BtlOpp_GetYawFromFacing(BtlChar_Get(0)),sTagRelayStrike[0]);
    }
    if(sRelayTestTick>=95&&sRelayTestTick<=115){
        u8 *c=(u8 *)BtlChar_Get(1);
        fprintf(stderr,"tag relay victim: tick=%d act=%X request=%X react=%X frame=%d timer=%d boundary=%d\n",sRelayTestTick,BtlAct_GetCurrent(c),BtlAct_GetRequested(c),*(s32 *)(c+0xFB0),*(s32 *)(c+0x964),*(s32 *)(c+0x3D8),BtlChar_TestFlag(c,0x14));
    }
    for(i=0;i<2;++i){s32 a=i?2:0,action=BtlAct_GetCurrent(BtlChar_Get(a));
        if(action>=0x106&&action<=0x111&&!(sRelayTestBeam&(1<<i))){
            sRelayTestBeam|=1<<i;
            TagRelay_Check(i?"helper_first_native_move_cost":"leader_first_native_move_cost",
                BtlSide_GetKi(a)<=sRelayTestKi[i]-sRelayTestCost[i]+1000);
        }
    }
    if(BtlCharApi_GetHp(1)<200000)sRelayTestDamage=1;
    if(sRelayTestTick==660){
        if(sRelayTestCase==5)TagRelay_Check("no_helper_no_links",sRelayTestMax==0&&!sTagRelay[1].state);
        else{
            TagRelay_Check("three_real_alternating_launches",sRelayTestMax==3);
            TagRelay_Check("native_melee_dealt_damage",sRelayTestDamage);
            TagRelay_Check(sRelayTestCase==2?"no_ki_no_finisher":"both_first_beams_started",sRelayTestCase==2?!sRelayTestBeam:sRelayTestBeam==3);
        }
        fprintf(stderr,"tag relay result: case=%d %s\n",sRelayTestCase,sRelayTestFailed?"FAIL":"PASS");fflush(NULL);exit(sRelayTestFailed?3:0);
    }
}
