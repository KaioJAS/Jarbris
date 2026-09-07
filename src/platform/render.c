#include "jarbris/render.h"

#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "jarbris/config.h"
#include "jarbris/particles.h"
#include "jarbris/piece.h"
#include "jarbris/shake.h"
#include "jarbris/storage.h"
#include "jarbris/tween.h"

/* -------------------------------------------------------------------------- */
/* Fonte de debug 5x7, embutida — original, sem dependência de SDL2_ttf (que   */
/* entra só na E08 para o HUD de verdade). Cobre ASCII 0x20..0x5A; minúsculas  */
/* são dobradas para maiúsculas. 7 bytes por glifo, bit 4 = coluna da esquerda.*/
/* -------------------------------------------------------------------------- */

#define GLYPH_FIRST 0x20
#define GLYPH_LAST 0x5A
#define GLYPH_ROWS 7
#define GLYPH_COLS 5

static const uint8_t FONT_5X7[GLYPH_LAST - GLYPH_FIRST + 1][GLYPH_ROWS] = {
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}, /* 0x20 (espaço) */
    {0x04, 0x04, 0x04, 0x04, 0x00, 0x00, 0x04}, /* !  */
    {0x0A, 0x0A, 0x0A, 0x00, 0x00, 0x00, 0x00}, /* "  */
    {0x0A, 0x0A, 0x1F, 0x0A, 0x1F, 0x0A, 0x0A}, /* #  */
    {0x04, 0x0F, 0x14, 0x0E, 0x05, 0x1E, 0x04}, /* $  */
    {0x19, 0x1A, 0x04, 0x08, 0x13, 0x03, 0x00}, /* %  */
    {0x08, 0x14, 0x14, 0x08, 0x15, 0x12, 0x0D}, /* &  */
    {0x04, 0x04, 0x08, 0x00, 0x00, 0x00, 0x00}, /* '  */
    {0x02, 0x04, 0x08, 0x08, 0x08, 0x04, 0x02}, /* (  */
    {0x08, 0x04, 0x02, 0x02, 0x02, 0x04, 0x08}, /* )  */
    {0x00, 0x04, 0x15, 0x0E, 0x15, 0x04, 0x00}, /* *  */
    {0x00, 0x04, 0x04, 0x1F, 0x04, 0x04, 0x00}, /* +  */
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x06, 0x04}, /* ,  */
    {0x00, 0x00, 0x00, 0x1F, 0x00, 0x00, 0x00}, /* -  */
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x06, 0x06}, /* .  */
    {0x01, 0x02, 0x02, 0x04, 0x08, 0x08, 0x10}, /* /  */
    {0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E}, /* 0  */
    {0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E}, /* 1  */
    {0x0E, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1F}, /* 2  */
    {0x1F, 0x02, 0x04, 0x02, 0x01, 0x11, 0x0E}, /* 3  */
    {0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02}, /* 4  */
    {0x1F, 0x10, 0x1E, 0x01, 0x01, 0x11, 0x0E}, /* 5  */
    {0x06, 0x08, 0x10, 0x1E, 0x11, 0x11, 0x0E}, /* 6  */
    {0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08}, /* 7  */
    {0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E}, /* 8  */
    {0x0E, 0x11, 0x11, 0x0F, 0x01, 0x02, 0x0C}, /* 9  */
    {0x00, 0x06, 0x06, 0x00, 0x06, 0x06, 0x00}, /* :  */
    {0x00, 0x06, 0x06, 0x00, 0x06, 0x02, 0x04}, /* ;  */
    {0x02, 0x04, 0x08, 0x10, 0x08, 0x04, 0x02}, /* <  */
    {0x00, 0x00, 0x1F, 0x00, 0x1F, 0x00, 0x00}, /* =  */
    {0x08, 0x04, 0x02, 0x01, 0x02, 0x04, 0x08}, /* >  */
    {0x0E, 0x11, 0x01, 0x02, 0x04, 0x00, 0x04}, /* ?  */
    {0x0E, 0x11, 0x17, 0x15, 0x17, 0x10, 0x0E}, /* @  */
    {0x0E, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11}, /* A  */
    {0x1E, 0x11, 0x11, 0x1E, 0x11, 0x11, 0x1E}, /* B  */
    {0x0E, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0E}, /* C  */
    {0x1C, 0x12, 0x11, 0x11, 0x11, 0x12, 0x1C}, /* D  */
    {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F}, /* E  */
    {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x10}, /* F  */
    {0x0E, 0x11, 0x10, 0x17, 0x11, 0x11, 0x0F}, /* G  */
    {0x11, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11}, /* H  */
    {0x0E, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0E}, /* I  */
    {0x07, 0x02, 0x02, 0x02, 0x02, 0x12, 0x0C}, /* J  */
    {0x11, 0x12, 0x14, 0x18, 0x14, 0x12, 0x11}, /* K  */
    {0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1F}, /* L  */
    {0x11, 0x1B, 0x15, 0x15, 0x11, 0x11, 0x11}, /* M  */
    {0x11, 0x19, 0x19, 0x15, 0x13, 0x13, 0x11}, /* N  */
    {0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E}, /* O  */
    {0x1E, 0x11, 0x11, 0x1E, 0x10, 0x10, 0x10}, /* P  */
    {0x0E, 0x11, 0x11, 0x11, 0x15, 0x12, 0x0D}, /* Q  */
    {0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11}, /* R  */
    {0x0F, 0x10, 0x10, 0x0E, 0x01, 0x01, 0x1E}, /* S  */
    {0x1F, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04}, /* T  */
    {0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E}, /* U  */
    {0x11, 0x11, 0x11, 0x11, 0x11, 0x0A, 0x04}, /* V  */
    {0x11, 0x11, 0x11, 0x15, 0x15, 0x1B, 0x11}, /* W  */
    {0x11, 0x11, 0x0A, 0x04, 0x0A, 0x11, 0x11}, /* X  */
    {0x11, 0x11, 0x0A, 0x04, 0x04, 0x04, 0x04}, /* Y  */
    {0x1F, 0x01, 0x02, 0x04, 0x08, 0x10, 0x1F}, /* Z  */
};

static void draw_glyph(SDL_Renderer *ren, char c, int x, int y, int scale) {
    if (c >= 'a' && c <= 'z')
        c = (char)(c - 32);
    if (c < GLYPH_FIRST || c > GLYPH_LAST)
        c = ' ';
    const uint8_t *rows = FONT_5X7[(int)c - GLYPH_FIRST];
    for (int ry = 0; ry < GLYPH_ROWS; ++ry) {
        uint8_t bits = rows[ry];
        for (int rx = 0; rx < GLYPH_COLS; ++rx) {
            if (bits & (0x10 >> rx)) {
                SDL_Rect px = {x + rx * scale, y + ry * scale, scale, scale};
                SDL_RenderFillRect(ren, &px);
            }
        }
    }
}

static void draw_text(SDL_Renderer *ren, const char *s, int x, int y, int scale) {
    int cx = x;
    for (; *s; ++s) {
        if (*s == '\n') {
            cx = x;
            y += (GLYPH_ROWS + 1) * scale;
            continue;
        }
        draw_glyph(ren, *s, cx, y, scale);
        cx += (GLYPH_COLS + 1) * scale;
    }
}

/* -------------------------------------------------------------------------- */

#define JB_FONT_REGULAR_PATH "assets/fonts/DejaVuSans.ttf"
#define JB_FONT_BOLD_PATH "assets/fonts/DejaVuSans-Bold.ttf"
#define JB_FONT_LABEL_PT 15
#define JB_FONT_SCORE_PT 26
#define JB_FONT_TITLE_PT 24

/* `rel_path` é sempre "assets/...". Tenta, em ordem:
 *   1. relativo ao diretório de trabalho — `make run` / `./build/jarbris` a
 *      partir da raiz do repo (o caso mais comum em dev);
 *   2. exe_dir/../assets/... — rodando de dentro de build/ (`cd build &&
 *      ./jarbris`) ou lançado por um caminho absoluto por fora do repo;
 *   3. exe_dir/assets/... — layout do pacote final da E13 (T13.7), executável
 *      e assets/ lado a lado.
 * Sem isso, abrir o binário de qualquer lugar que não seja a raiz do repo
 * deixa o HUD sem texto nenhum (só os retângulos, que não dependem de fonte). */
