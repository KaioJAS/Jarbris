#ifndef JARBRIS_INPUT_H
#define JARBRIS_INPUT_H

#include <stdbool.h>

/* Camada de input abstrata. E02 traz só o mínimo para o game loop e a máquina de
 * estados esqueleto. A E10 substitui isto pela camada completa (enum Action,
 * held/pressed/released, DAS/ARR, remapeamento).
 *
 * SEM SDL — para src/core/game.c poder incluir. A tradução de eventos SDL vive
 * em src/platform/input.c. */

typedef struct InputState {
    bool quit;                 /* janela fechada / SIGTERM / SIGINT */
    bool confirm_pressed;      /* Enter — borda de subida neste poll */
    bool back_pressed;         /* ESC — borda de subida neste poll   */
    bool toggle_debug_pressed; /* F3 — borda de subida neste poll    */
    bool rot_cw_pressed;       /* X / ↑ — borda de subida            */
    bool rot_ccw_pressed;      /* Z / Ctrl — borda de subida         */
    bool move_left_pressed;    /* ← — borda (1 passo/tecla; DAS na E10) */
    bool move_right_pressed;   /* → — borda                          */
    bool soft_drop_held;       /* ↓ — estado contínuo                 */
    bool hard_drop_pressed;    /* Espaço — borda de subida           */
    bool hold_pressed;         /* C / Shift — borda de subida        */
    int debug_fill;            /* teclas 1..7 => 0..6; -1 se nenhuma (E03 T03.5) */
} InputState;

void input_init(InputState *in);

/* Consome a fila de eventos SDL e atualiza *in. As bordas (*_pressed) valem só
 * para o poll atual: são zeradas no início de cada chamada. */
void input_poll(InputState *in);

#endif /* JARBRIS_INPUT_H */
