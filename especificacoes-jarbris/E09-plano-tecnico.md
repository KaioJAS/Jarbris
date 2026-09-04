# E09 — Plano técnico (complementar a E09-ghost-hold-next.md)

> Este arquivo é um plano de implementação concreto, arquivo-por-arquivo, com
> assinaturas exatas, baseado na leitura do código real do repo em `e953682`
> (pós-v0.1.0). A spec de produto (tarefas, critérios de aceite, lista dos 11
> testes) continua sendo `E09-ghost-hold-next.md` — este documento não a
> substitui, só resolve o "como" com detalhe de implementação.

---

## Ordem de implementação (minimiza retrabalho)

1. `board.c`/`board.h` — `board_ghost_position` (pura, só depende de
   `board_collides`, já existente).
2. `config.h` — `JB_PREVIEW_CELL_PX`, `JB_GHOST_ALPHA` (render), nada de novo
   pra hard drop (reaproveita `JB_SCORE_HARD_DROP` que já existe).
3. `game.h` — struct `Hold` + campo `hold` em `Game`.
4. `input.h`/`input.c` — `hard_drop_pressed`, `hold_pressed`.
5. `game.c` — refatorar o lock em `lock_active_piece()` (compartilhado entre
   lock delay normal e hard drop); `activate_piece_at_spawn()` (compartilhado
   entre `game_spawn_piece` e o hold); ligar hold/hard drop em
   `game_play_step`.
6. `tests/test_game.c` — os 11 testes (T1-T11).
7. `render.c` — ghost, next queue e hold de verdade; centralização por
   bounding box real.
8. Verificação: `make build` limpo com `-Wall -Wextra -Wpedantic -Werror`,
   `make test`, `clang-format`, `grep -rn SDL src/core/` vazio, build a partir
   de clone limpo, build no container — mesma disciplina do HANDOFF.md.

Nenhuma entrada nova em `tests/CMakeLists.txt` é necessária — `game`, `board` e
`piece` já estão no `foreach()`.

---

## 1. `board.h` / `board.c`

```c
/* Copia p e desce a cópia até a posição mais baixa sem colidir — a "sombra"
 * do hard drop (E09 T09.1). Não muta *p; o chamador decide se desenha ou se
 * trava (hard drop). Preserva type/rot/col; só row muda. */
ActivePiece board_ghost_position(const Board *b, const ActivePiece *p);
```

```c
ActivePiece board_ghost_position(const Board *b, const ActivePiece *p) {
    ActivePiece ghost = *p;
    for (int i = 0; i < JB_TOTAL_ROWS; ++i) { /* cota defensiva, como o loop de gravidade em game.c */
        ActivePiece cand = ghost;
        cand.row += 1;
        if (board_collides(b, &cand))
            break;
        ghost = cand;
    }
    return ghost;
}
```

Termina sempre porque `board_cell_free` recusa `row >= JB_TOTAL_ROWS` — não
precisa de proteção extra além da cota `i < JB_TOTAL_ROWS`, que já é
consistente com o estilo defensivo usado no `for` da gravidade em
`game_play_step`.

---

## 2. `config.h`

```c
#define JB_GHOST_ALPHA 51        /* ~20% de 255 — preenchimento do ghost (E09 T09.1) */
#define JB_PREVIEW_CELL_PX 19    /* ~60% de JB_CELL_PX — minis de next[1..4]/hold (E09 T09.4) */
```

`next[0]` usa `JB_CELL_PX` (32px, a mesma escala do campo) — é o que já
garante "a primeira maior que as demais" (A09.4/T09.4) sem precisar de uma
terceira constante.

---

## 3. `game.h`

Junto dos outros structs auxiliares (`LockState`, `LineClearAnim`):

```c
/* Hold (E09 T09.3). `used` trava até o próximo lock — sem isso o jogador
 * alterna infinitamente entre duas peças (docs/00 §12). */
typedef struct {
    PieceType piece; /* PIECE_NONE se vazio */
    bool used;
} Hold;
```

Em `Game`, logo após `bool has_active;`:

```c
Hold hold;
```