static TTF_Font *open_font_robust(const char *rel_path, int pt) {
    TTF_Font *f = TTF_OpenFont(rel_path, pt);
    if (f)
        return f;

    char *base = SDL_GetBasePath();
    if (base) {
        char path[1024];
        snprintf(path, sizeof(path), "%s../%s", base, rel_path);
        f = TTF_OpenFont(path, pt);
        if (!f) {
            snprintf(path, sizeof(path), "%s%s", base, rel_path);
            f = TTF_OpenFont(path, pt);
        }
        SDL_free(base);
        if (f)
            return f;
    }

    /* 4ª tentativa, E13 T13.3/T13.7: instalação via pacote (.deb) — binário
     * em /usr/bin/jarbris, assets em /usr/share/jarbris/assets/... — que
     * nenhuma das 3 tentativas acima cobre (nem CWD, nem relativo ao
     * executável, já que /usr/bin e /usr/share são pastas irmãs, não uma
     * dentro da outra). Caminho fixo de propósito: só existe de verdade
     * numa instalação de pacote, nunca em dev nem no pacote portátil
     * (que resolve pela tentativa 2, exe/../assets). */
    char sys_path[1024];
    snprintf(sys_path, sizeof(sys_path), "/usr/share/jarbris/%s", rel_path);
    return TTF_OpenFont(sys_path, pt);
}

struct Renderer {
    SDL_Window *win;
    SDL_Renderer *sdl;
    bool show_debug;

    /* Cálculo de FPS real por amostragem de meio segundo. */
    Uint64 fps_t0;
    Uint64 perf_freq;
    int fps_count;
    double fps;

    /* HUD (E08): fontes de verdade via SDL2_ttf. O overlay de debug continua
     * na fonte 5x7 embutida — não depende de asset nenhum. */
    TTF_Font *font_label; /* DejaVu Sans regular — level/lines/labels    */
    TTF_Font *font_score; /* DejaVu Sans Bold    — score em destaque     */
    TTF_Font *font_title; /* DejaVu Sans Bold    — título "JARBRIS"      */

    /* Contagem animada do score (T08.5): "shown_score" persegue g->score
     * com uma rampa de ~0.25s em vez de pular direto. */
    double shown_score;
    Uint64 score_anim_t0;

    /* E12 T12.1-T12.5: animação. `anim_t0` mede o dt REAL entre chamadas de
     * render_frame (não o `alpha` do passo fixo, que é fração de UM tick de
     * 60Hz) — as Tweens/Shake/partículas daqui são tempo de parede, não
     * tempo de simulação. */
    Uint64 anim_t0;
    Tween lock_flash;      /* T12.2: trava — flash (80ms)                */
    Tween hard_drop_trail; /* T12.2: hard drop — rastro (120ms)          */
    Tween level_up_pulse;  /* T12.2: level up — pulso na borda (600ms)   */
    Tween hold_flash;      /* T12.2: hold usado — slot pisca (150ms)     */
    Tween spawn_fade;      /* T12.2: peça nasce — fade-in (60ms)         */
    Tween game_over_fade;  /* T12.2: game over — pilha vira cinza (800ms) */
    Shake shake;
    ParticleSystem particles;
    bool shake_enabled; /* T12.3/A12.3: sempre desativável — settings */

    /* T12.5: números flutuantes (score, "LEVEL UP"). Pool pequeno de
     * propósito — no máximo 1-2 ativos ao mesmo tempo em jogo normal. */
    struct {
        char text[24]; /* cabe "T-SPIN MINI +100" (E12 T12.6) */
        double x, y;
        SDL_Color color;
        Tween tween;
    } floaters[4];
    int next_floater;

    /* Retrato da peça que travou por último (T12.2 lock flash/hard drop
     * trail) — capturado de `g->fx.locked_piece` só no frame em que
     * `g->fx.piece_locked` é true (main.c zera `g->fx` logo depois de cada
     * render_frame, então nos frames seguintes da animação de 80/120ms
     * `g->fx.locked_piece` já não existe mais; a cópia aqui é o que
     * sobrevive por toda a duração da Tween). */
    ActivePiece fx_piece_snapshot;
};

Renderer *render_init(bool vsync) {
    Renderer *r = SDL_calloc(1, sizeof(*r));
    if (!r) {
        SDL_Log("render_init: SDL_calloc falhou");
        return NULL;
    }

    r->win = SDL_CreateWindow("Jarbris", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                              JB_WINDOW_W, JB_WINDOW_H, SDL_WINDOW_SHOWN);
    if (!r->win) {
        SDL_Log("SDL_CreateWindow: %s", SDL_GetError());
        SDL_free(r);
        return NULL;
    }

    Uint32 flags = SDL_RENDERER_ACCELERATED;
    if (vsync)
        flags |= SDL_RENDERER_PRESENTVSYNC;
    r->sdl = SDL_CreateRenderer(r->win, -1, flags);
    if (!r->sdl) /* sem GPU (headless, CI): cai para software */
        r->sdl = SDL_CreateRenderer(r->win, -1, SDL_RENDERER_SOFTWARE);
    if (!r->sdl) {
        SDL_Log("SDL_CreateRenderer: %s", SDL_GetError());
        SDL_DestroyWindow(r->win);
        SDL_free(r);
        return NULL;
    }

    SDL_SetRenderDrawBlendMode(r->sdl, SDL_BLENDMODE_BLEND);

    if (TTF_Init() != 0) {
        SDL_Log("TTF_Init: %s", TTF_GetError());
    } else {
        r->font_label = open_font_robust(JB_FONT_REGULAR_PATH, JB_FONT_LABEL_PT);
        r->font_score = open_font_robust(JB_FONT_BOLD_PATH, JB_FONT_SCORE_PT);
        r->font_title = open_font_robust(JB_FONT_BOLD_PATH, JB_FONT_TITLE_PT);
        if (!r->font_label || !r->font_score || !r->font_title)
            SDL_Log("TTF_OpenFont: não achei %s nem %s perto do executável — HUD sem texto",
                    JB_FONT_REGULAR_PATH, JB_FONT_BOLD_PATH);
    }

    r->show_debug = false;
    r->perf_freq = SDL_GetPerformanceFrequency();
    r->fps_t0 = SDL_GetPerformanceCounter();
    r->fps_count = 0;
    r->fps = 0.0;
    r->shown_score = 0.0;
    r->score_anim_t0 = r->fps_t0;

    r->anim_t0 = r->fps_t0;
    shake_init(&r->shake);
    r->shake_enabled = true; /* T12.3/A12.3 — settings ainda não tem UI pra isso (ver HANDOFF) */
    particles_init(&r->particles);
    return r;
}

void render_set_debug(Renderer *r, bool on) {
    r->show_debug = on;
}

/* Paleta das 7 peças. Baseada na paleta qualitativa de Okabe & Ito (2008),
 * desenhada para ser distinguível sob deuteranopia/protanopia. Cores próprias
 * do Jarbris — não são os hex da Guideline. */
SDL_Color render_piece_color(PieceType t) {
    switch (t) {
    case PIECE_I:
        return (SDL_Color){0x56, 0xB4, 0xE9, 0xFF}; /* azul-céu    */
    case PIECE_O:
        return (SDL_Color){0xF0, 0xE4, 0x42, 0xFF}; /* amarelo     */
    case PIECE_T:
        return (SDL_Color){0xCC, 0x79, 0xA7, 0xFF}; /* rosa-roxo   */
    case PIECE_S:
        return (SDL_Color){0x00, 0x9E, 0x73, 0xFF}; /* verde-azul  */
    case PIECE_Z:
        return (SDL_Color){0xD5, 0x5E, 0x00, 0xFF}; /* vermelhão   */
    case PIECE_J:
        return (SDL_Color){0x00, 0x72, 0xB2, 0xFF}; /* azul        */
    case PIECE_L:
        return (SDL_Color){0xE6, 0x9F, 0x00, 0xFF}; /* laranja     */
    case PIECE_NONE:
    case PIECE_COUNT:
        break;
    }
    return (SDL_Color){0, 0, 0, 0};
}

