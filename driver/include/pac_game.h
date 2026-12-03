/* ============================================================================
 * pac_game.h - Regras do jogo: Pac-Man + 4 fantasmas, modos, vidas e fases
 *
 * Logica pura, em passos de 1/60 s. Compoe pac_core (Pac-Man e pontos) e ghost
 * (fantasmas) e cuida do que e do jogo: alternancia scatter/chase, modo
 * assustado, saida da casa, Cruise Elroy, colisoes, vidas e as 3 fases.
 * ========================================================================== */
#ifndef PAC_GAME_H
#define PAC_GAME_H

#include <stdint.h>
#include "ghost.h"
#include "levels.h"
#include "pac_core.h"

#define PG_READY_FRAMES        120      /* "READY!" no inicio e depois de cada vida     */
#define PG_EAT_FREEZE_FRAMES   45       /* congela ao comer um fantasma                 */
#define PG_DEATH_FRAMES        100      /* animacao de morte                            */
#define PG_LEVEL_DONE_FRAMES   120      /* labirinto limpo, antes da proxima fase       */
#define PG_EYES_PCT            190      /* velocidade dos olhos, em % (aproximado: conferir) */
#define PG_HOUSE_PCT           40       /* oscilacao dentro da casa, em %               */
#define PG_FLASH_FRAMES_EACH   14       /* duracao de cada piscada do fim do susto      */

typedef enum {
    PG_READY = 0,       /* parado, mostrando o labirinto                    */
    PG_PLAYING,
    PG_GHOST_EATEN,     /* congelado depois de comer um fantasma            */
    PG_DYING,           /* Pac-Man pego                                     */
    PG_LEVEL_DONE,      /* todos os pontos comidos                          */
    PG_GAME_OVER,
    PG_WON              /* terminou a ultima fase                           */
} pg_state_t;

typedef struct {
    pac_t        pac;
    ghost_t      ghost[GHOST_COUNT];
    pg_state_t   state;
    int          state_timer;
    int          level;                    /* 1..LEVEL_MAX                              */

    gmode_t      gmode;                    /* scatter ou chase atual                    */
    int          gmode_idx, gmode_timer;   /* trecho da tabela e quadros restantes      */
    int          fright_timer;             /* quadros de modo assustado restantes       */
    int          fright_chain;             /* fantasmas comidos neste susto (200..1600) */

    int          personal[3];              /* contadores de pontos: Pinky, Inky, Clyde  */
    int          global_counter, global_mode;
    int          release_timer;
    int          elroy_disabled;

    int          last_dots, last_ener;
    int          invincible;               /* teste/depuracao: ignora colisao fatal      */
    uint32_t     rng;

    /* Eventos do ultimo passo (para desenho, som e testes) */
    int          ev_ghost_eaten;           /* 1 + id do fantasma comido, ou 0           */
    int          ev_ghost_score;
    int          ev_died, ev_energizer, ev_level_done, ev_mode_switch;
    int          eaten_ghost;              /* fantasma cuja pontuacao esta na tela      */
} pg_t;

void pg_init(pg_t *g, uint32_t seed);

/* Um passo de 1/60 s. "want" = direcao pedida pelo jogador (DIR_NONE mantem a anterior). */
void pg_step(pg_t *g, dir_t want);

/* Efeito de comer um energizer (exposta para testes). */
void pg_energize(pg_t *g);

/* Os fantasmas assustados estao piscando (fim do susto)? */
int  pg_flashing(const pg_t *g);

#endif /* PAC_GAME_H */
