#include "jarbris/bag.h"

/* RNG próprio (xorshift64) — não `rand()` — para que a seed produza a mesma
 * sequência em qualquer plataforma (replays e testes reprodutíveis). */
static uint64_t xs64(uint64_t *s) {
    uint64_t x = *s;
    x ^= x << 13;
    x ^= x >> 7;
    x ^= x << 17;
    *s = x;
    return x;
}

/* Fisher-Yates sobre um array de 7 peças (docs/00 §5). */
static void fill_shuffled(PieceType out[7], uint64_t *rng) {
    for (int i = 0; i < 7; ++i)
        out[i] = (PieceType)i;
    for (int i = 6; i > 0; --i) {
        int j = (int)(xs64(rng) % (uint64_t)(i + 1));
        PieceType tmp = out[i];
        out[i] = out[j];
        out[j] = tmp;
    }
}

void bag_init(Bag *b, uint64_t seed) {
    /* xorshift64 trava em 0 — troca por uma constante não-nula. */
    b->rng_state = seed ? seed : 0x9E3779B97F4A7C15ULL;
    fill_shuffled(&b->bag[0], &b->rng_state);
    fill_shuffled(&b->bag[7], &b->rng_state);
    b->index = 0;
}

PieceType bag_next(Bag *b) {
    PieceType p = b->bag[b->index];
    ++b->index;
    if (b->index == 7) {
        for (int i = 0; i < 7; ++i)
            b->bag[i] = b->bag[i + 7];
        fill_shuffled(&b->bag[7], &b->rng_state);
        b->index = 0;
    }
    return p;
}

void bag_peek(const Bag *b, PieceType out[], int count) {
    /* index em [0,6] e o próximo saco já está em bag[7..13], então
     * bag[index + k] é válido para count até 8. */
    for (int k = 0; k < count; ++k)
        out[k] = b->bag[b->index + k];
}
