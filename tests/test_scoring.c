/* test_scoring — E08: pontuação, progressão de nível, drops. */

#include <stdio.h>

#include "jarbris/board.h"
#include "jarbris/config.h"
#include "jarbris/game.h"
#include "jarbris/input.h"
#include "jarbris/scoring.h"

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
    /* T1..T4 — tabela moderna, nível 1 */
    CHECK(scoring_line_clear(CLEAR_SINGLE, 1) == 100, "T1 single nível 1 = 100");
    CHECK(scoring_line_clear(CLEAR_DOUBLE, 1) == 300, "T2 double nível 1 = 300");
    CHECK(scoring_line_clear(CLEAR_TRIPLE, 1) == 500, "T3 triple nível 1 = 500");
    CHECK(scoring_line_clear(CLEAR_QUAD, 1) == 800, "T4 quad nível 1 = 800");

    /* T5 — quad nível 5 */
    CHECK(scoring_line_clear(CLEAR_QUAD, 5) == 4000, "T5 quad nível 5 = 4000");

    /* T6 — CLEAR_NONE == 0 (o valor do enum e o score de um "clear" nulo) */
    CHECK(CLEAR_NONE == 0, "T6 CLEAR_NONE == 0");
    CHECK(scoring_line_clear(CLEAR_NONE, 7) == 0, "T6 scoring_line_clear(CLEAR_NONE,_) == 0");

    /* T7 — 9 linhas => nível 1; 10 linhas => nível 2 */
    CHECK(scoring_level_for_lines(9) == 1, "T7 9 linhas => nível 1");
    CHECK(scoring_level_for_lines(10) == 2, "T7 10 linhas => nível 2");

    /* T8 — 99 linhas => nível 10; 100 => nível 11 */
    CHECK(scoring_level_for_lines(99) == 10, "T8 99 linhas => nível 10");
    CHECK(scoring_level_for_lines(100) == 11, "T8 100 linhas => nível 11");

    /* A08.4/A08.5 — fórmula de drop: soft 1pt/célula, hard 2pt/célula */
    CHECK(scoring_drop(10, false) == 10, "A08.4 soft drop de 10 células = +10");
    CHECK(scoring_drop(10, true) == 20, "A08.5 hard drop de 10 células = +20");

    /* T9 — clear que sobe o nível pontua com o nível ANTERIOR (integração via Game) */
    {
        Game g;
        game_init(&g, 11);
        g.state = STATE_PLAYING;
        board_clear(&g.board);
        g.lines_total = 9; /* a uma linha do nível 2 */
        g.level = scoring_level_for_lines(g.lines_total);
        CHECK(g.level == 1, "T9 pré-condição: nível 1 com 9 linhas");

        for (int c = 0; c < JB_COLS; ++c)
            if (c != 4 && c != 5)
                board_set(&g.board, JB_TOTAL_ROWS - 1, c, PIECE_L);
        g.active = (ActivePiece){.type = PIECE_O, .rot = ROT_0, .row = JB_TOTAL_ROWS - 2, .col = 3};
        g.has_active = true;
        int score_before = g.score;

        for (int t = 0; t < 40 && g.state != STATE_LINE_CLEAR; ++t) {
            InputState idle = none();
            game_update(&g, &idle, 1.0 / 60.0);
        }
        CHECK(g.state == STATE_LINE_CLEAR, "T9 pré-condição: linha completou");

        for (int t = 0; t < 60 && g.state != STATE_PLAYING; ++t) {
            InputState idle = none();
            game_update(&g, &idle, 1.0 / 60.0);
        }
        CHECK(g.level == 2, "T9 pós-condição: subiu para o nível 2");
        CHECK(g.score - score_before == 100 * 1,
              "T9 pontuou com o nível ANTERIOR (1), não o novo (2)");
    }

    /* T10 — tabela clássica com --classic (40/100/300/1200 x (nível+1)) */
    {
        scoring_set_classic(true);
        CHECK(scoring_line_clear(CLEAR_SINGLE, 0) == 40, "T10 classic single nível 0 = 40");
        CHECK(scoring_line_clear(CLEAR_DOUBLE, 0) == 100, "T10 classic double nível 0 = 100");
        CHECK(scoring_line_clear(CLEAR_TRIPLE, 0) == 300, "T10 classic triple nível 0 = 300");
        CHECK(scoring_line_clear(CLEAR_QUAD, 0) == 1200, "T10 classic quad nível 0 = 1200");
        CHECK(scoring_line_clear(CLEAR_QUAD, 4) == 6000, "T10 classic quad nível 4 = 1200*5");
        scoring_set_classic(false); /* não vazar para o resto do processo/testes */
    }

    /* A08.9 — não overflowa `int` até 2.000.000.000. 100 mil quads seguidos no
     * nível 20 (400 mil linhas) já é uma sessão absurdamente longa — um teto
     * generoso, não uma meta real de jogo. */
    {
        const int n = 100000;
        int score = 0;
        for (int i = 0; i < n; ++i)
            score += scoring_line_clear(CLEAR_QUAD, 20); /* 800*20 = 16000 por clear */
        long long expected = 16000LL * n;
        CHECK(expected < 2000000000LL, "A08.9 cenário generoso ainda fica abaixo de 2 bilhões");
        CHECK(score == (int)expected, "A08.9 acúmulo em int bate com o esperado (sem overflow)");
        CHECK(score > 0, "A08.9 int não deu a volta para negativo");
    }

    if (fails == 0)
        puts("PASS");
    return fails ? 1 : 0;
}
