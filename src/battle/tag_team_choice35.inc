#include "../../port/include/bt4_radial36.h"
enum { FUSION_WHEEL_HOLD = 12 };
static s32 sChoiceOpenHold[10];
static s32 sChoiceTap[10],sChoiceMode[10],sChoiceFocus[10],sChoiceArmed[10],sChoiceLatch[10];
static s32 sChoicePartners[10],sChoiceRecipe[10];
static s32 sChoiceFeedback[10],sChoiceFeedbackTicks[10];
extern s32 BtlAct_CanTransform(BtlMgrChr*,u32,s32,s32),BtlAct_QueueTransform(BtlMgrChr*,s32);
extern s32 BtlAct_CanSwitch(BtlMgrChr*,s32,s32),BtlAct_QueueSwitch(BtlMgrChr*);
extern s32 BtlParam_GetSlotId(BtlMgrChr*,s32),BtlParam_GetSlotCost(BtlMgrChr*,s32);
static void fusion_feedback(s32 a,s32 status){if(fusion_valid(a)){sChoiceFeedback[a]=status;sChoiceFeedbackTicks[a]=120;}}
static void fusion_choice_close(s32 a){if(a>=0&&a<10)sChoiceOpenHold[a]=sChoiceTap[a]=sChoiceMode[a]=sChoiceFocus[a]=sChoiceArmed[a]=sChoicePartners[a]=sChoiceRecipe[a]=0;}
static void fusion_choice_invite(s32 a){fusion_choice_close(a);}
static void fusion_choice_open_partners(s32 actor,s32 candidates,s32 recipe){
 sChoicePartners[actor]=candidates;
 sChoiceRecipe[actor]=recipe;
 sChoiceMode[actor]=3;
 sChoiceArmed[actor]=sChoiceTap[actor]=0;
 sChoiceFocus[actor]=-1;
 sChoiceLatch[actor]=1;
}
static void fusion_menu_reset(void){
 memset(sChoiceOpenHold,0,sizeof(sChoiceOpenHold));
 memset(sChoiceTap,0,sizeof(sChoiceTap));memset(sChoiceMode,0,sizeof(sChoiceMode));memset(sChoiceFocus,0,sizeof(sChoiceFocus));
 memset(sChoiceArmed,0,sizeof(sChoiceArmed));memset(sChoiceLatch,0,sizeof(sChoiceLatch));
 memset(sChoicePartners,0,sizeof(sChoicePartners));memset(sChoiceRecipe,0,sizeof(sChoiceRecipe));
 memset(sChoiceFeedback,0,sizeof(sChoiceFeedback));memset(sChoiceFeedbackTicks,0,sizeof(sChoiceFeedbackTicks));
}
s32 BtlModern36_Human(s32 a){return fusion_valid(a)&&BattleSide_GetControl(a)==BTL_CONTROL_PAD;}
static s32 fusion_classic(const Pad *pad){
 return TagBattle_Network()?(pad->data[17]&0x40)!=0:Port_Setting("tag_classic_forms",0)!=0;
}
s32 BtlModern60_UsesWheel(s32 a){
 if(!fusion_valid(a))return 0;
 s32 owner=sFusion[a].state==F_FUSED?sFusion[a].controller:a;
 return BtlModern36_Human(owner)&&!fusion_classic(TagBattle_SourceCommandPad(owner));
}
/* Snapshot the offered slots so a disappearing candidate never redirects input. */
static s32 fusion_choice_ready(s32 actor,s32 partner,s32 recipe){
 return partner!=actor&&fusion_valid(partner)&&!sFusion[partner].state&&
        TagBattle_Allied(actor,partner)&&BtlMember_GetActive(BtlChar_Get(partner))->gauge.health>0&&
        fusion_partner_form(actor,partner,recipe)>=0;
}
static s32 fusion_choice_partners(s32 actor,s32 recipe){
 s32 mask=0;
 if(!TagFusion_Local()||sFusion[actor].state||!fusion_idle(actor))return 0;
 for(s32 partner=0;partner<TagBattle_Count();++partner)
  if(fusion_choice_ready(actor,partner,recipe))mask|=1<<partner;
 return mask;
}
s32 BtlModern42_Partner(s32 actor,s32 direction,s32 *available){
 if(!fusion_valid(actor)||sChoiceMode[actor]!=3||direction<0||direction>3)return -1;
 direction=(direction+3)%4;
 for(s32 partner=0;partner<TagBattle_Count();++partner){
  if(!(sChoicePartners[actor]&(1<<partner)))continue;
  if(direction--!=0)continue;
  *available=!sFusion[actor].state&&fusion_idle(actor)&&fusion_choice_ready(actor,partner,sChoiceRecipe[actor]);
  return partner;
 }
 return -1;
}
/* Four fixed native directions: transform left/up/right/down, fusion left/up/right.
 * Defined-but-unavailable entries are shown grey; nonexistent entries are absent. */