bool render_dump_bmp(Renderer *r, const char *path) {
    int w = 0, h = 0;
    SDL_GetRendererOutputSize(r->sdl, &w, &h);
    SDL_Surface *surf = SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_ARGB8888);
    if (!surf) {
        SDL_Log("render_dump_bmp: %s", SDL_GetError());
        return false;
    }
    bool ok = SDL_RenderReadPixels(r->sdl, NULL, SDL_PIXELFORMAT_ARGB8888, surf->pixels,
                                   surf->pitch) == 0 &&
              SDL_SaveBMP(surf, path) == 0;
    if (!ok)
        SDL_Log("render_dump_bmp: %s", SDL_GetError());
    SDL_FreeSurface(surf);
    return ok;
}

static char rot_letter(Rotation r) {
    switch (r) {
    case ROT_0:
        return '0';
    case ROT_R:
        return 'R';
    case ROT_2:
        return '2';
    case ROT_L:
        return 'L';
    }
    return '?';
}

static const char *state_name(GameState s) {
    switch (s) {
    case STATE_BOOT:
        return "";
    case STATE_MENU:
        return "MENU";
    case STATE_COUNTDOWN:
        return "COUNTDOWN";
    case STATE_PLAYING:
        return "PLAYING";
    case STATE_LINE_CLEAR:
        return "LINE CLEAR";
    case STATE_PAUSED:
        return "PAUSED";
    case STATE_GAME_OVER:
        return "GAME OVER";
    }
    return "?";
}

static void draw_debug_overlay(Renderer *r, const Game *g, double alpha) {
    r->fps_count++;
    Uint64 now = SDL_GetPerformanceCounter();
    double span = (double)(now - r->fps_t0) / (double)r->perf_freq;
    if (span >= 0.5) {
        r->fps = r->fps_count / span;
        r->fps_count = 0;
        r->fps_t0 = now;
    }

    char kick_buf[16]; /* cabe qualquer int (pior caso "-2147483648"), silencia
                        * -Wformat-truncation em build Release (-O3) mesmo
                        * sabendo que last_kick_index só vai de -1 a 4 */
    if (g->last_kick_index < 0)
        snprintf(kick_buf, sizeof(kick_buf), "FAIL");
    else
        snprintf(kick_buf, sizeof(kick_buf), "%d", g->last_kick_index);

    char buf[384];
    snprintf(buf, sizeof(buf),
             "FPS   %.0f\n"
             "TICK  %llu\n"
             "ALPHA %.2f\n"
             "STATE %s\n"
             "LEVEL %d\n"
             "GACC  %.4f\n"
             "GRND  %d\n"
             "LOCKT %.2f\n"
             "RESET %d\n"
             "ROT   %c\n"
             "LASTR %c-%c\n"
             "KICK  %s",
             r->fps, (unsigned long long)g->tick, alpha, state_name(g->state), g->level,
             g->gravity_accum, g->lock.grounded ? 1 : 0, g->lock.lock_timer, g->lock.lock_resets,
             rot_letter(g->has_active ? g->active.rot : ROT_0), rot_letter(g->last_rot_from),
             rot_letter(g->last_rot_to), kick_buf);

    const int scale = 2;
    const int pad = 6;
    SDL_Rect bg = {6, 6, 68 * scale, (GLYPH_ROWS + 1) * scale * 12 + pad};
    SDL_SetRenderDrawColor(r->sdl, 0, 0, 0, 180);
    SDL_RenderFillRect(r->sdl, &bg);

    SDL_SetRenderDrawColor(r->sdl, 120, 230, 140, 255);
    draw_text(r->sdl, buf, 6 + pad, 6 + pad, scale);
}

/* Desenha um bloco travado de lado `size`: preenchimento + borda 1px mais
 * clara, com 1px de margem dentro da célula. Parametrizado em `size` pra
 * servir tanto o campo (JB_CELL_PX) quanto as minis do preview (E09 T09.4,
 * JB_PREVIEW_CELL_PX). */
/* `c.a` é respeitado (não fixo em 255) — E12 T12.2 reaproveita isso pro
 * fade-in do spawn (60ms) sem precisar de uma variante nova; todo chamador
 * de antes da E12 já passava `a=255` via render_piece_color, então o
 * comportamento deles não muda. */
static void draw_block_sized(SDL_Renderer *ren, int px, int py, int size, SDL_Color c) {
    SDL_Rect fill = {px + 1, py + 1, size - 2, size - 2};
    SDL_SetRenderDrawColor(ren, c.r, c.g, c.b, c.a);
    SDL_RenderFillRect(ren, &fill);

    SDL_SetRenderDrawColor(ren, (Uint8)(c.r + (255 - c.r) / 3), (Uint8)(c.g + (255 - c.g) / 3),
                           (Uint8)(c.b + (255 - c.b) / 3), c.a);
    SDL_RenderDrawRect(ren, &fill);
}

static void draw_block(SDL_Renderer *ren, int px, int py, SDL_Color c) {
    draw_block_sized(ren, px, py, JB_CELL_PX, c);
}

/* T09.1: contorno na cor cheia da peça, preenchimento a ~20% de alfa —
 * visual deliberadamente diferente de draw_block (que usa borda clareada,
 * alfa cheio). SDL_BLENDMODE_BLEND já está ligado globalmente em
 * render_init. */
static void draw_ghost_block(SDL_Renderer *ren, int px, int py, SDL_Color c) {
    SDL_Rect fill = {px + 1, py + 1, JB_CELL_PX - 2, JB_CELL_PX - 2};
    SDL_SetRenderDrawColor(ren, c.r, c.g, c.b, JB_GHOST_ALPHA);
    SDL_RenderFillRect(ren, &fill);
    SDL_SetRenderDrawColor(ren, c.r, c.g, c.b, 255);
    SDL_RenderDrawRect(ren, &fill);
}

/* A09.3: se o ghost coincide com a posição da peça ativa (já está encostada),
 * não desenha nada — sem isso o contorno pisca por cima da peça real. */
static void draw_ghost_piece(Renderer *r, const Board *b, const ActivePiece *active) {
    ActivePiece ghost = board_ghost_position(b, active);
    if (ghost.row == active->row)
        return;

    int rows[4], cols[4];
    int n = piece_cells(ghost.type, ghost.rot, rows, cols);
    SDL_Color c = render_piece_color(ghost.type);
    for (int i = 0; i < n; ++i) {
        int br = ghost.row + rows[i];
        int bc = ghost.col + cols[i];
        if (br < JB_BUFFER_ROWS || br >= JB_TOTAL_ROWS || bc < 0 || bc >= JB_COLS)
            continue;
        draw_ghost_block(r->sdl, bc * JB_CELL_PX, (br - JB_BUFFER_ROWS) * JB_CELL_PX, c);
    }
}

/* Campo 10x20 (docs/00 §3). Só as linhas visíveis; o buffer fica oculto.
 * `gray_progress` (0..1, E12 T12.2 game over) esmaece pra cinza as linhas
 * de baixo pra cima — 0 fora do game over, `tween_value` do
 * `game_over_fade` durante ele. */
