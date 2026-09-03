#ifndef JARBRIS_BAG_H
#define JARBRIS_BAG_H

#include "jarbris/types.h"

/* 7-bag com RNG determinístico próprio (não rand()).
 * Implementação real: E04 (peças e 7-bag). */

typedef struct {
    PieceType bag[14]; /* [0..6] saco atual, [7..13] próximo saco já embaralhado */
    int index;         /* 0..6 no saco atual; ao chegar a 7, desloca
                          [7..13] -> [0..6] e gera um novo próximo saco       */
    uint64_t rng_state;
} Bag;

void bag_init(Bag *b, uint64_t seed);
PieceType bag_next(Bag *b);
void bag_peek(const Bag *b, PieceType out[], int count);

#endif /* JARBRIS_BAG_H */
