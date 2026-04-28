# Pokemon Fire Red Co-op Split-Screen Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Port nativo de Pokemon Fire Red para Linux con split-screen cooperativo usando libmgba + SDL2.

**Architecture:** Dos instancias independientes de mGBA corren el mismo ROM. Un Sync Layer lee/escribe GBA RAM cada frame para hacer visible el otro jugador como sprite NPC. SDL2 renderiza ambos framebuffers lado a lado en una ventana 960×320.

**Tech Stack:** C11, libmgba, SDL2, CMake 3.16+

---

## Estructura de archivos

```
pokemon-rojo-fuego-remastered/
├── CMakeLists.txt
├── config.ini.example
├── src/
│   ├── main.c           — game loop principal
│   ├── emulator.h/.c    — wrapper de una instancia mGBA
│   ├── renderer.h/.c    — ventana SDL2 + split-screen
│   ├── input.h/.c       — mapeo teclas/gamepad → botones GBA
│   ├── audio.h/.c       — audio SDL2 (P1 únicamente en MVP)
│   └── sync.h/.c        — Sync Layer: leer/inyectar estado GBA RAM
└── tests/
    ├── CMakeLists.txt
    ├── test_input.c     — unit tests de mapeo de teclas
    └── test_sync.c      — unit tests del Sync Layer
```

---

## Task 1: Build System + Proyecto Scaffold

**Files:**
- Create: `CMakeLists.txt`
- Create: `tests/CMakeLists.txt`
- Create: `src/main.c` (stub)

- [ ] **Step 1: Instalar dependencias del sistema**

```bash
sudo apt-get install -y \
  cmake build-essential \
  libsdl2-dev \
  libmgba-dev \
  pkg-config
```

Si `libmgba-dev` no está disponible en tu distro, compilar mGBA desde fuente:

```bash
git clone https://github.com/mgba-emu/mgba.git
cd mgba && mkdir build && cd build
cmake .. -DBUILD_SDL=OFF -DBUILD_QT=OFF -DBUILD_LIBRETRO=OFF \
         -DBUILD_SHARED=ON -DCMAKE_BUILD_TYPE=Release
make -j$(nproc)
sudo make install
sudo ldconfig
```

- [ ] **Step 2: Crear `CMakeLists.txt`**

```cmake
cmake_minimum_required(VERSION 3.16)
project(pokemon-coop C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

find_package(PkgConfig REQUIRED)
find_package(SDL2 REQUIRED)

pkg_check_modules(MGBA mgba)
if(NOT MGBA_FOUND)
    find_library(MGBA_LIBRARIES NAMES mgba
        PATHS /usr/lib /usr/local/lib)
    find_path(MGBA_INCLUDE_DIRS mgba/core/core.h
        PATHS /usr/include /usr/local/include)
    if(NOT MGBA_LIBRARIES OR NOT MGBA_INCLUDE_DIRS)
        message(FATAL_ERROR
            "libmgba not found. Install libmgba-dev or build mGBA from source.")
    endif()
endif()

add_executable(pokemon-coop
    src/main.c
    src/emulator.c
    src/renderer.c
    src/input.c
    src/audio.c
    src/sync.c
)

target_include_directories(pokemon-coop PRIVATE
    ${SDL2_INCLUDE_DIRS}
    ${MGBA_INCLUDE_DIRS}
    src
)

target_link_libraries(pokemon-coop PRIVATE
    ${SDL2_LIBRARIES}
    ${MGBA_LIBRARIES}
    m
)

enable_testing()
add_subdirectory(tests)
```

- [ ] **Step 3: Crear `src/main.c` stub**

```c
#include <stdio.h>

int main(int argc, char *argv[]) {
    (void)argc; (void)argv;
    printf("pokemon-coop OK\n");
    return 0;
}
```

- [ ] **Step 4: Crear `tests/CMakeLists.txt`**

