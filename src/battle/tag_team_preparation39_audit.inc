/* Opt-in native-engine integration: assisted stocks/quiet CPU and scripted
 * native movement. No fighter placement writes, teleport or stand-in engine. */
static void fusion_engine39(void){
 static s32 tick,invited,stage,at,progress,seen;static f32 start[4];
 s32 mode=atoi(getenv("BT4_PREP39_TEST"));BtlMgrChr*c=BtlChar_Get(0);TagFusionSlot*s=&sFusion[0];
 extern void BtlCharApi_SetInjectedInput(s32,u32,f32,f32),BtlMember_AddHealth(BtlMgrChr*,s32);
 extern void Port_TagUiCapture(s32),BtlInput_Sample(void*);
 extern s32 BtlMember_Damage(BtlMgrChr*,s32,s32);
 ++tick;
 if(tick==15)for(s32 i=0;i<TagBattle_Count();++i){BtlMgrChr*q=BtlChar_Get(i);q->unk1300=1;BtlMember_GetActive(q)->gauge.ki=65000;BtlMember_GetActive(q)->gauge.blast=500000;}
 if(mode==5){
  if(tick<30||!fusion_idle(0)||!fusion_idle(2)||!fusion_idle(3))return;
  s32 recipe=-1;
  for(s32 i=0;i<3;i++)if(fusion_choice_ready(0,2,i)&&fusion_choice_ready(0,3,i))recipe=i;
  hp37_check("two_vegeta_slots_eligible",recipe>=0);
  sFusion[2].state=F_INVITE;
  hp37_check("busy_first_slot_does_not_hide_second",fusion_choice_partners(0,recipe)==(1<<3));
  sFusion[2].state=F_IDLE;
  Pad *pad=TagBattle_CommandPad(0);Pad previous=*pad;
  pad->held=pad->pressed=0;
  pad->left[0]=recipe==0?-.9f:recipe==2?.9f:0;pad->left[1]=recipe==1?-.9f:0;
  sChoiceMode[0]=2;sChoiceArmed[0]=1;fusion_menu_read(0);
  s32 available=0;
  hp37_check("recipe_opens_second_wheel",sChoiceMode[0]==3&&!sFusion[0].state);
  hp37_check("slot_positions_distinct",BtlModern42_Partner(0,0,&available)==2&&available&&BtlModern42_Partner(0,1,&available)==3&&available);
  sFusion[2].state=F_INVITE;
  hp37_check("unavailable_slot_keeps_direction",BtlModern42_Partner(0,0,&available)==2&&!available);
  sFusion[2].state=F_IDLE;
  pad->left[0]=0;pad->left[1]=0;fusion_menu_read(0);
  pad->left[1]=-.9f;fusion_menu_read(0);
  hp37_check("only_second_vegeta_invited",sFusion[0].peer==3&&sFusion[3].peer==0&&sFusion[3].state==F_INVITE&&sFusion[2].state==F_IDLE);
  *pad=previous;exit(0);
 }
 if(mode==3&&tick>=30&&fusion_idle(0)){
  Pad*p=&gPad[0];Pad save=*p;s32 old=TagBattle_Target(0),armed;
  p->held=p->pressed=PAD_L3;p->data[17]=0x90;BtlInput_Sample(c);
  hp37_check("L3_disabled_real_target_unchanged",TagBattle_Target(0)==old);
  p->data[17]=0xA0;BtlInput_Sample(c);
  hp37_check("L3_enabled_changes_real_target",TagBattle_Target(0)!=old);old=TagBattle_Target(0);
  p->pressed=0;BtlInput_Sample(c);hp37_check("held_L3_no_repeat",TagBattle_Target(0)==old);
  p->pressed=PAD_L3;sChoiceMode[0]=1;BtlInput_Sample(c);
  hp37_check("wheel_L3_does_not_switch_target",TagBattle_Target(0)==old&&BtlModern36_Wheel(0,&armed)==1);
  sChoiceMode[0]=0;p->held=PAD_L3|PAD_R3;BtlInput_Sample(c);
  hp37_check("native_switch_chord_no_target_change",TagBattle_Target(0)==old);
  *p=save;fprintf(stderr,"prep39 target native PASS\n");exit(0);
 }
 if(mode==3)return;
 if(!invited&&tick>=30&&fusion_idle(0)&&fusion_idle(2)){
  hp37_check("preparation_option_loaded",sFusionPrepEnabled==(mode==1||mode==4));
  for(s32 i=0;i<3;++i)if(fusion_compatible(0,2,i)&&BtlParam_GetUnkB1(c,i)==1){fusion_invite(0,2,i);invited=tick;break;}
 }
 if(invited&&!seen&&s->state==F_NATIVE){
  if(mode==2){hp37_check("disabled_skips_preparation_delay",tick-invited<5);fprintf(stderr,"prep39 OFF native PASS\n");exit(0);}
  hp37_check("enabled_finished_after_resume",stage==4);seen=tick;
 }
 if(mode==4&&s->state==F_INVITE&&s->accepted){
  if(tick==invited+8||tick==invited+15){s32 x,y;
   hp37_check("radar_reciprocal_partner",TagFusion_RadarPartner(0,&x)==2&&TagFusion_RadarPartner(2,&y)==0);
   hp37_check("radar_shared_phase",x==y&&x>=0&&x<30);
   hp37_check("radar_unrelated_actor_not_marked",TagFusion_RadarPartner(1,&x)==-1);
   Port_TagUiCapture(tick==invited+8?41:42);
  }
  if(tick>=invited+35){s32 phase;
   hp37_check("outside_natural_radius_no_countdown",sFusionRadius==20&&fusion_distance(0,2)>400&&s->prepare==0);
   hp37_check("outside_radius_no_resource_cost",BtlMember_GetActive(c)->gauge.blast==500000);
   fusion_cancel(0);stage=4;
   hp37_check("radar_clears_after_cancel",TagFusion_RadarPartner(0,&phase)==-1&&TagFusion_RadarPartner(2,&phase)==-1);
   /* Let queued render frames drain before the cancellation capture. */
  }
 }
 if(mode==4&&stage==4&&tick==invited+40)Port_TagUiCapture(43);
 if(mode==4&&stage==4&&tick>=invited+45){fprintf(stderr,"prep40 actual native radar guidance PASS\n");exit(0);}
 if(mode==1&&s->state==F_INVITE&&s->accepted){
  if(!stage&&s->prepare>=5){
   stage=1;at=tick;BtlCharApi_GetBasePos(BattleSide_GetObjId(0),start);
   fprintf(stderr,"prep39 initial actual distance2=%f configured_radius=%d\n",fusion_distance(0,2),sFusionRadius);
  }
  if(stage==1){
   gPad[0].held=PAD_RIGHT;gPad[0].gameHeld=PADG_RIGHT;gPad[0].left[0]=gPad[0].gameLeft[0]=.8f;
   if(tick==at+5)progress=s->prepare;
   if(tick==at+15){f32 p[4];BtlCharApi_GetBasePos(BattleSide_GetObjId(0),p);
    hp37_check("native_movement_observed",p[0]!=start[0]||p[1]!=start[1]||p[2]!=start[2]);
    hp37_check("moving_resets_countdown",s->prepare==0);
    gPad[0].held=gPad[0].gameHeld=0;gPad[0].left[0]=gPad[0].gameLeft[0]=0;stage=2;
   }
  }else if(stage==2&&s->prepare>3){
   s32 t0,t1,n0,n1,r0,r1;hp37_check("both_head_timers_available",TagFusion_Preparation(0,&t0,&n0,&r0)&&TagFusion_Preparation(2,&t1,&n1,&r1));
   hp37_check("both_head_timers_identical",t0==t1&&n0==n1&&r0&&r1);
   progress=s->prepare;BtlMember_AddHealth(c,1);stage=3;Port_TagUiCapture(40);
  }else if(stage==3&&s->prepare>progress+2){
   hp37_check("healing_does_not_restart_preparation",s->prepare>progress);
   BtlMgrChr *partner=BtlChar_Get(2);
   s32 oldHp=BtlMember_GetActive(partner)->gauge.health;
   BtlMember_Damage(partner,100,0x1FB);
   hp37_check("damage_to_either_partner_resets_shared_timer",
       BtlMember_GetActive(partner)->gauge.health<oldHp&&s->prepare==0);
   stage=4;
  }
 }
 if(mode==1&&seen&&s->state==F_FUSED){fprintf(stderr,"prep39 ON actual native fusion PASS\n");exit(0);}
 if(tick>900){fprintf(stderr,"prep39 incomplete mode=%d stage=%d state=%d progress=%d action=%d/%d distance2=%f\n",mode,stage,s->state,s->prepare,BtlAct_GetCurrent(c),BtlAct_GetCurrent(BtlChar_Get(2)),fusion_distance(0,2));exit(39);}
}
