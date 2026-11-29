export const FILTER_TIMEOUT_MS = 90_000;
export const RANKED_FLOOR_TOP = 10;
export const STREAK_DOUBLE_WIN = 20;
const MAX_RATING = 100_000;
const RATING_K = 40;

export function rankedV2(core) {
    return core.one("SELECT value FROM online_meta WHERE key='ranked_v2'")?.value === '1';
}

export function regionGroup(continent) {
    if (continent === 'NA' || continent === 'SA') return continent;
    if (continent === 'EU' || continent === 'AF' || continent === 'AS' || continent === 'OC') return continent;
    return '';
}

export function searchPreference(points, regionOnly, region) {
    if (points !== undefined && !['similar', 'higher', 'any'].includes(points)) throw new Error('BAD_RANKED_FILTER');
    if (regionOnly !== undefined && typeof regionOnly !== 'boolean') throw new Error('BAD_RANKED_FILTER');
    return {points: points ?? 'similar', region: regionOnly ? regionGroup(region) : ''};
}

export function acceptsOpponent(own, other, now) {
    if (now - own.made >= FILTER_TIMEOUT_MS) return true;
    if (own.region && other.region && own.region !== other.region) return false;
    const gap = other.rating - own.rating;
    if (own.points === 'higher') return gap > 0;
    if (own.points === 'similar') return Math.abs(gap) <= 180;
    return true;
}

export function scoreRankedWinner(winnerRating, loserRating, winStreak, topRanked) {
    const upset = 1 / (1 + 10 ** ((winnerRating - loserRating) / 400));
    const ordinary = Math.max(topRanked ? RANKED_FLOOR_TOP : 1, Math.round(RATING_K * upset));
    const multiplier = winStreak >= STREAK_DOUBLE_WIN ? 2 : 1;
    const gain = Math.min(MAX_RATING - winnerRating, ordinary * multiplier);
    return {gain, loss: Math.min(loserRating, Math.max(1, Math.round(RATING_K * upset))),
        bonus: Math.max(0, gain - ordinary)};
}
