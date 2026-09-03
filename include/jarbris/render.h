#ifndef JARBRIS_RENDER_H
#define JARBRIS_RENDER_H

#include <stdbool.h>

#include "jarbris/game.h"

/* Camada de desenho (SDL). O tipo é opaco: a definição e todo o SDL ficam em
 * src/platform/render.c. */

typedef struct Renderer Renderer;

/* Cria janela + renderer. `vsync` liga SDL_RENDERER_PRESENTVSYNC.
 * Retorna NULL em falha (mensagem via SDL_Log). */
Renderer *render_init(bool vsync);

/* Desenha um frame. `alpha` = accumulator / JB_FIXED_DT, em [0,1), para
 * interpolação futura. */
void render_frame(Renderer *r, const Game *g, double alpha);

/* Liga/desliga o overlay de debug (F3). */
void render_toggle_debug(Renderer *r);
void render_set_debug(Renderer *r, bool on);

/* Salva o conteúdo atual do renderer em um BMP. Para verificação headless/CI do
 * que está sendo desenhado. Retorna false em falha. */
bool render_dump_bmp(Renderer *r, const char *path);

void render_shutdown(Renderer *r);

#endif /* JARBRIS_RENDER_H */
