#ifndef BT4_ESQUIVE_H
#define BT4_ESQUIVE_H
/* Esquive "timing 0": el circulo apretado o mantenido durante la cinematica de un poder esquiva.
 * El estado va en rec.unk5 (chr+0x93D), o sea dentro del luchador: entra solo en savestates y rollback. */
#define BT4_ESQ_SUELTO 0x10u /* durante la pausa se vio el circulo suelto */
#define BT4_ESQ_TOQUE  0x20u /* durante la pausa se apreto */
#define BT4_ESQ_RELEE  0x40u /* se esta releyendo el mando: BtlInput_BuildRecord lo consulta y al final lo borra */
#define BT4_ESQ_FRESCO 0x80u /* primer tick despues de una cinematica; en los bits 0-3 va la duracion de la pausa */
#define BT4_ESQ_REPETICION 0x80000000u /* bit libre de BTLB_*: en la repeticion marca los ticks con relectura */
void Bt4Esquive_Congelado(void *chr);
void Bt4Esquive_Descongelado(void *chr);
s32 Bt4Esquive_Ventana(void *chr, s32 ventana);
s32 Bt4Esquive_EsAturdido(u32 accion);
s32 Bt4Esquive_GolpeAturde(s32 accionAtacante, s32 reaccion);
s32 Bt4Esquive_CuentaAturdido(s32 accion, s32 t, s32 *nuevo);
s32 Bt4Esquive_ValeAturdido(void *chr, s32 esPoder, u32 animFlags);
#endif
