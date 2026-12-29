#include "bt4_nombres_musica.h"
#include "bt4_musica_daima.h"
#include <stdio.h>
#include <string.h>

#ifndef NOMBRES_MUSICA_VARS
static struct { unsigned datos, copia[2]; int base[2]; } sNom;
#else
extern struct { unsigned datos, copia[2]; int base[2]; } sNom;
#endif
extern int Port_FilePath(int archivo, int indice, const char *nombre, char *sal, int max);
extern void *Port_LowAlloc(size_t n); /* memoria por debajo de 4 GB, para siempre */

#define DIR(p) ((unsigned)(unsigned long long)(p))
#define MEM(a) ((void *)(unsigned long long)(a))
#define U(a, k) (((unsigned *)MEM(a))[k])
enum { HOJAS = 4, MAXIMO = 64, TAMANO = 793360, CABEZA = 16, ENT = 0x40 };

static int nombres_cargar(void) {
    char ruta[512];
    FILE *f;
    unsigned p;
    size_t n;
    if (sNom.datos) return 1;
    /* Al lado de las canciones: se pide la ruta de una de ellas y se cambia el nombre. (El parametro de nombre de
       Port_FilePath no sirve para esto: busca dentro de la carpeta "disc".) */
    if (!Port_FilePath(1, 0x910, NULL, ruta, sizeof(ruta) - 8)) return 0;
    n = strlen(ruta);
    if (n < 9) return 0;
    memcpy(ruta + n - 9, "nombres.bin", 12);
    if ((f = fopen(ruta, "rb")) == NULL) return 0;
    p = DIR(Port_LowAlloc(TAMANO));
    n = fread(MEM(p), 1, TAMANO, f);
    fclose(f);
    if (n != TAMANO || U(p, 0) != 0x4E345442 /* "BT4N" */ || U(p, 2) != HOJAS) return 0;
    sNom.copia[0] = DIR(Port_LowAlloc(2 * MAXIMO * ENT));
    sNom.copia[1] = DIR(Port_LowAlloc(2 * MAXIMO * ENT));
    sNom.datos = p;
    return 1;
}

void NombresMusica_Abrir(int menu, unsigned *hojas8, unsigned *hojas4) {
    unsigned *lugar[2], n[2];
    int s, k;
    lugar[0] = hojas8;
    lugar[1] = hojas4;
    sNom.base[menu] = 0;
    for (s = 0; s < 2; s++) { /* el TexFile esta 0x20 antes de su primera TexEntry: cantidad, y 8 (palabras hasta la tabla) */
        unsigned a = *lugar[s] - 0x20;
        n[s] = U(a, 0);
        if (U(a, 1) != 8 || n[s] < 1 || n[s] > MAXIMO - HOJAS) return;
    }
    if (n[0] != n[1] || !nombres_cargar()) return;
    for (s = 0; s < 2; s++) {
        unsigned c = sNom.copia[menu] + s * MAXIMO * ENT, d = c + n[s] * ENT, e = sNom.datos + CABEZA + s * HOJAS * ENT;
        memcpy(MEM(c), MEM(*lugar[s]), n[s] * ENT);
        memcpy(MEM(d), MEM(e), HOJAS * ENT);
        for (k = 0; k < HOJAS; k++, d += ENT, e += ENT) {
            U(d, 14) = sNom.datos + CABEZA + 2 * HOJAS * ENT + U(e, 0); /* pix */
            U(d, 15) = sNom.datos + CABEZA + 2 * HOJAS * ENT + U(e, 1); /* clut */
        }
        *lugar[s] = c;
    }
    sNom.base[menu] = (int)n[0] * 8;
}

int NombresMusica_Cuadro(int menu, int id) {
    int i = MusicaDaima_Indice(id);
    if (!sNom.base[menu]) return -1;
    if (i >= 0) return sNom.base[menu] + 24 + i;
    return id >= 0xE3 && id <= 0xFA ? sNom.base[menu] + id - 0xE3 : -1;
}
