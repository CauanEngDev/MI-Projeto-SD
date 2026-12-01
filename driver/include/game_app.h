/* ============================================================================
 * game_app.h - Fluxo do jogo: menu, partida, pausa e fim de jogo
 *
 *   MENU  --Enter/Espaco/clique-->  PLAY  --P-->  PAUSE  --P-->  PLAY
 *   PLAY  --fim de jogo ou vitoria-->  OVER  --Enter/Espaco/clique-->  MENU
 *   ESC: no MENU sai do programa; nas outras telas volta ao MENU.
 * A entrada e lida logo apos o vblank anterior, o mais tarde possivel antes de
 * montar o quadro, para minimizar a latencia.
 * ========================================================================== */
#ifndef GAME_APP_H
#define GAME_APP_H

#include <stdint.h>
#include "acel.h"
#include "input.h"
#include "perf.h"

#define GAME_OK            0
#define GAME_ERR_RENDER  (-1)    /* a API recusou ou nao conseguiu enviar um comando */
#define GAME_ERR_SYNC    (-2)    /* o FRAME_COUNT nao avancou (video parado?)        */
#define GAME_ERR_HW      (-3)    /* STATUS com ERROR ou OVERFLOW                     */

#define GAME_MAX_CATCHUP  4      /* passos de logica por quadro, no maximo           */
#define GAME_OVER_HOLD    120    /* quadros que o fim de jogo fica na tela antes de aceitar a tecla */

typedef struct {
    long      max_frames;        /* 0 = ate sair pelo menu                            */
    uint32_t  seed;              /* semente dos fantasmas assustados                  */
    int       start_in_game;     /* 1 = pula o menu e comeca a partida                */
    acel_t   *acel;              /* NULL ou fechado: sem inclinacao                   */
    int       tilt_sign_x, tilt_sign_y;   /* +1 ou -1 por eixo                        */
} game_cfg_t;

/* base = ponteiro de hps_open (apos cop_init e game_load_assets). perf pode ser NULL.
 * Devolve GAME_OK (saiu pelo menu ou atingiu max_frames) ou um GAME_ERR_*. */
int game_app_run(void *base, input_t *in, perf_t *perf, const game_cfg_t *cfg);

#endif /* GAME_APP_H */
