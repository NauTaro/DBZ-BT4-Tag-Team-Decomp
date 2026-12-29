/* Host presentation only. Never write the controller history or a fighter's animation. */
extern int Port_NetActive(void),Port_NetSpectating(void),Port_TagNetwork(void),PortZw_NetActive(void);
static SDL_AtomicInt photoHero,photoPose,photoClean,photoPad,photoDX,photoDY,photoWheel;
static int photoBlocked(void){return !sDiosViewer && (Port_NetActive()||Port_TagNetwork()||PortZw_NetActive()) && !Port_NetSpectating();}
static void photoFlush(void){
    SDL_SetAtomicInt(&photoDX,0);SDL_SetAtomicInt(&photoDY,0);SDL_SetAtomicInt(&photoWheel,0);
}
static void photoEnd(void){
    photoFlush();SDL_SetAtomicInt(&photoHero,0);SDL_SetAtomicInt(&photoPose,0);SDL_SetAtomicInt(&photoClean,0);
}
int Photo_Active(void){return __atomic_load_n(&sInputActive,__ATOMIC_RELAXED) && !sDiosViewer && PortSpectator_Mode()!=0;}
int Photo_Play(void){return SDL_GetAtomicInt(&photoHero);}
int Photo_Hide(void){return SDL_GetAtomicInt(&photoClean) && Photo_Active();}
int Photo_Pad(void){return SDL_GetAtomicInt(&photoPad);}
int Photo_Local(void){return !sDiosViewer&&!Port_NetActive()&&!Port_NetSpectating()&&!Port_TagNetwork()&&!PortZw_NetActive();}
int Photo_Pose(void){return SDL_GetAtomicInt(&photoPose);}
int Photo_Motion(void){
    static const int ids[]={0,3,11,12,13,18,23};
    int p=Photo_Pose();
    return p>0 && p<7 && !Photo_Play() && Photo_Active() && Photo_Local()?ids[p]:0;
}
void Photo_Action(int action,int pad){
    if(sDiosViewer||photoBlocked()||!PortSpectator_Mode())return;
    SDL_SetAtomicInt(&photoPad,pad);
    if(action==1){
        if(!Photo_Local())return;
        SDL_SetAtomicInt(&photoHero,!Photo_Play());SDL_SetAtomicInt(&photoPose,0);photoFlush();
    } else if(action==2 && !Photo_Play() && Photo_Local())SDL_SetAtomicInt(&photoPose,(Photo_Pose()+1)%7);
    else if(action==3)SDL_SetAtomicInt(&photoClean,!SDL_GetAtomicInt(&photoClean));
    else if(action==4 && !Photo_Play()){PortSpectator_ResetCamera();photoFlush();}
}
void Photo_Mouse(int x,int y,int wheel){
    if(!Photo_Active()||Photo_Play()||gPortOverlayOpen)return;
    SDL_SetAtomicInt(&photoPad,0);
    SDL_AddAtomicInt(&photoDX,x);SDL_AddAtomicInt(&photoDY,y);SDL_AddAtomicInt(&photoWheel,wheel);
}
static void photoApply(float *z,int mode,const float *rot){
    int x=SDL_SetAtomicInt(&photoDX,0),y=SDL_SetAtomicInt(&photoDY,0),w=SDL_SetAtomicInt(&photoWheel,0);
    if(!sCamera.live||sCamera.mode!=mode){sCamera.yaw=mode==1?rot[1]:.65f;sCamera.pitch=mode==1?rot[0]:-.18f;}
    if(x||y){sCamera.yaw=spec_angle(sCamera.yaw+.0035f*x);sCamera.pitch=spec_clamp(sCamera.pitch-.0035f*y,-1.45f,1.45f);}
    if(w)*z=spec_clamp(*z+w*0.1f,100,300);
}