static void draw_field(Renderer *r, const Board *b, double gray_progress) {
    const int fw = JB_COLS * JB_CELL_PX;
    const int fh = JB_VISIBLE_ROWS * JB_CELL_PX;

    SDL_Rect area = {0, 0, fw, fh};
    SDL_SetRenderDrawColor(r->sdl, JB_FIELD_BG_R, JB_FIELD_BG_G, JB_FIELD_BG_B, 255);
    SDL_RenderFillRect(r->sdl, &area);

    /* Grade sutil. */
    SDL_SetRenderDrawColor(r->sdl, JB_GRID_R, JB_GRID_G, JB_GRID_B, JB_GRID_A);
    for (int c = 1; c < JB_COLS; ++c)
        SDL_RenderDrawLine(r->sdl, c * JB_CELL_PX, 0, c * JB_CELL_PX, fh);
    for (int row = 1; row < JB_VISIBLE_ROWS; ++row)
        SDL_RenderDrawLine(r->sdl, 0, row * JB_CELL_PX, fw, row * JB_CELL_PX);

    int grayed_rows = (int)(gray_progress * JB_VISIBLE_ROWS + 0.5);

    /* Blocos travados — apenas a área visível (linhas >= JB_BUFFER_ROWS). */
    for (int row = JB_BUFFER_ROWS; row < JB_TOTAL_ROWS; ++row) {
        int visible_row = row - JB_BUFFER_ROWS;
        for (int col = 0; col < JB_COLS; ++col) {
            PieceType t = b->cells[row][col];
            if (t == PIECE_NONE)
                continue;
            SDL_Color c = render_piece_color(t);
            if (visible_row >= JB_VISIBLE_ROWS - grayed_rows) {
                Uint8 gray = (Uint8)(0.3 * c.r + 0.59 * c.g + 0.11 * c.b);
                gray = (Uint8)(gray * 0.55); /* esmaecido, não só dessaturado */
                c.r = c.g = c.b = gray;
            }
            draw_block(r->sdl, col * JB_CELL_PX, visible_row * JB_CELL_PX, c);
        }
    }
}

/* Peça ativa em queda. Só os minos dentro da área visível são desenhados.
 * `alpha` (255 = opaco) é pro fade-in do spawn (E12 T12.2, 60ms) — todo
 * outro chamador antes da E12 usava alpha implícito 255. */
static void draw_active_piece(Renderer *r, const ActivePiece *p, Uint8 alpha) {
    int rows[4], cols[4];
    int n = piece_cells(p->type, p->rot, rows, cols);
    SDL_Color c = render_piece_color(p->type);
    c.a = alpha;
    for (int i = 0; i < n; ++i) {
        int br = p->row + rows[i];
        int bc = p->col + cols[i];
        if (br < JB_BUFFER_ROWS || br >= JB_TOTAL_ROWS || bc < 0 || bc >= JB_COLS)
            continue;
        draw_block_sized(r->sdl, bc * JB_CELL_PX, (br - JB_BUFFER_ROWS) * JB_CELL_PX, JB_CELL_PX,
                         c);
    }
}

/* E07 T07.4: linhas cheias piscam em branco e encolhem horizontalmente a
 * partir do centro. Quad recebe brilho maior (a duração maior já vem de
 * g->clear.duration, calculada em game.c). */
static void draw_line_clear_anim(Renderer *r, const Game *g, double alpha) {
    double t = (g->clear.timer + alpha * JB_FIXED_DT) / g->clear.duration;
    if (t < 0.0)
        t = 0.0;
    if (t > 1.0)
        t = 1.0;
    double eased = 1.0 - (1.0 - t) * (1.0 - t); /* ease-out quad */

    bool is_quad = g->clear.count == 4;
    Uint8 flash_alpha = (Uint8)((is_quad ? 255.0 : 210.0) * (1.0 - eased));

    const int full_w = JB_COLS * JB_CELL_PX;
    int w = (int)(full_w * (1.0 - eased));
    int x0 = (full_w - w) / 2;

    SDL_SetRenderDrawColor(r->sdl, 255, 255, 255, flash_alpha);
    for (int i = 0; i < g->clear.count; ++i) {
        int row = g->clear.rows[i];
        if (row <
            JB_BUFFER_ROWS) /* linha cheia no buffer: não deveria acontecer, mas não desenha */
            continue;
        SDL_Rect bar = {x0, (row - JB_BUFFER_ROWS) * JB_CELL_PX, w, JB_CELL_PX};
        SDL_RenderFillRect(r->sdl, &bar);
    }
}

/* Desenha `text` em `font` na cor `color`; retorna a altura em pixels (0 se a
 * fonte não carregou — HUD nunca deve crashar por causa de asset ausente). */
static int ttf_draw(Renderer *r, TTF_Font *font, const char *text, int x, int y, SDL_Color color) {
    if (!font || !text || !*text)
        return 0;
    SDL_Surface *surf = TTF_RenderUTF8_Blended(font, text, color);
    if (!surf)
        return 0;
    SDL_Texture *tex = SDL_CreateTextureFromSurface(r->sdl, surf);
    int h = surf->h;
    SDL_Rect dst = {x, y, surf->w, surf->h};
    SDL_FreeSurface(surf);
    if (tex) {
        SDL_RenderCopy(r->sdl, tex, NULL, &dst);
        SDL_DestroyTexture(tex);
    }
    return h;
}

/* "1234567" -> "1.234.567" (separador de milhar pt-BR). */
static void format_thousands(long value, char *out, size_t out_size) {
    char digits[32];
    snprintf(digits, sizeof(digits), "%ld", value < 0 ? -value : value);
    size_t n = strlen(digits);

    size_t oi = 0;
    if (value < 0 && oi + 1 < out_size)
        out[oi++] = '-';
    for (size_t i = 0; i < n && oi + 1 < out_size; ++i) {
        out[oi++] = digits[i];
        size_t remaining = n - i - 1;
        if (remaining > 0 && remaining % 3 == 0 && oi + 1 < out_size)
            out[oi++] = '.';
    }
    out[oi] = '\0';
}

/* Largura em pixels que `text` ocupa em `font`, sem desenhar nada — usada só
 * pra centralizar. 0 se a fonte não carregou (mesma regra de ttf_draw). */
static int ttf_text_width(TTF_Font *font, const char *text) {
    if (!font || !text || !*text)
        return 0;
    int w = 0, h = 0;
    TTF_SizeUTF8(font, text, &w, &h);
    return w;
}

/* Desenha `text` centralizado em `cx`, sem nunca ultrapassar a borda esquerda
 * — uma linha longa demais para o campo (320px) encolhe pra esquerda em vez
 * de sair da janela. */
static int ttf_draw_centered(Renderer *r, TTF_Font *font, const char *text, int cx, int y,
                             SDL_Color color) {
    int x = cx - ttf_text_width(font, text) / 2;
    if (x < 4)
        x = 4;
    return ttf_draw(r, font, text, x, y, color);
}

/* E11 T11.7: menu principal navegável — 5 itens (docs/00 §11), item
 * selecionado com "> " na frente e cor cheia; os outros ficam esmaecidos.
 * Sem isso a tela inicial só mostrava "PRESS ENTER TO START" cru, sem
 * acesso a nível inicial, controles ou recordes (E09/pré-E11). */
static void draw_menu_main(Renderer *r, const Game *g) {
    const int fh = JB_VISIBLE_ROWS * JB_CELL_PX;
    const SDL_Color normal_c = {140, 148, 168, 255};
    const SDL_Color selected_c = {255, 255, 255, 255};
    const SDL_Color hint_c = {110, 118, 138, 255};
    const int x = 40;
    const int row_h = 34;

    static const char *const labels[MENU_ITEM_COUNT] = {
        "PLAY", "START LEVEL", "CONTROLS", "RECORDS", "QUIT",
    };

    int y = fh / 2 - (MENU_ITEM_COUNT * row_h) / 2 - 20;
    for (int i = 0; i < MENU_ITEM_COUNT; ++i) {
        bool sel = (i == g->menu_selection);
        char buf[48];
        if (i == MENU_ITEM_LEVEL)
            snprintf(buf, sizeof(buf), "%s%s   < %d >", sel ? "> " : "  ", labels[i],
                     g->start_level);
        else
            snprintf(buf, sizeof(buf), "%s%s", sel ? "> " : "  ", labels[i]);
        ttf_draw(r, r->font_label, buf, x, y + i * row_h, sel ? selected_c : normal_c);
    }

    ttf_draw(r, r->font_label, "ENTER SELECT   ARROWS ADJUST LEVEL", x, fh - 30, hint_c);
}

