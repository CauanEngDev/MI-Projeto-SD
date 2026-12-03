#include "pac_input.h"

#include <stdlib.h>

/* Teclado: a tecla pressionada mais recentemente vence; ao soltar, vale outra que siga pressionada.
 * bits[] = { cima, baixo, esquerda, direita }. */
static dir_t keys_dir(pac_intent_t *st, uint32_t held, uint32_t edges, const uint32_t bits[4])
{
    static const dir_t dirs[4] = { DIR_UP, DIR_DOWN, DIR_LEFT, DIR_RIGHT };
    dir_t edge = DIR_NONE;                                  /* tecla pressionada neste quadro */
    for (int i = 0; i < 4; i++)
        if (edges & bits[i]) { st->key_dir = dirs[i]; edge = dirs[i]; }
    if (st->key_dir != DIR_NONE) {
        uint32_t bit = 0;
        for (int i = 0; i < 4; i++) if (dirs[i] == st->key_dir) bit = bits[i];
        if (!(held & bit)) {
            st->key_dir = DIR_NONE;
            for (int i = 0; i < 4; i++) if (held & bits[i]) st->key_dir = dirs[i];
        }
    }
    if (edge != DIR_NONE) return edge;                      /* toque mais curto que um quadro ainda vale */
    return st->key_dir;
}

dir_t pac_input_dir(pac_intent_t *st, const input_t *in, int threshold)
{
    static const uint32_t bits[4] = { INPUT_UP, INPUT_DOWN, INPUT_LEFT, INPUT_RIGHT };
    dir_t kd = keys_dir(st, in->keys, in->key_edges, bits);

    /* Mouse: o movimento acumulado que passa do limiar define a direcao (eixo dominante) */
    dir_t md = DIR_NONE;
    st->acc_x += in->mouse_dx;
    st->acc_y += in->mouse_dy;
    int ax = abs(st->acc_x), ay = abs(st->acc_y);
    if (ax >= threshold || ay >= threshold) {
        md = (ax >= ay) ? (st->acc_x > 0 ? DIR_RIGHT : DIR_LEFT) : (st->acc_y > 0 ? DIR_DOWN : DIR_UP);
        st->acc_x = st->acc_y = 0;
    } else {
        st->acc_x = st->acc_x * 3 / 4;                      /* deriva do mouse decai */
        st->acc_y = st->acc_y * 3 / 4;
    }
    return kd != DIR_NONE ? kd : md;
}

dir_t pac_tilt_dir(pac_tilt_t *st, int x_mg, int y_mg)
{
    int ax = abs(x_mg), ay = abs(y_mg);
    dir_t hx = x_mg >= 0 ? DIR_RIGHT : DIR_LEFT;
    dir_t vy = y_mg >= 0 ? DIR_DOWN : DIR_UP;

    if (st->dir == DIR_NONE) {                              /* nivelado: liga a direcao dominante acima do limiar */
        if (ax >= PAC_TILT_ON_MG || ay >= PAC_TILT_ON_MG) st->dir = (ax >= ay) ? hx : vy;
        return st->dir;
    }
    int horizontal = (st->dir == DIR_LEFT || st->dir == DIR_RIGHT);
    int cur = horizontal ? ax : ay, other = horizontal ? ay : ax;
    dir_t other_dir = horizontal ? vy : hx;
    if (other >= PAC_TILT_ON_MG && other > cur)  st->dir = other_dir;           /* trocou de eixo */
    else if (horizontal && ((st->dir == DIR_RIGHT) != (x_mg >= 0)) && cur >= PAC_TILT_ON_MG) st->dir = hx;   /* inverteu no mesmo eixo */
    else if (!horizontal && ((st->dir == DIR_DOWN) != (y_mg >= 0)) && cur >= PAC_TILT_ON_MG) st->dir = vy;
    else if (cur < PAC_TILT_OFF_MG && other < PAC_TILT_ON_MG) st->dir = DIR_NONE; /* voltou ao nivel */
    return st->dir;
}