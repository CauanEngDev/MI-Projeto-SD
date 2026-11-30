#ifndef DOOM_COPROC_BACKEND_H
#define DOOM_COPROC_BACKEND_H

/*
 * Backend do Doom para o coprocessador grafico da DE1-SoC.
 *
 * Este arquivo adapta a API esperada pelo raycaster original a API Assembly
 * do projeto MI-Projeto-SD. Toda escrita grafica passa por cop_api.h; nao ha
 * framebuffer acessado diretamente pelo ARM.
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "cop_api.h"
#include "input.h"

#define screenWidth  COP_SCREEN_W
#define screenHeight COP_SCREEN_H
#define PI 3.14159265358979323846

/* Codigos logicos usados pelo basis.h. Nao sao codigos evdev. */
#define KEY_W 'W'
#define KEY_A 'A'
#define KEY_S 'S'
#define KEY_D 'D'
#define MOUSE_LEFT_BUTTON 0

typedef struct {
    float x;
    float y;
} Vector2;

typedef struct {
    unsigned char r;
    unsigned char g;
    unsigned char b;
    unsigned char a;
} Color;

/* Mesmas cores RGB utilizadas pelo Raylib no codigo original. */
#define RED     ((Color){230,  41,  55, 255})
#define GREEN   ((Color){  0, 228,  48, 255})
#define BLUE    ((Color){  0, 121, 241, 255})
#define WHITE   ((Color){255, 255, 255, 255})
#define BLACK   ((Color){  0,   0,   0, 255})
#define PURPLE  ((Color){200, 122, 255, 255})
#define YELLOW  ((Color){253, 249,   0, 255})

/*
 * Paleta 0:
 *   0 preto, 1 vermelho, 2 verde, 3 azul, 4 branco, 5 roxo, 6 amarelo;
 *   7..11 sao as cinco cores sombreadas pelo algoritmo do Doom.
 * O rasterizador recebe {palette_sel, indice}, nao RGB direto.
 */
enum {
    DOOM_PAL_BLACK = 0,
    DOOM_PAL_RED,
    DOOM_PAL_GREEN,
    DOOM_PAL_BLUE,
    DOOM_PAL_WHITE,
    DOOM_PAL_PURPLE,
    DOOM_PAL_YELLOW,
    DOOM_PAL_DARK_RED,
    DOOM_PAL_DARK_GREEN,
    DOOM_PAL_DARK_BLUE,
    DOOM_PAL_DARK_WHITE,
    DOOM_PAL_DARK_YELLOW,
    DOOM_PAL_COUNT
};

static const Color doom_palette_colors[DOOM_PAL_COUNT] = {
    {  0,   0,   0, 255},
    {230,  41,  55, 255},
    {  0, 228,  48, 255},
    {  0, 121, 241, 255},
    {255, 255, 255, 255},
    {200, 122, 255, 255},
    {253, 249,   0, 255},
    {115,  20,  27, 255},
    {  0, 114,  24, 255},
    {  0,  60, 120, 255},
    {127, 127, 127, 255},
    {126, 124,   0, 255}
};

static void *doom_cop_base;
static input_t doom_input;
static uint32_t doom_frame_count;
static bool doom_input_ready;
static bool doom_backend_error;
static int doom_last_score = -1;

static unsigned doom_color_index(Color color)
{
    unsigned best_index = DOOM_PAL_BLACK;
    unsigned best_distance = UINT32_MAX;
    unsigned qr = (unsigned)color.r >> 5;
    unsigned qg = (unsigned)color.g >> 5;
    unsigned qb = (unsigned)color.b >> 5;

    for (unsigned i = 0; i < DOOM_PAL_COUNT; ++i) {
        unsigned pr = (unsigned)doom_palette_colors[i].r >> 5;
        unsigned pg = (unsigned)doom_palette_colors[i].g >> 5;
        unsigned pb = (unsigned)doom_palette_colors[i].b >> 5;
        int dr = (int)qr - (int)pr;
        int dg = (int)qg - (int)pg;
        int db = (int)qb - (int)pb;
        unsigned distance = (unsigned)(dr * dr + dg * dg + db * db);
        if (distance < best_distance) {
            best_distance = distance;
            best_index = i;
        }
    }
    return best_index;
}

static uint32_t doom_color(Color color)
{
    return COP_COLOR(0, doom_color_index(color));
}

static void doom_backend_fail(const char *operation, int result)
{
    fprintf(stderr, "Doom/COPROC: %s falhou (codigo %d).\n", operation, result);
    doom_backend_error = true;
}

