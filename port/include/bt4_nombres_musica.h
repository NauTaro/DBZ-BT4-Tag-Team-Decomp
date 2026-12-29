/* Nombres con la letra del juego, en el selector clasico, para las canciones que no los tienen dibujados en las hojas
   del disco: las de Ultimate Tenkaichi (0xE3 a 0xFA) y las de Daima. Las imagenes estan en
   gamedata/mods/pzs4us1/nombres.bin: cuatro hojas de ocho nombres, en los dos estilos que usa el selector. */
#ifndef BT4_NOMBRES_MUSICA_H
#define BT4_NOMBRES_MUSICA_H
/* menu: 0 = CharSel, 1 = TeamSel. hojas8 y hojas4: los dos punteros "guest" (32 bits) a las TexEntry de los nombres.
   Los cambia por copias con las hojas nuevas al final. Se llama cada vez que se abre el menu, con las hojas ya cargadas. */
void NombresMusica_Abrir(int menu, unsigned *hojas8, unsigned *hojas4);
/* El numero de cuadro (hoja * 8 + fila) del nombre de `id`, o -1 si no tiene uno nuevo. */
int NombresMusica_Cuadro(int menu, int id);
#endif
