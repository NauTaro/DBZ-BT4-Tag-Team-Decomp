/* The PC handlers use press edges, 0x50 for beams and 0x4f for blows. */
static int clashButton(int tick,int action){
    return (tick&1) ? 0 : (action==0xfa ? 8 : 4);
}
/* IA12. Read completed actions three simulation steps late. No pad reads. */
typedef struct {
    int vanishAge,stepAge,prior,lift,rest;
    int action[4],range[4],blocked[4],frame,previous,damage,pressure,charge;
    int retaliation,confirmed,gap,retry, shield,casts,intercepts, counter,wait,covers,cover,cool,chain,check,health,other,guards,links,pokes,breaks;
} Pressure;
static Pressure adapt[2];
/* The third delayed observation is the fifth step after the windup.
   Leave the attack handler in charge of accepting or denying the counter. */
static __attribute__((noinline)) int vanishCounter(const Pressure *p,int vanish,int r,int native,int hit,int ki,int own){
    return vanish && p->vanishAge==3 && r<=42 && !p->shield &&
       !(native&~0xf0) && !hit && ki>0 && (own==11 || own==14 || own==15 ||
       own==0x38 || (own>=0xbd && own<=0xe0));
}
static __attribute__((noinline,aligned(512))) int pressureKey(Pressure *p,EliteView v,int own,int foe,int native,int freeBody){
    int n=p->frame++,i=n%4,j=(n+1)%4;
    p->action[i]=foe;p->range[i]=v.range;p->blocked[i]=v.foeGuard;
    if(n<3){p->lift=p->rest=0;p->health=v.hp;p->other=v.foeHp;return native;}
    int a=p->action[j],r=p->range[j],guard=p->blocked[j];
    if(n==3 || own!=0x1f)p->stepAge=0;
    if(own==0x1f)++p->stepAge;
    int trailing=v.hp+4500<v.foeHp;
    if(p->rest)p->rest--;
    int melee=a>=0x44&&a<=0x66;
    int dash=a==0x19||a==0xf;
    /* Track observed special windups and keep guard through projectile travel. */
    int special=a>=0x106 && a<=0x11a;
    if(p->shield)p->shield--;
    if(p->health>v.hp || native || guard || v.guard || melee || dash || special || a==0xae)p->lift=0;
    if(special){
        if(p->previous<0x106 || p->previous>0x11a)
            p->casts=eliteCap(p->casts+1,0,4);
        p->shield=eliteCap(5+r/14+p->casts,7,32);
    }
    if(trailing && a==0xae && r<200 && r>45 && p->shield<14)
        p->shield=14;
    if(p->cool)p->cool--;
    if(p->wait)p->wait--;
    if(p->counter)p->counter--;
    if(p->check)p->check--;
    if(p->chain)p->chain--;
    if(p->cover)p->cover--;
    int hit=p->health>v.hp, landed=p->other>v.foeHp;
    if(p->retaliation)p->retaliation--;
    if(p->confirmed)p->confirmed--;
    if(p->retry)p->retry--;
    if(p->gap)p->gap--;
    int vanish=a>=0x89 && a<=0x8c;
    if(n==3){p->vanishAge=0;}
    p->vanishAge=vanish?(a==p->previous?p->vanishAge+1:1):0;
    if(hit || guard || r>35){p->confirmed=0;}
    if(hit){p->retaliation=0;}
    if(!hit && !guard && landed && own>=0x44 && own<=0x66 && r<=30){
        p->confirmed=18;
    }
    if(melee && (own==0x38 || v.guard))p->retaliation=13;
    if(p->health>v.hp){
        p->pressure=eliteCap(p->pressure+3,0,18);
        p->cover=p->chain=0;
        if(melee && !p->wait && r<20)p->counter=6;
    }
    if(a!=p->previous && melee)p->pressure=eliteCap(p->pressure+1,0,18);
    if(n%45==0 && p->pressure)p->pressure--;
    if(a==0x37 && p->previous!=a)p->charge=eliteCap(p->charge+1,0,5);
    if(p->other>v.foeHp && own==0x44)p->chain=8;
    p->health=v.hp;p->other=v.foeHp;p->previous=a;
    if(v.hp<=0||v.foeHp<=0)return native;
    /* Guard against a telegraphed rush before contact. Preserve native
       face attacks, supers and transformations. Avoid queued defense once
       the attacker enters the scripted sequence (0x12d and later). */
    if(a>=0x11b && a<=0x129 && r<460 && v.ki>0 &&
       (own==11 || own==14 || own==15 || own==0x37 || own==0x38) &&
       !(native&~0x2f3)){
        return 1;
    }
    if (vanishCounter(p,vanish,r,native,hit,v.ki,own)){
        p->wait=30;return 0x18;
    }
    /* Try Up + Rush on the next beat of a repeated string. No hit timer reads. */
    if(p->counter==1 && r<=18 && melee && own>=0xbd && own<=0xca && !(native&~0xf0)){
        p->wait=17;return 0x18;
    }
    /* A long approach leaves enough time to brake before the beam. */
    if(a==0x106 && own==15 && v.ki>0 && !(native&~0x12) &&
       r>=350 && r<450)return 1;
    /* Interrupt forward boost at close range, keep lateral escape. */
    if(a==0x106 && own==11 && r<110 && v.ki>0 && native==18)return 1;
    /* Maintain cover during movement against a delayed special. */
    if(((a==0x10f && own==15 && r<250 && !(native&32)) || (a==0x106 && own==11 && (native&2) && r>=250 && r<520)) && v.ki>0 && !(native&~0xf2) &&
       (own==11 || own==14 || own==15 || own==26 || own==55 || own==56 || own==58)){
        return 1;
    }
    if(p->shield && v.ki>0 && (own==11 || own==0x37 || own==0x38)
       && (native==0 || native==0x200) && r<600){
        p->intercepts++;
        return 1;
    }
    /* Time Up+Rush against a vanishing or dash attack, then allow recovery. */
    if(!p->shield && !hit && !guard && !p->cover && !p->wait && !native &&
       !(own==11 && !v.guard && p->retaliation && !p->gap && !melee) &&
       (own==11||own==14) && (a==0x55||a==0x56)
       && r<=23){
        p->wait=34;return 0x18;
    }
    /* Spend ki to finish a weakened opponent only after a clean opening. */
    if(v.foeHp<=10000 && !p->shield && !hit && !guard && !p->cover &&
       !melee && !p->retry && !v.guard && !special && !dash && a!=0x37 &&
       (own==11||own==0x37||own==14||own==15) && !(native&~0x2f2) &&
       r>=32 && r<=480 && v.ki>=60000){
        p->retry=90;
        return 0x204;
    }
    /* Storm forward dash to two Up+Rush edges six steps apart.
       Only on an extended step. Yield immediately to a native command. */
    if(own==0x1f && (p->stepAge==9 || p->stepAge==15) &&
       !native && !hit && !guard && !p->shield && !p->cover && !v.guard &&
       !melee && !special && !dash && r<=18 && (trailing || (v.foeHp>10000 && v.foeHp<=30000 && v.hp-v.foeHp<=20000)) &&
       a>=0xbd && a<=0xca)return 24;
    /* Let Gamma suggest a late continuation when the step has no command. */
    if(trailing && own==0x1f && p->stepAge==7 && !hit &&
       !guard && !p->shield && !p->cover && !v.guard && !native && !melee &&
       r<29 && (p->prior==8 || p->prior==4))return p->prior;
    /* Ranked lift to blast. Yield to native commands and incoming threats. */
    int safe=trailing && !native && !hit && !guard && !p->shield && !p->cover &&
       !v.guard && !melee && !special && !dash && r>=90 && r<=160 &&
       v.ki>=18000 && (own==11 || own==14 || own==15 || own==16 || own==18 || own==20);
    if(!safe)p->lift=0;
    if(safe){
        if(!p->rest && own==11 && a==0x37 && !p->check && freeBody){
            p->lift=10;p->rest=100;
        }
        if(p->lift){
            if(--p->lift)return 0x810;
            p->check=12;return 4;
        }
    }
    /* Counter only after leaving guard and seeing the end of a melee string.
       Interruptible follow-ups request ordinary pad buttons. The fighter's
       attack handler alone decides if and when a cancel is accepted. */
    if(!p->shield && !hit && !guard && !p->cover && !native && !p->gap){
        if(!v.guard && p->retaliation && !melee && own==11 && r<=23){
            p->gap=4;
            p->retaliation=0;
            return r<=16 ? 8 : 10;
        }
        if(p->confirmed && own==0x44 && r<=22 && v.anim==0x3b){
            p->gap=2;
            return 2; /* final rush hit to forward step */
        }
        if(p->confirmed && own==0x1f && r<32){
            p->gap=4;
            return 4; /* step to finisher */
        }
    }
    /* Spend stored ki only at medium range, outside the guard window.
       Failed attempts also pay the cooldown to prevent repeated commands. */
    if(!p->shield && !hit && !guard && !p->cover && !melee && !p->retry &&
       (own==11 || own==0x37) && (native==0||native==0x200) && r>=60 && r<=520 &&
       v.ki>=60000 && (a==11||a==15||a==0x37||a==0x1a||a==0x33||a==0xae)){
        p->retry=100;
        return 0x204;
    }
    if(!freeBody)return native;
    /* Respect supers, transformations and the engine's own combo buttons. */
    if(native&~0xf3)return native;
    if(own==0x44 && p->chain && !guard && r<=19 && !(native&15) && !p->check){
        p->check=4;p->links++;return native|8;
    }
    if(own==0x38 && melee && r<=21 && v.ki>0 && !(native&15) && p->covers<10){
        p->covers++;return 1;
    }
    if(own!=0x38)p->covers=0;
    if(own!=11&&own!=0xf)return native;
    if(native&13)return native;
    if((native&2)&&!(melee&&r<=16))return native;
    if(!p->cool && v.ki>0 && r<=(melee?19:28) && (melee||(dash&&p->pressure>=4))){
        p->cover=5+p->pressure/5;p->cool=p->cover+5;p->guards++;
    }
    if(p->cover&&r<30&&v.ki>0)return 1;
    if(!p->check && !guard && r<=16 && !melee && own==11){
        p->check=5;p->breaks++;return 8;
    }
    if(!p->check && own==11 && a==0x37 && r>25 && r<280 && v.ki>=18000){
        p->check=19-2*p->charge;p->pokes++;return 4;
    }
    return native;
}
