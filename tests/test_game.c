/* test_game — E02: máquina de estados; E04: spawn; E07: STATE_LINE_CLEAR.
 * A E09 acrescenta aqui os testes de ghost / hold / next queue. */

#include <stdio.h>

#include "jarbris/board.h"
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

    /* --- E07: STATE_LINE_CLEAR --- */
    {
        game_init(&g, 3);
        g.state = STATE_PLAYING;
        board_clear(&g.board);
        for (int c = 0; c < JB_COLS; ++c)
            if (c != 4 && c != 5)
                board_set(&g.board, JB_TOTAL_ROWS - 1, c, PIECE_L);
        /* O apoiado no chão de verdade (mesma posição de setup_grounded_o do
         * test_lock.c), completando a última linha (cols 4 e 5) ao travar. */
        g.active = (ActivePiece){.type = PIECE_O, .rot = ROT_0, .row = JB_TOTAL_ROWS - 2, .col = 3};
        g.has_active = true;
        g.level = 1;

        int locked_at = -1;
        for (int t = 1; t <= 40 && locked_at < 0; ++t) {
            InputState idle = none();
            game_update(&g, &idle, 1.0 / 60.0);
            if (g.state == STATE_LINE_CLEAR)
                locked_at = t;
        }
        CHECK(locked_at > 0, "A07.1 lock completa a linha => STATE_LINE_CLEAR no mesmo tick");
        CHECK(g.clear.count == 1 && g.clear.rows[0] == JB_TOTAL_ROWS - 1, "última linha marcada");
        CHECK(board_get(&g.board, JB_TOTAL_ROWS - 1, 0) != PIECE_NONE,
              "a linha ainda existe durante a animação (corte só no fim, E07 T07.5)");

        /* A07.7: input de movimento não tem efeito nenhum durante a animação. */
        InputState mv = none();
        mv.move_left_pressed = true;
        ActivePiece before = g.active;
        game_update(&g, &mv, 1.0 / 60.0);
        CHECK(g.active.col == before.col, "A07.7 movimento ignorado durante STATE_LINE_CLEAR");

        int clear_ticks = 1; /* já consumiu 1 tick acima */
        while (g.state == STATE_LINE_CLEAR && clear_ticks < 60) {
            InputState idle = none();
            game_update(&g, &idle, 1.0 / 60.0);
            clear_ticks++;
        }
        CHECK(g.state == STATE_PLAYING, "volta a PLAYING depois da animação");
        CHECK(g.has_active, "próxima peça nasce sozinha depois do clear");
        CHECK(board_get(&g.board, JB_TOTAL_ROWS - 1, 0) == PIECE_NONE,
              "A07.9 linha realmente sumiu");
        CHECK(clear_ticks >= 15 && clear_ticks <= 22,
              "A07.6 animação dura ~JB_CLEAR_ANIM_SEC (0.3s ~ 18 ticks), sem travar o loop");
    }

    if (fails == 0)
        puts("PASS");
    return fails ? 1 : 0;
}
