# 01 — Arquitetura

> Documento de referência. Define estrutura, módulos, tipos e convenções.
> Qualquer etapa que crie um arquivo novo deve respeitar o que está aqui.

---

## 1. Stack

| Camada | Escolha | Motivo |
|---|---|---|
| Linguagem | C11 | Objetivo do projeto; controle total, zero runtime |
| Gráficos / input / janela | SDL2 | Padrão de facto, leve, multiplataforma, licença zlib |
| Texto | SDL2_ttf | Renderizar HUD sem escrever atlas de fonte na mão |
| Áudio | SDL2_mixer | Adicionado só na Etapa 12 |
| Build | CMake ≥ 3.16 | Portável Linux/Windows/macOS |
| Testes | Unity (ThrowTheSwitch) ou assert puro | Lógica pura é testável sem SDL |
| Ambiente | Docker + X11 forwarding | Build reproduzível; dev local direto no Ubuntu |
| Versionamento | Git, conventional commits | Histórico limpo, tags para releases |

**Regra de ouro do projeto:** toda a lógica de jogo é C puro, sem nenhum
`#include <SDL.h>`. SDL só aparece em `render.c`, `input.c`, `audio.c` e
`main.c`. Isso é o que torna possível testar SRS, score e colisão sem abrir
janela nenhuma.

---

## 2. Estrutura de pastas

```
jarbris/
├── CMakeLists.txt
├── Dockerfile
├── docker-compose.yml
├── Makefile                  # atalhos: make run, make test, make docker
├── .gitignore
├── .clang-format
├── README.md
├── LICENSE
│
├── docs/                     # esta SDD
│   ├── 00-contexto-investigativo.md
│   ├── 01-arquitetura.md
│   └── etapas/
│
├── include/jarbris/
│   ├── config.h              # constantes de tuning (único lugar de números mágicos)
│   ├── types.h               # tipos compartilhados, enums
│   ├── board.h
│   ├── piece.h
│   ├── srs.h
│   ├── bag.h
│   ├── scoring.h
│   ├── game.h                # orquestrador; a máquina de estados vive aqui
│   ├── input.h
│   ├── render.h
│   ├── anim.h
│   ├── audio.h
│   └── storage.h
│
├── src/
│   ├── main.c                # só: init, loop, shutdown
│   ├── core/                 # C PURO — proibido incluir SDL
│   │   ├── board.c
│   │   ├── piece.c
│   │   ├── srs.c
│   │   ├── bag.c
│   │   ├── scoring.c
│   │   └── game.c
│   └── platform/             # camada SDL
│       ├── input.c
│       ├── render.c
│       ├── anim.c
│       ├── audio.c
│       └── storage.c
│
├── assets/
│   ├── fonts/
│   ├── sfx/
│   └── music/
│
└── tests/
    ├── test_board.c
    ├── test_piece.c      # E04
    ├── test_srs.c
    ├── test_bag.c
    ├── test_scoring.c
    ├── test_gravity.c
    ├── test_lock.c       # E05
    ├── test_input.c      # E10
    └── test_game.c       # E09
```

---

## 3. Tipos centrais

`include/jarbris/types.h`:

```c
#ifndef JARBRIS_TYPES_H
#define JARBRIS_TYPES_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    PIECE_NONE = -1,
    PIECE_I = 0, PIECE_O, PIECE_T,
    PIECE_S, PIECE_Z, PIECE_J, PIECE_L,
    PIECE_COUNT = 7
} PieceType;

/* Estados de rotação SRS. Ordem importa: (rot + 1) % 4 = horário. */
typedef enum {
    ROT_0 = 0,   /* spawn        */
    ROT_R = 1,   /* horário      */
    ROT_2 = 2,   /* 180 graus    */
    ROT_L = 3    /* anti-horário */
} Rotation;

typedef enum { ROTATE_CW = 1, ROTATE_CCW = -1 } RotationDir;

typedef struct {
    PieceType type;
    Rotation  rot;
    int       col;   /* coluna da bounding box, x cresce para a direita */
    int       row;   /* linha  da bounding box, y cresce para BAIXO     */
} ActivePiece;

typedef enum {
    CLEAR_NONE = 0,
    CLEAR_SINGLE = 1,
    CLEAR_DOUBLE = 2,
    CLEAR_TRIPLE = 3,
    CLEAR_QUAD   = 4
} ClearType;

typedef enum {
    STATE_MENU,
    STATE_COUNTDOWN,
    STATE_PLAYING,
    STATE_LINE_CLEAR,   /* pausa breve para a animação */
    STATE_PAUSED,
    STATE_GAME_OVER
} GameState;

#endif
```

---

## 4. Convenção de coordenadas — leia com atenção

Esta é a decisão que mais causa bugs no projeto inteiro.

- **Grid interno:** `board[row][col]`, `row = 0` no topo do buffer, `row` cresce
  **para baixo**. `col = 0` na esquerda, cresce para a direita.
- **Tabelas SRS (documento 00):** `y` positivo é **para cima**.

**Conversão obrigatória ao aplicar um kick:**

```c
new_col = piece.col + kick.x;
new_row = piece.row - kick.y;   /* nota o sinal negativo */
```

Encapsule isso em **uma única função** (`srs_try_rotate`) e nunca aplique kick
manualmente em outro lugar.

