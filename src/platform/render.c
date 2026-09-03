#include "jarbris/render.h"

#include <SDL2/SDL.h>
#include <stdio.h>
#include <string.h>

#include "jarbris/config.h"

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

static int text_width(const char *s, int scale) {
    return (int)strlen(s) * (GLYPH_COLS + 1) * scale;
}

static void draw_text_centered(SDL_Renderer *ren, const char *s, int cx, int y, int scale) {
    draw_text(ren, s, cx - text_width(s, scale) / 2, y, scale);
}

/* -------------------------------------------------------------------------- */

struct Renderer {
    SDL_Window *win;
    SDL_Renderer *sdl;
    bool show_debug;

    /* Cálculo de FPS real por amostragem de meio segundo. */
    Uint64 fps_t0;
    Uint64 perf_freq;
    int fps_count;
    double fps;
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

    r->show_debug = false;
    r->perf_freq = SDL_GetPerformanceFrequency();
    r->fps_t0 = SDL_GetPerformanceCounter();
    r->fps_count = 0;
    r->fps = 0.0;
    return r;
}

void render_toggle_debug(Renderer *r) {
    r->show_debug = !r->show_debug;
}

void render_set_debug(Renderer *r, bool on) {
    r->show_debug = on;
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

static const char *state_name(GameState s) {
    switch (s) {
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

    char buf[256];
    snprintf(buf, sizeof(buf),
             "FPS   %.0f\n"
             "TICK  %llu\n"
             "ELAP  %.2f\n"
             "ACCUM %.4f\n"
             "ALPHA %.2f\n"
             "STATE %s",
             r->fps, (unsigned long long)g->tick, g->elapsed, alpha * JB_FIXED_DT, alpha,
             state_name(g->state));

    const int scale = 2;
    const int pad = 6;
    SDL_Rect bg = {6, 6, 68 * scale, (GLYPH_ROWS + 1) * scale * 6 + pad};
    SDL_SetRenderDrawColor(r->sdl, 0, 0, 0, 180);
    SDL_RenderFillRect(r->sdl, &bg);

    SDL_SetRenderDrawColor(r->sdl, 120, 230, 140, 255);
    draw_text(r->sdl, buf, 6 + pad, 6 + pad, scale);
}

/* Placeholder visível até a E03 desenhar o campo de verdade. */
static void draw_placeholder(Renderer *r, const Game *g) {
    const int cx = JB_WINDOW_W / 2;

    SDL_SetRenderDrawColor(r->sdl, 70, 80, 110, 255);
    draw_text_centered(r->sdl, "JARBRIS", cx, JB_WINDOW_H / 2 - 40, 5);

    SDL_SetRenderDrawColor(r->sdl, 120, 230, 140, 255);
    draw_text_centered(r->sdl, state_name(g->state), cx, JB_WINDOW_H / 2 + 20, 3);

    SDL_SetRenderDrawColor(r->sdl, 90, 95, 110, 255);
    draw_text_centered(r->sdl, "E02  SEM RENDER ATE A E03", cx, JB_WINDOW_H / 2 + 70, 1);
    draw_text_centered(r->sdl, "F3 DEBUG   ENTER PLAY   ESC MENU", cx, JB_WINDOW_H - 40, 1);
}

void render_frame(Renderer *r, const Game *g, double alpha) {
    SDL_SetRenderDrawColor(r->sdl, JB_WINDOW_BG_R, JB_WINDOW_BG_G, JB_WINDOW_BG_B, 255);
    SDL_RenderClear(r->sdl);

    draw_placeholder(r, g);

    if (r->show_debug)
        draw_debug_overlay(r, g, alpha);

    SDL_RenderPresent(r->sdl);
}

void render_shutdown(Renderer *r) {
    if (!r)
        return;
    if (r->sdl)
        SDL_DestroyRenderer(r->sdl);
    if (r->win)
        SDL_DestroyWindow(r->win);
    SDL_free(r);
}