Nenhuma assinatura de função pública muda (`game_init`, `game_update`,
`game_spawn_piece` continuam iguais).

---

## 4. `input.h` / `input.c`

`input.h`, junto dos outros `*_pressed`:

```c
bool hard_drop_pressed; /* Espaço — borda de subida            */
bool hold_pressed;      /* C / Shift — borda de subida         */
```

`input_poll`: resetar as duas no topo (junto dos outros `*_pressed = false;`)
e adicionar ao `switch (e.key.keysym.sym)`:

```c
case SDLK_SPACE:
    in->hard_drop_pressed = true;
    break;
case SDLK_c:
case SDLK_LSHIFT:
case SDLK_RSHIFT:
    in->hold_pressed = true;
    break;
```

As teclas escolhidas (Espaço / C ou Shift) já são exatamente o mapa padrão que
`E10-input-das-arr.md` (T10.6) documenta como definitivo — escolher outra
coisa agora só geraria retrabalho de UX na E10 sem necessidade.

**Risco/decisão aceita:** a E10 reescreve `InputState` inteiro para o modelo
`Action`/`held`/`pressed`/`released` (T10.1). Os dois campos booleanos
adicionados aqui são código de vida curta — serão substituídos por
`ACT_HARD_DROP`/`ACT_HOLD` na E10. Isso é esperado, não é dívida técnica.

---

## 5. `game.c`

### 5.1 Refatorar o lock em uma função compartilhada

