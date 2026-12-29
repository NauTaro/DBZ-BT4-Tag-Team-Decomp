/* Reuse the selector viewer. A stage change owns the same async file queue
 * as face reads, so the two state machines must never request concurrently. */
int gArenaChangingStage;
static int mapExit;
static int mapActive,mapWanted,mapAge,mapOrbit,mapSong,mapSongAge,mapAudible,mapHome,mapLoaded;
static int mapChoices[ARENA_LIMIT],mapHeader;
static ArenaStageInput mapInput;
static int mapPadActive;
int ModernMapPadActive(void){return arenaOpen && mapActive && mapPadActive;}
/* Drawing the list is local. In a shared-pad session the interpretation
   of input is fixed at connection. Tag already mirrors the host's IDs. */
int ModernMapLocal(void){return arenaOpen;}
/* R5 2.1 owns the online seed, restored tick and selector audio path.
   Keep bonus tracks available for explicit selection and Random without
   changing the entry pool shared with stock clients. */
int ModernMapTrack(const int *ids,int n){
    if(ids && n>PORT_UT_COUNT){
        int extra=ids[n-1]-PORT_OST_FIRST+1;
        if((extra==PORT_UT_COUNT || extra==PORT_OST_COUNT) && n>extra && ids[n-extra]==PORT_OST_FIRST)n-=extra;
    }
    return PortSongs_SelectorTrack(ids,n);
}
int ModernMapControls(void){
    extern int Port_NetSession(void);
    return Port_NetSession() ? Port_NetStageList() : arenaOpen;
}
int ModernMapDirection(int selecting){
    if(!selecting || !ModernMapControls() || Port_NetLegacyStageList()){
        memset(&mapInput,0,sizeof mapInput);
        return gPad[0].gameRepeat;
    }
    return ArenaStageDirection(&mapInput,gPad[0].gameHeld,gPad[0].gamePressed,gPad[0].gameRepeat);
}
int ModernMapMusic(void){return ModernMapControls() && mapHeader;}
int ModernMapStep(int *ids,int count,int cell,int pad){
    ArenaList l;
    int was=mapHeader,next;
    ArenaBuildListMode(&l,ids,count,cell,mapChoices,Port_NetLegacyStageList());
    next=ArenaListMove(&l,cell,pad,&mapHeader);
    if(mapHeader!=was){
        Snd_PlaySe(2,0);
        if(getenv("BT4_RENDER_TEST") && getenv("BT4_MAP_BROWSE_TEST"))
            fprintf(stderr,"Modern header=%d cell=%d\n",mapHeader,cell);
    }
    return next;
}
/* Keep the preview's playhead on confirmation. If the cursor moved too
   quickly to audition, let the normal confirm path start the track. */
int ModernMapCommit(int cursor){
    int audible;
    if(!ModernMapLocal())return 0;
    audible=mapAudible==cursor;
    mapAudible=-1;
    if(getenv("BT4_RENDER_TEST") && getenv("BT4_MAP_BROWSE_TEST"))
        fprintf(stderr,"Modern commit=%d continuing=%d\n",cursor,audible);
    return audible;
}
/* Category rows are negative. Every other row is an original list index.
   Never send a visual row to Bgm_Play, the save file or the match. */
static const int musicOrder[5][47]={
    {0,12,10,82,62,13,7,14,16,81,67,65,39,79,5,70,11,71,63,15,23,9,75,83,4,3,89,76,61,64,74,20,17,22,1,34,19,2,59,58,220,54,55,56,57,PORT_KISEKI_ID,-1}, /* Dragon Ball OST */
    {8,78,73,72,69,68,-1}, /* Dragon Ball GT OST */
    {66,77,32,27,193,192,-1}, /* Dragon Ball Kai OST */
    {211,192,191,28,219,217,218,208,212,225,224,215,6,216,195,196,207,214,190,85,213,226,222,223,26,185,204,186,184,29,181,206,205,209,187,194,210,21,221,90,91,87,-1}, /* Dragon Ball Super OST */
    {227,228,229,230,231,232,233,234,235,236,237,238,239,240,241,242,243,244,245,246,247,248,249,-1}, /* Ultimate Tenkaichi OST */
};
static struct {
    int active,opened,pos,n;
    int row[PORT_SONG_FIRST_OFFSET+PORT_SONG_MAX+PORT_OST_COUNT+8];
    int ordinal[PORT_SONG_FIRST_OFFSET+PORT_SONG_MAX+PORT_OST_COUNT+8];
    ArenaStageInput input;
} menuOst;

