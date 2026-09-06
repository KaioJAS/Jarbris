#include "jarbris/input.h"

#include <SDL2/SDL.h>

/* Mapa padrão (T10.6), até JB_KEYMAP_SLOTS scancodes por ação; slots não
 * usados = SDL_SCANCODE_UNKNOWN (valor 0 — nunca aparece "pressionado de
 * verdade" em SDL_GetKeyboardState, seguro como terminador). Não é mais
 * `const` (E11 T11.6): input_set_keymap troca linhas em runtime, chamado do
 * main.c depois de storage_load_settings — ver input_set_keymap abaixo. */
static SDL_Scancode kKeymap[ACT_COUNT][JB_KEYMAP_SLOTS] = {
    [ACT_LEFT] = {SDL_SCANCODE_LEFT, SDL_SCANCODE_UNKNOWN, SDL_SCANCODE_UNKNOWN},
    [ACT_RIGHT] = {SDL_SCANCODE_RIGHT, SDL_SCANCODE_UNKNOWN, SDL_SCANCODE_UNKNOWN},
    [ACT_SOFT_DROP] = {SDL_SCANCODE_DOWN, SDL_SCANCODE_UNKNOWN, SDL_SCANCODE_UNKNOWN},
    [ACT_HARD_DROP] = {SDL_SCANCODE_SPACE, SDL_SCANCODE_UNKNOWN, SDL_SCANCODE_UNKNOWN},
    [ACT_ROT_CW] = {SDL_SCANCODE_UP, SDL_SCANCODE_X, SDL_SCANCODE_UNKNOWN},
    [ACT_ROT_CCW] = {SDL_SCANCODE_Z, SDL_SCANCODE_LCTRL, SDL_SCANCODE_RCTRL},
    [ACT_ROT_180] = {SDL_SCANCODE_A, SDL_SCANCODE_UNKNOWN, SDL_SCANCODE_UNKNOWN},
    [ACT_HOLD] = {SDL_SCANCODE_C, SDL_SCANCODE_LSHIFT, SDL_SCANCODE_RSHIFT},
    [ACT_PAUSE] = {SDL_SCANCODE_ESCAPE, SDL_SCANCODE_P, SDL_SCANCODE_UNKNOWN},
    [ACT_RESTART] = {SDL_SCANCODE_R, SDL_SCANCODE_UNKNOWN, SDL_SCANCODE_UNKNOWN},
};

static bool prev_held[ACT_COUNT]; /* estado físico do poll anterior, pra borda */

void input_init(InputState *in) {
    *in = (InputState){0};
    in->debug_fill = -1;
    in->last_scancode_pressed = -1;
    for (int a = 0; a < ACT_COUNT; ++a)
        prev_held[a] = false;
}

void input_poll(InputState *in) {
    /* NÃO zera pressed/released/confirm_pressed/debug_fill/last_scancode_pressed
     * aqui — quem faz isso é input_end_tick, chamado pelo main.c só depois
     * que um game_update() de verdade CONSOME o InputState. Motivo: o
     * render loop e o passo fixo de simulação rodam em taxas diferentes; se
     * o render (logo, input_poll) rodar mais rápido que os 60Hz do tick —
     * comum em headless sem vsync, e possível em monitores de alta taxa de
     * atualização mesmo COM vsync (ex. 144Hz) — vários polls acontecem
     * entre dois ticks. Zerar a cada poll perde um toque rápido que já
     * tinha sido capturado num poll anterior mas ainda não foi consumido.
     * Acumulamos a borda (OR) em vez de sobrescrever — ver o loop de
     * held/pressed/released mais abaixo. */

    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        switch (e.type) {
        case SDL_QUIT:
            in->quit = true;
            break;
        case SDL_KEYDOWN:
            if (e.key.repeat)
                break;
            in->last_scancode_pressed = (int)e.key.keysym.scancode;
            switch (e.key.keysym.sym) {
            case SDLK_RETURN:
            case SDLK_KP_ENTER:
                in->confirm_pressed = true;
                break;
            case SDLK_F3:
                in->toggle_debug_pressed = true;
                break;
            case SDLK_1:
            case SDLK_2:
            case SDLK_3:
            case SDLK_4:
            case SDLK_5:
            case SDLK_6:
            case SDLK_7:
                in->debug_fill = e.key.keysym.sym - SDLK_1;
                break;
            default:
                break;
            }
            break;
        default:
            break;
        }
    }

    /* Action held/pressed/released: lidos como estado FÍSICO contínuo
     * (SDL_GetKeyboardState), não por evento KEYDOWN/KEYUP — T10.4 precisa
     * saber com confiança "as duas direções seguradas ao mesmo tempo", e
     * várias ações têm 2-3 scancodes (ex.: Z e LCTRL e RCTRL para
     * ACT_ROT_CCW); eventos individuais por tecla complicariam o "OR" entre
     * teclas do mesmo mapa (teria que rastrear held por SCANCODE, não por
     * Action, e agregar). Consultar o teclado a cada poll, comparando com
     * prev_held, é mais simples e cobre exatamente o contrato de T10.1. */
    const Uint8 *ks = SDL_GetKeyboardState(NULL);
    for (int a = 0; a < ACT_COUNT; ++a) {
        bool now = false;
        for (int k = 0; k < JB_KEYMAP_SLOTS; ++k) {
            SDL_Scancode sc = kKeymap[a][k];
            if (sc != SDL_SCANCODE_UNKNOWN && ks[sc])
                now = true;
        }
        in->held[a] = now;
        in->pressed[a] = in->pressed[a] || (now && !prev_held[a]);
        in->released[a] = in->released[a] || (!now && prev_held[a]);
        prev_held[a] = now;
    }
}

/* Limpa as bordas de 1 tick (pressed/released por Action, confirm_pressed,
 * toggle_debug_pressed, debug_fill, last_scancode_pressed) — chamado pelo
 * main.c logo depois de CADA game_update() que efetivamente rodou, nunca
 * dentro de input_poll (ver comentário lá em cima). `held[]` fica de fora
 * de propósito: é estado contínuo, sempre a leitura mais recente do
 * teclado, não uma borda a consumir. */
void input_end_tick(InputState *in) {
    for (int a = 0; a < ACT_COUNT; ++a) {
        in->pressed[a] = false;
        in->released[a] = false;
    }
    in->confirm_pressed = false;
    in->toggle_debug_pressed = false;
    in->debug_fill = -1;
    in->last_scancode_pressed = -1;
}

void input_set_keymap(int keymap[ACT_COUNT][JB_KEYMAP_SLOTS]) {
    for (int a = 0; a < ACT_COUNT; ++a) {
        bool any_nonzero = false;
        for (int k = 0; k < JB_KEYMAP_SLOTS; ++k)
            if (keymap[a][k] != 0)
                any_nonzero = true;
        if (!any_nonzero) /* settings sem essa ação (arquivo velho/ausente): mantém o padrão */
            continue;
        for (int k = 0; k < JB_KEYMAP_SLOTS; ++k)
            kKeymap[a][k] = (SDL_Scancode)keymap[a][k];
    }
}

void input_get_keymap(int out_keymap[ACT_COUNT][JB_KEYMAP_SLOTS]) {
    for (int a = 0; a < ACT_COUNT; ++a)
        for (int k = 0; k < JB_KEYMAP_SLOTS; ++k)
            out_keymap[a][k] = (int)kKeymap[a][k];
}