```cmake
find_package(SDL2 REQUIRED)
pkg_check_modules(MGBA mgba)
if(NOT MGBA_FOUND)
    find_library(MGBA_LIBRARIES NAMES mgba
        PATHS /usr/lib /usr/local/lib)
    find_path(MGBA_INCLUDE_DIRS mgba/core/core.h
        PATHS /usr/include /usr/local/include)
endif()

add_executable(test_input test_input.c ../src/input.c)
target_include_directories(test_input PRIVATE
    ${SDL2_INCLUDE_DIRS} ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(test_input PRIVATE ${SDL2_LIBRARIES})

add_executable(test_sync test_sync.c ../src/sync.c)
target_include_directories(test_sync PRIVATE
    ${SDL2_INCLUDE_DIRS} ${MGBA_INCLUDE_DIRS} ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(test_sync PRIVATE
    ${SDL2_LIBRARIES} ${MGBA_LIBRARIES})

add_test(NAME test_input COMMAND test_input)
add_test(NAME test_sync  COMMAND test_sync)
```

- [ ] **Step 5: Crear archivos fuente vacíos para que CMake compile**

```bash
touch src/emulator.c src/emulator.h
touch src/renderer.c src/renderer.h
touch src/input.c    src/input.h
touch src/audio.c    src/audio.h
touch src/sync.c     src/sync.h
touch tests/test_input.c
touch tests/test_sync.c
```

Contenido mínimo para cada .c vacío (repite en cada uno):
```c
/* placeholder */
```

Contenido mínimo para cada test:
```c
#include <stdio.h>
int main(void) { printf("placeholder\n"); return 0; }
```

- [ ] **Step 6: Verificar que CMake configura y compila**

```bash
mkdir -p build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Debug
make -j$(nproc)
```

Salida esperada: `[100%] Linking C executable pokemon-coop` sin errores.

- [ ] **Step 7: Commit**

```bash
git init
git add CMakeLists.txt tests/CMakeLists.txt src/ tests/
git commit -m "chore: project scaffold with CMake + libmgba + SDL2"
```

---

## Task 2: Emulator Wrapper

**Files:**
- Create: `src/emulator.h`
- Create: `src/emulator.c`

El wrapper encapsula una instancia de mGBA. Cada jugador tiene su propio `struct Emulator`.

- [ ] **Step 1: Escribir `src/emulator.h`**

```c
#pragma once
#include <stdint.h>
#include <stdbool.h>

#define GBA_WIDTH  240
#define GBA_HEIGHT 160

/* GBA button bitmask (active-high, para mGBA setKeys) */
#define GBA_A      (1u << 0)
#define GBA_B      (1u << 1)
#define GBA_SELECT (1u << 2)
#define GBA_START  (1u << 3)
#define GBA_RIGHT  (1u << 4)
#define GBA_LEFT   (1u << 5)
#define GBA_UP     (1u << 6)
#define GBA_DOWN   (1u << 7)
#define GBA_R      (1u << 8)
#define GBA_L      (1u << 9)

struct mCore; /* forward declaration */

struct Emulator {
    struct mCore *core;
    uint32_t      framebuffer[GBA_WIDTH * GBA_HEIGHT]; /* ARGB8888 */
    char          save_path[256];
};

bool     emulator_init(struct Emulator *emu,
                       const char *rom_path,
                       const char *save_path);
void     emulator_tick(struct Emulator *emu);
void     emulator_set_input(struct Emulator *emu, uint32_t keys);
uint8_t  emulator_read8(const struct Emulator *emu, uint32_t addr);
uint16_t emulator_read16(const struct Emulator *emu, uint32_t addr);
uint32_t emulator_read32(const struct Emulator *emu, uint32_t addr);
void     emulator_write8(struct Emulator *emu, uint32_t addr, uint8_t val);
void     emulator_write16(struct Emulator *emu, uint32_t addr, uint16_t val);
void     emulator_write32(struct Emulator *emu, uint32_t addr, uint32_t val);
void     emulator_destroy(struct Emulator *emu);
```

- [ ] **Step 2: Escribir `src/emulator.c`**

