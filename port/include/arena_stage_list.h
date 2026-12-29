#ifndef BT4_ARENA_STAGE_LIST_H
#define BT4_ARENA_STAGE_LIST_H
/* View in native order. Groups hold the real cell numbers, including
   variants separated by other stages. Never reorder the save's array. */
enum { ARENA_LINES=12, ARENA_LIMIT=132 };
typedef struct {
    int count, pos, first[ARENA_LIMIT], size[ARENA_LIMIT];
    int next[ARENA_LIMIT], prev[ARENA_LIMIT];
} ArenaList;

/* A TEST9/10 peer consumes the same pad stream in the original 39 rows. */
static inline int ArenaFamilyMode(int id,int legacy){
    switch(id){
        case 58: return 23;
        case 0: case 59: return 70;
        case 60: case 26: return 1;
        case 40: return legacy?40:5;
        case 72: case 73: return legacy?2:id;
        case 68: case 45: return 10;
        case 41: return 28;
        case 6: return legacy?28:6;
        case 66: case 67: return 19;
        case 24: case 44: return legacy?20:id;
        case 29: case 65: return 9;
        case 11: return 46;
        case 17: case 3: return 31;
        case 51: return legacy?16:51;
        case 27: return 4;
        case 52: return 21;
        case 25: return 61;
        case 47: return 12;
        case 79: case 76: return 75;
        default: return id;
    }
}
static inline int ArenaFamily(int id){return ArenaFamilyMode(id,0);}
static inline void ArenaBuildListMode(ArenaList *l,const int *ids,int n,int cell,int *saved,int legacy){
    int i,k,rows[ARENA_LIMIT]={0};
    l->count=0;l->pos=-1;
    if(n>ARENA_LIMIT)n=ARENA_LIMIT;
    for(i=0;i<n;i++){
        int id=ids[i],key;
        if((unsigned)id>=125 || (id>35 && id<39))continue;
        key=ArenaFamilyMode(id,legacy);
        if(!rows[key]){
            k=l->count++;
            rows[key]=k+1;
            l->first[k]=l->prev[i]=l->next[i]=i;
            l->size[k]=1;
        }else{
            int root,last;
            k=rows[key]-1;
            root=l->first[k];last=l->prev[root];
            l->prev[i]=last;l->next[i]=root;
            l->next[last]=l->prev[root]=i;
            ++l->size[k];
        }
        if(i==cell){l->pos=k;saved[key]=cell+1;}
    }
    /* West City is near the end of the native table. Move its display
       row only. Variant links, saves and confirmations use native cells. */
    if(!legacy && rows[44] && (rows[24] || rows[20])){
        int from=rows[44]-1,to=rows[24]?rows[24]:rows[20];
        if(from>to){
            int first=l->first[from],size=l->size[from];
            for(i=from;i>to;i--){
                l->first[i]=l->first[i-1];
                l->size[i]=l->size[i-1];
            }
            l->first[to]=first;l->size[to]=size;
            if(l->pos==from)l->pos=to;
            else if(l->pos>=to && l->pos<from)l->pos++;
        }
    }
    for(k=0;k<l->count;k++){
        int j,at=l->first[k],choice=saved[ArenaFamilyMode(ids[at],legacy)]-1;
        for(j=0;j<l->size[k] && choice>=0;j++,at=l->next[at])
            if(at==choice){l->first[k]=at;break;}
    }
}
static inline void ArenaBuildList(ArenaList *l,const int *ids,int n,int cell,int *saved){
    ArenaBuildListMode(l,ids,n,cell,saved,0);
}
/* Count shared pad updates, independent of render rate and local clocks.
   Require two neutral samples to re-arm the same direction after bounce.
   A deliberate reversal is immediate. Keep native left/right repeats. */
typedef struct { int last,neutral,wait; } ArenaStageInput;
enum { ARENA_REPEAT_DELAY=60, ARENA_REPEAT_INTERVAL=12 };
static inline int ArenaStageDirection(ArenaStageInput *s,int held,int pressed,int repeat){
    int v=held&12;
    if(!v){
        if(s->last && ++s->neutral>=2)s->last=0;
        return repeat&3;
    }
    if(v==12)return 0;
    s->neutral=0;
    if(s->last!=v){
        s->last=v;
        s->wait=ARENA_REPEAT_DELAY;
        return pressed&v;
    }
    if(--s->wait>0)return 0;
    s->wait=ARENA_REPEAT_INTERVAL;
    return v;
}
/* The music header is a focus state, not a map ID. Holding Up stops
   there, so auto-repeat cannot slip past it or enter the music menu. */
static inline int ArenaListMove(const ArenaList *l,int cell,int pad,int *header){
    int k=l->pos;
    if(!l->count)return -1;
    if(k<0)return l->first[0];
    if(*header){
        if(pad&4)*header=0;
        return cell;
    }
    if(pad&8){
        if(k==0){*header=1;return cell;}
        return l->first[k-1];
    }
    if(pad&4)return l->first[(k+1)%l->count];
    if(pad&1)return l->prev[cell];
    if(pad&2)return l->next[cell];
    return cell;
}
/* Filter only the stage owner's local D-pad samples before they enter the
   network history. Never modify incoming or replayed buttons. A short loss
   of contact must not re-arm or trigger repeat. Button bytes are active low. */
static inline unsigned char ArenaStageSample(ArenaStageInput *s,unsigned char raw){
    int v=(~raw)&0x50;
    if(!v){
        if(s->last && ++s->neutral>=4)s->last=0;
        return raw;
    }
    if(v==0x50)return raw|0xf0;
    if(v!=s->last){
        s->last=v;
        s->neutral=0;
        s->wait=ARENA_REPEAT_DELAY;
    }else{
        if(s->neutral){
            s->neutral=0;
            s->wait=ARENA_REPEAT_DELAY;
        }
        if(--s->wait>0)return raw|0xf0;
        s->wait=ARENA_REPEAT_INTERVAL;
    }
    return raw|0xa0;
}
/* A legacy grid moves vertically by six cells. Show one option per native
   row in the current column. Mirror StgGrid_MoveRightWrap on locked cells.
   The BGM column keeps the previous stage, so recover its column by ID. */
static inline int ArenaGridList(ArenaList *l,const int *ids,int n,int stage){
    int col=0,i,j;
    l->count=0;l->pos=-1;
    if(n>ARENA_LIMIT)n=ARENA_LIMIT;
    for(i=0;i<n;i++)if(ids[i]==stage){col=i%6;break;}
    for(i=0;i<n;i+=6){
        for(j=0;j<6;j++){
            int cell=i+(col+j)%6;
            if(cell>=n)continue;
            int id=ids[cell];
            if((unsigned)id>=99 || (id>35 && id<39))continue;
            if(id==stage)l->pos=l->count;
            l->size[l->count]=1;
            l->first[l->count++]=cell;
            break;
        }
    }
    if(l->pos<0 && l->count)l->pos=0;
    return col;
}
static inline int ArenaListStart(int pos,int count){
    int start=pos-ARENA_LINES/2;
    if(start>count-ARENA_LINES)start=count-ARENA_LINES;
    return start>0?start:0;
}
#endif
