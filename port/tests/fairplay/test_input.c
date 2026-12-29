#include <assert.h>
#include <stdio.h>
enum { IN_HEAD=44, REDUNDANT=16, PAD=18, RING=4096 };
#include "../../src/gs/fair_input.h"
static uint8_t history[RING][PAD],pkt[IN_HEAD+REDUNDANT*PAD];
int main(void){
    uint32_t have=RING+3, first=have-8;
    for(int i=0;i<16;i++){
        memset(pkt+IN_HEAD+i*PAD,1+i,PAD);
        if(i<8)memset(history[(first+i)%RING],1+i,PAD);
    }
#define OK(b,f,c) fair_packet(pkt,b,f,c,have,have,history)
    assert(OK(sizeof pkt,first,16));
    assert(OK(sizeof pkt,have,16));
    assert(OK(sizeof pkt,have+1,16)); /* gap stays ignored by receive */
    assert(OK(sizeof pkt,first-8,16));
    for(int i=0;i<8*PAD;i++){
        pkt[IN_HEAD+i]^=1;
        assert(!OK(sizeof pkt,first,16));
        pkt[IN_HEAD+i]^=1;
    }
    assert(!OK(sizeof pkt,UINT32_MAX-1,16));
    assert(!OK(sizeof pkt,have+RING,16));
    assert(!OK(IN_HEAD,first,0));
    assert(!OK(sizeof pkt,first,17));
    for(int n=1;n<=16;n++)for(int b=0;b<=sizeof pkt+1;b++)
        assert(!!OK(b,first,n)==(b==IN_HEAD+n*PAD));
    uint32_t seed=1;
    for(int i=0;i<100000;i++){
        seed=seed*1664525u+1013904223u;
        uint32_t n=1+(seed>>28),f=have-(seed%20);
        assert(OK(IN_HEAD+n*PAD,f,n)==(f+n<=have||f==first||f==have));
    }
    puts("PASS input history, wrap, gaps, retransmits, size matrix and 100000 generated packets");
}
