"""Run actual cache, hash, thread and room-grant code with a fake HTTP server.
SDL3 compiler/linker paths can be set with CPLUS_INCLUDE_PATH, C_INCLUDE_PATH,
LIBRARY_PATH and LD_LIBRARY_PATH. Optional private fixture stays local.
"""
from pathlib import Path
from tempfile import TemporaryDirectory
import subprocess,hashlib
gs=Path('port/src/gs')
src=(gs/'duel_models.inc').read_text()
fixture=Path('port/assets/exclusive-costumes')
real=all((fixture/f'{2*i:02}.bin').exists() for i in range(6))
with TemporaryDirectory() as tmp:
 t=Path(tmp)
 for i in range(6):
  if real:
   data=(fixture/f'{2*i:02}.bin').read_bytes()
   assert ('{%d,"%s"}'%(len(data),hashlib.sha256(data).hexdigest())) in src
 if not real:
  a=src.index('static const ModelSpec');b=src.index('struct DuelCache')
  src=src[:a]+'static const ModelSpec duelSpecs[]={'+''.join('{4096,"%s"},'%hashlib.sha256(bytes([i])*4096).hexdigest() for i in range(6))+'};\n'+src[b:]
 match=(gs/'match_supabase.cpp').read_text()
 helper=match[match.index('static unsigned duelGrants'):match.index('void metadata(')]
 code=r'''
#include <SDL3/SDL.h>
#include <cassert>
#include <mutex>
#include <array>
#include <fstream>
#include <atomic>
#include <json.hpp>
#include "update_sign.h"
#include "bt4_goku_costumes.h"
using Sj=nlohmann::json;
using Dj=Sj;
const char *cloudHost="test";
struct {bool on=true;Sj descriptor;} d;
std::string text(const Sj &b,const char *k){return b.value(k,std::string());}
unsigned number(const Sj &b,const char *k){return b.value(k,0u);}
std::atomic<int> seen{0},failure{0};
bool http(std::string path,Sj body,bool auth,Sj&,bool,const char*,const std::string *access,bool,long*,std::string *bytes,size_t n){
 assert(auth && path=="/v5/duel-model" && *access=="fixture" && body.size()==2 && body.contains("generation"));
 int i=body.at("index");seen|=1<<i;
 if(failure==3)return false;
 if(failure==4)SDL_Delay(50);
#ifdef REAL
 char p[120];snprintf(p,sizeof p,"port/assets/exclusive-costumes/%02d.bin",i*2);
 std::ifstream f(p,std::ios::binary);bytes->resize(n);assert(f.read(bytes->data(),n));
#else
 bytes->assign(n,char(i));
#endif
 if(failure==1)bytes->pop_back();
 if(failure==2)(*bytes)[0]^=1;
 return true;
}
'''+src+helper+r'''
int Port_NetExclusiveCostumes(){return Port_ExclusiveCostumeAssetsReady();}
int Port_GohanSaiyamanReady(){return 0;}
unsigned Port_ExclusiveCostumeGrants(int side){return duelGrants(side);}
void finish(){
 if(wardrobe.thread){SDL_WaitThread(wardrobe.thread,nullptr);wardrobe.thread=nullptr;}
 assert(!Bt4DuelPending());
}
int main(){
 for(int self:{1,2})for(int mask=0;mask<4;mask++){
  seen=0;
  d.descriptor={{"mode","duel"},{"host",1},{"self",self},{"generation","test"},
                {"members",Sj::array({Sj{{"role","player"},{"peer",1},{"costumes",Sj::array()}},
                                      Sj{{"role","player"},{"peer",2},{"costumes",Sj::array()}}})}};
  if(mask&1)d.descriptor["members"][0]["costumes"].push_back("gohan-black-saiyaman");
  if(mask&2)d.descriptor["members"][1]["costumes"].push_back("videl-great-saiyawoman");
  assert(duelGrants(0)==(mask&1)&&duelGrants(1)==(mask&2));
  Bt4DuelPlan("test",mask);tickDuel("");assert(!seen);tickDuel("fixture");finish();
  assert(seen==((mask&1?31:0)|(mask&2?32:0)));
  for(int side=0;side<2;side++){
   for(int j=0;j<5;j++)assert(!!Bt4Costume_Allowed(side,Bt4Costume_GohanFormAt(j),7)==(!side&&(mask&1)));
   assert(!!Bt4Costume_Allowed(side,165,4)==(side&&(mask&2)));
  }
  for(int i=0;i<12;i++){
   char path[80],buf[12];snprintf(path,sizeof path,"tbo/exclusive-costumes/%02d.bin",i&~1);
   long n=Bt4DuelRead(path,0,nullptr,0);
   if(mask&(i<10?1:2)){assert(n==long(duelSpecs[i/2].bytes));assert(Bt4DuelRead(path,n-4,buf,12)==4);}
   else assert(n==-1);
  }
  Bt4DuelPlan(nullptr,0);assert(!Port_ExclusiveCostumeAssetsReady());
 }
 for(int k=1;k<=4;k++){
  failure=k;Bt4DuelPlan("a",3);tickDuel("fixture");
  if(k==4)Bt4DuelPlan(nullptr,0);
  finish();assert(!Port_ExclusiveCostumeAssetsReady());
 }
 failure=0;Bt4DuelPlan("expired",1);wardrobe.deadline=0;assert(!Bt4DuelPending());
 Bt4DuelPlan("new",2);tickDuel("fixture");finish();assert(Port_ExclusiveCostumeAssetsReady());
 Bt4DuelPlan(nullptr,0);assert(Bt4DuelRead("tbo/exclusive-costumes/10.bin",0,nullptr,0)<0);
 puts("PASS 96 permission cases, 12 slots, truncated/corrupt/denied, leave, timeout, rejoin");
}
'''
 (t/'test.cpp').write_text(code)
 subprocess.run(['gcc','-c',gs/'update_sign.c','-o',t/'hash.o'],check=True)
 subprocess.run(['g++','-std=c++17','-Iport/include','-Iport/src/gs','-Iport/third_party/voice',*(['-DREAL'] if real else []),t/'test.cpp',t/'hash.o','-lSDL3','-o',t/'test'],check=True)
 subprocess.run([t/'test'],check=True)
 print('Local fixture' if real else 'Synthetic fixture')
