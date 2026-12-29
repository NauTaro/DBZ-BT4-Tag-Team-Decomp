/* QA05h #16. Input history lives in the fighter's existing timer, so it
   follows the simulation snapshot. No global state or extra fighter bytes. */
#ifndef BT4_FINISH_H
#define BT4_FINISH_H
enum { FINISH_READY = -40, FINISH_SPENT = -41, FINISH_PRESS = -33 };
static inline int Bt4FinishHit(int timer, int action, int reaction) {
    (void)action;
    if (reaction == 12 || reaction == 13 || reaction == 35 || reaction == 36 || reaction == 39)
        return FINISH_READY;
    return timer < -30 ? -1 : timer;
}
static inline int Bt4FinishTick(int timer, int current, int pressed, float progress, int ki) {
    int stagger = current == 0xCB || current == 0xCC || current==0xC7 || current==0xC8;
    if (timer == FINISH_READY) {
        if (!stagger) return pressed ? 1 : -30;
        return pressed && ki && progress >= 0.85f ? FINISH_PRESS : FINISH_READY;
    }
    if (timer==FINISH_PRESS && ki) {
        if (stagger) return FINISH_PRESS;
        return current>=0xbd && current<=0xe0 ? -1 : 2;
    }
    return -30;
}
#endif
