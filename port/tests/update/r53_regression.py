"""R5 3.0 host regression checks. No disc, rendering or account required."""
from pathlib import Path
import subprocess as sp, tempfile, os
root=Path(__file__).resolve().parents[3]
def code(path): return (root/path).read_text()
def function(path,name):
    s=code(path)
    start=s.index(name)
    return s[start:s.index('\n}',start)+2]
def probe(d,name,source,*args):
    c=d/(name+'.c')
    c.write_text(source)
    sp.run(['gcc','-O1','-I'+str(root),c,'-pthread','-o',d/name],check=True)
    sp.run([d/name,*args],cwd=d,check=True)
    print('PASS',name,flush=True)
with tempfile.TemporaryDirectory() as td:
    d=Path(td)
    probe(d,'forms',r'''
#include <string.h>
#include <assert.h>
typedef int s32;
typedef unsigned char u8;
#define PORT_ZW_ROSTER_LIMIT 12
int Port_SkinCount(void){return 7;}
int Port_SkinIsWarrior(int i){return i!=6;}
int PortZw_NetSkinOwned(int i,int peer){return peer==0 ? i<5 : i==1 || i==5;}
int Port_SkinForms(int i,int *out){
 if(i==0){out[0]=1;out[1]=2;return 2;}
 if(i==3||i==4){out[0]=7-i;return 1;}
 return 0;
}
#include "src/menu/port_zw_roots.inc"
int main(void){
 int out[7];
 assert(PortZw_ListOwned(out,7,0)==2 && out[0]==0 && out[1]==3);
 assert(PortZw_ListOwned(out,7,1)==2 && out[0]==1 && out[1]==5);
 assert(PortZw_ListWarriors(out,7)==3 && out[0]==0 && out[1]==3 && out[2]==5);
 assert(PortZw_ListWarriors(out,1)==1);
}
''')
    probe(d,'effect',r'''
#include <assert.h>
typedef int s32;
typedef struct {unsigned flags;} EftAdObj;
static EftAdObj live={5};
static EftAdObj *BtlObj_Get(int id){return id==3?&live:0;}
'''+function('src/battle/eft_ad_b.c','void EftObj_SetVisible(s32 id, s32 on) {')+'''
int main(void){
 EftObj_SetVisible(-1,1); EftObj_SetVisible(8,0); assert(live.flags==5);
 EftObj_SetVisible(3,1); assert(live.flags==7);
 EftObj_SetVisible(3,0); assert(live.flags==5);
}
''')
    f=d/'bt3_settings.txt'
    f.write_text('language="es"\ngraphics=2\n')
    probe(d,'settings',r'''
#include <assert.h>
#include "port/src/plat_settings.c"
int main(void){
 char tmp[300],text[64];
 Port_SettingText("language","",text,64); assert(!strcmp(text,"es"));
 Port_SettingSave("graphics",4);
 snprintf(tmp,sizeof(tmp),"bt3_settings.txt.%lu.tmp",(unsigned long)getpid());
 FILE *other=fopen(tmp,"w"); assert(other); fclose(other);
 Port_SettingsWrite(); assert(sDirty);
 FILE *src=fopen("bt3_settings.txt","r"); assert(src);
 assert(fgets(text,64,src) && !strcmp(text,"language=\"es\"\n"));fclose(src);
 remove(tmp);Port_SettingsWrite();assert(!sDirty);
}
''')
    assert f.read_text()=='graphics=4\nlanguage="es"\n'
    path='port/src/plat_warrior_parts.inc'
    s=code(path)
    probe(d,'materials',r'''
#include <assert.h>
'''+s[s.index('enum { WP_HAIR'):s.index('enum { WP_HAIR')+s[s.index('enum { WP_HAIR'):].index(';')+1]+function(path,'static int wp_slot_of(int node) {')+function(path,'static int wp_head_node(int node) {')+function(path,'static int wp_chain_slot(int root, int anchor) {')+function(path,'static int wp_chain_part(int root, int anchor) {')+'''
int main(void){
 assert(wp_slot_of(48)==WP_FACE && wp_slot_of(18)==WP_CHEST);
 assert(wp_slot_of(11)==WP_FEET && wp_slot_of(16)==WP_WAIST);
 assert(wp_chain_slot(80,47)==WP_HAIR && wp_chain_part(88,16)==WP_WAIST);
}
''')
