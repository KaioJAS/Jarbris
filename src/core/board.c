#include "jarbris/board.h"

#include "jarbris/piece.h"

void board_clear(Board *b) {
    for (int row = 0; row < JB_TOTAL_ROWS; ++row)
        for (int col = 0; col < JB_COLS; ++col)
            b->cells[row][col] = PIECE_NONE;
}

bool board_in_bounds(int row, int col) {
    return row >= 0 && row < JB_TOTAL_ROWS && col >= 0 && col < JB_COLS;
}

bool board_cell_free(const Board *b, int row, int col) {
    if (col < 0 || col >= JB_COLS) /* paredes */
        return false;
    if (row >= JB_TOTAL_ROWS) /* chão */
        return false;
    if (row < 0) /* acima do buffer: peças nascem aqui */
        return true;
    return b->cells[row][col] == PIECE_NONE;
}

PieceType board_get(const Board *b, int row, int col) {
    if (!board_in_bounds(row, col))
        return PIECE_NONE;
    return b->cells[row][col];
}

void board_set(Board *b, int row, int col, PieceType t) {
    if (board_in_bounds(row, col))
        b->cells[row][col] = t;
}

bool board_collides(const Board *b, const ActivePiece *p) {
    int r[4], c[4];
    int n = piece_cells(p->type, p->rot, r, c);
    for (int i = 0; i < n; ++i) {
        if (!board_cell_free(b, p->row + r[i], p->col + c[i]))
            return true;
    }
    return false;
}

void board_lock_piece(Board *b, const ActivePiece *p) {
    int r[4], c[4];
    int n = piece_cells(p->type, p->rot, r, c);
    for (int i = 0; i < n; ++i)
        board_set(b, p->row + r[i], p->col + c[i], p->type);
}

int board_find_full_lines(const Board *b, int out_rows[4]) {
    int count = 0;
    for (int row = 0; row < JB_TOTAL_ROWS && count < 4; ++row) {
        bool full = true;
        for (int col = 0; col < JB_COLS; ++col) {
            if (b->cells[row][col] == PIECE_NONE) {
                full = false;
                break;
            }
        }
        if (full)
            out_rows[count++] = row;
    }
    return count;
}

void board_clear_lines(Board *b, const int rows[], int count) {
    if (count <= 0)
        return;

    bool removed[JB_TOTAL_ROWS] = {false};
    for (int i = 0; i < count; ++i)
        removed[rows[i]] = true;

    /* Dois ponteiros, de baixo para cima: `read` varre todas as linhas;
     * `write` só anda quando uma linha é mantida. Linhas removidas ficam para
     * trás, então tudo que sobrevive "cai" o número certo de posições — sem
     * precisar recalcular índice nenhum depois de remover mais de uma linha. */
    int write = JB_TOTAL_ROWS - 1;
    for (int read = JB_TOTAL_ROWS - 1; read >= 0; --read) {
        if (removed[read])
            continue;
        if (write != read) {
            for (int col = 0; col < JB_COLS; ++col)
                b->cells[write][col] = b->cells[read][col];
        }
        --write;
    }
    for (int row = write; row >= 0; --row)
        for (int col = 0; col < JB_COLS; ++col)
            b->cells[row][col] = PIECE_NONE;
}

static uint32_t xorshift32(uint32_t *s) {
    uint32_t x = *s ? *s : 0x9E3779B9u;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *s = x;
    return x;
}

void board_debug_fill(Board *b, PieceType t, uint32_t *rng) {
    int row = JB_BUFFER_ROWS + (int)(xorshift32(rng) % JB_VISIBLE_ROWS);
    int col = (int)(xorshift32(rng) % JB_COLS);
    b->cells[row][col] = t;
}

ActivePiece board_ghost_position(const Board *b, const ActivePiece *p) {
    ActivePiece ghost = *p;
    for (int i = 0; i < JB_TOTAL_ROWS; ++i) {
        ActivePiece cand = ghost;
        cand.row += 1;
        if (board_collides(b, &cand))
            break;
        ghost = cand;
    }
    return ghost;
}
