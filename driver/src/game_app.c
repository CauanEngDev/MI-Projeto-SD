#include "game_app.h"

#include <stdio.h>

#include "cop_api.h"
#include "game_render.h"
#include "pac_game.h"
#include "pac_input.h"
#include "input.h"

int game_app_run(void *base, input_t *in, perf_t *perf, const game_cfg_t *cfg)
{
    pg_t game;
    game_render_t rend;
    pac_intent_t intent = { DIR_NONE, 0, 0 };
    pac_tilt_t tilt = { DIR_NONE };
    game_view_t view = { SCR_MENU, 0 };
    uint32_t seed = cfg->seed ? cfg->seed : 1u;
    int over_hold = 0;

    pg_init(&game, seed);
    game_render_init(&rend);
    if (cfg->start_in_game) view.screen = SCR_PLAY;

    uint32_t frame = cop_frame_count(base);
    int steps = 1;                                   /* passos de logica deste quadro */
    long n = 0;
    if (perf) perf_start(perf);

    for (;;) {
        if (cfg->max_frames > 0 && n >= cfg->max_frames) return GAME_OK;
        if (perf) perf_frame_begin(perf);

        /* 1. Entrada, o mais tarde possivel (logo apos o vblank anterior) */
        input_poll(in);
        int quit   = (in->key_edges & INPUT_QUIT) != 0;
        int pause  = (in->key_edges & INPUT_PAUSE) != 0;
        int action = (in->key_edges & INPUT_ACTION) || (in->button_edges & INPUT_MOUSE_LEFT);

        /* 2. Fluxo de telas e logica */
        switch (view.screen) {
        case SCR_MENU:
            if (quit) return GAME_OK;
            if (action) {                                            /* nova partida */
                pg_init(&game, seed++);
                intent = (pac_intent_t){ DIR_NONE, 0, 0 };
                tilt = (pac_tilt_t){ DIR_NONE };
                view.screen = SCR_PLAY;
            }
            break;

        case SCR_PLAY: {
            if (quit) {
                view.screen = SCR_MENU;
                break;
            }

            if (pause) {
                view.screen = SCR_PAUSE;
                break;
            }

            dir_t want = pac_input_dir(&intent, in, PAC_MOUSE_THRESH);

            if (cfg->acel && cfg->acel->is_open) {
                int32_t ax = 0, ay = 0, az = 0;

                if (acel_read(cfg->acel, &ax, &ay, &az) == ACEL_OK) {
                    dir_t td = pac_tilt_dir(
                        &tilt,
                        ax * (cfg->tilt_sign_x < 0 ? -1 : 1),
                        ay * (cfg->tilt_sign_y < 0 ? -1 : 1)
                    );

                    if (want == DIR_NONE)
                        want = td;
                }
            }

            for (int s = 0; s < steps; s++)
                pg_step(&game, want);

            if (perf)
                perf_add_steps(perf, steps);

            if (game.state == PG_GAME_OVER || game.state == PG_WON) {
                view.screen = SCR_OVER;
                over_hold = GAME_OVER_HOLD;
            }

            break;
        }

        case SCR_PAUSE:
            if (quit) view.screen = SCR_MENU;
            else if (pause) view.screen = SCR_PLAY;
            break;

        case SCR_OVER:
            if (over_hold > 0) over_hold--;
            if (quit || (over_hold == 0 && action)) view.screen = SCR_MENU;
            break;
        }

        /* 3. Comandos do quadro */
        view.fps = perf ? perf_fps(perf) : 0;
        int rc = game_render_frame(&rend, base, &game, &view);
        if (rc < 0) {
            fprintf(stderr, "erro ao enviar o quadro %ld (codigo %d)\n", n, rc);
            return GAME_ERR_RENDER;
        }
        if (perf) perf_push_done(perf);

        /* 4. HALT + espera da troca de buffer (sincronismo de 60 FPS) */
        uint32_t nf = cop_present(base, frame);
        if (perf) perf_present_done(perf, in->event_time);
        if (nf == 0xFFFFFFFFu) {
            fprintf(stderr, "tempo esgotado esperando o vblank (STATUS=0x%08x)\n", cop_status(base));
            return GAME_ERR_SYNC;
        }
        steps = (int)((nf - frame) & 0xFFFFu);       /* se o video atrasou, repete passos de logica */
        if (steps < 1) steps = 1;
        if (steps > GAME_MAX_CATCHUP) steps = GAME_MAX_CATCHUP;
        frame = nf;
        n++;

        if (cop_has_error(base)) {
            fprintf(stderr, "coprocessador em erro (STATUS=0x%08x)\n", cop_status(base));
            return GAME_ERR_HW;
        }
    }
}
