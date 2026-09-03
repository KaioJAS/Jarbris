/* test_game — E02: máquina de estados esqueleto (MENU <-> PLAYING).
 * A E09 acrescenta aqui os testes de ghost / hold / next queue. */

#include <stdio.h>

#include "jarbris/game.h"
#include "jarbris/input.h"

static InputState none(void) {
    InputState in = {0};
    return in;
}

int main(void) {
    int fails = 0;
    Game g;

    game_init(&g);
    if (g.state != STATE_MENU) {
        puts("FAIL: game_init deveria começar em STATE_MENU");
        fails++;
    }

    /* NULL input: só avança o tempo, sem transição nem crash. */
    game_update(&g, NULL, 1.0 / 60.0);
    if (g.state != STATE_MENU || g.tick != 1) {
        puts("FAIL: game_update(NULL) não deveria transicionar");
        fails++;
    }

    /* MENU --Enter--> PLAYING */
    InputState in = none();
    in.confirm_pressed = true;
    game_update(&g, &in, 1.0 / 60.0);
    if (g.state != STATE_PLAYING) {
        puts("FAIL: Enter no MENU deveria ir para PLAYING");
        fails++;
    }

    /* PLAYING + Enter: sem efeito */
    in = none();
    in.confirm_pressed = true;
    game_update(&g, &in, 1.0 / 60.0);
    if (g.state != STATE_PLAYING) {
        puts("FAIL: Enter no PLAYING não deveria mudar de estado");
        fails++;
    }

    /* PLAYING --Esc--> MENU */
    in = none();
    in.back_pressed = true;
    game_update(&g, &in, 1.0 / 60.0);
    if (g.state != STATE_MENU) {
        puts("FAIL: Esc no PLAYING deveria voltar para MENU");
        fails++;
    }

    if (fails == 0)
        puts("PASS");
    return fails ? 1 : 0;
}
