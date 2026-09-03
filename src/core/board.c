#include "jarbris/board.h"

/* Stub da E01. A lógica real do board entra na E03. */
void board_clear(Board *b) {
    for (int row = 0; row < JB_TOTAL_ROWS; ++row)
        for (int col = 0; col < JB_COLS; ++col)
            b->cells[row][col] = PIECE_NONE;
}
