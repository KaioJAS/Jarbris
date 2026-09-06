#include "jarbris/game.h"

#include <stddef.h>

#include "jarbris/config.h"
#include "jarbris/piece.h"
#include "jarbris/scoring.h"
#include "jarbris/srs.h"

static void lock_reset(LockState *l) {
    l->lock_timer = 0.0;
    l->lock_resets = 0;
    l->grounded = false;
}

void game_init(Game *g, uint64_t seed) {
    g->state = STATE_BOOT; /* E12 T12.8: splash antes do menu */
    g->boot_timer = JB_BOOT_SEC;
    board_clear(&g->board);

    g->seed = seed;
    bag_init(&g->bag, seed);
    g->has_active = false;
    g->hold.piece = PIECE_NONE;
    g->hold.used = false;
    g->shift = (ShiftState){0};
    g->shift.das_frames = JB_DAS_FRAMES;
    g->shift.arr_frames = JB_ARR_FRAMES;

    g->gravity_accum = 0.0;
    lock_reset(&g->lock);
    g->clear.count = 0;
    g->clear.timer = 0.0;
    g->clear.duration = JB_CLEAR_ANIM_SEC;
    g->clear.tspin = TSPIN_NONE;
    g->soft_drop_cells = 0;
    g->last_kick_index = -1;
    g->last_rot_from = ROT_0;
    g->last_rot_to = ROT_0;
    g->last_action_was_rotation = false;
    g->b2b_streak = 0;

    g->tick = 0;
    g->elapsed = 0.0;
    g->score = 0;
    g->level = 1;
    g->lines_total = 0;

    g->start_level = JB_LEVEL_MIN;
    g->countdown_timer = 0.0;
    g->topout_reason = TOPOUT_NONE;
    g->play_elapsed = 0.0;

    g->menu_screen = MENU_MAIN;
    g->menu_selection = MENU_ITEM_PLAY;
    g->menu_controls_index = 0;
    g->remap_waiting_key = false;
    g->pending_remap = (PendingRemap){0};
    g->menu_quit_requested = false;

    g->fx = (FxEvents){0};
}

/* Volta pro menu sempre na tela principal — sem isso, sair de uma partida
 * (game over -> Esc) podia devolver o jogador direto pra tela de Controles
 * ou Recordes se fosse lá que ele estivesse antes de jogar. */
static void enter_menu(Game *g) {
    g->state = STATE_MENU;
    g->menu_screen = MENU_MAIN;
}

/* Game over (E11 T11.3). `has_active` cai pra false (não há mais peça em
 * jogo); board/score/level/lines_total ficam como estavam no momento do
 * topout — é isso que a tela de game over (T11.4) mostra. */
static void enter_game_over(Game *g, TopOutReason reason) {
    g->state = STATE_GAME_OVER;
    g->topout_reason = reason;
    g->has_active = false;
    g->fx.game_over_entered = true;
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
    g->last_action_was_rotation = false; /* peça nova ainda não girou (T12.6) */
}

bool game_spawn_piece(Game *g) {
    activate_piece_at_spawn(g, bag_next(&g->bag));

    if (board_collides(&g->board, &g->active)) {
        enter_game_over(g, TOPOUT_BLOCK_OUT);
        return false;
    }
    g->has_active = true;
    g->fx.piece_spawned = true; /* T12.2 fade-in — só spawn normal, não swap do hold */
    return true;
}

/* Início de partida de verdade: reseta tudo (board/bag/hold/shift/score) e
 * entra em STATE_COUNTDOWN em vez de ir direto pra STATE_PLAYING (E11
 * T11.2) — a peça só nasce quando o countdown termina (game_countdown_step),
 * pra não gastar o primeiro tick de jogo com o jogador ainda vendo "3". */
