#include "jarbris/particles.h"

#include <string.h>

void particles_init(ParticleSystem *ps) {
    memset(ps, 0, sizeof(*ps));
}

void particles_emit(ParticleSystem *ps, double x, double y, double vx, double vy, double life,
                    uint8_t r, uint8_t g, uint8_t b) {
    Particle *p = &ps->slots[ps->next_slot];
    p->x = x;
    p->y = y;
    p->vx = vx;
    p->vy = vy;
    p->life = life;
    p->life_total = life;
    p->r = r;
    p->g = g;
    p->b = b;

    ps->next_slot = (ps->next_slot + 1) % JB_PARTICLE_POOL;
}

void particles_update(ParticleSystem *ps, double dt) {
    for (int i = 0; i < JB_PARTICLE_POOL; ++i) {
        Particle *p = &ps->slots[i];
        if (p->life <= 0.0)
            continue;
        p->vy += JB_PARTICLE_GRAVITY * dt;
        p->x += p->vx * dt;
        p->y += p->vy * dt;
        p->life -= dt;
    }
}
