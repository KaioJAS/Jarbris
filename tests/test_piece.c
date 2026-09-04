/* test_piece — E04: tabela de formas e regras de spawn (docs/00 §4). */

#include <stdio.h>

#include "jarbris/board.h"
#include "jarbris/piece.h"
#include "jarbris/srs.h"

static int fails = 0;
#define CHECK(cond, msg)                                                                           \
    do {                                                                                           \
        if (!(cond)) {                                                                             \
            printf("FAIL: %s\n", (msg));                                                           \
            fails++;                                                                               \
        }                                                                                          \
    } while (0)

typedef struct {
    int minr, maxr, minc, maxc, row_count[4];
} BBox;

static BBox bbox(PieceType t, Rotation r) {
    int rr[4], cc[4];
    piece_cells(t, r, rr, cc);
    BBox bb = {99, -1, 99, -1, {0, 0, 0, 0}};
    for (int i = 0; i < 4; ++i) {
        if (rr[i] < bb.minr)
            bb.minr = rr[i];
        if (rr[i] > bb.maxr)
            bb.maxr = rr[i];
        if (cc[i] < bb.minc)
            bb.minc = cc[i];
        if (cc[i] > bb.maxc)
            bb.maxc = cc[i];
        bb.row_count[rr[i]]++;
    }
    return bb;
}

int main(void) {
    /* T7 — toda peça tem exatamente 4 minos em todo estado (na bitmask e no
     * decodificador) */
    for (int t = 0; t < PIECE_COUNT; ++t)
        for (int r = 0; r < 4; ++r) {
            int rr[4], cc[4];
            CHECK(piece_popcount((PieceType)t, (Rotation)r) == 4,
                  "T7 bitmask deveria ter 4 bits por (tipo,rot)");
            CHECK(piece_cells((PieceType)t, (Rotation)r, rr, cc) == 4, "T7 4 minos por (tipo,rot)");
        }
    {
        int rr[4], cc[4];
        CHECK(piece_cells(PIECE_NONE, ROT_0, rr, cc) == 0, "T7 tipo inválido => 0");
    }

    /* T8 — O: as 4 rotações produzem o mesmo conjunto de minos */
    for (int r = 1; r < 4; ++r) {
        int a_r[4], a_c[4], b_r[4], b_c[4];
        piece_cells(PIECE_O, ROT_0, a_r, a_c);
        piece_cells(PIECE_O, (Rotation)r, b_r, b_c);
        int same = 1;
        for (int i = 0; i < 4; ++i)
            if (a_r[i] != b_r[i] || a_c[i] != b_c[i])
                same = 0;
        CHECK(same, "T8 O idêntico nos 4 estados");
    }

    /* T9 — I no ROT_0: 4 minos na mesma linha */
    {
        BBox bb = bbox(PIECE_I, ROT_0);
        CHECK(bb.minr == bb.maxr, "T9 I spawn: todos na mesma linha");
        CHECK(bb.maxc - bb.minc == 3, "T9 I spawn: 4 colunas contíguas");
    }

    /* T10 — 4x CW volta ao estado inicial; idem 4x CCW */
    {
        Board b;
        board_clear(&b);
        for (int t = 0; t < PIECE_COUNT; ++t) {
            ActivePiece p = {.type = (PieceType)t, .rot = ROT_0, .row = 8, .col = 3};
            for (int i = 0; i < 4; ++i)
                srs_try_rotate(&b, &p, ROTATE_CW, NULL);
            CHECK(p.rot == ROT_0, "T10 4x CW volta a ROT_0");
            for (int i = 0; i < 4; ++i)
                srs_try_rotate(&b, &p, ROTATE_CCW, NULL);
            CHECK(p.rot == ROT_0, "T10 4x CCW volta a ROT_0");
        }
    }

    /* --- T04.2: regras de spawn do contexto §4 (estado ROT_0) --- */
    for (int t = 0; t < PIECE_COUNT; ++t) {
        BBox bb = bbox((PieceType)t, ROT_0);
        int w = bb.maxc - bb.minc + 1;
        int h = bb.maxr - bb.minr + 1;
        CHECK(w >= h, "§4 spawn horizontal (largura >= altura)");
        CHECK(bb.maxr < 3, "§4 spawn flutua (não encosta na base da caixa 4x4)");
    }
    /* T, S, Z, J, L arredondadas para a esquerda: mino mais à esquerda em col 0 */
    {
        PieceType left[] = {PIECE_T, PIECE_S, PIECE_Z, PIECE_J, PIECE_L};
        for (int i = 0; i < 5; ++i)
            CHECK(bbox(left[i], ROT_0).minc == 0, "§4 3-wide arredondada para a esquerda");
    }
    /* J, L, T: lado plano (3 em linha) embaixo => a linha inferior ocupada tem 3 minos */
    {
        PieceType flat[] = {PIECE_J, PIECE_L, PIECE_T};
        for (int i = 0; i < 3; ++i) {
            BBox bb = bbox(flat[i], ROT_0);
            CHECK(bb.row_count[bb.maxr] == 3, "§4 J/L/T nascem com o lado plano embaixo");
        }
    }

    if (fails == 0)
        puts("PASS");
    return fails ? 1 : 0;
}
