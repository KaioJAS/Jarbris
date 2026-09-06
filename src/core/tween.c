#include "jarbris/tween.h"

#include <math.h>

void tween_start(Tween *t, double duration, EaseType e) {
    t->elapsed = 0.0;
    t->duration = duration;
    t->ease = e;
    t->active = duration > 0.0; /* duration<=0: já nasce concluída, sem tick nenhum de animação */
}

void tween_update(Tween *t, double dt) {
    if (!t->active)
        return;
    t->elapsed += dt;
    if (t->elapsed >= t->duration) {
        t->elapsed = t->duration;
        t->active = false;
    }
}

double tween_value(const Tween *t) {
    if (t->duration <= 0.0)
        return 1.0; /* evita divisão por zero; struct zerada (duration=0) também cai aqui */

    double lt = t->elapsed / t->duration;
    if (lt < 0.0)
        lt = 0.0;
    if (lt > 1.0)
        lt = 1.0;

    switch (t->ease) {
    case EASE_LINEAR:
        return lt;
    case EASE_OUT_QUAD: {
        double inv = 1.0 - lt;
        return 1.0 - inv * inv;
    }
    case EASE_OUT_CUBIC: {
        double inv = 1.0 - lt;
        return 1.0 - inv * inv * inv;
    }
    case EASE_OUT_BACK: {
        /* Fórmula padrão (easings.net): overshoot além de 1.0 antes de
         * assentar — c1/c3 controlam o quanto passa do alvo. */
        const double c1 = 1.70158;
        const double c3 = c1 + 1.0;
        double x = lt - 1.0;
        return 1.0 + c3 * x * x * x + c1 * x * x;
    }
    case EASE_OUT_ELASTIC: {
        if (lt == 0.0)
            return 0.0;
        if (lt == 1.0)
            return 1.0;
        const double c4 = (2.0 * M_PI) / 3.0;
        return pow(2.0, -10.0 * lt) * sin((lt * 10.0 - 0.75) * c4) + 1.0;
    }
    }
    return lt;
}
