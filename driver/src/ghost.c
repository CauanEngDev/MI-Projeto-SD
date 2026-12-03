#include "ghost.h"

#include <limits.h>
#include <string.h>

static const int DX[4] = { 1, 0, -1, 0 };
static const int DY[4] = { 0, 1, 0, -1 };

static dir_t opp(dir_t d)     { return (dir_t)((d + 2) & 3); }
static int mod8(int v)        { int m = v % 8; return m < 0 ? m + 8 : m; }
static int fdiv8(int v)       { return v >= 0 ? v / 8 : -((-v + 7) / 8); }
static int sq(int v)          { return v * v; }

/* Cantos do modo scatter, fora do labirinto (linhas contadas a partir da primeira linha de parede) */
static const int SCATTER_X[GHOST_COUNT] = { 25, 2, 27, 0 };
static const int SCATTER_Y[GHOST_COUNT] = { -3, -3, 31, 31 };

#define HOUSE_Y_MIN   112
#define HOUSE_Y_MAX   120
#define EATEN_TARGET_X  13
#define EATEN_TARGET_Y  11

/* Tiles onde os fantasmas nao viram para cima (scatter e chase) */
static int no_up_tile(int tx, int ty) { return (ty == 11 || ty == 23) && (tx == 12 || tx == 15); }

static uint32_t rnd(uint32_t *s)      /* xorshift32 */
{
    uint32_t x = *s ? *s : 0x2545F491u;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    return *s = x;
}

int ghost_tile_x(const ghost_t *g) { return fdiv8(g->x); }
int ghost_tile_y(const ghost_t *g) { return fdiv8(g->y); }
int ghost_in_tunnel(const ghost_t *g)
{
    int tx = fdiv8(g->x), ty = fdiv8(g->y);
    return ty == MAZE_TUNNEL_ROW && (tx <= 5 || tx >= 22);
}

void ghost_reset(ghost_t *g, ghost_id_t id)
{
    memset(g, 0, sizeof *g);
    g->id = id;
    g->y = GHOST_HOUSE_Y;
    g->bob_dir = (id == GHOST_INKY) ? 1 : -1;
    g->dir = g->next_dir = DIR_UP;
    switch (id) {
    case GHOST_BLINKY: g->x = GHOST_HOUSE_X; g->y = GHOST_EXIT_Y; g->mode = GM_ACTIVE; g->dir = g->next_dir = DIR_LEFT; break;
    case GHOST_PINKY:  g->x = GHOST_HOUSE_X;      g->mode = GM_HOUSE; break;
    case GHOST_INKY:   g->x = GHOST_HOUSE_X - 16; g->mode = GM_HOUSE; break;
    default:           g->x = GHOST_HOUSE_X + 16; g->mode = GM_HOUSE; break;     /* Clyde */
    }
}

void ghost_release(ghost_t *g)
{
    if (g->mode == GM_HOUSE) g->mode = GM_LEAVING;
}

/* ----------------------------------------------------------------------------
 * Alvo
 * -------------------------------------------------------------------------- */
void ghost_target(const ghost_t *g, const ghost_ctx_t *c, int *tx, int *ty)
{
    if (g->mode == GM_EATEN || g->mode == GM_ENTERING) { *tx = EATEN_TARGET_X; *ty = EATEN_TARGET_Y; return; }

    int chase = (c->gmode == GMODE_CHASE) || (g->id == GHOST_BLINKY && c->elroy > 0);
    if (!chase) { *tx = SCATTER_X[g->id]; *ty = SCATTER_Y[g->id]; return; }

    switch (g->id) {
    case GHOST_BLINKY:
        *tx = c->pac_tx; *ty = c->pac_ty;
        break;
    case GHOST_PINKY:                                   /* 4 tiles a frente (com o erro do original: para cima, tambem 4 a esquerda) */
        *tx = c->pac_tx + 4 * DX[c->pac_dir]; *ty = c->pac_ty + 4 * DY[c->pac_dir];
        if (c->pac_dir == DIR_UP) *tx -= 4;
        break;
    case GHOST_INKY: {                                  /* vetor do Blinky ate 2 tiles a frente do Pac-Man, dobrado */
        int px = c->pac_tx + 2 * DX[c->pac_dir], py = c->pac_ty + 2 * DY[c->pac_dir];
        if (c->pac_dir == DIR_UP) px -= 2;
        *tx = px + (px - c->blinky_tx); *ty = py + (py - c->blinky_ty);
        break;
    }
    default: {                                          /* Clyde: persegue de longe, foge de perto (8 tiles) */
        int d2 = sq(fdiv8(g->x) - c->pac_tx) + sq(fdiv8(g->y) - c->pac_ty);
        if (d2 > 64) { *tx = c->pac_tx; *ty = c->pac_ty; }
        else         { *tx = SCATTER_X[GHOST_CLYDE]; *ty = SCATTER_Y[GHOST_CLYDE]; }
        break;
    }
    }
}

