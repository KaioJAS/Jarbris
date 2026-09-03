/* test_board — E03: grid, limites e colisão. (E07 acrescenta line clear.) */

#include <stdio.h>

#include "jarbris/board.h"
#include "jarbris/config.h"
#include "jarbris/piece.h"

static int fails = 0;

#define CHECK(cond, msg)                                                                           \
    do {                                                                                           \
        if (!(cond)) {                                                                             \
            printf("FAIL: %s\n", (msg));                                                           \
            fails++;                                                                               \
        }                                                                                          \
    } while (0)

/* Peça I no estado de spawn: os 4 minos ocupam a linha 1 da caixa, colunas 0..3. */
static ActivePiece i_piece(int row, int col) {
    return (ActivePiece){.type = PIECE_I, .rot = ROT_0, .row = row, .col = col};
}

int main(void) {
    Board b;

    /* T1 — board_clear deixa tudo em PIECE_NONE */
    for (int r = 0; r < JB_TOTAL_ROWS; ++r)
        for (int c = 0; c < JB_COLS; ++c)
            b.cells[r][c] = PIECE_T;
    board_clear(&b);
    {
        int empty = 1;
        for (int r = 0; r < JB_TOTAL_ROWS; ++r)
            for (int c = 0; c < JB_COLS; ++c)
                if (b.cells[r][c] != PIECE_NONE)
                    empty = 0;
        CHECK(empty, "T1 board_clear deveria zerar todas as células");
    }

    /* T2 — board_in_bounds */
    CHECK(board_in_bounds(0, 0), "T2 (0,0) é válido");
    CHECK(board_in_bounds(JB_TOTAL_ROWS - 1, JB_COLS - 1), "T2 (23,9) é válido");
    CHECK(!board_in_bounds(-1, 0), "T2 (-1,0) é inválido");
    CHECK(!board_in_bounds(0, JB_COLS), "T2 (0,10) é inválido");

    /* T3 — colisão na parede esquerda: I com o mino mais à esquerda em col -1 */
    {
        ActivePiece p = i_piece(10, -1); /* minos em col -1,0,1,2 */
        CHECK(board_collides(&b, &p), "T3 I saindo pela esquerda deveria colidir");
    }

    /* T4 — colisão na parede direita: I com mino mais à direita em col 10 */
    {
        ActivePiece p = i_piece(10, JB_COLS - 3); /* minos em col 7,8,9,10 */
        CHECK(board_collides(&b, &p), "T4 I saindo pela direita deveria colidir");
    }

    /* T5 — colisão com o chão: mino uma linha abaixo do fundo */
    {
        ActivePiece p = i_piece(JB_TOTAL_ROWS - 1, 3); /* mino em row TOTAL_ROWS */
        CHECK(board_collides(&b, &p), "T5 I abaixo do chão deveria colidir");
    }

    /* T6 — colisão com bloco travado */
    {
        board_clear(&b);
        board_set(&b, 10, 3, PIECE_Z);
        ActivePiece p = i_piece(9, 1); /* minos em row 10, col 1..4 => bate em (10,3) */
        CHECK(board_collides(&b, &p), "T6 deveria colidir com bloco travado");
        ActivePiece clear = i_piece(9, 4); /* minos em row 10, col 4..7 => livre */
        CHECK(!board_collides(&b, &clear), "T6 posição livre não deveria colidir");
    }

    /* T7 — peça inteiramente no buffer não colide */
    {
        board_clear(&b);
        ActivePiece p = i_piece(-1, 3); /* minos em row 0 (buffer), col 3..6 */
        CHECK(!board_collides(&b, &p), "T7 peça no buffer não deveria colidir");
        ActivePiece above = i_piece(-5, 3); /* minos acima do buffer (row -4) */
        CHECK(!board_collides(&b, &above), "T7 peça acima do buffer não deveria colidir");
    }

    /* T8 — board_set/board_get preservam o PieceType */
    {
        board_clear(&b);
        board_set(&b, 5, 5, PIECE_Z);
        CHECK(board_get(&b, 5, 5) == PIECE_Z, "T8 board_get deveria devolver PIECE_Z");
        CHECK(board_get(&b, 0, 0) == PIECE_NONE, "T8 célula intocada é PIECE_NONE");
        CHECK(board_get(&b, -1, 0) == PIECE_NONE, "T8 fora dos limites => PIECE_NONE");
    }

    /* Sanidade da tabela de formas: toda peça tem 4 minos em todo estado */
    for (int t = 0; t < PIECE_COUNT; ++t)
        for (int r = 0; r < 4; ++r) {
            int rr[4], cc[4];
            CHECK(piece_cells((PieceType)t, (Rotation)r, rr, cc) == 4,
                  "JB_SHAPES deveria ter 4 minos por (tipo, rot)");
        }

    if (fails == 0)
        puts("PASS");
    return fails ? 1 : 0;
}
