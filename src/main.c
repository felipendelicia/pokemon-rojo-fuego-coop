#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <SDL2/SDL.h>
#include "emulator.h"
#include "renderer.h"
#include "input.h"
#include "audio.h"
#include "sync.h"

int main(int argc, char *argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Uso: %s <firered.gba>\n", argv[0]);
        return 1;
    }
    const char *rom = argv[1];

    struct Emulator p1, p2;
    if (!emulator_init(&p1, rom, "save_p1.sav")) return 1;
    if (!emulator_init(&p2, rom, "save_p2.sav")) {
        emulator_destroy(&p1);
        return 1;
    }

    struct Renderer renderer;
    if (!renderer_init(&renderer)) {
        emulator_destroy(&p1);
        emulator_destroy(&p2);
        return 1;
    }

    struct Audio audio;
    if (!audio_init(&audio, &p1)) {
        renderer_destroy(&renderer);
        emulator_destroy(&p1);
        emulator_destroy(&p2);
        return 1;
    }

    if (SDL_Init(SDL_INIT_GAMECONTROLLER) < 0)
        fprintf(stderr, "main: SDL gamecontroller: %s\n", SDL_GetError());

    SDL_GameController *pad1 = NULL, *pad2 = NULL;
    for (int i = 0; i < SDL_NumJoysticks(); i++) {
        if (!SDL_IsGameController(i)) continue;
        if (!pad1)      { pad1 = SDL_GameControllerOpen(i); }
        else if (!pad2) { pad2 = SDL_GameControllerOpen(i); break; }
    }

    bool running = true;
    while (running) {
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_QUIT) running = false;
            if (ev.type == SDL_KEYDOWN &&
                ev.key.keysym.sym == SDLK_ESCAPE) running = false;
            if (ev.type == SDL_KEYDOWN &&
                ev.key.keysym.sym == SDLK_TAB) {
                sync_trade_pokemon(&p1, &p2, 0, 0);
                printf("Trade: Pokemon slot 0 swapped between P1 and P2\n");
            }
        }

        const uint8_t *kb = SDL_GetKeyboardState(NULL);
        emulator_set_input(&p1, input_get_keys(PLAYER_1, kb, pad1));
        emulator_set_input(&p2, input_get_keys(PLAYER_2, kb, pad2));

        emulator_tick(&p1);
        emulator_tick(&p2);

        sync_update(&p1, &p2);

        renderer_present(&renderer, p1.framebuffer, p2.framebuffer);
        audio_update(&audio, &p1);
    }

    if (pad1) SDL_GameControllerClose(pad1);
    if (pad2) SDL_GameControllerClose(pad2);
    audio_destroy(&audio);
    renderer_destroy(&renderer);
    emulator_destroy(&p1);
    emulator_destroy(&p2);

    return 0;
}
