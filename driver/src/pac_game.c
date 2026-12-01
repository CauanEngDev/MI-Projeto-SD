#include "pac_game.h"

#include <string.h>

static int fdiv8(int v)        { return v >= 0 ? v / 8 : -((-v + 7) / 8); }
static int pct_speed(int pct)  { return PAC_SPEED_100 * pct / 100; }

/* ----------------------------------------------------------------------------
 * Preparacao de rodada
 * -------------------------------------------------------------------------- */
static void setup_round(pg_t *g, int after_death)
{
    const level_cfg_t *cfg = level_cfg(g->level);
    for (int i = 0; i < GHOST_COUNT; i++) ghost_reset(&g->ghost[i], (ghost_id_t)i);
    pac_respawn(&g->pac);
    g->gmode = GMODE_SCATTER;
    g->gmode_idx = 0;
    g->gmode_timer = cfg->schedule[0];
    g->fright_timer = 0;
    g->fright_chain = 0;
    g->release_timer = 0;
    if (after_death) {                         /* depois de morrer, vale o contador global */
        g->global_mode = 1; g->global_counter = 0; g->elroy_disabled = 1;
    } else {                                   /* fase nova: contadores individuais zerados */
        memset(g->personal, 0, sizeof g->personal);
        g->global_mode = 0; g->global_counter = 0; g->elroy_disabled = 0;
    }
    g->last_dots = g->pac.n_dots_eaten;
    g->last_ener = g->pac.n_ener_eaten;
    g->state = PG_READY;
    g->state_timer = PG_READY_FRAMES;
    g->eaten_ghost = -1;
}

void pg_init(pg_t *g, uint32_t seed)
{
    memset(g, 0, sizeof *g);
    g->rng = seed ? seed : 0x9E3779B9u;
    g->level = 1;
    pac_init(&g->pac, 1);
    g->pac.lives = PAC_START_LIVES;
    setup_round(g, 0);
}

/* ----------------------------------------------------------------------------
 * Saida da casa
 * -------------------------------------------------------------------------- */
static int first_in_house(const pg_t *g)
{
    for (int i = GHOST_PINKY; i < GHOST_COUNT; i++)
        if (g->ghost[i].mode == GM_HOUSE) return i;
    return -1;
}

/* Um ponto (ou energizer) foi comido */
static void on_dot(pg_t *g)
{
    g->release_timer = 0;
    if (g->global_mode) {
        static const int limit[3] = { 7, 17, 32 };
        g->global_counter++;
        for (int k = 0; k < 3; k++) {
            if (g->global_counter == limit[k] && g->ghost[GHOST_PINKY + k].mode == GM_HOUSE)
                ghost_release(&g->ghost[GHOST_PINKY + k]);
        }
        if (g->global_counter >= limit[2]) g->global_mode = 0;      /* os contadores individuais voltam */
    } else {
        int f = first_in_house(g);
        if (f >= 0) g->personal[f - 1]++;
    }
}

static void check_release(pg_t *g, const level_cfg_t *cfg)
{
    g->release_timer++;
    int f = first_in_house(g);
    if (f < 0) return;
    if (g->release_timer >= cfg->house_timer_frames) {              /* ficou sem comer por muito tempo */
        ghost_release(&g->ghost[f]);
        g->release_timer = 0;
        return;
    }
    if (!g->global_mode && g->personal[f - 1] >= cfg->personal_limit[f - 1])
        ghost_release(&g->ghost[f]);
}

/* ----------------------------------------------------------------------------
 * Modos
 * -------------------------------------------------------------------------- */
static void reverse_active(pg_t *g)
{
    for (int i = 0; i < GHOST_COUNT; i++)
        if (g->ghost[i].mode == GM_ACTIVE) g->ghost[i].reverse_pending = 1;
}

void pg_energize(pg_t *g)
{
    const level_cfg_t *cfg = level_cfg(g->level);
    g->ev_energizer = 1;
    g->fright_chain = 0;
    if (cfg->fright_frames <= 0) return;
    g->fright_timer = cfg->fright_frames;
    for (int i = 0; i < GHOST_COUNT; i++) {
        ghost_t *h = &g->ghost[i];
        if (h->mode == GM_ACTIVE) {
            if (!h->frightened) h->reverse_pending = 1;             /* entrar no susto inverte a direcao */
            h->frightened = 1;
        } else if (h->mode == GM_HOUSE || h->mode == GM_LEAVING) {
            h->frightened = 1;
        }
    }
}

static void end_fright(pg_t *g)
{
    g->fright_timer = 0;
    for (int i = 0; i < GHOST_COUNT; i++) g->ghost[i].frightened = 0;     /* sair do susto nao inverte */
}

int pg_flashing(const pg_t *g)
{
    const level_cfg_t *cfg = level_cfg(g->level);
    return g->fright_timer > 0 && g->fright_timer <= cfg->fright_flashes * PG_FLASH_FRAMES_EACH;
}

/* ----------------------------------------------------------------------------
 * Fantasmas: velocidade e contexto
 * -------------------------------------------------------------------------- */
static int elroy_level(const pg_t *g, const level_cfg_t *cfg)
{
    if (g->elroy_disabled) return 0;
    if (g->pac.dots_left <= cfg->elroy2_dots) return 2;
    if (g->pac.dots_left <= cfg->elroy1_dots) return 1;
    return 0;
}

