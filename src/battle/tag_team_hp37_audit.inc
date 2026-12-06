
static void hp37_check(const char*name,s32 ok){fprintf(stderr,"hp37 %s=%s\n",name,ok?"PASS":"FAIL");if(!ok)exit(37);}
static void fusion_hp37(void){
 static s32 tick,setup,invited,seen,acted,prehit,commitHit,a0,b0,ma,mb,ea,eb,caseId,autoAccepted,rounds,transformFrom,transformTicks;
 BtlMgrChr*c=BtlChar_Get(0);TagFusionSlot*s=&sFusion[0];BtlMgrGauge*g=&BtlMember_GetActive(c)->gauge;
 extern s32 BtlMember_Damage(BtlMgrChr*,s32,s32);extern void BtlMember_AddHealth(BtlMgrChr*,s32);
 ++tick;if(!caseId)caseId=atoi(getenv("BT4_HP37_CASE"));
 if(!setup&&tick==15){
  setup=1;
  for(s32 i=0;i<TagBattle_Count();i++){BtlMgrChr*other=BtlChar_Get(i);BtlMgrGauge*q=&BtlMember_GetActive(other)->gauge;
   q->ki=65000;q->blast=q->blastMax=500000;other->unk1300=1;
  }
  if(caseId==4){BtlMember_Damage(BtlChar_Get(1),10000000,0x1FB);BtlAct_Request(BtlChar_Get(1),0xD8);}
  a0=g->health;ma=g->healthMax;b0=BtlMember_GetActive(BtlChar_Get(2))->gauge.health;mb=BtlMember_GetActive(BtlChar_Get(2))->gauge.healthMax;
  hp37_check("actual_HP_Editing_rules_loaded",caseId==12 ?
     !TagBattle_HealthRule(0)&&!TagBattle_HealthRule(2) : TagBattle_HealthRule(0)&&TagBattle_HealthRule(2));
  if(caseId==3||caseId==4||caseId==5||(caseId>=20&&caseId<=25))hp37_check("low_HP_initial_conditions",a0==1000&&ma==10000&&b0==500&&mb==10000);
  else if(caseId==1||caseId==11)hp37_check("full_HP_initial_conditions",a0==50000&&ma==50000&&b0==50000&&mb==50000);
  else if(caseId==15||caseId==16)hp37_check("transformation_multiplier_loaded",TagBattle_HealthRule(0)->multiplier==10);
  else if(caseId==6||caseId==7)hp37_check("scaled_initial_conditions",TagBattle_HealthRule(0)->multiplier==(caseId==6?10:100)&&TagBattle_HealthRule(2)->multiplier==(caseId==6?15:100)&&a0==ma/10&&b0==(caseId==6?mb:mb/10));
  else if(caseId!=12&&caseId!=13&&caseId<17)hp37_check("unequal_HP_initial_conditions",a0==30000&&ma==50000&&b0==20000&&mb==50000);
  if(caseId==12){ BtlMember_Damage(c,10000,0x1FB);a0=g->health; }
  if(caseId==13)hp37_check("MAX_input_loaded",ma==F32_MAX_PRESET&&mb==F32_MAX_PRESET);
  fprintf(stderr,"hp37 setup case=%d a=%d/%d b=%d/%d assisted_resources=1 HP_from_settings=1\n",caseId,a0,ma,b0,mb);
 }
 if(caseId==18){
  extern void Bt4BodyChange_Queue(s32,s32);
  extern s32 Bt4BodyChange_Active(s32);
  BtlMgrChr *other=BtlChar_Get(1);
  BtlMgrMember *left=BtlMember_GetActive(c),*right=BtlMember_GetActive(other);
  if(tick==30){
   a0=left->gauge.health;ma=left->gauge.healthMax;
   b0=right->gauge.health;mb=right->gauge.healthMax;
   hp37_check("body_change_inputs",left->chara==86&&right->chara==3&&ma<mb);
   Bt4BodyChange_Queue(0,1);
   hp37_check("body_transaction_queued",Bt4BodyChange_Active(0));
  }
  if(tick>30&&!Bt4BodyChange_Active(0)){
   hp37_check("body_identity_moves_and_slots_remain",left->chara==3&&right->chara==86&&
     c->side==0&&other->side==1&&!TagBattle_Allied(0,1));
   hp37_check("body_current_and_max_HP_swapped",left->gauge.health==b0&&left->gauge.healthMax==mb&&
     right->gauge.health==a0&&right->gauge.healthMax==ma);
   const TagHealthRule *rule=TagBattle_HealthRule(0);
   hp37_check("body_multiplier_moves",rule&&rule->multiplier==10);
   fprintf(stderr,"hp37 native result PASS case=18\n");exit(0);
  }
  if(tick>700)exit(38);
  return;
 }
 if(caseId==15||caseId==16){
  if(tick>=30&&!transformTicks&&fusion_idle(0)){
   for(s32 i=0;i<4;++i)if(BtlParam_GetSlotId(c,i)==(caseId==16?43:4)&&BtlAct_QueueTransform(c,i)){
    a0=g->health;ma=g->healthMax;transformFrom=BtlMember_GetActive(c)->chara;
    transformTicks=tick;BtlAct_Request(c,BtlAct_GetQueued(c));break;
   }
  }
  if(transformTicks&&BtlMember_GetActive(c)->chara!=transformFrom){
   extern s32 BtlParam_GetUnkAD(BtlMgrChr *);
   s32 flags=BtlParam_GetUnkAD(c),delta=(flags&1?5000:0)+(flags&2?10000:0);
   if(caseId==16){
    delta+=10000;
    hp37_check("native_recovery_present",delta>0&&BtlMember_GetActive(c)->chara==43);
   }
   hp37_check("normal_transform_uses_native_absolute_delta",g->health==fusion_clamp(a0+delta,ma));
   hp37_check("normal_transform_keeps_HP_editing",g->healthMax==ma);
   fprintf(stderr,"hp37 native result PASS case=%d transformation_hp=%d/%d\n",caseId,g->health,g->healthMax);exit(0);
  }
  if(tick>600)exit(38);
  return;
 }
 if(tick>=30&&!invited&&fusion_idle(0)&&fusion_idle(2)){
  for(s32 i=0;i<3;i++)if(fusion_compatible(0,2,i)&&BtlParam_GetUnkB1(c,i)==(caseId==14?2:1)){fusion_invite(0,2,i);invited=1;break;}
 }
 if(invited&&!autoAccepted&&s->accepted&&(s->state==F_INVITE||s->state==F_NATIVE)){
  autoAccepted=1;hp37_check("offline_CPU_auto_accepts_without_input",BattleSide_GetControl(2)==BTL_CONTROL_CPU&&sFusion[2].accepted&&!sFusion[2].press);
 }
 if(caseId==10&&s->state==F_NATIVE&&!s->hp.base&&!commitHit){
  s32 before=g->health;BtlMember_Damage(c,1000,0x1FB);commitHit=1;
  hp37_check("precommit_native_damage_applied",g->health<before);a0=g->health;
 }
 if(caseId==11&&s->state==F_NATIVE&&s->hp.base>0&&!prehit){
  s32 before=g->health;BtlMember_Damage(c,37,0x1FB);s32 loss=before-g->health;BtlMember_AddHealth(c,19);prehit=1;
  hp37_check("preplay_actual_damage_recorded_before_heal",loss>0&&s->hp.damage==(s64)loss*F32_Q);
 }
 if(!seen&&s->state==F_FUSED){
  seen=tick;
  hp37_check("native_commit_original_snapshots",s->hp.hp[0]==a0&&s->hp.hp[1]==b0&&s->hp.maximum[0]==ma&&s->hp.maximum[1]==mb);
  double multiplier=(double)s->multiplierBase/s->multiplierNative;
  double missing=1.0-((double)a0/ma+(double)b0/mb)*0.5;
  s32 expected=(s32)(g->healthMax*(1.0-missing*(1.0-F32_Recovery(multiplier)))+0.5);
  if(caseId!=11)hp37_check("dynamic_initial_health",g->health==expected);
  if(caseId==6)hp37_check("fractional_mean_preserved",s->multiplierBase==25&&s->multiplierNative==2);
  if(caseId==12)hp37_check("editing_disabled_full_heal",g->health==g->healthMax);
  if(caseId==13)hp37_check("MAX_preserves_headroom",s->maxPreset&&g->healthMax<=F32_MAX_PRESET);
  fprintf(stderr,"hp37 committed case=%d initial=%d/%d ratio=%d/%d\n",caseId,g->health,g->healthMax,s->multiplierBase,s->multiplierNative);
  ea=a0;eb=b0;
 }
 if(caseId==14&&seen&&!transformTicks&&tick>=seen+1&&fusion_idle(0)){
  for(s32 i=0;i<4;++i)if(BtlParam_GetSlotId(c,i)!=0xFF&&BtlAct_QueueTransform(c,i)){
   BtlMember_Damage(c,g->health/2,0x1FB);
   transformFrom=BtlMember_GetActive(c)->chara;
   transformTicks=tick;
   BtlAct_Request(c,BtlAct_GetQueued(c));break;
  }
 }
 if(caseId==14&&transformTicks>0&&BtlMember_GetActive(c)->chara!=transformFrom){
  hp37_check("fused_transform_preserves_multiplier",
   g->healthMax==F32_AssignedMaximum(BtlMember_NativeMaximum(c,c->curMember),
        (double)s->multiplierBase/s->multiplierNative,s->maxPreset));
  hp37_check("fused_transform_preserves_fusion_recovery_record",s->hp.hp[0]==a0&&s->hp.hp[1]==b0);
  transformTicks=-1;
 }
 if(seen&&!acted&&tick>=seen+15){
  acted=1;
  if(caseId==25){s32 hp=g->health,bonus=s->hp.bonus;BtlMember_Damage(BtlChar_Get(1),10000000,0x1FB);hp37_check("later_enemy_KO_does_not_recalculate_bonus",s->hp.bonus==bonus&&g->health==hp);}
  else if(caseId==5){BtlMember_Damage(c,4000,0x1FB);BtlMember_AddHealth(c,3000);}
  else if(caseId==2||caseId==6||caseId==7){
   s32 before=g->health,amount=g->health/2;
   BtlMember_Damage(c,amount,0x1FB);hp37_check("actual_half_damage",before-g->health==amount);
   BtlMember_AddHealth(c,5000);
  }else if(caseId==8){s32 hp=g->health;BtlMember_Damage(c,1000,0x1FB);BtlMember_AddHealth(c,5000);hp37_check("native_freeze_no_damage_or_heal",g->health==hp&&s->hp.damage==0);}
  else if(caseId==9){BtlMember_Damage(c,g->health,0x1FB);BtlMember_AddHealth(c,10000);hp37_check("fused_KO_cannot_heal",g->health==0);ea=eb=0;}
 }
 if(seen&&!s->state&&!sFusion[2].state){
  /* Custom60 restores pre-fusion HP on separation unless the fusion was KO. */
  hp37_check("native_separation_exact_HP",BtlMember_GetActive(c)->gauge.health==ea&&BtlMember_GetActive(BtlChar_Get(2))->gauge.health==eb);
  hp37_check("original_maximums_restored",g->healthMax==ma&&BtlMember_GetActive(BtlChar_Get(2))->gauge.healthMax==mb);
  hp37_check("CPU_auto_accept_observed",autoAccepted);
  if(caseId==14)hp37_check("potara_transformation_observed",transformTicks==-1);
  hp37_check("original_slots_restored",BtlMember_GetActive(c)->chara==3&&BtlMember_GetActive(BtlChar_Get(2))->chara==31&&c->memberCount==1&&BtlChar_Get(2)->memberCount==1);
  if(caseId==6&&++rounds==1){
   invited=seen=acted=autoAccepted=0;
   g->blast=BtlMember_GetActive(BtlChar_Get(2))->gauge.blast=500000;
   return;
  }
  fprintf(stderr,"hp37 native result PASS case=%d restored=%d/%d\n",caseId,ea,eb);exit(0);
 }
 if(tick>1800){fprintf(stderr,"hp37 incomplete case=%d state=%d/%d invited=%d seen=%d\n",caseId,s->state,sFusion[2].state,invited,seen);exit(38);}
}
