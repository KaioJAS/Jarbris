# E10 — Plano técnico (complementar a E10-input-das-arr.md)

> Baseado na leitura do código real do repo em `e953682` (pós-E09/hold/ghost,
> antes da tag `etapa-10`). A spec de produto (tarefas T10.1-T10.7, critérios
> A10.1-A10.9, lista dos 9 testes) continua sendo `E10-input-das-arr.md` — este
> documento não a substitui, só resolve o "como" com detalhe de implementação,
> no mesmo formato do `E09-plano-tecnico.md`.

---

## Decisão de escopo E10 vs E11 (ler antes do resto)

A spec de produto pede, em T10.6/T10.7, um "menu de remapeamento gravando em
`settings.ini` (via `storage.c`, E11)" e DAS/ARR "expostos nos settings". Hoje:

- `src/platform/storage.c`/`include/jarbris/storage.h` são um stub literal
  (`void storage_stub(void) {}`) — nenhuma leitura/escrita de arquivo existe.
- Não existe menu de verdade. `HANDOFF.md` confirma: *"Sem menu de verdade,
  sem pause... isso é o que falta"*, e a tabela de roadmap do próprio
  `HANDOFF.md` atribui **explicitamente** `storage.c` e o menu à **E11**
  (`"Menu, pause, countdown, game over ... storage.c (scores/settings)"`),
  não à E10.

Ou seja, a spec da E10 pede uma feature de UI+persistência que depende de
infraestrutura que só nasce na etapa seguinte. Este plano separa o que é
**mecânica testável agora** do que é **UI/persistência de outra etapa**:

### Implementado na E10

- `Action` enum + `InputState` `held`/`pressed`/`released` (T10.1) — a
  camada abstrata em si, que é o que A10.9 realmente cobra
  ("`game.c` não referencia nenhum símbolo SDL").
- `ShiftState` com DAS/ARR completos (T10.2), troca de direção recarregando
  o DAS (T10.3), last-key-wins com hand-off (T10.4) — toda a lógica dos
  critérios A10.1-A10.7.
- **`das_frames`/`arr_frames` como campos em tempo de execução dentro de
  `ShiftState`** (não `#define`), inicializados a partir de
  `JB_DAS_FRAMES`/`JB_ARR_FRAMES` em `game_init`/`game_start`. Isso é o que
  torna A10.7 ("ARR = 0 desloca até a parede num tick") testável em
  `tests/test_input.c` sem precisar de menu nem de `storage.c` — o teste seta
  `g.shift.arr_frames = 0` direto (mesmo estilo "caixa branca" que
  `test_game.c` já usa para `g.board`/`g.active`/`g.hold`). Isso resolve a
  metade **mecânica** de T10.7 ("DAS/ARR ajustáveis") sem resolver a metade
  **de produto** (jogador ajustar isso numa tela e o valor sobreviver a um
  restart).
- Rotação 180° (T10.5) como extensão, decisões de implementação abaixo.
- `input.c` com uma tabela de mapa de teclas (em vez de um `switch` gigante)
  — não é remapeamento de verdade (nada além do mapa padrão é lido/gravado),
  mas deixa a E11 trocar a tabela por uma carregada de `settings.ini` sem
  reescrever `input_poll` inteiro. É uma escolha de baixo custo que reduz
  retrabalho, não uma antecipação de escopo da E11.

### Ficam para a E11 (não implementado, não fingido)

- **Menu de remapeamento** (T10.6) — nenhuma tela nova. Não existe menu de
  verdade no jogo hoje (só `STATE_MENU` com Enter -> `STATE_PLAYING`); montar
  uma tela de remapeamento isolada, desconectada do menu/pause real que a E11
  vai construir, arriscaria trabalho de UI descartável.
