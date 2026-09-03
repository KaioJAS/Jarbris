#include "jarbris/bag.h"

/* Stub da E01. Fisher-Yates + xorshift64 e a pré-geração do próximo saco
 * entram na E04. */

void bag_init(Bag *b, uint64_t seed) {
    for (int i = 0; i < 14; ++i)
        b->bag[i] = PIECE_NONE;
    b->index = 0;
    b->rng_state = seed;
}

PieceType bag_next(Bag *b) {
    (void)b;
    return PIECE_NONE;
}

void bag_peek(const Bag *b, PieceType out[], int count) {
    (void)b;
    for (int i = 0; i < count; ++i)
        out[i] = PIECE_NONE;
}
