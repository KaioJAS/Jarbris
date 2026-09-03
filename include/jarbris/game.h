#ifndef JARBRIS_GAME_H
#define JARBRIS_GAME_H

#include "jarbris/board.h"
#include "jarbris/input.h"
#include "jarbris/types.h"

/* Orquestrador: máquina de estados, timers, coordena board/piece/srs/bag/scoring.
 * NÃO chama SDL. Implementação real cresce a partir da E02 (game loop). */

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

/* Um passo fixo da simulação. `in` pode ser NULL (testes de timing puro). */
void game_update(Game *g, const InputState *in, double dt);

#endif /* JARBRIS_GAME_H */
