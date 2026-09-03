#include "jarbris/input.h"

#include <SDL2/SDL.h>

void input_init(InputState *in) {
    in->quit = false;
    in->confirm_pressed = false;
    in->back_pressed = false;
    in->toggle_debug_pressed = false;
}

void input_poll(InputState *in) {
    /* Bordas valem só para este poll. `quit` é permanente uma vez setado. */
    in->confirm_pressed = false;
    in->back_pressed = false;
    in->toggle_debug_pressed = false;

    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        switch (e.type) {
        case SDL_QUIT:
            in->quit = true;
            break;
        case SDL_KEYDOWN:
            if (e.key.repeat)
                break;
            switch (e.key.keysym.sym) {
            case SDLK_RETURN:
            case SDLK_KP_ENTER:
                in->confirm_pressed = true;
                break;
            case SDLK_ESCAPE:
                in->back_pressed = true;
                break;
            case SDLK_F3:
                in->toggle_debug_pressed = true;
                break;
            default:
                break;
            }
            break;
        default:
            break;
        }
    }
}
