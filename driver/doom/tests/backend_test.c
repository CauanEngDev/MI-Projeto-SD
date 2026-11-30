#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "COPROC/COPROC.h"

static unsigned palette_writes;
static unsigned rect_x0, rect_y0, rect_x1, rect_y1, rect_color;
static unsigned clear_color;
static unsigned frame_presents;

void *hps_open(void) { return (void *)0x1; }
int hps_close(void *base) { (void)base; return 0; }
int cop_init(void *base) { (void)base; return COP_OK; }
uint32_t cop_frame_count(void *base) { (void)base; return 3; }
int cop_set_palette(void *base, uint32_t sel, uint32_t index, uint32_t rgb)
{
    (void)base;
    assert(sel == 0 && index < DOOM_PAL_COUNT && rgb < 512);
    ++palette_writes;
    return COP_OK;
}
int cop_draw_rect(void *base, uint32_t x0, uint32_t y0,
                  uint32_t x1, uint32_t y1, uint32_t color)
{
    (void)base;
    rect_x0 = x0; rect_y0 = y0; rect_x1 = x1; rect_y1 = y1; rect_color = color;
    return COP_OK;
}
int cop_clear_screen(void *base, uint32_t color)
{
    (void)base;
    clear_color = color;
    return COP_OK;
}
uint32_t cop_present(void *base, uint32_t previous)
{
    (void)base;
    assert(previous == 3);
    ++frame_presents;
    return 4;
}

/* O backend nao deve depender de dispositivos reais neste teste host. */
void input_init(input_t *in) { memset(in, 0, sizeof *in); }
int input_open(input_t *in) { (void)in; return 0; }
int input_poll(input_t *in) { (void)in; return 0; }
void input_close(input_t *in) { (void)in; }

int main(void)
{
    InitSystem();
    assert(palette_writes == DOOM_PAL_COUNT);

    DrawRectangle(10, 20, 1, 5, RED);
    assert(rect_x0 == 10 && rect_y0 == 20 && rect_x1 == 10 && rect_y1 == 24);
    assert(rect_color == COP_COLOR(0, DOOM_PAL_RED));

    DrawRectangle(-2, 0, 4, 1, BLUE);
    assert(rect_x0 == 0 && rect_x1 == 1 && rect_y0 == 0 && rect_y1 == 0);
    assert(rect_color == COP_COLOR(0, DOOM_PAL_BLUE));

    DrawRectangle(0, 0, 1, 1, (Color){115, 20, 27, 255});
    assert(rect_color == COP_COLOR(0, DOOM_PAL_DARK_RED));

    DrawRectangle(319, 239, 2, 2, WHITE);
    assert(rect_x0 == 319 && rect_y0 == 239 && rect_x1 == 319 && rect_y1 == 239);

    ClearBackground(BLACK);
    assert(clear_color == COP_COLOR(0, DOOM_PAL_BLACK));
    EndDrawing();
    assert(frame_presents == 1);

    CloseSystem();
    puts("doom backend test: OK");
    return 0;
}
