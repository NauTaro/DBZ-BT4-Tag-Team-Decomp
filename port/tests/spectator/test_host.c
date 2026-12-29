/* Test settings migration, input routing and rollback without physical input. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
struct Setting { const char *name;int value; } settings[20];
static int setting_count,writes,input_reads;
int gPortOverlayOpen,gPortResim;
int Port_Setting(const char *name,int fallback) { int i;for(i=0;i<setting_count;i++)if(!strcmp(settings[i].name,name))return settings[i].value;return fallback; }
void Port_SettingSave(const char *name,int value) {
    int i;for(i=0;i<setting_count;i++)if(!strcmp(settings[i].name,name)){settings[i].value=value;return;}
    settings[setting_count++]=(struct Setting){name,value};
}
void Port_SettingsWrite(void) { writes++; }
void PortInput_Spectator(float *axes) { int i;input_reads++;for(i=0;i<7;i++)axes[i]=0;axes[0]=.5f; }
static int recording;
int Port_ReplayVideoStart(void) { return recording=1; }
void Port_ReplayVideoStop(void) { recording=0; }
static int pn,ps,pt,pz; int Port_NetActive(void){return pn;} int Port_NetSpectating(void){return ps;} int Port_TagNetwork(void){return pt;} int PortZw_NetActive(void){return pz;}
#include "../../src/gs/spectator_camera.c"
int main(void) {
    float eye[4]={0,-20,-100,1},rot[4]={0,0,0,1},targets[8]={-20,-10,0,10,20,-10,0,10};
    const float projection[2]={.517f,1.777f};
    float result_eye[4],result_rot[4],zoom;SpecCamera saved;int reads;
    assert(PortSpectator_Mode()==0);
    Port_SettingSave("spectator_camera",1);assert(PortSpectator_Mode()==1);
    PortSpectator_SetMode(2);PortSpectator_SetTarget(1);PortSpectator_SetSpeed(400);PortSpectator_SetZoom(150);
    PortSpectator_SetInputActive(1);
    assert(PortSpectator_Camera(eye,rot,targets,2,projection,result_eye,result_rot,&zoom));
    assert(sCamera.mode==2 && sCamera.target==1 && zoom==1.5f);
    assert(PortSpectator_Count()==2 && PortSpectator_Speed()==400);
#ifdef BT4_TEST_SOFT
    extern int camera_from_battle(float *,float *,float *);
    for(int mode=1;mode<=3;mode++) {
        PortSpectator_SetMode(mode);
        for(int i=0;i<1000;++i) {
            assert(camera_from_battle(result_eye,result_rot,&zoom));
            assert(zoom==1.5f && !memcmp(result_eye,sCamera.eye,16) && !memcmp(result_rot,sCamera.rotation,16));
        }
    }
    puts("PASS: 3000 battle-to-host calls across three camera modes");
#endif
    saved=sCamera;reads=input_reads;gPortResim=1;
    assert(!PortSpectator_Camera(eye,rot,targets,2,projection,result_eye,result_rot,&zoom));
    assert(!memcmp(&sCamera,&saved,sizeof(saved)) && input_reads==reads);gPortResim=0;
    gPortOverlayOpen=1;
    PortSpectator_Camera(eye,rot,targets,2,projection,result_eye,result_rot,&zoom);
    assert(input_reads==reads);gPortOverlayOpen=0;
    PortSpectator_SetInputActive(1);assert(PortSpectator_ConsumesInput());
    assert(PortSpectator_FilterButtons(0xffff)==0x0009); /* Start and Select remain usable */
    PortSpectator_SetInputActive(0);assert(PortSpectator_FilterButtons(0xffff)==0xffff); /* pause navigation */
    reads=input_reads;PortSpectator_Camera(eye,rot,targets,2,projection,result_eye,result_rot,&zoom);
    assert(input_reads==reads); /* pause directions must not move the camera */
    PortSpectator_ResetCamera();assert(PortSpectator_Zoom()==100);
    PortSpectator_Camera(eye,rot,targets,2,projection,result_eye,result_rot,&zoom);assert(zoom==1);
    PortSpectator_SetMode(1);PortSpectator_SetInputActive(1);
    PortSpectator_Camera(eye,rot,targets,2,projection,result_eye,result_rot,&zoom);
    Photo_Mouse(100,-80,100);PortSpectator_Camera(eye,rot,targets,2,projection,result_eye,result_rot,&zoom);
    assert(result_rot[1]>.3f && result_rot[0]>.2f && zoom>1.09f);
    for(int i=0;i<6;i++){Photo_Action(2,0);assert(Photo_Motion()>0);}
    Photo_Action(3,0);assert(Photo_Hide());Photo_Action(3,0);assert(!Photo_Hide());
    Photo_Action(1,1);assert(!Photo_Motion() && !PortSpectator_ConsumesInput() && PortSpectator_FilterButtons(65535)==65535);
    Photo_Action(1,1);assert(PortSpectator_ConsumesInput());Photo_Action(2,1);
    pn=1;assert(!Photo_Motion() && !PortSpectator_Mode() && !PortSpectator_ConsumesInput());
    ps=1;assert(PortSpectator_Mode()==1 && !Photo_Motion());pn=ps=0;
    pt=1;assert(!PortSpectator_Mode());pt=0;pz=1;assert(!PortSpectator_Mode());pz=0;
    puts("PASS mouse, wheel, 6 poses, HUD, control handoff, online guards");
    PortSpectator_EndBattle();assert(!sCamera.live && !PortSpectator_ConsumesInput());
    PortSpectator_SetMode(0);assert(Port_Setting("spectator_camera",-1)==0);
    assert(!PortSpectator_Camera(eye,rot,targets,2,projection,result_eye,result_rot,&zoom));
    assert(writes>0);puts("PASS: R7 setting migration; persistent mode/target/speed/zoom; rollback skips all camera input/state; F1 input isolation; Start/Select passthrough; pause navigation; camera reset; battle cleanup.");
    const Bt4DiosHud hud={{"First","Second"},{42,78}};
    Bt4DiosHud read={0};
    Port_DiosViewerBegin(&hud,1);
    assert(Port_DiosViewerReadHud(&read)&&read.ping[1]==78&&!strcmp(read.names[0],"First"));
    assert(!recording);
    Port_DiosViewerStartVideo();
    assert(recording);
    Port_DiosViewerEnd();
    assert(!recording&&!Port_DiosViewerReadHud(&read));
    return 0;
}
