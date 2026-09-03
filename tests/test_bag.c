/* test_bag — E04: 7-bag com RNG determinístico próprio. */

#include <stdio.h>
#include <string.h>

#include "jarbris/bag.h"
#include "jarbris/config.h"

static int fails = 0;
#define CHECK(cond, msg)                                                                           \
    do {                                                                                           \
        if (!(cond)) {                                                                             \
            printf("FAIL: %s\n", (msg));                                                           \
            fails++;                                                                               \
        }                                                                                          \
    } while (0)

int main(void) {
    /* T1 — 7 chamadas devolvem uma permutação exata das 7 peças */
    {
        Bag b;
        bag_init(&b, 12345);
        int seen[PIECE_COUNT] = {0};
        for (int i = 0; i < 7; ++i) {
            PieceType p = bag_next(&b);
            CHECK(p >= 0 && p < PIECE_COUNT, "T1 peça no intervalo");
            seen[p]++;
        }
        int ok = 1;
        for (int i = 0; i < PIECE_COUNT; ++i)
            if (seen[i] != 1)
                ok = 0;
        CHECK(ok, "T1 as 7 peças, uma vez cada");
    }

    /* T2 — 700 chamadas: histograma uniforme, 100 cada */
    {
        Bag b;
        bag_init(&b, 99);
        int hist[PIECE_COUNT] = {0};
        for (int i = 0; i < 700; ++i)
            hist[bag_next(&b)]++;
        int ok = 1;
        for (int i = 0; i < PIECE_COUNT; ++i)
            if (hist[i] != 100)
                ok = 0;
        CHECK(ok, "T2 700 chamadas => 100 de cada");
    }

    /* T3 — mesma seed => sequências idênticas */
    {
        Bag a, b;
        bag_init(&a, 0xABCDEF);
        bag_init(&b, 0xABCDEF);
        int ok = 1;
        for (int i = 0; i < 500; ++i)
            if (bag_next(&a) != bag_next(&b))
                ok = 0;
        CHECK(ok, "T3 mesma seed => mesma sequência");
    }

    /* T4 — seeds diferentes => sequências distintas */
    {
        Bag a, b;
        bag_init(&a, 1);
        bag_init(&b, 2);
        int diff = 0;
        for (int i = 0; i < 100; ++i)
            if (bag_next(&a) != bag_next(&b))
                diff = 1;
        CHECK(diff, "T4 seeds diferentes => sequências distintas");
    }

    /* T5 — nunca 3 iguais seguidas em 10.000 peças */
    {
        Bag b;
        bag_init(&b, 555);
        PieceType p0 = bag_next(&b), p1 = bag_next(&b);
        int ok = 1;
        for (int i = 0; i < 10000; ++i) {
            PieceType p2 = bag_next(&b);
            if (p0 == p1 && p1 == p2)
                ok = 0;
            p0 = p1;
            p1 = p2;
        }
        CHECK(ok, "T5 nunca 3 peças iguais consecutivas");
    }

    /* T6 — bag_peek(5) perto do fim do saco atravessa para o próximo */
    {
        Bag b;
        bag_init(&b, 2024);
        for (int i = 0; i < 5; ++i) /* consome até o índice 5 */
            bag_next(&b);
        PieceType peek[5];
        bag_peek(&b, peek, 5);
        /* os 5 próximos bag_next devem coincidir com o peek */
        for (int i = 0; i < 5; ++i)
            CHECK(bag_next(&b) == peek[i], "T6 peek(5) casa com os próximos next");
    }

    /* peek não avança o estado */
    {
        Bag a, b;
        bag_init(&a, 314);
        bag_init(&b, 314);
        PieceType tmp[5];
        bag_peek(&a, tmp, 5);
        bag_peek(&a, tmp, 5);
        for (int i = 0; i < 20; ++i)
            CHECK(bag_next(&a) == bag_next(&b), "peek não deve avançar a bag");
    }

    if (fails == 0)
        puts("PASS");
    return fails ? 1 : 0;
}
