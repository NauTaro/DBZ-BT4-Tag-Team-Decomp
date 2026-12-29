#include "bt4_traje_daima.h"
/* Private validation build. Resolve by recipe folder, never by translated name
   or catalog order. Never serialize preview cells into the network roster. */
extern s32 Port_ExpansionEntry(s32 index);
enum { EXP_A21=257, EXP_WAIT=258, EXP_END=3 };
static int exp21=-1,expDaima=-1,expStart[2]={-1,-1},expPlate[2]={-1,-1};
static void ExpDiscover(int enabled){
    exp21=expDaima=-1;
    int i;for(i=0;i<2;i++)expStart[i]=expPlate[i]=-1;
    if(!enabled)return;
    int a=Port_ExpansionEntry(5),d=Port_ExpansionEntry(0),forms[5];
    if(a>=0 && Port_SkinChara(a)==102 && Port_SkinCostumes(a)>=2)exp21=a;
    if(d<0 || Port_SkinChara(d)!=EXP_END || Port_SkinForms(d,forms)!=4)return;
    for(i=0;i<4;i++)if(forms[i]<0 || forms[i]!=Port_ExpansionEntry(i+1))return;
    expDaima=d;
}
static int ExpAppend(MChrCell *grid,int count,int side){
    if(exp21<0 || count<=0 || count%7 || count>MCHR_CELL_MAX-7)return count;
    expStart[side]=count;
    for(int j=0;j<7;j++){
        memset(&grid[count+j],0,sizeof(*grid));
        grid[count+j].id=j?MCHR_EMPTY:EXP_A21;
    }
    return count+7;
}
static int ExpIs21(int side){
    CharSelSide *s=gCharSel->side[side];
    return expStart[side]>=0 && s && s->row*7+s->col==expStart[side];
}
static int ExpColors(int side,int model,int count){
    TrajeDaima_Limpiar(side);expPlate[side]=-1;
    if(ExpIs21(side))return 2;
    if(expDaima>=0 && model==EXP_END && count>0 && count<=8 &&
       !(gCharSel->side[side]->flags&CHARSEL_SIDE_CUSTOM) && sZwSel[side]<0){
        expPlate[side]=count;return count+1;
    }
    return count;
}
static int ExpPick(int side){return TrajeDaima_Elegido(side);}
static void ExpPreview(int side){TrajeDaima_Previa(side);}