```c
#include "emulator.h"
#include <mgba/core/core.h>
#include <mgba/core/config.h>
#include <mgba-util/vfs.h>
#include <string.h>
#include <stdio.h>

bool emulator_init(struct Emulator *emu,
                   const char *rom_path,
                   const char *save_path)
{
    memset(emu, 0, sizeof(*emu));
    snprintf(emu->save_path, sizeof(emu->save_path), "%s", save_path);

    struct VFile *vf = VFileOpen(rom_path, O_RDONLY);
    if (!vf) {
        fprintf(stderr, "emulator: cannot open ROM: %s\n", rom_path);
        return false;
    }

    emu->core = mCoreFindVF(vf);
    if (!emu->core) {
        fprintf(stderr, "emulator: ROM format not recognized\n");
        vf->close(vf);
        return false;
    }

    emu->core->init(emu->core);
    emu->core->loadROM(emu->core, vf); /* vf ownership transferred */

    struct VFile *savevf = VFileOpen(save_path, O_RDWR | O_CREAT);
    if (savevf)
        emu->core->loadSave(emu->core, savevf); /* savevf ownership transferred */

    mCoreConfigInit(&emu->core->config, "pokemon-coop");
    emu->core->loadConfig(emu->core, &emu->core->config);
    emu->core->setVideoBuffer(emu->core, emu->framebuffer, GBA_WIDTH);
    emu->core->reset(emu->core);

    return true;
}

void emulator_tick(struct Emulator *emu) {
    emu->core->runFrame(emu->core);
}

void emulator_set_input(struct Emulator *emu, uint32_t keys) {
    emu->core->setKeys(emu->core, keys);
}

uint8_t emulator_read8(const struct Emulator *emu, uint32_t addr) {
    return (uint8_t)emu->core->rawRead8(emu->core, addr, -1);
}

uint16_t emulator_read16(const struct Emulator *emu, uint32_t addr) {
    return (uint16_t)emu->core->rawRead16(emu->core, addr, -1);
}

uint32_t emulator_read32(const struct Emulator *emu, uint32_t addr) {
    return emu->core->rawRead32(emu->core, addr, -1);
}

void emulator_write8(struct Emulator *emu, uint32_t addr, uint8_t val) {
    emu->core->rawWrite8(emu->core, addr, -1, val);
}

void emulator_write16(struct Emulator *emu, uint32_t addr, uint16_t val) {
    emu->core->rawWrite16(emu->core, addr, -1, val);
}

void emulator_write32(struct Emulator *emu, uint32_t addr, uint32_t val) {
    emu->core->rawWrite32(emu->core, addr, -1, val);
}

void emulator_destroy(struct Emulator *emu) {
    if (!emu->core) return;
    struct VFile *savevf = VFileOpen(emu->save_path, O_WRONLY | O_CREAT | O_TRUNC);
    if (savevf)
        emu->core->saveSave(emu->core, savevf);
    emu->core->deinit(emu->core);
    emu->core = NULL;
}
```

- [ ] **Step 3: Verificar que compila**

```bash
cd build && make pokemon-coop 2>&1 | head -30
```

Esperado: sin errores de compilación en emulator.c.

- [ ] **Step 4: Commit**

```bash
git add src/emulator.h src/emulator.c
git commit -m "feat: add mGBA emulator wrapper"
```

---

## Task 3: SDL2 Renderer

**Files:**
- Create: `src/renderer.h`
- Create: `src/renderer.c`

Renderiza los dos framebuffers GBA (240×160) escalados a 480×320 cada uno en una ventana 960×320.

- [ ] **Step 1: Escribir `src/renderer.h`**

```c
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
```

- [ ] **Step 2: Escribir `src/renderer.c`**

```c
#include "renderer.h"
#include "emulator.h" /* GBA_WIDTH, GBA_HEIGHT */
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
        return false;
    }

    r->sdl = SDL_CreateRenderer(r->window, -1,
        SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!r->sdl) {
        fprintf(stderr, "renderer: SDL_CreateRenderer: %s\n", SDL_GetError());
        return false;
    }

    r->tex_p1 = SDL_CreateTexture(r->sdl,
        SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING,
        GBA_WIDTH, GBA_HEIGHT);
    r->tex_p2 = SDL_CreateTexture(r->sdl,
        SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING,
        GBA_WIDTH, GBA_HEIGHT);

    if (!r->tex_p1 || !r->tex_p2) {
        fprintf(stderr, "renderer: SDL_CreateTexture: %s\n", SDL_GetError());
        return false;
    }

    return true;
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

    /* divider blanco de 2px */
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
```

