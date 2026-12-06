#ifndef TAG_TEAM_FUSION_POLICY32_H
#define TAG_TEAM_FUSION_POLICY32_H
#include <stdint.h>
#define F32_HP_LIMIT 9999999
#define F32_Q 1048576LL
/* Wishlist14Nov: initial sum, nontransferable bonus, irreversible actual damage.
 * No game objects, controller decisions or native resource writes here. */
typedef struct F32Hp {
    int hp[2],maximum[2],base,bonus,initial,initialMaximum,currentMaximum,knockedOut;
    int64_t buffer,damage;
} F32Hp;
static int64_t F32_Min(int64_t a,int64_t b){return a<b?a:b;}
static int F32_Multiplier(int a,int b){if(a<1||a>100||b<1||b>100)return 0;return (a+b+1)/2;}
static int F32_MaximumFor(int native,int multiplier){
 if(native<=0||multiplier<1||multiplier>100)return 0;
 return (int)F32_Min((int64_t)native*multiplier,F32_HP_LIMIT);
}
static int F32_Rate(int deficit){return deficit<=0?0:15+5*(deficit>4?4:deficit);}
static int F32_Rescale(int health,int oldMax,int newMax){
 if(health<=0||oldMax<=0||newMax<=0)return 0;
 return (int)F32_Min(((int64_t)health*newMax+oldMax/2)/oldMax,newMax);
}
static int F32_Begin(F32Hp*s,int a,int ma,int b,int mb,int mf,int rate,int absolute,int fraction){
    int64_t missing,bonus;
    if(!s||a<=0||b<=0||ma<a||mb<b||ma>F32_HP_LIMIT||mb>F32_HP_LIMIT||mf<=0||mf>F32_HP_LIMIT||rate<0||rate>40||absolute<0||absolute>10000||fraction<0||fraction>50)return 0;
    s->hp[0]=a;s->hp[1]=b;s->maximum[0]=ma;s->maximum[1]=mb;
    s->base=(int)F32_Min((int64_t)a+b,mf);missing=(int64_t)ma-a+mb-b;
    bonus=F32_Min(missing*rate/100,absolute);bonus=F32_Min(bonus,(int64_t)mf*fraction/100);bonus=F32_Min(bonus,mf-s->base);
    s->bonus=(int)bonus;s->initial=s->base+s->bonus;s->initialMaximum=s->currentMaximum=mf;
    s->buffer=bonus*F32_Q;s->damage=0;s->knockedOut=0;return s->initial;
}
/* The MAX preset reserves the native +30,000 Potara range. */
#define F32_MAX_PRESET (F32_HP_LIMIT - 30000 + 1)
static int F32_AssignedMaximum(int native, double multiplier, int maxPreset) {
    if (native <= 0 || multiplier <= 0) return 0;
    double hp = native * multiplier;
    int limit = maxPreset ? F32_MAX_PRESET : F32_HP_LIMIT;
    return hp >= limit ? limit : hp < 1 ? 1 : (int)(hp + 0.5);
}
/* The software-float simulation uses bounded Newton steps for sqrt. */
static double F32_Recovery(double multiplier) {
    if (multiplier <= 1) return 1;
    double root = multiplier;
    for (int step = 0; step < 12; ++step) root = 0.5 * (root + multiplier / root);
    return 1 / root;
}
static int F32_BeginDynamic(F32Hp *s, int a, int ma, int b, int mb,
                            int maximum,double multiplier) {
    if (ma <= 0 || mb <= 0 || maximum <= 0 || multiplier <= 0) return 0;
    double pa = (double)F32_Min(a < 0 ? 0 : a, ma) / ma;
    double pb = (double)F32_Min(b < 0 ? 0 : b, mb) / mb;
    double average = (pa + pb) * 0.5;
    int baseline = (int)(maximum * average + 0.5);
    int initial = (int)(maximum * (average + F32_Recovery(multiplier) * (1 - average)) + 0.5);
    *s = (F32Hp){0};
    s->hp[0] = a; s->hp[1] = b;
    s->maximum[0] = ma; s->maximum[1] = mb;
    s->base = baseline > 0 ? baseline : 1;
    s->initial = (int)F32_Min(initial, maximum);
    s->initialMaximum = s->currentMaximum = maximum;
    s->knockedOut = a <= 0 || b <= 0;
    return s->knockedOut ? 0 : s->initial > 0 ? s->initial : 1;
}
static int F32_Maximum(F32Hp*s,int maximum){if(!s||maximum<=0||maximum>F32_HP_LIMIT)return 0;s->currentMaximum=maximum;return 1;}
static int F32_Event(F32Hp*s,int before,int after){
    int64_t d,scale,used,cap;
    if(!s||s->base<=0||s->currentMaximum<=0||before<0||after<0||before>s->currentMaximum||after>s->currentMaximum)return 0;
    if(after==0)s->knockedOut=1;
    if(after>=before)return 1; /* All actual healing stays on the fused body. */
    scale=(int64_t)(before-after)*s->initialMaximum;
    d=scale/s->currentMaximum*F32_Q+(scale%s->currentMaximum)*F32_Q/s->currentMaximum;
    used=F32_Min(d,s->buffer);s->buffer-=used;cap=(int64_t)s->base*F32_Q;
    s->damage=F32_Min(cap,s->damage+d-used);return 1;
}
static int F32_Split(const F32Hp*s,int safety,int *a,int*b){
    int i,out[2];int64_t den,remain;
    if(!s||!a||!b||s->base<=0)return 0;
    if(s->knockedOut){*a=*b=0;return 1;}
    den=(int64_t)s->base*F32_Q;remain=den-s->damage;if(remain<0)remain=0;
    for(i=0;i<2;i++){
        int bit;int64_t q=0,r=0;
        /* Exact integer multiply/divide without128-bit or floating point. */
        for(bit=30;bit>=0;bit--){q*=2;r*=2;if((unsigned)s->hp[i]&(1u<<bit))r+=remain;q+=r/den;r%=den;}
        q+=r>=(den+1)/2;if(safety&&q<1)q=1;if(q>s->maximum[i])q=s->maximum[i];out[i]=(int)q;
    }
    *a=out[0];*b=out[1];return 1;
}
/* Timer primitive. The caller applies optional native state/range gating.
 * It pauses by not ticking; the reset branch remains for legacy consumers. */
static int F32_Prepare(int *progress,int elapsed,int allowed,int duration){
    if(!progress||elapsed<0||duration<=0)return 0;
    if(!allowed){*progress=0;return 0;}
    if(elapsed>=duration-*progress)*progress=duration;else *progress+=elapsed;
    return *progress>=duration;
}
#endif