static void MusicRows(const int *ids,int count) {
    int g,i,j,n=0;
    for(int seq=0;seq<7;seq++) {
        g=seq<4?seq:seq==4?6:seq-1;
        int head=n,number=0;
        menuOst.row[n]=-1-g;
        menuOst.ordinal[n++]=0;
        for(i=0;i<(g==6?MUSICA_DAIMA_N:g==5?count:(int)(sizeof musicOrder[0]/sizeof musicOrder[0][0]));i++) {
            int id=g==6?kMusicaDaima[i]:g==5?ids[i]:musicOrder[g][i];
            if(g==5 && id<PORT_SONG_FIRST_OFFSET)continue;
            if(g<5 && id<0)break;
            for(j=0;j<count && ids[j]!=id;j++){}
            if(j==count)continue;
            ++number;
            if(menuOst.opened==g+1) {
                menuOst.row[n]=j;
                menuOst.ordinal[n++]=number;
            }
        }
        if(!number)n=head;
        else menuOst.ordinal[head]=number;
    }
    if(count && ids[count-1]==CHARSEL_BGM_RANDOM) {
        menuOst.row[n]=count-1;
        menuOst.ordinal[n++]=0;
    }
    menuOst.n=n;
}
void ModernMusicOpen(int *ids,int count) {
    memset(&menuOst,0,sizeof menuOst);
    if(!ModernMapControls() || (Port_NetSession() && !Port_NetOst()))return;
    MusicRows(ids,count);
    menuOst.active=menuOst.n>0;
    mapSongAge=0;
}
static int MusicHeading(void) {
    int row=menuOst.active?menuOst.row[menuOst.pos]:0;
    return row<0?-row:0;
}
int ModernMusicStep(int *ids,int count,int *cursor) {
    int dir,group;
    if(!menuOst.active)return 0;
    dir=ArenaStageDirection(&menuOst.input,gPad[0].gameHeld,gPad[0].gamePressed,gPad[0].gameRepeat);
    if(dir&12) {
        int next=(menuOst.pos+menuOst.n+((dir&8)?-1:1))%menuOst.n;
        menuOst.pos=next;
        if(menuOst.row[next]>=0)*cursor=menuOst.row[next];
        Snd_PlaySe(1,0);
    }else if((gPad[0].gamePressed&0x200) && (group=MusicHeading())) {
        menuOst.opened=group==menuOst.opened?0:group;
        MusicRows(ids,count);
        for(menuOst.pos=0;menuOst.pos<menuOst.n-1 && menuOst.row[menuOst.pos]!=-group;menuOst.pos++){}
        Snd_PlaySe(1,1);
    }else if((gPad[0].gamePressed&0x400) && menuOst.opened) {
        group=menuOst.opened;
        menuOst.opened=0;
        MusicRows(ids,count);
        for(menuOst.pos=0;menuOst.pos<menuOst.n-1 && menuOst.row[menuOst.pos]!=-group;menuOst.pos++){}
        Snd_PlaySe(1,2);
    }else if(gPad[0].gamePressed&0x600) {
        menuOst.active=0;
        return 0;
    }
    if(getenv("BT4_RENDER_TEST") && getenv("BT4_MAP_BROWSE_TEST") && ((dir&12)||(gPad[0].gamePressed&0x600)))
        fprintf(stderr,"OST group=%d pos=%d heading=%d cursor=%d id=%d\n",menuOst.opened,menuOst.pos,MusicHeading(),*cursor,ids[*cursor]);
    return 1;
}
static void Map_List(ArenaMapFrame *m,int *ids,int n,int *tracks,int playing){
    ArenaList l;
    int songs=m->focus==2,i;
    if(m->local==ARENA_LIST_GRID_INPUT)m->col=ArenaGridList(&l,ids,n,m->stage);
    else ArenaBuildListMode(&l,ids,n,m->row*6+m->col,mapChoices,Port_NetLegacyStageList());
    m->grouped=songs && menuOst.active;
    m->heading=m->grouped?MusicHeading():0;
    m->opened=m->grouped?menuOst.opened:0;
    m->groupSize=0;
    if(m->opened)for(i=0;i<menuOst.n;i++)if(menuOst.row[i]==-m->opened){m->groupSize=menuOst.ordinal[i];break;}
    m->pos=m->grouped?menuOst.pos:songs?m->cursor:l.pos;
    m->total=m->grouped?menuOst.n:songs?m->count:l.count;
    m->start=ArenaListStart(m->pos,m->total);
    m->committed=playing;
    m->committedId=tracks[(unsigned)playing<(unsigned)m->count?playing:0];
    for(i=0;i<ARENA_LINES;i++){
        int k=m->start+i;
        if(m->grouped && k<m->total) {
            int r=menuOst.row[k];
            m->ids[i]=r<0?r:tracks[r];
            m->variants[i]=r;
            m->ordinal[i]=menuOst.ordinal[k];
            continue;
        }
        m->ids[i]=k>=m->total?-1:songs?tracks[k]:ids[l.first[k]];
        m->variants[i]=!songs && k<l.count?l.size[k]:0;
    }
}
static void Map_Reset(void){
    memset(mapChoices,0,sizeof mapChoices);
    memset(&mapInput,0,sizeof mapInput);
    menuOst.active=0;
    mapPadActive=mapHeader=0;
    mapExit=mapActive=mapAge=mapOrbit=mapSongAge=0;
    mapWanted=mapSong=mapAudible=mapLoaded=-1;
}
static void Map_Load(int id){
    gArenaChangingStage=1;
    Mm_ViewClose();
    gArenaChangingStage=0;
    Arena_ResetPair();
    gArenaStage=mapLoaded=id;
    gArenaHide=arenaBusy=1;
    arenaReady=mapOrbit=0;
    Mm_ViewOpen();
}
/* The preview owns the shared file queue until stage initialization ends.
 * A Back press must not start a character read on a half-loaded stage. */
