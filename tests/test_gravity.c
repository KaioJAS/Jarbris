/* test_gravity — E02 parte 1: passo fixo determinístico.
 * A curva de gravidade em si (gravity_delay_seconds) é testada a partir da E05. */

#include <math.h>
#include <stdio.h>

#include "jarbris/game.h"

int main(void) {
    Game g;
    game_init(&g, 1);

    for (int i = 0; i < 600; ++i)
        game_update(&g, NULL, 1.0 / 60.0);

    int fails = 0;

    double err = fabs(g.elapsed - 10.0);
    printf("elapsed = %.15f  (err %.3e)\n", g.elapsed, err);
    if (err > 1e-9) {
        printf("FAIL: 600 passos de 1/60 s deveriam somar 10.0 s\n");
        fails++;
    }

    printf("tick = %llu\n", (unsigned long long)g.tick);
    if (g.tick != 600) {
        printf("FAIL: esperado tick == 600\n");
        fails++;
    }

    if (fails == 0)
        puts("PASS");
    return fails ? 1 : 0;
}
