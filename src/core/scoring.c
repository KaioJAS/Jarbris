#include "jarbris/scoring.h"

/* Stub da E01. A curva de gravidade real (com clamp em 20) entra na E05; a
 * tabela de pontuação 100/300/500/800 e a progressão de nível, na E08. */

double gravity_delay_seconds(int level) {
    (void)level;
    return 1.0; /* placeholder: ~1 s/linha, como o nível 1 */
}

int scoring_line_clear(ClearType type, int level) {
    (void)type;
    (void)level;
    return 0;
}
