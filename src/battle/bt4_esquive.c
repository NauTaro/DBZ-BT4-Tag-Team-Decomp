#include "common.h"
#include "battle/btl_input.h"
#include "battle/btl_replay.h"
#include "sys/pad.h"
#include "battle/bt4_esquive.h"

/* Ver "LEEME NAUTARO.txt". Por que hacia falta: el mando se lee antes de decidir quien queda congelado y se usa
 * despues, asi que en el primer tick libre el luchador usaba la lectura vieja; y lo apretado y soltado durante la
 * cinematica no se leia nunca. */

/* la busca COMPROBAR BUILD.bat dentro del .exe */
__attribute__((used)) const char Bt4Esquive_Marca[] = "bt4-esquive-timing0-v2";

#define CORTE 10 /* ticks congelados: menos es la pausa de un golpe y no una cinematica, y ahi no cambia nada */
#define REPOSO (-30)
/* Medido en el juego: un Kamehameha de cerca pega 8 ticks DESPUES de que el defensor se descongela, y en esos ticks la
 * animacion se sigue viendo. Por eso, al terminar la cinematica, unk106C pasa a contar hacia atras asi:
 *   -130 a -101   espera: si se aprieta circulo, se arma
 *   -230 a -201   armado: el proximo poder se esquiva
 * Va dentro de unk106C para que savestates, rollback y repeticiones lo lleven solos. */
#define ESPERA (-100)
#define ARMADO (-200)
#define PLAZO 30 /* medio segundo: alcanza a corta y media distancia */
#define EN_ESPERA(t) ((t) < ESPERA && (t) >= ESPERA - PLAZO)
#define EN_ARMADO(t) ((t) < ARMADO && (t) >= ARMADO - PLAZO)

#define U32(o) (*(u32 *)((u8 *)chr + (o)))
#define S32(o) (*(s32 *)((u8 *)chr + (o)))
#define CHR_ANIM 0x948
#define CHR_VENTANA 0x106C /* unk106C */

extern s32 TagFusion_Absent(s32 actor);
extern s32 BattleReplay_IsActive(void);
extern BtlReplayTracks *BattleReplay_GetData(void);
extern s32 Training_ControlledActor(void);
extern s32 TagBattle_Network(void);
extern u8 *TagBattle_NetPad(s32 actor);
extern Pad *BtlChar_GetPad(BtlInputChr *chr);
extern void BtlInput_Sample(BtlInputChr *chr);
extern s32 BtlMember_HasKi(BtlInputChr *chr, s32 n);
extern s32 BtlChar_TestFlag(BtlInputChr *chr, s32 flag);
extern s32 BtlAnim_GetId(BtlInputChr *chr);
extern u32 BtlAnim_GetFlags(s32 anim);

/* ---- Defensor aturdido por el final de un combo -------------------------------------------------------------
 * unk106C (chr+0x106C) en este estado: -40 = aturdido, todavia sin esquive; -46 a -41 = esquive armado.
 * Bt4Esquive_Descongelado lo arma, y estas tres funciones hacen que nazca, dure y valga. Sin ellas solo se
 * esquiva de pie. */

/* La accion (chr+0x948, BtlAct_GetCurrent) es una de las de quedar aturdido. */
s32 Bt4Esquive_EsAturdido(u32 accion) {
    return accion == 0xC7 || accion == 0xC8 || accion == 0xCB || accion == 0xCC || accion == 0xCD;
}

/* BtlHit_ApplyHit, reglas online: 1 si este golpe deja al defensor en unk106C = -40. */
s32 Bt4Esquive_GolpeAturde(s32 accionAtacante, s32 reaccion) {
    if (accionAtacante != 0x5F && accionAtacante != 0x60) return 0;
    return reaccion == 11 || reaccion == 12 || reaccion == 13 || reaccion == 35 || reaccion == 36 || reaccion == 39;
}

/* BtlMove_UpdateDefenseTimers, con unk106C <= -31: 1 si el valor nuevo es *nuevo y no hay que hacer nada mas. */
s32 Bt4Esquive_CuentaAturdido(s32 accion, s32 t, s32 *nuevo) {
    const s32 es = Bt4Esquive_EsAturdido(accion);

    if (EN_ESPERA(t) || EN_ARMADO(t)) {
        *nuevo = t + 1;
        if (*nuevo == ESPERA || *nuevo == ARMADO) *nuevo = es ? -40 : REPOSO; /* se termino el plazo */
        return 1;
    }
    if (t >= -46 && t <= -41) {
        if (accion >= 0xBD && accion <= 0xE0 && !es) *nuevo = -1;
        else if (t + 1 < -40 || es) *nuevo = t + 1;
        else *nuevo = -1;
        return 1;
    }
    if (accion == 0xCD && t == -40) {
        *nuevo = -40;
        return 1;
    }
    return 0;
}

/* BtlColl_TryDodge: 1 si el esquive vale para este golpe (esPoder = slots 2 a 4). Llamarla solo si el golpe todavia
 * no toco a nadie (EftHit_GetHitCount == 0). */
s32 Bt4Esquive_ValeAturdido(void *p, s32 esPoder, u32 animFlags) {
    u8 *chr = p;
    const s32 t = S32(CHR_VENTANA);

    if (EN_ARMADO(t) && (esPoder || (animFlags & 0xB1))) {
        S32(CHR_VENTANA) = 1; /* se gasta, y queda como una ventana abierta comun */
        return esPoder;       /* si no es un poder decide la regla de siempre: unk106C > 0 */
    }
    return esPoder && S32(0x970) == 0 && t >= -46 && t <= -41 &&
           ((animFlags & 0xB1) || Bt4Esquive_EsAturdido(U32(CHR_ANIM)));
}

