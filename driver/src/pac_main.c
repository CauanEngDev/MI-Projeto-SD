#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include "acel.h"
#include "cop_api.h"
#include "game_app.h"
#include "game_render.h"
#include "input.h"
#include "perf.h"

static void usage(const char *p)
{
    fprintf(stderr,
        "uso: %s [opcoes]\n"
        "  --start         pula o menu e comeca a partida\n"
        "  --frames N      termina apos N quadros (padrao: ate sair pelo menu)\n"
        "  --perf ARQ.csv  grava a medicao de desempenho, um registro por segundo\n"
        "  --tilt          usa a inclinacao da placa (acelerometro) como controle extra do Pac-Man\n"
        "  --i2c DEV       barramento do ADXL345 (padrao: procura /dev/i2c-0..3)\n"
        "  --flip-x        inverte o sentido da inclinacao em x\n"
        "  --flip-y        inverte o sentido da inclinacao em y\n"
        "  --kbd PATH      teclado (padrao: detecta em /proc/bus/input/devices)\n"
        "  --mouse PATH    mouse (padrao: detecta)\n"
        "controles: setas ou WASD, ou movimento do mouse; P pausa; Enter, espaco ou clique\n"
        "           confirmam; ESC volta ao menu (e sai, se ja estiver no menu)\n", p);
}

int main(int argc, char **argv)
{
    game_cfg_t cfg = { .tilt_sign_x = 1, .tilt_sign_y = 1 };
    const char *csv = NULL, *kbd = NULL, *mouse = NULL, *i2c = NULL;
    int use_tilt = 0;

    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--frames") && i + 1 < argc)      cfg.max_frames = atol(argv[++i]);
        else if (!strcmp(argv[i], "--start"))                  cfg.start_in_game = 1;
        else if (!strcmp(argv[i], "--perf") && i + 1 < argc)   csv = argv[++i];
        else if (!strcmp(argv[i], "--tilt"))                   use_tilt = 1;
        else if (!strcmp(argv[i], "--i2c") && i + 1 < argc)    i2c = argv[++i];
        else if (!strcmp(argv[i], "--flip-x"))                 cfg.tilt_sign_x = -1;
        else if (!strcmp(argv[i], "--flip-y"))                 cfg.tilt_sign_y = -1;
        else if (!strcmp(argv[i], "--kbd") && i + 1 < argc)    kbd = argv[++i];
        else if (!strcmp(argv[i], "--mouse") && i + 1 < argc)  mouse = argv[++i];
        else { usage(argv[0]); return 2; }
    }
    cfg.seed = (uint32_t)time(NULL) ^ ((uint32_t)getpid() << 16);

    /* Ponte lightweight e coprocessador */
    void *base = hps_open();
    if (!base) { fprintf(stderr, "hps_open falhou (precisa de root para acessar /dev/mem)\n"); return 1; }
    volatile uint32_t *regs = (volatile uint32_t *)base;

    printf("CMD:    0x%08X\n", regs[0]);
    printf("STATUS: 0x%08X\n", regs[1]);
    printf("CTRL:   0x%08X\n", regs[2]);
    printf("ID:     0x%08X\n", regs[3]);
    int rc = cop_init(base);
    if (rc == -1)      fprintf(stderr, "ID do coprocessador diferente de 0xC0DE0001: confira a ponte e o bitstream\n");
    else if (rc == -2) fprintf(stderr, "o coprocessador nao ficou pronto (PLL do VGA nao travou?)\n");
    if (rc != 0) { hps_close(base); return 1; }

    rc = game_load_assets(base);
    if (rc < 0) { fprintf(stderr, "falha ao carregar os recursos (codigo %d)\n", rc); hps_close(base); return 1; }

    /* Entradas: teclado e mouse; a inclinacao e opcional */
    input_t in;
    input_init(&in);
    int n = (kbd || mouse) ? input_open_paths(&in, kbd, mouse) : input_open(&in);
    if (n == 0) fprintf(stderr, "aviso: nenhum teclado/mouse aberto (permissao em /dev/input?)\n");

    acel_t ac;
    memset(&ac, 0, sizeof ac);
    ac.fd = -1;
    if (use_tilt) {
        int ar = acel_open(&ac, i2c);
        if (ar == ACEL_OK) cfg.acel = &ac;
        else fprintf(stderr, "aviso: acelerometro indisponivel (codigo %d); seguindo sem inclinacao\n", ar);
    }

    perf_t perf;
    if (perf_init(&perf, csv) < 0) { fprintf(stderr, "aviso: nao consegui abrir %s; seguindo sem CSV\n", csv ? csv : "(nulo)"); perf_init(&perf, NULL); }

    rc = game_app_run(base, &in, &perf, &cfg);
    perf_summary(&perf, stdout);

    perf_close(&perf);
    acel_close(&ac);
    input_close(&in);
    hps_close(base);
    return rc == GAME_OK ? 0 : 1;
}
