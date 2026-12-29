#ifndef BT4_AJUSTES_H
#define BT4_AJUSTES_H
/* Vuelve a poner en los .pak recien generados las piezas retocadas a mano (camaras, poses, caras y barra de vida).
 * carpeta: por ejemplo "gamedata/roster/daima/mods/TestDaima0". Lee carpeta/ajustes.bin.
 * Devuelve: >= 0 cantidad de piezas cambiadas (0 = ya estaban puestas, o la carpeta no trae ajustes.bin);
 *           -1 si el archivo de ajustes esta danado o no se pudo escribir. */
int Bt4Ajustes_Aplicar(const char *carpeta);
#endif
