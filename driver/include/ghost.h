/* ============================================================================
 * ghost.h - Fantasmas: alvos, decisao de direcao e movimento
 *
 * Logica pura (sem hardware). Segue o Pac-Man Dossier:
 *   - o fantasma decide a curva UM TILE ANTES, olhando as saidas do proximo tile;
 *   - escolhe a saida que deixa o proximo tile mais perto do alvo (distancia ao
 *     quadrado); empate: cima, esquerda, baixo, direita; nunca volta para tras;
 *   - nos 4 tiles (12,11), (15,11), (12,23) e (15,23) nao pode virar para cima
 *     (scatter e chase);
 *   - assustado: escolhe uma saida valida ao acaso;
 *   - comido: volta ao tile (13,11), entra na casa e sai de novo.
 * ========================================================================== */
#ifndef PAC_GHOST_H
#define PAC_GHOST_H

#include <stdint.h>
#include "pac_core.h"

typedef enum { GHOST_BLINKY = 0, GHOST_PINKY, GHOST_INKY, GHOST_CLYDE, GHOST_COUNT } ghost_id_t;

typedef enum {
    GM_HOUSE = 0,      /* dentro da casa, subindo e descendo                  */
    GM_LEAVING,        /* saindo da casa pela porta                           */
    GM_ACTIVE,         /* no labirinto: scatter, chase ou assustado           */
    GM_EATEN,          /* so os olhos, voltando para a casa                   */
    GM_ENTERING        /* olhos descendo pela porta                           */
} ghost_mode_t;

typedef enum { GMODE_SCATTER = 0, GMODE_CHASE = 1 } gmode_t;

#define GHOST_HOUSE_X      112       /* eixo da casa e da porta (entre as colunas 13 e 14) */
#define GHOST_EXIT_Y       92        /* linha 11: logo acima da porta                      */
#define GHOST_HOUSE_Y      116       /* linha 14: centro da casa                           */

typedef struct {
    ghost_id_t   id;
    ghost_mode_t mode;
    int          x, y;               /* centro em pixels, relativo ao labirinto            */
    int          sub, speed;         /* subpixel (1/256) e velocidade em 8.8 px/quadro     */
    dir_t        dir, next_dir;      /* direcao atual e a ja decidida para o proximo tile  */
    int          frightened;         /* assustado (so vale com mode == GM_ACTIVE)          */
    int          reverse_pending;    /* inverter ao entrar no proximo tile                 */
    int          bob_dir;            /* sentido da oscilacao na casa (-1 sobe, +1 desce)   */
} ghost_t;

/* Informacoes do jogo que os fantasmas usam para decidir. */
typedef struct {
    int      pac_tx, pac_ty;         /* tile do Pac-Man                                    */
    dir_t    pac_dir;                /* direcao em que o Pac-Man anda                      */
    int      blinky_tx, blinky_ty;   /* tile do Blinky (referencia do Inky)                */
    gmode_t  gmode;                  /* scatter ou chase                                   */
    int      elroy;                  /* 0, 1 ou 2 (Blinky persegue mesmo no scatter)       */
    uint32_t *rng;                   /* gerador pseudoaleatorio (modo assustado)           */
} ghost_ctx_t;

/* Posicao e estado iniciais do fantasma: Blinky fora da casa; os outros dentro. */
void ghost_reset(ghost_t *g, ghost_id_t id);

/* HOUSE -> LEAVING. */
void ghost_release(ghost_t *g);

/* Um passo de 1/60 s com subpixel. A velocidade (g->speed) e definida por quem chama. */
void ghost_step(ghost_t *g, const ghost_ctx_t *c);

/* Tile-alvo do fantasma neste momento (para testes e depuracao). */
void ghost_target(const ghost_t *g, const ghost_ctx_t *c, int *tx, int *ty);

/* O fantasma esta na zona do tunel (linha 14, colunas 0..5 e 22..27)? */
int  ghost_in_tunnel(const ghost_t *g);

/* Tile em que o fantasma esta. */
int  ghost_tile_x(const ghost_t *g);
int  ghost_tile_y(const ghost_t *g);

#endif /* PAC_GHOST_H */