---

## 5. Constantes de tuning

`include/jarbris/config.h` — **todo número mágico do jogo mora aqui**.
Nenhuma outra unidade de compilação pode ter literal de tuning.

```c
#define JB_COLS               10
#define JB_VISIBLE_ROWS       20
#define JB_BUFFER_ROWS         4
#define JB_TOTAL_ROWS         (JB_VISIBLE_ROWS + JB_BUFFER_ROWS)

#define JB_TARGET_FPS         60
#define JB_FIXED_DT           (1.0 / JB_TARGET_FPS)

#define JB_LOCK_DELAY_SEC     0.5
#define JB_LOCK_RESET_LIMIT   15
#define JB_DAS_FRAMES         10
#define JB_ARR_FRAMES          2
#define JB_SOFT_DROP_FACTOR   20.0   /* soft drop = gravidade * fator; piso = gravidade natural */

#define JB_LINES_PER_LEVEL    10
#define JB_NEXT_QUEUE_SIZE     5

#define JB_SCORE_SINGLE      100
#define JB_SCORE_DOUBLE      300
#define JB_SCORE_TRIPLE      500
#define JB_SCORE_QUAD        800
#define JB_SCORE_SOFT_DROP     1
#define JB_SCORE_HARD_DROP     2

#define JB_CELL_PX            32
#define JB_CLEAR_ANIM_SEC      0.3
```

---

## 6. Responsabilidade de cada módulo

| Módulo | Responsabilidade | Não faz |
|---|---|---|
| `board` | grid, colisão, travar peça, detectar e remover linhas | não sabe de score nem de tempo |
| `piece` | formas das 7 peças nos 4 estados, células ocupadas | não sabe de colisão |
| `srs` | tabelas de kick, `srs_try_rotate` | não desenha nada |
| `bag` | 7-bag, `bag_next()`, fila de próximas | não sabe do board |
| `scoring` | pontos, nível, `gravity_delay_seconds` | não muta o board |
| `game` | máquina de estados, timers, orquestra os acima | não chama SDL |
| `input` | SDL events → struct `InputState` abstrata | não altera o jogo direto |
| `render` | desenha `Game` na tela | não altera nada |
| `anim` | timers e curvas de animação | não contém lógica de jogo |
| `audio` | tocar SFX/música | — |
| `storage` | ler/gravar high scores e settings | — |

Fluxo de um frame:

```
input.c coleta eventos SDL
   ↓  InputState (struct pura)
game.c avança a simulação em passo fixo
   ↓  Game (struct pura)
render.c desenha
```

---

## 7. Loop principal com passo fixo

Timing determinístico é obrigatório: sem isso, o mesmo replay dá resultados
diferentes em máquinas diferentes, e a gravidade fica dependente de framerate.

```c
double accumulator = 0.0;
uint64_t prev = SDL_GetPerformanceCounter();

while (running) {
    uint64_t now = SDL_GetPerformanceCounter();
    double frame_time = (double)(now - prev) / SDL_GetPerformanceFrequency();
    prev = now;

    if (frame_time > 0.25) frame_time = 0.25;   /* anti espiral da morte */
    accumulator += frame_time;

    input_poll(&input);

    while (accumulator >= JB_FIXED_DT) {
        game_update(&game, &input, JB_FIXED_DT);
        accumulator -= JB_FIXED_DT;
    }

    render_frame(&renderer, &game, accumulator / JB_FIXED_DT);  /* alpha p/ interpolação */
}
```

---

## 8. Convenções de código

- Nomes de funções: `modulo_verbo_substantivo` — `board_clear_lines`,
  `srs_try_rotate`, `bag_next`.
- Structs em `PascalCase`, campos em `snake_case`.
- Macros e constantes com prefixo `JB_`.
- Funções internas de um `.c` são `static`.
- Nada de `malloc` na lógica de jogo: o board é array fixo, a bag é array fixo.
  Alocação dinâmica só para assets SDL.
- Toda função que pode falhar retorna `bool` ou um enum de erro; nunca ignore o
  retorno de função SDL.
- `.clang-format` no repositório; formatação verificada no CI.

---

## 9. Convenções de Git

- Branch principal: `main`. Trabalho em `feat/etapa-XX-nome`.
- Conventional commits: `feat:`, `fix:`, `refactor:`, `test:`, `docs:`, `chore:`.
- **Uma etapa da SDD = um PR = um merge.** Nunca misturar etapas.
- Tag ao fim de cada etapa: `git tag etapa-04`.
- Releases com tag semver: `v0.1.0` ao fim da Etapa 08 (MVP jogável).

---

## 10. Definição de pronto (aplicável a toda etapa)

Uma etapa só está concluída quando **todos** os itens abaixo são verdadeiros:

- [ ] Todos os termos de aceite da etapa passam
- [ ] Todos os testes da etapa passam
- [ ] `cmake --build build` compila sem warnings com `-Wall -Wextra -Werror`
- [ ] Nenhum arquivo em `src/core/` inclui SDL
- [ ] Nenhum número mágico novo fora de `config.h`
- [ ] Código formatado com `clang-format`
- [ ] Roda dentro do container sem erro
- [ ] Commit feito com mensagem convencional e tag da etapa criada
