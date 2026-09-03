/* test_game — E02: máquina de estados; E04: spawn.
 * A E09 acrescenta aqui os testes de ghost / hold / next queue. */

#include <stdio.h>

#include "jarbris/config.h"
#include "jarbris/game.h"
#include "jarbris/input.h"

static int fails = 0;
#define CHECK(cond, msg)                                                                           \
    do {                                                                                           \
        if (!(cond)) {                                                                             \
            printf("FAIL: %s\n", (msg));                                                           \
            fails++;                                                                               \
        }                                                                                          \
    } while (0)

static InputState none(void) {
    InputState in = {0};
    in.debug_fill = -1;
    return in;
}

int main(void) {
    Game g;

    /* --- E02: máquina de estados --- */
    game_init(&g, 42);
    CHECK(g.state == STATE_MENU, "game_init começa em STATE_MENU");

    game_update(&g, NULL, 1.0 / 60.0);
    CHECK(g.state == STATE_MENU && g.tick == 1, "game_update(NULL) não transiciona");

    InputState in = none();
    in.confirm_pressed = true;
    game_update(&g, &in, 1.0 / 60.0);
    CHECK(g.state == STATE_PLAYING, "Enter no MENU vai para PLAYING");

    /* --- E04: spawn --- */
    CHECK(g.has_active, "ao entrar em PLAYING nasce uma peça");
    CHECK(g.active.rot == ROT_0, "peça nasce em ROT_0");
    CHECK(g.active.col == JB_SPAWN_COL, "peça nasce na coluna de spawn");
    CHECK(g.active.type >= PIECE_I && g.active.type < PIECE_COUNT, "tipo de peça válido");

    /* Demo E04: Enter descarta a atual e traz a próxima, sem sair de PLAYING */
    in = none();
    in.confirm_pressed = true;
    game_update(&g, &in, 1.0 / 60.0); /* descarta */
    InputState idle = none();
    game_update(&g, &idle, 1.0 / 60.0); /* re-spawn */
    CHECK(g.state == STATE_PLAYING, "Enter no PLAYING não muda de estado");
    CHECK(g.has_active, "após descartar, nasce a próxima");

    /* PLAYING --Esc--> MENU */
    in = none();
    in.back_pressed = true;
    game_update(&g, &in, 1.0 / 60.0);
    CHECK(g.state == STATE_MENU, "Esc no PLAYING volta para MENU");

    /* Block out: topo lotado => game_spawn_piece falha */
    game_init(&g, 7);
    for (int r = 0; r < JB_TOTAL_ROWS; ++r)
        for (int c = 0; c < JB_COLS; ++c)
            g.board.cells[r][c] = PIECE_Z;
    CHECK(!game_spawn_piece(&g), "spawn em campo lotado retorna false");
    CHECK(!g.has_active, "block out deixa has_active = false");

    if (fails == 0)
        puts("PASS");
    return fails ? 1 : 0;
}
