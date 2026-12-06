#ifndef BATTLE_BTL_NATIVE_LIVES_H
#define BATTLE_BTL_NATIVE_LIVES_H

/* Metadata on the native queued hit. Removed before applying native damage flags. */
#define BTL_DMG_KEEP_NATIVE_SCALE (1u << 28)

typedef struct BtlNativeLives {
    int count;
    int current_health;
} BtlNativeLives;

static inline BtlNativeLives BtlNativeLives_FromHealth(int health, int native_maximum) {
    BtlNativeLives result = {0, 0};
    if (health > 0 && native_maximum > 0) {
        result.count = 1 + (health - 1) / native_maximum;
        result.current_health = 1 + (health - 1) % native_maximum;
    }
    return result;
}

/* The remaining damage is clamped at zero so healing cannot relock a move. */
static inline int BtlNativeLives_Spendable(int health, int native_maximum, int damage_needed) {
    return damage_needed == 0 &&
        BtlNativeLives_FromHealth(health, native_maximum).current_health > 1;
}

static inline int BtlNativeLives_DamageNeeded(int remaining, int combat_loss) {
    if (combat_loss <= 0) return remaining;
    return combat_loss >= remaining ? 0 : remaining - combat_loss;
}

#endif
