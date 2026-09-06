/* test_game — E02: máquina de estados; E04: spawn; E07: STATE_LINE_CLEAR.
 * A E09 acrescenta aqui os testes de ghost / hold / next queue. */

#include <stdio.h>

#include "jarbris/bag.h"
#include "jarbris/board.h"
#include "jarbris/config.h"
#include "jarbris/game.h"
#include "jarbris/input.h"
#include "jarbris/piece.h"

static int fails = 0;
#define CHECK(cond, msg)                                                                           \
    do {                                                                                           \
        if (!(cond)) {                                                                             \
            printf("FAIL: %s\n", (msg));                                                           \
            fails++;                                                                               \
        }                                                                                          \
    } while (0)

static InputState none(void) {
    InputState in = {0};
    in.debug_fill = -1;
    in.last_scancode_pressed = -1;
    return in;
}

/* E12 T12.8: game_init agora começa em STATE_BOOT (splash), não mais direto
 * em STATE_MENU — qualquer Action pressionada (ou confirm_pressed) pula o
 * boot na hora (game_boot_step). Testes que só querem chegar no menu usam
 * isto em vez de reimplementar o pulo em cada lugar. */
static void init_past_boot(Game *g, uint64_t seed) {
    game_init(g, seed);
    InputState skip = none();
    skip.confirm_pressed = true;
    game_update(g, &skip, 1.0 / 60.0);
}