static void start_new_game(Game *g) {
    board_clear(&g->board);
    bag_init(&g->bag, g->seed);
    g->has_active = false;
    g->hold.piece = PIECE_NONE;
    g->hold.used = false;
    /* das_frames/arr_frames NÃO voltam pro macro-padrão aqui: são preferência
     * do jogador (settings.ini, E11 T11.6), não estado transitório de
     * partida — só direction/counters/charged (o "meio" do gesto de mover)
     * precisam zerar entre partidas. */
    g->shift = (ShiftState){.das_frames = g->shift.das_frames, .arr_frames = g->shift.arr_frames};
    g->score = 0;
    g->lines_total = 0;
    g->level = g->start_level;
    g->play_elapsed = 0.0;
    g->topout_reason = TOPOUT_NONE;
    g->last_action_was_rotation = false;
    g->b2b_streak = 0; /* T12.6: nova partida, nenhuma corrente ainda */
    g->state = STATE_COUNTDOWN;
    g->countdown_timer = JB_COUNTDOWN_SEC;
}

/* Pausa -> retomar (T11.5): mesma contagem de 3 do início, mas sem tocar em
 * board/bag/hold/score — a peça ativa fica exatamente onde estava. */
static void enter_countdown_resume(Game *g) {
    g->state = STATE_COUNTDOWN;
    g->countdown_timer = JB_COUNTDOWN_SEC;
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
    g->fx.moved = true; /* T12.7 SFX — só shift lateral, não rotação (ver on_successful_move) */
    g->last_action_was_rotation = false; /* T12.6: mover depois de girar invalida o T-spin */
    return true;
}

/* Decide qual direção deve estar "no comando" neste tick, dado o estado
 * anterior (`s->direction`) e as bordas/estado deste poll. Unifica T10.3
 * (inverter direção) e T10.4 (last-key-wins): uma tecla nova pressionada
 * SEMPRE vence, não importa se a outra direção continua segurada ou acabou
 * de ser solta no mesmo tick — os dois casos do enunciado da spec (inverter
 * = soltar+apertar a oposta; ambas pressionadas = apertar a oposta sem
 * soltar a primeira) caem no mesmo `if (r_pressed) / if (l_pressed)`
 * abaixo, o que é deliberado: do ponto de vista do jogador as duas situações
 * significam a mesma coisa ("quero ir pra direção que acabei de apertar"). */
static int resolve_shift_direction(const ShiftState *s, const InputState *in) {
    bool l_held = in->held[ACT_LEFT], r_held = in->held[ACT_RIGHT];
    bool l_pressed = in->pressed[ACT_LEFT], r_pressed = in->pressed[ACT_RIGHT];

    /* Toque novo neste tick vence imediatamente. Caso as duas nasçam no
     * MESMO tick (não acontece com um teclado físico via input_poll, mas um
     * teste sintético pode construir isso) — desempate arbitrário e
     * documentado: direita vence. Nenhum dos 9 testes cobre esse desempate. */
    if (r_pressed)
        return +1;
    if (l_pressed)
        return -1;

    /* Sem toque novo: se a direção ativa acabou de soltar E a outra ainda
     * está segurada, a outra assume o controle (2ª metade de T10.4 — "soltar
     * a mais recente devolve o controle à que continua pressionada"). */
    if (s->direction == -1 && in->released[ACT_LEFT] && r_held)
        return +1;
    if (s->direction == +1 && in->released[ACT_RIGHT] && l_held)
        return -1;

    /* Direção ativa não está mais segurada e a outra também não está: para. */
    if (s->direction == -1 && !l_held)
        return 0;
    if (s->direction == +1 && !r_held)
        return 0;

    return s->direction; /* nada mudou neste tick — continua igual */
}

/* Move a peça lateralmente com DAS/ARR. Chamada uma vez por tick de
 * STATE_PLAYING, no lugar do antigo bloco de 1-passo-por-tecla. */
