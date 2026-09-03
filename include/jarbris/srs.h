#ifndef JARBRIS_SRS_H
#define JARBRIS_SRS_H

#include "jarbris/board.h"
#include "jarbris/types.h"

/* Tabelas de kick e a única função autorizada a aplicar um kick.
 * Implementação real: E06 (SRS e wall kicks).
 *
 * ⚠️ Conversão de eixo (docs/00 §6 / docs/01 §4): as tabelas SRS usam y+ = CIMA,
 * o grid usa row crescendo para BAIXO. Aplicar SEMPRE:
 *     new_col = p->col + kick.x;
 *     new_row = p->row - kick.y;   // sinal negativo
 * e em nenhum outro lugar além de srs_try_rotate. */

bool srs_try_rotate(const Board *b, ActivePiece *p, RotationDir dir);

#endif /* JARBRIS_SRS_H */
