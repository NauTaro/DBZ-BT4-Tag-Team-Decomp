/* Native Character Selection portraits. Render-only owned cache, never shared state.
 * Narrow declarations avoid the unrelated native File_Request header conflict. */
extern s32 File_IsBusy(void);
extern void *File_LoadSync(s32,void *,s32),*Sprite_Unpack(void *,void *,s32 *);
extern void Heap_Free(void *),Res_RelocateOffsets(void *,void *,void *);
extern s32 BtlModern36_Wheel(s32,s32 *),BtlModern36_Entry(s32,s32,s32*,s32*,s32*,s32*);
extern s32 BtlModern36_Request(s32,s32*,s32*,s32*),BtlModern36_Feedback(s32);
extern const char *Port_TagPlayerName(s32);
enum { TAG_CHOICE_FACE_FILE35=0x71C }; /* include/menu/menu_e.h TS_FACE_FILE */
typedef struct TagChoiceFace35 {s32 chara;void *allocation;HudRes *res;} TagChoiceFace35;
static TagChoiceFace35 sChoiceFaces35[24];
void TagChoice_HudReset(void){
    s32 i;for(i=0;i<24;++i){if(sChoiceFaces35[i].allocation)Heap_Free(sChoiceFaces35[i].allocation);}
    memset(sChoiceFaces35,0,sizeof(sChoiceFaces35));
}
static HudRes *TagChoice_Face35(s32 chara){
    s32 i;void *packed,*unpacked,*tex;
    if(chara<0||chara>=256)return NULL;
    for(i=0;i<24;++i)if(sChoiceFaces35[i].res&&sChoiceFaces35[i].chara==chara)return sChoiceFaces35[i].res;
    if(File_IsBusy())return NULL;
    for(i=0;i<24&&sChoiceFaces35[i].allocation;++i);if(i==24)return NULL;
    packed=File_LoadSync(TAG_CHOICE_FACE_FILE35+chara,NULL,0);if(!packed)return NULL;
    unpacked=Sprite_Unpack(packed,NULL,NULL);Heap_Free(packed);if(!unpacked)return NULL;
    tex=unpacked;Res_RelocateOffsets(&tex,unpacked,tex);
    sChoiceFaces35[i].chara=chara;sChoiceFaces35[i].allocation=unpacked;sChoiceFaces35[i].res=tex;return tex;
}
static void TagChoice_Portrait35(s32 chara,f32 x,f32 y,s32 available){
    HudRes *res=TagChoice_Face35(chara);HudSprite spr;
    if(!res||res->texCount<1||!res->tex)return;
    spr.flags=0;res->tex[0].mark=0;HudGfx_SetEnv();Port_GsMarker(0x19);
    HudSprite_InitTex(&spr,res,0,0);HudSprite_SetRect(&spr,(s32)Ps_X(x),(s32)Ps_X(x+32),(s32)Ps_Y(y),(s32)Ps_Y(y+36));
    if(!available){spr.r=spr.g=spr.b=0x35;spr.a=0x55;}
    HudSprite_DrawAt(&spr,res,0,0x2C00,0x2CD0);res->tex[0].mark=0;Port_GsMarker(0x13);
}


/* Native portraits only. No technique names, costs or control legends. The
 * incoming online panel's sole text is the actual requester username. */
