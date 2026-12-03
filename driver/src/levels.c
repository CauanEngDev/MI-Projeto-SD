#include "levels.h"

#define S(sec)   ((sec) * 60)

static const level_cfg_t cfg[LEVEL_MAX] = {
    /* nivel 1 */
    { .pac_pct = 80, .pac_fright_pct = 90, .ghost_pct = 75, .ghost_tunnel_pct = 40, .ghost_fright_pct = 50,
      .elroy1_dots = 20, .elroy1_pct = 80, .elroy2_dots = 10, .elroy2_pct = 85,
      .fright_frames = S(6), .fright_flashes = 5,
      .schedule = { S(7), S(20), S(7), S(20), S(5), S(20), S(5), LEVEL_INDEFINITE },
      .personal_limit = { 0, 30, 60 }, .house_timer_frames = S(4) },
    /* nivel 2 (faixa 2 a 4 do original) */
    { .pac_pct = 90, .pac_fright_pct = 95, .ghost_pct = 85, .ghost_tunnel_pct = 45, .ghost_fright_pct = 55,
      .elroy1_dots = 30, .elroy1_pct = 90, .elroy2_dots = 15, .elroy2_pct = 95,
      .fright_frames = S(5), .fright_flashes = 5,
      .schedule = { S(7), S(20), S(7), S(20), S(5), 1033 * 60, 1, LEVEL_INDEFINITE },
      .personal_limit = { 0, 0, 50 }, .house_timer_frames = S(4) },
    /* nivel 3 (faixa 2 a 4 do original; mesmo ritmo de scatter/chase, fantasmas liberados na hora) */
    { .pac_pct = 90, .pac_fright_pct = 95, .ghost_pct = 85, .ghost_tunnel_pct = 45, .ghost_fright_pct = 55,
      .elroy1_dots = 40, .elroy1_pct = 90, .elroy2_dots = 20, .elroy2_pct = 95,
      .fright_frames = S(4), .fright_flashes = 5,
      .schedule = { S(7), S(20), S(7), S(20), S(5), 1033 * 60, 1, LEVEL_INDEFINITE },
      .personal_limit = { 0, 0, 0 }, .house_timer_frames = S(4) },
};

const level_cfg_t *level_cfg(int level)
{
    if (level < 1) level = 1;
    if (level > LEVEL_MAX) level = LEVEL_MAX;
    return &cfg[level - 1];
}