static void shift_update(Game *g, const InputState *in) {
    ShiftState *s = &g->shift;
    int desired = resolve_shift_direction(s, in);
    bool captured = desired != 0 && desired != s->direction;

    if (desired == 0) {
        *s = (ShiftState){.das_frames = s->das_frames, .arr_frames = s->arr_frames};
        return;
    }

    if (captured) {
        /* T10.2 passo 1 / T10.3 / T10.4: toque (ou hand-off) move 1 célula
         * na hora e recarrega o DAS do zero — NÃO herda a carga anterior. */
        s->direction = desired;
        try_shift(g, s->direction);
        s->das_counter = 1; /* este próprio tick já conta como 1 frame segurando */
        s->das_charged = false;
        s->arr_counter = 0;
        return;
    }

    /* Sem mudança de direção neste tick: progride DAS/ARR. */
    if (!s->das_charged) {
        s->das_counter++;
        if (s->das_counter >= s->das_frames) {
            s->das_charged = true;
            s->arr_counter = 0;
            if (s->arr_frames == 0) /* T10.7/A10.7: ARR=0 desliza até colidir NESTE tick */
                for (int i = 0; i < JB_COLS && try_shift(g, s->direction); ++i) {
                }
        }
        return;
    }

    if (s->arr_frames == 0) { /* já carregado em tick anterior; ARR=0 é sempre instantâneo */
        for (int i = 0; i < JB_COLS && try_shift(g, s->direction); ++i) {
        }
        return;
    }

    s->arr_counter++;
    if (s->arr_counter >= s->arr_frames) {
        try_shift(g, s->direction);
        s->arr_counter = 0;
    }
}

/* Rotação 180° (E10 T10.5) — extensão fora da Guideline, sem tabela de kick
 * própria. Implementada como duas rotações HORÁRIAS em sequência
 * (rot -> rot+1 -> rot+2): escolha arbitrária (CCW+CCW chegaria no mesmo
 * `rot` final por um caminho de kicks diferente) mas determinística.
 *
 * Atômica por decisão de design: se a 1ª rotação suceder mas a 2ª falhar,
 * desfaz a 1ª — a peça fica exatamente onde estava, mesmo precedente
 * tudo-ou-nada de hold/hard drop (E09). */
static bool try_rotate_180(Game *g) {
    ActivePiece backup = g->active;
    int kick1, kick2;
    if (!srs_try_rotate(&g->board, &g->active, ROTATE_CW, &kick1))
        return false;
    if (!srs_try_rotate(&g->board, &g->active, ROTATE_CW, &kick2)) {
        g->active = backup;
        return false;
    }
    g->last_kick_index = kick2; /* a rotação que efetivamente definiu a posição final */
    return true;
}

/* Trava a peça ativa: grava no board, pontua o drop, detecta line clear e
 * libera o hold. Compartilhado entre o lock delay normal (que decide sozinho
 * QUANDO chamar isso, via o timer) e o hard drop (que chama isso na hora,
 * sem lock delay) — as duas vias têm exatamente a mesma consequência de
 * travar. */
/* E12 T12.6 (opcional): método dos 3 cantos. Só peça T, só se a ÚLTIMA ação
 * antes de travar foi rotação (`last_action_was_rotation`). O pivô SRS do T
 * fica sempre no box-local (1,1) nas 4 rotações (verificado contra
 * JB_SHAPES) — os 4 cantos diagonais em volta dele são o que conta.
 * "Frente" = os 2 cantos do lado pra onde a ponta do T aponta; 3+ cantos
 * ocupados com os 2 da frente = T-spin pleno; 3+ cantos mas <2 da frente =
 * mini, EXCETO se o kick foi o teste 5 (índice 4) de uma transição
 * 0→R/2→L — a regra "3-corner no-kick" promove isso a pleno (kick "TST").
 * Parede/chão contam como "ocupado"; acima do buffer conta como livre. */
