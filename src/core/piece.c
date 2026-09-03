#include "jarbris/piece.h"

/* Estados de rotação SRS numa caixa 4x4 (nibble por linha, 0x8 = coluna 0).
 * Ordem: [0] spawn, [1] R (horário), [2] 2 (180°), [3] L (anti-horário).
 * Conferido contra os estados de spawn canônicos de docs/00 §4. */
const uint16_t JB_SHAPES[PIECE_COUNT][4] = {
    /* I */ {0x0F00, 0x2222, 0x00F0, 0x4444},
    /* O */ {0x6600, 0x6600, 0x6600, 0x6600},
    /* T */ {0x4E00, 0x4640, 0x0E40, 0x4C40},
    /* S */ {0x6C00, 0x4620, 0x06C0, 0x8C40},
    /* Z */ {0xC600, 0x2640, 0x0C60, 0x4C80},
    /* J */ {0x8E00, 0x6440, 0x0E20, 0x44C0},
    /* L */ {0x2E00, 0x4460, 0x0E80, 0xC440},
};

int piece_cells(PieceType t, Rotation r, int out_row[4], int out_col[4]) {
    if (t < 0 || t >= PIECE_COUNT)
        return 0;

    uint16_t mask = JB_SHAPES[t][r];
    int n = 0;
    for (int i = 0; i < 16 && n < 4; ++i) {
        if (mask & (uint16_t)(0x8000u >> i)) {
            out_row[n] = i / 4;
            out_col[n] = i % 4;
            ++n;
        }
    }
    return n;
}

/* Número de minos de um estado — para validação (a tabela deve ter sempre 4). */
int piece_popcount(PieceType t, Rotation r) {
    if (t < 0 || t >= PIECE_COUNT)
        return 0;
    uint16_t m = JB_SHAPES[t][r];
    int n = 0;
    while (m) {
        n += m & 1;
        m >>= 1;
    }
    return n;
}