- [ ] **Step 3: Verificar que compila**

```bash
cd build && make pokemon-coop 2>&1 | grep -E "error:|warning:" | head -20
```

Esperado: sin errores.

- [ ] **Step 4: Commit**

```bash
git add src/renderer.h src/renderer.c
git commit -m "feat: add SDL2 split-screen renderer"
```

---

## Task 4: Input Handler

**Files:**
- Create: `src/input.h`
- Create: `src/input.c`
- Modify: `tests/test_input.c`

Mapea teclas SDL a botones GBA para P1 y P2. Diseñado para no tener conflictos entre jugadores en el mismo teclado.

Layout:
- P1: Flechas=mov, Z=A, X=B, Enter=Start, Backspace=Select, Q=L, E=R
- P2: WASD=mov, G=A, H=B, T=Start, Y=Select, F=L, V=R

- [ ] **Step 1: Escribir `tests/test_input.c`**

```c
#include <assert.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <SDL2/SDL.h>
#include "input.h"

int main(void) {
    uint8_t kb[SDL_NUM_SCANCODES];

    /* P1: Z → GBA_A */
    memset(kb, 0, sizeof(kb));
    kb[SDL_SCANCODE_Z] = 1;
    assert(input_get_keys(PLAYER_1, kb, NULL) & GBA_A);

    /* P1: flecha arriba → GBA_UP */
    memset(kb, 0, sizeof(kb));
    kb[SDL_SCANCODE_UP] = 1;
    assert(input_get_keys(PLAYER_1, kb, NULL) & GBA_UP);

    /* P2: W → GBA_UP */
    memset(kb, 0, sizeof(kb));
    kb[SDL_SCANCODE_W] = 1;
    assert(input_get_keys(PLAYER_2, kb, NULL) & GBA_UP);

    /* P2: G → GBA_A */
    memset(kb, 0, sizeof(kb));
    kb[SDL_SCANCODE_G] = 1;
    assert(input_get_keys(PLAYER_2, kb, NULL) & GBA_A);

    /* Sin teclas → 0 */
    memset(kb, 0, sizeof(kb));
    assert(input_get_keys(PLAYER_1, kb, NULL) == 0);
    assert(input_get_keys(PLAYER_2, kb, NULL) == 0);

    printf("test_input: all passed\n");
    return 0;
}
```

- [ ] **Step 2: Ejecutar test para verificar que falla (input.h no existe aún)**

```bash
cd build && make test_input 2>&1 | tail -5
```

Esperado: error de compilación "input.h: No such file or directory".

- [ ] **Step 3: Escribir `src/input.h`**

```c
#pragma once
#include <SDL2/SDL.h>
#include <stdint.h>
#include "emulator.h" /* GBA_A, GBA_B, ... */

typedef enum { PLAYER_1 = 0, PLAYER_2 = 1 } PlayerIndex;

uint32_t input_get_keys(PlayerIndex player,
                        const uint8_t *keyboard_state,
                        SDL_GameController *gamepad);
```

- [ ] **Step 4: Escribir `src/input.c`**

