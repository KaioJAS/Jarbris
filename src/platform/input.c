#include "jarbris/input.h"

#include <SDL2/SDL.h>

void input_init(InputState *in) {
    *in = (InputState){0};
    in->debug_fill = -1;
}

void input_poll(InputState *in) {
    /* Bordas valem só para este poll. `quit` é permanente uma vez setado. */
    in->confirm_pressed = false;
    in->back_pressed = false;
    in->toggle_debug_pressed = false;
    in->rot_cw_pressed = false;
    in->rot_ccw_pressed = false;
    in->move_left_pressed = false;
    in->move_right_pressed = false;
    in->hard_drop_pressed = false;
    in->hold_pressed = false;
    in->debug_fill = -1;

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
            case SDLK_x:
            case SDLK_UP:
                in->rot_cw_pressed = true;
                break;
            case SDLK_z:
            case SDLK_LCTRL:
            case SDLK_RCTRL:
                in->rot_ccw_pressed = true;
                break;
            case SDLK_LEFT:
                in->move_left_pressed = true;
                break;
            case SDLK_RIGHT:
                in->move_right_pressed = true;
                break;
            case SDLK_SPACE:
                in->hard_drop_pressed = true;
                break;
            case SDLK_c:
            case SDLK_LSHIFT:
            case SDLK_RSHIFT:
                in->hold_pressed = true;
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

    /* Estado contínuo: soft drop enquanto ↓ estiver pressionada. */
    const Uint8 *ks = SDL_GetKeyboardState(NULL);
    in->soft_drop_held = ks[SDL_SCANCODE_DOWN] != 0;
}
