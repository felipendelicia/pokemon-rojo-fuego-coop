#include "emulator.h"
#include <mgba/core/core.h>
#include <mgba/core/config.h>
#include <mgba-util/vfs.h>
#include <string.h>
#include <stdio.h>
#include <fcntl.h>

bool emulator_init(struct Emulator *emu,
                   const char *rom_path,
                   const char *save_path)
{
    memset(emu, 0, sizeof(*emu));
    int n = snprintf(emu->save_path, sizeof(emu->save_path), "%s", save_path);
    if (n < 0 || n >= (int)sizeof(emu->save_path)) {
        fprintf(stderr, "emulator: save_path too long\n");
        return false;
    }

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
    emu->core->setVideoBuffer(emu->core, (color_t *)emu->framebuffer, GBA_WIDTH);
    emu->core->reset(emu->core);

    return true;
}

void emulator_tick(struct Emulator *emu) {
    if (!emu->core) return;
    emu->core->runFrame(emu->core);
}

void emulator_set_input(struct Emulator *emu, uint32_t keys) {
    if (!emu->core) return;
    emu->core->setKeys(emu->core, keys);
}

uint8_t emulator_read8(const struct Emulator *emu, uint32_t addr) {
    if (!emu->core) return 0;
    return (uint8_t)emu->core->rawRead8(emu->core, addr, -1);
}

uint16_t emulator_read16(const struct Emulator *emu, uint32_t addr) {
    if (!emu->core) return 0;
    return (uint16_t)emu->core->rawRead16(emu->core, addr, -1);
}

uint32_t emulator_read32(const struct Emulator *emu, uint32_t addr) {
    if (!emu->core) return 0;
    return emu->core->rawRead32(emu->core, addr, -1);
}

void emulator_write8(struct Emulator *emu, uint32_t addr, uint8_t val) {
    if (!emu->core) return;
    emu->core->rawWrite8(emu->core, addr, -1, val);
}

void emulator_write16(struct Emulator *emu, uint32_t addr, uint16_t val) {
    if (!emu->core) return;
    emu->core->rawWrite16(emu->core, addr, -1, val);
}

void emulator_write32(struct Emulator *emu, uint32_t addr, uint32_t val) {
    if (!emu->core) return;
    emu->core->rawWrite32(emu->core, addr, -1, val);
}

void emulator_destroy(struct Emulator *emu) {
    if (!emu->core) return;
    mCoreConfigDeinit(&emu->core->config);
    /* mGBA flushes the save through the VFile mapped in loadSave on deinit */
    emu->core->deinit(emu->core);
    emu->core = NULL;
}
