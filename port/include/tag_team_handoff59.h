#ifndef TAG_TEAM_HANDOFF59_H
#define TAG_TEAM_HANDOFF59_H
/* Two 3-bit preferences in the shared fusion rule; zero selects the mode default. */
static inline int TtHandoff_Shift(int online){return online?15:18;}
static inline int TtHandoff_Index(int rule,int online){
    int value=(rule>>TtHandoff_Shift(online))&7;
    return value>=1&&value<=6?value-1:online?1:0;
}
static inline int TtHandoff_Set(int rule,int online,int index){
    int shift=TtHandoff_Shift(online);
    return (rule&~(7<<shift))|((index+1)<<shift);
}
static inline int TtHandoff_Ticks(int duration,int index){
    static const int num[]={1,1,1,1,3,1},den[]={8,4,3,2,4,1};
    return (duration*num[index]+den[index]-1)/den[index];
}
#endif
