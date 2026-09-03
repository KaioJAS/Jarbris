#ifndef JARBRIS_PIECE_H
#define JARBRIS_PIECE_H

#include "jarbris/types.h"

/* Formas das 7 peças nos 4 estados de rotação, células ocupadas.
 * Implementação real: E04 (peças e 7-bag). */

/* Preenche out_row/out_col com as 4 células da peça. Retorna a contagem (4). */
int piece_cells(PieceType t, Rotation r, int out_row[4], int out_col[4]);

#endif /* JARBRIS_PIECE_H */
