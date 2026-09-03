#ifndef JARBRIS_SCORING_H
#define JARBRIS_SCORING_H

#include "jarbris/types.h"

/* Pontos, nível e curva de gravidade. Não muta o board.
 * Implementação real: E05 (gravidade) e E08 (score e níveis). */

/* Tempo, em segundos, para a peça descer uma linha no nível dado.
 * Clampa o nível em 20 internamente (docs/00 §9) — nunca retorna <= 0. */
double gravity_delay_seconds(int level);

/* Pontos de um line clear. O nível é o ANTERIOR ao clear (docs/00 §7). */
int scoring_line_clear(ClearType type, int level);

#endif /* JARBRIS_SCORING_H */
