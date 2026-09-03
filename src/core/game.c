#include "jarbris/game.h"

#include <stddef.h>

#include "jarbris/config.h"

void game_init(Game *g) {
    g->state = STATE_MENU;
    board_clear(&g->board);
    g->tick = 0;
    g->elapsed = 0.0;
    g->score = 0;
    g->level = 1;
    g->lines_total = 0;
}

/* Máquina de estados esqueleto da E02. Só MENU e PLAYING fazem algo; os demais
 * estados entram na E07 (LINE_CLEAR) e na E11 (COUNTDOWN/PAUSED/GAME_OVER).
 * Transições desta etapa: MENU --Enter--> PLAYING --Esc--> MENU. */
static void game_step_state(Game *g, const InputState *in) {
    if (in == NULL)
        return;

    switch (g->state) {
    case STATE_MENU:
        if (in->confirm_pressed)
            g->state = STATE_PLAYING;
        break;

    case STATE_PLAYING:
        if (in->back_pressed)
            g->state = STATE_MENU;
        break;

    case STATE_COUNTDOWN:
    case STATE_LINE_CLEAR:
    case STATE_PAUSED:
    case STATE_GAME_OVER:
        break;
    }
}

void game_update(Game *g, const InputState *in, double dt) {
    g->tick += 1;
    g->elapsed += dt;
    game_step_state(g, in);
}