/* Los botones que tomaria el registro en este momento (las mismas fuentes que BtlInput_BuildRecord). */
static u32 BotonesAhora(BtlInputChr *chr) {
    if (Training_ControlledActor() == 1 && chr->player == 1) {
        return BtlInput_RemapButtons(gPad[0].held, chr->input.mask);
    }
    if (chr->injectOn) return chr->injectButtons;
    if (TagBattle_Network()) return *(u32 *)TagBattle_NetPad(chr->player);
    return BtlInput_RemapButtons(BtlChar_GetPad(chr)->held, chr->input.mask);
}

/* Un tick congelado: cuenta la pausa y anota si se apreto el circulo. A la CPU no se le anota. */
void Bt4Esquive_Congelado(void *p) {
    BtlInputChr *chr = p;
    u32 e = chr->input.rec.unk5;

    if (e & (BT4_ESQ_FRESCO | BT4_ESQ_RELEE)) e = 0;
    if ((e & 15) < 15) e++;
    if ((u32)chr->player < 8 && !chr->injectOn && !BattleReplay_IsActive()) {
        if (!(BotonesAhora(chr) & BTLB_GUARD)) {
            e |= BT4_ESQ_SUELTO;
        } else if (e & BT4_ESQ_SUELTO) {
            e |= BT4_ESQ_TOQUE;
        }
    }
    chr->input.rec.unk5 = e;
}

static void Descongelar(void *p) {
    BtlInputChr *chr = p;
    const u32 e = chr->input.rec.unk5;
    const s32 t = S32(CHR_VENTANA);
    const u32 anim = U32(CHR_ANIM);
    s32 larga, aturdido, relee = 0, toque = 0;

    chr->input.rec.unk5 = 0;
    if (!(e & 15) || (e & (BT4_ESQ_FRESCO | BT4_ESQ_RELEE))) return; /* no venia de una pausa */
    if ((u32)chr->player >= 8 || TagFusion_Absent(chr->player)) return;
    larga = (e & 15) >= CORTE;
    /* el estado "aturdido" de las reglas online (tu unk106C de -46 a -40 o -33) se esquiva como ya lo tenias */
    aturdido = ((t >= -46 && t <= -40) || t == -33) && Bt4Esquive_EsAturdido(anim);
    if (!larga && !aturdido) return;
    if (BattleReplay_IsActive()) {
        const BtlReplayTrack *trk;
        if (chr->player >= 2) return;
        trk = &BattleReplay_GetData()->track[chr->player];
        relee = trk->pos < trk->count && (u32)trk->pos < BTL_REPLAY_FRAMES &&
                (trk->buttons[trk->pos] & BT4_ESQ_REPETICION) != 0;
    } else {
        const u32 viejo = chr->input.rec.buttons;
        u32 nuevo = BotonesAhora(chr) & ~viejo;
        toque = larga && (e & BT4_ESQ_TOQUE) != 0;
        if (chr->injectOn && !aturdido) nuevo = 0;
        relee = toque || (nuevo & BTLB_GUARD) || (nuevo && !(viejo & BTLB_GUARD));
    }
    if (relee) {
        chr->input.rec.unk5 = BT4_ESQ_RELEE | (toque ? BT4_ESQ_TOQUE : 0);
        BtlInput_Sample(chr);
        if (chr->input.rec.buttons & BTLB_GUARD) { /* se apreto en la cinematica: cuenta como pulsacion nueva */
            chr->input.held &= ~BTLB_GUARD;
            chr->input.cmdHeld &= ~(BTLC_GUARD_H | BTLC_GUARD_H2);
        }
    }
    if (chr->input.rec.buttons & BTLB_GUARD) {
        /* y no paga la espera de 30 ticks de haber defendido justo antes del poder */
        if (larga && !(chr->input.cmdHeld & BTLC_GUARD_H) && t > REPOSO) S32(CHR_VENTANA) = REPOSO;
        if (aturdido && BtlMember_HasKi(chr, 1)) {
            S32(CHR_VENTANA) = (relee || larga ? -44 : -43) - (BtlChar_TestFlag(chr, 0x138) ? 2 : 0);
        }
    }
    chr->input.rec.unk5 = larga ? BT4_ESQ_FRESCO : 0;
}

/* Un tick libre, antes de que BtlChar_BeginFrame use el registro. */
void Bt4Esquive_Descongelado(void *p) {
    BtlInputChr *chr = p;
    const u32 e = chr->input.rec.unk5;

    Descongelar(chr);
    if ((u32)chr->player >= 8 || chr->injectOn || TagFusion_Absent(chr->player)) return; /* la CPU no lo usa */
    if (!(e & (BT4_ESQ_FRESCO | BT4_ESQ_RELEE)) && (e & 15) >= CORTE) S32(CHR_VENTANA) = ESPERA - PLAZO;
    if (EN_ESPERA(S32(CHR_VENTANA)) && (chr->input.rec.buttons & BTLB_GUARD) &&
        /* apretado ahora; o mantenido desde antes, si no estaba en condiciones de defenderse */
        (!(chr->input.held & BTLB_GUARD) || !(BtlAnim_GetFlags(BtlAnim_GetId(chr)) & 0xB1))) {
        S32(CHR_VENTANA) += ARMADO - ESPERA;
    }
}

/* Justo despues de una cinematica la ventana cubre el tick libre y los dos siguientes (3; con la bandera 0x138, 4). */
s32 Bt4Esquive_Ventana(void *p, s32 ventana) {
    return ((BtlInputChr *)p)->input.rec.unk5 & BT4_ESQ_FRESCO ? ventana + 2 : ventana;
}