```c
#include "input.h"

uint32_t input_get_keys(PlayerIndex player,
                        const uint8_t *kb,
                        SDL_GameController *pad)
{
    uint32_t keys = 0;

    if (player == PLAYER_1) {
        if (kb[SDL_SCANCODE_Z])          keys |= GBA_A;
        if (kb[SDL_SCANCODE_X])          keys |= GBA_B;
        if (kb[SDL_SCANCODE_BACKSPACE])  keys |= GBA_SELECT;
        if (kb[SDL_SCANCODE_RETURN])     keys |= GBA_START;
        if (kb[SDL_SCANCODE_RIGHT])      keys |= GBA_RIGHT;
        if (kb[SDL_SCANCODE_LEFT])       keys |= GBA_LEFT;
        if (kb[SDL_SCANCODE_UP])         keys |= GBA_UP;
        if (kb[SDL_SCANCODE_DOWN])       keys |= GBA_DOWN;
        if (kb[SDL_SCANCODE_E])          keys |= GBA_R;
        if (kb[SDL_SCANCODE_Q])          keys |= GBA_L;
    } else {
        if (kb[SDL_SCANCODE_G])          keys |= GBA_A;
        if (kb[SDL_SCANCODE_H])          keys |= GBA_B;
        if (kb[SDL_SCANCODE_Y])          keys |= GBA_SELECT;
        if (kb[SDL_SCANCODE_T])          keys |= GBA_START;
        if (kb[SDL_SCANCODE_D])          keys |= GBA_RIGHT;
        if (kb[SDL_SCANCODE_A])          keys |= GBA_LEFT;
        if (kb[SDL_SCANCODE_W])          keys |= GBA_UP;
        if (kb[SDL_SCANCODE_S])          keys |= GBA_DOWN;
        if (kb[SDL_SCANCODE_V])          keys |= GBA_R;
        if (kb[SDL_SCANCODE_F])          keys |= GBA_L;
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
```

- [ ] **Step 5: Ejecutar test y verificar que pasa**

```bash
cd build && make test_input && ctest -R test_input -V
```

Esperado:
```
test_input: all passed
1/1 Test #1: test_input .........   Passed
```

- [ ] **Step 6: Commit**

```bash
git add src/input.h src/input.c tests/test_input.c
git commit -m "feat: add input handler with P1/P2 keyboard + gamepad mapping"
```

---

## Task 5: Audio

**Files:**
- Create: `src/audio.h`
- Create: `src/audio.c`

Solo P1 produce audio en MVP. Usa `SDL_QueueAudio` con samples de mGBA's `blip_buf`.

- [ ] **Step 1: Escribir `src/audio.h`**

```c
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
```

- [ ] **Step 2: Escribir `src/audio.c`**

```c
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
        return false;
    }

    SDL_PauseAudioDevice(a->device, 0);
    return true;
}

void audio_update(struct Audio *a, struct Emulator *emu_p1) {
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
```

- [ ] **Step 3: Verificar que compila**

```bash
cd build && make pokemon-coop 2>&1 | grep -E "error:" | head -10
```

Esperado: sin errores.

- [ ] **Step 4: Commit**

```bash
git add src/audio.h src/audio.c
git commit -m "feat: add SDL2 audio for P1 (muted P2 in MVP)"
```

---

## Task 6: Main Game Loop

**Files:**
- Modify: `src/main.c`

Conecta todos los módulos en el loop principal.

- [ ] **Step 1: Reemplazar `src/main.c` con el loop completo**

```c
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
    if (!emulator_init(&p2, rom, "save_p2.sav")) return 1;

    struct Renderer renderer;
    if (!renderer_init(&renderer)) return 1;

    struct Audio audio;
    if (!audio_init(&audio, &p1)) return 1;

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
```

- [ ] **Step 2: Crear `src/sync.h` stub (necesario para compilar)**

Si `src/sync.h` aún está vacío, agregar:

```c
#pragma once
struct Emulator;
void sync_update(struct Emulator *emu_p1, struct Emulator *emu_p2);
```

Y `src/sync.c` stub:

```c
#include "sync.h"
void sync_update(struct Emulator *emu_p1, struct Emulator *emu_p2) {
    (void)emu_p1; (void)emu_p2;
}
```

- [ ] **Step 3: Compilar y smoke-test con el ROM**

```bash
cd build && make -j$(nproc)
./pokemon-coop /ruta/a/firered.gba
```

Esperado: ventana 960×320 con Fire Red corriendo en split-screen (mismo estado en ambos paneles). ESC cierra.

- [ ] **Step 4: Commit**

```bash
git add src/main.c src/sync.h src/sync.c
git commit -m "feat: main game loop — dual mGBA instances in split-screen"
```

---

## Task 7: Sync Layer — Leer Posición del Jugador

**Files:**
- Modify: `src/sync.h`
- Modify: `src/sync.c`
- Modify: `tests/test_sync.c`

Lee posición y mapa de cada jugador desde la RAM de FireRed.

