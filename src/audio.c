#include "audio.h"
#include "emulator.h"
#include <mgba/core/core.h>
#include <mgba/core/blip_buf.h>
#include <stdio.h>
#include <string.h>

bool audio_init(struct Audio *a, struct Emulator *emu_p1) {
    memset(a, 0, sizeof(*a));

    if (SDL_Init(SDL_INIT_AUDIO) < 0) {
        fprintf(stderr, "audio: SDL_Init: %s\n", SDL_GetError());
        return false;
    }

    emu_p1->core->setAudioBufferSize(emu_p1->core, AUDIO_BUFFER_SIZE);

    SDL_AudioSpec want = {
        .freq     = AUDIO_SAMPLE_RATE,
        .format   = AUDIO_S16SYS,
        .channels = 2,
        .samples  = AUDIO_BUFFER_SIZE,
        .callback = NULL,
    };
    SDL_AudioSpec have;
    a->device = SDL_OpenAudioDevice(NULL, 0, &want, &have, 0);
    if (!a->device) {
        fprintf(stderr, "audio: SDL_OpenAudioDevice: %s\n", SDL_GetError());
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
        return false;
    }

    SDL_PauseAudioDevice(a->device, 0);
    return true;
}

void audio_update(struct Audio *a, struct Emulator *emu_p1) {
    if (!a->device || !emu_p1->core) return;

    struct blip_t *bl = emu_p1->core->getAudioChannel(emu_p1->core, 0);
    struct blip_t *br = emu_p1->core->getAudioChannel(emu_p1->core, 1);

    int avail = blip_samples_avail(bl);
    if (avail <= 0) return;

    int count = avail < AUDIO_BUFFER_SIZE ? avail : AUDIO_BUFFER_SIZE;

    static int16_t buf_l[AUDIO_BUFFER_SIZE];
    static int16_t buf_r[AUDIO_BUFFER_SIZE];
    static int16_t interleaved[AUDIO_BUFFER_SIZE * 2];

    blip_read_samples(bl, buf_l, count, 0);
    blip_read_samples(br, buf_r, count, 0);

    for (int i = 0; i < count; i++) {
        interleaved[i * 2]     = buf_l[i];
        interleaved[i * 2 + 1] = buf_r[i];
    }

    SDL_QueueAudio(a->device, interleaved,
                   (uint32_t)(count * 2 * (int)sizeof(int16_t)));
}

void audio_destroy(struct Audio *a) {
    if (a->device) {
        SDL_CloseAudioDevice(a->device);
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
        a->device = 0;
    }
}
