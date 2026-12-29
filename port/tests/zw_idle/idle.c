/* Regression test of the lobby idle timer. No sockets, network traffic or game files. */
#include "zw_sync.h"
#include "zw_modnet.h"
#include "zw_language.h"
#include <SDL3/SDL.h>
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#define SEC 1000000000ull
#define LENGTH (8*1024*1024)
unsigned long long Port_ModsCommitFingerprint(void){return 123;}
const char *PortZw_Localize(const char *s){return s;}
void PortZw_NetPolicy(int v){}
void PortZw_NetRestore(void){}
int PortZw_NetExport(uint8_t **b,uint32_t *n,char *s,size_t z){
 *n=12;*b=calloc(1,*n);ZwRecipe_Put(*b,ZWR_MAGIC);ZwRecipe_Put(*b+4,ZWR_VERSION);return 1;
}
int PortZw_NetPrepare(const uint8_t *const *b,const uint32_t *n,int c,char *s,size_t z){return 1;}
int PortZw_NetRemaining(void){return 0;}
int PortZw_NetBuildStep(char *s,size_t n){return 1;}
int PortZw_NetCatalog(uint8_t **b,uint32_t *n){*n=LENGTH;*b=calloc(1,*n);return *b!=NULL;}
static void sink(void *c,int p,const uint8_t *b,int n){}
static int run(int tx,int mode){
 const char *scenario[]={"slow","duplicate","silence","total","other epoch"};
 uint8_t b[20+ZWT_CHUNK]={0};
 ZwSync *s=tx?Zws_SpectatorOwner(43,sink,NULL):Zws_Owner(2,0,1,43,sink,NULL);
 assert(s);
 Zws_SetTimeouts(s,15*SEC,90*SEC);
 uint64_t now=SDL_GetTicksNS()+SEC;
 Zws_Tick(s,now);
 ZwRecipe_Put(b,0x4e335442u);ZwRecipe_Put(b+4,ZWT_FIRST+tx);ZwRecipe_Put(b+8,43);
 ZwRecipe_Put(b+12,tx);ZwRecipe_Put(b+16,ZWR_VERSION);ZwRecipe_Put(b+20,LENGTH);
 Zws_Receive(s,1,b,tx?16:56,now);
 ZwRecipe_Put(b+4,ZWT_FIRST+2+tx);
 int seconds=0;
 for(int sec=1;sec<=(mode==3?92:18)&&Zws_State(s)==0;sec++){
  seconds=sec;
  now+=SEC;
  for(int j=0;j<8 && mode!=2;j++){
   int idx=mode==1?0:8*(sec-1)+j;
   if(mode==4)ZwRecipe_Put(b+8,47);
   ZwRecipe_Put(b+16,tx?idx/32*32:idx*ZWT_CHUNK);
   if(tx)ZwRecipe_Put(b+20,1u<<(idx%32));
   Zws_Receive(s,1,b,tx?24:sizeof(b),now);
  }
  Zws_Tick(s,now);
 }
 int ok=mode==0?Zws_State(s)==0:(Zws_State(s)==-1 && strstr(Zws_Error(s),"timed out") && seconds==(mode==3?91:mode==1?17:16));
 printf("%s %-11s: t=%2d state=%d UI=%u%% %s %s\n",tx?"ACK":"RX ",scenario[mode],seconds,Zws_State(s),Zws_Progress(s),ok?"OK":"FAIL",Zws_Error(s));
 Zws_Free(s);return !ok;
}
int main(void){int fails=0;for(int tx=0;tx<2;tx++)for(int mode=0;mode<5;mode++)fails+=run(tx,mode);return fails;}