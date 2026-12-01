/* ============================================================================
 * game_render.h - Desenho do jogo completo (so a API cop_*)
 *
 * Tela de 320 x 240:
 *   - labirinto de 28 colunas nas colunas de tile 6..33 (x = 48..271), com scroll
 *     vertical de 4 px (as 30 linhas do mapa mostram as linhas 0..29 do labirinto);
 *   - painel esquerdo (colunas 0..5): SCORE, LEVEL e LIVES;  painel direito: FPS.
 * O mapa de tiles e calculado a cada quadro e so as DIFERENCAS vao ao coprocessador
 * (pontos comidos, placar, textos); os sprites so reenviam atributo e posicao quando mudam.
 * Sprites: 0 = Pac-Man, 1..4 = corpos dos fantasmas, 5..8 = olhos/rosto dos fantasmas.
 * ========================================================================== */
#ifndef GAME_RENDER_H
#define GAME_RENDER_H

#include <stdint.h>
#include "pac_game.h"

typedef enum { SCR_MENU = 0, SCR_PLAY, SCR_PAUSE, SCR_OVER } screen_t;

typedef struct {
    screen_t screen;
    int      fps;            /* mostrado no painel direito */
} game_view_t;

#define GR_ROWS      30
#define GR_COLS      40
#define GR_SPRITES   9

typedef struct {
    uint8_t  shown[GR_ROWS][GR_COLS];     /* tile que o hardware tem em cada posicao        */
    int32_t  sent_attr[GR_SPRITES];       /* ultimo atributo enviado (0 = desligado)        */
    int      sent_x[GR_SPRITES], sent_y[GR_SPRITES];
    int      blink_on;                    /* estado do energizer na paleta (-1 = desconhecido) */
    uint32_t frames;                      /* quadros desenhados                             */
} game_render_t;

/* Carrega paleta, tiles, padroes de sprite, scroll e um mapa vazio, e desliga os sprites.
 * Chame uma vez, depois de cop_init. 0 ou erro negativo da API. */
int  game_load_assets(void *base);

void game_render_init(game_render_t *r);

/* Envia os comandos de um quadro (sem o HALT: quem fecha e cop_present). */
int  game_render_frame(game_render_t *r, void *base, pg_t *g, const game_view_t *v);

#endif /* GAME_RENDER_H */