- **Persistência em `settings.ini`** (A10.8: "remapeamento persiste após
  reiniciar o jogo") — `storage.c` continua stub. O mapa de teclas e os
  valores de `das_frames`/`arr_frames` voltam ao padrão a cada processo novo.
  A10.8 **não é atingido nesta etapa** — está formalmente fora do escopo,
  igual ao "block out via hold não tratado" documentado na E09.
- **Remapeamento de verdade em tempo de execução** (trocar qual `SDL_Scancode`
  cai em qual `Action`) — nem como feature só-em-memória, porque sem menu não
  há gatilho de UI para isso e nenhum dos 9 testes exige. A tabela de
  `input.c` é fixa (o mapa padrão de T10.6), só organizada para facilitar a
  E11.
- **`ACT_PAUSE`/`ACT_RESTART` com comportamento real de pausa/reinício** — a
  E11 é quem traz `STATE_PAUSED` funcional, countdown e reinício de partida
  (roadmap do `HANDOFF.md`). Nesta etapa, `ACT_PAUSE` só herda o
  comportamento que `back_pressed` já tinha (`Esc` volta pro `STATE_MENU`
  durante `STATE_PLAYING`) — sem isso, remover `back_pressed` quebraria o
  teste de E02 já existente em `test_game.c`. `ACT_RESTART` é capturado por
  `input.c` (a tecla R já vira `pressed[ACT_RESTART]`) mas **nada em `game.c`
  lê isso ainda** — plumbing inerte, seguro, sem efeito colateral.

---

## Ordem de implementação (minimiza retrabalho)

1. `input.h` — `Action` enum, novo `InputState` (held/pressed/released +
   os 4 campos que ficam fora do modelo Action).
2. `input.c` — tabela de mapa de teclas, `input_poll` recomputando
   held/pressed/released por diff de `SDL_GetKeyboardState`, mantendo o loop
   de eventos só para `quit`/`confirm_pressed`/`toggle_debug_pressed`/
   `debug_fill`.
3. `game.h` — `ShiftState`, campo `shift` em `Game`.
4. `game.c` — `game_init`/`game_start` inicializam `shift`; `resolve_shift_direction`
   + `shift_update` (T10.2-T10.4); `try_rotate_180` (T10.5); repontar todos os
   usos de campos antigos de `InputState` (`move_left_pressed`,
   `move_right_pressed`, `soft_drop_held`, `hard_drop_pressed`,
   `hold_pressed`, `back_pressed`, `rot_cw_pressed`, `rot_ccw_pressed`) para
   o novo modelo.
5. `tests/test_game.c` — adaptar os testes já existentes (E02/E04/E07/E09) que
   sintetizam `InputState` com os campos antigos.
6. `tests/test_input.c` — os 9 testes T1-T9 da E10 (usa `game.h`, do mesmo
   jeito que `test_game.c` usa `board.h` diretamente — ver "Onde os testes
   vivem" abaixo).
7. `main.c` — **nenhuma mudança de lógica** (só usa `confirm_pressed`,
   `toggle_debug_pressed`, `debug_fill`, `quit`, todos preservados
   literalmente); conferir que ainda compila.
8. `README.md` — nota curta sobre rotação 180° como extensão (checklist da
   E10 pede isso explicitamente).
9. Verificação: `make build` limpo com `-Wall -Wextra -Wpedantic -Werror`,
   `make test`, `clang-format`, `grep -rn SDL src/core/` vazio, build a partir
   de clone limpo, build no container — mesma disciplina do `HANDOFF.md`.

Nenhuma entrada nova em `tests/CMakeLists.txt` é necessária — `input` já está
no `foreach()` (hoje só compila o stub `test_input.c` de 3 linhas).

### Onde os testes vivem

Os 9 testes vão em `tests/test_input.c`, como a spec pede — mas a lógica que
eles exercitam (`ShiftState`, `resolve_shift_direction`, `shift_update`) vive
em `game.c`, não em `input.c`, porque ela precisa de `Board`/`try_shift` para
saber se um movimento é válido (mesma separação já usada na E09: o código de
`board_ghost_position` vive em `board.c`, mas os 11 testes foram todos para
`test_game.c` por instrução explícita da spec de produto — aqui é o caso
espelhado: o código vive em `game.c`, o arquivo de teste se chama
`test_input.c` por instrução da spec). `test_input.c` inclui `jarbris/game.h`,
`jarbris/config.h`, `jarbris/input.h` e constrói `Game`/`InputState` do mesmo
jeito "caixa branca" que `test_game.c` já usa (`game_init`, poke direto em
`g.board`/`g.active`/`g.shift`). Isso é consistente com "`InputState`
sintético, sem SDL" (T10.1): `game_update` já não depende de SDL.

---

## 1. `input.h`

```c
#ifndef JARBRIS_INPUT_H
#define JARBRIS_INPUT_H

#include <stdbool.h>

/* Camada de input abstrata (E10 T10.1). game.c consome só Action/InputState —
 * nunca SDL_Scancode (A10.9). A tradução de eventos SDL vive em
 * src/platform/input.c.
 *
 * held/pressed/released cobrem só as ações "de jogo" do mapa padrão (T10.6).
 * `quit`, `confirm_pressed`, `toggle_debug_pressed` e `debug_fill` ficam
 * FORA do modelo Action de propósito — são infraestrutura de menu/debug de
 * etapas anteriores (E02/E03) sem equivalente na tabela de remapeamento da
 * E10 (não há ACT_CONFIRM nem ACT_DEBUG na Guideline nem na spec). O menu de
 * verdade que consumiria confirm_pressed de outro jeito só chega na E11. Ver
 * E10-plano-tecnico.md, seção "Decisão de escopo". */
typedef enum {
    ACT_LEFT,
    ACT_RIGHT,
    ACT_SOFT_DROP,
    ACT_HARD_DROP,
    ACT_ROT_CW,
    ACT_ROT_CCW,
    ACT_ROT_180,
    ACT_HOLD,
    ACT_PAUSE,
    ACT_RESTART,
    ACT_COUNT
} Action;

typedef struct InputState {
    bool held[ACT_COUNT];     /* pressionada agora                          */
    bool pressed[ACT_COUNT];  /* borda de subida neste tick                  */
    bool released[ACT_COUNT]; /* borda de descida neste tick                 */

    bool quit;                 /* janela fechada / SIGTERM / SIGINT          */
    bool confirm_pressed;      /* Enter — MENU -> PLAYING (menu de verdade é E11) */
    bool toggle_debug_pressed; /* F3 — overlay de debug                      */
    int debug_fill;            /* teclas 1..7 => 0..6; -1 se nenhuma          */
} InputState;

void input_init(InputState *in);

/* Consome a fila de eventos SDL e atualiza *in. held/pressed/released (e os
 * *_pressed avulsos) valem só para o poll atual: são recomputados do zero em
 * cada chamada, por diff contra o estado físico do teclado no poll anterior. */
void input_poll(InputState *in);

#endif /* JARBRIS_INPUT_H */
```

Mudanças em relação ao `InputState` atual: saem `move_left_pressed`,
`move_right_pressed`, `soft_drop_held`, `hard_drop_pressed`, `hold_pressed`,
`rot_cw_pressed`, `rot_ccw_pressed`, `back_pressed` (viram `held`/`pressed`/
`released` indexados por `Action`, exceto `back_pressed`, que vira
`pressed[ACT_PAUSE]` — ver seção 4). Ficam intocados `quit`,
`confirm_pressed`, `toggle_debug_pressed`, `debug_fill`.

---

## 2. `input.c`

```c
#include "jarbris/input.h"

#include <SDL2/SDL.h>

/* Mapa padrão (T10.6), até 3 scancodes por ação; slots não usados =
 * SDL_SCANCODE_UNKNOWN (valor 0 — nunca aparece "pressionado de verdade" em
 * SDL_GetKeyboardState, seguro como terminador). Tabela em vez de switch:
 * quando a E11 ligar remapeamento de verdade, troca-se esta tabela por uma
 * carregada de settings.ini sem mexer no resto de input_poll — ver
 * E10-plano-tecnico.md. */
static const SDL_Scancode kKeymap[ACT_COUNT][3] = {
    [ACT_LEFT] = {SDL_SCANCODE_LEFT, SDL_SCANCODE_UNKNOWN, SDL_SCANCODE_UNKNOWN},
    [ACT_RIGHT] = {SDL_SCANCODE_RIGHT, SDL_SCANCODE_UNKNOWN, SDL_SCANCODE_UNKNOWN},
    [ACT_SOFT_DROP] = {SDL_SCANCODE_DOWN, SDL_SCANCODE_UNKNOWN, SDL_SCANCODE_UNKNOWN},
    [ACT_HARD_DROP] = {SDL_SCANCODE_SPACE, SDL_SCANCODE_UNKNOWN, SDL_SCANCODE_UNKNOWN},
    [ACT_ROT_CW] = {SDL_SCANCODE_UP, SDL_SCANCODE_X, SDL_SCANCODE_UNKNOWN},
    [ACT_ROT_CCW] = {SDL_SCANCODE_Z, SDL_SCANCODE_LCTRL, SDL_SCANCODE_RCTRL},
    [ACT_ROT_180] = {SDL_SCANCODE_A, SDL_SCANCODE_UNKNOWN, SDL_SCANCODE_UNKNOWN},
    [ACT_HOLD] = {SDL_SCANCODE_C, SDL_SCANCODE_LSHIFT, SDL_SCANCODE_RSHIFT},
    [ACT_PAUSE] = {SDL_SCANCODE_ESCAPE, SDL_SCANCODE_P, SDL_SCANCODE_UNKNOWN},
    [ACT_RESTART] = {SDL_SCANCODE_R, SDL_SCANCODE_UNKNOWN, SDL_SCANCODE_UNKNOWN},
};

static bool prev_held[ACT_COUNT]; /* estado físico do poll anterior, pra borda */

void input_init(InputState *in) {
    *in = (InputState){0};
    in->debug_fill = -1;
    for (int a = 0; a < ACT_COUNT; ++a)
        prev_held[a] = false;
}

void input_poll(InputState *in) {
    /* Bordas avulsas valem só para este poll. `quit` é permanente uma vez setado. */
    in->confirm_pressed = false;
    in->toggle_debug_pressed = false;
    in->debug_fill = -1;

    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        switch (e.type) {
        case SDL_QUIT:
            in->quit = true;
            break;
        case SDL_KEYDOWN:
            if (e.key.repeat)
                break;
            switch (e.key.keysym.sym) {
            case SDLK_RETURN:
            case SDLK_KP_ENTER:
                in->confirm_pressed = true;
                break;
            case SDLK_F3:
                in->toggle_debug_pressed = true;
                break;
            case SDLK_1:
            case SDLK_2:
            case SDLK_3:
            case SDLK_4:
            case SDLK_5:
            case SDLK_6:
            case SDLK_7:
                in->debug_fill = e.key.keysym.sym - SDLK_1;
                break;
            default:
                break;
            }
            break;
        default:
            break;
        }
    }

    /* Action held/pressed/released: lidos como estado FÍSICO contínuo
     * (SDL_GetKeyboardState), não por evento KEYDOWN/KEYUP — T10.4 precisa
     * saber com confiança "as duas direções seguradas ao mesmo tempo", e
     * várias ações têm 2-3 scancodes (ex.: Z e LCTRL e RCTRL para
     * ACT_ROT_CCW); eventos individuais por tecla complicariam o "OR" entre
     * teclas do mesmo mapa (teria que rastrear held por SCANCODE, não por
     * Action, e agregar). Consultar o teclado a cada poll, comparando com
     * prev_held, é mais simples e cobre exatamente o contrato de T10.1. */
    const Uint8 *ks = SDL_GetKeyboardState(NULL);
    for (int a = 0; a < ACT_COUNT; ++a) {
        bool now = false;
        for (int k = 0; k < 3; ++k) {
            SDL_Scancode sc = kKeymap[a][k];
            if (sc != SDL_SCANCODE_UNKNOWN && ks[sc])
                now = true;
        }
        in->held[a] = now;
        in->pressed[a] = now && !prev_held[a];
        in->released[a] = !now && prev_held[a];
        prev_held[a] = now;
    }
}
```

**Risco aceito:** `prev_held` é `static` em `input.c` — funciona porque o
processo só tem uma `InputState` viva por vez (`main.c` declara uma única
`InputState input;`). Se algum dia existir mais de um `InputState` polado em
paralelo (não há caso de uso hoje), isso quebra — documentado aqui para não
surpreender depois. `input_init` reseta `prev_held`, então múltiplas
`Game`/`InputState` sequenciais (ex.: um teste hipotético chamando
`input_init` de novo) continuam corretas.

---

## 3. `game.h`

Junto de `LockState`/`LineClearAnim`/`Hold`:

```c
/* DAS/ARR (E10 T10.2-T10.4). `das_frames`/`arr_frames` são campos em tempo de
 * execução (não #define) — recebem JB_DAS_FRAMES/JB_ARR_FRAMES por padrão em
 * game_init/game_start, mas existir como campo (não macro) é o que permite
 * tests/test_input.c testar ARR=0 (T10.7/A10.7) sem precisar de settings.ini
 * nem de menu (que são E11 — ver E10-plano-tecnico.md, "Decisão de escopo").
 * `direction` é a direção "vencedora" atual (-1/0/+1) segundo a regra de
 * last-key-wins (T10.4). */
typedef struct {
    int direction;
    int das_counter;
    int arr_counter;
    bool das_charged;
    int das_frames;
    int arr_frames;
} ShiftState;
```

Em `Game`, junto de `LockState lock;`:

```c
ShiftState shift;
```

Assinaturas públicas de `game.h` não mudam (`game_init`, `game_update`,
`game_spawn_piece` continuam iguais).

---

## 4. `game.c`

### 4.1 Inicialização

Em `game_init` (junto de `g->hold.piece = PIECE_NONE;`) **e** em `game_start`
(mesma razão do `hold`: reiniciar a partida deve zerar o estado de DAS/ARR):

```c
g->shift = (ShiftState){0};
g->shift.das_frames = JB_DAS_FRAMES;
g->shift.arr_frames = JB_ARR_FRAMES;
```

### 4.2 `resolve_shift_direction` — a parte sutil (T10.3/T10.4)

Colocar logo depois de `try_shift` (que já existe, sem mudanças de
assinatura):

```c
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
     * MESMO tick (não acontece com teclado físico via SDL, mas um teste
     * sintético pode construir isso) — desempate arbitrário e documentado:
     * direita vence. Nenhum dos 9 testes cobre esse desempate. */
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
```

### 4.3 `shift_update` — DAS/ARR (T10.2, T10.7 mecânico)

```c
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
```

Notas de implementação:

- O `for (int i = 0; i < JB_COLS && try_shift(...); ++i) {}` é limitado a
  `JB_COLS` (10) pela mesma disciplina defensiva já usada no `for` de
  gravidade e no `board_ghost_position` da E09 — na prática `try_shift`
  sempre para sozinho ao colidir (parede ou pilha), então o teto nunca é
  atingido, mas o padrão do projeto prefere cotas explícitas a loops
  "confiando" que vão terminar.
- `try_shift` já chama `on_successful_move` internamente (reseta lock delay
  em movimento bem-sucedido) — nada muda aí.
- Contagem verificada contra os 9 testes: com `JB_DAS_FRAMES=10`,
  `JB_ARR_FRAMES=2`, tick 1 (toque) → `das_counter=1`; ticks 2-9 → 2..9 (não
  carrega, bate T2); tick 10 → `das_counter=10` → carrega (bate T3, sem
  mover neste tick); ticks 11-12 → `arr_counter=1,2` → move no tick 12 (bate
  T4: 1 inicial + 1 do ARR).
- **Decisão não coberta pela spec:** tecla já segurada ANTES de `PLAYING`
  começar (ou antes da peça nascer) não dispara movimento sozinha — só um
  `pressed[]` novo "captura". É o comportamento padrão de praticamente todo
  clone (o "toque inicial" é edge-triggered, não level-triggered) e nenhum
  dos 9 testes contradiz isso; documentado aqui por não estar no enunciado.

### 4.4 Rotação 180° (T10.5)

Perto de `srs_try_rotate`'s uso atual, adicionar:

```c
/* Rotação 180° (T10.5) — extensão fora da Guideline, sem tabela de kick
 * própria. Implementada como duas rotações HORÁRIAS em sequência
 * (rot -> rot+1 -> rot+2): escolha arbitrária (CCW+CCW chegaria no mesmo
 * `rot` final por um caminho de kicks diferente) mas determinística, e é a
 * leitura mais direta de "implementar como duas rotações" da spec.
 *
 * Atômica por decisão de design (não especificada pela spec): se a 1ª
 * rotação suceder mas a 2ª falhar, desfaz a 1ª — a peça fica exatamente
 * onde estava. Um "rotacionar 180°" que decidisse deixar a peça girada só
 * 90° quando o kick final falha quebraria a expectativa do jogador de uma
 * ação única, e diverge do padrão já usado em hold/hard drop (E09): ambos
 * são tudo-ou-nada dentro do tick. */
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
```

### 4.5 `game_play_step` — repontar tudo para o novo `InputState`

```c
static void game_play_step(Game *g, const InputState *in) {
    if (in->pressed[ACT_PAUSE]) { /* era back_pressed — ver "Decisão de escopo" */
        g->state = STATE_MENU;
        g->has_active = false;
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

    /* 0b. Hard drop — teleporta pra posição do ghost e trava JÁ. */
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
        if (try_rotate_180(g))
            on_successful_move(g);
    } else if (in->pressed[ACT_ROT_CW] || in->pressed[ACT_ROT_CCW]) {
        RotationDir dir = in->pressed[ACT_ROT_CW] ? ROTATE_CW : ROTATE_CCW;
        g->last_rot_from = g->active.rot;
        g->last_rot_to = (Rotation)(((int)g->active.rot + (dir == ROTATE_CW ? 1 : 3)) % 4);
        if (srs_try_rotate(&g->board, &g->active, dir, &g->last_kick_index))
            on_successful_move(g);
    }

    /* 3. Gravidade acumulada. */
    double delay = gravity_delay_seconds(g->level);
    if (in->held[ACT_SOFT_DROP]) {
        double sd = delay / JB_SOFT_DROP_FACTOR;
        if (sd < delay)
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
        if (in->held[ACT_SOFT_DROP])
            g->soft_drop_cells += 1;
    }

    /* 4. Apoio e lock delay — sem mudança. */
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
```

Resumo do que mudou nesta função em relação ao código atual: `in->back_pressed`
→ `in->pressed[ACT_PAUSE]`; `in->hold_pressed` → `in->pressed[ACT_HOLD]`;
`in->hard_drop_pressed` → `in->pressed[ACT_HARD_DROP]`; o bloco de movimento
1-passo-por-tecla vira uma chamada a `shift_update`; o bloco de rotação ganha
o ramo `ACT_ROT_180` antes do CW/CCW; `in->soft_drop_held` → `in->held[ACT_SOFT_DROP]`
(2 ocorrências). Nenhuma outra função de `game.c` muda (`lock_active_piece`,
`handle_hold`, `activate_piece_at_spawn`, `game_spawn_piece`,
`game_line_clear_step`, `game_update` ficam como estão hoje).

`Action` já está visível em `game.c` sem novo `#include` — `game.h` já inclui
`jarbris/input.h`.

---

## 5. `tests/test_game.c` — adaptar os testes existentes

`Action`/`InputState` mudam de forma; `none()` continua funcionando sem
alteração (`InputState in = {0};` já zera os arrays `held`/`pressed`/
`released` junto). Trocar campo por campo:

| Linha (hoje) | Campo antigo | Novo |
|---|---|---|
| `in.back_pressed = true;` (Esc PLAYING->MENU, E02) | `back_pressed` | `in.pressed[ACT_PAUSE] = true;` |
| `mv.move_left_pressed = true;` (E07, ignorado durante clear) | `move_left_pressed` | `mv.pressed[ACT_LEFT] = true; mv.held[ACT_LEFT] = true;` |
| `hd.hard_drop_pressed = true;` (T4, T5, T11 — 3 ocorrências no loop + 1 fora) | `hard_drop_pressed` | `hd.pressed[ACT_HARD_DROP] = true; hd.held[ACT_HARD_DROP] = true;` |
| `hold_in.hold_pressed = true;` / `hold_in2...` (T6, T7, T8 ×2, T9, T10, T11 — 7 ocorrências) | `hold_pressed` | `hold_in.pressed[ACT_HOLD] = true; hold_in.held[ACT_HOLD] = true;` |

Convenção a seguir em TODAS as trocas acima: ao sintetizar um toque de 1 tick
num teste, setar `held[ACT]` E `pressed[ACT]` juntos — é o que `input_poll`
realmente produziria num poll onde a tecla acabou de descer. `game.c` hoje só
lê `pressed[]` nesses pontos (não `held[]`), então tecnicamente bastaria
`pressed`, mas manter os dois evita testes "impossíveis" (um `held=false` com
`pressed=true` nunca sai de um `input_poll` real) e blinda o teste se algum
dia `game.c` passar a também olhar `held[]` nesses ramos.

Nenhuma outra parte de `test_game.c` toca em `InputState` (os testes T1-T3 de
`board_ghost_position` não usam `InputState` de jeito nenhum — só `Board`/
`ActivePiece`).

---

## 6. `tests/test_input.c` — os 9 testes

```c
/* test_input — E10: DAS, ARR, troca de direção, last-key-wins.
 * ShiftState/resolve_shift_direction/shift_update vivem em game.c (precisam
 * de Board/try_shift pra saber se um movimento é válido) — ver
 * E10-plano-tecnico.md, "Onde os testes vivem". */

#include <stdio.h>

#include "jarbris/board.h"
#include "jarbris/config.h"
#include "jarbris/game.h"
#include "jarbris/input.h"

static int fails = 0;
#define CHECK(cond, msg)                                                                         \
    do {                                                                                          \
        if (!(cond)) {                                                                            \
            printf("FAIL: %s\n", (msg));                                                          \
            fails++;                                                                              \
        }                                                                                          \
    } while (0)

static InputState none(void) {
    InputState in = {0};
    in.debug_fill = -1;
    return in;
}

/* Sobe um Game em STATE_PLAYING com uma peça O em campo vazio na posição de
 * spawn — mesma peça/posição usada nos testes de hard drop da E09, pra ter
 * espaço de sobra dos dois lados e nenhuma ambiguidade de forma. */
static void setup(Game *g, uint64_t seed) {
    game_init(g, seed);
    g->state = STATE_PLAYING;
    board_clear(&g->board);
    g->active = (ActivePiece){.type = PIECE_O, .rot = ROT_0, .row = JB_SPAWN_ROW, .col = JB_SPAWN_COL};
    g->has_active = true;
}

int main(void) {
    Game g;

    /* T1 — 1 tick pressionado -> 1 movimento */
    {
        setup(&g, 101);
        int start_col = g.active.col;
        InputState in = none();
        in.held[ACT_LEFT] = true;
        in.pressed[ACT_LEFT] = true;
        game_update(&g, &in, 1.0 / 60.0);
        CHECK(g.active.col == start_col - 1, "T1 toque inicial move exatamente 1 célula");
        CHECK(g.shift.direction == -1 && g.shift.das_counter == 1 && !g.shift.das_charged,
              "T1 estado do ShiftState após o toque inicial");
    }

    /* T2 — 9 ticks segurando -> ainda 1 movimento (DAS não carregou) */
    {
        setup(&g, 102);
        InputState press = none();
        press.held[ACT_LEFT] = true;
        press.pressed[ACT_LEFT] = true;
        game_update(&g, &press, 1.0 / 60.0); /* tick 1: move */
        int col_after_move = g.active.col;

        InputState hold = none();
        hold.held[ACT_LEFT] = true; /* sem pressed: já não é toque novo */
        for (int t = 2; t <= 9; ++t)
            game_update(&g, &hold, 1.0 / 60.0);

        CHECK(g.active.col == col_after_move, "T2 9 ticks segurando ainda é só 1 movimento");
        CHECK(!g.shift.das_charged, "T2 DAS não carregou em 9 ticks");
    }

    /* T3 — 10 ticks -> DAS carrega */
    {
        setup(&g, 103);
        InputState press = none();
        press.held[ACT_LEFT] = true;
        press.pressed[ACT_LEFT] = true;
        game_update(&g, &press, 1.0 / 60.0);
        int col_after_move = g.active.col;

        InputState hold = none();
        hold.held[ACT_LEFT] = true;
        for (int t = 2; t <= 10; ++t)
            game_update(&g, &hold, 1.0 / 60.0);

        CHECK(g.shift.das_charged, "T3 DAS carrega exatamente no tick 10");
        CHECK(g.active.col == col_after_move, "T3 carregar o DAS não move sozinho neste tick");
    }

    /* T4 — 12 ticks -> 2 movimentos (1 inicial + 1 do ARR) */
    {
        setup(&g, 104);
        InputState press = none();
        press.held[ACT_LEFT] = true;
        press.pressed[ACT_LEFT] = true;
        game_update(&g, &press, 1.0 / 60.0);
        int col_after_first = g.active.col;

        InputState hold = none();
        hold.held[ACT_LEFT] = true;
        for (int t = 2; t <= 12; ++t)
            game_update(&g, &hold, 1.0 / 60.0);

        CHECK(g.active.col == col_after_first - 1,
              "T4 12 ticks -> 2º movimento vem do ARR (10 de DAS + 2 de ARR)");
    }

    /* T5 — soltar zera das_counter e das_charged */
    {
        setup(&g, 105);
        InputState press = none();
        press.held[ACT_LEFT] = true;
        press.pressed[ACT_LEFT] = true;
        game_update(&g, &press, 1.0 / 60.0);

        InputState hold = none();
        hold.held[ACT_LEFT] = true;
        for (int t = 2; t <= 10; ++t) /* carrega o DAS */
            game_update(&g, &hold, 1.0 / 60.0);
        CHECK(g.shift.das_charged, "T5 pré-condição: DAS carregado");

        InputState release = none();
        release.released[ACT_LEFT] = true; /* held[ACT_LEFT] já false por default */
        game_update(&g, &release, 1.0 / 60.0);

        CHECK(g.shift.direction == 0 && g.shift.das_counter == 0 && !g.shift.das_charged &&
                  g.shift.arr_counter == 0,
              "T5 soltar zera direction/das_counter/das_charged/arr_counter");
    }

    /* T6 — inverter direção recarrega o DAS */
    {
        setup(&g, 106);
        InputState press_left = none();
        press_left.held[ACT_LEFT] = true;
        press_left.pressed[ACT_LEFT] = true;
        game_update(&g, &press_left, 1.0 / 60.0);
        int col_after_left = g.active.col;

        InputState hold_left = none();
        hold_left.held[ACT_LEFT] = true;
        for (int t = 2; t <= 10; ++t) /* carrega o DAS segurando ESQUERDA */
            game_update(&g, &hold_left, 1.0 / 60.0);
        CHECK(g.shift.das_charged, "T6 pré-condição: DAS carregado segurando esquerda");

        InputState switch_dir = none(); /* larga esquerda, aperta direita no mesmo tick */
        switch_dir.released[ACT_LEFT] = true;
        switch_dir.pressed[ACT_RIGHT] = true;
        switch_dir.held[ACT_RIGHT] = true;
        game_update(&g, &switch_dir, 1.0 / 60.0);

        CHECK(g.active.col == col_after_left + 1, "T6 inverter direção move 1 célula na hora");
        CHECK(g.shift.direction == +1 && g.shift.das_counter == 1 && !g.shift.das_charged,
              "A10.4 inverter direção recarrega o DAS do zero, não herda a carga");
    }

    /* T7 — ambas pressionadas: a última vence (e soltar a mais recente
     * devolve o controle à que continua segurada, também com DAS recarregado) */
    {
        setup(&g, 107);
        InputState press_left = none();
        press_left.held[ACT_LEFT] = true;
        press_left.pressed[ACT_LEFT] = true;
        game_update(&g, &press_left, 1.0 / 60.0);
        int col0 = g.active.col;

        InputState hold_left = none();
        hold_left.held[ACT_LEFT] = true;
        for (int t = 2; t <= 5; ++t) /* segura só esquerda por mais 4 ticks, sem carregar DAS */
            game_update(&g, &hold_left, 1.0 / 60.0);
        CHECK(!g.shift.das_charged, "T7 pré-condição: DAS ainda não carregou");

        InputState both = none(); /* aperta direita SEM soltar esquerda */
        both.held[ACT_LEFT] = true;
        both.held[ACT_RIGHT] = true;
        both.pressed[ACT_RIGHT] = true;
        game_update(&g, &both, 1.0 / 60.0);

        CHECK(g.active.col == col0 + 1, "A10.5 com as duas seguradas, a última pressionada vence");
        CHECK(g.shift.direction == +1 && g.shift.das_counter == 1,
              "A10.5 assumir o controle recarrega o DAS");

        InputState release_right = none(); /* solta a direita; esquerda continua segurada */
        release_right.held[ACT_LEFT] = true;
        release_right.released[ACT_RIGHT] = true;
        game_update(&g, &release_right, 1.0 / 60.0);

        CHECK(g.active.col == col0, "A10.5 soltar a mais recente devolve o controle à outra");
        CHECK(g.shift.direction == -1 && g.shift.das_counter == 1,
              "A10.5 devolver o controle também recarrega o DAS");
    }

    /* T8 — ARR = 0 move até colidir num único tick */
    {
        setup(&g, 108);
        g.shift.arr_frames = 0; /* T10.7 mecânico: campo em runtime, sem menu/settings — ver plano */

        InputState press = none();
        press.held[ACT_LEFT] = true;
        press.pressed[ACT_LEFT] = true;
        game_update(&g, &press, 1.0 / 60.0); /* tick 1 */

        InputState hold = none();
        hold.held[ACT_LEFT] = true;
        for (int t = 2; t <= 10; ++t) /* tick 10: carrega o DAS E desliza até a parede no MESMO tick */
            game_update(&g, &hold, 1.0 / 60.0);

        CHECK(g.shift.das_charged, "T8 pré-condição: DAS carregou");
        ActivePiece one_more_left = g.active;
        one_more_left.col -= 1;
        CHECK(board_collides(&g.board, &one_more_left),
              "A10.7 ARR=0 desliza até colidir com a parede no tick em que o DAS carrega");
    }

    /* T9 — pressed[] é limpo no tick seguinte (contrato que input_poll
     * precisa cumprir; aqui simulado por structs sintéticos frescos por
     * tick, como o resto do arquivo já faz). Mostra os dois lados: se
     * pressed[] for corretamente tratado como borda de 1 tick, só 1
     * movimento acontece; um InputState (propositalmente incorreto) que
     * mantivesse pressed[]=true no tick seguinte dispararia uma 2ª "captura"
     * — o que prova por que input_poll TEM que zerar a borda a cada poll. */
    {
        setup(&g, 109);
        InputState tick1 = none();
        tick1.held[ACT_LEFT] = true;
        tick1.pressed[ACT_LEFT] = true;
        game_update(&g, &tick1, 1.0 / 60.0);
        int col_after_tick1 = g.active.col;

        InputState tick2_correto = none();
        tick2_correto.held[ACT_LEFT] = true; /* pressed[] já limpo, como input_poll faria */
        game_update(&g, &tick2_correto, 1.0 / 60.0);
        CHECK(g.active.col == col_after_tick1,
              "T9 com pressed[] limpo no tick seguinte, não há 2º movimento");

        /* Mesmo cenário, mas simulando um input_poll (hipotético) que NÃO
         * limpasse pressed[] entre polls: prova que o comportamento acima
         * depende genuinamente da borda ser recomputada a cada tick. */
        setup(&g, 110);
        game_update(&g, &tick1, 1.0 / 60.0);
        int col_bug_tick1 = g.active.col;
        InputState tick2_bugado = tick1; /* pressed[ACT_LEFT] continua true, por construção */
        game_update(&g, &tick2_bugado, 1.0 / 60.0);
        CHECK(g.active.col == col_bug_tick1 - 1,
              "T9 (contraste) pressed[] não-limpo dispara uma 2ª captura indevida");
    }

    if (fails == 0)
        puts("PASS");
    return fails ? 1 : 0;
}
```

Observação sobre T9: a segunda metade do teste reusa `setup(&g, 110)` e o
MESMO `Game g` (não uma segunda instância) só pra não precisar declarar uma
segunda variável — como `setup()` já chama `game_init` de novo, o estado
anterior é totalmente descartado; não há vazamento de estado entre as duas
metades do teste.

---

## 7. `main.c`

Nenhuma mudança de lógica. Os únicos campos de `InputState` que `main.c` lê
são `input.quit`, `input.toggle_debug_pressed`, `input.debug_fill` (loop
principal) e `confirm.confirm_pressed` (bloco `--dump-frame`) — todos
preservados literalmente pelo novo `InputState`. Só precisa recompilar; se o
build ficar limpo com `-Werror`, não há nada a fazer aqui além de conferir.

(Opcional, cosmético: a string de `--version` ainda diz `"jarbris 0.0.0 (E08
score + niveis)"` — desatualizada desde a E09. Atualizar pra mencionar E10 é
de baixo risco e baixo valor; não é um critério de aceite de nenhuma etapa,
fica a critério de quem implementar.)

---

## 8. `README.md`

Checklist da E10 pede "Rotação 180° documentada como extensão". O `README.md`
raiz está desatualizado (ainda diz "Estado: E00/E01"), então uma seção nova
followed by isso teria pouco contexto ao redor. Sugestão mínima: uma linha
em "Estado" ou uma subseção "Controles" citando `A` como rotação 180°,
"extensão além da Guideline (ver `especificacoes-jarbris/00-contexto-investigativo.md`
§12 e `E10-input-das-arr.md` T10.5)". Não é bloqueante para os critérios de
aceite A10.1-A10.9 (nenhum deles menciona README), só está no checklist da
spec de produto — baixo esforço, incluir junto do resto da etapa.

---

## Riscos e decisões em aberto

1. **Decisão de escopo E10 vs E11** — já detalhada no topo deste documento.
   Resumo: `Action`/`InputState`/`ShiftState`/rotação 180° são E10 de
   verdade; menu de remapeamento e persistência em `settings.ini` (T10.6,
   A10.8) ficam para a E11, porque dependem de `storage.c` (hoje stub vazio)
   e de um menu que ainda não existe. `das_frames`/`arr_frands` como campos
   de runtime resolvem a parte MECÂNICA de T10.7 sem resolver a parte de
   produto (ajuste via UI persistido).

2. **`resolve_shift_direction` unifica T10.3 e a 1ª metade de T10.4** — uma
   tecla nova pressionada vence sempre, independente de a direção anterior
   continuar segurada ou ter sido solta no mesmo tick. Isso é uma
   simplificação deliberada: o enunciado da spec descreve os dois cenários
   separadamente, mas do ponto de vista de estado (`held`/`pressed`) eles são
   o mesmo evento (`pressed[]` de uma direção diferente da ativa). Reduz a
   lógica a um `if` só, ao custo de exigir os testes T6/T7 provarem os dois
   ângulos separadamente (o que o plano acima faz).

3. **Desempate de duas teclas pressionadas no MESMO tick** (`r_pressed &&
   l_pressed` simultâneos) — decisão arbitrária: direita vence. Não é um
   cenário alcançável por um teclado físico via eventos SDL discretos (as
   duas bordas nunca nascem exatamente no mesmo poll na prática), só um teste
   sintético poderia forçar isso, e nenhum dos 9 testes exige. Documentado
   pra não ser reinventado sob pressão depois.

4. **Rotação 180° atômica (desfaz a 1ª rotação se a 2ª falhar)** — decisão
   não coberta pela spec, resolvida seguindo o precedente de hold/hard drop
   da E09 (ações tudo-ou-nada dentro de um tick). Escolha de caminho (CW+CW,
   não CCW+CCW) também é arbitrária — produz o mesmo `rot` final por um
   caminho de kicks diferente; nenhum teste dos 9 exercita rotação 180°
   (nenhum é pedido pela spec fora dos DAS/ARR), então isso fica sem
   cobertura automatizada nesta etapa. Recomendação (não obrigatória): 1-2
   testes extras em `tests/test_game.c` cobrindo (a) 180° em campo aberto
   chega em `rot+2` e (b) o caso atômico (1ª rotação possível, 2ª bloqueada
   por uma pilha construída pro teste) deixa `g.active` intocado.

5. **`ACT_PAUSE` herda o comportamento antigo de `back_pressed`** (volta pra
   `STATE_MENU` a partir de `STATE_PLAYING`) em vez de nada — só pra não
   quebrar o teste de E02 já existente em `test_game.c` ("Esc no PLAYING
   volta para MENU"). Não é pausa de verdade (`STATE_PAUSED` continua
   inatingível por input, como hoje); a pausa de verdade é E11.

6. **`ACT_RESTART` é plumbing morto nesta etapa** — `input.c` já traduz `R`
   pra `pressed[ACT_RESTART]`, mas nenhum código em `game.c` lê isso. Seguro
   (não quebra nada), mas fica registrado pra não ser confundido com
   "reiniciar já funciona".

7. **Tecla segurada antes da peça nascer / antes de `PLAYING` não move
   sozinha** — só um `pressed[]` nasce quando uma tecla já estava física e
   continuamente para baixo antes do estado relevante começar; é
   edge-triggered por design (`resolve_shift_direction` só "captura" via
   `pressed[]`). Não coberto por nenhum dos 9 testes; comportamento padrão
   de mercado, incluído aqui só pra registro.

8. **`prev_held` estático em `input.c`** — funciona porque só existe uma
   `InputState`/processo (ver seção 2). Não é testável (não tem SDL nos
   testes) — só a lógica pura em `game.c`/`ShiftState` é coberta pelos 9
   testes; `input.c` em si permanece sem teste automatizado, como já era o
   caso antes da E10 (module `input` só virou `test_input.c` de verdade
   nesta etapa, e mesmo assim só testa a lógica que mora em `game.c`).
