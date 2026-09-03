#ifndef JARBRIS_BOARD_H
#define JARBRIS_BOARD_H

#include "jarbris/config.h"
#include "jarbris/types.h"

/* Grid, colisão, travar peça, detectar e remover linhas.
 * Implementação real: E03 (board/render) e E07 (line clear). */

typedef struct {
    PieceType cells[JB_TOTAL_ROWS][JB_COLS]; /* PIECE_NONE = vazio */
} Board;

void board_clear(Board *b);

#endif /* JARBRIS_BOARD_H */
