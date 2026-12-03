/* ============================================================================
 * pac_input.h - Conversao de teclado, mouse e inclinacao nas direcoes do jogo
 * Logica pura (sem hardware).
 * ========================================================================== */
#ifndef PAC_INPUT_H
#define PAC_INPUT_H
 
#include "input.h"
#include "pac_core.h"
 
#define PAC_MOUSE_THRESH   8      /* contagens do mouse para valer como direcao          */
#define PAC_TILT_ON_MG     250    /* inclinacao que liga uma direcao (milli-g)           */
#define PAC_TILT_OFF_MG    150    /* abaixo disto a direcao solta (histerese)            */
 
/* Estado da conversao teclado/mouse -> direcao */
typedef struct {
    dir_t key_dir;              /* direcao da tecla mantida (DIR_NONE se nenhuma)   */
    int   acc_x, acc_y;         /* movimento do mouse acumulado                     */
} pac_intent_t;
 
/* Jogador 1: setas / WASD e mouse (movimento acima do limiar). Devolve DIR_NONE quando
 * nada novo foi pedido (o Pac-Man mantem a direcao). O teclado tem prioridade. */
dir_t pac_input_dir(pac_intent_t *st, const input_t *in, int threshold);
 
/* Inclinacao do acelerometro -> direcao, com histerese (opcional: nao e usada pelo jogo normal).
 * x_mg > 0 = direita e y_mg > 0 = baixo (use os sinais de acel_set_axes para ajustar a placa).
 * Devolve a direcao mantida; DIR_NONE com a placa nivelada. */
typedef struct { dir_t dir; } pac_tilt_t;
dir_t pac_tilt_dir(pac_tilt_t *st, int x_mg, int y_mg);
 
#endif /* PAC_INPUT_H */
 