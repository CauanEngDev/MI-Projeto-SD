/* ============================================================================
 * levels.h - Dificuldade por fase (fantasmas, velocidades, tempos)
 *
 * Valores do Pac-Man Dossier (J. Pittman). As faixas de nivel do original sao
 * 1, 2 a 4, 5 a 20 e 21+; o jogo tem 3 fases e usa as tres primeiras linhas
 * (nivel 1, nivel 2 e nivel 3). Tempos em quadros de 1/60 s.
 * CONFERIR contra a fonte antes de usar como valor definitivo.
 * ========================================================================== */
#ifndef PAC_LEVELS_H
#define PAC_LEVELS_H

#define LEVEL_MAX            3
#define LEVEL_INDEFINITE    (-1)       /* duracao sem fim (ultimo trecho de chase) */

typedef struct {
    /* velocidades, em % da velocidade maxima (75,75 px/s) */
    int pac_pct, pac_fright_pct;
    int ghost_pct, ghost_tunnel_pct, ghost_fright_pct;
    int elroy1_dots, elroy1_pct, elroy2_dots, elroy2_pct;
    /* modo assustado */
    int fright_frames, fright_flashes;
    /* alternancia scatter, chase, scatter, chase, ... (4 scatter + 4 chase) */
    int schedule[8];
    /* saida da casa dos fantasmas: dots comidos ate liberar Pinky, Inky e Clyde */
    int personal_limit[3];
    int house_timer_frames;            /* sem comer por este tempo: libera o proximo */
} level_cfg_t;

/* Configuracao da fase (1..LEVEL_MAX; fora da faixa usa o mais proximo). */
const level_cfg_t *level_cfg(int level);

#endif /* PAC_LEVELS_H */
