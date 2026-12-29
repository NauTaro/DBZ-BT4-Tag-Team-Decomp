#include "bt4_musica_daima.h"
#include <stdio.h>

__attribute__((used)) const char MusicaDaima_Marca[] = "bt4-musica-daima-v1";

/* 0xFB-0xFF eran lugares vacios (archivos de 2 KB). 0xCB tenia de relleno la copia de una voz y no figura en
   ninguna lista. Ninguno de los seis tenia nombre. */
const int kMusicaDaima[MUSICA_DAIMA_N] = { 0xFB, 0xFC, 0xFD, 0xFE, 0xFF, 0xCB };

extern int Port_FilePath(int archivo, int indice, const char *nombre, char *sal, int max);
int MusicaDaima_Indice(int id) {
    return id >= 0xFB && id <= 0xFF ? id - 0xFB : id == 0xCB ? 5 : -1;
}

#ifndef MUSICA_DAIMA_EXE
const char *MusicaDaima_Nombre(int id) {
    static const char *const n[MUSICA_DAIMA_N] = { "Awakening", "Hidden Power", "Jaka Jaan", "Super Saiyan 4 (DB Kakarot)",
                                                   "Super Saiyan 4 (Dokkan Battle)", "Total War" };
    int i = MusicaDaima_Indice(id);
    return i < 0 ? 0 : n[i];
}
#endif

int MusicaDaima_Disponible(int id) {
    char ruta[512];
    FILE *f;
    long n;
    /* Se abre el archivo de verdad: Port_BankSize solo conoce los que estan dentro de assets.b4p.
       (el relleno original mide menos de 200 KB: sin los archivos nuevos, la cancion no se ofrece) */
    if (!Port_FilePath(1, 0x815 + id, 0, ruta, sizeof(ruta)) || (f = fopen(ruta, "rb")) == NULL) return 0;
    fseek(f, 0, SEEK_END);
    n = ftell(f);
    fclose(f);
    return n > 0x100000;
}

int MusicaDaima_Lista(int n, const int *lista, int *sal, int max) {
    int i, k = 0, azar = n > 0 && lista[n - 1] == 0x18;
    for (i = 0; i < n - azar && k < max - 1; i++) {
        if (MusicaDaima_Indice(lista[i]) < 0) {
            sal[k++] = lista[i];
        }
    }
    for (i = 0; i < MUSICA_DAIMA_N && k < max - 1; i++) {
        if (MusicaDaima_Disponible(kMusicaDaima[i])) {
            sal[k++] = kMusicaDaima[i];
        }
    }
    if (azar) {
        sal[k++] = 0x18;
    }
    return k;
}
