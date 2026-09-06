#ifndef JARBRIS_TYPES_H
#define JARBRIS_TYPES_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    PIECE_NONE = -1,
    PIECE_I = 0,
    PIECE_O,
    PIECE_T,
    PIECE_S,
    PIECE_Z,
    PIECE_J,
    PIECE_L,
    PIECE_COUNT = 7
} PieceType;

/* Estados de rotação SRS. Ordem importa: (rot + 1) % 4 = horário. */
typedef enum {
    ROT_0 = 0, /* spawn        */
    ROT_R = 1, /* horário      */
    ROT_2 = 2, /* 180 graus    */
    ROT_L = 3  /* anti-horário */
} Rotation;

typedef enum { ROTATE_CW = 1, ROTATE_CCW = -1 } RotationDir;

typedef struct {
    PieceType type;
    Rotation rot;
    int col; /* coluna da bounding box, x cresce para a direita */
    int row; /* linha  da bounding box, y cresce para BAIXO     */
} ActivePiece;

typedef enum {
    CLEAR_NONE = 0,
    CLEAR_SINGLE = 1,
    CLEAR_DOUBLE = 2,
    CLEAR_TRIPLE = 3,
    CLEAR_QUAD = 4
} ClearType;

typedef enum {
    STATE_BOOT, /* splash com o nome Jarbris ao abrir (E12 T12.8) */
    STATE_MENU,
    STATE_COUNTDOWN,
    STATE_PLAYING,
    STATE_LINE_CLEAR, /* pausa breve para a animação */
    STATE_PAUSED,
    STATE_GAME_OVER
} GameState;

/* Motivo do game over (E11 T11.3, docs/00 §11). */
typedef enum {
    TOPOUT_NONE,
    TOPOUT_BLOCK_OUT, /* peça nasce sobrepondo bloco existente */
    TOPOUT_LOCK_OUT   /* peça trava inteiramente acima da área visível */
} TopOutReason;

/* T-spin (E12 T12.6, opcional — método dos 3 cantos, docs/00 §7/§12). */
typedef enum {
    TSPIN_NONE,
    TSPIN_MINI, /* 3 cantos ocupados, mas <2 do lado da ponta */
    TSPIN_FULL  /* 3-4 cantos, 2 do lado da ponta — ou kick TST (teste 5) */
} TSpinType;

#endif /* JARBRIS_TYPES_H */
