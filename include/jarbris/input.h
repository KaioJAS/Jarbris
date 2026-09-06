#ifndef JARBRIS_INPUT_H
#define JARBRIS_INPUT_H

#include <stdbool.h>

#include "jarbris/config.h"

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
 * especificacoes-jarbris/E10-plano-tecnico.md, seção "Decisão de escopo". */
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
    bool pressed[ACT_COUNT];  /* borda de subida neste tick                 */
    bool released[ACT_COUNT]; /* borda de descida neste tick                */

    bool quit;                 /* janela fechada / SIGTERM / SIGINT               */
    bool confirm_pressed;      /* Enter — ativa o item selecionado no menu        */
    bool toggle_debug_pressed; /* F3 — overlay de debug                           */
    int debug_fill;            /* teclas 1..7 => 0..6; -1 se nenhuma               */

    /* E11 T11.6: scancode BRUTO de qualquer tecla nova pressionada neste
     * poll (-1 se nenhuma) — não passa pelo mapa de Action. Só a tela de
     * Controles usa isso, pra capturar uma tecla ainda não vinculada a
     * nada durante o remapeamento (held/pressed/released[] só cobrem
     * teclas já mapeadas, então não servem pra esse propósito). */
    int last_scancode_pressed;
} InputState;

void input_init(InputState *in);

/* Consome a fila de eventos SDL e atualiza *in. `held` é sempre a leitura
 * física mais recente; `pressed`/`released` (e os *_pressed avulsos)
 * ACUMULAM (OR) entre polls — várias chamadas podem acontecer entre dois
 * ticks de game_update (render mais rápido que os 60Hz da simulação), e
 * zerar a cada poll perderia um toque rápido ainda não consumido. Quem
 * limpa essas bordas é input_end_tick, não input_poll. */
void input_poll(InputState *in);

/* Zera as bordas de 1 tick (pressed/released/confirm_pressed/
 * toggle_debug_pressed/debug_fill/last_scancode_pressed) depois que um
 * game_update() as consumiu de verdade. Chamar exatamente uma vez por tick
 * de simulação que rodou — nunca por frame de render. */
void input_end_tick(InputState *in);

/* Remapeamento (E11 T11.6). `keymap` usa a mesma convenção de
 * `Settings.keymap` em storage.h: scancode como `int` puro (0 = slot
 * vazio), não `SDL_Scancode` — por isso esta declaração não precisa de SDL
 * nem storage.h. Ações cujos 3 slots vierem todos 0 mantêm o mapa padrão
 * embutido (settings ausente/sem essa ação ainda) — ver input.c.
 * Sem `const`: `int[N][M]` -> `const int[N][M]` não é uma conversão válida
 * em C antes do C23 (-Wpedantic acusa) — a função só lê `keymap`, não
 * escreve nele, apesar da assinatura. */
void input_set_keymap(int keymap[ACT_COUNT][JB_KEYMAP_SLOTS]);

/* Mapa de teclas atual (padrão embutido + qualquer override já aplicado por
 * input_set_keymap) — pra uma tela de Controles mostrar/editar e pra
 * persistir de volta em storage_save_settings. */
void input_get_keymap(int out_keymap[ACT_COUNT][JB_KEYMAP_SLOTS]);

#endif /* JARBRIS_INPUT_H */
