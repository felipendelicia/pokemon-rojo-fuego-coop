#pragma once
#include <SDL2/SDL.h>
#include <stdint.h>
#include <stdbool.h>

#define WINDOW_WIDTH  960
#define WINDOW_HEIGHT 320
#define PANEL_WIDTH   480
#define PANEL_HEIGHT  320

struct Renderer {
    SDL_Window   *window;
    SDL_Renderer *sdl;
    SDL_Texture  *tex_p1;
    SDL_Texture  *tex_p2;
};

bool renderer_init(struct Renderer *r);
void renderer_present(struct Renderer *r,
                      const uint32_t *fb_p1,
                      const uint32_t *fb_p2);
void renderer_destroy(struct Renderer *r);