/* E11 T11.6: tela de Controles — navega com o mesmo Up/Down do menu
 * principal, Enter entra em modo "captura" (mostra PRESS A KEY... na linha
 * selecionada) até a próxima tecla física chegar via
 * `in->last_scancode_pressed` (game.c registra a intenção em
 * g->pending_remap; quem aplica de fato é main.c — ver PendingRemap). */
static void draw_menu_controls(Renderer *r, const Game *g) {
    const int fh = JB_VISIBLE_ROWS * JB_CELL_PX;
    const SDL_Color title_c = {150, 165, 200, 255};
    const SDL_Color normal_c = {140, 148, 168, 255};
    const SDL_Color selected_c = {255, 255, 255, 255};
    const SDL_Color waiting_c = {230, 200, 100, 255};
    const SDL_Color hint_c = {110, 118, 138, 255};
    const int x = 16;
    const int row_h = 24;

    static const char *const action_labels[ACT_COUNT] = {
        "MOVE LEFT",  "MOVE RIGHT", "SOFT DROP", "HARD DROP", "ROTATE CW",
        "ROTATE CCW", "ROTATE 180", "HOLD",      "PAUSE",     "RESTART",
    };

    int keymap[ACT_COUNT][JB_KEYMAP_SLOTS];
    input_get_keymap(keymap);

    int y = 16;
    y += ttf_draw(r, r->font_label, "CONTROLS", x, y, title_c) + 20;

    for (int a = 0; a < ACT_COUNT; ++a) {
        bool sel = (a == g->menu_controls_index);
        bool waiting = sel && g->remap_waiting_key;

        char keyname[64] = "";
        for (int k = 0; k < JB_KEYMAP_SLOTS; ++k) {
            if (keymap[a][k] == 0)
                continue;
            const char *name = SDL_GetScancodeName((SDL_Scancode)keymap[a][k]);
            if (!name || !*name)
                continue;
            if (*keyname)
                strncat(keyname, " / ", sizeof(keyname) - strlen(keyname) - 1);
            strncat(keyname, name, sizeof(keyname) - strlen(keyname) - 1);
        }
        if (!*keyname)
            snprintf(keyname, sizeof(keyname), "-");

        char line[96];
        if (waiting)
            snprintf(line, sizeof(line), "> %s: PRESS A KEY...", action_labels[a]);
        else
            snprintf(line, sizeof(line), "%s%s: %s", sel ? "> " : "  ", action_labels[a], keyname);

        SDL_Color c = waiting ? waiting_c : (sel ? selected_c : normal_c);
        ttf_draw(r, r->font_label, line, x, y + a * row_h, c);
    }

    ttf_draw(r, r->font_label, "ENTER REBIND   ESC BACK/CANCEL", x, fh - 30, hint_c);
}

/* E11 T11.7: tela de Recordes — top 10 de scores.dat via storage.c. Lida a
 * cada frame que a tela fica aberta; é leitura de um arquivo de <=10 linhas,
 * não pesa o suficiente pra justificar cache. */
static void draw_menu_records(Renderer *r) {
    const int fh = JB_VISIBLE_ROWS * JB_CELL_PX;
    const SDL_Color title_c = {150, 165, 200, 255};
    const SDL_Color text_c = {190, 196, 212, 255};
    const SDL_Color empty_c = {110, 118, 138, 255};
    const int x = 16;
    const int row_h = 26;

    HighScore scores[JB_MAX_SCORES];
    int count = 0;
    storage_load_scores(scores, JB_MAX_SCORES, &count);

    int y = 16;
    y += ttf_draw(r, r->font_label, "RECORDS", x, y, title_c) + 20;

    if (count == 0) {
        ttf_draw(r, r->font_label, "NO RECORDS YET", x, y, empty_c);
    } else {
        for (int i = 0; i < count; ++i) {
            /* 512, não os ~80 que o texto renderizado de fato ocupa: em
             * build Release (-O2) o GCC não consegue provar o tamanho de
             * scores[i].name/score/level indexados por `i` não-constante e
             * assume o pior caso de int/string genéricos
             * (-Wformat-truncation) — mesma categoria do fix de `kick_buf`
             * em draw_debug_overlay (E10), só que este só aparece com
             * `-DCMAKE_BUILD_TYPE=Release`, nunca em Debug (o que `make
             * build` usa). */
            char line[512];
            snprintf(line, sizeof(line), "%2d. %-10s %6d  LV%-2d  %s", i + 1, scores[i].name,
                     scores[i].score, scores[i].level, scores[i].date);
            ttf_draw(r, r->font_label, line, x, y + i * row_h, text_c);
        }
    }

    ttf_draw(r, r->font_label, "ESC BACK", x, fh - 30, text_c);
}

static void draw_menu_screens(Renderer *r, const Game *g) {
    switch (g->menu_screen) {
    case MENU_MAIN:
        draw_menu_main(r, g);
        break;
    case MENU_CONTROLS:
        draw_menu_controls(r, g);
        break;
    case MENU_RECORDS:
        draw_menu_records(r);
        break;
    }
}

/* E12 T12.8: splash de abertura — nome + tagline + uma faixa com a paleta
 * das 7 peças (identidade visual própria, distinta dos jogos oficiais —
 * docs/00 §2). Cobre a JANELA INTEIRA (não só o campo): sem HUD, sem grade
 * — só aparece uma vez, no boot, antes do menu. `progress` (0..1) é um
 * fade-in simples derivado de `g->boot_timer`, sem precisar de uma Tween
 * própria no Renderer. */
static void draw_boot_screen(Renderer *r, double progress) {
    Uint8 a = (Uint8)(255.0 * progress);
    const SDL_Color title_c = {150, 165, 200, a};
    const SDL_Color tag_c = {110, 118, 138, a};

    const char *title = "JARBRIS";
    const char *tagline = "A FALLING BLOCKS GAME";

    int title_w = ttf_text_width(r->font_score, title);
    int tag_w = ttf_text_width(r->font_label, tagline);

    int cy = JB_WINDOW_H / 2 - 50;
    ttf_draw(r, r->font_score, title, (JB_WINDOW_W - title_w) / 2, cy, title_c);
    cy += 46;
    ttf_draw(r, r->font_label, tagline, (JB_WINDOW_W - tag_w) / 2, cy, tag_c);
    cy += 40;

    const int block = 22, gap = 6;
    int strip_w = PIECE_COUNT * block + (PIECE_COUNT - 1) * gap;
    int sx = (JB_WINDOW_W - strip_w) / 2;
    for (int i = 0; i < PIECE_COUNT; ++i) {
        SDL_Color c = render_piece_color((PieceType)i);
        c.a = a;
        draw_block_sized(r->sdl, sx + i * (block + gap), cy, block, c);
    }
}

/* E11 T11.5/A11.6: pausa esconde o campo por completo (não só congela a
 * simulação, que já é garantido em game.c) — senão o jogador usa a pausa
 * pra planejar sem pressão, o que a spec pede explicitamente pra evitar. */
static void draw_paused_overlay(Renderer *r) {
    const int fw = JB_COLS * JB_CELL_PX;
    const int fh = JB_VISIBLE_ROWS * JB_CELL_PX;
    const SDL_Color text_c = {180, 186, 205, 255};

    SDL_Rect area = {0, 0, fw, fh};
    SDL_SetRenderDrawColor(r->sdl, JB_FIELD_BG_R, JB_FIELD_BG_G, JB_FIELD_BG_B, 255);
    SDL_RenderFillRect(r->sdl, &area);

    int y = fh / 2 - 20;
    y += ttf_draw_centered(r, r->font_score, "PAUSED", fw / 2, y, text_c) + 14;
    ttf_draw_centered(r, r->font_label, "PRESS ESC TO RESUME", fw / 2, y, text_c);
}

/* E11 T11.2: "3, 2, 1" sobre o campo (que já está visível, com a peça
 * congelada se for retomada de pausa) — input de movimento é ignorado nesse
 * meio tempo (game.c), aqui só o número decrescente é desenhado por cima. */