static TSpinType detect_tspin(const Game *g) {
    if (g->active.type != PIECE_T || !g->last_action_was_rotation)
        return TSPIN_NONE;

    int pivot_row = g->active.row + 1;
    int pivot_col = g->active.col + 1;

    bool corner[2][2]; /* [0][*]=linha de cima, [1][*]=linha de baixo; [*][0]=col esquerda */
    for (int dr = 0; dr < 2; ++dr) {
        int r = pivot_row + (dr == 0 ? -1 : 1);
        for (int dc = 0; dc < 2; ++dc) {
            int c = pivot_col + (dc == 0 ? -1 : 1);
            if (c < 0 || c >= JB_COLS || r >= JB_TOTAL_ROWS)
                corner[dr][dc] = true; /* parede ou chão: ocupado */
            else if (r < 0)
                corner[dr][dc] = false; /* acima do buffer: ar livre */
            else
                corner[dr][dc] = board_get(&g->board, r, c) != PIECE_NONE;
        }
    }

    bool front[2], back[2];
    switch (g->active.rot) {
    case ROT_0: /* ponta pra cima */
        front[0] = corner[0][0];
        front[1] = corner[0][1];
        back[0] = corner[1][0];
        back[1] = corner[1][1];
        break;
    case ROT_R: /* ponta pra direita */
        front[0] = corner[0][1];
        front[1] = corner[1][1];
        back[0] = corner[0][0];
        back[1] = corner[1][0];
        break;
    case ROT_2: /* ponta pra baixo */
        front[0] = corner[1][0];
        front[1] = corner[1][1];
        back[0] = corner[0][0];
        back[1] = corner[0][1];
        break;
    case ROT_L: /* ponta pra esquerda */
    default:
        front[0] = corner[0][0];
        front[1] = corner[1][0];
        back[0] = corner[0][1];
        back[1] = corner[1][1];
        break;
    }

    int front_count = (front[0] ? 1 : 0) + (front[1] ? 1 : 0);
    int back_count = (back[0] ? 1 : 0) + (back[1] ? 1 : 0);
    if (front_count + back_count < 3)
        return TSPIN_NONE;
    if (front_count == 2)
        return TSPIN_FULL;

    bool tst_kick =
        g->last_kick_index == 4 && ((g->last_rot_from == ROT_0 && g->last_rot_to == ROT_R) ||
                                    (g->last_rot_from == ROT_2 && g->last_rot_to == ROT_L));
    return tst_kick ? TSPIN_FULL : TSPIN_MINI;
}

static void lock_active_piece(Game *g, int drop_cells, bool hard) {
    /* E11 T11.3: lock out — as 4 células travaram inteiramente acima da área
     * visível (todas com row < JB_BUFFER_ROWS). Calculado ANTES de
     * board_lock_piece só por clareza; a checagem em si só lê g->active, que
     * board_lock_piece não muda. */
    int rows4[4], cols4[4];
    int n = piece_cells(g->active.type, g->active.rot, rows4, cols4);
    bool lock_out = true;
    for (int i = 0; i < n; ++i)
        if (g->active.row + rows4[i] >= JB_BUFFER_ROWS)
            lock_out = false;

    /* T12.6: classificado ANTES de board_lock_piece só por hábito de ordem
     * (não muda nada — os 4 cantos diagonais nunca coincidem com as 4
     * células ortogonais da própria peça, então o estado do board nesses
     * cantos é o mesmo antes/depois de gravar a peça). */
    TSpinType tspin = detect_tspin(g);

    board_lock_piece(&g->board, &g->active);
    g->has_active = false; /* próxima peça (ou o clear) resolve no tick seguinte */
    g->hold.used = false;  /* E09 A09.9: libera assim que a peça trava */

    g->fx.piece_locked = true;      /* T12.2: flash + squash, sempre que trava */
    g->fx.locked_piece = g->active; /* retrato — g->active continua válido até o próximo spawn */
    if (hard)
        g->fx.hard_drop = true; /* T12.2: rastro + shake leve */

    g->score += scoring_drop(drop_cells, hard);
    g->soft_drop_cells = 0;

    if (lock_out) {
        enter_game_over(g, TOPOUT_LOCK_OUT);
        return;
    }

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
        g->clear.tspin = tspin; /* lido de volta em game_line_clear_step, onde o score entra */
        if (count == 4)
            g->fx.quad = true; /* T12.2: flash forte + shake + partículas */
    } else if (tspin != TSPIN_NONE) {
        /* T-spin SEM linha: não existe STATE_LINE_CLEAR pra segurar isso até
         * depois, então pontua na hora. Não mexe em b2b_streak — um spin sem
         * linha não quebra a corrente (docs/00 §7), mas também não a
         * estende sozinho (não limpou nada pra "encadear" de verdade). */
        int bonus = (tspin == TSPIN_FULL ? JB_SCORE_TSPIN : JB_SCORE_TSPIN_MINI) * g->level;
        g->score += bonus;
        g->fx.score_popup = true;
        g->fx.score_popup_amount = bonus;
        g->fx.score_popup_row = g->active.row + 1; /* linha do pivô */
        g->fx.score_popup_tspin = tspin;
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
    g->fx.hold_used = true; /* T12.2: slot pisca + peça "entra" nele */

    /* Mesma regra de block out do spawn normal (game_spawn_piece, E11 T11.3):
     * a peça que sai do hold pode nascer colidindo se a pilha estiver alta
     * o bastante. */
    if (board_collides(&g->board, &g->active))
        enter_game_over(g, TOPOUT_BLOCK_OUT);
    else
        g->has_active = true;
}

