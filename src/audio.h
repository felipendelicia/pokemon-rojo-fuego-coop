#pragma once
#include <SDL2/SDL.h>
#include <stdbool.h>

struct Emulator;

#define AUDIO_SAMPLE_RATE  32768
#define AUDIO_BUFFER_SIZE  1024

struct Audio {
    SDL_AudioDeviceID device;
};

bool audio_init(struct Audio *a, struct Emulator *emu_p1);
void audio_update(struct Audio *a, struct Emulator *emu_p1);
void audio_destroy(struct Audio *a);
