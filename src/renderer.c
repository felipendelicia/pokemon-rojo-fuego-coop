#include "renderer.h"
#include "emulator.h"
#include <stdio.h>
#include <string.h>

bool renderer_init(struct Renderer *r) {
    memset(r, 0, sizeof(*r));

    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        fprintf(stderr, "renderer: SDL_Init: %s\n", SDL_GetError());
        return false;
    }

    r->window = SDL_CreateWindow(
        "Pokemon Fire Red Co-op",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        WINDOW_WIDTH, WINDOW_HEIGHT,
        SDL_WINDOW_SHOWN
    );
    if (!r->window) {
        fprintf(stderr, "renderer: SDL_CreateWindow: %s\n", SDL_GetError());
        goto fail_window;
    }

    r->sdl = SDL_CreateRenderer(r->window, -1,
        SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!r->sdl) {
        fprintf(stderr, "renderer: SDL_CreateRenderer: %s\n", SDL_GetError());
        goto fail_renderer;
    }

    r->tex_p1 = SDL_CreateTexture(r->sdl,
        SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING,
        GBA_WIDTH, GBA_HEIGHT);
    if (!r->tex_p1) {
        fprintf(stderr, "renderer: SDL_CreateTexture p1: %s\n", SDL_GetError());
        goto fail_tex;
    }

    r->tex_p2 = SDL_CreateTexture(r->sdl,
        SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING,
        GBA_WIDTH, GBA_HEIGHT);
    if (!r->tex_p2) {
        fprintf(stderr, "renderer: SDL_CreateTexture p2: %s\n", SDL_GetError());
        goto fail_tex;
    }

    return true;

fail_tex:
    if (r->tex_p1) { SDL_DestroyTexture(r->tex_p1); r->tex_p1 = NULL; }
    SDL_DestroyRenderer(r->sdl);
    r->sdl = NULL;
fail_renderer:
    SDL_DestroyWindow(r->window);
    r->window = NULL;
fail_window:
    SDL_QuitSubSystem(SDL_INIT_VIDEO);
    return false;
}

void renderer_present(struct Renderer *r,
                      const uint32_t *fb_p1,
                      const uint32_t *fb_p2)
{
    SDL_UpdateTexture(r->tex_p1, NULL, fb_p1, GBA_WIDTH * (int)sizeof(uint32_t));
    SDL_UpdateTexture(r->tex_p2, NULL, fb_p2, GBA_WIDTH * (int)sizeof(uint32_t));

    SDL_SetRenderDrawColor(r->sdl, 0, 0, 0, 255);
    SDL_RenderClear(r->sdl);

    SDL_Rect dst_p1 = { 0,           0, PANEL_WIDTH, PANEL_HEIGHT };
    SDL_Rect dst_p2 = { PANEL_WIDTH, 0, PANEL_WIDTH, PANEL_HEIGHT };

    SDL_RenderCopy(r->sdl, r->tex_p1, NULL, &dst_p1);
    SDL_RenderCopy(r->sdl, r->tex_p2, NULL, &dst_p2);

    SDL_SetRenderDrawColor(r->sdl, 255, 255, 255, 255);
    SDL_RenderDrawLine(r->sdl, PANEL_WIDTH,     0, PANEL_WIDTH,     PANEL_HEIGHT);
    SDL_RenderDrawLine(r->sdl, PANEL_WIDTH + 1, 0, PANEL_WIDTH + 1, PANEL_HEIGHT);

    SDL_RenderPresent(r->sdl);
}

void renderer_destroy(struct Renderer *r) {
    if (r->tex_p1) SDL_DestroyTexture(r->tex_p1);
    if (r->tex_p2) SDL_DestroyTexture(r->tex_p2);
    if (r->sdl)    SDL_DestroyRenderer(r->sdl);
    if (r->window) SDL_DestroyWindow(r->window);
    SDL_QuitSubSystem(SDL_INIT_VIDEO);
}
