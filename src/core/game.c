#include "jarbris/game.h"

#include "jarbris/config.h"

/* Stub da E01. O loop de passo fixo, a máquina de estados e a simulação real
 * entram na E02 e nas etapas seguintes. */

void game_init(Game *g) {
    g->state = STATE_MENU;
    board_clear(&g->board);
    g->tick = 0;
    g->elapsed = 0.0;
    g->score = 0;
    g->level = 1;
    g->lines_total = 0;
}

void game_update(Game *g, const InputState *in, double dt) {
    (void)in;
    g->tick += 1;
    g->elapsed += dt;
}
