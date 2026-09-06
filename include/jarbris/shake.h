#ifndef JARBRIS_SHAKE_H
#define JARBRIS_SHAKE_H

#include <stdbool.h>

/* Screen shake (E12 T12.3). Puro, sem SDL — decaimento é só matemática;
 * render.c lê `shake_offset_x/y` e desloca o desenho do campo por isso.
 * A11.3 exige que dê pra desligar: `enabled` é lido/escrito pelo chamador
 * (settings), não por este módulo — `shake_add`/`shake_update` continuam
 * acumulando estado mesmo com `enabled == false`, e é responsabilidade de
 * quem desenha checar `enabled` antes de aplicar o offset (mantém o estado
 * de decaimento consistente se o jogador reativar no meio de uma pilha de
 * shakes, em vez de perder tudo e "pular" quando ligar de novo). */
typedef struct {
    double intensity; /* pico em pixels, no momento do shake_add mais recente */
    double duration;
    double elapsed;
    bool active;
    bool enabled; /* T12.3/A12.3 — toggle nos settings; true por padrão */
} Shake;

void shake_init(Shake *s);

/* Adiciona um shake de `intensity` px por `duration` segundos. Se já houver
 * um shake ativo, mantém o mais forte dos dois em vez de reiniciar com um
 * mais fraco por cima (um shake de hard drop não deve "abafar" um shake de
 * Quad que já estava tocando). */
void shake_add(Shake *s, double intensity, double duration);

void shake_update(Shake *s, double dt);

/* Deslocamento atual em pixels. 0.0 se `!active` — nunca deixa offset
 * residual depois que o shake termina (T4), mesmo sem checar `enabled`
 * (isso é filtro de quem desenha, ver comentário do struct). */
double shake_offset_x(const Shake *s);
double shake_offset_y(const Shake *s);

#endif /* JARBRIS_SHAKE_H */
