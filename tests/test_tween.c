/* test_tween — E12 T12.1: motor de easing, independente de plataforma. */

#include <math.h>
#include <stdio.h>

#include "jarbris/tween.h"

static int fails = 0;
#define CHECK(cond, msg)                                                                           \
    do {                                                                                           \
        if (!(cond)) {                                                                             \
            printf("FAIL: %s\n", (msg));                                                           \
            fails++;                                                                               \
        }                                                                                          \
    } while (0)

static const EaseType kAllEases[] = {EASE_LINEAR, EASE_OUT_QUAD, EASE_OUT_CUBIC, EASE_OUT_BACK,
                                     EASE_OUT_ELASTIC};
static const int kEaseCount = 5;

int main(void) {
    /* T1 — tween_value retorna 0.0 no início e 1.0 no fim, pras 5 easings */
    for (int i = 0; i < kEaseCount; ++i) {
        Tween t;
        tween_start(&t, 1.0, kAllEases[i]);
        CHECK(fabs(tween_value(&t) - 0.0) < 1e-9, "T1 valor 0.0 logo no início (elapsed=0)");

        tween_update(&t, 1.0); /* elapsed == duration exatamente */
        CHECK(fabs(tween_value(&t) - 1.0) < 1e-9, "T1 valor 1.0 exatamente no fim");
        CHECK(!t.active, "T1 active vira false ao completar");
    }

    /* T2 — LINEAR/QUAD/CUBIC são estritamente monotônicas 0..1. BACK e
     * ELASTIC são deliberadamente NÃO monotônicas (overshoot/oscilação é o
     * efeito visual inteiro delas — ver comentário em tween.h); testamos
     * só o contrato que faz sentido pra elas: nunca voltam pra trás do
     * início antes do primeiro tick, e fecham exatamente em 1.0. */
    {
        EaseType monotonic_eases[] = {EASE_LINEAR, EASE_OUT_QUAD, EASE_OUT_CUBIC};
        for (int i = 0; i < 3; ++i) {
            Tween t;
            tween_start(&t, 1.0, monotonic_eases[i]);
            double prev = tween_value(&t);
            bool monotonic = true;
            for (int step = 0; step < 100; ++step) {
                tween_update(&t, 0.01);
                double v = tween_value(&t);
                if (v < prev - 1e-9)
                    monotonic = false;
                prev = v;
            }
            CHECK(monotonic, "T2 easing monotônica não regride em nenhum passo");
        }

        for (int i = 3; i < kEaseCount; ++i) { /* BACK, ELASTIC */
            Tween t;
            tween_start(&t, 1.0, kAllEases[i]);
            CHECK(fabs(tween_value(&t)) < 1e-9, "T2 (não-monotônica) começa em 0.0");
            tween_update(&t, 1.0);
            CHECK(fabs(tween_value(&t) - 1.0) < 1e-9, "T2 (não-monotônica) fecha em 1.0");
        }
    }

    /* T3 — tween inativo não avança */
    {
        Tween t = {0}; /* active = false por padrão de struct zerada */
        CHECK(!t.active, "T3 pré-condição: Tween zerada começa inativa");
        tween_update(&t, 5.0);
        CHECK(t.elapsed == 0.0, "T3 tween_update em Tween inativa não muda elapsed");
    }

    /* T6 — animações são independentes de framerate (dt variável): o valor
     * final depois de acumular o mesmo tempo total bate, não importa se
     * chegou lá em 1 passo grande ou em vários pequenos. */
    {
        Tween a, b;
        tween_start(&a, 2.0, EASE_OUT_CUBIC);
        tween_start(&b, 2.0, EASE_OUT_CUBIC);

        tween_update(&a, 0.7); /* 1 passo grande */

        for (int i = 0; i < 7; ++i) /* 7 passos de 0.1 = mesmos 0.7s */
            tween_update(&b, 0.1);

        CHECK(fabs(tween_value(&a) - tween_value(&b)) < 1e-9,
              "T6 mesmo tempo total acumulado => mesmo valor, independente do dt");
    }

    /* duration <= 0: já nasce concluída, sem divisão por zero */
    {
        Tween t;
        tween_start(&t, 0.0, EASE_LINEAR);
        CHECK(!t.active, "duration<=0 já nasce inativa");
        CHECK(tween_value(&t) == 1.0, "duration<=0 vale 1.0 direto, sem NaN");
    }

    if (fails == 0)
        puts("PASS");
    return fails ? 1 : 0;
}
