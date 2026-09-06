/* test_particles — E12 T12.4: pool fixo, sem alocação em runtime. */

#include <stdio.h>

#include "jarbris/particles.h"

static int fails = 0;
#define CHECK(cond, msg)                                                                           \
    do {                                                                                           \
        if (!(cond)) {                                                                             \
            printf("FAIL: %s\n", (msg));                                                           \
            fails++;                                                                               \
        }                                                                                          \
    } while (0)

int main(void) {
    /* T5 — emitir 300 partículas com pool de 256 não estoura */
    {
        ParticleSystem ps;
        particles_init(&ps);

        for (int i = 0; i < 300; ++i)
            particles_emit(&ps, (double)i, 0.0, 1.0, -1.0, 0.5, 255, 255, 255);

        /* Não crashou (ASan/UBSan pegariam qualquer escrita fora do array em
         * particles_emit) e o round-robin voltou pro começo: as primeiras
         * 44 partículas (300-256) foram recicladas — slot 0 tem os dados da
         * partícula #256, não da #0. */
        CHECK(ps.slots[0].x == 256.0, "T5 excesso recicla do início (round-robin), sem estourar");
        CHECK(ps.next_slot == 300 % JB_PARTICLE_POOL,
              "T5 next_slot continua dentro dos limites do pool depois do excesso");

        int active = 0;
        for (int i = 0; i < JB_PARTICLE_POOL; ++i)
            if (ps.slots[i].life > 0.0)
                active++;
        CHECK(active == JB_PARTICLE_POOL, "T5 pool inteiro ficou ocupado (300 > 256 emitidas)");
    }

    /* Física básica: gravidade puxa vy pra baixo, posição avança, vida cai. */
    {
        ParticleSystem ps;
        particles_init(&ps);
        particles_emit(&ps, 10.0, 10.0, 5.0, -20.0, 1.0, 200, 100, 50);

        particles_update(&ps, 0.1);
        Particle *p = &ps.slots[0];
        CHECK(p->x > 10.0, "posição x avança com vx positivo");
        CHECK(p->vy > -20.0, "gravidade reduz a velocidade vertical pra cima (vy sobe)");
        CHECK(p->life < 1.0 && p->life > 0.0, "vida decresce com o tempo, ainda positiva");

        for (int i = 0; i < 20; ++i) /* mais 2s — passa da vida total de 1s */
            particles_update(&ps, 0.1);
        CHECK(p->life <= 0.0, "vida chega a <=0 e a partícula fica inerte pro render.c ignorar");
    }

    /* particles_init nunca deixa lixo de pilha achando que é uma partícula viva. */
    {
        ParticleSystem ps;
        particles_init(&ps);
        int active = 0;
        for (int i = 0; i < JB_PARTICLE_POOL; ++i)
            if (ps.slots[i].life > 0.0)
                active++;
        CHECK(active == 0, "pool recém-inicializado não tem nenhuma partícula ativa");
    }

    if (fails == 0)
        puts("PASS");
    return fails ? 1 : 0;
}
