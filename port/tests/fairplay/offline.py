"""Compile the local battle branch with synthetic detection events. No DLL loading."""
from pathlib import Path
import tempfile,subprocess
root=Path(__file__).resolve().parents[3]
src=(root/'src/battle/btl_seq.c').read_text().split('s32 BtlSeqFight_Update(BtlSeqWaitCtx *ctx) {',1)[1]
guard=src.split('#if defined(PORT) && defined(_WIN32)',1)[1].split('#endif',1)[0]
code=r'''
#include <assert.h>
#include <string.h>
enum { BATTLE_FLAG_PAUSE=1,BATTLE_FLAG_PAUSE_MENU=2,BTL_RESULT_ABORT=8 };
static int net,tag,viewer,replay,loaded,hit,checks,aborts,resets,notice;
struct Work {int flags;} work;
#define Battle_GetWork() (&work)
int Port_NetActive(void){return net;}
int TagBattle_Network(void){return tag;}
int Port_DiosViewerActive(void){return viewer;}
int BattleReplay_IsActive(void){return replay;}
int BattleReplay_IsLoaded(void){return loaded;}
int Bt4FairBlocked(void){++checks;return hit;}
void PauseMenu_Reset(void){resets++;}
void Adx_ResumeSeVoice(void){}
void Snd_SetPause(int a,int b){assert(a==4&&!b);}
void BattleResult_Set(int a,int b){assert(a==BTL_RESULT_ABORT&&!b);++aborts;}
void Port_UiNotice(const char *p){++notice;assert(strstr(p,hit==1?"automatizado":"AC03"));}
static int run(void){
''' +guard+r'''
return 3;
}
int main(void){
 work.flags=7;assert(run()==3&&checks==1&&work.flags==7&&!notice);
 hit=1;net=1;assert(run()==3);net=0;tag=1;assert(run()==3);tag=0;
 viewer=1;assert(run()==3);viewer=0;loaded=replay=1;assert(run()==3);
 assert(checks==1&&!aborts&&!resets);
 replay=0;assert(run()==6&&work.flags==4&&aborts==1&&notice==1&&resets==1);
 hit=2;assert(run()==6&&notice==2&&resets==1);
 hit=0;assert(run()==3&&aborts==2);
}
'''
with tempfile.TemporaryDirectory() as d:
    exe=Path(d)/'test'
    subprocess.run(['cc','-std=c11','-x','c','-','-o',exe],input=code,text=True,check=True)
    subprocess.run([exe],check=True)
print('PASS local abort, no match, pause cleanup, unavailable watcher, spectator replay, duel and Tag separation (simulated)')
