/* Ver bt4_ajustes.h y "LEEME NAUTARO.txt". Solo usa la biblioteca estandar de C.
 *
 * ajustes.bin (little endian):
 *   char marca[4] "BT4A"; u32 version (1); u32 cantidad; char base[16] ("bt4id_003")
 *   por registro: u32 tipo (0 = los 8 modelos, 1 = _anm.pak); u32 pieza (desde 1); u32 opciones; u32 largoAntes; u32 largoNuevo;
 *                 datos de antes; datos nuevos
 *   opciones: bit 0 = si la pieza esta vacia no se toca (el traje 4p no usa todas).
 *
 * .pak: u32 n; u32 lugar[n + 1]; datos. Los 2 bits bajos de cada lugar son marcas y se conservan.
 * Una pieza solo se cambia si es igual a la de antes. Si ya es la nueva no se toca, y si es otra
 * (porque cambiaste el modelo en Fuente...) se deja la tuya y se avisa por stderr. */
#include "bt4_ajustes.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Si tu juego resuelve las rutas de gamedata con una funcion propia, compila con -DBT4_AJ_FOPEN=Port_BankFopen */
#ifndef BT4_AJ_FOPEN
#define BT4_AJ_FOPEN fopen
#else
extern FILE *BT4_AJ_FOPEN(const char *ruta, const char *modo);
#endif

typedef unsigned char u8;
typedef unsigned int u32;

static u32 rd(const u8 *p) { return p[0] | p[1] << 8 | p[2] << 16 | (u32)p[3] << 24; }
static void wr(u8 *p, u32 v) { p[0] = (u8)v; p[1] = (u8)(v >> 8); p[2] = (u8)(v >> 16); p[3] = (u8)(v >> 24); }

static u8 *leer(const char *ruta, u32 *largo) {
    FILE *f = BT4_AJ_FOPEN(ruta, "rb");
    long n;
    u8 *b = NULL;
    if (!f) return NULL;
    if (fseek(f, 0, SEEK_END) == 0 && (n = ftell(f)) > 0 && n < 0x4000000 && fseek(f, 0, SEEK_SET) == 0 && (b = malloc((size_t)n)) != NULL) {
        if (fread(b, 1, (size_t)n, f) != (size_t)n) { free(b); b = NULL; } else *largo = (u32)n;
    }
    fclose(f);
    return b;
}

static int guardar(const char *ruta, const u8 *b, u32 n) {
    char tmp[1100];
    FILE *f;
    int ok;
    if (snprintf(tmp, sizeof tmp, "%s.tmp", ruta) >= (int)sizeof tmp || !(f = BT4_AJ_FOPEN(tmp, "wb"))) return 0;
    ok = fwrite(b, 1, n, f) == n;
    if (fclose(f) != 0) ok = 0;
    if (ok) { remove(ruta); ok = rename(tmp, ruta) == 0; }   /* en Windows rename no reemplaza */
    if (!ok) remove(tmp);
    return ok;
}

/* Cambia una pieza. 1 = cambiada, 0 = no hacia falta, -1 = sin memoria o archivo raro. */
static int pieza(u8 **pb, u32 *pn, const u8 *r, const char *ruta) {
    u8 *b = *pb, *c;
    const u8 *antes = r + 20, *nueva;
    u32 n = *pn, cant, i, a, z, k = rd(r + 4), la = rd(r + 12), ln = rd(r + 16);
    if (n < 8 || (cant = rd(b)) > 0x10000 || k < 1 || k > cant || 8 + cant * 4 > n) return -1;
    a = rd(b + 4 * k) & ~3u;
    z = rd(b + 4 * k + 4) & ~3u;
    if (a > z || z > n) return -1;
    nueva = antes + la;
    if (z - a == ln && memcmp(b + a, nueva, ln) == 0) return 0;
    if (z == a && (rd(r + 8) & 1)) return 0;
    if (z - a != la || memcmp(b + a, antes, la) != 0) {
        fprintf(stderr, "bt4 ajustes: %s: la pieza %u no es la esperada, se deja como esta\n", ruta, k);
        return 0;
    }
    if (!(c = malloc(n - la + ln))) return -1;
    memcpy(c, b, a);
    memcpy(c + a, nueva, ln);
    memcpy(c + a + ln, b + z, n - z);
    for (i = k + 1; i <= cant + 1; i++) wr(c + 4 * i, rd(b + 4 * i) + ln - la);
    free(b);
    *pb = c;
    *pn = n - la + ln;
    return 1;
}

int Bt4Ajustes_Aplicar(const char *carpeta) {
    static const char *const suf[9] = {"1p", "1p_dmg", "2p", "2p_dmg", "3p", "3p_dmg", "4p", "4p_dmg", "anm"};
    char ruta[1024], base[17] = {0};
    u32 na = 0, cant, i, t, p;
    int total = 0, mal = 0;
    u8 *aj;
    if (snprintf(ruta, sizeof ruta, "%s/ajustes.bin", carpeta) >= (int)sizeof ruta) return -1;
    if (!(aj = leer(ruta, &na))) return 0;
    if (na < 28 || memcmp(aj, "BT4A", 4) != 0 || rd(aj + 4) != 1) { free(aj); return -1; }
    cant = rd(aj + 8);
    memcpy(base, aj + 12, 16);
    for (i = 0, p = 28; i < cant; i++) {              /* que todos los registros entren en el archivo */
        if (na - p < 20 || rd(aj + p + 12) > na || rd(aj + p + 16) > na || 20 + rd(aj + p + 12) + rd(aj + p + 16) > na - p) { free(aj); return -1; }
        p += 20 + rd(aj + p + 12) + rd(aj + p + 16);
    }
    for (t = 0; t < 9; t++) {
        u32 n = 0;
        int cambios = 0;
        u8 *b;
        if (snprintf(ruta, sizeof ruta, "%s/%s_%s.pak", carpeta, base, suf[t]) >= (int)sizeof ruta || !(b = leer(ruta, &n))) continue;
        for (i = 0, p = 28; i < cant; i++) {
            if ((rd(aj + p) == 1) == (t == 8)) {
                int r = pieza(&b, &n, aj + p, ruta);
                if (r < 0) { mal = 1; cambios = 0; break; }
                cambios += r;
            }
            p += 20 + rd(aj + p + 12) + rd(aj + p + 16);
        }
        if (cambios && !guardar(ruta, b, n)) mal = 1;
        else total += cambios;
        free(b);
    }
    free(aj);
    return mal ? -1 : total;
}