static void game_play_step(Game *g, const InputState *in) {
    if (in->pressed[ACT_PAUSE]) { /* E11 T11.5: pausa de verdade, não mais volta pro menu */
        g->state = STATE_PAUSED;
        return;
    }
    if (!g->has_active) {
        game_spawn_piece(g);
        return;
    }

    /* 0a. Hold — antes de mover/girar/cair; troca a peça inteira. */
    if (in->pressed[ACT_HOLD]) {
        handle_hold(g);
        return;
    }

    /* 0b. Hard drop — teleporta pra posição do ghost e trava JÁ, sem passar
     *     pelo timer de lock delay normal (T09.2: não reusar esse caminho). */
    if (in->pressed[ACT_HARD_DROP]) {
        ActivePiece ghost = board_ghost_position(&g->board, &g->active);
        int cells = ghost.row - g->active.row;
        g->active = ghost;
        lock_active_piece(g, cells, true);
        return;
    }

    /* 1. Movimento lateral com DAS/ARR (E10 T10.2-T10.4). */
    shift_update(g, in);

    /* 2. Rotação com wall kicks (docs/00 §6) + 180° (E10 T10.5). Rotação que
     *    falha não consome move reset; a que sucede conta como qualquer
     *    outro movimento. */
    if (in->pressed[ACT_ROT_180]) {
        g->last_rot_from = g->active.rot;
        g->last_rot_to = (Rotation)(((int)g->active.rot + 2) % 4);
        if (try_rotate_180(g)) {
            on_successful_move(g);
            g->fx.rotated = true;               /* T12.7 SFX */
            g->last_action_was_rotation = true; /* T12.6 */
        }
    } else if (in->pressed[ACT_ROT_CW] || in->pressed[ACT_ROT_CCW]) {
        RotationDir dir = in->pressed[ACT_ROT_CW] ? ROTATE_CW : ROTATE_CCW;
        g->last_rot_from = g->active.rot;
        g->last_rot_to = (Rotation)(((int)g->active.rot + (dir == ROTATE_CW ? 1 : 3)) % 4);
        if (srs_try_rotate(&g->board, &g->active, dir, &g->last_kick_index)) {
            on_successful_move(g);
            g->fx.rotated = true;               /* T12.7 SFX */
            g->last_action_was_rotation = true; /* T12.6 */
        }
    }

    /* 3. Gravidade acumulada. `while` (não `if`): em nível alto o delay fica
     *    menor que o dt fixo e a peça desce várias linhas por tick. */
    double delay = gravity_delay_seconds(g->level);
    if (in->held[ACT_SOFT_DROP]) {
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
        if (in->held[ACT_SOFT_DROP]) /* pontos de soft drop somam só no lock (T08.2) */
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
        int gained = scoring_line_clear((ClearType)g->clear.count, g->level);
        if (g->clear.tspin != TSPIN_NONE) /* T12.6: bônus de T-spin somado à tabela normal */
            gained +=
                (g->clear.tspin == TSPIN_FULL ? JB_SCORE_TSPIN : JB_SCORE_TSPIN_MINI) * g->level;

        /* T12.6 Back-to-Back: quad ou T-spin conta como "difícil". A 1ª
         * peça difícil de uma corrente só a COMEÇA (b2b_streak 0 -> 1), sem
         * multiplicador ainda — precisa de uma 2ª consecutiva pra valer
         * ×1.5. Qualquer clear NÃO-difícil (single/double/triple normal)
         * quebra a corrente. Um lock sem clear nenhum não passa por aqui,
         * então não interfere na corrente (correto: só CLEARS fracos
         * quebram, não locks vazios). */
        bool difficult = g->clear.count == 4 || g->clear.tspin != TSPIN_NONE;
        if (difficult) {
            if (g->b2b_streak > 0)
                gained = (int)(gained * JB_B2B_MULTIPLIER);
            g->b2b_streak++;
        } else {
            g->b2b_streak = 0;
        }

        g->score += gained;

        g->fx.score_popup = true; /* T12.5: "+800" etc, sobe e some perto da linha */
        g->fx.score_popup_amount = gained;
        g->fx.score_popup_row = g->clear.rows[0];
        g->fx.score_popup_tspin = g->clear.tspin;

        board_clear_lines(&g->board, g->clear.rows, g->clear.count);
        g->lines_total += g->clear.count;

        /* E11 T11.8/A11.10: nível inicial mais alto não reduz as linhas
         * necessárias pro próximo — a curva natural (scoring_level_for_lines,
         * 10 linhas/nível a partir do 1) continua valendo por baixo, só com
         * um piso em start_level. Começando no 5: scoring_level_for_lines
         * só ultrapassa 5 aos 50 lines_total (1 + 50/10 = 6), exatamente como
         * a spec pede — sem precisar mudar scoring.c nem seus testes. */
        int level_before = g->level;
        int natural_level = scoring_level_for_lines(g->lines_total);
        g->level = (natural_level > g->start_level) ? natural_level : g->start_level;
        if (g->level > level_before)
            g->fx.level_up = true; /* T12.2: pulso na borda + texto subindo */

        g->clear.count = 0;
        g->clear.tspin = TSPIN_NONE;
        g->state = STATE_PLAYING;
        game_spawn_piece(g);
    }
}

