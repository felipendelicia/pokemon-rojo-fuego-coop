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
