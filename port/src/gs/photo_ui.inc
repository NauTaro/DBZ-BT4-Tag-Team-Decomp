// Same palette and beveled plates as the options sidebar. Coordinates are in font units.
static const char *photoText(const char *es,const char *en,const char *pt){
    return f1_language()==1?en:f1_language()==2?pt:es;
}
static const char *photoName(int p){
    const char *names[]={photoText("Natural","Natural","Natural"),photoText("Pose 1","Pose 1","Pose 1"),"Pose 2","Pose 3","Pose 4","Pose 5","Pose 6"};
    return names[ImClamp(p,0,6)];
}
static const char *photoLabel(int i){
    const char *a[]={photoText("Mover","Move","Mover"),photoText("Girar","Rotate","Girar"),photoText("Altura","Height","Altura"),"Zoom",
        photoText("Acelerar","Boost","Acelerar"),Photo_Play()?photoText("Volver a cámara","Camera","Câmera"):photoText("Controlar J1","Play as P1","Controlar J1"),
        photoText("Cambiar pose","Next pose","Trocar pose"),photoText("Ocultar interfaz","Hide interface","Ocultar interface"),photoText("Recentrar","Recenter","Centralizar")};
    return a[i];
}
static void photoTextAt(ImDrawList*d,ImVec2 p,float h,float maxw,ImU32 c,const char*t,bool center=false){
    ImFont*f=ImGui::GetFont();
    float w=f->CalcTextSizeA(h,FLT_MAX,0,t).x;
    if(w>maxw){h*=maxw/w;w=maxw;}
    d->AddText(f,h,ImVec2(p.x-(center?w*.5f:0),p.y-h*.5f),c,t);
}
static void photoGlyph(ImDrawList*d,ImVec2 mid,float h,int i,bool pad,bool xbox){
    const ImU32 paper=IM_COL32(248,244,224,255),ink=IM_COL32(17,26,41,255);
    const float x=mid.x,y=mid.y,r=.46f*h;
    if(!pad&&(i==1||i==3)){
        d->AddRect(ImVec2(x-.32f*h,y-r),ImVec2(x+.32f*h,y+r),paper,.27f*h,0,h*.075f);
        if(i==1)d->AddRectFilled(ImVec2(x-.24f*h,y-.38f*h),ImVec2(x-.04f*h,y-.03f*h),options_accent(),.08f*h);
        else d->AddRectFilled(ImVec2(x-.07f*h,y-.34f*h),ImVec2(x+.07f*h,y+.04f*h),options_accent(),.06f*h);
        return;
    }
    if(pad && i>=6){
        ImU32 col=i==6?(xbox?IM_COL32(255,200,50,255):IM_COL32(62,228,184,255)):i==7?(xbox?IM_COL32(94,184,255,255):IM_COL32(255,150,203,255)):IM_COL32(255,104,97,255);
        d->AddCircleFilled(mid,r,ink,24);d->AddCircle(mid,r,col,24,.06f*h);
        if(xbox)photoTextAt(d,mid,.8f*h,h,col,i==6?"Y":i==7?"X":"B",true);
        else if(i==6)d->AddTriangle(ImVec2(x,y-.28f*h),ImVec2(x-.28f*h,y+.20f*h),ImVec2(x+.28f*h,y+.20f*h),col,.08f*h);
        else if(i==7)d->AddRect(ImVec2(x-.21f*h,y-.21f*h),ImVec2(x+.21f*h,y+.21f*h),col,0,0,.08f*h);
        else d->AddCircle(mid,h*.23f,col,24,.08f*h);
        return;
    }
    auto badge=[&](float cx,const char*t,float w,bool round){
        if(round){d->AddCircleFilled(ImVec2(cx,y),r,paper,24);d->AddCircle(ImVec2(cx,y),r*.83f,ink,24,h*.04f);}
        else d->AddRectFilled(ImVec2(cx-w*h*.5f,y-.4f*h),ImVec2(cx+w*h*.5f,y+.4f*h),paper,.14f*h);
        photoTextAt(d,ImVec2(cx,y),.65f*h,(w-.14f)*h,ink,t,true);
    };
    if(pad){
        if(i==2||i==3){badge(x-.63f*h,i==2?(xbox?"LB":"L1"):(xbox?"LT":"L2"),1.14f,false);badge(x+.63f*h,i==2?(xbox?"RB":"R1"):(xbox?"RT":"R2"),1.14f,false);}
        else badge(x,i==0?"L":i==1?"R":i==4?(xbox?"LS":"L3"):(xbox?"RS":"R3"),.91f,true);
    }else if(i==0){for(int j=0;j<4;j++)badge(x+(j-1.5f)*.76f*h,("W\0A\0S\0D"+2*j),.68f,false);}
    else if(i==2){badge(x-.45f*h,"Q",.8f,false);badge(x+.45f*h,"E",.8f,false);}
    else badge(x,i==4?"Shift":i==5?"V":i==6?"P":i==7?"H":"R",i==4?1.85f:.91f,false);
}
static void photoRibbon(){
    auto*d=ImGui::GetForegroundDrawList();ImVec2 s=ImGui::GetIO().DisplaySize;
    float h=ImMin(s.y/39.f,s.x/57.f),x=.025f*s.x,y=s.y-4.7f*h;
    if(h<1)return;
    bool play=Photo_Play(),pad=Photo_Pad(),local=Photo_Local();
    const ImU32 paper=IM_COL32(250,246,225,255);
    ImGui::PushFont(sFontBold,h);
    auto plate=[&](float a,float b,float w,float t,ImU32 c){
        ImVec2 p[]={{a+.35f*h,b},{a+w,b},{a+w-.35f*h,b+t},{a,b+t}};
        d->AddConvexPolyFilled(p,4,c);
    };
    plate(x,y,13*h,1.55f*h,options_accent());
    photoTextAt(d,{x+.65f*h,y+.78f*h},h,11.7f*h,IM_COL32(12,22,35,255),play?photoText("JUGADOR 1","PLAYER 1","JOGADOR 1"):photoText("MODO FOTO","PHOTO MODE","MODO FOTO"));
    if(local&&!play){plate(x+13*h,y,7*h,1.55f*h,IM_COL32(13,24,40,235));photoTextAt(d,{x+16.5f*h,y+.78f*h},h,6*h,paper,photoName(Photo_Pose()),true);}
    int actions[6],n=0;
    if(!play){actions[n++]=0;actions[n++]=1;actions[n++]=3;if(local)actions[n++]=6;actions[n++]=7;}
    if(local)actions[n++]=5;
    if(n){
        float w=ImMin(s.x*.95f/n,12.5f*h);plate(x,y+1.55f*h,n*w,2.05f*h,IM_COL32(7,15,27,224));
        for(int k=0;k<n;k++){
            int i=actions[k];float a=x+w*k;
            photoGlyph(d,{a+1.9f*h,y+2.57f*h},h,i,pad,PortInput_XboxGlyphs(0));
            photoTextAt(d,{a+3.7f*h,y+2.57f*h},.94f*h,w-4.1f*h,paper,photoLabel(i));
        }
    }
    ImGui::PopFont();
}
static void spectator_tab(){
    int mode=PortSpectator_Mode();
    if(!Photo_Local()&&!Port_NetSpectating()){
        ImGui::TextWrapped("%s",photoText("Disponible en combate local o al observar una partida.","Available in local battles or while watching a match.","Disponível em lutas locais ou ao assistir a uma partida."));return;
    }
    const char *modes[]={"Game camera","Free camera","Follow fighter","Fight overview"};
    const char *modeNames[4];for(int j=0;j<4;j++)modeNames[j]=f1_text(modes[j]);
    ImGui::SetNextItemWidth(-1);
    if(ImGui::Combo("##photo-mode",&mode,modeNames,4))PortSpectator_SetMode(mode);
    if(!mode)ImGui::TextWrapped("%s",photoText("Elegí Cámara libre para empezar.","Choose Free camera to start.","Escolha Câmera livre para começar."));
    ImGui::BeginDisabled(!mode);
    if(mode==2){int actor=PortSpectator_Target()+1;if(ImGui::SliderInt(f1_text("Fighter"),&actor,1,ImMax(1,PortSpectator_Count())))PortSpectator_SetTarget(actor-1);}
    int speed=PortSpectator_Speed(),zoom=PortSpectator_Zoom();
    if(ImGui::SliderInt(f1_text("Camera speed"),&speed,25,400,"%d%%",ImGuiSliderFlags_AlwaysClamp))PortSpectator_SetSpeed(speed);
    if(ImGui::SliderInt(f1_text("Camera zoom"),&zoom,100,300,"%d%%",ImGuiSliderFlags_AlwaysClamp))PortSpectator_SetZoom(zoom);
    if(Photo_Local()){
        if(ImGui::Button(photoLabel(5)))Photo_Action(1,Photo_Pad());
        ImGui::SameLine();ImGui::BeginDisabled(Photo_Play());
        if(ImGui::Button(photoLabel(6)))Photo_Action(2,Photo_Pad());
        ImGui::SameLine();ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(options_accent()),"%s",photoName(Photo_Pose()));ImGui::EndDisabled();
    }
    if(ImGui::Button(f1_text("Reset camera")))PortSpectator_ResetCamera();
    ImGui::SameLine();
    if(ImGui::Button(Photo_Hide()?photoText("Mostrar interfaz","Show interface","Mostrar interface"):photoLabel(7)))Photo_Action(3,Photo_Pad());
    ImGui::EndDisabled();
    ImGui::Separator();
    ImGui::TextWrapped("%s",photoText("Arrastrá con el botón izquierdo para girar. Usá la rueda para ajustar el zoom.","Drag with the left mouse button to rotate. Scroll to zoom.","Arraste com o botão esquerdo para girar. Use a roda para ajustar o zoom."));
    if(ImGui::BeginTable("photo-keys",3,ImGuiTableFlags_RowBg|ImGuiTableFlags_SizingStretchProp)){
        ImGui::TableSetupColumn(photoText("Acción","Action","Ação"),0,44);
        ImGui::TableSetupColumn(photoText("Teclado y ratón","Keyboard & mouse","Teclado e mouse"),0,32);
        ImGui::TableSetupColumn(PortInput_XboxGlyphs(0)?"Xbox":"PlayStation",0,24);ImGui::TableHeadersRow();
        float h=ImGui::GetFontSize();
        for(int i=0;i<9;i++){
            if((i==5||i==6)&&!Photo_Local())continue;
            ImGui::TableNextRow();ImGui::TableSetColumnIndex(0);ImGui::TextUnformatted(photoLabel(i));
            for(int j=1;j<3;j++){ImGui::TableSetColumnIndex(j);ImVec2 p=ImGui::GetCursorScreenPos();
                photoGlyph(ImGui::GetWindowDrawList(),{p.x+ImGui::GetContentRegionAvail().x*.5f,p.y+.56f*h},1.08f*h,i,j==2,PortInput_XboxGlyphs(0));ImGui::Dummy({0,h*1.15f});}
        }
        ImGui::EndTable();
    }
}
