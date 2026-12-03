#include "game_render.h"

#include <string.h>

#include "cop_api.h"
#include "pac_assets.h"

#define TRY(call) do { int rc_ = (call); if (rc_ < 0) return rc_; } while (0)

#define MAZE_COL0       6                  /* coluna de tile do labirinto               */
#define SCREEN_X0       48                 /* x da tela onde comeca o labirinto         */
#define SCROLL_Y        4
#define OVERLAY_ROW     17                 /* linha do labirinto abaixo da casa dos fantasmas */
#define BLINK_FRAMES    15                 /* energizer: 15 quadros ligado, 15 desligado */
#define FLASH_FRAMES    7                  /* piscada do fantasma assustado no fim do susto */

#define SPR_PAC         0
#define SPR_BODY0       1
#define SPR_EYES0       5
#define PRIO_BODY       8
#define PRIO_EYES       9
#define PRIO_PAC        10

static unsigned map_pos(int row, int col) { return (unsigned)(row * GR_COLS + col); }

/* ----------------------------------------------------------------------------
 * Carga
 * -------------------------------------------------------------------------- */
int game_load_assets(void *base)
{
    TRY(cop_load_palette(base, 0, pac_palette, PAC_N_COLORS));
    for (int t = 0; t < PAC_N_TILES; t++)
        TRY(cop_write_tile_data(base, (uint32_t)t, pac_tiles[t]));
    for (int s = 0; s < PAC_N_SPRITES; s++) {
        uint8_t ram[256];
        cop_sprite16_to_ram(pac_sprites[s], ram);
        TRY(cop_write_sprite_data(base, (uint32_t)s, ram));
    }
    for (uint32_t id = 0; id < COP_MAX_SPRITES; id++)             /* todos os sprites desligados */
        TRY(cop_set_sprite_attr(base, id, 0));
    TRY(cop_scroll_bg(base, 0, SCROLL_Y));
    for (int r = 0; r < GR_ROWS; r++)                             /* as memorias NAO comecam zeradas */
        for (int c = 0; c < GR_COLS; c++)
            TRY(cop_set_tilemap(base, map_pos(r, c), PAC_TILE_BLANK));
    return 0;
}

void game_render_init(game_render_t *r)
{
    memset(r, 0, sizeof *r);
    memset(r->shown, PAC_TILE_BLANK, sizeof r->shown);
    for (int i = 0; i < GR_SPRITES; i++) { r->sent_attr[i] = 0; r->sent_x[i] = r->sent_y[i] = -1; }
    r->blink_on = -1;
}

/* ----------------------------------------------------------------------------
 * Mapa de tiles desejado
 * -------------------------------------------------------------------------- */
static void put_ids(uint8_t map[GR_ROWS][GR_COLS], int row, int col, const uint8_t *ids, int n)
{
    for (int i = 0; i < n; i++)
        if (row >= 0 && row < GR_ROWS && col + i >= 0 && col + i < GR_COLS) map[row][col + i] = ids[i];
}

static void put_number(uint8_t map[GR_ROWS][GR_COLS], int row, int col, int digits, int value)
{
    for (int i = digits - 1; i >= 0; i--, value /= 10) map[row][col + i] = (uint8_t)(PAC_TILE_DIGIT0 + value % 10);
}

