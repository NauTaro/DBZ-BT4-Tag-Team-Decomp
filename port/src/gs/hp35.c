/* Single/Team/DP reuse the same five fields as Tag HP Editing. */
#include "../../include/bt4_hp35.h"
#include <string.h>
#include <stdio.h>
extern int Port_Setting(const char*,int),Port_NetSession(void);
static int sMode35=-1,sReady35;
static uint32_t sNet35[H35_WORDS];
static const char *const sPrefixes35[]={"single","team","dp"};
static const char *const sFields35[]={"scale","max","start","percent","freeze"};
static const int sDefault35[]={1,0,0,100,0};
void PortHp35_Mode(int mode){sMode35=mode>=0&&mode<=2?mode:-1;}
static void local35(uint32_t*out,int mode,int defaults){
 int side,member,f;char key[32];out[0]=H35_VERSION;out[1]=mode;
 for(side=0;side<2;side++)for(member=0;member<5;member++)for(f=0;f<5;f++){
  snprintf(key,sizeof(key),"%s_hp%d%d_%s",sPrefixes35[mode],side+1,member+1,sFields35[f]);
  out[2+(side*5+member)*5+f]=defaults?sDefault35[f]:Port_Setting(key,sDefault35[f]);
 }
}
int PortHp35_NetWrite(void*dst,int mode,int defaults){
 uint32_t next[H35_WORDS];if(mode<0||mode>2)return 0;
 local35(next,mode,defaults);if(!H35_Valid(next))return 0;
 memcpy(dst,next,sizeof next);memcpy(sNet35,next,sizeof next);sReady35=1;sMode35=mode;return 1;
}
int PortHp35_NetRead(const void*src,int mode){
 uint32_t next[H35_WORDS];memcpy(next,src,sizeof next);
 if(!H35_Valid(next)||(int)next[1]!=mode)return 0;
 memcpy(sNet35,next,sizeof next);sReady35=1;sMode35=mode;return 1;
}
void PortHp35_NetReset(void){sReady35=0;memset(sNet35,0,sizeof sNet35);}
int PortHp35_Rule(int side,int member,int out[5]){
 uint32_t local[H35_WORDS];const uint32_t*cfg;
 if(side<0||side>1||member<0||member>=5||sMode35<0)return 0;
 if(Port_NetSession()){if(!sReady35)return 0;cfg=sNet35;}
 else{local35(local,sMode35,0);if(!H35_Valid(local))return 0;cfg=local;}
 memcpy(out,cfg+2+(side*5+member)*5,5*sizeof(int));
 return out[0]!=1||out[1]||out[2]||out[3]!=100||out[4];
}
