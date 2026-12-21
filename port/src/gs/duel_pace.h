#ifndef BT4_DUEL_PACE_H
#define BT4_DUEL_PACE_H
#include <stdint.h>

/* Presentation only. One decision per live DMA list on the game thread.
   Never change input, the simulation grid, prediction limits or network timeouts. */
typedef struct {
    uint64_t last, debt, period, waits;
    unsigned live, reduced, skipped, heavy, recent, severe;
    int64_t excess[4];
    unsigned head;
    int valid;
} DuelPace;
enum { DUEL_FULL, DUEL_NATIVE, DUEL_SKIP };

static int DuelPace_Step(DuelPace *d, int active, int replay, uint64_t now, unsigned live,
                         uint64_t blank, uint64_t network, uint64_t late) {
    if (!active || !blank) {
        *d = (DuelPace){0};
        return DUEL_FULL;
    }
    /* The game may re-run several old frames before the next live one. Account
       for their cost once, with no extra credit for replayed vertical blanks. */
    d->waits += network;
    if (replay) return DUEL_FULL;
    const unsigned count = live - d->live;
    if (!d->valid || now < d->last || blank != d->period || count > 2 ||
        now-d->last > 1000000000ull) {
        *d = (DuelPace){.last=now,.period=blank,.live=live,.valid=1};
        return DUEL_FULL;
    }
    if (!count) return d->reduced ? DUEL_NATIVE : DUEL_FULL;
    const uint64_t elapsed = now-d->last, budget = count*blank;
    const uint64_t local = elapsed > d->waits ? elapsed-d->waits : 0;
    const uint64_t waited = d->waits;
    d->last=now; d->live=live; d->waits=0;
    /* Leeway for timer precision and the existing 1 ms/blank clock balancer.
       A late graphics submission is charged even when the vblank grid reset
       after 100 ms. Peer waits alone cannot put the fast side into recovery. */
    const uint64_t slack = count * 1250000ull;
    /* A wait for the vblank fills the rest of a recovered interval. It will
       not subsequently be shorter to repay old debt. Once back on the grid,
       retire it now. Do not accumulate timer jitter or the 1ms peer balancer
       unless the next vblank is really overdue. */
    const int over = local > budget + slack;
    if (over) {
        uint64_t extra = local-budget;
        d->debt = (late && !waited ? d->debt : 0) + extra;
        if (d->debt > 4*budget) d->debt=4*budget;
    } else if (local + slack >= budget && !late) {
        d->debt=0;
    } else {
        const uint64_t paid = (local<budget ? budget-local : 0) + 250000ull;
        d->debt = d->debt > paid ? d->debt-paid : 0;
    }
    if (!waited && local>budget && late>blank && late>d->debt)
        d->debt=late<4*budget ? late : 4*budget;
    const int pressure = over || (!waited && local>budget && late>blank);
    /* An expensive submission followed by an early one is ordinary jitter.
       Require multiple expensive draws AND net excess before compromising
       presentation. An omitted picture is not a new GPU cost sample. */
    if (d->recent) --d->recent;
    if (d->reduced) --d->reduced;
    if (!d->skipped) {
        d->excess[d->head++ & 3u] = (int64_t)local - (int64_t)budget;
    }
    int64_t sum = 0;
    unsigned misses = 0;
    for (int i=0;i<4;i++) {
        sum += d->excess[i];
        misses += d->excess[i] > (int64_t)slack;
    }
    const int sustained = (misses >= 2 && sum >= (int64_t)(budget/3) &&
                           sum - d->excess[(d->head-1u) & 3u] > (int64_t)slack) ||
                          (late > blank && sum > 0 && d->excess[(d->head-2u) & 3u] > 0 && d->excess[(d->head-3u) & 3u] > 0);
    const int stressed = pressure && !waited && !d->skipped && sustained;
    if (stressed && d->debt >= budget/6) {
        d->reduced = d->recent ? 8u : 3u;
        d->recent = 10;
    }
    /* A second picture can be omitted only after repeated local overruns
       and a cheap pictureless step. Never extend a run for network waits,
       CPU saturation, or a single hitch. All live inputs are still processed. */
    if (!d->skipped) {
        d->severe = !waited && local >= 5*budget/2;
        if (!waited && local > 7*budget/4) {
            if (d->heavy<5) ++d->heavy;
        } else d->heavy=0;
    }
    /* Very slow rendering can require a third or fourth catch-up
       step. Require three expensive draws, a cheap previous step, a
       remaining deficit and a severe last draw. Stop on recovery. */
    const int extra = d->severe && ((d->skipped==2 && d->debt>=budget/4) || (d->skipped==3 && d->debt>0));
    const int recover = (d->skipped==1 || extra) && d->heavy>=(d->severe ? 3u : 5u) && !waited &&
                        local<budget/2 && (extra || d->debt>=budget/2);
    if ((stressed && d->debt >= budget/2) || recover) {
        ++d->skipped;
        return DUEL_SKIP;
    }
    d->skipped=0;
    return d->reduced ? DUEL_NATIVE : DUEL_FULL;
}
#endif
