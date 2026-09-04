/* test_gravity — E02 (passo fixo) + E05 (curva de velocidade). */

#include <math.h>
#include <stdio.h>

#include "jarbris/config.h"
#include "jarbris/game.h"
#include "jarbris/scoring.h"

static int fails = 0;
#define CHECK(cond, msg)                                                                           \
    do {                                                                                           \
        if (!(cond)) {                                                                             \
            printf("FAIL: %s\n", (msg));                                                           \
            fails++;                                                                               \
        }                                                                                          \
    } while (0)

/* G do §9 (células/frame a 60 fps), níveis 1..20. */
static const double G_TABLE[20] = {0.01667, 0.021017, 0.026977, 0.035256, 0.04693, 0.06361, 0.0879,
                                   0.1236,  0.1775,   0.2598,   0.388,    0.59,    0.92,    1.46,
                                   2.36,    3.91,     6.61,     11.43,    20.23,   36.6};

int main(void) {
    /* --- E02 parte 1: passo fixo determinístico --- */
    {
        Game g;
        game_init(&g, 1);
        for (int i = 0; i < 600; ++i)
            game_update(&g, NULL, 1.0 / 60.0);
        CHECK(fabs(g.elapsed - 10.0) < 1e-9, "600 passos de 1/60 s somam 10.0");
        CHECK(g.tick == 600, "tick == 600");
    }

    /* --- E05: curva de velocidade --- */
    /* T1 */ CHECK(fabs(gravity_delay_seconds(1) - 1.0) < 0.01, "T1 nível 1 ~ 1.0 s/linha");
    /* T2 */ CHECK(fabs(gravity_delay_seconds(10) - 0.0642) < 0.001, "T2 nível 10 ~ 0.0642");
    /* T3 */ CHECK(gravity_delay_seconds(20) < JB_FIXED_DT, "T3 nível 20 < dt fixo (20G)");

    /* T4 — monotonicamente decrescente do nível 1 ao 20 */
    for (int L = 2; L <= 20; ++L)
        CHECK(gravity_delay_seconds(L) < gravity_delay_seconds(L - 1), "T4 curva decrescente");

    /* T5 — confere contra a tabela G do §9 (tolerância relativa 1.5%) */
    for (int L = 1; L <= 20; ++L) {
        double g_computed = 1.0 / (gravity_delay_seconds(L) * 60.0);
        double rel = fabs(g_computed - G_TABLE[L - 1]) / G_TABLE[L - 1];
        CHECK(rel < 0.015, "T5 G computado bate com a tabela do §9");
    }

    /* T5b — clamp: acima do nível 20 estabiliza, nunca <= 0 */
    CHECK(gravity_delay_seconds(200) > 0.0, "T5b nível 200 > 0");
    CHECK(gravity_delay_seconds(200) == gravity_delay_seconds(20), "T5b nível 200 == nível 20");
    CHECK(gravity_delay_seconds(-5) == gravity_delay_seconds(1), "T5b nível < 1 clampa em 1");

    if (fails == 0)
        puts("PASS");
    return fails ? 1 : 0;
}
