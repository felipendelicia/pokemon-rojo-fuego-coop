#pragma once
#include <stdint.h>
#include <stdbool.h>

#define GBA_WIDTH  240
#define GBA_HEIGHT 160

/* GBA button bitmask (active-high, for mGBA setKeys) */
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
