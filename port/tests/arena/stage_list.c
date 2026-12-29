/* B14 Rev2. Check every native cell and the shared music header. */
#include "../../include/arena_stage_list.h"
#include <stdio.h>
#include <assert.h>
#include <string.h>
static int ids[]={23,58,5,40,34,48,70,0,59,1,60,26,2,72,73,10,68,45,33,8,13,28,41,6,19,66,67,39,7,18,20,24,9,29,65,30,46,11,32,31,17,3,14,22,16,51,4,27,21,52,61,25,12,47,15,80,78,75,79,76,44,56,42,57,50,35};
static void test_navigation(void){
    ArenaStageInput s={0};
    int i;
    for(int v=4;v<=8;v+=4){
        for(i=0;i<110;i++){
            int native=i==0 || (i>=41 && (i-41)%4==0)?v:0;
            int expected=i==0 || (i>=60 && (i-60)%12==0)?v:0;
            assert(ArenaStageDirection(&s,v,i?0:v,native)==expected);
        }
        assert(!ArenaStageDirection(&s,0,0,0));
        assert(!ArenaStageDirection(&s,v,v,v));
        assert(!ArenaStageDirection(&s,0,0,0));
        assert(!ArenaStageDirection(&s,0,0,0));
        assert(ArenaStageDirection(&s,v,v,v)==v);
    }
    assert(ArenaStageDirection(&s,4,4,4)==4);
    assert(!ArenaStageDirection(&s,12,8,8));
    assert(ArenaStageDirection(&s,8,8,8)==8);
    assert(ArenaStageDirection(&s,2,2,2)==2);
    assert(ArenaStageDirection(&s,1,1,1)==1);
    assert(ArenaStageDirection(&s,5,5,5)==4);
    puts("Taps, holds, bounce, reversal, chords and variants OK");
}
static void test_groups(void){
    ArenaList l;
    int saved[ARENA_LIMIT]={0};
    int n=sizeof ids/sizeof *ids;
    int rows[]={23,5,34,48,70,1,2,72,73,10,33,8,13,28,6,19,39,7,18,20,24,44,9,30,46,32,31,14,22,16,51,4,21,61,12,15,80,78,75,56,42,57,50,35};
    ArenaBuildList(&l,ids,n,0,saved);
    assert(l.count==44);
    for(int i=0;i<44;i++)assert(ids[l.first[i]]==rows[i]);
    assert(l.size[1]==2 && ids[l.next[l.first[1]]]==40);
    assert(l.size[13]==2 && ids[l.next[l.first[13]]]==41);
    int single[]={6,7,8,14,19,20,21,29,30};
    for(unsigned i=0;i<sizeof single/sizeof *single;i++)assert(l.size[single[i]]==1);
    ArenaBuildList(&l,ids,n,3,saved);
    assert(l.pos==1 && l.first[l.pos]==3);
    ArenaBuildList(&l,ids,n,4,saved);
    assert(l.first[1]==3);
    int subset[]={20,9,29,44,35};
    ArenaBuildList(&l,subset,5,3,saved);
    assert(l.pos==1 && l.count==4 && l.first[1]==3 && l.size[2]==2);
    memset(saved,0,sizeof saved);
    ArenaBuildListMode(&l,ids,n,19,saved,1);
    assert(l.count==39 && l.pos==10 && ids[l.first[15]]==7);
    assert(l.next[2]==2 && l.next[12]==13 && l.next[13]==14);
    assert(l.next[30]==31 && l.next[31]==60 && l.next[44]==45 && l.next[22]==23);
    puts("44 rows, temple night, three cities, Cell, Namek, space and 39-row compatibility OK");
}
int main(void){
    test_navigation();
    test_groups();
    int saved[ARENA_LIMIT]={0},seen[ARENA_LIMIT]={0},header=0;
    int n=sizeof(ids)/sizeof(ids[0]),i,j;
    ArenaList l;
    ArenaBuildList(&l,ids,n,0,saved);
    for(i=0;i<l.count;i++){
        int cell=l.first[i];
        for(j=0;j<l.size[i];j++){
            assert(!seen[cell]++);
            assert(l.prev[l.next[cell]]==cell);
            assert(ArenaFamily(ids[cell])==ArenaFamily(ids[l.first[i]]));
            cell=l.next[cell];
        }
        assert(cell==l.first[i]);
    }
    for(i=0;i<n;i++){
        ArenaBuildList(&l,ids,n,i,saved);
        assert(seen[i] && l.first[l.pos]==i);
        assert(ArenaListMove(&l,i,2,&header)==l.next[i]);
        assert(ArenaListMove(&l,i,1,&header)==l.prev[i]);
        assert(ArenaListMove(&l,i,4,&header)==l.first[(l.pos+1)%l.count]);
        if(l.pos)assert(ArenaListMove(&l,i,8,&header)==l.first[l.pos-1]);
        assert(!header);
    }
    printf("%d stages in %d rows OK\n",n,l.count);
    ArenaBuildList(&l,ids,n,1,saved);
    for(i=0;i<40;i++)assert(ArenaListMove(&l,1,8,&header)==1 && header==1);
    assert(ArenaListMove(&l,1,2,&header)==1 && header);
    assert(ArenaListMove(&l,1,4,&header)==1 && !header);
    ArenaBuildList(&l,ids,n,2,saved);
    assert(ArenaListMove(&l,2,8,&header)==1);
    for(i=0;i<n;i++){
        assert(ArenaGridList(&l,ids,n,ids[i])==i%6);
        assert(l.count==11 && l.pos==i/6 && l.first[l.pos]==i);
        assert(l.first[(l.pos+1)%11]==(i+6)%n);
        assert(l.first[(l.pos+10)%11]==(i+n-6)%n);
    }
    int extra[]={-1,36,37,38,99,124,125,35};
    ArenaGridList(&l,extra,8,35);
    assert(l.count==1 && l.pos==0 && l.first[l.pos]==7);
    int locked[]={23,36,40,37,38,1,2,5,6};
    assert(ArenaGridList(&l,locked,9,5)==1 && l.first[0]==2 && l.first[1]==7);
    ArenaStageInput pad={0};
    for(i=0;i<5;i++){
        int expected=i?0xff:0xbf;
        assert(ArenaStageSample(&pad,0xbf)==expected);
        assert(ArenaStageSample(&pad,0xbf)==0xff);
        assert(ArenaStageSample(&pad,0xff)==0xff);
        assert(ArenaStageSample(&pad,0xff)==0xff);
    }
    assert(ArenaStageSample(&pad,0xef)==0xef);
    for(i=1;i<=84;i++)assert(ArenaStageSample(&pad,0xef)==(i>=60 && i%12==0?0xef:0xff));
    for(i=0;i<4;i++)assert(ArenaStageSample(&pad,0xff)==0xff);
    assert(ArenaStageSample(&pad,0xef)==0xef);
    assert(ArenaStageSample(&pad,0xaf)==0xff);
    assert(ArenaStageSample(&pad,0xdf)==0xdf);
    assert(ArenaStageSample(&pad,0x7f)==0x7f);
    puts("Online D-pad bounce, reversal, repeat, horizontal and grid rows OK");
    ArenaBuildList(&l,extra,8,4,saved);
    assert(l.count==3 && l.pos==0 && l.first[1]==5 && l.first[2]==7);
    ArenaBuildList(&l,extra,4,0,saved);
    assert(!l.count && ArenaListMove(&l,0,8,&header)<0);
    for(n=1;n<310;n++)for(i=0;i<n;i++){
        int start=ArenaListStart(i,n);
        assert(start>=0 && start<=i && i<start+ARENA_LINES);
        if(n>=ARENA_LINES)assert(start+ARENA_LINES<=n);
    }
    puts("Up stops at BGM, Down restores variant, locked/padded slots skipped, list bounds OK");
}
