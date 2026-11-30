#include <assert.h>
#include <fcntl.h>
#include <linux/input.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "input.h"

static void send_event(int fd, unsigned short type, unsigned short code, int value)
{
    struct input_event ev;
    memset(&ev, 0, sizeof ev);
    ev.type = type;
    ev.code = code;
    ev.value = value;
    assert(write(fd, &ev, sizeof ev) == (ssize_t)sizeof ev);
}

int main(void)
{
    input_t in;
    int keyboard[2];
    int mouse[2];

    input_init(&in);
    assert(pipe(keyboard) == 0);
    assert(pipe(mouse) == 0);
    assert(fcntl(keyboard[0], F_SETFL, O_NONBLOCK) == 0);
    assert(fcntl(mouse[0], F_SETFL, O_NONBLOCK) == 0);

    in.kbd_fd[0] = keyboard[0];
    in.n_kbd = 1;
    in.mouse_fd[0] = mouse[0];
    in.n_mouse = 1;

    send_event(keyboard[1], EV_KEY, KEY_W, 1);
    send_event(keyboard[1], EV_KEY, KEY_A, 1);
    send_event(mouse[1], EV_REL, REL_X, 7);
    send_event(mouse[1], EV_REL, REL_Y, -3);
    send_event(mouse[1], EV_KEY, BTN_LEFT, 1);
    (void)input_poll(&in);

    assert(in.keys & INPUT_FORWARD);
    assert(in.keys & INPUT_LEFT);
    assert(in.mouse_dx == 7 && in.mouse_dy == -3);
    assert(in.mouse_x == INPUT_SCREEN_W / 2 + 7);
    assert(in.mouse_y == INPUT_SCREEN_H / 2 - 3);
    assert(in.button_edges & INPUT_MOUSE_LEFT);

    send_event(keyboard[1], EV_KEY, KEY_W, 0);
    send_event(keyboard[1], EV_KEY, KEY_S, 1);
    (void)input_poll(&in);
    assert(!(in.keys & INPUT_FORWARD));
    assert(in.keys & INPUT_BACKWARD);
    assert(in.mouse_dx == 0 && in.mouse_dy == 0);

    input_close(&in);
    close(keyboard[1]);
    close(mouse[1]);
    puts("doom input test: OK");
    return 0;
}
