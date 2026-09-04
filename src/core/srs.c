#include "jarbris/srs.h"

/* Transcritas literalmente de docs/00-contexto-investigativo.md §6.
 * Teste 0 é sempre (0,0) — a rotação básica sem kick. */

const Kick JB_KICKS_JLSTZ[4][4][5] = {
    [ROT_0][ROT_R] = {{0, 0}, {-1, 0}, {-1, 1}, {0, -2}, {-1, -2}},
    [ROT_R][ROT_0] = {{0, 0}, {1, 0}, {1, -1}, {0, 2}, {1, 2}},
    [ROT_R][ROT_2] = {{0, 0}, {1, 0}, {1, -1}, {0, 2}, {1, 2}},
    [ROT_2][ROT_R] = {{0, 0}, {-1, 0}, {-1, 1}, {0, -2}, {-1, -2}},
    [ROT_2][ROT_L] = {{0, 0}, {1, 0}, {1, 1}, {0, -2}, {1, -2}},
    [ROT_L][ROT_2] = {{0, 0}, {-1, 0}, {-1, -1}, {0, 2}, {-1, 2}},
    [ROT_L][ROT_0] = {{0, 0}, {-1, 0}, {-1, -1}, {0, 2}, {-1, 2}},
    [ROT_0][ROT_L] = {{0, 0}, {1, 0}, {1, 1}, {0, -2}, {1, -2}},
};

const Kick JB_KICKS_I[4][4][5] = {
    [ROT_0][ROT_R] = {{0, 0}, {-2, 0}, {1, 0}, {-2, -1}, {1, 2}},
    [ROT_R][ROT_0] = {{0, 0}, {2, 0}, {-1, 0}, {2, 1}, {-1, -2}},
    [ROT_R][ROT_2] = {{0, 0}, {-1, 0}, {2, 0}, {-1, 2}, {2, -1}},
    [ROT_2][ROT_R] = {{0, 0}, {1, 0}, {-2, 0}, {1, -2}, {-2, 1}},
    [ROT_2][ROT_L] = {{0, 0}, {2, 0}, {-1, 0}, {2, 1}, {-1, -2}},
    [ROT_L][ROT_2] = {{0, 0}, {-2, 0}, {1, 0}, {-2, -1}, {1, 2}},
    [ROT_L][ROT_0] = {{0, 0}, {1, 0}, {-2, 0}, {1, -2}, {-2, 1}},
    [ROT_0][ROT_L] = {{0, 0}, {-1, 0}, {2, 0}, {-1, 2}, {2, -1}},
};

bool srs_try_rotate(const Board *b, ActivePiece *p, RotationDir dir, int *out_kick_index) {
    Rotation to = (Rotation)(((int)p->rot + (dir == ROTATE_CW ? 1 : 3)) % 4);

    if (p->type == PIECE_O) {
        p->rot = to;
        if (out_kick_index)
            *out_kick_index = 0;
        return true;
    }

    const Kick *tests = (p->type == PIECE_I) ? JB_KICKS_I[p->rot][to] : JB_KICKS_JLSTZ[p->rot][to];

    for (int i = 0; i < 5; ++i) {
        ActivePiece cand = *p;
        cand.rot = to;
        cand.col = p->col + tests[i].x;
        cand.row = p->row - tests[i].y; /* SINAL NEGATIVO — a armadilha nº 1 */
        if (!board_collides(b, &cand)) {
            *p = cand;
            if (out_kick_index)
                *out_kick_index = i;
            return true;
        }
    }

    if (out_kick_index)
        *out_kick_index = -1;
    return false;
}
