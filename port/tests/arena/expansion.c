#define main original_selector_test
#define EXPANSION_TEST 1
#include "selector.c"

#undef main
int Port_ExpansionEntry(int i){return i==5?1:i==0?0:i+1;}
int Port_SkinForms(int skin,int *out){for(int i=0;i<4;i++)out[i]=i+2;return 4;}
int main(void){
    gCharSel=&sel;
    ExpDiscover(0);assert(exp21<0&&expDaima<0);
    ExpDiscover(1);assert(exp21==1&&expDaima==0);
    for(int side=0;side<2;side++){
        sel.cells[side]=sel.grid[side];sel.side[side]=&sel.sideData[side];
        CharSelSide *s=sel.side[side];
        sel.grid[side][0].id=3;
        sel.grid[side][6].id=MCHR_EMPTY;
        assert(ExpAppend(sel.grid[side],161,side)==161);
        assert(ExpAppend(sel.grid[side],7,side)==14);
        sel.masterCount[side]=14;
        assert(sel.grid[side][0].id==3&&sel.grid[side][7].id==EXP_A21);
        for(int i=8;i<14;i++)assert(sel.grid[side][i].id==MCHR_EMPTY);
        s->row=1;s->col=0;s->chara=102;s->state=CHARSEL_ST_COLOR;
        sel.colorCount[side]=ExpColors(side,102,4);
        assert(sel.colorCount[side]==2);
        for(int i=0;i<2;i++){
            s->colorPlate=i;ExpPreview(side);
            assert(gPortSelSkin[side]==PORT_SKIN_CODE(1,i));
            ArenaSideFrame frame={0};
            assert(Arena_ReadSide(side,&frame)&&frame.skin==1&&frame.v[2]==102&&frame.v[8]==i);
            assert(frame.v[4]==7&&frame.v[18+7]==1025);
            for(int j=8;j<14;j++)assert(frame.v[18+j]==EXP_WAIT);
        }
        s->row=0;s->chara=3;
        sel.colorCount[side]=ExpColors(side,3,6);
        assert(sel.colorCount[side]==7);
        for(int i=0;i<7;i++){
            s->colorPlate=i;ExpPreview(side);
            assert(gPortSelSkin[side]==(i==6?PORT_SKIN_CODE(0,0):0));
        }
        ArenaSideFrame frame={0};
        assert(Arena_ReadSide(side,&frame)&&frame.skin==0&&frame.v[2]==3&&frame.v[8]==0&&frame.v[9]==1);
        assert(ExpColors(side,4,6)==6&&ExpPick(side)<0);
    }
    puts("PASS both sides, A21 slot + 2 costumes, 6 placeholders, Goku End variant, capacity, base roster");
}