**Addresses FireRed USA v1.0** (verificar contra `pret/pokefirered` `include/global.h` si hay dudas):

| Symbol | Address | Type |
|--------|---------|------|
| `gObjectEvents[0]` base | `0x02036E28` | — |
| Player current X | `0x02036E38` | s16 |
| Player current Y | `0x02036E3A` | s16 |
| Map group (bank) | `0x02036DFC` | u8 |
| Map num (id) | `0x02036DFE` | u8 |

`gObjectEvents[15]` (slot co-op) = `0x02036E28 + 15 * 0x24` = `0x02037044`

- [ ] **Step 1: Escribir test en `tests/test_sync.c`**

Este test verifica que `sync_read_player` lee de las direcciones correctas usando un emulador mock. Como mock no es trivial sin refactoring, el test verifica las constantes de direcciones y el cálculo de `oe_addr`:

```c
#include <assert.h>
#include <stdio.h>
#include <stdint.h>
#include "sync.h"

/* Verifica que las constantes de address son correctas */
int main(void) {
    /* gObjectEvents[0] current X = base + 0x10 */
    assert(FR_OBJECT_EVENTS_BASE + OE_CURRENT_X == 0x02036E38u);

    /* gObjectEvents[0] current Y = base + 0x12 */
    assert(FR_OBJECT_EVENTS_BASE + OE_CURRENT_Y == 0x02036E3Au);

    /* gObjectEvents[15] base = gObjectEvents[0] base + 15*0x24 */
    uint32_t slot15 = FR_OBJECT_EVENTS_BASE + 15u * FR_OBJECT_EVENT_SIZE;
    assert(slot15 == 0x02037044u);

    printf("test_sync: all passed\n");
    return 0;
}
```

- [ ] **Step 2: Ejecutar test para verificar que falla (sync.h incompleto)**

```bash
cd build && make test_sync 2>&1 | tail -5
```

Esperado: error de compilación.

- [ ] **Step 3: Reemplazar `src/sync.h` completo**

```c
#pragma once
#include <stdint.h>
#include <stdbool.h>

struct Emulator;

/* FireRed USA v1.0 RAM addresses */
#define FR_OBJECT_EVENTS_BASE  0x02036E28u
#define FR_OBJECT_EVENT_SIZE   0x24u
#define FR_PLAYER_SLOT         0
#define FR_COOP_SLOT           15

/* ObjectEvent field offsets */
#define OE_FLAGS_0             0x00u  /* u32: bit0=active, bit16=isPlayer */
#define OE_SPRITE_ID           0x04u  /* u8  */
#define OE_GRAPHICS_ID         0x05u  /* u8  */
#define OE_MAP_NUM             0x09u  /* u8  */
#define OE_MAP_GROUP           0x0Au  /* u8  */
#define OE_CURRENT_X           0x10u  /* s16 */
#define OE_CURRENT_Y           0x12u  /* s16 */

/* Map location */
#define FR_MAP_GROUP_ADDR      0x02036DFCu  /* u8 */
#define FR_MAP_NUM_ADDR        0x02036DFEu  /* u8 */

/* Sprite del co-op partner: usa el sprite del héroe masculino (0x10) */
#define FR_P2_GRAPHICS_ID      0x10u

typedef struct {
    int16_t x;
    int16_t y;
    uint8_t map_group;
    uint8_t map_num;
} PlayerState;

void sync_read_player(const struct Emulator *emu, PlayerState *out);
void sync_inject_partner(struct Emulator *emu, const PlayerState *partner);
void sync_clear_partner(struct Emulator *emu);
void sync_update(struct Emulator *emu_p1, struct Emulator *emu_p2);
```

- [ ] **Step 4: Reemplazar `src/sync.c` completo**

