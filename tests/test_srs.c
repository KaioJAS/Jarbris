/* test_srs — E06: Super Rotation System e wall kicks (docs/00 §6). */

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
    Rotation from, to;
} Transition;

static const Transition TRANSITIONS[8] = {
    {ROT_0, ROT_R}, {ROT_R, ROT_0}, {ROT_R, ROT_2}, {ROT_2, ROT_R},
    {ROT_2, ROT_L}, {ROT_L, ROT_2}, {ROT_L, ROT_0}, {ROT_0, ROT_L},
};

int main(void) {
    /* T1 — as 8 transições têm 5 entradas e o teste 0 é sempre (0,0) */
    for (int i = 0; i < 8; ++i) {
        Rotation from = TRANSITIONS[i].from, to = TRANSITIONS[i].to;
        CHECK(JB_KICKS_JLSTZ[from][to][0].x == 0 && JB_KICKS_JLSTZ[from][to][0].y == 0,
              "T1 JLSTZ teste 0 = (0,0)");
        CHECK(JB_KICKS_I[from][to][0].x == 0 && JB_KICKS_I[from][to][0].y == 0,
              "T1 I teste 0 = (0,0)");
    }

    /* T2 — O piece: srs_try_rotate sempre true, células inalteradas */
    {
        Board b;
        board_clear(&b);
        ActivePiece p = {.type = PIECE_O, .rot = ROT_0, .row = 10, .col = 4};
        int r0[4], c0[4];
        piece_cells(p.type, p.rot, r0, c0);
        for (int i = 0; i < 4; ++i) {
            int ki = -99;
            CHECK(srs_try_rotate(&b, &p, ROTATE_CW, &ki), "T2 O sempre sucede");
            CHECK(ki == 0, "T2 O não testa kick (índice 0)");
            int r1[4], c1[4];
            piece_cells(p.type, p.rot, r1, c1);
            int same = 1;
            for (int k = 0; k < 4; ++k)
                if (p.row + r1[k] != 10 + r0[k] || p.col + c1[k] != 4 + c0[k])
                    same = 0;
            CHECK(same, "T2 células absolutas do O inalteradas");
        }
    }

    /* T3 — campo vazio: rotação usa sempre o teste 0 */
    {
        Board b;
        board_clear(&b);
        for (int t = 0; t < PIECE_COUNT; ++t) {
            if (t == PIECE_O)
                continue;
            ActivePiece p = {.type = (PieceType)t, .rot = ROT_0, .row = 10, .col = 4};
            int ki = -99;
            CHECK(srs_try_rotate(&b, &p, ROTATE_CW, &ki), "T3 rotação livre sempre sucede");
            CHECK(ki == 0, "T3 campo vazio usa sempre o teste 0");
        }
    }

    /* T4 — parede esquerda: I 0->R kicka para longe da parede (teste 2, x=+1) */
    {
        Board b;
        board_clear(&b);
        /* col=-3 é um estado sintético (fora do jogo normal) só p/ isolar o
         * teste do kick: o candidato natural (teste 0) cai fora do campo. */
        ActivePiece p = {.type = PIECE_I, .rot = ROT_0, .row = 10, .col = -3};
        int ki = -99;
        CHECK(srs_try_rotate(&b, &p, ROTATE_CW, &ki), "T4 I deveria kickar para longe da esquerda");
        CHECK(ki == 2, "T4 kick índice 2 (teste 3, offset (+1,0))");
        CHECK(p.col == -2 && p.rot == ROT_R, "T4 nova posição/rotação");
        int rr[4], cc[4];
        piece_cells(p.type, p.rot, rr, cc);
        for (int i = 0; i < 4; ++i)
            CHECK(p.col + cc[i] == 0, "T4 coluna final encostada na parede (col 0)");
    }

    /* T5 — parede direita: J 0->R kicka com offset (-1,0) (teste 1) */
    {
        Board b;
        board_clear(&b);
        ActivePiece p = {.type = PIECE_J, .rot = ROT_0, .row = 10, .col = 8};
        int ki = -99;
        CHECK(srs_try_rotate(&b, &p, ROTATE_CW, &ki), "T5 J deveria kickar para longe da direita");
        CHECK(ki == 1, "T5 kick índice 1, offset (-1,0)");
        CHECK(p.col == 7 && p.rot == ROT_R, "T5 nova posição/rotação");
    }

    /* T6 — CONVERSÃO DE EIXO: o exemplo do contexto §6.
     * J em rot=0, row=10, col=4, girando 0->R. Bloqueado de propósito nos
     * testes 1..4; só o teste 5 (-1,-2) fica livre. */
    {
        Board b;
        board_clear(&b);
        board_set(&b, 10, 5, PIECE_S); /* bloqueia os testes 1 e 2 */
        board_set(&b, 9, 4, PIECE_S);  /* bloqueia o teste 3            */
        board_set(&b, 12, 6, PIECE_S); /* bloqueia o teste 4            */
        ActivePiece p = {.type = PIECE_J, .rot = ROT_0, .row = 10, .col = 4};
        int ki = -99;
        CHECK(srs_try_rotate(&b, &p, ROTATE_CW, &ki), "T6 deveria suceder no teste 5");
        CHECK(ki == 4, "T6 kick índice 4 (o 5º teste, offset (-1,-2))");
        CHECK(p.col == 3, "T6 new_col = col + (-1) = 3");
        CHECK(p.row == 12, "T6 new_row = row - (-2) = row + 2 = 12 — a peça DESCE");
        CHECK(p.rot == ROT_R, "T6 rotação aplicada");
    }

    /* Regressão adicional: transição 0->L da tabela JLSTZ, kick (+1,-2) (E06). */
    {
        Board b;
        board_clear(&b);
        board_set(&b, 10, 5, PIECE_S); /* bloqueia os testes 1 e 2 */
        board_set(&b, 9, 5, PIECE_S);  /* bloqueia o teste 3            */
        board_set(&b, 13, 5, PIECE_S); /* bloqueia o teste 4            */
        ActivePiece p = {.type = PIECE_L, .rot = ROT_0, .row = 10, .col = 4};
        int ki = -99;
        CHECK(srs_try_rotate(&b, &p, ROTATE_CCW, &ki), "0->L deveria suceder no teste 5");
        CHECK(ki == 4, "kick índice 4, offset (+1,-2)");
        CHECK(p.col == 5 && p.row == 12 && p.rot == ROT_L, "posição/rotação final do 0->L");
    }

    /* T7 — poço de largura 1: o I entra girando */
    {
        Board b;
        board_clear(&b);
        for (int col = 0; col < JB_COLS; ++col) {
            if (col == 5) /* o poço */
                continue;
            for (int row = 20; row < JB_TOTAL_ROWS; ++row)
                board_set(&b, row, col, PIECE_L);
        }
        ActivePiece p = {.type = PIECE_I, .rot = ROT_0, .row = 20, .col = 2};
        int ki = -99;
        CHECK(srs_try_rotate(&b, &p, ROTATE_CW, &ki), "T7 I deveria entrar no poço girando");
        CHECK(ki == 2, "T7 kick índice 2 (teste 3, offset (+1,0))");
        CHECK(p.rot == ROT_R, "T7 rotação aplicada");
        int rr[4], cc[4];
        piece_cells(p.type, p.rot, rr, cc);
        for (int i = 0; i < 4; ++i)
            CHECK(p.col + cc[i] == 5, "T7 todos os minos caem na coluna do poço");
    }

    /* T8 — cavidade T: T-spin possível, last_kick_index == 4 */
    {
        Board b;
        board_clear(&b);
        board_set(&b, 12, 5, PIECE_S);
        board_set(&b, 10, 4, PIECE_S);
        ActivePiece p = {.type = PIECE_T, .rot = ROT_0, .row = 10, .col = 4};
        int ki = -99;
        CHECK(srs_try_rotate(&b, &p, ROTATE_CW, &ki), "T8 T-spin deveria suceder");
        CHECK(ki == 4, "T8 last_kick_index == 4");
        CHECK(p.col == 3 && p.row == 12, "T8 posição final via o kick TST");
    }

    /* T9 — totalmente cercada: rotação falha, peça idêntica antes/depois */
    {
        Board b;
        for (int row = 0; row < JB_TOTAL_ROWS; ++row)
            for (int col = 0; col < JB_COLS; ++col)
                board_set(&b, row, col, PIECE_S);
        ActivePiece p = {.type = PIECE_T, .rot = ROT_0, .row = 10, .col = 4};
        ActivePiece before = p;
        int ki = -99;
        CHECK(!srs_try_rotate(&b, &p, ROTATE_CW, &ki), "T9 rotação deveria falhar (cercada)");
        CHECK(ki == -1, "T9 kick índice -1 na falha total");
        CHECK(p.rot == before.rot && p.row == before.row && p.col == before.col,
              "T9 peça intocada após falha");
    }

    /* T10/T11 — 4x CW, 4x CCW, e CW+CCW voltam ao estado inicial */
    {
        Board b;
        board_clear(&b);
        for (int t = 0; t < PIECE_COUNT; ++t) {
            ActivePiece p = {.type = (PieceType)t, .rot = ROT_0, .row = 8, .col = 3};
            for (int i = 0; i < 4; ++i)
                CHECK(srs_try_rotate(&b, &p, ROTATE_CW, NULL), "T10 CW em campo vazio sucede");
            CHECK(p.rot == ROT_0, "T10 4x CW volta a ROT_0");

            for (int i = 0; i < 4; ++i)
                CHECK(srs_try_rotate(&b, &p, ROTATE_CCW, NULL), "T10 CCW em campo vazio sucede");
            CHECK(p.rot == ROT_0, "T10 4x CCW volta a ROT_0");

            CHECK(srs_try_rotate(&b, &p, ROTATE_CW, NULL), "T11 CW");
            CHECK(srs_try_rotate(&b, &p, ROTATE_CCW, NULL), "T11 CCW");
            CHECK(p.rot == ROT_0, "T11 CW seguido de CCW volta ao estado inicial");
        }
    }

    if (fails == 0)
        puts("PASS");
    return fails ? 1 : 0;
}
