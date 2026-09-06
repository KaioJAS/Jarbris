#ifndef JARBRIS_PARTICLES_H
#define JARBRIS_PARTICLES_H

#include <stdbool.h>
#include <stdint.h>

#include "jarbris/config.h"

/* Pool fixo de partículas (E12 T12.4) — zero `malloc` no game loop (A12.4).
 * Puro, sem SDL: posição em pixels (double) e cor em RGB puro (uint8_t),
 * não `SDL_Color`/`SDL_Rect` — render.c é quem desenha, este módulo só
 * simula física (posição/velocidade/vida) e é testável direto via ctest. */

typedef struct {
    double x, y;
    double vx, vy;
    double life;       /* segundos restantes; <= 0 = inativa */
    double life_total; /* duração original — pra render.c calcular o fade */
    uint8_t r, g, b;
} Particle;

typedef struct {
    Particle slots[JB_PARTICLE_POOL];
    int next_slot; /* round-robin: próximo índice a (re)usar */
} ParticleSystem;

void particles_init(ParticleSystem *ps);

/* Emite 1 partícula. SEMPRE escreve em `slots[next_slot]` e avança
 * `next_slot` (mod JB_PARTICLE_POOL) — nunca aloca, nunca estoura o array,
 * mesmo emitindo mais partículas do que o pool tem espaço (T5): o excesso
 * recicla as mais antigas em vez de crescer. */
void particles_emit(ParticleSystem *ps, double x, double y, double vx, double vy, double life,
                    uint8_t r, uint8_t g, uint8_t b);

/* Avança `dt` segundos: aplica gravidade leve (JB_PARTICLE_GRAVITY),
 * desloca por velocidade, decrementa `life`. Partículas com `life <= 0`
 * ficam inertes (x/y param de mudar) até serem recicladas por um emit
 * novo — não precisam de um passo "desativar" à parte, `life <= 0` já é o
 * sinal que render.c usa pra não desenhar. */
void particles_update(ParticleSystem *ps, double dt);

#endif /* JARBRIS_PARTICLES_H */
