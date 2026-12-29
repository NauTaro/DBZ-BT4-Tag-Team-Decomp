typedef unsigned char u8;typedef unsigned u32;typedef int s32;
#define F __attribute__((ms_abi))
#define I(o) (*(s32*)(c+(o)))
#define C(a,...) ((s32(F*)(u8*,...))(a##ULL))
s32 F BtlChar_SetFlag(u8*,s32);
s32 F BtlChar_TestFlag(u8*,s32);
s32 F BtlChar_SetFxBit(u8*,s32);
s32 F BtlChar_PlayVoice(u8*,s32);
s32 F BtlAnim_IsNew(u8*);
s32 F BtlAnim_GetId(u8*);
s32 F BtlAnim_Request(u8*,s32,s32);
s32 F BtlAnim_Advance(u8*,s32);
s32 F Bt4NormalTransformA(u8*,s32);
s32 F Bt4DaimaForm(u8*);
s32 F BtlAnim_Play(u8*,s32,s32);
s32 F BtlMove_SetHeading(u8*,s32,s32);
s32 F BtlChar_SavePlacement(u8*);
s32 F BtlChar_ResetLook(u8*);
s32 F BtlMove_MoveVertical(u8*,s32,s32);
s32 F Bt4V3_TransformPayment(u8*,s32,s32);
s32 F BtlMove_BrakeVertical(u8*);
s32 F BtlCharSnd_PlayStream(u8*,s32);
s32 F BtlAnim_PassedRatio(u8*,s32);
s32 F BtlActChange_SetFlags(u8*);
s32 F BtlActChange_Finish(u8*);
s32 F BtlEvent_Raise(s32,s32);
s32 F Port_NetSession(void);
s32 F TagBattle_Active(void);
s32 F BtlChange_RequestChara(s32,s32,s32,s32,s32,s32,s32);
s32 F BtlMove_Step(u8*,s32,s32,s32,s32,s32);
u8* F BtlChar_GetPos(u8*);
u8* F BtlChar_GetObj(u8*);
s32 F BtlChange_IsLoadedFor(s32);
s32 F BtlChange_SetReady(s32);
s32 F BtlChange_SetDone(s32);
s32 F BtlChar_AddStageTimer(s32);
typedef s32(F*f1)(u8*);typedef s32(F*f2)(u8*,s32);typedef s32(F*f3)(u8*,s32,s32);
#define SetFlag BtlChar_SetFlag
#define TestFlag BtlChar_TestFlag
#define FxBit BtlChar_SetFxBit
#define Voice BtlChar_PlayVoice
#define IsNew BtlAnim_IsNew
#define GetId BtlAnim_GetId
#define Request BtlAnim_Request
#define Advance BtlAnim_Advance
#define Event BtlEvent_Raise
#define Pos BtlChar_GetPos
#define Obj BtlChar_GetObj
#define P1(a) ((s32(F*)(s32))(a))
#define Orig Bt4NormalTransformA
__attribute__((noinline)) F s32 ini(u8*c,s32 ph){
  s32 pl=I(0);
  {
    u8*o;
    if(I(0x12cc)||I(0x12d4)<8||Port_NetSession()||TagBattle_Active()) return Orig(c,ph);
    o=Obj(c);
    if(!o||Bt4DaimaForm(o)!=3||!*(u32*)(o+0x908)) return Orig(c,ph);
    I(0x3d0)=0x5353;
    BtlAnim_Play(c,0x177,0);
    o=(u8*)(unsigned long long)(u32)(unsigned long long)Pos(c);
    *(s32*)(o+0x98)=0;*(s32*)(o+0x9c)=0;
    BtlMove_SetHeading(c,*(s32*)(o+0x14),0);
    BtlChar_SavePlacement(c);BtlChar_ResetLook(c);
    return Event(pl,0x20);
  }
}
 F s32 BtlAct_TransformA(u8*c,s32 ph){
  s32 pl=I(0);
  if(ph==0)return ini(c,ph);
  if(I(0x3d0)!=0x5353) return Orig(c,ph);
  if(ph==1){
    switch(GetId(c)){
    case 0x177:
      if(IsNew(c)){
        BtlChange_RequestChara(pl,I(0x12d0),I(0x12d4),I(0x12e0),I(0x12e4),I(0x12e8),I(0x12ec));
        SetFlag(c,0xf4);SetFlag(c,0xd7);FxBit(c,0);
      }
      if(Advance(c,0)&&BtlChange_IsLoadedFor(pl)){
        Request(c,0x179,0);Bt4V3_TransformPayment(c,I(0x12d0),I(0x12d8));BtlChange_SetReady(pl);
      }
      BtlMove_BrakeVertical(c);SetFlag(c,0x12f);
      break;
    case 0x179:
      if(IsNew(c)){ BtlChange_SetDone(pl);SetFlag(c,0xf4);BtlCharSnd_PlayStream(c,0x8d36);FxBit(c,1); }
      if(BtlAnim_PassedRatio(c,0x3e999999))Voice(c,0x22);
      if(Advance(c,0)){ FxBit(c,2);I(0x3d4)=1;Event(pl,0x5a); }
      BtlMove_BrakeVertical(c);
      goto z;
    }
    FxBit(c,0x14);
  z:
    BtlMove_Step(c,6,5,7,0,0x3f6d0979);
    BtlActChange_SetFlags(c);
    return SetFlag(c,0x12d);
  }
  if(ph==2){ if(I(0x3d4))BtlActChange_Finish(c); return 0; }
  if(ph==3){
    SetFlag(c,0x37);
    if(!TestFlag(c,0xfc)&&!TestFlag(c,0xfd)){SetFlag(c,0xf5);SetFlag(c,0x55);}
    SetFlag(c,0xda);SetFlag(c,0xcd);
    Event(pl,0x4d);
    return BtlChar_AddStageTimer(0x40000000);
  }
  return 0;
}
