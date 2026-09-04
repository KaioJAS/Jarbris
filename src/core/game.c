#include "jarbris/game.h"

#include <stddef.h>

#include "jarbris/config.h"
#include "jarbris/scoring.h"
#include "jarbris/srs.h"

static void lock_reset(LockState *l) {
    l->lock_timer = 0.0;
    l->lock_resets = 0;
    l->grounded = false;
}

void game_init(Game *g, uint64_t seed) {
    g->state = STATE_MENU;
    board_clear(&g->board);

    g->seed = seed;
    bag_init(&g->bag, seed);
    g->has_active = false;
    g->hold.piece = PIECE_NONE;
    g->hold.used = false;

    g->gravity_accum = 0.0;
    lock_reset(&g->lock);
    g->clear.count = 0;
    g->clear.timer = 0.0;
    g->clear.duration = JB_CLEAR_ANIM_SEC;
    g->soft_drop_cells = 0;
    g->last_kick_index = -1;
    g->last_rot_from = ROT_0;
    g->last_rot_to = ROT_0;

    g->tick = 0;
    g->elapsed = 0.0;
    g->score = 0;
    g->level = 1;
    g->lines_total = 0;
}

/* Miolo comum entre game_spawn_piece e o hold: posiciona `type` no estado de
 * spawn (ROT_0, col/row de config.h) e reseta os acumuladores de queda/lock
 * (E09 T09.3: "a peça que sai do hold nasce no estado de spawn"). NÃO decide
 * has_active — o chamador decide o que fazer em caso de colisão (block out). */
static void activate_piece_at_spawn(Game *g, PieceType type) {
    g->active.type = type;
    g->active.rot = ROT_0;
    g->active.col = JB_SPAWN_COL;
    g->active.row = JB_SPAWN_ROW;

    g->gravity_accum = 0.0;
    lock_reset(&g->lock);
    g->soft_drop_cells = 0;
}

bool game_spawn_piece(Game *g) {
    activate_piece_at_spawn(g, bag_next(&g->bag));

    if (board_collides(&g->board, &g->active)) {
        g->has_active = false;
        return false; /* block out — E11 */
    }
    g->has_active = true;
    return true;
}

static void game_start(Game *g) {
    board_clear(&g->board);
    bag_init(&g->bag, g->seed);
    g->has_active = false;
    g->hold.piece = PIECE_NONE;
    g->hold.used = false;
    g->state = STATE_PLAYING;
    game_spawn_piece(g);
}

static bool piece_can_fall(const Game *g) {
    ActivePiece down = g->active;
    down.row += 1;
    return !board_collides(&g->board, &down);
}

/* Movimento/rotação bem-sucedidos com a peça apoiada contam como move reset,
 * até JB_LOCK_RESET_LIMIT vezes (docs/00 §10). */
static void on_successful_move(Game *g) {
    if (g->lock.grounded && g->lock.lock_resets < JB_LOCK_RESET_LIMIT) {
        g->lock.lock_timer = 0.0;
        g->lock.lock_resets += 1;
    }
}

static bool try_shift(Game *g, int dcol) {
    ActivePiece cand = g->active;
    cand.col += dcol;
    if (board_collides(&g->board, &cand))
        return false;
    g->active = cand;
    on_successful_move(g);
    return true;
}

/* Trava a peça ativa: grava no board, pontua o drop, detecta line clear e
 * libera o hold. Compartilhado entre o lock delay normal (que decide sozinho
 * QUANDO chamar isso, via o timer) e o hard drop (que chama isso na hora,
 * sem lock delay) — as duas vias têm exatamente a mesma consequência de
 * travar. */
static void lock_active_piece(Game *g, int drop_cells, bool hard) {
    board_lock_piece(&g->board, &g->active);
    g->has_active = false; /* próxima peça (ou o clear) resolve no tick seguinte */
    g->hold.used = false;  /* E09 A09.9: libera assim que a peça trava */

    g->score += scoring_drop(drop_cells, hard);
    g->soft_drop_cells = 0;

    int rows[4];
    int count = board_find_full_lines(&g->board, rows);
    if (count > 0) {
        g->state = STATE_LINE_CLEAR;
        g->clear.count = count;
        for (int i = 0; i < count; ++i)
            g->clear.rows[i] = rows[i];
        g->clear.timer = 0.0;
        g->clear.duration =
            (count == 4) ? JB_CLEAR_ANIM_SEC * JB_CLEAR_ANIM_QUAD_MULT : JB_CLEAR_ANIM_SEC;
    }
}

/* Hold (E09 T09.3 / docs §12). `used` trava até o próximo lock_active_piece.
 * Hold vazio: guarda a atual, puxa a PRÓXIMA da bag (a mesma bag que
 * alimenta bag_peek — não existe fila paralela pra desincronizar).
 * Hold ocupado: troca a atual pela guardada; a bag não é tocada. */