/* E12 T12.8: splash "JARBRIS" ao abrir. Some sozinho depois de JB_BOOT_SEC,
 * ou na hora se o jogador apertar Enter/qualquer Action mapeada — não faz
 * sentido segurar alguém que já quer jogar. */
static void game_boot_step(Game *g, const InputState *in) {
    g->boot_timer -= JB_FIXED_DT;

    bool skip = g->boot_timer <= 0.0 || in->confirm_pressed;
    for (int a = 0; !skip && a < ACT_COUNT; ++a)
        if (in->pressed[a])
            skip = true;

    if (skip)
        enter_menu(g);
}

/* E11 T11.2: contagem regressiva antes de jogar (do menu) ou ao retomar
 * (da pausa). Input de movimento é ignorado (nem lido); só o timer conta.
 * Ao chegar a 0: se ainda não há peça ativa (início de partida), nasce uma;
 * se já há (retomando da pausa, peça congelada onde estava), só destrava. */
static void game_countdown_step(Game *g) {
    g->countdown_timer -= JB_FIXED_DT;
    if (g->countdown_timer <= 0.0) {
        g->state = STATE_PLAYING;
        if (!g->has_active)
            game_spawn_piece(g);
    }
}

/* E11 T11.5/A11.11: pausa congela TUDO — esta função não toca em nenhum
 * timer de jogo (gravity_accum, lock, clear), só olha se o jogador pediu
 * pra retomar. */
static void game_paused_step(Game *g, const InputState *in) {
    if (in->pressed[ACT_PAUSE])
        enter_countdown_resume(g);
}

/* E11 T11.4: da tela de game over, R reinicia (nova partida, novo countdown)
 * e Esc/P volta ao menu. */
static void game_over_step(Game *g, const InputState *in) {
    if (in->pressed[ACT_RESTART])
        start_new_game(g);
    else if (in->pressed[ACT_PAUSE])
        enter_menu(g);
}

/* E11 T11.7: navegação de MENU_MAIN. Reaproveita Action já existentes em vez
 * de inventar ACT_UP/ACT_DOWN só pro menu — ACT_ROT_CW (Up/X) e
 * ACT_SOFT_DROP (Down) não têm efeito nenhum fora de STATE_PLAYING mesmo,
 * então usá-los aqui não conflita com o jogo. */
