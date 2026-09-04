#ifndef JARBRIS_SRS_H
#define JARBRIS_SRS_H

#include <stdint.h>

#include "jarbris/board.h"
#include "jarbris/types.h"

/* Tabelas de kick e a única função autorizada a aplicar um kick.
 *
 * ⚠️ Conversão de eixo (docs/00 §6 / docs/01 §4): as tabelas SRS usam y+ = CIMA,
 * o grid usa row crescendo para BAIXO. Aplicar SEMPRE:
 *     new_col = p->col + kick.x;
 *     new_row = p->row - kick.y;   // sinal negativo
 * e em nenhum outro lugar além de srs_try_rotate. */

typedef struct {
    int8_t x, y;
} Kick;

/* [from_rot][to_rot][teste 0..4]. Só as 8 transições válidas da Guideline são
 * preenchidas (0<->R<->2<->L em sequência); as demais 8 combinações [from][to]
 * nunca são indexadas porque srs_try_rotate só produz `to = (from±1) % 4`. */
extern const Kick JB_KICKS_JLSTZ[4][4][5];
extern const Kick JB_KICKS_I[4][4][5];

/* Tenta rotacionar `p` na direção `dir`. Testa as 5 posições da tabela em
 * ordem (o piece O nunca faz kick e sempre sucede). Se `out_kick_index` não
 * for NULL, recebe o índice do teste que resolveu (0..4), ou -1 se a rotação
 * falhou totalmente — usado no overlay de debug e na detecção de T-spin (E12).
 * Em falha total, `*p` fica intocado. */
bool srs_try_rotate(const Board *b, ActivePiece *p, RotationDir dir, int *out_kick_index);

#endif /* JARBRIS_SRS_H */
