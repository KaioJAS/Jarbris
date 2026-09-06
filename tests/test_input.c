/* test_input — E10: DAS, ARR, troca de direção, last-key-wins.
 * ShiftState/resolve_shift_direction/shift_update vivem em game.c (precisam
 * de Board/try_shift pra saber se um movimento é válido) — ver
 * especificacoes-jarbris/E10-plano-tecnico.md, "Onde os testes vivem". */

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
    in.last_scancode_pressed = -1;
    return in;
}

/* Sobe um Game em STATE_PLAYING com uma peça O em campo vazio na posição de
 * spawn — mesma peça/posição usada nos testes de hard drop da E09, pra ter
 * espaço de sobra dos dois lados e nenhuma ambiguidade de forma. */
static void setup(Game *g, uint64_t seed) {
    game_init(g, seed);
    g->state = STATE_PLAYING;
    board_clear(&g->board);
    g->active =
        (ActivePiece){.type = PIECE_O, .rot = ROT_0, .row = JB_SPAWN_ROW, .col = JB_SPAWN_COL};
    g->has_active = true;
}

int main(void) {
    Game g;

    /* T1 — 1 tick pressionado -> 1 movimento */
    {
        setup(&g, 101);
        int start_col = g.active.col;
        InputState in = none();
        in.held[ACT_LEFT] = true;
        in.pressed[ACT_LEFT] = true;
        game_update(&g, &in, 1.0 / 60.0);
        CHECK(g.active.col == start_col - 1, "T1 toque inicial move exatamente 1 célula");
        CHECK(g.shift.direction == -1 && g.shift.das_counter == 1 && !g.shift.das_charged,
              "T1 estado do ShiftState após o toque inicial");
    }

    /* T2 — 9 ticks segurando -> ainda 1 movimento (DAS não carregou) */
    {
        setup(&g, 102);
        InputState press = none();
        press.held[ACT_LEFT] = true;
        press.pressed[ACT_LEFT] = true;
        game_update(&g, &press, 1.0 / 60.0); /* tick 1: move */
        int col_after_move = g.active.col;

        InputState hold = none();
        hold.held[ACT_LEFT] = true; /* sem pressed: já não é toque novo */
        for (int t = 2; t <= 9; ++t)
            game_update(&g, &hold, 1.0 / 60.0);

        CHECK(g.active.col == col_after_move, "T2 9 ticks segurando ainda é só 1 movimento");
        CHECK(!g.shift.das_charged, "T2 DAS não carregou em 9 ticks");
    }

    /* T3 — 10 ticks -> DAS carrega */
    {
        setup(&g, 103);
        InputState press = none();
        press.held[ACT_LEFT] = true;
        press.pressed[ACT_LEFT] = true;
        game_update(&g, &press, 1.0 / 60.0);
        int col_after_move = g.active.col;

        InputState hold = none();
        hold.held[ACT_LEFT] = true;
        for (int t = 2; t <= 10; ++t)
            game_update(&g, &hold, 1.0 / 60.0);

        CHECK(g.shift.das_charged, "T3 DAS carrega exatamente no tick 10");
        CHECK(g.active.col == col_after_move, "T3 carregar o DAS não move sozinho neste tick");
    }

    /* T4 — 12 ticks -> 2 movimentos (1 inicial + 1 do ARR) */
    {
        setup(&g, 104);
        InputState press = none();
        press.held[ACT_LEFT] = true;
        press.pressed[ACT_LEFT] = true;
        game_update(&g, &press, 1.0 / 60.0);
        int col_after_first = g.active.col;

        InputState hold = none();
        hold.held[ACT_LEFT] = true;
        for (int t = 2; t <= 12; ++t)
            game_update(&g, &hold, 1.0 / 60.0);

        CHECK(g.active.col == col_after_first - 1,
              "T4 12 ticks -> 2º movimento vem do ARR (10 de DAS + 2 de ARR)");
    }

    /* T5 — soltar zera das_counter e das_charged */
    {
        setup(&g, 105);
        InputState press = none();
        press.held[ACT_LEFT] = true;
        press.pressed[ACT_LEFT] = true;
        game_update(&g, &press, 1.0 / 60.0);

        InputState hold = none();
        hold.held[ACT_LEFT] = true;
        for (int t = 2; t <= 10; ++t) /* carrega o DAS */
            game_update(&g, &hold, 1.0 / 60.0);
        CHECK(g.shift.das_charged, "T5 pré-condição: DAS carregado");

        InputState release = none();
        release.released[ACT_LEFT] = true; /* held[ACT_LEFT] já false por default */
        game_update(&g, &release, 1.0 / 60.0);

        CHECK(g.shift.direction == 0 && g.shift.das_counter == 0 && !g.shift.das_charged &&
                  g.shift.arr_counter == 0,
              "T5 soltar zera direction/das_counter/das_charged/arr_counter");
    }

    /* T6 — inverter direção recarrega o DAS */
    {
        setup(&g, 106);
        InputState press_left = none();
        press_left.held[ACT_LEFT] = true;
        press_left.pressed[ACT_LEFT] = true;
        game_update(&g, &press_left, 1.0 / 60.0);
        int col_after_left = g.active.col;

        InputState hold_left = none();
        hold_left.held[ACT_LEFT] = true;
        for (int t = 2; t <= 10; ++t) /* carrega o DAS segurando ESQUERDA */
            game_update(&g, &hold_left, 1.0 / 60.0);
        CHECK(g.shift.das_charged, "T6 pré-condição: DAS carregado segurando esquerda");

        InputState switch_dir = none(); /* larga esquerda, aperta direita no mesmo tick */
        switch_dir.released[ACT_LEFT] = true;
        switch_dir.pressed[ACT_RIGHT] = true;
        switch_dir.held[ACT_RIGHT] = true;
        game_update(&g, &switch_dir, 1.0 / 60.0);

        CHECK(g.active.col == col_after_left + 1, "T6 inverter direção move 1 célula na hora");
        CHECK(g.shift.direction == +1 && g.shift.das_counter == 1 && !g.shift.das_charged,
              "A10.4 inverter direção recarrega o DAS do zero, não herda a carga");
    }

    /* T7 — ambas pressionadas: a última vence (e soltar a mais recente
     * devolve o controle à que continua segurada, também com DAS recarregado) */
    {
        setup(&g, 107);
        InputState press_left = none();
        press_left.held[ACT_LEFT] = true;
        press_left.pressed[ACT_LEFT] = true;
        game_update(&g, &press_left, 1.0 / 60.0);
        int col0 = g.active.col;

        InputState hold_left = none();
        hold_left.held[ACT_LEFT] = true;
        for (int t = 2; t <= 5; ++t) /* segura só esquerda por mais 4 ticks, sem carregar DAS */
            game_update(&g, &hold_left, 1.0 / 60.0);
        CHECK(!g.shift.das_charged, "T7 pré-condição: DAS ainda não carregou");

        InputState both = none(); /* aperta direita SEM soltar esquerda */
        both.held[ACT_LEFT] = true;
        both.held[ACT_RIGHT] = true;
        both.pressed[ACT_RIGHT] = true;
        game_update(&g, &both, 1.0 / 60.0);

        CHECK(g.active.col == col0 + 1, "A10.5 com as duas seguradas, a última pressionada vence");
        CHECK(g.shift.direction == +1 && g.shift.das_counter == 1,
              "A10.5 assumir o controle recarrega o DAS");

        InputState release_right = none(); /* solta a direita; esquerda continua segurada */
        release_right.held[ACT_LEFT] = true;
        release_right.released[ACT_RIGHT] = true;
        game_update(&g, &release_right, 1.0 / 60.0);

        CHECK(g.active.col == col0, "A10.5 soltar a mais recente devolve o controle à outra");
        CHECK(g.shift.direction == -1 && g.shift.das_counter == 1,
              "A10.5 devolver o controle também recarrega o DAS");
    }

    /* T8 — ARR = 0 move até colidir num único tick */
    {
        setup(&g, 108);
        g.shift.arr_frames =
            0; /* T10.7 mecânico: campo em runtime, sem menu/settings — ver plano */

        InputState press = none();
        press.held[ACT_LEFT] = true;
        press.pressed[ACT_LEFT] = true;
        game_update(&g, &press, 1.0 / 60.0); /* tick 1 */

        InputState hold = none();
        hold.held[ACT_LEFT] = true;
        for (int t = 2; t <= 10;
             ++t) /* tick 10: carrega o DAS E desliza até a parede no MESMO tick */
            game_update(&g, &hold, 1.0 / 60.0);

        CHECK(g.shift.das_charged, "T8 pré-condição: DAS carregou");
        ActivePiece one_more_left = g.active;
        one_more_left.col -= 1;
        CHECK(board_collides(&g.board, &one_more_left),
              "A10.7 ARR=0 desliza até colidir com a parede no tick em que o DAS carrega");
    }

    /* T9 — pressed[] é limpo no tick seguinte (contrato que input_poll
     * precisa cumprir com game_update; aqui simulado por structs sintéticos
     * frescos por tick, como o resto do arquivo já faz): um tick de "segurar"
     * (held sem pressed) logo após o toque inicial não conta como um novo
     * toque — só 1 movimento acontece, o resto é DAS/ARR normal. */
    {
        setup(&g, 109);
        InputState tick1 = none();
        tick1.held[ACT_LEFT] = true;
        tick1.pressed[ACT_LEFT] = true;
        game_update(&g, &tick1, 1.0 / 60.0);
        int col_after_tick1 = g.active.col;
        CHECK(g.shift.das_counter == 1, "T9 pré-condição: 1º tick contou como toque inicial");

        InputState tick2_correto = none();
        tick2_correto.held[ACT_LEFT] = true; /* pressed[] já limpo, como input_poll faria */
        game_update(&g, &tick2_correto, 1.0 / 60.0);
        CHECK(g.active.col == col_after_tick1,
              "T9 com pressed[] limpo no tick seguinte, não há 2º movimento");
        CHECK(g.shift.das_counter == 2,
              "T9 o 2º tick progride o DAS normalmente, não reinicia como toque novo");
    }

    if (fails == 0)
        puts("PASS");
    return fails ? 1 : 0;
}