static void game_menu_main_step(Game *g, const InputState *in) {
    if (in->pressed[ACT_ROT_CW])
        g->menu_selection = (g->menu_selection - 1 + MENU_ITEM_COUNT) % MENU_ITEM_COUNT;
    if (in->pressed[ACT_SOFT_DROP])
        g->menu_selection = (g->menu_selection + 1) % MENU_ITEM_COUNT;

    if (g->menu_selection == MENU_ITEM_LEVEL) {
        if (in->pressed[ACT_LEFT] && g->start_level > JB_LEVEL_MIN)
            g->start_level--;
        if (in->pressed[ACT_RIGHT] && g->start_level < JB_LEVEL_MAX)
            g->start_level++;
    }

    if (!in->confirm_pressed)
        return;
    switch ((MenuItem)g->menu_selection) {
    case MENU_ITEM_PLAY:
        start_new_game(g);
        break;
    case MENU_ITEM_LEVEL:
        break; /* Enter não faz nada aqui — quem ajusta é Left/Right */
    case MENU_ITEM_CONTROLS:
        g->menu_screen = MENU_CONTROLS;
        g->menu_controls_index = 0;
        break;
    case MENU_ITEM_RECORDS:
        g->menu_screen = MENU_RECORDS;
        break;
    case MENU_ITEM_QUIT:
        g->menu_quit_requested = true;
        break;
    case MENU_ITEM_COUNT:
        break;
    }
}

/* E11 T11.6: navegação + captura de remapeamento em MENU_CONTROLS.
 * game.c só registra a intenção em g->pending_remap — main.c aplica de
 * verdade (ver game.h, PendingRemap). */
static void game_menu_controls_step(Game *g, const InputState *in) {
    if (g->remap_waiting_key) {
        if (in->pressed[ACT_PAUSE]) { /* Esc cancela a captura — checado ANTES do
                                       * scancode bruto, senão o próprio Esc
                                       * viraria o novo bind em vez de cancelar. */
            g->remap_waiting_key = false;
            return;
        }
        if (in->last_scancode_pressed >= 0) {
            g->pending_remap.pending = true;
            g->pending_remap.action = (Action)g->menu_controls_index;
            g->pending_remap.scancode = in->last_scancode_pressed;
            g->remap_waiting_key = false;
        }
        return;
    }

    if (in->pressed[ACT_PAUSE]) {
        g->menu_screen = MENU_MAIN;
        return;
    }
    if (in->pressed[ACT_ROT_CW])
        g->menu_controls_index = (g->menu_controls_index - 1 + ACT_COUNT) % ACT_COUNT;
    if (in->pressed[ACT_SOFT_DROP])
        g->menu_controls_index = (g->menu_controls_index + 1) % ACT_COUNT;
    if (in->confirm_pressed)
        g->remap_waiting_key = true;
}

static void game_menu_records_step(Game *g, const InputState *in) {
    if (in->pressed[ACT_PAUSE])
        g->menu_screen = MENU_MAIN;
}

static void game_menu_step(Game *g, const InputState *in) {
    switch (g->menu_screen) {
    case MENU_MAIN:
        game_menu_main_step(g, in);
        break;
    case MENU_CONTROLS:
        game_menu_controls_step(g, in);
        break;
    case MENU_RECORDS:
        game_menu_records_step(g, in);
        break;
    }
}

void game_update(Game *g, const InputState *in, double dt) {
    g->tick += 1;
    g->elapsed += dt;

    if (in == NULL)
        return;

    if (g->state == STATE_PLAYING || g->state == STATE_LINE_CLEAR)
        g->play_elapsed += dt;

    switch (g->state) {
    case STATE_BOOT:
        game_boot_step(g, in);
        break;

    case STATE_MENU:
        game_menu_step(g, in);
        break;

    case STATE_COUNTDOWN:
        game_countdown_step(g);
        break;

    case STATE_PLAYING:
        game_play_step(g, in);
        break;

    case STATE_LINE_CLEAR:
        game_line_clear_step(g);
        break;

    case STATE_PAUSED:
        game_paused_step(g, in);
        break;

    case STATE_GAME_OVER:
        game_over_step(g, in);
        break;
    }
}