int main(void) {
    Game g;

    /* --- E12 T12.8: boot --- */
    game_init(&g, 42);
    CHECK(g.state == STATE_BOOT, "game_init começa em STATE_BOOT (splash)");

    game_update(&g, NULL, 1.0 / 60.0);
    CHECK(g.state == STATE_BOOT && g.tick == 1, "game_update(NULL) não transiciona");

    InputState any_key = none();
    any_key.pressed[ACT_LEFT] = true; /* qualquer Action pula o boot, não só confirm_pressed */
    game_update(&g, &any_key, 1.0 / 60.0);
    CHECK(g.state == STATE_MENU, "qualquer Action durante o boot pula pro menu");

    /* --- E02/E11: máquina de estados (a partir daqui, sempre via init_past_boot) --- */
    init_past_boot(&g, 42);
    CHECK(g.state == STATE_MENU, "init_past_boot chega em STATE_MENU");

    InputState in = none();
    in.confirm_pressed = true;
    game_update(&g, &in, 1.0 / 60.0);
    CHECK(g.state == STATE_COUNTDOWN, "Enter no MENU vai para COUNTDOWN (E11 T11.2)");
    CHECK(!g.has_active, "nenhuma peça nasce enquanto o countdown roda");

    InputState idle_cd = none();
    int cd_ticks = 0;
    while (g.state == STATE_COUNTDOWN && cd_ticks < 300) {
        game_update(&g, &idle_cd, 1.0 / 60.0);
        cd_ticks++;
    }
    CHECK(g.state == STATE_PLAYING, "countdown termina em STATE_PLAYING");
    CHECK(cd_ticks >= 175 && cd_ticks <= 185,
          "A11.2 countdown dura ~JB_COUNTDOWN_SEC (3s ~ 180 ticks)");

    /* --- E04: spawn --- */
    CHECK(g.has_active, "ao sair do countdown nasce uma peça");
    CHECK(g.fx.piece_spawned, "E12 T12.2: spawn dispara fx.piece_spawned");
    CHECK(g.active.rot == ROT_0, "peça nasce em ROT_0");
    CHECK(g.active.col == JB_SPAWN_COL, "peça nasce na coluna de spawn");
    CHECK(g.active.type >= PIECE_I && g.active.type < PIECE_COUNT, "tipo de peça válido");

    /* --- E11 T11.5: PLAYING --Esc--> PAUSED --Esc--> COUNTDOWN --> PLAYING --- */
    ActivePiece before_pause = g.active;
    in = none();
    in.pressed[ACT_PAUSE] = true;
    game_update(&g, &in, 1.0 / 60.0);
    CHECK(g.state == STATE_PAUSED, "Esc no PLAYING vai para PAUSED, não mais MENU");

    double gravity_before_pause = g.gravity_accum;
    InputState idle_pause = none();
    for (int t = 0; t < 100; ++t)
        game_update(&g, &idle_pause, 1.0 / 60.0);
    CHECK(g.gravity_accum == gravity_before_pause,
          "A11.11 gravity_accum não avança em 100 ticks pausado");
    CHECK(g.active.row == before_pause.row && g.active.col == before_pause.col,
          "A11.11 peça ativa congelada durante a pausa");

    in = none();
    in.pressed[ACT_PAUSE] = true;
    game_update(&g, &in, 1.0 / 60.0);
    CHECK(g.state == STATE_COUNTDOWN, "retomar da pausa passa por um novo countdown");
    CHECK(g.active.row == before_pause.row && g.active.col == before_pause.col,
          "retomar preserva a peça exatamente onde estava, sem respawnar");

    cd_ticks = 0;
    while (g.state == STATE_COUNTDOWN && cd_ticks < 300) {
        game_update(&g, &idle_cd, 1.0 / 60.0);
        cd_ticks++;
    }
    CHECK(g.state == STATE_PLAYING, "countdown de retomada também termina em PLAYING");

    /* --- E11 T11.3: block out => STATE_GAME_OVER / TOPOUT_BLOCK_OUT --- */
    game_init(&g, 7);
    for (int r = 0; r < JB_TOTAL_ROWS; ++r)
        for (int c = 0; c < JB_COLS; ++c)
            g.board.cells[r][c] = PIECE_Z;
    CHECK(!game_spawn_piece(&g), "spawn em campo lotado retorna false");
    CHECK(!g.has_active, "block out deixa has_active = false");
    CHECK(g.state == STATE_GAME_OVER, "T2 block out entra em STATE_GAME_OVER");
    CHECK(g.topout_reason == TOPOUT_BLOCK_OUT, "T2 motivo registrado é TOPOUT_BLOCK_OUT");
    CHECK(g.fx.game_over_entered, "E12 T12.2: block out dispara fx.game_over_entered");

    /* --- E11 T11.3: lock out => STATE_GAME_OVER / TOPOUT_LOCK_OUT ---
     * Pilha bloqueando exatamente na fronteira do buffer (linha visível 0,
     * cols do O) força o ghost a parar 2 linhas acima — inteiramente dentro
     * do buffer, mesmo a peça tendo "nascido" ainda mais acima (row=-2, uma
     * posição só alcançável via manipulação direta de teste, não por spawn
     * normal — spawn sempre toca pelo menos 1 linha visível). */
    {
        game_init(&g, 60);
        g.state = STATE_PLAYING;
        board_clear(&g.board);
        board_set(&g.board, JB_BUFFER_ROWS, JB_SPAWN_COL + 1, PIECE_Z);
        board_set(&g.board, JB_BUFFER_ROWS, JB_SPAWN_COL + 2, PIECE_Z);
        g.active = (ActivePiece){.type = PIECE_O, .rot = ROT_0, .row = -2, .col = JB_SPAWN_COL};
        g.has_active = true;

        InputState hd = none();
        hd.held[ACT_HARD_DROP] = true;
        hd.pressed[ACT_HARD_DROP] = true;
        game_update(&g, &hd, 1.0 / 60.0);

        CHECK(g.state == STATE_GAME_OVER, "T3 lock out entra em STATE_GAME_OVER");
        CHECK(g.topout_reason == TOPOUT_LOCK_OUT, "T3 motivo registrado é TOPOUT_LOCK_OUT");
        CHECK(g.fx.game_over_entered && g.fx.piece_locked && g.fx.hard_drop,
              "E12 T12.2: lock out via hard drop dispara os 3 eventos (trava/hard drop/game over)");
    }

    /* --- E11 T11.8/A11.10: nível inicial mais alto não reduz linhas pro
     * próximo. Manipula g.lines_total/g.clear direto (estilo caixa branca já
     * usado no resto do arquivo) pra disparar só o desfecho de
     * game_line_clear_step, sem precisar simular dezenas de locks reais. */
    {
        game_init(&g, 61);
        g.start_level = 5;
        g.level = 5; /* já "jogando" no nível 5 — senão o 1º clear detectaria
                      * 1->5 como um level-up de verdade (é isso mesmo que
                      * game_line_clear_step faria; o teste é que precisa
                      * simular corretamente "já estava no 5", não o código). */
        g.state = STATE_LINE_CLEAR;
        board_clear(&g.board);
        g.lines_total = 48;
        g.clear.count = 1;
        g.clear.rows[0] = JB_TOTAL_ROWS - 1;
        g.clear.duration = JB_CLEAR_ANIM_SEC;
        g.clear.timer = g.clear.duration; /* força a animação a terminar já neste tick */

        InputState idle = none();
        game_update(&g, &idle, 1.0 / 60.0);
        CHECK(g.lines_total == 49 && g.level == 5, "T5a 49 linhas com start_level=5: nível fica 5");
        CHECK(!g.fx.level_up, "E12 T12.2: sem subir de nível, fx.level_up não dispara");
        CHECK(g.fx.score_popup && g.fx.score_popup_amount > 0,
              "E12 T12.5: line clear dispara o número flutuante de score");

        g.fx = (FxEvents){0}; /* simula o main.c limpando entre "frames" */
        g.state = STATE_LINE_CLEAR;
        g.clear.count = 1;
        g.clear.rows[0] = JB_TOTAL_ROWS - 1;
        g.clear.timer = g.clear.duration;
        game_update(&g, &idle, 1.0 / 60.0);
        CHECK(g.lines_total == 50 && g.level == 6,
              "A11.10 50 linhas com start_level=5: sobe pro nível 6, não antes");
        CHECK(g.fx.level_up, "E12 T12.2: subir de nível dispara fx.level_up");
    }

    /* --- E12 T12.2: Quad (4 linhas de uma vez) dispara fx.quad no lock ---
     * Colunas 1-9 preenchidas nas últimas 4 linhas, coluna 0 vazia; um I
     * vertical (ROT_R, ocupa só a col 2 da caixa 4x4) cai exatamente nela e
     * completa as 4 de uma vez. */
    {
        game_init(&g, 81);
        g.state = STATE_PLAYING;
        board_clear(&g.board);
        for (int r = JB_TOTAL_ROWS - 4; r < JB_TOTAL_ROWS; ++r)
            for (int c = 1; c < JB_COLS; ++c)
                board_set(&g.board, r, c, PIECE_L);
        g.active = (ActivePiece){.type = PIECE_I, .rot = ROT_R, .row = JB_SPAWN_ROW, .col = -2};
        g.has_active = true;

        InputState hd = none();
        hd.held[ACT_HARD_DROP] = true;
        hd.pressed[ACT_HARD_DROP] = true;
        game_update(&g, &hd, 1.0 / 60.0);

        CHECK(g.state == STATE_LINE_CLEAR && g.clear.count == 4,
              "pré-condição: o hard drop completou as 4 linhas de uma vez");
        CHECK(g.fx.quad, "E12 T12.2: Quad dispara fx.quad (além de piece_locked/hard_drop)");
        CHECK(g.fx.piece_locked && g.fx.hard_drop,
              "E12 T12.2: Quad também dispara os eventos normais de lock/hard drop");
    }

    /* --- E07: STATE_LINE_CLEAR --- */
    {
        game_init(&g, 3);
        g.state = STATE_PLAYING;
        board_clear(&g.board);
        for (int c = 0; c < JB_COLS; ++c)
            if (c != 4 && c != 5)
                board_set(&g.board, JB_TOTAL_ROWS - 1, c, PIECE_L);
        /* O apoiado no chão de verdade (mesma posição de setup_grounded_o do
         * test_lock.c), completando a última linha (cols 4 e 5) ao travar. */
        g.active = (ActivePiece){.type = PIECE_O, .rot = ROT_0, .row = JB_TOTAL_ROWS - 2, .col = 3};
        g.has_active = true;
        g.level = 1;

        int locked_at = -1;
        for (int t = 1; t <= 40 && locked_at < 0; ++t) {
            InputState idle = none();
            game_update(&g, &idle, 1.0 / 60.0);
            if (g.state == STATE_LINE_CLEAR)
                locked_at = t;
        }
        CHECK(locked_at > 0, "A07.1 lock completa a linha => STATE_LINE_CLEAR no mesmo tick");
        CHECK(g.clear.count == 1 && g.clear.rows[0] == JB_TOTAL_ROWS - 1, "última linha marcada");
        CHECK(board_get(&g.board, JB_TOTAL_ROWS - 1, 0) != PIECE_NONE,
              "a linha ainda existe durante a animação (corte só no fim, E07 T07.5)");

        /* A07.7: input de movimento não tem efeito nenhum durante a animação. */
        InputState mv = none();
        mv.held[ACT_LEFT] = true;
        mv.pressed[ACT_LEFT] = true;
        ActivePiece before = g.active;
        game_update(&g, &mv, 1.0 / 60.0);
        CHECK(g.active.col == before.col, "A07.7 movimento ignorado durante STATE_LINE_CLEAR");

        int clear_ticks = 1; /* já consumiu 1 tick acima */
        while (g.state == STATE_LINE_CLEAR && clear_ticks < 60) {
            InputState idle = none();
            game_update(&g, &idle, 1.0 / 60.0);
            clear_ticks++;
        }
        CHECK(g.state == STATE_PLAYING, "volta a PLAYING depois da animação");
        CHECK(g.has_active, "próxima peça nasce sozinha depois do clear");
        CHECK(board_get(&g.board, JB_TOTAL_ROWS - 1, 0) == PIECE_NONE,
              "A07.9 linha realmente sumiu");
        CHECK(clear_ticks >= 15 && clear_ticks <= 22,
              "A07.6 animação dura ~JB_CLEAR_ANIM_SEC (0.3s ~ 18 ticks), sem travar o loop");
    }

    /* --- E09: ghost, hard drop, hold, next queue --- */

    /* T1 — ghost em campo vazio para na última linha */
    {
        Board b;
        board_clear(&b);
        ActivePiece p = {.type = PIECE_I, .rot = ROT_0, .row = JB_SPAWN_ROW, .col = JB_SPAWN_COL};
        ActivePiece ghost = board_ghost_position(&b, &p);
        CHECK(ghost.row == JB_TOTAL_ROWS - 2, "T1 ghost para na última linha possível");
        CHECK(!board_collides(&b, &ghost), "T1 posição do ghost não colide");
        ActivePiece one_more = ghost;
        one_more.row += 1;
        CHECK(board_collides(&b, &one_more), "T1 uma linha abaixo do ghost já colide");
    }

    /* T2 — ghost com pilha para exatamente em cima dela */
    {
        Board b;
        board_clear(&b);
        for (int c = 0; c < JB_COLS; ++c)
            board_set(&b, JB_TOTAL_ROWS - 1, c, PIECE_Z);
        ActivePiece p = {.type = PIECE_I, .rot = ROT_0, .row = JB_SPAWN_ROW, .col = JB_SPAWN_COL};
        ActivePiece ghost = board_ghost_position(&b, &p);
        CHECK(ghost.row == JB_TOTAL_ROWS - 3, "T2 ghost para exatamente em cima da pilha");
    }

    /* T3 — ghost preserva tipo e rotação da peça */
    {
        Board b;
        board_clear(&b);
        ActivePiece p = {.type = PIECE_L, .rot = ROT_R, .row = 5, .col = 4};
        ActivePiece ghost = board_ghost_position(&b, &p);
        CHECK(ghost.type == PIECE_L && ghost.rot == ROT_R, "T3 ghost preserva tipo e rotação");
        CHECK(ghost.col == p.col, "T3 ghost preserva coluna (só desce)");
    }

    /* T4 — hard drop = ghost position e trava (sem lock delay) */
    {
        game_init(&g, 11);
        g.state = STATE_PLAYING;
        board_clear(&g.board);
        g.active =
            (ActivePiece){.type = PIECE_O, .rot = ROT_0, .row = JB_SPAWN_ROW, .col = JB_SPAWN_COL};
        g.has_active = true;
        ActivePiece expected = board_ghost_position(&g.board, &g.active);

        InputState hd = none();
        hd.held[ACT_HARD_DROP] = true;
        hd.pressed[ACT_HARD_DROP] = true;
        game_update(&g, &hd, 1.0 / 60.0);

        int rr[4], cc[4];
        int n = piece_cells(expected.type, expected.rot, rr, cc);
        bool locked = true;
        for (int i = 0; i < n; ++i)
            if (board_get(&g.board, expected.row + rr[i], expected.col + cc[i]) != PIECE_O)
                locked = false;
        CHECK(locked, "T4 hard drop trava exatamente na posição do ghost");
        CHECK(!g.has_active, "A09.4 hard drop trava no MESMO tick, sem lock delay");
    }

    /* T5 — hard drop soma 2 x distância */
    {
        game_init(&g, 12);
        g.state = STATE_PLAYING;
        board_clear(&g.board);
        g.score = 0;
        g.active =
            (ActivePiece){.type = PIECE_O, .rot = ROT_0, .row = JB_SPAWN_ROW, .col = JB_SPAWN_COL};
        g.has_active = true;
        ActivePiece ghost = board_ghost_position(&g.board, &g.active);
        int dist = ghost.row - g.active.row;

        InputState hd = none();
        hd.held[ACT_HARD_DROP] = true;
        hd.pressed[ACT_HARD_DROP] = true;
        game_update(&g, &hd, 1.0 / 60.0);
        CHECK(g.score == dist * JB_SCORE_HARD_DROP,
              "A09.5 hard drop soma JB_SCORE_HARD_DROP x distância");
    }

    /* T6 — hold vazio: guarda A, ativa vira B (próxima da fila) */
    {
        game_init(&g, 21);
        g.state = STATE_PLAYING;
        game_spawn_piece(&g);
        PieceType a = g.active.type;
        PieceType peek[1];
        bag_peek(&g.bag, peek, 1);
        PieceType expected_b = peek[0];

        InputState hold_in = none();
        hold_in.held[ACT_HOLD] = true;
        hold_in.pressed[ACT_HOLD] = true;
        game_update(&g, &hold_in, 1.0 / 60.0);

        CHECK(g.hold.piece == a, "T6 hold vazio guarda a peça que estava ativa");
        CHECK(g.active.type == expected_b, "T6 ativa vira a próxima da fila (bag_peek(1))");
        CHECK(g.hold.used, "T6 hold fica marcado usado nesta peça");
        CHECK(g.fx.hold_used, "E12 T12.2: usar o hold dispara fx.hold_used");
    }

    /* T7 — hold com A guardado: ativa B -> hold vira B, ativa vira A */
    {
        game_init(&g, 22);
        g.state = STATE_PLAYING;
        game_spawn_piece(&g);
        g.hold.piece = PIECE_T;
        g.hold.used = false;
        PieceType b = g.active.type;

        InputState hold_in = none();
        hold_in.held[ACT_HOLD] = true;
        hold_in.pressed[ACT_HOLD] = true;
        game_update(&g, &hold_in, 1.0 / 60.0);

        CHECK(g.hold.piece == b, "T7 a peça que estava ativa vai para o hold");
        CHECK(g.active.type == PIECE_T, "T7 a que estava no hold vira a ativa");
        CHECK(g.hold.used, "T7 hold fica marcado usado");
    }

    /* T8 — segundo hold na mesma peça é ignorado */
    {
        game_init(&g, 23);
        g.state = STATE_PLAYING;
        game_spawn_piece(&g);
        InputState hold_in = none();
        hold_in.held[ACT_HOLD] = true;
        hold_in.pressed[ACT_HOLD] = true;
        game_update(&g, &hold_in, 1.0 / 60.0);
        PieceType active_after = g.active.type;
        PieceType held_after = g.hold.piece;

        InputState hold_in2 = none();
        hold_in2.held[ACT_HOLD] = true;
        hold_in2.pressed[ACT_HOLD] = true;
        game_update(&g, &hold_in2, 1.0 / 60.0); /* pede hold de novo, sem ter travado nada */
        CHECK(g.active.type == active_after, "A09.8 segundo hold não muda a ativa");
        CHECK(g.hold.piece == held_after, "A09.8 segundo hold não muda o hold");
    }

    /* T9 — após lock, hold volta a estar disponível */
    {
        game_init(&g, 24);
        g.state = STATE_PLAYING;
        board_clear(&g.board);
        g.active =
            (ActivePiece){.type = PIECE_O, .rot = ROT_0, .row = JB_SPAWN_ROW, .col = JB_SPAWN_COL};
        g.has_active = true;

        InputState hold_in = none();
        hold_in.held[ACT_HOLD] = true;
        hold_in.pressed[ACT_HOLD] = true;
        game_update(&g, &hold_in, 1.0 / 60.0);
        CHECK(g.hold.used, "T9 pré-condição: hold usado");

        InputState hd = none();
        hd.held[ACT_HARD_DROP] = true;
        hd.pressed[ACT_HARD_DROP] = true;
        game_update(&g, &hd, 1.0 / 60.0);
        CHECK(!g.hold.used, "A09.9 hold libera assim que a peça trava");
    }

    /* T10 — peça do hold nasce em ROT_0 na posição de spawn */
    {
        game_init(&g, 27);
        g.state = STATE_PLAYING;
        game_spawn_piece(&g);
        g.hold.piece = PIECE_J;
        g.hold.used = false;
        g.active.rot = ROT_2; /* estado propositalmente fora do spawn, pra provar que reseta */
        g.active.row = 8;
        g.active.col = 6;

        InputState hold_in = none();
        hold_in.held[ACT_HOLD] = true;
        hold_in.pressed[ACT_HOLD] = true;
        game_update(&g, &hold_in, 1.0 / 60.0);

        CHECK(g.active.type == PIECE_J, "T10 puxa a peça certa do hold");
        CHECK(g.active.rot == ROT_0, "A09.10 nasce em ROT_0");
        CHECK(g.active.row == JB_SPAWN_ROW && g.active.col == JB_SPAWN_COL,
              "T10 nasce na posição de spawn");
    }

    /* T11 — bag_peek(5) alimenta a queue sem repetir peça errada (integração
     * Game <-> Bag: garante que não existe uma fila paralela desincronizada) */
    {
        game_init(&g, 28);
        g.state = STATE_PLAYING;
        game_spawn_piece(&g);

        PieceType queue[JB_NEXT_QUEUE_SIZE];
        bag_peek(&g.bag, queue, JB_NEXT_QUEUE_SIZE);

        for (int i = 0; i < 3; ++i) {
            PieceType expected = queue[i];
            board_clear(&g.board); /* garante hard drop sem colisão latente */
            InputState hd = none();
            hd.held[ACT_HARD_DROP] = true;
            hd.pressed[ACT_HARD_DROP] = true;
            game_update(&g, &hd, 1.0 / 60.0); /* trava */
            InputState idle = none();
            game_update(&g, &idle, 1.0 / 60.0); /* spawna a próxima no tick seguinte */
            CHECK(g.active.type == expected, "T11 next queue prevê corretamente a peça seguinte");
        }

        PieceType queue_now[JB_NEXT_QUEUE_SIZE];
        bag_peek(&g.bag, queue_now, JB_NEXT_QUEUE_SIZE);
        PieceType expected_after_hold = queue_now[0];
        InputState hold_in = none();
        hold_in.held[ACT_HOLD] = true;
        hold_in.pressed[ACT_HOLD] = true;
        game_update(&g, &hold_in, 1.0 / 60.0);
        CHECK(g.active.type == expected_after_hold,
              "T11 hold consome exatamente a peça que a queue anunciava");
    }

    /* --- E10 T10.5: rotação 180° --- */

    /* Campo aberto: chega em rot+2, sem kick nenhum (teste 0 de cada tabela é
     * sempre (0,0)/sem translação). */
    {
        game_init(&g, 201);
        g.state = STATE_PLAYING;
        board_clear(&g.board);
        g.active = (ActivePiece){.type = PIECE_T, .rot = ROT_0, .row = 10, .col = 4};
        g.has_active = true;

        InputState rot180 = none();
        rot180.pressed[ACT_ROT_180] = true;
        game_update(&g, &rot180, 1.0 / 60.0);

        CHECK(g.active.rot == ROT_2, "A10.x rotação 180° em campo aberto chega em rot+2");
        CHECK(g.active.row == 10 && g.active.col == 4,
              "rotação 180° em campo aberto não translada (kick 0,0 nas duas rotações)");
    }

    /* --- E11 T11.7: navegação do menu principal --- */
    {
        init_past_boot(&g, 70);
        CHECK(g.menu_screen == MENU_MAIN && g.menu_selection == MENU_ITEM_PLAY,
              "menu começa em MENU_MAIN, item PLAY selecionado");

        InputState down = none();
        down.pressed[ACT_SOFT_DROP] = true;
        game_update(&g, &down, 1.0 / 60.0);
        CHECK(g.menu_selection == MENU_ITEM_LEVEL, "Down move a seleção pro próximo item");

        InputState up = none();
        up.pressed[ACT_ROT_CW] = true;
        game_update(&g, &up, 1.0 / 60.0);
        CHECK(g.menu_selection == MENU_ITEM_PLAY, "Up volta pro item anterior");
        game_update(&g, &up, 1.0 / 60.0);
        CHECK(g.menu_selection == MENU_ITEM_QUIT, "Up no primeiro item dá a volta pro último");
    }

    /* --- E11 T11.8: nível inicial ajustável no menu, com clamp --- */
    {
        init_past_boot(&g, 71);
        InputState down = none();
        down.pressed[ACT_SOFT_DROP] = true;
        game_update(&g, &down, 1.0 / 60.0);
        CHECK(g.menu_selection == MENU_ITEM_LEVEL, "pré-condição: item LEVEL selecionado");
        CHECK(g.start_level == JB_LEVEL_MIN, "start_level começa em JB_LEVEL_MIN");

        InputState left = none();
        left.pressed[ACT_LEFT] = true;
        game_update(&g, &left, 1.0 / 60.0);
        CHECK(g.start_level == JB_LEVEL_MIN, "Left não desce abaixo de JB_LEVEL_MIN");

        InputState right = none();
        right.pressed[ACT_RIGHT] = true;
        for (int i = 0; i < JB_LEVEL_MAX + 5; ++i) /* passa do teto de propósito */
            game_update(&g, &right, 1.0 / 60.0);
        CHECK(g.start_level == JB_LEVEL_MAX, "Right satura em JB_LEVEL_MAX, não passa");
    }

    /* --- E11 T11.6: entrar em Controles e capturar um remapeamento --- */
    {
        init_past_boot(&g, 72);
        g.menu_selection = MENU_ITEM_CONTROLS;
        InputState confirm = none();
        confirm.confirm_pressed = true;
        game_update(&g, &confirm, 1.0 / 60.0);
        CHECK(g.menu_screen == MENU_CONTROLS, "Enter em CONTROLS entra na tela de controles");
        CHECK(g.menu_controls_index == ACT_LEFT, "controles abre com o 1º Action (ACT_LEFT)");

        InputState down = none();
        down.pressed[ACT_SOFT_DROP] = true;
        game_update(&g, &down, 1.0 / 60.0);
        CHECK(g.menu_controls_index == ACT_RIGHT, "Down navega pra próxima Action");

        InputState confirm2 = none();
        confirm2.confirm_pressed = true;
        game_update(&g, &confirm2, 1.0 / 60.0);
        CHECK(g.remap_waiting_key, "Enter entra em modo de captura pra essa Action");

        InputState key = none();
        key.last_scancode_pressed = 4; /* SDL_SCANCODE_A, sem depender de SDL aqui */
        game_update(&g, &key, 1.0 / 60.0);
        CHECK(!g.remap_waiting_key, "captura consome o modo de espera");
        CHECK(g.pending_remap.pending && g.pending_remap.action == ACT_RIGHT &&
                  g.pending_remap.scancode == 4,
              "A11.9 pending_remap registra a Action e o scancode capturados");
    }

    /* --- E11 T11.6: Esc durante a captura cancela, não vira o novo bind --- */
    {
        init_past_boot(&g, 73);
        g.menu_screen = MENU_CONTROLS;
        g.menu_controls_index = ACT_HOLD;
        InputState confirm = none();
        confirm.confirm_pressed = true;
        game_update(&g, &confirm, 1.0 / 60.0);
        CHECK(g.remap_waiting_key, "pré-condição: aguardando tecla");

        InputState esc = none();
        esc.pressed[ACT_PAUSE] = true;
        esc.last_scancode_pressed =
            41; /* SDL_SCANCODE_ESCAPE — chega junto do pressed[ACT_PAUSE] */
        game_update(&g, &esc, 1.0 / 60.0);
        CHECK(!g.remap_waiting_key, "Esc sai do modo de captura");
        CHECK(!g.pending_remap.pending, "Esc NÃO gera um remapeamento pra Escape");
    }

    /* --- E11 T11.7: Recordes e Sair --- */
    {
        init_past_boot(&g, 74);
        g.menu_selection = MENU_ITEM_RECORDS;
        InputState confirm = none();
        confirm.confirm_pressed = true;
        game_update(&g, &confirm, 1.0 / 60.0);
        CHECK(g.menu_screen == MENU_RECORDS, "Enter em RECORDS entra na tela de recordes");

        InputState esc = none();
        esc.pressed[ACT_PAUSE] = true;
        game_update(&g, &esc, 1.0 / 60.0);
        CHECK(g.menu_screen == MENU_MAIN, "Esc em RECORDS volta pro menu principal");

        init_past_boot(&g, 75);
        g.menu_selection = MENU_ITEM_QUIT;
        InputState confirm2 = none();
        confirm2.confirm_pressed = true;
        game_update(&g, &confirm2, 1.0 / 60.0);
        CHECK(g.menu_quit_requested, "Enter em QUIT sinaliza menu_quit_requested pro main.c");
    }

    /* --- E12 T12.6 (opcional): T-spin pleno via 3 cantos ---
     * T em ROT_2 (ponta pra baixo) em R=10,C=3: células (11,3),(11,4),(11,5),
     * (12,4). Pivô (11,4). Cantos: TL(10,3) TR(10,5) BL(12,3) BR(12,5) — os
     * 4 preenchidos, front (BL,BR, lado da ponta) = 2/2 => pleno. BL/BR
     * também bloqueiam a queda (grounded), sem precisar de célula extra. */
    {
        game_init(&g, 91);
        g.state = STATE_PLAYING;
        board_clear(&g.board);
        board_set(&g.board, 10, 3, PIECE_Z);
        board_set(&g.board, 10, 5, PIECE_Z);
        board_set(&g.board, 12, 3, PIECE_Z);
        board_set(&g.board, 12, 5, PIECE_Z);
        g.active = (ActivePiece){.type = PIECE_T, .rot = ROT_2, .row = 10, .col = 3};
        g.has_active = true;
        g.last_action_was_rotation = true; /* simula "acabou de girar pra cá" */
        g.last_kick_index = 0;             /* não é o kick TST (índice 4) */
        g.last_rot_from = ROT_R;
        g.last_rot_to = ROT_2;

        int locked_at = -1;
        for (int t = 1; t <= 40 && locked_at < 0; ++t) {
            InputState idle = none();
            game_update(&g, &idle, 1.0 / 60.0);
            if (!g.has_active)
                locked_at = t;
        }
        CHECK(locked_at > 0, "pré-condição: a peça travou");
        CHECK(g.score == JB_SCORE_TSPIN * 1, "T-spin pleno sem linha soma JB_SCORE_TSPIN×nível");
        CHECK(g.fx.score_popup && g.fx.score_popup_tspin == TSPIN_FULL, "popup marca TSPIN_FULL");
        CHECK(g.b2b_streak == 0, "spin sem linha não mexe no b2b_streak (não quebra, não estende)");
    }

    /* --- E12 T12.6: T-spin mini (3 cantos, só 1 do lado da ponta) ---
     * Mesma peça/posição do teste anterior, mas só BL preenchido do lado da
     * ponta (front_count=1) — TL/TR (fundo) preenchidos, BR vazio. */
    {
        game_init(&g, 92);
        g.state = STATE_PLAYING;
        board_clear(&g.board);
        board_set(&g.board, 10, 3, PIECE_Z);
        board_set(&g.board, 10, 5, PIECE_Z);
        board_set(&g.board, 12, 3, PIECE_Z); /* só este canto da frente */
        g.active = (ActivePiece){.type = PIECE_T, .rot = ROT_2, .row = 10, .col = 3};
        g.has_active = true;
        g.last_action_was_rotation = true;
        g.last_kick_index = 0;
        g.last_rot_from = ROT_R;
        g.last_rot_to = ROT_2;

        int locked_at = -1;
        for (int t = 1; t <= 40 && locked_at < 0; ++t) {
            InputState idle = none();
            game_update(&g, &idle, 1.0 / 60.0);
            if (!g.has_active)
                locked_at = t;
        }
        CHECK(locked_at > 0, "pré-condição: a peça travou");
        CHECK(g.score == JB_SCORE_TSPIN_MINI * 1,
              "T-spin mini sem linha soma JB_SCORE_TSPIN_MINI×nível");
        CHECK(g.fx.score_popup_tspin == TSPIN_MINI, "popup marca TSPIN_MINI");
    }

    /* --- E12 T12.6: kick TST (teste 5, índice 4) promove mini -> pleno ---
     * T em ROT_R (ponta pra direita) em R=10,C=3: pivô (11,4). Cantos:
     * TL(10,3) TR(10,5) BL(12,3) BR(12,5). Preenche TL,BL (fundo) + só TR
     * (frente=TR,BR pra ROT_R) => front_count=1, seria mini — mas
     * last_kick_index=4 na transição ROT_0->ROT_R promove pra pleno.
     * (13,4) preenchido só pra garantir grounded, sem entrar na
     * classificação (não é um dos 4 cantos diagonais). */
    {
        game_init(&g, 93);
        g.state = STATE_PLAYING;
        board_clear(&g.board);
        board_set(&g.board, 10, 3, PIECE_Z); /* TL */
        board_set(&g.board, 10, 5, PIECE_Z); /* TR (frente) */
        board_set(&g.board, 12, 3, PIECE_Z); /* BL */
        board_set(&g.board, 13, 4, PIECE_Z); /* garante grounded */
        g.active = (ActivePiece){.type = PIECE_T, .rot = ROT_R, .row = 10, .col = 3};
        g.has_active = true;
        g.last_action_was_rotation = true;
        g.last_kick_index = 4; /* kick TST */
        g.last_rot_from = ROT_0;
        g.last_rot_to = ROT_R;

        int locked_at = -1;
        for (int t = 1; t <= 40 && locked_at < 0; ++t) {
            InputState idle = none();
            game_update(&g, &idle, 1.0 / 60.0);
            if (!g.has_active)
                locked_at = t;
        }
        CHECK(locked_at > 0, "pré-condição: a peça travou");
        CHECK(g.score == JB_SCORE_TSPIN * 1, "kick TST promove pra T-spin pleno, não mini");
        CHECK(g.fx.score_popup_tspin == TSPIN_FULL,
              "popup marca TSPIN_FULL mesmo com front_count=1");
    }

    /* --- E12 T12.6: geometria de 3 cantos SEM rotação como última ação NÃO
     * conta como T-spin --- mesma posição do teste "pleno", mas
     * last_action_was_rotation=false (ex.: a peça caiu/moveu por último). */
    {
        game_init(&g, 94);
        g.state = STATE_PLAYING;
        board_clear(&g.board);
        board_set(&g.board, 10, 3, PIECE_Z);
        board_set(&g.board, 10, 5, PIECE_Z);
        board_set(&g.board, 12, 3, PIECE_Z);
        board_set(&g.board, 12, 5, PIECE_Z);
        g.active = (ActivePiece){.type = PIECE_T, .rot = ROT_2, .row = 10, .col = 3};
        g.has_active = true;
        g.last_action_was_rotation = false; /* a diferença-chave deste teste */

        int locked_at = -1;
        for (int t = 1; t <= 40 && locked_at < 0; ++t) {
            InputState idle = none();
            game_update(&g, &idle, 1.0 / 60.0);
            if (!g.has_active)
                locked_at = t;
        }
        CHECK(locked_at > 0, "pré-condição: a peça travou");
        CHECK(g.score == 0,
              "sem rotação como última ação, geometria de 3 cantos não pontua T-spin");
        CHECK(!g.fx.score_popup, "sem T-spin, sem popup de score (não limpou linha nenhuma)");
    }

    /* --- E12 T12.6: Back-to-Back — 2 Quads seguidos aplicam ×1.5 no 2º ---
     * Reaproveita a técnica do teste de Quad da E12 parte 1 (coluna 0 vazia,
     * I vertical cai nela). Level fica em 1 o tempo todo (8 linhas < 10). */
    {
        game_init(&g, 95);
        g.state = STATE_PLAYING;
        int expected = 0;

        for (int quad_num = 0; quad_num < 2; ++quad_num) {
            board_clear(&g.board);
            for (int r = JB_TOTAL_ROWS - 4; r < JB_TOTAL_ROWS; ++r)
                for (int c = 1; c < JB_COLS; ++c)
                    board_set(&g.board, r, c, PIECE_L);
            g.active = (ActivePiece){.type = PIECE_I, .rot = ROT_R, .row = JB_SPAWN_ROW, .col = -2};
            g.has_active = true;

            /* g.score também soma +2/célula do hard drop em si (T09.2) —
             * calcula a distância de verdade em vez de adivinhar, pra não
             * duplicar geometria da queda aqui. */
            ActivePiece ghost = board_ghost_position(&g.board, &g.active);
            int drop_cells = ghost.row - g.active.row;
            expected += drop_cells * JB_SCORE_HARD_DROP;

            InputState hd = none();
            hd.held[ACT_HARD_DROP] = true;
            hd.pressed[ACT_HARD_DROP] = true;
            game_update(&g, &hd, 1.0 / 60.0);
            CHECK(g.clear.count == 4, "pré-condição: Quad completou");

            InputState idle = none();
            int clear_ticks = 0;
            while (g.state == STATE_LINE_CLEAR && clear_ticks < 60) {
                game_update(&g, &idle, 1.0 / 60.0);
                clear_ticks++;
            }
            CHECK(g.state == STATE_PLAYING, "animação do Quad termina, volta a jogar");

            int quad_score = JB_SCORE_QUAD * 1; /* level fica 1 (8 linhas < 10 do total) */
            expected += (quad_num == 0) ? quad_score : (int)(quad_score * JB_B2B_MULTIPLIER);
        }

        CHECK(g.b2b_streak == 2, "2 Quads seguidos: b2b_streak chega a 2");
        CHECK(g.score == expected,
              "A12.x 2º Quad consecutivo pontua ×1.5 (1º sem multiplicador, só começa a corrente)");
    }

    if (fails == 0)
        puts("PASS");
    return fails ? 1 : 0;
}