/* ----------------------------------------------------------------------------
 * Decisao: escolhe a saida do tile (tx,ty), a que o fantasma chega andando em "cur"
 * -------------------------------------------------------------------------- */
static int ghost_can_enter(int tx, int ty)
{
    int c = maze_class(tx, ty);
    return c != PAC_CLS_WALL && c != PAC_CLS_DOOR;          /* a porta so e usada pelos movimentos roteirizados */
}

static void decide_next(ghost_t *g, const ghost_ctx_t *c, int tx, int ty, dir_t cur)
{
    static const dir_t order[4] = { DIR_UP, DIR_LEFT, DIR_DOWN, DIR_RIGHT };      /* ordem de desempate */
    int forbid_up = (g->mode == GM_ACTIVE && !g->frightened) && no_up_tile(tx, ty);
    int ttx = 0, tty = 0;
    ghost_target(g, c, &ttx, &tty);

    dir_t valid[4]; int nvalid = 0;
    dir_t best = DIR_NONE; int bestd = INT_MAX;
    for (int i = 0; i < 4; i++) {
        dir_t d = order[i];
        if (d == opp(cur)) continue;                                              /* nunca volta para tras */
        int nx = tx + DX[d], ny = ty + DY[d];
        if (!ghost_can_enter(nx, ny)) continue;
        if (d == DIR_UP && forbid_up) continue;
        valid[nvalid++] = d;
        int dist = sq(nx - ttx) + sq(ny - tty);
        if (dist < bestd) { bestd = dist; best = d; }                             /* estritamente menor: vale a ordem */
    }
    if (nvalid == 0)            g->next_dir = opp(cur);                           /* beco sem saida (nao ha no labirinto) */
    else if (g->mode == GM_ACTIVE && g->frightened) g->next_dir = valid[rnd(c->rng) % (uint32_t)nvalid];
    else                        g->next_dir = best;
}

/* ----------------------------------------------------------------------------
 * Movimento
 * -------------------------------------------------------------------------- */
/* Anda 1 pixel. Devolve 0 se o passo foi so uma mudanca de modo (interrompe o laco). */
static int pixel(ghost_t *g, const ghost_ctx_t *c)
{
    switch (g->mode) {
    case GM_HOUSE:
        g->y += g->bob_dir;
        if (g->y <= HOUSE_Y_MIN)      { g->y = HOUSE_Y_MIN; g->bob_dir = 1; }
        else if (g->y >= HOUSE_Y_MAX) { g->y = HOUSE_Y_MAX; g->bob_dir = -1; }
        return 1;
    case GM_LEAVING:
        if (g->x < GHOST_HOUSE_X)       g->x++;
        else if (g->x > GHOST_HOUSE_X)  g->x--;
        else if (g->y > GHOST_EXIT_Y)   g->y--;
        else { g->mode = GM_ACTIVE; g->dir = g->next_dir = DIR_LEFT; return 0; }
        return 1;
    case GM_ENTERING:
        if (g->x < GHOST_HOUSE_X)       g->x++;
        else if (g->x > GHOST_HOUSE_X)  g->x--;
        else if (g->y < GHOST_HOUSE_Y)  g->y++;
        else { g->mode = GM_LEAVING; g->frightened = 0; return 0; }
        return 1;
    default:
        break;
    }

    if (mod8(g->x) == 4 && mod8(g->y) == 4) {                  /* centro de um tile */
        int tx = fdiv8(g->x), ty = fdiv8(g->y);
        if (g->mode == GM_EATEN && ty == EATEN_TARGET_Y && (tx == 13 || tx == 14)) { g->mode = GM_ENTERING; return 0; }
        if (g->reverse_pending) { g->dir = opp(g->dir); g->reverse_pending = 0; }
        else                    g->dir = g->next_dir;
        decide_next(g, c, tx + DX[g->dir], ty + DY[g->dir], g->dir);     /* decide a curva do PROXIMO tile */
    }
    g->x += DX[g->dir];
    g->y += DY[g->dir];
    if (g->x < -8)                   g->x += MAZE_WRAP_PERIOD;           /* tunel */
    else if (g->x >= MAZE_PX_W + 8)  g->x -= MAZE_WRAP_PERIOD;
    return 1;
}

void ghost_step(ghost_t *g, const ghost_ctx_t *c)
{
    g->sub += g->speed;
    int n = g->sub >> 8;
    g->sub &= 255;
    for (int i = 0; i < n; i++)
        if (!pixel(g, c)) break;
}