static void draw_countdown_overlay(Renderer *r, double seconds_left) {
    const int fw = JB_COLS * JB_CELL_PX;
    const int fh = JB_VISIBLE_ROWS * JB_CELL_PX;
    const SDL_Color text_c = {225, 228, 235, 255};

    int n = (int)seconds_left + 1; /* 2.97s -> "3"; 0.01s -> "1" */
    if (n < 1)
        n = 1;
    char buf[2] = {(char)('0' + n), '\0'};

    ttf_draw_centered(r, r->font_score, buf, fw / 2, fh / 2 - 16, text_c);
}

/* E11 T11.4: estatísticas finais sobre a pilha escurecida (o campo real
 * continua desenhado por trás — só um véu semi-transparente por cima, ver
 * render_frame). R reinicia, Esc volta ao menu (mapa já existente em
 * input.c: ACT_RESTART/ACT_PAUSE). */
static void draw_game_over_overlay(Renderer *r, const Game *g) {
    const int fw = JB_COLS * JB_CELL_PX;
    const int fh = JB_VISIBLE_ROWS * JB_CELL_PX;
    const SDL_Color title_c = {225, 90, 90, 255};
    const SDL_Color text_c = {210, 214, 225, 255};

    SDL_SetRenderDrawBlendMode(r->sdl, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(r->sdl, 0, 0, 0, 165);
    SDL_Rect veil = {0, 0, fw, fh};
    SDL_RenderFillRect(r->sdl, &veil);

    const char *reason = (g->topout_reason == TOPOUT_LOCK_OUT) ? "LOCK OUT" : "BLOCK OUT";
    char score_buf[32], line_buf[64];
    format_thousands((long)g->score, score_buf, sizeof(score_buf));

    int y = fh / 2 - 70;
    y += ttf_draw_centered(r, r->font_score, "GAME OVER", fw / 2, y, title_c) + 10;
    y += ttf_draw_centered(r, r->font_label, reason, fw / 2, y, text_c) + 18;
    snprintf(line_buf, sizeof(line_buf), "SCORE %s", score_buf);
    y += ttf_draw_centered(r, r->font_label, line_buf, fw / 2, y, text_c) + 6;
    snprintf(line_buf, sizeof(line_buf), "LEVEL %d   LINES %d", g->level, g->lines_total);
    y += ttf_draw_centered(r, r->font_label, line_buf, fw / 2, y, text_c) + 6;
    snprintf(line_buf, sizeof(line_buf), "TIME %d:%02d", (int)g->play_elapsed / 60,
             (int)g->play_elapsed % 60);
    y += ttf_draw_centered(r, r->font_label, line_buf, fw / 2, y, text_c) + 22;
    ttf_draw_centered(r, r->font_label, "R RESTART   ESC MENU", fw / 2, y, text_c);
}

/* Retângulo vazio com borda — placeholder de slot (next/hold) até a E09
 * desenhar as peças de verdade dentro dele. */
static void draw_slot(SDL_Renderer *ren, int x, int y, int w, int h) {
    SDL_SetRenderDrawColor(ren, 45, 50, 65, 255);
    SDL_Rect fill = {x, y, w, h};
    SDL_RenderFillRect(ren, &fill);
    SDL_SetRenderDrawColor(ren, 75, 82, 105, 255);
    SDL_RenderDrawRect(ren, &fill);
}

/* Desenha `type` centralizado dentro do slot (x,y,slot_w,slot_h), usando a
 * bounding box REAL da peça (E09 T09.5) — não a caixa 4x4 de JB_SHAPES, que
 * deixaria o I e o O visivelmente fora do centro. Sempre em ROT_0: peças
 * guardadas/na fila não têm rotação própria. PIECE_NONE só desenha o slot
 * vazio. */
static void draw_piece_preview(Renderer *r, PieceType type, int x, int y, int slot_w, int slot_h,
                               int cell_px) {
    draw_slot(r->sdl, x, y, slot_w, slot_h);
    if (type == PIECE_NONE)
        return;

    int rows[4], cols[4];
    int n = piece_cells(type, ROT_0, rows, cols);
    int min_r = rows[0], max_r = rows[0], min_c = cols[0], max_c = cols[0];
    for (int i = 1; i < n; ++i) {
        if (rows[i] < min_r)
            min_r = rows[i];
        if (rows[i] > max_r)
            max_r = rows[i];
        if (cols[i] < min_c)
            min_c = cols[i];
        if (cols[i] > max_c)
            max_c = cols[i];
    }
    int box_w = (max_c - min_c + 1) * cell_px;
    int box_h = (max_r - min_r + 1) * cell_px;
    int ox = x + (slot_w - box_w) / 2;
    int oy = y + (slot_h - box_h) / 2;

    SDL_Color c = render_piece_color(type);
    for (int i = 0; i < n; ++i)
        draw_block_sized(r->sdl, ox + (cols[i] - min_c) * cell_px, oy + (rows[i] - min_r) * cell_px,
                         cell_px, c);
}

/* T08.5: "shown_score" persegue g->score com decaimento exponencial de
 * constante de tempo ~0.25s — sobe suave em vez de pular direto. */
static void update_score_anim(Renderer *r, int real_score) {
    Uint64 now = SDL_GetPerformanceCounter();
    double dt = (double)(now - r->score_anim_t0) / (double)r->perf_freq;
    r->score_anim_t0 = now;
    if (dt > 0.25) /* pausa/hitch: não faz a rampa "correr" para compensar */
        dt = 0.25;

    double diff = (double)real_score - r->shown_score;
    if (diff == 0.0)
        return;
    r->shown_score += diff * (dt / 0.25);
    if (fabs(real_score - r->shown_score) < 0.5)
        r->shown_score = real_score;
}

/* Painel lateral (T08.4): score animado, nível, linhas, slots de next/hold
 * (o conteúdo deles é a E09) e um placeholder de recorde (persistência é a
 * E11). */
static void draw_hud_panel(Renderer *r, const Game *g) {
    const int x0 = JB_COLS * JB_CELL_PX + 16;
    const SDL_Color title_c = {150, 165, 200, 255};
    const SDL_Color label_c = {130, 138, 158, 255};
    const SDL_Color value_c = {225, 228, 235, 255};
    const SDL_Color score_c = {255, 255, 255, 255};
    int y = 16;

    if (!r->font_title) {
        /* Fontes TTF não carregaram de jeito nenhum: avisa com a fonte 5x7
         * embutida em vez de deixar o HUD mudo. Ver open_font_robust(). */
        SDL_SetRenderDrawColor(r->sdl, 210, 90, 90, 255);
        draw_text(r->sdl, "FONT?", x0, y, 2);
        y += (GLYPH_ROWS + 1) * 2 + 6;
    }

    const char *subtitle = (g->state == STATE_MENU) ? "" : state_name(g->state);
    y += ttf_draw(r, r->font_title, "JARBRIS", x0, y, title_c) + 4;
    y += ttf_draw(r, r->font_label, subtitle, x0, y, label_c) + 18;

    update_score_anim(r, g->score);
    char score_buf[32];
    format_thousands((long)llround(r->shown_score), score_buf, sizeof(score_buf));
    y += ttf_draw(r, r->font_label, "SCORE", x0, y, label_c) + 2;
    y += ttf_draw(r, r->font_score, score_buf, x0, y, score_c) + 16;

    char line_buf[48];
    snprintf(line_buf, sizeof(line_buf), "LEVEL  %d", g->level);
    y += ttf_draw(r, r->font_label, line_buf, x0, y, value_c) + 6;
    snprintf(line_buf, sizeof(line_buf), "LINES  %d", g->lines_total);
    y += ttf_draw(r, r->font_label, line_buf, x0, y, value_c) + 22;

    y += ttf_draw(r, r->font_label, "NEXT", x0, y, label_c) + 6;

    PieceType next_types[JB_NEXT_QUEUE_SIZE];
    bag_peek(&g->bag, next_types, JB_NEXT_QUEUE_SIZE);

    const int big_w = 4 * JB_CELL_PX, big_h = 2 * JB_CELL_PX; /* cabe qualquer peça em ROT_0 */
    draw_piece_preview(r, next_types[0], x0, y, big_w, big_h, JB_CELL_PX);
    y += big_h + 10;

    const int small_w = 4 * JB_PREVIEW_CELL_PX, small_h = 2 * JB_PREVIEW_CELL_PX;
    for (int i = 1; i < JB_NEXT_QUEUE_SIZE; ++i) {
        draw_piece_preview(r, next_types[i], x0, y, small_w, small_h, JB_PREVIEW_CELL_PX);
        y += small_h + 6;
    }
    y += 12;

    y += ttf_draw(r, r->font_label, "HOLD", x0, y, label_c) + 6;
    draw_piece_preview(r, g->hold.piece, x0, y, small_w, small_h, JB_PREVIEW_CELL_PX);
    if (r->hold_flash.active) {
        /* T12.2: slot pisca — véu branco sobre o slot, esmaecendo. */
        double v = tween_value(&r->hold_flash);
        Uint8 a = (Uint8)(160.0 * (1.0 - v));
        SDL_SetRenderDrawColor(r->sdl, 255, 255, 255, a);
        SDL_Rect flash_rect = {x0, y, small_w, small_h};
        SDL_RenderFillRect(r->sdl, &flash_rect);
    }
    y += small_h + 22;

    y += ttf_draw(r, r->font_label, "BEST", x0, y, label_c) + 2;
    ttf_draw(r, r->font_label, "—", x0, y, label_c);
}

/* T12.5: registra um texto flutuante (score ou "LEVEL UP") num slot do pool
 * pequeno de `floaters`, sempre round-robin — nunca precisa procurar um
 * slot vazio, e sobrescrever o mais antigo é aceitável (jogo normal nunca
 * tem mais de 1-2 flutuando ao mesmo tempo). */
static void spawn_floater(Renderer *r, const char *text, double x, double y, SDL_Color color) {
    int i = r->next_floater;
    r->next_floater = (r->next_floater + 1) % 4;
    snprintf(r->floaters[i].text, sizeof(r->floaters[i].text), "%s", text);
    r->floaters[i].x = x;
    r->floaters[i].y = y;
    r->floaters[i].color = color;
    tween_start(&r->floaters[i].tween, 0.9, EASE_OUT_CUBIC);
}

/* E12 T12.2: lê `g->fx` UMA vez (main.c garante que reflete tudo que
 * aconteceu desde o render_frame anterior) e liga a Tween/Shake/partícula
 * de cada evento que disparou. Só inicia — quem desenha são as funções
 * draw_* logo abaixo, lidas a cada frame independente de `g->fx` (que já
 * pode ter sido zerado pelo main.c bem antes da Tween terminar). */
static void update_fx(Renderer *r, const Game *g, double dt) {
    if (g->fx.piece_locked) {
        tween_start(&r->lock_flash, 0.08, EASE_LINEAR);
        r->fx_piece_snapshot = g->fx.locked_piece;
    }
    if (g->fx.hard_drop) {
        tween_start(&r->hard_drop_trail, 0.12, EASE_OUT_QUAD);
        shake_add(&r->shake, JB_SHAKE_HARD_DROP_PX, 0.12);
    }
    if (g->fx.quad) {
        shake_add(&r->shake, JB_SHAKE_QUAD_PX, 0.2);
        /* Partículas só no Quad (a tabela do catálogo T12.2 só lista
         * "partículas" na linha do Quad, não na de "Line clear (1-3)") —
         * cor de cada célula que vai sumir, direções espalhadas de forma
         * determinística (sem depender de um gerador de aleatoriedade à
         * parte só pra isso). */
        for (int ci = 0; ci < g->clear.count; ++ci) {
            int row = g->clear.rows[ci];
            for (int col = 0; col < JB_COLS; ++col) {
                PieceType t = g->board.cells[row][col];
                if (t == PIECE_NONE)
                    continue;
                SDL_Color c = render_piece_color(t);
                double px = col * JB_CELL_PX + JB_CELL_PX / 2.0;
                double py = (row - JB_BUFFER_ROWS) * JB_CELL_PX + JB_CELL_PX / 2.0;
                for (int k = 0; k < 3; ++k) {
                    double angle = ((double)k / 3.0) * 2.0 * M_PI + col * 0.37;
                    double speed = 60.0 + 30.0 * k;
                    particles_emit(&r->particles, px, py, cos(angle) * speed,
                                   sin(angle) * speed - 80.0, 0.5, c.r, c.g, c.b);
                }
            }
        }
    }
    if (g->fx.level_up) {
        tween_start(&r->level_up_pulse, 0.6, EASE_OUT_ELASTIC);
        shake_add(&r->shake, JB_SHAKE_LEVEL_UP_PX, 0.3);
        SDL_Color gold = {255, 215, 60, 255};
        spawn_floater(r, "LEVEL UP", (JB_COLS * JB_CELL_PX) / 2.0,
                      (JB_VISIBLE_ROWS * JB_CELL_PX) / 2.0, gold);
    }
    if (g->fx.hold_used)
        tween_start(&r->hold_flash, 0.15, EASE_LINEAR);
    if (g->fx.piece_spawned)
        tween_start(&r->spawn_fade, 0.06, EASE_LINEAR);
    if (g->fx.game_over_entered)
        tween_start(&r->game_over_fade, 0.8, EASE_OUT_QUAD);
    if (g->fx.score_popup) {
        char buf[24];
        /* E12 T12.6: prefixo de T-spin antes do número, quando aplicável —
         * o popup normal ("+800") não muda pra quem não usa a feature
         * opcional (score_popup_tspin fica TSPIN_NONE, cai no case default). */
        switch (g->fx.score_popup_tspin) {
        case TSPIN_FULL:
            snprintf(buf, sizeof(buf), "T-SPIN +%d", g->fx.score_popup_amount);
            break;
        case TSPIN_MINI:
            snprintf(buf, sizeof(buf), "T-SPIN MINI +%d", g->fx.score_popup_amount);
            break;
        case TSPIN_NONE:
        default:
            snprintf(buf, sizeof(buf), "+%d", g->fx.score_popup_amount);
            break;
        }
        double px = (JB_COLS * JB_CELL_PX) / 2.0;
        double py = (g->fx.score_popup_row - JB_BUFFER_ROWS) * JB_CELL_PX;
        SDL_Color popup_c = (g->fx.score_popup_tspin != TSPIN_NONE)
                                ? (SDL_Color){160, 220, 255, 255}
                                : (SDL_Color){255, 255, 255, 255};
        spawn_floater(r, buf, px, py, popup_c);
    }

    tween_update(&r->lock_flash, dt);
    tween_update(&r->hard_drop_trail, dt);
    tween_update(&r->level_up_pulse, dt);
    tween_update(&r->hold_flash, dt);
    tween_update(&r->spawn_fade, dt);
    tween_update(&r->game_over_fade, dt);
    shake_update(&r->shake, dt);
    particles_update(&r->particles, dt);
    for (int i = 0; i < 4; ++i)
        tween_update(&r->floaters[i].tween, dt);
}

/* T12.2 trava: flash branco nas células que acabaram de travar, esmaecendo
 * (simplificação deliberada: sem o squash vertical do catálogo — escalar
 * geometria por eixo exigiria desenhar os blocos "manualmente" em vez de
 * SDL_RenderFillRect com um SDL_Rect fixo; o flash sozinho já comunica bem
 * o impacto de travar). */
static void draw_lock_flash(Renderer *r) {
    if (!r->lock_flash.active)
        return;
    double v = tween_value(&r->lock_flash);
    Uint8 alpha = (Uint8)(200.0 * (1.0 - v));
    if (alpha == 0)
        return;

    int rows[4], cols[4];
    int n = piece_cells(r->fx_piece_snapshot.type, r->fx_piece_snapshot.rot, rows, cols);
    SDL_SetRenderDrawColor(r->sdl, 255, 255, 255, alpha);
    for (int i = 0; i < n; ++i) {
        int br = r->fx_piece_snapshot.row + rows[i];
        int bc = r->fx_piece_snapshot.col + cols[i];
        if (br < JB_BUFFER_ROWS || br >= JB_TOTAL_ROWS || bc < 0 || bc >= JB_COLS)
            continue;
        SDL_Rect rect = {bc * JB_CELL_PX + 1, (br - JB_BUFFER_ROWS) * JB_CELL_PX + 1,
                         JB_CELL_PX - 2, JB_CELL_PX - 2};
        SDL_RenderFillRect(r->sdl, &rect);
    }
}

/* T12.2 hard drop: rastro — barra vertical esmaecendo nas colunas da peça,
 * do topo do campo até a linha onde ela pousou. O shake (T12.3) já é
 * aplicado via viewport em render_frame, não aqui. */
static void draw_hard_drop_trail(Renderer *r) {
    if (!r->hard_drop_trail.active)
        return;
    double v = tween_value(&r->hard_drop_trail);
    Uint8 alpha = (Uint8)(90.0 * (1.0 - v));
    if (alpha == 0)
        return;

    int rows[4], cols[4];
    int n = piece_cells(r->fx_piece_snapshot.type, r->fx_piece_snapshot.rot, rows, cols);
    SDL_Color c = render_piece_color(r->fx_piece_snapshot.type);
    SDL_SetRenderDrawColor(r->sdl, c.r, c.g, c.b, alpha);
    for (int i = 0; i < n; ++i) {
        int bc = r->fx_piece_snapshot.col + cols[i];
        int lock_row = r->fx_piece_snapshot.row + rows[i];
        if (bc < 0 || bc >= JB_COLS)
            continue;
        int top = 0;
        int bottom = lock_row - JB_BUFFER_ROWS;
        if (bottom < top)
            continue;
        SDL_Rect bar = {bc * JB_CELL_PX + 4, top * JB_CELL_PX, JB_CELL_PX - 8,
                        (bottom - top) * JB_CELL_PX};
        SDL_RenderFillRect(r->sdl, &bar);
    }
}

/* T12.2 level up: pulso na borda do campo — retângulo vazado crescendo de
 * dentro pra fora e esmaecendo (EASE_OUT_ELASTIC já dá o "pulso"). */
static void draw_level_up_pulse(Renderer *r) {
    if (!r->level_up_pulse.active)
        return;
    double v = tween_value(&r->level_up_pulse);
    Uint8 alpha = (Uint8)(180.0 * (1.0 - v));
    if (alpha == 0)
        return;

    const int fw = JB_COLS * JB_CELL_PX;
    const int fh = JB_VISIBLE_ROWS * JB_CELL_PX;
    int inset = (int)(v * 10.0);
    SDL_SetRenderDrawColor(r->sdl, 255, 215, 60, alpha);
    for (int t = 0; t < 3; ++t) { /* borda "grossa" — 3 retângulos concêntricos */
        SDL_Rect rect = {inset - t, inset - t, fw - 2 * (inset - t), fh - 2 * (inset - t)};
        SDL_RenderDrawRect(r->sdl, &rect);
    }
}

static void draw_particles(Renderer *r) {
    for (int i = 0; i < JB_PARTICLE_POOL; ++i) {
        Particle *p = &r->particles.slots[i];
        if (p->life <= 0.0)
            continue;
        Uint8 a = (Uint8)(255.0 * (p->life / p->life_total));
        SDL_SetRenderDrawColor(r->sdl, p->r, p->g, p->b, a);
        SDL_Rect dot = {(int)p->x - 1, (int)p->y - 1, 3, 3};
        SDL_RenderFillRect(r->sdl, &dot);
    }
}

static void draw_floaters(Renderer *r) {
    for (int i = 0; i < 4; ++i) {
        if (!r->floaters[i].tween.active)
            continue;
        double v = tween_value(&r->floaters[i].tween);
        SDL_Color c = r->floaters[i].color;
        c.a = (Uint8)(255.0 * (1.0 - v));
        int x = (int)r->floaters[i].x - ttf_text_width(r->font_label, r->floaters[i].text) / 2;
        int y = (int)(r->floaters[i].y - 40.0 * v); /* sobe enquanto some */
        ttf_draw(r, r->font_label, r->floaters[i].text, x, y, c);
    }
}

void render_frame(Renderer *r, const Game *g, double alpha) {
    /* dt REAL entre chamadas — `alpha` é fração de 1 tick de 60Hz, não serve
     * pra animação em tempo de parede (Tween/Shake/partículas). Clampado
     * como o `frame_time` de main.c: um hitch (ou o 1º frame, com
     * `anim_t0` ainda "frio") não pode fazer uma Tween pular direto pro
     * fim. */
    Uint64 now = SDL_GetPerformanceCounter();
    double dt = (double)(now - r->anim_t0) / (double)r->perf_freq;
    r->anim_t0 = now;
    if (dt > 0.25)
        dt = 0.25;
    update_fx(r, g, dt);

    SDL_SetRenderDrawColor(r->sdl, JB_WINDOW_BG_R, JB_WINDOW_BG_G, JB_WINDOW_BG_B, 255);
    SDL_RenderClear(r->sdl);
    SDL_RenderSetViewport(r->sdl,
                          NULL); /* baseline limpa — nunca herda shake de um frame anterior */

    if (g->state == STATE_BOOT) {
        /* T12.8: tela cheia, sem HUD/campo — só o splash. Sai cedo antes de
         * chegar no draw_hud_panel lá embaixo. */
        double progress = (JB_BOOT_SEC - g->boot_timer) / 0.3; /* fade-in em ~0.3s */
        if (progress < 0.0)
            progress = 0.0;
        if (progress > 1.0)
            progress = 1.0;
        draw_boot_screen(r, progress);
        SDL_RenderPresent(r->sdl);
        return;
    }

    if (g->state == STATE_PAUSED) {
        draw_paused_overlay(r);
    } else {
        /* T12.3/A12.3: shake desloca só o campo (viewport), nunca o HUD —
         * sempre desligável; com `shake_enabled = false` o estado continua
         * decaindo em segundo plano (shake_update já rodou em update_fx),
         * só o deslocamento visual fica de fora. */
        SDL_Rect field_vp = {0, 0, JB_WINDOW_W, JB_WINDOW_H};
        if (r->shake_enabled) {
            field_vp.x = (int)lround(shake_offset_x(&r->shake));
            field_vp.y = (int)lround(shake_offset_y(&r->shake));
        }
        SDL_RenderSetViewport(r->sdl, &field_vp);

        double gray_progress =
            (g->state == STATE_GAME_OVER) ? tween_value(&r->game_over_fade) : 0.0;
        draw_field(r, &g->board, gray_progress);
        draw_lock_flash(r);
        draw_hard_drop_trail(r);
        if (g->state == STATE_MENU)
            draw_menu_screens(r, g);
        if (g->has_active) {
            draw_ghost_piece(r, &g->board, &g->active);
            Uint8 spawn_alpha =
                r->spawn_fade.active ? (Uint8)(255.0 * tween_value(&r->spawn_fade)) : 255;
            draw_active_piece(r, &g->active, spawn_alpha);
        }
        if (g->state == STATE_LINE_CLEAR)
            draw_line_clear_anim(r, g, alpha);
        draw_particles(r);
        draw_floaters(r);
        draw_level_up_pulse(r);
        if (g->state == STATE_COUNTDOWN)
            draw_countdown_overlay(r, g->countdown_timer);
        if (g->state == STATE_GAME_OVER)
            draw_game_over_overlay(r, g);

        SDL_RenderSetViewport(r->sdl, NULL); /* reset antes do HUD — shake nunca mexe nele */
    }
    draw_hud_panel(r, g);

    if (r->show_debug)
        draw_debug_overlay(r, g, alpha);

    SDL_RenderPresent(r->sdl);
}

void render_shutdown(Renderer *r) {
    if (!r)
        return;
    if (r->font_label)
        TTF_CloseFont(r->font_label);
    if (r->font_score)
        TTF_CloseFont(r->font_score);
    if (r->font_title)
        TTF_CloseFont(r->font_title);
    TTF_Quit();
    if (r->sdl)
        SDL_DestroyRenderer(r->sdl);
    if (r->win)
        SDL_DestroyWindow(r->win);
    SDL_free(r);
}
