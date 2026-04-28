#include <assert.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <SDL2/SDL.h>
#include "input.h"

int main(void) {
    uint8_t kb[SDL_NUM_SCANCODES];

    memset(kb, 0, sizeof(kb));
    kb[SDL_SCANCODE_Z] = 1;
    assert(input_get_keys(PLAYER_1, kb, NULL) & GBA_A);

    memset(kb, 0, sizeof(kb));
    kb[SDL_SCANCODE_UP] = 1;
    assert(input_get_keys(PLAYER_1, kb, NULL) & GBA_UP);

    memset(kb, 0, sizeof(kb));
    kb[SDL_SCANCODE_W] = 1;
    assert(input_get_keys(PLAYER_2, kb, NULL) & GBA_UP);

    memset(kb, 0, sizeof(kb));
    kb[SDL_SCANCODE_G] = 1;
    assert(input_get_keys(PLAYER_2, kb, NULL) & GBA_A);

    memset(kb, 0, sizeof(kb));
    assert(input_get_keys(PLAYER_1, kb, NULL) == 0);
    assert(input_get_keys(PLAYER_2, kb, NULL) == 0);

    printf("test_input: all passed\n");
    return 0;
}
