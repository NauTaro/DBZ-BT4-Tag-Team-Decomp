// Offline stage/music browser inside arenaDrawPair. The game keeps drawing
// its moving camera under the clear right side, including during auditions.
const bool songs=m.focus==2,header=m.focus==1;
const char *groups[]={"Dragon Ball OST","Dragon Ball GT OST","Dragon Ball Kai OST","Dragon Ball Super OST","Ultimate Tenkaichi OST",tr("Mis canciones","My songs","Minhas músicas"),MUSICA_DAIMA_TITULO};
const bool title=songs && m.grouped && m.heading>0 && m.heading<=7;
const bool folded=title && m.heading!=m.opened;
constexpr ImU32 white=IM_COL32(255,253,249,255),cream=IM_COL32(255,214,161,255);
constexpr ImU32 honey=IM_COL32(255,181,68,255),deep=IM_COL32(38,14,14,255);
constexpr ImU32 rowTop=IM_COL32(38,25,40,241),rowBase=IM_COL32(15,10,24,241);
constexpr ImU32 bgmTop=IM_COL32(106,48,29,249),bgmBase=IM_COL32(39,16,28,249);
constexpr ImU32 rowEdge=IM_COL32(255,192,138,182);
auto blend=[](ImU32 a,ImU32 b,float t){
    return ImGui::ColorConvertFloat4ToU32(ImLerp(ImGui::ColorConvertU32ToFloat4(a),ImGui::ColorConvertU32ToFloat4(b),t));
};
// The side glint and outline stay visible even at the dark end of the pulse.
const float cycle=.5f+.5f*cosf(m.focusAge*(6.2831853f/ARENA_STAGE_PULSE_TICKS));
const float pulse=cycle*cycle*(3.f-2.f*cycle);
const bool lightFill=pulse>=.60f;
const float time=m.clock*(6.2831853f/180);
auto label=[&](float x,float y,float width,float size,ImU32 c,const char *s,float align=.5f,bool shadow=true,float slant=0.f){
    if(!s||!*s)return;
    float w=font->CalcTextSizeA(size*u,FLT_MAX,0,s).x;
    float z=size*u*ImMin(1.f,width*ux/ImMax(1.f,w));
    ImVec2 a=p(x,y);a.x-=font->CalcTextSizeA(z,FLT_MAX,0,s).x*align;a.y-=z*.5f;
    int begin=dl->VtxBuffer.Size;
    if(shadow)dl->AddText(font,z,{a.x+u,a.y+2*u},0xcd090306,s);
    dl->AddText(font,z,a,c,s);
    if(slant)for(int j=begin;j<dl->VtxBuffer.Size;j++){
        ImVec2 &v=dl->VtxBuffer[j].pos;
        v.x+=(a.y+z*.5f-v.y)*slant;
    }
};
// All stage and music options use the same square-cornered frame.
auto optionRect=[&](float x,float y,float w,float h,ImU32 top,ImU32 bottom,ImU32 edge,float weight=1.6f){
    const auto a=p(x,y-h*.5f),b=p(x+w,y+h*.5f);
    dl->AddRectFilledMultiColor(a,b,top,top,bottom,bottom);
    dl->AddRect(a,b,edge,0.f,0,ImMax(1.f,weight*u));
};
auto glint=[&](float x,float y,float size,ImU32 color){
    auto flags=dl->Flags;dl->Flags&=~ImDrawListFlags_AntiAliasedFill;
    dl->AddQuadFilled(p(x-size,y),p(x,y-1.4f),p(x+size,y),p(x,y+1.4f),color);
    dl->AddQuadFilled(p(x,y-size*.58f),p(x+1.2f,y),p(x,y+size*.58f),p(x-1.2f,y),color);
    dl->Flags=flags;
};
constexpr ImU32 stageCountSky=IM_COL32(139,226,255,255);
auto variantArrow=[&](float x,float y,int dir,bool selected=false){
    // Match the stage counter, keeping a thin edge over the orange pulse.
    if(selected)
        dl->AddTriangleFilled(p(x+dir*9.5f,y),p(x-dir*6.4f,y+dir*9.2f),p(x-dir*6.4f,y-dir*9.2f),rowBase);
    else
        dl->AddTriangleFilled(p(x+dir*7+1,y+2),p(x-dir*5+1,y+dir*7+2),p(x-dir*5+1,y-dir*7+2),0xcd090306);
    dl->AddTriangleFilled(p(x+dir*7,y),p(x-dir*5,y+dir*7),p(x-dir*5,y-dir*7),stageCountSky);
};
auto highlight=[&](float x,float y,float w){
    for(int n=4;n>0;--n)
        dl->AddRect(p(x-2*n,y-23-2*n),p(x+w+2*n,y+23+2*n),IM_COL32(255,128,22,16+12*(4-n)),0.f,0,3*u);
    optionRect(x,y,w,47,blend(header?bgmTop:rowTop,IM_COL32(255,214,100,255),pulse),
        blend(header?bgmBase:rowBase,IM_COL32(252,117,13,255),pulse),blend(IM_COL32(255,154,51,255),white,pulse),2.7f);
    glint(x+w-30,y-23,18+5*sinf(time*2),white);
};
if(!m.ready || m.age<12){
    float a=m.ready?1.f-ImClamp(m.age/12.f,0.f,1.f):1.f;
    ImU32 c=IM_COL32(33,13,30,int(a*255)),b=IM_COL32(156,65,25,int(a*255));
    dl->AddRectFilledMultiColor(screen(0,0),screen(1440,810),c,c,b,c);
    if(!m.ready){
        if(m.stage==35){
            for(int j=0;j<3;j++)dl->AddCircle(p(975,345),(112+j*18+5*sinf(time+j))*u,IM_COL32(255,170,86,160-j*50),96,2*u);
            label(974,339,320,185,white,"?",.5f,true,.15f);
        }else{
            const char *msg=m.stage>=99?tr("Escenario adicional","Extra stage","Cenário extra"):tr("Cargando escenario","Loading stage","Carregando cenário");
            label(967,350,550,28,cream,msg);
            if(m.stage<99)for(int i=0;i<3;i++)dl->AddCircleFilled(p(952+i*15,387),3*u,IM_COL32(255,226,162,int(152+100*sinf(3*time-i))),10);
        }
    }
}
dl->AddRectFilledMultiColor(screen(0,474),screen(1440,755),0,0,0xed180d04,0xed180d04);
// Curve each strip of the luminous rim to follow the preview window.
auto rim=[](float y){float t=(y-330.f)/435.f;return 528.f+102.f*t*t;};
for(int j=0;j<81;j++){
    float y=j*10.f,x=rim(y),dx=(rim(y+10)-x)*ux;
    auto band=[&](float a,float b,ImU32 left,ImU32 right,bool fullWidth=false){
        int i=dl->VtxBuffer.Size;
        dl->AddRectFilledMultiColor(fullWidth?screen(0,y):p(x+a,y),p(x+b,y+10),left,right,right,left);
        if(dl->VtxBuffer.Size==i+4){
            dl->VtxBuffer[i+2].pos.x+=dx;
            if(!fullWidth)dl->VtxBuffer[i+3].pos.x+=dx;
        }
    };
    // Orange arc with a narrow, warm highlight and a soft outer glow.
    constexpr ImU32 dusk=IM_COL32(42,14,26,255),rust=IM_COL32(100,37,24,255);
    constexpr ImU32 copper=IM_COL32(183,73,26,255),orange=IM_COL32(253,125,35,255);
    constexpr ImU32 peach=IM_COL32(255,159,57,255),flare=IM_COL32(255,124,17,255);
    constexpr ImU32 edge=IM_COL32(255,133,38,191),core=IM_COL32(255,217,128,255);
    band(0,-350,dusk,rust,true);
    band(-350,-88,rust,copper);
    band(-88,-25,copper,orange);
    band(-25,-14,orange,peach);
    band(-14,-7,peach,flare);
    band(-7,-2,flare,core);
    band(-2,2,IM_COL32(255,244,209,255),IM_COL32(255,244,209,255));
    band(2,7,core,flare);
    band(7,14,flare,peach);
    band(14,20,peach,edge);
    band(20,54,edge,IM_COL32(255,111,23,0));
}
for(int j=0;j<425;j++){
    float y=12+(j*239%731),x=10+((j*197+j*j*11)%1000)*.001f*(rim(y)-13);
    if(!m.ready && (j&1))x=640+(j*223%785);
    int a=int(160+84*sinf(time+float(j)));
    if(j%31==0)glint(x,y,8,IM_COL32(255,241,218,a));
    else dl->AddCircleFilled(p(x,y),(j%7?.9f:1.8f)*u,j%5?IM_COL32(255,212,142,a):IM_COL32(180,224,255,a),5);
}
// Fine sparks concentrate along the arc, leaving the 3D preview clear.
for(int j=0;j<94;j++){
    float y=18+(j*137%715),x=rim(y)-14-(j*11%35);
    float shine=.5f+.5f*sinf(time*2+j);
    dl->AddCircleFilled(p(x,y),(.55f+shine)*u,IM_COL32(255,247,221,int(45+185*shine)),6);
}
for(int j=0;j<3;j++){
    float y=102+286*j+14*sinf(time+j);
    const float size=23+6*cosf(time+j);
    for(int n=1;n<=3;n++)dl->AddCircleFilled(p(rim(y),y),size*n*.28f*u,IM_COL32(255,223,152,42),24);
    glint(rim(y),y,size,white);
}
// BGM is navigated with Up, then the regular confirm button.
char note[128];
const bool brightHeader=header && lightFill;
if(header)highlight(34,50,453);
else optionRect(44,50,433,45,bgmTop,bgmBase,cream);
for(int i=0;i<7;i++){
    float h=5+(i*13%23)*(m.preview?.72f+.28f*sinf(.23f*m.clock+i):.8f);
    dl->AddRectFilled(p(69+i*5,50-h*.5f),p(72+i*5,50+h*.5f),brightHeader?deep:cream);
}
label(118,50,56,24,brightHeader?deep:cream,"BGM",0.f,!brightHeader);
label(447,50,265,22,brightHeader?deep:white,track(m.committedId),1.f,!brightHeader);
int slot=m.pos-m.start;
bool child=songs && m.grouped && m.opened>0 && m.opened<=7 && slot>=0 && slot<ARENA_LINES && m.ids[slot]>=0 && m.ordinal[slot]>0;
label(46,100,294,child?26:28,white,child?groups[m.opened-1]:songs?tr("Música","Music","Música"):tr("Escenarios","Stages","Cenários"),0.f,true,.10f);
if(!songs && m.local==ARENA_LIST_GRID_INPUT){
    snprintf(note,sizeof note,"Col. %d/6",m.col+1);
    label(313,100,110,19,cream,note,1.f);
}
if(child)snprintf(note,sizeof note,"%02d   /   %02d",m.ordinal[slot],m.groupSize);
else snprintf(note,sizeof note,"%02d   /   %02d",m.pos+1,m.total);
// Keep the music browser's palette independent of stage navigation.
constexpr ImU32 stageBlue=IM_COL32(79,185,255,255),navy=IM_COL32(9,39,99,255);
label(469,100,130,21,songs?cream:stageCountSky,note,1.f);
int lines=ImClamp(m.total-m.start,0,int(ARENA_LINES));
for(int k=0;k<lines;k++){
    const int pos=m.start+k,id=m.ids[k];
    const bool hot=pos==m.pos && !header,marked=songs && (m.grouped?m.variants[k]:pos)==m.committed && id>=0;
    const float y=148+k*51;
    const float x=hot?34.f:44.f,w=hot?453.f:433.f;
    if(hot)highlight(x,y,w);
    else optionRect(x,y,w,42,rowTop,rowBase,marked||pos==m.pos?cream:rowEdge);
    const bool bright=hot && lightFill;
    if(!songs && (m.variants[k]>1 || (hot && m.local==ARENA_LIST_GRID_INPUT))){
        variantArrow(x+23,y,-1,hot);
        variantArrow(x+w-23,y,1,hot);
    }
    if(songs && m.grouped && id<0 && id>=-7) {
        int dir=m.opened==-id?-1:1;
        float ax=x+w-25;
        dl->AddTriangleFilled(p(ax,y+dir*10),p(ax-dir*10,y-dir*6),p(ax+dir*10,y-dir*6),rowBase);
        dl->AddTriangleFilled(p(ax,y+dir*7),p(ax-dir*7,y-dir*4),p(ax+dir*7,y-dir*4),stageCountSky);
        label(x+18,y,w-118,hot?26:24,bright?deep:white,groups[-id-1],0.f,!bright);
        snprintf(note,sizeof note,"%02d",m.ordinal[k]);
        label(x+w-51,y,43,19,bright?deep:cream,note,1.f,!bright);
    }else if(songs){
        if(marked){
            dl->AddLine(p(x+17,y),p(x+23,y+6),bright?deep:cream,3*u);
            dl->AddLine(p(x+23,y+6),p(x+34,y-7),bright?deep:cream,3*u);
        }else{
            if(m.grouped && !m.ordinal[k])snprintf(note,sizeof note,"?");
            else snprintf(note,sizeof note,"%02d",m.grouped?m.ordinal[k]:pos+1);
            label(x+29,y,42,18,bright?deep:cream,note,.5f,!bright);
        }
        label(x+59,y,w-81,hot?25:23,bright?deep:white,track(id),0.f,!bright);
    }else{
        /* Keep the temple family name after visiting the night variant. */
        int title=(id==40 && pos!=m.pos && m.variants[k]>1)?5:id;
        snprintf(note,sizeof note,"%s",stage(title));
        if(pos!=m.pos && m.variants[k]>1)if(char *part=strstr(note," ("))*part=0;
        label(x+w/2,y,w-77,hot?28:25,bright?deep:white,note,.5f,!bright,hot?.06f:0.f);
    }
}
if(m.total>lines && lines>0){
    float thumb=598.f*lines/m.total;
    float at=129+(598-thumb)*m.start/(m.total-lines);
    dl->AddRectFilled(p(498,129),p(501,727),songs?IM_COL32(48,17,22,130):navy);
    if(!songs)dl->AddRectFilled(p(495.5f,at-1),p(503.5f,at+thumb+1),navy,4*u);
    dl->AddRectFilled(p(497,at),p(502,at+thumb),songs?cream:stageBlue,3*u);
}
label(1375,601,730,58,white,stage(m.stage),1.f,true,.125f);
auto streak=[&](float halfHeight,ImU32 tint){
    const ImU32 fade=tint&~IM_COL32_A_MASK;
    dl->AddRectFilledMultiColor(p(628,644-halfHeight),p(1303,644+halfHeight),fade,tint,tint,fade);
    dl->AddRectFilledMultiColor(p(1303,644-halfHeight),p(1394,644+halfHeight),tint,fade,fade,tint);
};
streak(5,IM_COL32(255,105,12,82));
streak(3,IM_COL32(255,141,36,255));
streak(1.2f,IM_COL32(255,219,146,255));
for(int j=1;j<7;j++)dl->AddRectFilled(p(1250+7*j,644-2*j),p(1355-6*j,644+2*j),IM_COL32(255,168,52,26),8*u);
glint(1303,644,46,white);
label(672,688,150,25,m.preview?honey:cream,m.preview?tr("Preescucha","Preview","Prévia"):"BGM",0.f);
label(1376,688,535,30,white,track(title?m.committedId:m.tracks[2]),1.f);
dl->AddRectFilled(screen(0,755),screen(1440,810),IM_COL32(22,12,21,249));
dl->AddLine(p(10,755),p(1430,755),IM_COL32(255,142,59,165),1.4f*u);
if(title)
    label(43,782,765,21,cream,folded?tr("Abrí una categoría para ver sus canciones","Open a category to see its tracks","Abra uma categoria para ver as faixas"):tr("Bajá hasta una pista para escucharla","Move down to preview a track","Desça até uma faixa para ouvir"),0.f);