/* Inicializa MMIO, coprocessador, paleta e dispositivos de entrada. */
static void InitSystem(void)
{
    int result;

    doom_backend_error = false;
    doom_input_ready = false;
    doom_cop_base = hps_open();
    if (!doom_cop_base) {
        fprintf(stderr, "Doom/COPROC: nao foi possivel mapear a ponte Lightweight.\n");
        exit(EXIT_FAILURE);
    }

    result = cop_init(doom_cop_base);
    if (result != COP_OK) {
        doom_backend_fail("cop_init (verifique ID, PLL e bitstream)", result);
        hps_close(doom_cop_base);
        doom_cop_base = NULL;
        exit(EXIT_FAILURE);
    }

    for (uint32_t i = 0; i < DOOM_PAL_COUNT; ++i) {
        const Color c = doom_palette_colors[i];
        result = cop_set_palette(doom_cop_base, 0, i,
                                 COP_RGB(c.r >> 5, c.g >> 5, c.b >> 5));
        if (result != COP_OK) {
            doom_backend_fail("cop_set_palette", result);
            hps_close(doom_cop_base);
            doom_cop_base = NULL;
            exit(EXIT_FAILURE);
        }
    }

    input_init(&doom_input);
    int opened = input_open(&doom_input);
    doom_input_ready = true;
    if (opened == 0)
        fprintf(stderr, "Doom/COPROC: nenhum teclado/mouse evdev foi aberto; entrada indisponivel.\n");
    else
        fprintf(stderr, "Doom/COPROC: %d dispositivo(s) de entrada aberto(s).\n", opened);

    doom_frame_count = cop_frame_count(doom_cop_base);
    printf("Doom/COPROC: coprocessador inicializado; framebuffer %ux%u.\n",
           (unsigned)COP_SCREEN_W, (unsigned)COP_SCREEN_H);
}

/* A API grafica recebe retangulos preenchidos, com coordenadas inclusivas. */
static void DrawRectangle(int x, int y, int width, int height, Color color)
{
    if (!doom_cop_base || doom_backend_error || width <= 0 || height <= 0)
        return;

    int x0 = x;
    int y0 = y;
    int x1 = x + width - 1;
    int y1 = y + height - 1;

    /* Recorta antes da conversao para unsigned exigida pela API Assembly. */
    if (x1 < 0 || y1 < 0 || x0 >= (int)COP_SCREEN_W || y0 >= (int)COP_SCREEN_H)
        return;
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 >= (int)COP_SCREEN_W) x1 = (int)COP_SCREEN_W - 1;
    if (y1 >= (int)COP_SCREEN_H) y1 = (int)COP_SCREEN_H - 1;

    int result = cop_draw_rect(doom_cop_base,
                               (uint32_t)x0, (uint32_t)y0,
                               (uint32_t)x1, (uint32_t)y1,
                               doom_color(color));
    if (result != COP_OK)
        doom_backend_fail("cop_draw_rect", result);
}

static void ClearBackground(Color color)
{
    if (!doom_cop_base || doom_backend_error)
        return;
    int result = cop_clear_screen(doom_cop_base, doom_color(color));
    if (result != COP_OK)
        doom_backend_fail("cop_clear_screen", result);
}

/* BeginDrawing/EndDrawing preservam o ciclo de quadro esperado pelo Doom. */
static void BeginDrawing(void) { }

static void EndDrawing(void)
{
    if (!doom_cop_base || doom_backend_error)
        return;

    uint32_t next_frame = cop_present(doom_cop_base, doom_frame_count);
    if (next_frame == UINT32_MAX)
        doom_backend_fail("cop_present (fila/timeout)", COP_ERR_TIMEOUT);
    else
        doom_frame_count = next_frame;
}

/* WindowShouldClose e chamado uma vez no inicio de cada iteracao do jogo. */
static bool WindowShouldClose(void)
{
    if (doom_backend_error)
        return true;
    if (!doom_input_ready)
        return false;

    (void)input_poll(&doom_input);
    return (doom_input.keys & INPUT_QUIT) != 0;
}

static bool IsKeyDown(int key)
{
    switch (key) {
    case KEY_W: return (doom_input.keys & INPUT_FORWARD) != 0;
    case KEY_S: return (doom_input.keys & INPUT_BACKWARD) != 0;
    case KEY_A: return (doom_input.keys & INPUT_LEFT) != 0;
    case KEY_D: return (doom_input.keys & INPUT_RIGHT) != 0;
    default: return false;
    }
}

static Vector2 GetMouseDelta(void)
{
    return (Vector2){ (float)doom_input.mouse_dx, (float)doom_input.mouse_dy };
}

static bool IsMouseButtonPressed(int button)
{
    return button == MOUSE_LEFT_BUTTON &&
           (doom_input.button_edges & INPUT_MOUSE_LEFT) != 0;
}

/* O backend mantem o placar no console serial enquanto a HUD nao e portada. */
static void DrawScoreboard(int *enemies_killed)
{
    if (enemies_killed && *enemies_killed != doom_last_score) {
        doom_last_score = *enemies_killed;
        printf("Inimigos eliminados: %d\n", doom_last_score);
        fflush(stdout);
    }
}

static void GameOverMessage(void)
{
    printf("Game Over. Inimigos eliminados: %d\n", doom_last_score < 0 ? 0 : doom_last_score);
}

static void CloseSystem(void)
{
    if (doom_input_ready) {
        input_close(&doom_input);
        doom_input_ready = false;
    }
    if (doom_cop_base) {
        (void)hps_close(doom_cop_base);
        doom_cop_base = NULL;
    }
}

#endif /* DOOM_COPROC_BACKEND_H */