O comentário da spec ("hard drop não pode reusar o caminho do lock delay
normal") é sobre o **timer** de lock delay, não sobre as *consequências* de
travar (gravar no board, pontuar, detectar linhas, entrar em
`STATE_LINE_CLEAR`). Essas consequências devem ser **as mesmas** nos dois
casos — se divergirem, hard drop e lock normal vão se comportar diferente em
sutilezas (ex.: um esquecer de checar linha cheia). Solução: extrair o miolo
do bloco de lock atual (linhas 150-166 de `game.c` hoje) para uma função só,
chamada dos dois lugares — sem tocar no timer/`grounded`, que continua
exclusivo do caminho normal.

```c
/* Trava a peça ativa: grava no board, pontua o drop, detecta line clear e
 * libera o hold. Compartilhado entre o lock delay normal (T09.2 aviso: NÃO
 * pular o timer aqui, isso é feito pelo chamador) e o hard drop — as duas
 * vias devem ter exatamente a mesma consequência de travar. */
static void lock_active_piece(Game *g, int drop_cells, bool hard) {
    board_lock_piece(&g->board, &g->active);
    g->has_active = false;
    g->hold.used = false; /* A09.9: libera assim que a peça trava */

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
```

No bloco de lock delay existente (dentro do `if (g->lock.lock_timer >=
JB_LOCK_DELAY_SEC)`), trocar o corpo por:

```c
lock_active_piece(g, g->soft_drop_cells, false);
```

(o `g->soft_drop_cells` já é lido antes de `lock_active_piece` zerá-lo — sem
mudança de comportamento em relação ao código atual).

### 5.2 `activate_piece_at_spawn` — miolo comum de spawn e hold

```c
/* Miolo comum entre game_spawn_piece e o hold: posiciona `type` no estado de
 * spawn (ROT_0, col/row de config.h) e reseta os acumuladores de queda/lock
 * (T09.3: "a peça que sai do hold nasce no estado de spawn"). NÃO decide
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
```

`game_spawn_piece` passa a ser:

```c
bool game_spawn_piece(Game *g) {
    activate_piece_at_spawn(g, bag_next(&g->bag));

    if (board_collides(&g->board, &g->active)) {
        g->has_active = false;
        return false; /* block out — E11 */
    }
    g->has_active = true;
    return true;
}
```

(comportamento idêntico ao atual — só extraiu o miolo comum).

### 5.3 Hold

```c
/* Hold (E09 T09.3/docs §12). `used` trava até o próximo lock_active_piece.
 * Hold vazio: guarda a atual, puxa a PRÓXIMA da bag (mesma bag que alimenta
 * bag_peek — não existe uma fila paralela pra desincronizar).
 * Hold ocupado: troca a atual pela guardada — a bag não é tocada. */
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

    /* Mesma regra de block out do spawn normal — ver riscos abaixo: não
     * coberto pelos 11 testes, mas mantém o comportamento consistente com
     * game_spawn_piece em vez de inventar um caminho de erro novo. */
    g->has_active = !board_collides(&g->board, &g->active);
}
```

### 5.4 Ligar no `game_play_step`

Ordem proposta (hold e hard drop encerram o tick cedo, do mesmo jeito que o
`if (!g->has_active) { game_spawn_piece(g); return; }` já faz hoje — uma peça
que acabou de nascer/trocar não também se move/gira/cai no mesmo tick):

```c
static void game_play_step(Game *g, const InputState *in) {
    if (in->back_pressed) { ... } /* como já é hoje */
    if (!g->has_active) { game_spawn_piece(g); return; }

    /* 0a. Hold — antes de mover/girar/cair; troca a peça inteira. */
    if (in->hold_pressed) {
        handle_hold(g);
        return;
    }

    /* 0b. Hard drop — teleporta e trava JÁ, sem passar pelo timer de lock
     *     delay (T09.2: não reusar esse caminho). */
    if (in->hard_drop_pressed) {
        ActivePiece ghost = board_ghost_position(&g->board, &g->active);
        int cells = ghost.row - g->active.row;
        g->active = ghost;
        lock_active_piece(g, cells, true);
        return;
    }

    /* 1. Movimento lateral ... (resto igual ao atual) */
    ...
}
```

**Por que retornar cedo nos dois casos:** depois de `lock_active_piece`,
`has_active` fica `false`; se o código continuasse para os passos de
movimento/rotação/gravidade/lock delay dentro do mesmo tick, eles operariam
sobre um `g->active` que já não representa peça nenhuma em jogo (só o
`has_active` diz isso) — o mesmo raciocínio que já vale hoje para
`game_spawn_piece` no topo da função.

### 5.5 `game_init` / `game_start`

```c
g->hold.piece = PIECE_NONE;
g->hold.used = false;
```

em `game_init` (junto da inicialização de `g->clear`/`g->lock`) **e** em
`game_start` (reiniciar a partida deve esvaziar o hold — hoje `game_start` já
reresta `board`/`bag`/`has_active`, mas não existe campo de hold ainda).

---

## 6. `tests/test_game.c` — os 11 testes

Usar o padrão já existente no arquivo: `CHECK`, `none()` para `InputState`
zerado, manipulação direta de `g.board`/`g.active`/`g.hold` quando for teste
de unidade "de caixa branca" (mesmo estilo já usado no bloco de E07).
Sugestão de estrutura — os nomes de variável/seed são só exemplo, o
implementador pode ajustar:

```c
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
    g.active = (ActivePiece){.type = PIECE_O, .rot = ROT_0, .row = JB_SPAWN_ROW, .col = JB_SPAWN_COL};
    g.has_active = true;
    ActivePiece expected = board_ghost_position(&g.board, &g.active);

    InputState hd = none();
    hd.hard_drop_pressed = true;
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
    g.active = (ActivePiece){.type = PIECE_O, .rot = ROT_0, .row = JB_SPAWN_ROW, .col = JB_SPAWN_COL};
    g.has_active = true;
    ActivePiece ghost = board_ghost_position(&g.board, &g.active);
    int dist = ghost.row - g.active.row;

    InputState hd = none();
    hd.hard_drop_pressed = true;
    game_update(&g, &hd, 1.0 / 60.0);
    CHECK(g.score == dist * JB_SCORE_HARD_DROP, "A09.5 hard drop soma JB_SCORE_HARD_DROP x distância");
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
    hold_in.hold_pressed = true;
    game_update(&g, &hold_in, 1.0 / 60.0);

    CHECK(g.hold.piece == a, "T6 hold vazio guarda a peça que estava ativa");
    CHECK(g.active.type == expected_b, "T6 ativa vira a próxima da fila (bag_peek(1))");
    CHECK(g.hold.used, "T6 hold fica marcado usado nesta peça");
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
    hold_in.hold_pressed = true;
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
    hold_in.hold_pressed = true;
    game_update(&g, &hold_in, 1.0 / 60.0);
    PieceType active_after = g.active.type;
    PieceType held_after = g.hold.piece;

    game_update(&g, &hold_in, 1.0 / 60.0); /* pede hold de novo, sem ter travado nada */
    CHECK(g.active.type == active_after, "A09.8 segundo hold não muda a ativa");
    CHECK(g.hold.piece == held_after, "A09.8 segundo hold não muda o hold");
}

/* T9 — após lock, hold volta a estar disponível */
{
    game_init(&g, 24);
    g.state = STATE_PLAYING;
    board_clear(&g.board);
    g.active = (ActivePiece){.type = PIECE_O, .rot = ROT_0, .row = JB_SPAWN_ROW, .col = JB_SPAWN_COL};
    g.has_active = true;

    InputState hold_in = none();
    hold_in.hold_pressed = true;
    game_update(&g, &hold_in, 1.0 / 60.0);
    CHECK(g.hold.used, "T9 pré-condição: hold usado");

    InputState hd = none();
    hd.hard_drop_pressed = true;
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
    hold_in.hold_pressed = true;
    game_update(&g, &hold_in, 1.0 / 60.0);

    CHECK(g.active.type == PIECE_J, "T10 puxa a peça certa do hold");
    CHECK(g.active.rot == ROT_0, "A09.10 nasce em ROT_0");
    CHECK(g.active.row == JB_SPAWN_ROW && g.active.col == JB_SPAWN_COL, "T10 nasce na posição de spawn");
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
        hd.hard_drop_pressed = true;
        game_update(&g, &hd, 1.0 / 60.0);     /* trava */
        game_update(&g, &none(), 1.0 / 60.0); /* spawna a próxima no tick seguinte */
        CHECK(g.active.type == expected, "T11 next queue prevê corretamente a peça seguinte");
    }

    PieceType queue_now[JB_NEXT_QUEUE_SIZE];
    bag_peek(&g.bag, queue_now, JB_NEXT_QUEUE_SIZE);
    PieceType expected_after_hold = queue_now[0];
    InputState hold_in = none();
    hold_in.hold_pressed = true;
    game_update(&g, &hold_in, 1.0 / 60.0);
    CHECK(g.active.type == expected_after_hold, "T11 hold consome exatamente a peça que a queue anunciava");
}
```

`test_game.c` precisa passar a incluir `"jarbris/bag.h"` e `"jarbris/piece.h"`
(hoje só inclui `board.h`, `config.h`, `game.h`, `input.h`).

---

## 7. `render.c`

### 7.1 Generalizar `draw_block`

```c
static void draw_block_sized(SDL_Renderer *ren, int px, int py, int size, SDL_Color c) {
    SDL_Rect fill = {px + 1, py + 1, size - 2, size - 2};
    SDL_SetRenderDrawColor(ren, c.r, c.g, c.b, 255);
    SDL_RenderFillRect(ren, &fill);
    SDL_SetRenderDrawColor(ren, (Uint8)(c.r + (255 - c.r) / 3), (Uint8)(c.g + (255 - c.g) / 3),
                           (Uint8)(c.b + (255 - c.b) / 3), 255);
    SDL_RenderDrawRect(ren, &fill);
}

static void draw_block(SDL_Renderer *ren, int px, int py, SDL_Color c) {
    draw_block_sized(ren, px, py, JB_CELL_PX, c);
}
```

(`draw_active_piece`/`draw_field` continuam chamando `draw_block` sem
mudança nenhuma.)

### 7.2 Ghost

```c
/* T09.1: contorno na cor cheia da peça, preenchimento a ~20% de alfa — visual
 * deliberadamente diferente de draw_block (que usa borda clareada, alfa
 * cheio). SDL_BLENDMODE_BLEND já está ligado globalmente em render_init. */
static void draw_ghost_block(SDL_Renderer *ren, int px, int py, SDL_Color c) {
    SDL_Rect fill = {px + 1, py + 1, JB_CELL_PX - 2, JB_CELL_PX - 2};
    SDL_SetRenderDrawColor(ren, c.r, c.g, c.b, JB_GHOST_ALPHA);
    SDL_RenderFillRect(ren, &fill);
    SDL_SetRenderDrawColor(ren, c.r, c.g, c.b, 255);
    SDL_RenderDrawRect(ren, &fill);
}

/* A09.3: se o ghost coincide com a posição da peça ativa (já está encostada),
 * não desenha nada — sem isso o contorno pisca por cima da peça real. */
static void draw_ghost_piece(Renderer *r, const Board *b, const ActivePiece *active) {
    ActivePiece ghost = board_ghost_position(b, active);
    if (ghost.row == active->row)
        return;

    int rows[4], cols[4];
    int n = piece_cells(ghost.type, ghost.rot, rows, cols);
    SDL_Color c = render_piece_color(ghost.type);
    for (int i = 0; i < n; ++i) {
        int br = ghost.row + rows[i];
        int bc = ghost.col + cols[i];
        if (br < JB_BUFFER_ROWS || br >= JB_TOTAL_ROWS || bc < 0 || bc >= JB_COLS)
            continue;
        draw_ghost_block(r->sdl, bc * JB_CELL_PX, (br - JB_BUFFER_ROWS) * JB_CELL_PX, c);
    }
}
```

Em `render_frame`, trocar:

```c
if (g->has_active)
    draw_active_piece(r, &g->active);
```

por:

```c
if (g->has_active) {
    draw_ghost_piece(r, &g->board, &g->active);
    draw_active_piece(r, &g->active);
}
```

### 7.3 Preview centralizado (T09.4 + T09.5 juntos)

Uma função só resolve as duas tarefas — centraliza pela bounding box real
(min/max de `piece_cells`, não a caixa 4x4 crua) e recebe o tamanho de célula
como parâmetro, o que também resolve "a primeira maior que as demais":

```c
/* Desenha `type` centralizado dentro do slot (x,y,slot_w,slot_h), usando a
 * bounding box REAL da peça (T09.5) — não a caixa 4x4 da JB_SHAPES, que
 * deixaria I e O visivelmente fora do centro. Sempre em ROT_0: peças
 * guardadas/na fila não têm rotação própria. PIECE_NONE só desenha o slot
 * vazio. */
static void draw_piece_preview(Renderer *r, PieceType type, int x, int y, int slot_w, int slot_h,
                               int cell_px) {
    draw_slot(r->sdl, x, y, slot_w, slot_h);
    if (type == PIECE_NONE)
        return;

    int rows[4], cols[4];
    int n = piece_cells(type, ROT_0, rows, cols);
    int min_r = rows[0], max_r = rows[0], min_c = cols[0], max_c = cols[0];
    for (int i = 1; i < n; ++i) {
        if (rows[i] < min_r) min_r = rows[i];
        if (rows[i] > max_r) max_r = rows[i];
        if (cols[i] < min_c) min_c = cols[i];
        if (cols[i] > max_c) max_c = cols[i];
    }
    int box_w = (max_c - min_c + 1) * cell_px;
    int box_h = (max_r - min_r + 1) * cell_px;
    int ox = x + (slot_w - box_w) / 2;
    int oy = y + (slot_h - box_h) / 2;

    SDL_Color c = render_piece_color(type);
    for (int i = 0; i < n; ++i)
        draw_block_sized(r->sdl, ox + (cols[i] - min_c) * cell_px, oy + (rows[i] - min_r) * cell_px,
                         cell_px, c);
}
```

Em `draw_hud_panel`, trocar o bloco de NEXT (5x `draw_slot` cru) e o bloco de
HOLD (1x `draw_slot` cru) por:

```c
y += ttf_draw(r, r->font_label, "NEXT", x0, y, label_c) + 6;

PieceType next_types[JB_NEXT_QUEUE_SIZE];
bag_peek(&g->bag, next_types, JB_NEXT_QUEUE_SIZE);

const int big_w = 4 * JB_CELL_PX, big_h = 2 * JB_CELL_PX; /* cabe qualquer peça em ROT_0 */
draw_piece_preview(r, next_types[0], x0, y, big_w, big_h, JB_CELL_PX);
y += big_h + 10;

const int small_w = 4 * JB_PREVIEW_CELL_PX, small_h = 2 * JB_PREVIEW_CELL_PX;
for (int i = 1; i < JB_NEXT_QUEUE_SIZE; ++i) {
    draw_piece_preview(r, next_types[i], x0, y, small_w, small_h, JB_PREVIEW_CELL_PX);
    y += small_h + 6;
}
y += 12;

y += ttf_draw(r, r->font_label, "HOLD", x0, y, label_c) + 6;
draw_piece_preview(r, g->hold.piece, x0, y, small_w, small_h, JB_PREVIEW_CELL_PX);
y += small_h + 22;
```

(o resto de `draw_hud_panel` — título, score, level, lines, best — fica
igual.)

**Atenção de layout:** `4 * JB_CELL_PX = 128px` cabe dentro de `JB_HUD_PX =
200px`, mas a coluna vertical cresce em relação ao HUD atual (que usava 5
slots quadrados uniformes de 28px). Verificar com `--dump-frame` (mecanismo
que já existe em `main.c`) se o painel ainda cabe em `JB_WINDOW_H = 640px`
antes de considerar a etapa pronta — se não couber, reduzir
`JB_PREVIEW_CELL_PX` ou o espaçamento vertical entre slots, não inventar um
`JB_WINDOW_H` maior sem necessidade.

---

## Riscos e decisões em aberto

1. **Hard drop não pode reusar o *timer* de lock delay** (aviso da spec) —
   resolvido extraindo as *consequências* de travar
   (`lock_active_piece`) para uma função só, mas mantendo o
   `lock.lock_timer`/`grounded` exclusivos do caminho normal. Hard drop nunca
   toca em `g->lock`.

2. **Hold não pode desincronizar a next queue** — resolvido por construção:
   o hold puxa da MESMA `Bag` que `bag_peek` lê (`bag_next(&g->bag)`), não
   existe uma fila paralela. O risco real está em uma implementação que
   *copie* a fila pra um array próprio em vez de sempre derivar via
   `bag_peek` — evitar isso.

3. **Centralização pela bounding box real** — resolvido calculando
   min/max de `rows[]/cols[]` retornados por `piece_cells`, não varrendo a
   `JB_SHAPES` 4x4 crua. `piece_cells` já filtra só os 4 minos ocupados, então
   o cálculo de bounding box é direto.

4. **Block out ao trocar via hold** (não coberto pelos 11 testes): se o board
   estiver quase cheio no topo, a peça que sai do hold pode nascer colidindo.
   Decisão proposta: espelhar exatamente o que `game_spawn_piece` já faz hoje
   (`has_active = false`, sem tratamento especial) — comportamento "trava
   silenciosamente" já é uma limitação conhecida e documentada do projeto
   (HANDOFF.md: "game over visível" é da E11). Não inventar um caminho de
   erro novo só para o hold.

5. **Ordem de hold/hard drop dentro do mesmo tick**: ambos retornam cedo de
   `game_play_step` (mesmo padrão que o spawn já usa) — uma peça que acabou
   de trocar/travar não também se move/gira/cai no mesmo tick de 16ms. Se o
   jogador apertar hold E hard drop no mesmo tick, hold vence (checado
   primeiro); é uma escolha de ordenação de baixo impacto, documentada aqui
   para o caso de precisar revisar depois.

6. **`InputState` ganha 2 campos que a E10 vai substituir por inteiro**
   (`hard_drop_pressed`, `hold_pressed` → `ACT_HARD_DROP`/`ACT_HOLD`). Isso é
   churn esperado do roadmap, não um erro de design da E09 — só documentando
   pra não estranhar quando a E10 for planejada.

7. **Layout vertical do HUD** — ver "Atenção de layout" na seção 7.3. Precisa
   de verificação visual (`--dump-frame` ou manual) antes de fechar a etapa.