static int Map_Leave(void){
    mapPadActive=0;
    if(!mapActive)return 1;
    Arena_VisualBegin();
    if(!arenaReady){
        arenaReady=ChrView_PortInitDone();
        arenaBusy=!arenaReady;
        if(arenaBusy){Arena_VisualEnd();return 0;}
    }
    if(mapHome!=gArenaStage)Map_Load(mapHome);
    Map_Reset();
    Arena_VisualEnd();
    return 1;
}
static void Map_Draw(void){
    extern void Mm_MapDraw(int);
    if(!mapActive || mapExit || mapWanted==CHARSEL_STAGE_RANDOM || !arenaReady || arenaBusy || gArenaStage<0 || mapWanted!=gArenaStage)return;
    Arena_VisualBegin();
    Mm_MapDraw(mapOrbit);
    if(++mapOrbit>=7200)mapOrbit=3600;
    Arena_VisualEnd();
}
int ModernStageTick(int id,int row,int col,int music,int cursor,int playing,
                    int total,int *tiles,int count,int *tracks,int readOK,int confirmed){
    static ArenaPairFrame frame;
    ArenaMapFrame *m=&frame.map;
    int i,selected,ok;
    if(!arenaOpen || !tiles || !tracks || count<=0 || total<=0)return 0;
    if(!mapActive){
        Map_Reset();
        mapHome=mapLoaded=gArenaStage;
        mapActive=1;
        memset(&frame,0,sizeof frame);
        for(i=0;i<2;i++)frame.p[i].v[2]=mapFighter[i];
    }
    arenaShow=1;
    extern s32 ColorFade_IsFadingOut(void);
    if(ColorFade_IsFadingOut() && mapExit<20)++mapExit;
    mapPadActive=!music && !confirmed && !mapExit;
    m->exitTick=mapExit;
    if(id!=mapWanted){mapWanted=id;mapAge=0;mapOrbit=0;}
    if(mapAge<120)++mapAge;
    ok=(unsigned)id<99 && (id<CHARSEL_STAGE_RANDOM || id>=39);
    Arena_VisualBegin();
    if(arenaBusy || readOK){
        if(!arenaReady){
            arenaReady=ChrView_PortInitDone();
            arenaBusy=!arenaReady;
        }else if(arenaBusy){
            Mm_ViewPair(-1,0,0,-1,-1,0,0,-1,0);
            arenaBusy=Mm_ViewLoading()||Mm_ArenaReading();
        }
        if(!confirmed && !mapExit && readOK && !arenaBusy && !Mm_ViewLoading() && !Mm_ArenaReading() && ok && mapAge>=5 && mapLoaded!=id)Map_Load(id);
    }
    Arena_VisualEnd();
    m->local=ModernMapControls()?ARENA_LIST:ARENA_LIST_GRID_INPUT;
    selected=music?cursor:playing;
    if((unsigned)selected>=(unsigned)count)selected=0;
    if(m->local && getenv("BT4_RENDER_TEST") && getenv("BT4_MAP_BROWSE_TEST") &&
       (m->stage!=id || !m->visible || m->cursor!=selected || (m->focus==2)!=music || (confirmed && !mapExit)))
        fprintf(stderr,"Modern map stage=%d cell=%d music=%d cursor=%d song=%d committed=%d confirm=%d\n",id,row*6+col,music,selected,tracks[selected],playing,confirmed);
    if(!music)menuOst.active=0;
    if(music && MusicHeading() && mapAudible>=0) {
        if((unsigned)playing<(unsigned)count && tracks[playing]!=CHARSEL_BGM_RANDOM && tracks[playing]!=CHARSEL_BGM_LOCKED){
            if(mapAudible!=playing)Bgm_Play(PORT_BGM_FILE(tracks[playing]));
        }else Bgm_Stop();
        mapAudible=-1;
    }
    if(mapSong!=selected || !music || MusicHeading()){mapSong=selected;mapSongAge=0;}
    if(music && !MusicHeading() && mapSongAge<18 && ++mapSongAge==18){
        int song=tracks[selected];
        if(song!=CHARSEL_BGM_RANDOM && song!=CHARSEL_BGM_LOCKED &&
           ((unsigned)song<0x100 || (unsigned)(song-PORT_SONG_FIRST_OFFSET)<(unsigned)gPortSongCount)){
            if(!m->local || selected!=mapAudible)Bgm_Play(PORT_BGM_FILE(song));
            mapAudible=selected;
            if(getenv("BT4_RENDER_TEST") && getenv("BT4_MAP_BROWSE_TEST"))
                fprintf(stderr,"Modern preview cursor=%d id=%d file=%d\n",selected,song,PORT_BGM_FILE(song));
        }else if(m->local && mapAudible>=0){
            /* A random or locked row must not keep auditioning the last track.
               Keep the marker so Cancel still restores the committed cue. */
            Bgm_Stop();
            mapAudible=count;
        }
    }
    if(!music && mapAudible>=0){
        int song=tracks[selected];
        if(selected!=mapAudible && song!=CHARSEL_BGM_RANDOM && song!=CHARSEL_BGM_LOCKED)Bgm_Play(PORT_BGM_FILE(song));
        else if(song==CHARSEL_BGM_RANDOM)Bgm_Stop();
        if(getenv("BT4_RENDER_TEST") && getenv("BT4_MAP_BROWSE_TEST"))
            fprintf(stderr,"Modern restore cursor=%d id=%d\n",selected,song);
        mapAudible=-1;
    }
    int changedStage=!m->visible || m->stage!=id;
    m->visible=1;m->stage=id;m->row=row;m->rows=(total+5)/6;m->col=col;
    int focus=music?2:m->local==ARENA_LIST?mapHeader:col==CHARSEL_STAGE_BGM_COL;
    m->clock=m->clock>=7199?3600:m->clock+1;
    /* Each selection starts bright, independent of map load time or frame rate. */
    if(m->local){
        int moved=(music && menuOst.active && (m->pos!=menuOst.pos || m->opened!=menuOst.opened)) || m->focus!=focus || (focus==0 && changedStage) || (music && m->cursor!=selected);
        m->focusAge=moved?0:(m->focusAge+1)%ARENA_STAGE_PULSE_TICKS;
    }else m->focusAge=m->focus!=focus?0:m->focusAge<30?m->focusAge+1:30;
    if(music && m->cursor!=selected){
        m->dir=selected==(m->cursor+1)%count?1:-1;
        m->moveAge=0;
    }else if(m->moveAge<30)++m->moveAge;
    m->focus=focus;m->cursor=selected;m->count=count;
    m->preview=music&&!MusicHeading()&&mapAudible==selected;
    m->ready=!arenaBusy && mapOrbit>=6 && ok && arenaReady && gArenaStage==id;
    m->age=m->ready?mapOrbit-6:mapAge;
    for(i=0;i<6;i++)m->grid[i]=(unsigned)(row*6+i)<(unsigned)total?tiles[row*6+i]:-1;
    for(i=0;i<5;i++)m->tracks[i]=tracks[(selected+count*2+i-2)%count];
    if(m->local)Map_List(m,tiles,total,tracks,playing);
    if(m->ready && m->age==0 && getenv("BT4_RENDER_TEST") && getenv("BT4_MAP_BROWSE_TEST"))
        fprintf(stderr,"Modern 3D ready stage=%d\n",id);
    Arena_PublishPair(&frame);
    return arenaReady && gArenaStage>=0?2:1;
}
