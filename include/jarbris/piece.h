#ifndef JARBRIS_PIECE_H
#define JARBRIS_PIECE_H

#include <stdint.h>

#include "jarbris/types.h"

/* Formas das 7 peças nos 4 estados de rotação (SRS).
 *
 * Bounding box 4x4 para todas (E04 T04.1). Bitmask de 16 bits, um nibble por
 * linha, linha 0 = topo; dentro do nibble o bit 0x8 é a coluna 0. O bit n
 * (n de 0 a 15, contado do mais significativo) mapeia para
 * row = n / 4, col = n % 4.
 *
 * Fonte: estados de spawn canônicos do SRS (docs/00 §4). A tabela vive aqui,
 * na E03, porque board_collides depende dela; a E04 usa esta tabela para as
 * regras de spawn, a rotação e o 7-bag. */
extern const uint16_t JB_SHAPES[PIECE_COUNT][4];

/* Preenche out_row/out_col com as células ocupadas. Retorna a contagem (4,
 * ou 0 se `t` for inválido). Nunca escreve além de 4 posições. */
int piece_cells(PieceType t, Rotation r, int out_row[4], int out_col[4]);

/* Minos de um estado, contados direto na bitmask. Deve ser sempre 4 — usado
 * pelos testes para pegar tabela malformada. */
int piece_popcount(PieceType t, Rotation r);

#endif /* JARBRIS_PIECE_H */
