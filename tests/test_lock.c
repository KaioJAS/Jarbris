/* test_lock — E05: gravidade, lock delay e move reset. */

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

static const double DT = 1.0 / 60.0;

static InputState idle(void) {
    InputState in = {0};
    in.debug_fill = -1;
    in.last_scancode_pressed = -1;
    return in;
}

/* O piece apoiado no chão: caixa cols 1-2 (campo 5-6), linhas 0-1 (campo 22-23). */
static void setup_grounded_o(Game *g) {
    game_init(g, 1);
    g->state = STATE_PLAYING;
    board_clear(&g->board);
    g->active = (ActivePiece){.type = PIECE_O, .rot = ROT_0, .row = JB_TOTAL_ROWS - 2, .col = 4};
    g->has_active = true;
    g->gravity_accum = 0.0;
    g->lock = (LockState){0};
    g->level = 1;
}

int main(void) {
    /* T6 — peça apoiada trava após ~30 ticks (0.5 s) */
    {
        Game g;
        setup_grounded_o(&g);
        int locked_at = -1;
        for (int t = 1; t <= 45; ++t) {
            InputState in = idle();
            game_update(&g, &in, DT);
            if (!g.has_active) {
                locked_at = t;
                break;
            }
        }
        CHECK(locked_at == 30 || locked_at == 31, "T6 trava em ~30 ticks");
        CHECK(g.board.cells[JB_TOTAL_ROWS - 2][5] == PIECE_O &&
                  g.board.cells[JB_TOTAL_ROWS - 1][6] == PIECE_O,
              "T6 as 4 células gravadas com PIECE_O");
    }

    /* T7 — mover perto do fim adianta o lock em mais ~30 ticks */
    {
        Game g;
        setup_grounded_o(&g);
        for (int t = 0; t < 29; ++t) {
            InputState in = idle();
            game_update(&g, &in, DT);
        }
        CHECK(g.has_active, "T7 ainda ativa no tick 29");

        InputState mv = idle();
        mv.held[ACT_LEFT] = true;
        mv.pressed[ACT_LEFT] = true;
        game_update(&g, &mv, DT); /* reset: timer=0, +1 incremento neste tick */
        CHECK(g.lock.lock_resets == 1, "T7 move contou como reset");
        CHECK(g.lock.lock_timer < 0.05, "T7 move zerou o timer");

        int ticks_after_reset = 1; /* o tick do move já contou 1 incremento */
        while (g.has_active && ticks_after_reset < 90) {
            InputState in = idle();
            game_update(&g, &in, DT);
            ticks_after_reset++;
        }
        CHECK(ticks_after_reset >= 29 && ticks_after_reset <= 32,
              "T7 trava ~30 ticks depois do reset (não ~30 do início)");
    }

    /* T8 — 15 resets funcionam; o 16º é ignorado (peça trava mesmo movendo) */
    {
        Game g;
        setup_grounded_o(&g);
        int locked_at = -1;
        for (int t = 1; t <= 400; ++t) {
            InputState mv = idle();
            if (t % 2) {
                mv.held[ACT_LEFT] = true;
                mv.pressed[ACT_LEFT] = true;
            } else {
                mv.held[ACT_RIGHT] = true;
                mv.pressed[ACT_RIGHT] = true;
            }
            game_update(&g, &mv, DT);
            if (!g.has_active) {
                locked_at = t;
                break;
            }
        }
        CHECK(locked_at > 0 && locked_at < 100, "T8 trava apesar de mover todo tick");
        CHECK(g.lock.lock_resets == JB_LOCK_RESET_LIMIT, "T8 lock_resets travado em 15");
    }

    /* T9 — descer zera o timer mas NÃO os resets */
    {
        Game g;
        game_init(&g, 1);
        g.state = STATE_PLAYING;
        board_clear(&g.board);
        g.active = (ActivePiece){.type = PIECE_O, .rot = ROT_0, .row = 12, .col = 4};
        g.has_active = true;
        g.level = 1; /* delay 1 s: a gravidade não dispara em 1 tick */
        g.gravity_accum = 0.0;
        g.lock = (LockState){.grounded = true, .lock_timer = 0.3, .lock_resets = 7};

        InputState in = idle();
        game_update(&g, &in, DT);
        CHECK(!g.lock.grounded, "T9 peça que pode cair deixa de estar grounded");
        CHECK(g.lock.lock_timer == 0.0, "T9 timer zerado");
        CHECK(g.lock.lock_resets == 7, "T9 resets NÃO são zerados");
    }

    /* T11 (A05.8) — soft drop acelera; soltar volta ao normal */
    {
        Game g;
        game_init(&g, 1);
        g.state = STATE_PLAYING;
        board_clear(&g.board);
        g.active = (ActivePiece){.type = PIECE_O, .rot = ROT_0, .row = 0, .col = 4};
        g.has_active = true;
        g.level = 1; /* natural: ~60 ticks/linha */
        g.gravity_accum = 0.0;
        g.lock = (LockState){0};

        InputState sd = idle();
        sd.held[ACT_SOFT_DROP] = true;
        int r0 = g.active.row, ticks = 0;
        while (g.active.row == r0 && ticks < 60) {
            game_update(&g, &sd, DT);
            ticks++;
        }
        CHECK(ticks < 10, "T11 com soft drop a peça desce em poucos ticks");

        /* soltar: volta ao ritmo natural (nenhuma queda em 10 ticks a nível 1) */
        int r1 = g.active.row;
        for (int t = 0; t < 10; ++t) {
            InputState in = idle();
            game_update(&g, &in, DT);
        }
        CHECK(g.active.row == r1, "T11 sem soft drop a peça não desce em 10 ticks (nível 1)");
    }

    /* T10 — board_lock_piece grava as 4 células com o tipo certo */
    {
        Board b;
        board_clear(&b);
        ActivePiece p = {.type = PIECE_T, .rot = ROT_0, .row = 10, .col = 3};
        board_lock_piece(&b, &p);
        /* T ROT_0: (0,1),(1,0),(1,1),(1,2) => (10,4),(11,3),(11,4),(11,5) */
        CHECK(b.cells[10][4] == PIECE_T, "T10 topo do T");
        CHECK(b.cells[11][3] == PIECE_T && b.cells[11][4] == PIECE_T && b.cells[11][5] == PIECE_T,
              "T10 linha plana do T");
        CHECK(b.cells[10][3] == PIECE_NONE && b.cells[12][4] == PIECE_NONE,
              "T10 células vizinhas intactas");
    }

    if (fails == 0)
        puts("PASS");
    return fails ? 1 : 0;
}
