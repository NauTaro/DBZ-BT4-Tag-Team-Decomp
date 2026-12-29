#ifndef BT4_TRAJE_DAIMA_H
#define BT4_TRAJE_DAIMA_H
/* Seleccion de personaje: con el traje Daima de Goku se muestran sus cinco formas y se puede elegir una.
 * fila = gCharSel->fila[lado]; los trajes y las formas de Daima son los guerreros TestDaima0 a TestDaima4. */
void TrajeDaima_Iniciar(void);                 /* CharSel_Init, cuando expDaima queda puesto */
void TrajeDaima_Limpiar(s32 lado);             /* al abrir el panel de trajes */
void TrajeDaima_Cancelar(s32 lado);            /* al volver a elegir personaje (estado 7 -> 0) */
s32 TrajeDaima_Mostrado(s32 lado);             /* 1: los cuadros muestran las formas de Daima */
s32 TrajeDaima_Es(s32 skin);                   /* 1 si es uno de los cinco */
s32 TrajeDaima_Tecla(s32 lado, s32 mando);     /* CharSel_Input, estado 5: 1 = ya uso el boton */
u64 TrajeDaima_Modelos(s32 lado, u32 rec, u8 *ui, s32 skin); /* Arena_TickPair: cantidad | indice << 32 */
s32 TrajeDaima_Elegido(s32 lado);              /* reemplaza ExpPick */
void TrajeDaima_Previa(s32 lado);              /* reemplaza ExpPreview */
#endif