s32 BtlModern36_Entry(s32 a,s32 dir,s32 *result,s32 *partner,s32 *cost,s32 *available){
 BtlMgrChr*c; s32 i,member=-1,tab;
 if(!fusion_valid(a)||dir<0||dir>3)return 0;c=BtlChar_Get(a);tab=sChoiceMode[a];
 *partner=-1;*available=0;*cost=0;
 if(tab==1){
  *result=BtlParam_GetSlotId(c,dir);if(*result<0||*result==255)return 0;
  *cost=BtlParam_GetSlotCost(c,dir);
  *available=fusion_idle(a)&&BtlAct_CanTransform(c,dir,1,!BtlChar_TestFlag(c,0x10F));return 1;
 }
 if(tab!=2||dir>2)return 0;
 i=BtlParam_GetUnkB1(c,dir);*result=BtlParam_GetUnkB4(c,dir);
 if((i!=1&&i!=2)||*result<0||*result==255||*result==BtlMember_GetActive(c)->chara)return 0;
 *cost=BtlParam_GetCostAE(c,dir);
 if(TagBattle_Active()){
  s32 mask=fusion_choice_partners(a,dir);
  *available=mask!=0;
  if(*available)*partner=fusion_select_partner(a,dir,-1,&mask);
 }else *available=fusion_idle(a)&&BtlAct_CanFuse(c,dir,1,!BtlChar_TestFlag(c,0x10F),partner);
 return 1;
}
s32 BtlModern46_Focus(s32 a){return fusion_valid(a)?sChoiceFocus[a]:-1;}
s32 BtlModern36_Wheel(s32 a,s32 *armed){if(!fusion_valid(a))return 0;*armed=sChoiceArmed[a];return sChoiceMode[a];}
s32 BtlModern36_Request(s32 a,s32*from,s32*result,s32*ticks){
 if(!TagFusion_Local()||!fusion_valid(a)||sFusion[a].state!=F_INVITE||sFusion[a].index>=0||sFusion[a].accepted)return 0;
 *from=sFusion[a].peer;*result=sFusion[*from].result;*ticks=sFusion[*from].ticks;return 1;
}
s32 BtlModern43_Response(s32 a){return fusion_valid(a)?sFusion[a].response:0;}
s32 BtlModern36_Feedback(s32 a){
 if(!fusion_valid(a))return 0;
 if(sFusion[a].state==F_INVITE&&sFusion[a].index>=0&&!sFusion[a].accepted)return 1;
 return sChoiceFeedbackTicks[a]>0?sChoiceFeedback[a]:0;
}
static void fusion_capture(s32 a,Pad*p,u32 raw,u32 game){
 TagBattle_ConsumeCommand(a,raw);p->held&=~raw;p->pressed&=~raw;p->repeat&=~raw;
 p->gameHeld&=~game;p->gamePressed&=~game;p->gameRepeat&=~game;
}
void BtlModern45_Right(const Pad *pad,f32 *x,f32 *y){
    *x=pad->right[0];*y=pad->right[1];
    if(pad->data[17]&0x80){
        *x=Pad_StickToFloat(pad->data[14],PAD_STICK_DEADZONE);
        *y=Pad_StickToFloat(pad->data[15],PAD_STICK_DEADZONE);
    }
}
static void fusion_capture_wheel(s32 actor,Pad *pad){
    fusion_capture(actor,pad,PAD_R3|PAD_L3|PAD_CIRCLE|PAD_LEFT|PAD_UP|PAD_RIGHT|PAD_DOWN,
        PADG_R3|PADG_L3|PADG_CIRCLE|PADG_LEFT|PADG_UP|PADG_RIGHT|PADG_DOWN|
        PADG_LEFT2|PADG_UP2|PADG_RIGHT2|PADG_DOWN2);
}
static s32 fusion_menu_read(s32 a){
 TagFusionSlot*s=&sFusion[a];Pad*p;u32 held,pressed;s32 from,result,ticks;
 s32 fused=s->state==F_FUSED;
 if(!BtlModern36_Human(fused?s->controller:a))return 0;
 if(sChoiceFeedbackTicks[a]>0)--sChoiceFeedbackTicks[a];
 p=fused?TagBattle_SourceCommandPad(s->controller):TagBattle_CommandPad(a);held=p->held;pressed=p->pressed;
 /* Direction selects the answer; only a new R3 press submits it. */
 if(BtlModern36_Request(a,&from,&result,&ticks)){
  if((pressed&(PAD_LEFT|PAD_RIGHT))==PAD_LEFT)s->response=0;
  if((pressed&(PAD_LEFT|PAD_RIGHT))==PAD_RIGHT)s->response=1;
  if(pressed&PAD_R3){
   if(s->response){fusion_feedback(from,3);fusion_cancel(from);sChoiceLatch[a]=1;}
   else s->press=1;
  }
  fusion_capture(a,p,PAD_LEFT|PAD_RIGHT|PAD_R3,PADG_LEFT|PADG_RIGHT|PADG_LEFT2|PADG_RIGHT2|PADG_R3);
  return 1;
 }
 if(s->state==F_INVITE&&(s->accepted||s->index>=0)){
  /* Release R3 before using the existing one-second cancellation hold. */
  if(!(held&PAD_R3)){s->cancelArmed=1;s->cancelHold=0;}
  else if(s->cancelArmed&&++s->cancelHold>=30){
   s32 leader=s->index<0?s->peer:a,peer=s->peer;fusion_feedback(leader,6);fusion_cancel(leader);
   /* The hold used to cancel is already consumed; require a release before
    * either participant can open a wheel with that same physical R3 hold. */
   sChoiceLatch[a]=1;if(peer>=0&&peer<10)sChoiceLatch[peer]=1;
  }
  fusion_capture(a,p,PAD_R3,PADG_R3);fusion_choice_close(a);return 1;
 }
 /* Use the input owner's preference in synchronized matches. Consent and
  * cancellation above are shared by both control styles. */
 if(fusion_classic(p)&&sChoiceMode[a]!=3){
  fusion_choice_close(a);sChoiceLatch[a]=0;return 0;
 }
 if(!sChoiceMode[a]){
  if(sChoiceLatch[a]){if(!(held&PAD_R3))sChoiceLatch[a]=0;else{fusion_capture(a,p,PAD_R3,PADG_R3);return 1;}}
  if((held&(PAD_L3|PAD_R3))==(PAD_L3|PAD_R3)){
   sChoiceOpenHold[a]=0;sChoiceLatch[a]=1;return 0;
  }
  if(fused)return 0;
  if(held&PAD_R3){
   if(!fusion_idle(a))sChoiceOpenHold[a]=0;
   else if(++sChoiceOpenHold[a]>=FUSION_WHEEL_HOLD){
    sChoiceOpenHold[a]=0;sChoiceMode[a]=2;
    sChoiceArmed[a]=0;sChoiceFocus[a]=-1;sChoiceLatch[a]=1;
    fusion_capture_wheel(a,p);return 1;
   }
   fusion_capture(a,p,PAD_R3,PADG_R3);return 1;
  }
  if(!sChoiceOpenHold[a])return 0;
  sChoiceOpenHold[a]=0;
  if(!fusion_idle(a))return 0;
  sChoiceMode[a]=1;sChoiceArmed[a]=0;sChoiceFocus[a]=-1;
  fusion_capture_wheel(a,p);return 1;
 }
 if(!fusion_idle(a)){fusion_choice_close(a);sChoiceLatch[a]=1;return 0;}
 if(!(held&PAD_R3))sChoiceLatch[a]=0;
 if((pressed&PAD_CIRCLE)||((pressed&PAD_R3)&&!sChoiceLatch[a])){
  fusion_choice_close(a);sChoiceLatch[a]=1;
 }
else{
  u32 directions=PAD_LEFT|PAD_UP|PAD_RIGHT|PAD_DOWN;
  u32 edge=pressed&directions;
  s32 dir=-1;
  if(!(held&directions))sChoiceArmed[a]=1;
  else if(sChoiceArmed[a]&&(held&directions)==edge){
   dir=edge==PAD_LEFT?0:edge==PAD_UP?1:edge==PAD_RIGHT?2:edge==PAD_DOWN?3:-1;
   sChoiceArmed[a]=0;
  }
  s32 network=Port_NetActive()&&!TagBattle_Network();
  s32 confirm=dir>=0&&sChoiceFocus[a]==dir&&sChoiceTap[a]>0;
  if(network&&sChoiceTap[a]>0)--sChoiceTap[a];
  if(dir>=0){
   sChoiceFocus[a]=dir;
   sChoiceTap[a]=confirm?0:network?10:1;
  }
  dir=sChoiceFocus[a];
  if(confirm&&dir>=0&&sChoiceMode[a]==3){
   s32 available=0,partner=BtlModern42_Partner(a,dir,&available);
   if(partner>=0&&available){fusion_invite(a,partner,sChoiceRecipe[a]);fusion_choice_close(a);sChoiceLatch[a]=1;}
  }else if(confirm&&dir>=0){
   s32 partner,cost,available,kind=sChoiceMode[a];
   if(BtlModern36_Entry(a,dir,&result,&partner,&cost,&available)&&available){
    BtlMgrChr*c=BtlChar_Get(a);s32 queued=0;
    if(kind==1)queued=BtlAct_QueueTransform(c,dir);
    else if(TagBattle_Active())queued=fusion_request_partner(a,dir)?2:0;
    else queued=BtlAct_QueueFusion(c,dir,partner);
    if(queued){if(queued==1)BtlAct_Request(c,BtlAct_GetQueued(c));fusion_choice_close(a);sChoiceLatch[a]=1;}
   }
  }
 }
 fusion_capture_wheel(a,p);
 return 1;
}
void BtlModern36_Reset(void){fusion_menu_reset();}

/* Legacy internal test introspection retained without the retired selector. */
s32 TagFusion_Choice(s32 a,s32*focus,s32*count){s32 d,r,p,c,ok;*count=0;*focus=sChoiceFocus[a];for(d=0;d<4;d++)*count+=BtlModern36_Entry(a,d,&r,&p,&c,&ok);return sChoiceMode[a];}
