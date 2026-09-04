#ifndef JARBRIS_SCORING_H
#define JARBRIS_SCORING_H

#include <stdbool.h>

#include "jarbris/types.h"

/* Pontos, nível e curva de gravidade. Não muta o board. */

/* Tempo, em segundos, para a peça descer uma linha no nível dado.
 * Clampa o nível em 20 internamente (docs/00 §9) — nunca retorna <= 0. */
double gravity_delay_seconds(int level);

/* Pontos de um line clear. O CHAMADOR é responsável por passar o nível
 * ANTERIOR ao clear (docs/00 §7) — esta função não sabe de níveis, só
 * multiplica. Calcular o score antes de atualizar g->level, sempre. */
int scoring_line_clear(ClearType type, int level);

/* Nível para um total de linhas limpas, meta fixa de JB_LINES_PER_LEVEL por
 * nível (docs/00 §8). Sem cap — o nível cresce indefinidamente; é
 * gravity_delay_seconds quem estabiliza a velocidade em 20G. */
int scoring_level_for_lines(int lines_total);

/* Pontos de soft/hard drop: `cells` × JB_SCORE_SOFT_DROP ou JB_SCORE_HARD_DROP.
 * Não depende de nível (docs/00 §7). O hard drop em si (tecla, teletransporte)
 * é da E09; esta função só existe para a fórmula ficar testável desde já. */
int scoring_drop(int cells, bool hard);

/* Alterna a tabela de pontuação para a clássica do Game Boy/NES:
 * 40/100/300/1200 × (nível+1) (docs/00 §7, E08 T08.6, flag --classic).
 * Processo-global por design: há uma única partida por processo. */
void scoring_set_classic(bool classic);

#endif /* JARBRIS_SCORING_H */
