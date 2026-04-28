#include "input.h"

uint32_t input_get_keys(PlayerIndex player,
                        const uint8_t *kb,
                        SDL_GameController *pad)
{
    uint32_t keys = 0;

    if (player == PLAYER_1) {
        if (kb[SDL_SCANCODE_Z])         keys |= GBA_A;
        if (kb[SDL_SCANCODE_X])         keys |= GBA_B;
        if (kb[SDL_SCANCODE_BACKSPACE]) keys |= GBA_SELECT;
        if (kb[SDL_SCANCODE_RETURN])    keys |= GBA_START;
        if (kb[SDL_SCANCODE_RIGHT])     keys |= GBA_RIGHT;
        if (kb[SDL_SCANCODE_LEFT])      keys |= GBA_LEFT;
        if (kb[SDL_SCANCODE_UP])        keys |= GBA_UP;
        if (kb[SDL_SCANCODE_DOWN])      keys |= GBA_DOWN;
        if (kb[SDL_SCANCODE_E])         keys |= GBA_R;
        if (kb[SDL_SCANCODE_Q])         keys |= GBA_L;
    } else {
        if (kb[SDL_SCANCODE_G])         keys |= GBA_A;
        if (kb[SDL_SCANCODE_H])         keys |= GBA_B;
        if (kb[SDL_SCANCODE_Y])         keys |= GBA_SELECT;
        if (kb[SDL_SCANCODE_T])         keys |= GBA_START;
        if (kb[SDL_SCANCODE_D])         keys |= GBA_RIGHT;
        if (kb[SDL_SCANCODE_A])         keys |= GBA_LEFT;
        if (kb[SDL_SCANCODE_W])         keys |= GBA_UP;
        if (kb[SDL_SCANCODE_S])         keys |= GBA_DOWN;
        if (kb[SDL_SCANCODE_V])         keys |= GBA_R;
        if (kb[SDL_SCANCODE_F])         keys |= GBA_L;
    }

    if (pad) {
        if (SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_A))
            keys |= GBA_A;
        if (SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_B))
            keys |= GBA_B;
        if (SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_BACK))
            keys |= GBA_SELECT;
        if (SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_START))
            keys |= GBA_START;
        if (SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER))
            keys |= GBA_R;
        if (SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_LEFTSHOULDER))
            keys |= GBA_L;

        Sint16 ax = SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_LEFTX);
        Sint16 ay = SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_LEFTY);
        if (ax >  16000) keys |= GBA_RIGHT;
        if (ax < -16000) keys |= GBA_LEFT;
        if (ay < -16000) keys |= GBA_UP;
        if (ay >  16000) keys |= GBA_DOWN;
    }

    return keys;
}
