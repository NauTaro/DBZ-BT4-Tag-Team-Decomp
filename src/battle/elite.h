/* Experimental solo duel. All history comes from the CPU's own output
 * or delayed combat observations. No heap, files, network or game RNG. */
#pragma once
#include "gamma04.h"
#include "tempo.h"
typedef struct { int range,hp,ki,anim,guard,foeHp,foeGuard; } EliteView;
typedef struct {
    int rest[2][3], merit[2][3];
    int score[6][4], danger[3], entries[3];
} EliteMemory;
typedef struct {
    EliteMemory memory;
    EliteView ring[7], prev;
    int tick, last, hist[15], prevButtons, suggestion, suggestionAge;
    int feedback, choice, context, startHp, enemyHp, lock, hold, previous;
    int dangerWindow, approachBand, shield, exposed, idle, same, plan, planTime;
    int trial,win[2],loss[2],tie[2],discard[2],skipped[2];
    int pattern,pos,starts[2],done[2],aborted;
    int offers, used[4], learned, modeled;
} Elite;
static int eliteCap(int v,int lo,int hi){return v<lo?lo:v>hi?hi:v;}
static void eliteReset(Elite *e,int keep){
    EliteMemory m=e->memory;
    *e=(Elite){0};
    if(keep)e->memory=m;
    e->last=-1;
    e->hist[4]=e->hist[9]=e->hist[14]=-1;
}
static int eliteBand(int r){return r<26?0:r<100?1:2;}
static void eliteHistory(Elite *e,EliteView d,int buttons){
    int edge=buttons & ~e->prevButtons & 15;
    e->prevButtons=buttons;
    if(++e->suggestionAge>18)e->suggestion=0;
    if(!edge)return;
    int f[20]={d.range,d.hp,d.ki,d.anim,d.guard};
    int k;for(k=14;k>=5;k--)e->hist[k]=e->hist[k-5];
    for(k=0;k<4;k++)e->hist[k]=(edge>>k)&1;
    e->hist[4]=e->last<0?-1:e->tick-e->last;
    e->last=e->tick;
    for(k=0;k<15;k++)f[5+k]=e->hist[k];
    e->suggestion=gamma04(f,15);e->suggestionAge=0;e->modeled++;
}
/* Learning is bounded and local to the situation. No attribution across KO,
 * form change or interrupted observations. */
static void eliteObserve(Elite *e,EliteView d){
    int band=eliteBand(d.range);
    if(e->tick>7){
        if(e->prev.foeGuard&&!d.foeGuard)e->exposed=9;
        else if(e->exposed)e->exposed--;
        if(e->prev.range>d.range+2&&!e->dangerWindow){
            e->dangerWindow=15;e->approachBand=band;
        }
        if(e->dangerWindow){
            int hit=e->prev.hp>d.hp, b=e->approachBand;
            if(--e->dangerWindow==0||hit){
                int *v=&e->memory.danger[b];
                *v=(*v*3+(hit?100:0))/4;
                if(e->memory.entries[b]<100)e->memory.entries[b]++;
                e->dangerWindow=0;
            }
        }
    }
    e->shield=d.foeGuard?eliteCap(e->shield+1,0,90):0;
    if(e->feedback&&!--e->feedback){
        int dealt=eliteCap(e->enemyHp-d.foeHp,0,12000);
        int taken=eliteCap(e->startHp-d.hp,0,12000);
        if(e->trial){
            int k=e->trial-1, band=e->context/2;
            int *m=&e->memory.merit[k][band];
            if(dealt>taken){e->win[k]++;*m=eliteCap(*m+2,-4,4);}
            else if(taken>dealt){e->loss[k]++;*m=eliteCap(*m-3,-4,4);}
            else {e->tie[k]++;*m=eliteCap(*m-1,-4,4);}
            /* Back off for a finite number of eligible starts, then retry. */
            if(*m<0)e->memory.rest[k][band]=-*m;
            e->trial=0;
        }else{
            int reward=dealt>taken?16:taken>dealt?-18:-3;
            int *v=&e->memory.score[e->context][e->choice];
            *v=eliteCap((*v*3+reward*2)/4,-24,24);
        }
        e->learned++;
    }
    e->prev=d;
}
/* Return an optional single virtual button. Original sequences have priority.
 * The engine remains responsible for all timing, cost and collision rules. */
