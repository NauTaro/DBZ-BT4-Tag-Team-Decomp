#include "common.h"
#include "sys/pad.h"
#include "bt4_traje_daima.h"

/* Reconstruido a partir del ejecutable 0.1.40.0-R5.5 anterior (DsIndex, DsPreview, dsSkin, dsShown, dsFocus y dsPos),
 * que tenia esto y la build QA12 no. Si conservas tu codigo original, es mejor volver a poner ese. */

/* la busca COMPROBAR BUILD.bat dentro del .exe */
__attribute__((used)) const char TrajeDaima_Marca[] = "bt4-traje-daima-v1";

#define M(a) (*(volatile s32 *)(unsigned long long)(u32)(a))
#define FORMAS 5
#define CUADROS 7
#define VACIO 0xA4

#ifndef TRAJE_DAIMA_VARS
s32 dsSkin[FORMAS], dsShown[2], dsFocus[2], dsPos[2];
#else
extern s32 dsSkin[FORMAS], dsShown[2], dsFocus[2], dsPos[2];
#endif
/* que imagen de gCharSel usa cada cuadro */
static const u8 sCuadro[CUADROS] = {8, 11, 12, 13, 14, 15, 16};

static u32 Fila(s32 lado) { return M((u32)gCharSel + 0x4F8 + lado * 4); }

s32 TrajeDaima_Mostrado(s32 lado) { return dsShown[lado]; }

void TrajeDaima_Limpiar(s32 lado) { dsShown[lado] = dsFocus[lado] = dsPos[lado] = 0; }

void TrajeDaima_Iniciar(void) {
    dsSkin[0] = expDaima;
    Port_SkinForms(expDaima, &dsSkin[1]);
    TrajeDaima_Limpiar(0);
    TrajeDaima_Limpiar(1);
}

s32 TrajeDaima_Es(s32 skin) {
    s32 i;
    if (expDaima < 0 || skin < 0) return 0;
    for (i = 0; i < FORMAS; i++) if (dsSkin[i] == skin) return 1;
    return 0;
}

s32 TrajeDaima_Elegido(s32 lado) {
    const u32 f = Fila(lado);
    if (expStart[lado] >= 0 && f && M(f) + M(f + 4) * 7 == expStart[lado]) return exp21;
    if (expDaima < 0 || expPlate[lado] < 0) return -1;
    if (M(f + 0x6C) != 3 && !dsShown[lado]) return -1;
    if (M(f + 0x18) != expPlate[lado] || sZwSel[lado] >= 0 || (M(f + 0x68) & 0x80)) return -1;
    return dsSkin[dsPos[lado]];
}

static u32 Imagen(s32 chara) {
    const u32 b = M((u32)gCharSel + 0x24);
    return M(b + (M(b + 4 + chara * 4) & ~3) + 0x10);
}

/* Guarda lo que habia en el cuadro i y pone otro personaje. */
static void Cuadro(s32 lado, s32 i, s32 chara, u32 img) {
    const u32 f = Fila(lado), c = (u32)gCharSel + lado * 0x64;
    M(f + 0x4C + i * 4) = M(f + 0x30 + i * 4);
    M(f + 0x30 + i * 4) = chara;
    M(c + 0x27C + i * 4) = M(c + 0x234 + sCuadro[i] * 4);
    M(c + 0x234 + sCuadro[i] * 4) = img;
}

