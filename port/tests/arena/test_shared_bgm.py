"""Compile the real R5.4 selector code with simulated clocks and catalogues."""
from pathlib import Path
import subprocess
import tempfile

root=Path(__file__).resolve().parents[3]
music=(root/'port/src/gs/snd_adx.c').read_text()
stage=(root/'src/menu/arena_map.inc').read_text()
src=r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include "plat_songs.h"
typedef uint32_t Uint32;
typedef uint64_t Uint64;
#define SDL_getenv(x) 0
#define SDL_Log(...) ((void)0)
static unsigned seed, tick;
static int online=1, shuffled;
int Port_NetActive(void) {return online;}
unsigned Port_NetSeed(void) {return seed;}
unsigned Port_NetTick(void) {return tick;}
static int ShuffleTrack(const int *ids,int n,Uint64 *s,int *previous) {
    ++shuffled;
    return n>0 ? ids[n-1] : 8;
}
'''
src+=music[music.index('static int sSelectorFile'):music.index('#include <math.h>')]
src+=stage[stage.index('int ModernMapTrack('):stage.index('int ModernMapControls(')]
src+=r'''
int main(void) {
    int standard[]={0,14,39,220,225,226,24,25};
    int custom[8+PORT_OST_COUNT]={226,25,14,39,24,225,220,0};
    for (int i=0;i<PORT_OST_COUNT;i++) custom[8+i]=PORT_OST_FIRST+i;
    for (seed=1;seed<9;seed++) for(tick=0;tick<1024;tick++){
        int expected=PortSongs_SelectorTrack(standard,8);
        assert(expected!=24 && expected!=25 && expected<PORT_OST_FIRST);
        for (int n=PORT_UT_COUNT;n<=PORT_OST_COUNT;n++){
            sSelectorFile=-1;
            assert(ModernMapTrack(custom,8+n)==expected);
            assert(sSelectorFile==PORT_BGM_FILE(expected)-1);
        }
        tick+=5;
        ModernMapTrack(custom,8);
        tick-=5;
        assert(ModernMapTrack(custom,8)==expected);
    }
    assert(!shuffled);
    online=0;
    assert(ModernMapTrack(custom,8+PORT_OST_COUNT)==custom[7]);
    assert(shuffled==1 && sSelectorFile==-1);
    puts("PASS: 8192 seed/tick pairs, stock, 23/24 native tracks, restored tick and offline shuffle");
}
'''
with tempfile.TemporaryDirectory() as d:
    exe=Path(d)/'check'
    subprocess.run(['cc','-std=c11','-O2','-I',str(root/'port/include'),'-x','c','-','-o',exe],input=src,text=True,check=True)
    subprocess.run([exe],check=True)
