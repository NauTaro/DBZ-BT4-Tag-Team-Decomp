"""Run the real outfit count with a padded four-model cache and test ADX routing."""
from pathlib import Path
from tempfile import TemporaryDirectory
import subprocess
src=(Path(__file__).resolve().parents[2]/'src/plat_mods.c').read_text()
def fn(start):
    k=src.index(start)
    return src[k:src.index('\n}',k)+2]
c=r'''
#include <assert.h>
#include <string.h>
#include <stdio.h>
typedef struct {int warrior;const char *name;} Mod;
static Mod mod;
static int net,available=4,sDaimaAudio[2],sVoiceAs[2][2]={{3,3},{4,4}},played;
static char sWarriorVoiceDir[2][64]={"base","ssj"},last[700];
static void ensure(void){}
static Mod *skin_mod(int s){return s<0?NULL:&mod;}
static int Port_NetSession(void){return net;}
static void mod_path(Mod*m,int k,char*p,int size){p[0]=k<available?'X':0;}
static int file_size(const char *p){return available;}
static void Voice_PlayLocal(int p,const char *path,int v,int pan){played++;strcpy(last,path);}
'''
c+=fn('static const char *const expansionKey[]')+'\n'+fn('int Port_SkinCostumes(int skin) {')+'\n'+fn('int Port_ExpansionVoice(int player,')+r'''
int main(void){
    mod.warrior=1;
    for(int i=0;i<6;i++){
        mod.name=expansionKey[i];
        assert(Port_SkinCostumes(i)==(i==5?2:1));
    }
    available=1;assert(Port_SkinCostumes(5)==1);
    available=4;mod.name="TestDaima01";assert(Port_SkinCostumes(0)==4);
    mod.name="Test21";mod.warrior=0;assert(Port_SkinCostumes(0)==4);
    assert(!Port_ExpansionVoice(0,3,0,0,0));
    sDaimaAudio[0]=sDaimaAudio[1]=1;
    assert(Port_ExpansionVoice(0,3,0,0,0)&&!strcmp(last,"base/line00.adx"));
    assert(Port_ExpansionVoice(1,4,99,0,0)&&!strcmp(last,"ssj/line99.adx"));
    assert(!Port_ExpansionVoice(1,3,0,0,0));
    assert(!Port_ExpansionVoice(0,3,100,0,0));
    available=0;assert(!Port_ExpansionVoice(0,3,0,0,0));
    available=4;net=1;mod.warrior=1;
    assert(!Port_ExpansionVoice(0,3,0,0,0)&&played==2&&Port_SkinCostumes(5)==1);
    puts("PASS padded costumes, missing outfit, unrelated mods, local audio routing, network exclusion");
}
'''
with TemporaryDirectory() as d:
    exe=Path(d)/'outfits'
    subprocess.run(['gcc','-x','c','-','-o',exe],input=c,text=True,check=True)
    subprocess.run([exe],check=True)