```c
#include "sync.h"
#include "emulator.h"

static uint32_t oe_base(int slot) {
    return FR_OBJECT_EVENTS_BASE + (uint32_t)slot * FR_OBJECT_EVENT_SIZE;
}

void sync_read_player(const struct Emulator *emu, PlayerState *out) {
    uint32_t b     = oe_base(FR_PLAYER_SLOT);
    out->x         = (int16_t)emulator_read16(emu, b + OE_CURRENT_X);
    out->y         = (int16_t)emulator_read16(emu, b + OE_CURRENT_Y);
    out->map_group = emulator_read8(emu, FR_MAP_GROUP_ADDR);
    out->map_num   = emulator_read8(emu, FR_MAP_NUM_ADDR);
}

void sync_inject_partner(struct Emulator *emu, const PlayerState *partner) {
    uint32_t b = oe_base(FR_COOP_SLOT);

    uint32_t flags = emulator_read32(emu, b + OE_FLAGS_0);
    flags |=  (1u << 0);   /* active = 1 */
    flags &= ~(1u << 16);  /* isPlayer = 0 */
    emulator_write32(emu, b + OE_FLAGS_0, flags);

    emulator_write8( emu, b + OE_GRAPHICS_ID, FR_P2_GRAPHICS_ID);
    emulator_write16(emu, b + OE_CURRENT_X,   (uint16_t)partner->x);
    emulator_write16(emu, b + OE_CURRENT_Y,   (uint16_t)partner->y);
    emulator_write8( emu, b + OE_MAP_NUM,      partner->map_num);
    emulator_write8( emu, b + OE_MAP_GROUP,    partner->map_group);
}

void sync_clear_partner(struct Emulator *emu) {
    uint32_t b     = oe_base(FR_COOP_SLOT);
    uint32_t flags = emulator_read32(emu, b + OE_FLAGS_0);
    flags &= ~(1u << 0); /* active = 0 */
    emulator_write32(emu, b + OE_FLAGS_0, flags);
}

void sync_update(struct Emulator *emu_p1, struct Emulator *emu_p2) {
    PlayerState s1, s2;
    sync_read_player(emu_p1, &s1);
    sync_read_player(emu_p2, &s2);

    if (s1.map_group == s2.map_group && s1.map_num == s2.map_num) {
        sync_inject_partner(emu_p1, &s2);
        sync_inject_partner(emu_p2, &s1);
    } else {
        sync_clear_partner(emu_p1);
        sync_clear_partner(emu_p2);
    }
}
```

- [ ] **Step 5: Ejecutar tests**

```bash
cd build && make test_sync && ctest -R test_sync -V
```

Esperado:
```
test_sync: all passed
1/1 Test #2: test_sync ..........   Passed
```

- [ ] **Step 6: Smoke test en el juego**

```bash
cd build && ./pokemon-coop /ruta/a/firered.gba
```

Avanzar ambos jugadores al mismo mapa. Esperado: un sprite extra aparece en la posición del otro jugador.

> **Nota de debugging:** Si el sprite no aparece, las addresses pueden variar entre versiones del ROM. Usar mGBA con su debugger para verificar: `mGBA > Tools > Memory Viewer`, buscar el sprite del jugador en EWRAM.

- [ ] **Step 7: Commit**

```bash
git add src/sync.h src/sync.c tests/test_sync.c
git commit -m "feat: sync layer — player position injection as NPC sprite"
```

---

## Task 8: Pokemon Trade Directo

**Files:**
- Modify: `src/sync.h`
- Modify: `src/sync.c`

Intercambio de Pokemon entre instancias sin Cable Club. P1 presiona Tab para iniciar oferta; P2 presiona Tab para aceptar. Se intercambia el primer Pokemon del party.

**Addresses FireRed USA v1.0:**

| Symbol | Address | Notes |
|--------|---------|-------|
| `gPlayerParty[0]` base | `0x02024284` | Primer Pokemon del equipo, 100 bytes |
| `gPlayerPartyCount` | `0x02024029` | u8, cantidad de Pokemon en equipo |

Un Pokemon de party (`struct Pokemon`) tiene 100 bytes (0x64). Intercambiamos los primeros 100 bytes del slot 0 entre instancias.

- [ ] **Step 1: Agregar definiciones a `src/sync.h`**

Al final de sync.h, después de la declaración de `sync_update`, agregar:

