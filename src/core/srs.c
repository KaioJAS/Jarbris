#include "jarbris/srs.h"

#include "jarbris/board.h"

/* E04: rotação básica, sem wall kicks. Se a rotação simples colide, falha e
 * deixa a peça intocada. A E06 embrulha esta função com os 5 testes de kick
 * (o teste 0 é sempre (0,0), que é exatamente o que fazemos aqui). */
bool srs_try_rotate(const Board *b, ActivePiece *p, RotationDir dir) {
    Rotation to = (Rotation)(((int)p->rot + (dir == ROTATE_CW ? 1 : 3)) % 4);

    ActivePiece cand = *p;
    cand.rot = to;
    if (board_collides(b, &cand))
        return false;

    *p = cand;
    return true;
}
