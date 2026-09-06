#ifndef JARBRIS_TWEEN_H
#define JARBRIS_TWEEN_H

#include <stdbool.h>

/* Sistema de animação genérico (E12 T12.1). Puro, sem SDL — o catálogo de
 * animações inteiro (T12.2) é construído em cima disto em src/platform/
 * render.c, mas o motor em si (interpolação + easing) é testável sem
 * nenhuma dependência de plataforma. */

typedef enum {
    EASE_LINEAR,
    EASE_OUT_QUAD,
    EASE_OUT_CUBIC,
    /* EASE_OUT_BACK e EASE_OUT_ELASTIC são deliberadamente NÃO monotônicas —
     * "ultrapassar" o valor final e voltar é o efeito visual inteiro dessas
     * duas (squash exagerado, mola). tween_value(t=1) ainda vale exatamente
     * 1.0 nas duas; só o caminho até lá oscila. */
    EASE_OUT_BACK,
    EASE_OUT_ELASTIC,
} EaseType;

typedef struct {
    double elapsed, duration;
    bool active;
    EaseType ease;
} Tween;

/* Começa (ou reinicia) a animação. `duration` <= 0 é tratado como já
 * concluída (tween_value volta 1.0 na hora, active fica false) — evita
 * divisão por zero em tween_value sem exigir que todo chamador valide
 * duration antes. */
void tween_start(Tween *t, double duration, EaseType e);

/* Avança `dt` segundos. Não faz nada se `!t->active` (T3) — chamar em cima
 * de uma Tween parada é seguro e barato. Marca `active = false` no exato
 * tick em que `elapsed` alcança `duration`. */
void tween_update(Tween *t, double dt);

/* Progresso com easing aplicado. 0.0 em elapsed=0, 1.0 em elapsed>=duration
 * (T1) — inclusive numa Tween nunca iniciada (`duration == 0` por padrão de
 * struct zerada cai no mesmo caso de duration<=0 tratado em tween_start).
 * Chamável mesmo com `!active`: o valor final (1.0) continua correto depois
 * que a animação termina, pra quem quiser desenhar o frame final sem se
 * preocupar com a borda exata de `active`. */
double tween_value(const Tween *t);

#endif /* JARBRIS_TWEEN_H */
