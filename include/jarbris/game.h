#ifndef JARBRIS_GAME_H
#define JARBRIS_GAME_H

#include "jarbris/board.h"
#include "jarbris/types.h"

/* Orquestrador: máquina de estados, timers, coordena board/piece/srs/bag/scoring.
 * NÃO chama SDL. Implementação real: E02 (game loop) em diante.
 *
 * InputState é a struct pura produzida por src/platform/input.c (E10). Aqui só
 * uma forward declaration para a assinatura de game_update ficar estável. */

typedef struct InputState InputState;

typedef struct {
    GameState state;
    Board board;

    uint64_t tick;  /* passos fixos executados desde o início */
    double elapsed; /* segundos simulados                     */

    int score;
    int level;
    int lines_total;
} Game;

void game_init(Game *g);
void game_update(Game *g, const InputState *in, double dt);

#endif /* JARBRIS_GAME_H */