void TrajeDaima_Previa(s32 lado) {
    const u32 f = Fila(lado);
    s32 i, skin = TrajeDaima_Elegido(lado);

    if (TrajeDaima_Es(skin)) {
        if (!dsShown[lado]) {
            dsShown[lado] = 1;
            for (i = 0; i < CUADROS; i++) {
                const s32 chara = i < FORMAS ? Port_SkinChara(dsSkin[i]) : VACIO;
                const u32 img = i < FORMAS ? (u32)PortZw_ChipTex(dsSkin[i]) : 0;
                Cuadro(lado, i, chara, img ? img : Imagen(chara));
            }
        }
        M(f + 8) = dsPos[lado];
        M(f + 0x6C) = M(f + 0x30 + dsPos[lado] * 4);
    } else if (dsShown[lado]) { /* otro traje: vuelven las formas de siempre */
        const u32 celda = M((u32)gCharSel + 0x560 + lado * 4) + M(f) * 36 + M(f + 4) * 0xFC;
        TrajeDaima_Limpiar(lado);
        M(f + 8) = 0;
        M(f + 0x6C) = 3;
        for (i = 0; i < CUADROS; i++) {
            const s32 chara = i < M(celda + 4) ? M(celda + 8 + i * 4) : VACIO;
            Cuadro(lado, i, chara, Imagen(chara));
        }
        skin = TrajeDaima_Elegido(lado);
    }
    if (skin >= 0) {
        gPortSelSkin[lado] = 8 + skin * 4 + (skin == exp21 ? M(f + 0x18) & 1 : 0);
    } else if (sZwSel[lado] < 0) {
        gPortSelSkin[lado] = 0;
    }
}

void TrajeDaima_Cancelar(s32 lado) {
    if (!dsShown[lado]) return;
    TrajeDaima_Limpiar(lado);
    gPortSelSkin[lado] = 0;
    M(Fila(lado) + 0x18) = 0;
    M(Fila(lado) + 8) = 0;
}

/* Circulo o Enter sobre el traje Daima pasa a los cuadros; izquierda y derecha cambian la forma; otra confirmacion
 * la elige (sigue el codigo de siempre) y cancelar vuelve a los trajes. */
s32 TrajeDaima_Tecla(s32 lado, s32 mando) {
    const u32 apretado = *(volatile u32 *)((u8 *)&gPad[mando] + 0x18C);
    const u32 mover = *(volatile u32 *)((u8 *)&gPad[mando] + 0x190);

    if (!dsShown[lado] || !TrajeDaima_Es(TrajeDaima_Elegido(lado))) return 0;
    if (dsFocus[lado]) {
        if (apretado & 0x400) {
            CharSel_ClipGoto(lado + 1, lado, 1, "fl_ok");
            dsFocus[lado] = dsPos[lado] = 0;
            TrajeDaima_Previa(lado);
            CharSel_RequestFace(lado);
            Snd_PlaySe(1, 2);
            return 1;
        }
        if (mover & 3) {
            CharSel_ClipGoto(lado + 1, lado, 1, "fl_off_start");
            dsPos[lado] = (dsPos[lado] + (mover & 1 ? FORMAS - 1 : 1)) % FORMAS;
            TrajeDaima_Previa(lado);
            CharSel_ClipGoto(lado + 1, lado, 1, "fl_on_start");
            CharSel_RequestFace(lado);
            Snd_PlaySe(2, 0);
            return 1;
        }
        return 0;
    }
    if (apretado & 0x200) {
        dsFocus[lado] = 1;
        CharSel_ClipGoto(lado + 1, lado, 1, "fl_on_start");
        Snd_PlaySe(1, 1);
        return 1;
    }
    if (!(mover & 3) && (apretado & 0x400)) { /* sale del panel: primero deja el traje 1 y las formas de siempre */
        M(Fila(lado) + 0x18) = 0;
        TrajeDaima_Previa(lado);
        CharSel_RequestFace(lado);
    }
    return 0;
}

/* Los modelos 3D de la seleccion: las cinco formas en vez de una sola. */
u64 TrajeDaima_Modelos(s32 lado, u32 rec, u8 *ui, s32 skin) {
    s32 i, cual = 0;
    if (!TrajeDaima_Es(skin)) return 1;
    for (i = 0; i < FORMAS; i++) {
        M(rec + 0x2C + i * 4) = dsSkin[i] + 0x400;
        Arena_Art(dsSkin[i], ui + 0x6138 + i * 0x2BC);
        if (dsSkin[i] == skin) cual = i;
    }
    if (dsFocus[lado] && M(Fila(lado) + 0x70) == 5) M(rec + 0xC) = 1;
    return FORMAS | (u64)cual << 32;
}

#undef M
#undef FORMAS
#undef CUADROS
#undef VACIO
