#include "jarbris/piece.h"

/* Stub da E01. Tabela de formas e decodificação de bitmask entram na E04. */
int piece_cells(PieceType t, Rotation r, int out_row[4], int out_col[4]) {
    (void)t;
    (void)r;
    for (int i = 0; i < 4; ++i) {
        out_row[i] = 0;
        out_col[i] = 0;
    }
    return 0;
}
