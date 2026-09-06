/* test_shake — E12 T12.3: decaimento do screen shake, independente de plataforma. */

#include <math.h>
#include <stdio.h>

#include "jarbris/shake.h"

static int fails = 0;
#define CHECK(cond, msg)                                                                           \
    do {                                                                                           \
        if (!(cond)) {                                                                             \
            printf("FAIL: %s\n", (msg));                                                           \
            fails++;                                                                               \
        }                                                                                          \
    } while (0)

int main(void) {
    /* T4 — shake decai a 0 e não deixa offset residual */
    {
        Shake s;
        shake_init(&s);
        CHECK(!s.active, "shake_init começa inativo");
        CHECK(shake_offset_x(&s) == 0.0 && shake_offset_y(&s) == 0.0,
              "sem shake ativo, offset é 0 nos dois eixos");

        shake_add(&s, 6.0, 0.2); /* intensidade de Quad (JB_SHAKE_QUAD_PX) */
        CHECK(s.active, "shake_add ativa o shake");

        for (int i = 0; i < 19; ++i) /* 19 * 0.01 = 0.19s, ainda dentro dos 0.2s */
            shake_update(&s, 0.01);
        CHECK(s.active, "T4 pré-condição: ainda ativo pouco antes do fim");

        shake_update(&s, 0.02); /* passa dos 0.2s totais */
        CHECK(!s.active, "T4 shake desativa ao ultrapassar a duração");
        CHECK(shake_offset_x(&s) == 0.0 && shake_offset_y(&s) == 0.0,
              "T4 nenhum offset residual depois que o shake termina");

        /* mais alguns updates depois de já ter terminado: continua zerado,
         * não "reaparece" nem gera NaN por dividir por duration velha. */
        for (int i = 0; i < 5; ++i)
            shake_update(&s, 0.05);
        CHECK(shake_offset_x(&s) == 0.0 && shake_offset_y(&s) == 0.0,
              "T4 continua zerado em updates subsequentes, sem NaN");
    }

    /* Um shake mais fraco não abafa um mais forte já em andamento. */
    {
        Shake s;
        shake_init(&s);
        shake_add(&s, 6.0, 1.0); /* Quad */
        shake_update(&s, 0.1);
        double amount_before = fabs(shake_offset_x(&s)) + fabs(shake_offset_y(&s));

        shake_add(&s, 2.0, 0.2); /* hard drop, mais fraco, chega no meio do Quad */
        CHECK(s.duration == 1.0, "shake mais fraco não substitui a duração do mais forte ativo");

        double amount_after = fabs(shake_offset_x(&s)) + fabs(shake_offset_y(&s));
        /* a amplitude exata varia com a fase do seno, mas a intensidade de
         * PICO continua sendo a do Quad — checa isso via s.intensity, que é
         * o dado estável (o offset instantâneo oscila por natureza). */
        CHECK(s.intensity == 6.0, "intensidade de pico continua sendo a do shake mais forte");
        (void)amount_before;
        (void)amount_after;
    }

    /* Um shake mais forte DEVE substituir/reforçar um mais fraco em andamento. */
    {
        Shake s;
        shake_init(&s);
        shake_add(&s, 2.0, 1.0); /* hard drop */
        shake_add(&s, 6.0, 0.2); /* Quad chega depois, mais forte */
        CHECK(s.intensity == 6.0 && s.duration == 0.2,
              "shake mais forte substitui o mais fraco em andamento");
    }

    if (fails == 0)
        puts("PASS");
    return fails ? 1 : 0;
}
