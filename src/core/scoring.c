#include "jarbris/scoring.h"

#include <math.h>

#include "jarbris/config.h"

/* Curva de velocidade do Tetris Worlds (docs/00 §9). Tempo, em segundos, para a
 * peça descer uma linha.
 *
 * O clamp em 20 NÃO é opcional: a base 0.8 - (nível-1)*0.007 zera perto do
 * nível 115 e fica negativa depois, e pow(base_negativa, expoente) devolve
 * valor negativo — o while da gravidade viraria loop. Do nível 20 em diante o
 * delay já é sub-frame; a decisão do Jarbris é manter 20G fixo. */
double gravity_delay_seconds(int level) {
    if (level < 1)
        level = 1;
    if (level > 20)
        level = 20;
    return pow(0.8 - ((level - 1) * 0.007), level - 1);
}

static bool g_classic = false;

void scoring_set_classic(bool classic) {
    g_classic = classic;
}

int scoring_line_clear(ClearType type, int level) {
    if (type < CLEAR_NONE || type > CLEAR_QUAD)
        return 0;

    if (g_classic) {
        static const int CLASSIC_BASE[] = {0, 40, 100, 300, 1200};
        return CLASSIC_BASE[type] * (level + 1);
    }

    static const int MODERN_BASE[] = {0, JB_SCORE_SINGLE, JB_SCORE_DOUBLE, JB_SCORE_TRIPLE,
                                      JB_SCORE_QUAD};
    return MODERN_BASE[type] * level;
}

int scoring_level_for_lines(int lines_total) {
    if (lines_total < 0)
        lines_total = 0;
    return 1 + (lines_total / JB_LINES_PER_LEVEL);
}

int scoring_drop(int cells, bool hard) {
    if (cells < 0)
        cells = 0;
    return cells * (hard ? JB_SCORE_HARD_DROP : JB_SCORE_SOFT_DROP);
}
