#pragma once
#include <stdint.h>
#include <stdbool.h>

struct Emulator;

/* FireRed RAM addresses — confirmadas por memory scan */
#define FR_OBJECT_EVENTS_BASE  0x02036E38u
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

/* Map location leída del mismo ObjectEvent (no addresses separadas) */

/* Sprite of co-op partner: male hero sprite index */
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

/* Pokemon trade — FireRed USA v1.0 */
#define FR_PARTY_BASE         0x02024284u  /* gPlayerParty[0] */
#define FR_PARTY_POKEMON_SIZE 0x64u        /* sizeof(struct Pokemon) = 100 bytes */
#define FR_PARTY_COUNT_ADDR   0x02024029u  /* gPlayerPartyCount */

void sync_trade_pokemon(struct Emulator *emu_src,
                        struct Emulator *emu_dst,
                        int src_slot,
                        int dst_slot);

/* Memory scanner — para encontrar addresses correctas de cualquier versión del ROM */
void sync_scan_snapshot(const struct Emulator *emu); /* F1: captura estado */
void sync_scan_find(const struct Emulator *emu);     /* F2: encuentra qué cambió */