static void handle_hold(Game *g) {
    if (g->hold.used)
        return; /* A09.8: segundo hold na mesma peça é ignorado */

    PieceType current = g->active.type;
    if (g->hold.piece == PIECE_NONE) {
        g->hold.piece = current;
        activate_piece_at_spawn(g, bag_next(&g->bag));
    } else {
        PieceType swapped = g->hold.piece;
        g->hold.piece = current;
        activate_piece_at_spawn(g, swapped);
    }
    g->hold.used = true;

    /* Mesma regra de block out do spawn normal (game_spawn_piece) — trava
     * silenciosamente; game over de verdade é E11. */
    g->has_active = !board_collides(&g->board, &g->active);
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

    /* 0a. Hold — antes de mover/girar/cair; troca a peça inteira. */
    if (in->hold_pressed) {
        handle_hold(g);
        return;
    }

    /* 0b. Hard drop — teleporta pra posição do ghost e trava JÁ, sem passar
     *     pelo timer de lock delay normal (T09.2: não reusar esse caminho). */
    if (in->hard_drop_pressed) {
        ActivePiece ghost = board_ghost_position(&g->board, &g->active);
        int cells = ghost.row - g->active.row;
        g->active = ghost;
        lock_active_piece(g, cells, true);
        return;
    }

    /* 1. Movimento lateral — um passo por tecla (DAS/ARR só na E10). */
    if (in->move_left_pressed)
        try_shift(g, -1);
    if (in->move_right_pressed)
        try_shift(g, +1);

    /* 2. Rotação com wall kicks (docs/00 §6). Rotação que falha não consome
     *    move reset; a que sucede conta como qualquer outro movimento. */
    if (in->rot_cw_pressed || in->rot_ccw_pressed) {
        RotationDir dir = in->rot_cw_pressed ? ROTATE_CW : ROTATE_CCW;
        g->last_rot_from = g->active.rot;
        g->last_rot_to = (Rotation)(((int)g->active.rot + (dir == ROTATE_CW ? 1 : 3)) % 4);
        if (srs_try_rotate(&g->board, &g->active, dir, &g->last_kick_index))
            on_successful_move(g);
    }

    /* 3. Gravidade acumulada. `while` (não `if`): em nível alto o delay fica
     *    menor que o dt fixo e a peça desce várias linhas por tick. */
    double delay = gravity_delay_seconds(g->level);
    if (in->soft_drop_held) {
        double sd = delay / JB_SOFT_DROP_FACTOR;
        if (sd < delay) /* piso: nunca mais lento que a gravidade natural */
            delay = sd;
    }

    g->gravity_accum += JB_FIXED_DT;
    for (int steps = 0; g->gravity_accum >= delay && steps < JB_TOTAL_ROWS; ++steps) {
        if (!piece_can_fall(g)) {
            g->gravity_accum = 0.0;
            break;
        }
        g->active.row += 1;
        g->gravity_accum -= delay;
        if (in->soft_drop_held) /* pontos de soft drop somam só no lock (T08.2) */
            g->soft_drop_cells += 1;
    }

    /* 4. Apoio e lock delay. */
    if (piece_can_fall(g)) {
        g->lock.grounded = false;
        g->lock.lock_timer = 0.0;
    } else {
        if (!g->lock.grounded) {
            g->lock.grounded = true;
            g->lock.lock_timer = 0.0;
        }
        g->lock.lock_timer += JB_FIXED_DT;
        if (g->lock.lock_timer >= JB_LOCK_DELAY_SEC)
            lock_active_piece(g, g->soft_drop_cells, false);
    }
}

/* E07 T07.3: a simulação pausa — só o timer da animação avança. Input de
 * movimento é ignorado (nem sequer é lido aqui). */
static void game_line_clear_step(Game *g) {
    g->clear.timer += JB_FIXED_DT;
    if (g->clear.timer >= g->clear.duration) {
        /* T08.1/A08.3: pontua com o nível ANTERIOR ao clear — por isso o
         * score é calculado antes de tocar em g->level, sempre. */
        g->score += scoring_line_clear((ClearType)g->clear.count, g->level);

        board_clear_lines(&g->board, g->clear.rows, g->clear.count);
        g->lines_total += g->clear.count;
        g->level = scoring_level_for_lines(g->lines_total);

        g->clear.count = 0;
        g->state = STATE_PLAYING;
        game_spawn_piece(g);
    }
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

    case STATE_LINE_CLEAR:
        game_line_clear_step(g);
        break;

    case STATE_COUNTDOWN:
    case STATE_PAUSED:
    case STATE_GAME_OVER:
        break;
    }
}
