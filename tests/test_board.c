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

    /* ---- E07: line clear ---- */

    /* T1 — linha cheia detectada, count 1 */
    {
        board_clear(&b);
        for (int c = 0; c < JB_COLS; ++c)
            board_set(&b, 15, c, PIECE_S);
        int rows[4];
        int count = board_find_full_lines(&b, rows);
        CHECK(count == 1 && rows[0] == 15, "T1 linha 15 cheia detectada");
    }

    /* T2 — linha com 1 buraco NÃO é detectada */
    {
        board_clear(&b);
        for (int c = 0; c < JB_COLS; ++c)
            if (c != 5)
                board_set(&b, 15, c, PIECE_S);
        int rows[4];
        CHECK(board_find_full_lines(&b, rows) == 0, "T2 linha com buraco não conta");
    }

    /* T3 — 4 linhas cheias => count 4, rows em ordem crescente */
    {
        board_clear(&b);
        for (int r = 15; r <= 18; ++r)
            for (int c = 0; c < JB_COLS; ++c)
                board_set(&b, r, c, PIECE_S);
        int rows[4];
        int count = board_find_full_lines(&b, rows);
        CHECK(count == 4, "T3 count == 4");
        CHECK(rows[0] == 15 && rows[1] == 16 && rows[2] == 17 && rows[3] == 18,
              "T3 rows em ordem crescente");
    }

    /* T4 — remover 1 linha: bloco na linha acima desce 1 */
    {
        board_clear(&b);
        board_set(&b, 10, 3, PIECE_J);
        for (int c = 0; c < JB_COLS; ++c)
            board_set(&b, 15, c, PIECE_S);
        int rows[1] = {15};
        board_clear_lines(&b, rows, 1);
        CHECK(board_get(&b, 11, 3) == PIECE_J, "T4 bloco desceu 1 linha");
        CHECK(board_get(&b, 10, 3) == PIECE_NONE, "T4 posição antiga ficou vazia");
    }

    /* T5 — remover 4 linhas: bloco acima desce 4 */
    {
        board_clear(&b);
        board_set(&b, 5, 2, PIECE_L);
        for (int r = 15; r <= 18; ++r)
            for (int c = 0; c < JB_COLS; ++c)
                board_set(&b, r, c, PIECE_S);
        int rows[4] = {15, 16, 17, 18};
        board_clear_lines(&b, rows, 4);
        CHECK(board_get(&b, 9, 2) == PIECE_L, "T5 bloco desceu 4 linhas");
    }

    /* T6 — linhas não-adjacentes (15 e 18): compactação correta */
    {
        board_clear(&b);
        board_set(&b, 5, 0, PIECE_T);  /* acima de tudo: desce 2      */
        board_set(&b, 16, 1, PIECE_T); /* entre as duas linhas: desce 1 */
        board_set(&b, 20, 2, PIECE_T); /* abaixo de tudo: não se move  */
        for (int c = 0; c < JB_COLS; ++c) {
            board_set(&b, 15, c, PIECE_S);
            board_set(&b, 18, c, PIECE_S);
        }
        int rows[2] = {15, 18};
        board_clear_lines(&b, rows, 2);
        CHECK(board_get(&b, 7, 0) == PIECE_T, "T6 bloco acima de ambas desce 2");
        CHECK(board_get(&b, 17, 1) == PIECE_T, "T6 bloco entre as duas desce 1");
        CHECK(board_get(&b, 20, 2) == PIECE_T, "T6 bloco abaixo de ambas não se move");
    }

    /* T7 — bloco abaixo da linha removida fica no lugar (redundante com T6,
     * mas isolado e explícito) */
    {
        board_clear(&b);
        board_set(&b, 20, 4, PIECE_O);
        for (int c = 0; c < JB_COLS; ++c)
            board_set(&b, 15, c, PIECE_S);
        int rows[1] = {15};
        board_clear_lines(&b, rows, 1);
        CHECK(board_get(&b, 20, 4) == PIECE_O, "T7 bloco abaixo não se move");
    }

    /* T8 — topo do buffer fica vazio após a compactação */
    {
        board_clear(&b);
        for (int c = 0; c < JB_COLS; ++c)
            board_set(&b, 15, c, PIECE_S);
        int rows[1] = {15};
        board_clear_lines(&b, rows, 1);
        CHECK(board_get(&b, 0, 0) == PIECE_NONE, "T8 topo do buffer vazio");
    }

    /* T9 — perfect clear: board totalmente vazio */
    {
        for (int r = 0; r < JB_TOTAL_ROWS; ++r)
            for (int c = 0; c < JB_COLS; ++c)
                board_set(&b, r, c, PIECE_Z);
        int rows[JB_TOTAL_ROWS];
        for (int r = 0; r < JB_TOTAL_ROWS; ++r)
            rows[r] = r;
        board_clear_lines(&b, rows, JB_TOTAL_ROWS);
        int empty = 1;
        for (int r = 0; r < JB_TOTAL_ROWS; ++r)
            for (int c = 0; c < JB_COLS; ++c)
                if (b.cells[r][c] != PIECE_NONE)
                    empty = 0;
        CHECK(empty, "T9 perfect clear deixa o board 100% vazio");
    }

    /* T10 — count == 0 não modifica o board */
    {
        board_clear(&b);
        board_set(&b, 12, 4, PIECE_L);
        board_clear_lines(&b, NULL, 0);
        CHECK(board_get(&b, 12, 4) == PIECE_L, "T10 count 0 não altera o board");
    }

    if (fails == 0)
        puts("PASS");
    return fails ? 1 : 0;
}
