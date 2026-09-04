#ifndef JARBRIS_BOARD_H
#define JARBRIS_BOARD_H

#include <stdbool.h>
#include <stdint.h>

#include "jarbris/config.h"
#include "jarbris/types.h"

/* Grid, colisão, travar peça, detectar e remover linhas.
 * Coordenadas: cells[row][col], row 0 = topo do buffer, row cresce para BAIXO.
 * Guarda o PieceType (não bool) para o bloco travado manter a cor. */

typedef struct {
    PieceType cells[JB_TOTAL_ROWS][JB_COLS]; /* PIECE_NONE = vazio */
} Board;

void board_clear(Board *b);

/* row/col dentro do grid inteiro (buffer + área visível). */
bool board_in_bounds(int row, int col);

/* A célula pode receber um mino sem colidir? Paredes e chão => false;
 * qualquer row < 0 (acima do buffer) => true; senão, célula vazia. */
bool board_cell_free(const Board *b, int row, int col);

PieceType board_get(const Board *b, int row, int col);
void board_set(Board *b, int row, int col, PieceType t);

/* true se qualquer célula da peça está fora dos limites laterais/inferior ou
 * sobre uma célula ocupada. Células acima do topo do buffer NÃO colidem. */
bool board_collides(const Board *b, const ActivePiece *p);

/* Grava as 4 células da peça no board com o seu PieceType (E05 T05.4). */
void board_lock_piece(Board *b, const ActivePiece *p);

/* Preenche out_rows (até 4) com os índices das linhas completas, de cima para
 * baixo (row crescente). Retorna a contagem (0..4). Só deve ser chamada logo
 * após um lock. */
int board_find_full_lines(const Board *b, int out_rows[4]);

/* Remove as linhas de `rows` (quaisquer índices, adjacentes ou não) e
 * compacta a pilha: tudo acima desce o número de linhas removidas; o que está
 * abaixo não se move. O topo do buffer fica vazio. Algoritmo de dois
 * ponteiros, de baixo para cima — evita o bug clássico de índice desatualizado
 * ao remover várias linhas de uma vez. */
void board_clear_lines(Board *b, const int rows[], int count);

/* Debug (E03 T03.5): pinta uma célula visível aleatória com `t`.
 * `rng` é um estado xorshift32 do chamador. */
void board_debug_fill(Board *b, PieceType t, uint32_t *rng);

/* Copia `p` e desce a cópia até a posição mais baixa sem colidir — a "sombra"
 * do hard drop (E09 T09.1). Não muta `*p`; type/rot/col preservados, só row
 * muda. */
ActivePiece board_ghost_position(const Board *b, const ActivePiece *p);

#endif /* JARBRIS_BOARD_H */