```c
/* Pokemon trade */
#define FR_PARTY_BASE         0x02024284u  /* gPlayerParty[0] */
#define FR_PARTY_POKEMON_SIZE 0x64u        /* sizeof(struct Pokemon) */
#define FR_PARTY_COUNT_ADDR   0x02024029u  /* gPlayerPartyCount */

void sync_trade_pokemon(struct Emulator *emu_src,
                        struct Emulator *emu_dst,
                        int src_slot,
                        int dst_slot);
```

- [ ] **Step 2: Agregar `sync_trade_pokemon` a `src/sync.c`**

Al final de sync.c:

```c
void sync_trade_pokemon(struct Emulator *emu_src,
                        struct Emulator *emu_dst,
                        int src_slot,
                        int dst_slot)
{
    uint32_t src_base = FR_PARTY_BASE + (uint32_t)src_slot * FR_PARTY_POKEMON_SIZE;
    uint32_t dst_base = FR_PARTY_BASE + (uint32_t)dst_slot * FR_PARTY_POKEMON_SIZE;

    /* Leer 100 bytes del src, escribir en dst y viceversa (swap) */
    static uint8_t buf_src[FR_PARTY_POKEMON_SIZE];
    static uint8_t buf_dst[FR_PARTY_POKEMON_SIZE];

    for (uint32_t i = 0; i < FR_PARTY_POKEMON_SIZE; i++)
        buf_src[i] = emulator_read8(emu_src, src_base + i);

    for (uint32_t i = 0; i < FR_PARTY_POKEMON_SIZE; i++)
        buf_dst[i] = emulator_read8(emu_dst, dst_base + i);

    for (uint32_t i = 0; i < FR_PARTY_POKEMON_SIZE; i++)
        emulator_write8(emu_src, src_base + i, buf_dst[i]);

    for (uint32_t i = 0; i < FR_PARTY_POKEMON_SIZE; i++)
        emulator_write8(emu_dst, dst_base + i, buf_src[i]);
}
```

- [ ] **Step 3: Agregar tecla Tab al game loop en `src/main.c`**

En el bloque `SDL_PollEvent`, después del check de ESC, agregar:

```c
            if (ev.type == SDL_KEYDOWN &&
                ev.key.keysym.sym == SDLK_TAB) {
                /* Tab = intercambiar slot 0 entre P1 y P2 */
                sync_trade_pokemon(&p1, &p2, 0, 0);
                printf("Trade: Pokemon slot 0 swapped\n");
            }
```

- [ ] **Step 4: Compilar y probar**

```bash
cd build && make -j$(nproc) && ./pokemon-coop /ruta/a/firered.gba
```

Secuencia de prueba:
1. Iniciar una nueva partida en cada panel
2. Capturar un Pokemon en P1
3. Presionar Tab
4. Verificar que el Pokemon aparece en el equipo de P2

- [ ] **Step 5: Commit**

```bash
git add src/sync.h src/sync.c src/main.c
git commit -m "feat: direct pokemon trade via Tab key (slot 0 swap)"
```

---

## Checklist MVP Completo

- [ ] Dos instancias Fire Red corren en split-screen estable a 60fps
- [ ] Cada jugador tiene saves independientes (`save_p1.sav`, `save_p2.sav`)
- [ ] P1 y P2 se ven mutuamente como sprites cuando están en el mismo mapa
- [ ] Tab intercambia Pokemon slot 0 entre jugadores
- [ ] Audio de P1 funciona
- [ ] ESC cierra limpiamente guardando ambas partidas

---

## Troubleshooting Conocido

**mGBA no compila / libmgba no se encuentra:**
```bash
pkg-config --libs --cflags mgba
```
Si falla, reconstruir mGBA desde fuente con la guía del Task 1.

**Sprite del partner no aparece:**
Las addresses de `gObjectEvents` pueden diferir si el ROM no es USA v1.0. Verificar con mGBA debugger (Memory Viewer en EWRAM 0x02036E28).

**Audio con stuttering:**
Aumentar `AUDIO_BUFFER_SIZE` a 2048 en `src/audio.h`.

**El juego corre a más de 60fps:**
SDL_RENDERER_PRESENTVSYNC limita al refresh del monitor. Si el monitor es 144Hz, cambiar el renderer a software o agregar un SDL_Delay manual.
