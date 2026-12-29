#ifdef __cplusplus
extern "C" {
#endif
/* Musica de Dragon Ball Daima: seis canciones propias del juego, con su categoria en el menu moderno.
   No usa la carpeta `songs`: cada cancion tiene su numero fijo y su archivo dentro de los datos del juego
   (gamedata/mods/pzs4us1/NNNNN.bin, ADX con repeticion). El archivo es 0x815 + numero de cancion. */
#ifndef BT4_MUSICA_DAIMA_H
#define BT4_MUSICA_DAIMA_H
#define MUSICA_DAIMA_N 6
#define MUSICA_DAIMA_TITULO "Dragon Ball Daima OST"
extern const int kMusicaDaima[MUSICA_DAIMA_N];
int MusicaDaima_Indice(int id);           /* 0..5, o -1 si la cancion no es de Daima */
const char *MusicaDaima_Nombre(int id);   /* NULL si no es de Daima */
int MusicaDaima_Disponible(int id);       /* 1 si su archivo esta en el juego */
/* Copia `lista` en `sal` y agrega las disponibles antes de "Random" (0x18, siempre el ultimo). Da la cantidad. */
int MusicaDaima_Lista(int n, const int *lista, int *sal, int max);
#endif

#ifdef __cplusplus
}
#endif
