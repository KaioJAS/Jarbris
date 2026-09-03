#include "jarbris/srs.h"

/* Stub da E01. Tabelas JB_KICKS_JLSTZ / JB_KICKS_I e o algoritmo de 5 testes
 * entram na E06. Por enquanto a rotação sempre "falha" e não muta a peça. */
bool srs_try_rotate(const Board *b, ActivePiece *p, RotationDir dir) {
    (void)b;
    (void)p;
    (void)dir;
    return false;
}