static void TagChoice_Draw35(s32 actor,f32 left,f32 right){
 s32 armed,mode=BtlModern36_Wheel(actor,&armed),from,result,ticks,feedback;
 f32 cx=(left+right)*.5f,cy=252;
 u32 gold=TagHud_Color(255,202,78),grey=TagHud_Color(100,119,132),green=TagHud_Color(95,235,150),red=TagHud_Color(245,100,90);
 extern s32 TagFusion_SplitPanel(s32,s32 *,s32 *),BtlModern46_Focus(s32);
 s32 splitDecline=0,splitRequest=TagFusion_SplitPanel(actor,&from,&splitDecline);
 extern s32 TagFusion_OfferKind(s32),TagFusion_SplitCostStatus(s32,s32 *,s32 *,s32 *);
 s32 cost,waiting,stock,status=TagFusion_SplitCostStatus(actor,&cost,&waiting,&stock);
 if(status){
  char info[80];const char *hint=status==-1?(waiting?"Split accepted: waiting for stocks":"Manual split: low stock"):status==-2?"Manual split: waiting":
      waiting?"Manual split: starting":"Manual split: ready";
  snprintf(info,sizeof(info),"%s (%d/%d BS)",hint,stock/100000,cost/100000);
  TagHud_Label(left+12,75,info,.43f,190,status<0?red:green);
 }
 if(splitRequest||BtlModern36_Request(actor,&from,&result,&ticks)){
  extern s32 BtlModern43_Response(s32);
  s32 reject=splitRequest?splitDecline:BtlModern43_Response(actor);
  f32 x=right-173,y=80;
  Ps_Rect(x,y,right-4,y+70,Ps_Rgba(5,20,32,105),Ps_Rgba(5,20,32,105));
  TagHud_Stroke(x,y,right-4,y,1,gold);
  if(!splitRequest)TagChoice_Portrait35(result,x+5,y+5,1);
  TagHud_Label(x+43,y+7,splitRequest?(TagFusion_OfferKind(actor)==2?"Give up control?":"End fusion?"):"Fusion request",.43f,118,gold);
  if(TagBattle_Network()&&Port_TagPlayerName(from)[0])
   TagHud_Label(x+43,y+21,(char*)Port_TagPlayerName(from),.40f,118,TagHud_Color(238,248,255));
  if(!TagBattle_Network()&&BattleSide_GetControl(from)==BTL_CONTROL_CPU)
   TagHud_Label(x+43,y+21,"CPU",.40f,118,TagHud_Color(238,248,255));
  TagHud_Label(x+44,y+40,reject?"Accept":"> Accept",.42f,57,reject?grey:gold);
  TagHud_Label(x+105,y+40,reject?"> Decline":"Decline",.42f,61,reject?gold:grey);
  TagHud_Label(x+7,y+56,"D-pad left/right: choose   R3: confirm",.39f,157,TagHud_Color(238,248,255));
 }
 feedback=BtlModern36_Feedback(actor);
 if(feedback){
  f32 x=(left>=256?right-20:left+20),y=left>=256||right==256?54:65;u32 color=feedback==2||feedback==10||feedback==11?green:feedback==1?gold:red;
  TagHud_Key(x,y,"",1,color);
  if(feedback==7)TagHud_Label(x+10,y-6,"Insufficient Blast Stocks",.44f,150,red);
  else if(feedback==8||feedback==9){
   extern s32 TagFusion_HandoffWait(s32),TagFusion_SeparationWait(s32);
   char msg[48];snprintf(msg,sizeof(msg),"Request cooldown: %d s",((feedback==9?TagFusion_SeparationWait(actor):TagFusion_HandoffWait(actor))+29)/30);
   TagHud_Label(x+10,y-6,msg,.44f,150,red);
  }
  else if(feedback==3)TagHud_Label(x+10,y-6,"Request declined",.44f,140,red);
  if(feedback==10||feedback==11)TagHud_Label(x+10,y-6,feedback==10?"Control passed to partner":"You control the fusion",.44f,150,green);
  if(feedback==2||feedback==10||feedback==11){TagHud_Stroke(x-4,y,x-1,y+3,1.5f,color);TagHud_Stroke(x-1,y+3,x+5,y-4,1.5f,color);}
  else if(feedback==1){TagHud_Stroke(x,y-4,x,y,1,color);TagHud_Stroke(x,y,x+3,y+2,1,color);}
  else {TagHud_Stroke(x-3,y-3,x+3,y+3,1.5f,color);TagHud_Stroke(x-3,y+3,x+3,y-3,1.5f,color);}
 }
 if(TagFusion_Absent(actor)&&TagFusion_Controller(actor)==actor){
  actor=TagFusion_ViewActor(actor);mode=BtlModern36_Wheel(actor,&armed);
 }else if(TagFusion_Busy(actor)&&TagFusion_Controller(actor)!=actor)mode=0;
 if(!mode)return;
 s32 focus=BtlModern46_Focus(actor);
 if(mode==1){
  Ps_Rect(cx-102,cy+91,cx+102,cy+122,Ps_Rgba(7,20,31,112),Ps_Rgba(7,20,31,112));
  Ps_Align(1);
  TagHud_Label(cx,cy+94,"D-pad: select / press again to confirm",.55f,196,gold);
  TagHud_Label(cx,cy+109,"R3 / Circle: close",.50f,196,TagHud_Color(238,248,255));
  Ps_Align(0);
 }
 TagHud_Key(cx,cy,mode==1&&focus<0?"R3":"",1,focus<0?gold:grey);
 if(mode==3){
  extern s32 BtlModern42_Partner(s32,s32,s32 *);
  for(s32 direction=0;direction<4;++direction){
   s32 available=0,partner=BtlModern42_Partner(actor,direction,&available);
   if(partner<0)continue;
   f32 x=cx-16,y=cy-18;
   if(direction==0)x-=55;if(direction==1)y-=55;
   if(direction==2)x+=55;if(direction==3)y+=55;
   char slot[24],distance[24];
   extern s32 TagFusion_PartnerDistance(s32,s32);
   const char *identity=TagBattle_Network()&&BattleSide_GetControl(partner)==BTL_CONTROL_PAD?Port_TagPlayerName(partner):NULL;
   if(!identity||!identity[0]){
    snprintf(slot,sizeof(slot),"Slot %d",TagBattle_TeamIndex(partner)+1);
    identity=slot;
   }
   snprintf(distance,sizeof(distance),"%d m",TagFusion_PartnerDistance(actor,partner));
   Ps_Rect(x-3,y-3,x+35,y+56,Ps_Rgba(7,20,31,112),Ps_Rgba(7,20,31,112));
   extern s32 BtlCharApi_GetChara(s32);
   if(focus==direction)TagHud_Stroke(x-3,y-3,x+35,y-3,2,gold);
   TagChoice_Portrait35(BtlCharApi_GetChara(BattleSide_GetObjId(partner)),x,y,available);
   const u32 color=available?TagHud_Color(255,246,221):grey;
   Ps_Align(1);
   TagHud_Label(x+16,y+36,distance,.40f,54,color);
   TagHud_Label(x+16,y+46,identity,.37f,54,color);
   Ps_Align(0);
  }
  return;
 }
 for(s32 i=0;i<32;i++){
  extern f32 sinf(f32),cosf(f32);f32 a=i*.19634954f,b=(i+1)*.19634954f;
  TagHud_Stroke(cx+cosf(a)*54*PS_UNIT_X,cy+sinf(a)*54,cx+cosf(b)*54*PS_UNIT_X,cy+sinf(b)*54,1,armed?gold:grey);
 }
 for(s32 d=0;d<4;d++){
  s32 partner,cost,available;f32 x=cx-16,y=cy-18;u32 edge;
  if(!BtlModern36_Entry(actor,d,&result,&partner,&cost,&available))continue;
  if(d==0)x-=68;if(d==2)x+=68;if(d==1)y-=68;if(d==3)y+=68;
  edge=d==focus?gold:available?TagHud_Color(105,230,251):grey;
  Ps_Rect(x-2,y-2,x+34,y+38,Ps_Rgba(7,20,31,96),Ps_Rgba(7,20,31,96));
  TagHud_Stroke(x-2,y-2,x+34,y-2,1,edge);TagHud_Stroke(x-2,y+38,x+34,y+38,1,edge);
  TagChoice_Portrait35(result,x,y,available);
 }
 /* Stick-click glyph and one/two dots distinguish tabs without written labels. */

 Ps_Rect(cx-1,cy-2,cx+1,cy+2,gold,gold);
 if(mode==1)Ps_Rect(cx-2,cy+17,cx+2,cy+21,gold,gold);
 else {Ps_Rect(cx-6,cy+17,cx-2,cy+21,gold,gold);Ps_Rect(cx+2,cy+17,cx+6,cy+21,gold,gold);}
 Ps_Align(0);
}
