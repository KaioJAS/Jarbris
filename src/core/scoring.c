#include "jarbris/scoring.h"

#include <math.h>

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

int scoring_line_clear(ClearType type, int level) {
    (void)type;
    (void)level;
    return 0; /* tabela 100/300/500/800 entra na E08 */
}
