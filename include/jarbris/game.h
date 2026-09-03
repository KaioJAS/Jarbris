#ifndef JARBRIS_GAME_H
#define JARBRIS_GAME_H

#include "jarbris/bag.h"
#include "jarbris/board.h"
#include "jarbris/input.h"
#include "jarbris/types.h"

/* Orquestrador: máquina de estados, timers, coordena board/piece/srs/bag/scoring.
 * NÃO chama SDL. */

typedef struct {
    GameState state;
    Board board;

    Bag bag;
    ActivePiece active;
    bool has_active;
    uint64_t seed; /* semente da bag; reusada ao reiniciar */

    uint64_t tick;  /* passos fixos executados desde o início */
    double elapsed; /* segundos simulados                     */

    int score;
    int level;
    int lines_total;
} Game;

void game_init(Game *g, uint64_t seed);

/* Um passo fixo da simulação. `in` pode ser NULL (testes de timing puro). */
void game_update(Game *g, const InputState *in, double dt);

/* Nasce a próxima peça da bag em ROT_0, na coluna/linha de spawn (config.h).
 * Retorna false se já nasce colidindo (block out — tratado na E11); nesse
 * caso `has_active` fica false. */
bool game_spawn_piece(Game *g);

#endif /* JARBRIS_GAME_H */