static void build_map(const pg_t *g, const game_view_t *v, uint8_t map[GR_ROWS][GR_COLS])
{
    memset(map, PAC_TILE_BLANK, GR_ROWS * GR_COLS);

    if (v->screen == SCR_MENU) {                                   /* abertura e menu */
        put_ids(map, 8, 16, pac_txt_title, PAC_TXT_TITLE_LEN);
        put_ids(map, 16, 14, pac_txt_press, PAC_TXT_PRESS_LEN);
        return;
    }

    /* labirinto: os pontos comidos viram vazio */
    for (int y = 0; y < GR_ROWS && y < PAC_MAZE_H; y++) {
        for (int x = 0; x < PAC_MAZE_W; x++) {
            uint8_t t = pac_maze_tilemap[y][x];
            int cls = pac_tile_class[t];
            if ((cls == PAC_CLS_DOT || cls == PAC_CLS_ENERGIZER) && !g->pac.dots[y][x]) t = PAC_TILE_BLANK;
            map[y][MAZE_COL0 + x] = t;
        }
    }

    /* painel esquerdo */
    static const uint8_t score_w[5] = { PAC_TILE_LETTER_S, PAC_TILE_LETTER_C, PAC_TILE_LETTER_O, PAC_TILE_LETTER_R, PAC_TILE_LETTER_E };
    put_ids(map, 1, 0, score_w, 5);
    put_number(map, 2, 0, 6, g->pac.score > 999999 ? 999999 : g->pac.score);
    put_ids(map, 4, 0, pac_txt_level, PAC_TXT_LEVEL_LEN);
    put_number(map, 5, 0, 1, g->level);
    put_ids(map, 7, 0, pac_txt_lives, PAC_TXT_LIVES_LEN);
    for (int i = 0; i < g->pac.lives - 1 && i < 5; i++) map[8][i] = PAC_TILE_LIFE;

    /* painel direito */
    static const uint8_t fps_w[3] = { PAC_TILE_LETTER_F, PAC_TILE_LETTER_P, PAC_TILE_LETTER_S };
    put_ids(map, 1, 34, fps_w, 3);
    put_number(map, 2, 34, 3, v->fps < 0 ? 0 : (v->fps > 999 ? 999 : v->fps));

    /* textos sobre o labirinto (linha 17: corredor livre abaixo da casa) */
    if (v->screen == SCR_PAUSE)                       put_ids(map, OVERLAY_ROW, MAZE_COL0 + 11, pac_txt_pause, PAC_TXT_PAUSE_LEN);
    else if (g->state == PG_READY)                    put_ids(map, OVERLAY_ROW, MAZE_COL0 + 11, pac_txt_ready, PAC_TXT_READY_LEN);
    else if (g->state == PG_GAME_OVER)                put_ids(map, OVERLAY_ROW, MAZE_COL0 + 9,  pac_txt_gameover, PAC_TXT_GAMEOVER_LEN);
    else if (g->state == PG_WON)                      put_ids(map, OVERLAY_ROW, MAZE_COL0 + 10, pac_txt_youwin, PAC_TXT_YOUWIN_LEN);
}

/* ----------------------------------------------------------------------------
 * Sprites desejados
 * -------------------------------------------------------------------------- */
typedef struct { int en, pattern, fh, fv, prio, x, y; } spr_t;

static int clampi(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }

static void build_sprites(const game_render_t *r, const pg_t *g, const game_view_t *v, spr_t s[GR_SPRITES])
{
    memset(s, 0, GR_SPRITES * sizeof s[0]);
    if (v->screen == SCR_MENU) return;

    /* Pac-Man: escondido enquanto o fantasma comido mostra a pontuacao e no fim da animacao de morte */
    const pac_t *p = &g->pac;
    int fr = pac_anim_frame(p);
    s[SPR_PAC].en = !(g->state == PG_GHOST_EATEN) && !(g->state == PG_DYING && g->state_timer <= 40);
    s[SPR_PAC].prio = PRIO_PAC;
    s[SPR_PAC].x = SCREEN_X0 + p->x - 8; s[SPR_PAC].y = p->y - 8 - SCROLL_Y;
    switch (p->dir) {
    case DIR_RIGHT: s[SPR_PAC].pattern = PAC_SPR_RIGHT0 + fr; break;
    case DIR_LEFT:  s[SPR_PAC].pattern = PAC_SPR_RIGHT0 + fr; s[SPR_PAC].fh = 1; break;
    case DIR_UP:    s[SPR_PAC].pattern = PAC_SPR_UP0 + fr; break;
    default:        s[SPR_PAC].pattern = PAC_SPR_UP0 + fr; s[SPR_PAC].fv = 1; break;
    }

    /* Fantasmas somem na animacao de morte e quando a fase termina */
    if (g->state == PG_DYING || g->state == PG_LEVEL_DONE) return;
    int white = pg_flashing(g) && ((r->frames / FLASH_FRAMES) & 1);
    int anim = (int)((r->frames / 8) & 1);
    for (int i = 0; i < GHOST_COUNT; i++) {
        const ghost_t *h = &g->ghost[i];
        spr_t *body = &s[SPR_BODY0 + i], *eyes = &s[SPR_EYES0 + i];
        int x = SCREEN_X0 + h->x - 8, y = h->y - 8 - SCROLL_Y;
        body->x = eyes->x = x; body->y = eyes->y = y;
        body->prio = PRIO_BODY; eyes->prio = PRIO_EYES;
        if (g->state == PG_GHOST_EATEN && g->eaten_ghost == i) continue;      /* a pontuacao ocupa o lugar */
        if (h->mode == GM_EATEN || h->mode == GM_ENTERING) {                   /* so os olhos */
            eyes->en = 1; eyes->pattern = PAC_SPR_EYES0 + (h->mode == GM_ENTERING ? DIR_DOWN : h->dir);
        } else if (h->frightened) {                                            /* azul ou branco, com rosto */
            body->en = 1; body->pattern = PAC_SPR_FRIGHT0 + 2 * white + anim;
            eyes->en = 1; eyes->pattern = PAC_SPR_FACE0 + white;
        } else {
            body->en = 1; body->pattern = PAC_SPR_GHOST0 + 2 * i + anim;
            eyes->en = 1; eyes->pattern = PAC_SPR_EYES0 + h->dir;
        }
    }
}

/* ----------------------------------------------------------------------------
 * Quadro
 * -------------------------------------------------------------------------- */
int game_render_frame(game_render_t *r, void *base, pg_t *g, const game_view_t *v)
{
    /* 1. Mapa: so as diferencas, ANTES do DRAW_BG */
    uint8_t want[GR_ROWS][GR_COLS];
    build_map(g, v, want);
    g->pac.n_ev = 0;
    for (int row = 0; row < GR_ROWS; row++)
        for (int col = 0; col < GR_COLS; col++)
            if (want[row][col] != r->shown[row][col]) {
                TRY(cop_set_tilemap(base, map_pos(row, col), want[row][col]));
                r->shown[row][col] = want[row][col];
            }

    /* 2. Energizers piscam por troca de cor da paleta */
    int on = ((r->frames / BLINK_FRAMES) & 1) == 0;
    if (on != r->blink_on) {
        TRY(cop_set_palette(base, 0, PAC_C_ENERGIZER, on ? pac_palette[PAC_C_ENERGIZER] : pac_palette[PAC_C_BLACK]));
        r->blink_on = on;
    }

    TRY(cop_draw_bg(base));

    /* 3. Sprites: atributo e posicao so quando mudam */
    spr_t s[GR_SPRITES];
    build_sprites(r, g, v, s);
    for (int i = 0; i < GR_SPRITES; i++) {
        int32_t attr = s[i].en ? (int32_t)COP_SPRITE_ATTR(1, s[i].prio, s[i].fv, s[i].fh, 0, s[i].pattern) : 0;
        if (attr != r->sent_attr[i]) {
            TRY(cop_set_sprite_attr(base, (uint32_t)i, (uint32_t)attr));
            r->sent_attr[i] = attr;
        }
        if (s[i].en) {
            int x = clampi(s[i].x, 0, 511), y = clampi(s[i].y, 0, 255);
            if (x != r->sent_x[i] || y != r->sent_y[i]) {
                TRY(cop_set_sprite_pos(base, (uint32_t)i, (uint32_t)x, (uint32_t)y));
                r->sent_x[i] = x; r->sent_y[i] = y;
            }
        }
    }
    TRY(cop_draw_sprites(base));

    r->frames++;
    return 0;
}