else if(songs)
    label(43,782,650,21,cream,tr("Dejá el cursor sobre una pista para escucharla","Pause on a track to preview it","Pare em uma faixa para ouvir"),0.f);
else if(m.local==ARENA_LIST_GRID_INPUT)
    label(43,782,819,21,cream,header?
        tr("Izq./der. para volver a los escenarios","Left/right to return to stages","Esq./dir. para voltar aos cenários"):
        tr("Izq./der. para cambiar de columna o ir a BGM","Left/right to change columns or reach BGM","Esq./dir. para mudar de coluna ou ir até BGM"),0.f);
else if(header)
    label(43,782,575,22,cream,tr("Abajo para volver a los escenarios","Down to return to stages","Para baixo para voltar aos cenários"),0.f);
else{
    dl->AddTriangleFilled(p(57,775),p(66,788),p(48,788),honey);
    label(79,782,238,22,cream,tr("Subir hasta BGM","Go up to BGM","Subir até BGM"),0.f);
    int k=m.pos-m.start;
    if(k>=0 && k<lines && m.variants[k]>1){
        variantArrow(328,783,-1);variantArrow(350,783,1);
        label(377,782,315,22,cream,tr("Cambiar variante","Change variant","Trocar variante"),0.f);
    }
}
glyph(0,932,782,0,15);
label(958,782,224,23,white,title?(folded?tr("Desplegar","Expand","Expandir"):tr("Cerrar lista","Collapse","Recolher")):songs?tr("Elegir música","Select music","Escolher música"):header?tr("Abrir BGM","Open BGM","Abrir BGM"):tr("Elegir escenario","Select stage","Escolher cenário"),0.f);
glyph(0,1226,782,1,15);
label(1252,782,152,23,white,songs && m.opened?tr("Cerrar lista","Collapse","Recolher"):songs?tr("Cancelar","Cancel","Cancelar"):tr("Volver","Back","Voltar"),0.f);
