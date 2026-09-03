#include "jarbris/game.h"

#include <stddef.h>

#include "jarbris/config.h"
#include "jarbris/srs.h"

void game_init(Game *g, uint64_t seed) {
    g->state = STATE_MENU;
    board_clear(&g->board);

    g->seed = seed;
    bag_init(&g->bag, seed);
    g->has_active = false;

    g->tick = 0;
    g->elapsed = 0.0;
    g->score = 0;
    g->level = 1;
    g->lines_total = 0;
}

bool game_spawn_piece(Game *g) {
    g->active.type = bag_next(&g->bag);
    g->active.rot = ROT_0;
    g->active.col = JB_SPAWN_COL;
    g->active.row = JB_SPAWN_ROW;

    if (board_collides(&g->board, &g->active)) {
        g->has_active = false;
        return false; /* block out — E11 */
    }
    g->has_active = true;
    return true;
}

/* Começa uma partida do zero (campo limpo, bag reembaralhada da semente). */
static void game_start(Game *g) {
    board_clear(&g->board);
    bag_init(&g->bag, g->seed);
    g->has_active = false;
    g->state = STATE_PLAYING;
    game_spawn_piece(g);
}

static void game_play_step(Game *g, const InputState *in) {
    if (in->back_pressed) {
        g->state = STATE_MENU;
        g->has_active = false;
        return;
    }
    if (!g->has_active) {
        game_spawn_piece(g);
        return;
    }
    /* Demo da E04: Enter descarta a peça atual e traz a próxima, sem lock.
     * A E05 substitui isto por gravidade + lock delay + auto-spawn. */
    if (in->confirm_pressed) {
        g->has_active = false;
        return;
    }
    if (in->rot_cw_pressed)
        srs_try_rotate(&g->board, &g->active, ROTATE_CW);
    if (in->rot_ccw_pressed)
        srs_try_rotate(&g->board, &g->active, ROTATE_CCW);
}

void game_update(Game *g, const InputState *in, double dt) {
    g->tick += 1;
    g->elapsed += dt;

    if (in == NULL)
        return;

    switch (g->state) {
    case STATE_MENU:
        if (in->confirm_pressed)
            game_start(g);
        break;

    case STATE_PLAYING:
        game_play_step(g, in);
        break;

    case STATE_COUNTDOWN:
    case STATE_LINE_CLEAR:
    case STATE_PAUSED:
    case STATE_GAME_OVER:
        break;
    }
}