static int eliteStep(Elite *e,EliteView now,int freeSlot,int native,int difficulty){
    int t=e->tick++, out=0;
    /* Reconsider old evidence every 150 simulation steps. */
    if(t&&t%150==0){
        for(int row=0;row<6;row++){
            for(int col=0;col<4;col++)
                e->memory.score[row][col]=e->memory.score[row][col]*3/4;
        }
        for(int bandIndex=0;bandIndex<3;bandIndex++)
            e->memory.danger[bandIndex]=e->memory.danger[bandIndex]*3/4;
    }
    e->ring[t%7]=now;
    if(t<6){e->prevButtons=native;return 0;}
    EliteView d=e->ring[(t+1)%7];
    eliteObserve(e,d);
    int band=eliteBand(d.range),ctx=2*band+!!d.foeGuard;
    int urgent=t>=ELITE_LATE&&d.hp<d.foeHp;
    int risk=e->memory.entries[band]>=2?e->memory.danger[band]:0;
    if(e->lock)e->lock--;
    if(now.ki<=0)e->hold=0;
    if(!freeSlot||native){e->idle=0;e->hold=0;}
    else if(e->hold>0&&now.ki>0){out=1;e->hold--;}
    else if(++e->idle>=2+(29-eliteCap(difficulty,0,29))/8&&!e->lock&&!e->feedback){
        int prior=0,best=-1,high=7;
        const int button[4]={1,2,4,8};
        int ki=now.ki<d.ki?now.ki:d.ki;
        int allowed[4]={band<2&&ki>0,band>0&&ki>=10000,
                         band>0&&d.range<330&&ki>=20000,band==0&&!d.foeGuard};
        int score[4]={4+risk/3,band==2?15:9,band==1?12:6,14};
        if(e->exposed)score[3]+=12;
        if(e->shield>10){score[1]-=6;score[2]-=10;}
        if(t>=ELITE_EARLY&&d.hp>d.foeHp)score[0]+=4;
        if(t>=ELITE_MIDDLE&&d.hp<d.foeHp)score[1]+=4;
        if(urgent){score[3]+=6;score[0]-=4;}
        if(!e->planTime||e->plan!=ctx){
            e->plan=ctx;e->planTime=12;
        }
        e->planTime--;
        for(int i=0;i<4;i++){
            if(!allowed[i])continue;
            prior=e->suggestion==button[i]?7:0;
            int value=score[i]+prior+e->memory.score[e->plan][i]-
                      (e->previous==button[i]?e->same*4:0);
            if(value>high){best=i;high=value;}
        }
        e->offers++;
        if(best>=0){
            out=button[best];e->used[best]++;
            e->same=out==e->previous?eliteCap(e->same+1,1,4):1;
            e->previous=out;e->hold=out==1?3:0;
            e->lock=urgent?24:32;e->feedback=24;e->choice=best;
            e->context=e->plan;/* Hold the baseline for later scoring only. Never use pre-action damage. */
            e->startHp=now.hp;e->enemyHp=now.foeHp;
        }else{e->lock=10;e->same=0;}
    }
    eliteHistory(e,d,out?out:native);
    return out;
}

/* UI slider indices, zero-based. Astra/Dyspo 741..770 and UT Storm/Trunks
 * 988..995. These are inputs only. No hit or cancel is guaranteed. */
static int elitePlay(Elite *e,EliteView v,int clear,int neutral,int action,int native,int level){
    static const unsigned char close[30]={
        8,8,0,0,0,0,0,0,8,8,8,0,0,0,0,0,0,0,8,8,0,0,0,0,0,0,0,8,8,8};
    static const unsigned char approach[8]={2,2,2,10,10,10,10,10};
    /* Freeze the outcome when another controller takes over. Use the last
       pre-input observation after the same six-tick observation delay. */
    if(e->trial&&(!clear||native)&&e->feedback>6){
        if(e->pattern&&e->pos==1){
            e->discard[e->trial-1]++;e->trial=0;e->feedback=0;
        }else e->feedback=7;
    }
    if(e->pattern){
        int rush=e->pattern==1;
        int valid=neutral||(rush?(action==0x44||action==0x46):(action==0x0f||action==0x19));
        EliteView d=e->ring[(e->tick+1)%7];
        if(!clear||native||!valid||v.hp<e->startHp||d.foeGuard||
           (rush?d.range>=35:(d.range>=165||v.ki<10000))){
            e->pattern=0;e->aborted++;
            /* No action credit following an interruption by the native CPU. */
            if(e->feedback>7)e->feedback=7;
            if(e->lock>14)e->lock=14;
            eliteStep(e,v,0,native,level);
            return 0;
        }
        int key=rush?close[e->pos]:approach[e->pos];
        if(++e->pos==(rush?30:8)){e->done[e->pattern-1]++;e->pattern=0;}
        eliteStep(e,v,0,key,level);
        return key;
    }
    int key=eliteStep(e,v,clear&&neutral,native,level);
    if(level>=16&&!e->prev.foeGuard&&e->prev.hp==v.hp){
        int kind=key==8?1:(key==2&&e->prev.range<165&&e->prev.range>=26?2:0);
        if(kind){
            int *rest=&e->memory.rest[kind-1][e->context/2];
            if(*rest>0){
                (*rest)--;e->skipped[kind-1]++;
                return key;
            }
            e->trial=kind;
            e->pattern=kind;e->pos=1;e->starts[kind-1]++;
            e->feedback=kind==1?42:26;e->lock=e->feedback+5;
        }
    }
    return key;
}