static int ghost_speed(const level_cfg_t *cfg, const ghost_t *h, int elroy)
{
    int pct;
    switch (h->mode) {
    case GM_HOUSE:                    pct = PG_HOUSE_PCT; break;
    case GM_LEAVING:                  pct = cfg->ghost_pct; break;
    case GM_EATEN: case GM_ENTERING:  pct = PG_EYES_PCT; break;
    default:
        if (ghost_in_tunnel(h))                              pct = cfg->ghost_tunnel_pct;
        else if (h->frightened)                              pct = cfg->ghost_fright_pct;
        else if (h->id == GHOST_BLINKY && elroy == 2)        pct = cfg->elroy2_pct;
        else if (h->id == GHOST_BLINKY && elroy == 1)        pct = cfg->elroy1_pct;
        else                                                 pct = cfg->ghost_pct;
        break;
    }
    return pct_speed(pct);
}

/* ----------------------------------------------------------------------------
 * Colisoes (no mesmo tile)
 * -------------------------------------------------------------------------- */
static void collisions(pg_t *g)
{
    int ptx = fdiv8(g->pac.x), pty = fdiv8(g->pac.y);
    static const int score_chain[4] = { 200, 400, 800, 1600 };
    for (int i = 0; i < GHOST_COUNT; i++) {
        ghost_t *h = &g->ghost[i];
        if (h->mode != GM_ACTIVE || ghost_tile_x(h) != ptx || ghost_tile_y(h) != pty) continue;
        if (h->frightened) {                                        /* Pac-Man come o fantasma */
            int sc = score_chain[g->fright_chain < 3 ? g->fright_chain : 3];
            g->fright_chain++;
            g->pac.score += sc;
            h->mode = GM_EATEN;
            h->frightened = 0;
            h->reverse_pending = 0;
            g->ev_ghost_eaten = i + 1;
            g->ev_ghost_score = sc;
            g->eaten_ghost = i;
            g->state = PG_GHOST_EATEN;
            g->state_timer = PG_EAT_FREEZE_FRAMES;
            return;
        }
        if (!g->invincible) {                                       /* o fantasma pega o Pac-Man */
            g->state = PG_DYING;
            g->state_timer = PG_DEATH_FRAMES;
            g->ev_died = 1;
            return;
        }
    }
}

/* ----------------------------------------------------------------------------
 * Passo
 * -------------------------------------------------------------------------- */
static void do_playing(pg_t *g, dir_t want)
{
    const level_cfg_t *cfg = level_cfg(g->level);

    /* 1. Relogio dos modos: o susto pausa scatter/chase */
    if (g->fright_timer > 0) {
        if (--g->fright_timer == 0) end_fright(g);
    } else if (g->gmode_timer > 0) {
        if (--g->gmode_timer == 0 && g->gmode_idx < 7) {
            g->gmode_idx++;
            g->gmode = (gmode_t)(g->gmode_idx & 1);
            g->gmode_timer = cfg->schedule[g->gmode_idx];
            reverse_active(g);                                      /* trocar de modo inverte os fantasmas */
            g->ev_mode_switch = 1;
        }
    }
    if (g->elroy_disabled && g->ghost[GHOST_CLYDE].mode != GM_HOUSE) g->elroy_disabled = 0;

    /* 2. Pac-Man */
    g->pac.speed = pct_speed(g->fright_timer > 0 ? cfg->pac_fright_pct : cfg->pac_pct);
    pac_step(&g->pac, want);

    int nd = g->pac.n_dots_eaten - g->last_dots, ne = g->pac.n_ener_eaten - g->last_ener;
    g->last_dots = g->pac.n_dots_eaten;
    g->last_ener = g->pac.n_ener_eaten;
    for (int k = 0; k < nd + ne; k++) on_dot(g);
    if (ne > 0) pg_energize(g);

    if (g->pac.dots_left == 0) {
        g->state = PG_LEVEL_DONE;
        g->state_timer = PG_LEVEL_DONE_FRAMES;
        g->ev_level_done = 1;
        return;
    }

    /* 3. Casa e fantasmas */
    check_release(g, cfg);
    int elroy = elroy_level(g, cfg);
    ghost_ctx_t c;
    c.pac_tx = fdiv8(g->pac.x); c.pac_ty = fdiv8(g->pac.y); c.pac_dir = g->pac.dir;
    c.blinky_tx = ghost_tile_x(&g->ghost[GHOST_BLINKY]); c.blinky_ty = ghost_tile_y(&g->ghost[GHOST_BLINKY]);
    c.gmode = g->gmode; c.elroy = elroy; c.rng = &g->rng;
    for (int i = 0; i < GHOST_COUNT; i++) {
        g->ghost[i].speed = ghost_speed(cfg, &g->ghost[i], elroy);
        ghost_step(&g->ghost[i], &c);
    }

    /* 4. Colisoes */
    collisions(g);
}

void pg_step(pg_t *g, dir_t want)
{
    g->ev_ghost_eaten = g->ev_ghost_score = g->ev_died = g->ev_energizer = g->ev_level_done = g->ev_mode_switch = 0;
    switch (g->state) {
    case PG_READY:
        if (--g->state_timer <= 0) g->state = PG_PLAYING;
        break;
    case PG_GHOST_EATEN:
        if (--g->state_timer <= 0) { g->state = PG_PLAYING; g->eaten_ghost = -1; }
        break;
    case PG_DYING:
        if (--g->state_timer <= 0) {
            if (--g->pac.lives <= 0) g->state = PG_GAME_OVER;
            else setup_round(g, 1);
        }
        break;
    case PG_LEVEL_DONE:
        if (--g->state_timer <= 0) {
            if (g->level >= LEVEL_MAX) { g->state = PG_WON; break; }
            g->level++;
            pac_new_level(&g->pac, g->level);
            setup_round(g, 0);
        }
        break;
    case PG_PLAYING:
        do_playing(g, want);
        break;
    default:                                           /* PG_GAME_OVER, PG_WON */
        break;
    }
}
