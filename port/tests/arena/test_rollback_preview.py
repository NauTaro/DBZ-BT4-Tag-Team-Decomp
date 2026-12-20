#!/usr/bin/env python3
"""Compile the production Mm_ViewPair with stand-ins for asynchronous I/O."""
import pathlib
import subprocess
import tempfile
root = pathlib.Path(__file__).resolve().parents[3]
source = (root / 'src/menu/port_modmgr.c').read_text()
selector = (root / 'src/menu/arena_select.inc').read_text()
assert 'if(!Port_Setting("arena_select",0))return;' in selector
start = source.index('void Mm_ViewPair(s32 key0,')
end = source.index('\nvoid Mm_MapDraw', start)
pair = source[start:end]
harness = r'''
#include <assert.h>
#include <stdio.h>
typedef int s32;
static int gArenaViewer=1, gPortResim, online=1, gArenaPublished=1,gArenaStale=1;
static unsigned arenaRollSeen=1, generation=1;
static int sMvRequested=4,sMvShown=4,sMvChara=4,arenaRejected=5;
static int arenaSecondModel=6,sMvExtraKey=6,arenaDisplayed=6,arenaWanted,arenaPairCanRead;
static int sMvExtraCostume[1],sMvExtraMod[1];
static struct Extra {int reading,want,shown;} sMmExtra[1];
static int cancel,hide,drop,want,updated;
static void *sMm;
unsigned Port_RollbackGeneration(void){return generation;}
int Port_NetActive(void){return online;}
void File_CancelRequests(void){++cancel;}
int ChrView_PortInitDone(void){return 1;}
void ChrView_Hide(void){++hide;}
void Mm_ExtraDrop(struct Extra *e){++drop;e->shown=-1;}
void Mm_ExtrasHide(void){sMmExtra[0].reading=0;Mm_ExtraDrop(&sMmExtra[0]);}
void Mm_ExtrasUpdate(float a,float b,float c){++updated;sMmExtra[0].reading=0;}
void Mm_ViewWant(int key,int c,int o,int m,int rested){++want;}
void Port_ClashLog(int a,const char *b,int c,int d,int e){}
'''
main = r'''
int main(void){
  gPortResim=1; generation=2;
  Mm_ViewPair(7,1,0,-1,8,2,0,-1,1);
  assert(arenaRollSeen==1 && !cancel && !hide && !drop && !want);
  gPortResim=0; sMmExtra[0].reading=1;
  Mm_ViewPair(7,1,0,-1,8,2,0,-1,1);
  assert(arenaRollSeen==2 && cancel==1 && hide==1 && drop==1 && want==1);
  assert(sMvShown==-1 && sMvRequested==-1 && arenaDisplayed==-1 && sMvExtraKey==8);
  assert(!gArenaPublished && !gArenaStale && sMmExtra[0].want==2);
  Mm_ViewPair(7,1,0,-1,8,2,0,-1,1);
  assert(cancel==1 && hide==1 && want==2);
  arenaDisplayed=8;
  Mm_ViewPair(7,1,0,-1,-1,0,0,-1,1);
  assert(arenaDisplayed==-1 && sMvExtraKey==-1 && arenaSecondModel==-1 && drop>=2);
  online=0; generation=3;
  Mm_ViewPair(7,1,0,-1,9,3,0,-1,1);
  assert(cancel==1 && arenaRollSeen==2 && sMvExtraKey==9);
  puts("PASS: replay suppression, rollback invalidation, both slots, tile removal and offline behavior");
}
'''
with tempfile.TemporaryDirectory() as d:
    p=pathlib.Path(d)
    (p/'test.c').write_text(harness+pair+main)
    subprocess.run(['cc','-std=c11','-O2',str(p/'test.c'),'-o',str(p/'test')],check=True)
    subprocess.run([str(p/'test')],check=True)
