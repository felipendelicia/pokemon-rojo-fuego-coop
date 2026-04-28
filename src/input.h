#pragma once
#include <SDL2/SDL.h>
#include <stdint.h>
#include "emulator.h"

typedef enum { PLAYER_1 = 0, PLAYER_2 = 1 } PlayerIndex;

uint32_t input_get_keys(PlayerIndex player,
                        const uint8_t *keyboard_state,
                        SDL_GameController *gamepad);
