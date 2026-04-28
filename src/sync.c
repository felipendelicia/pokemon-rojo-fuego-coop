#include "sync.h"
#include "emulator.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

/* EWRAM: 0x02000000 - 0x0203FFFF (256 KB) */
#define EWRAM_START 0x02000000u
#define EWRAM_SIZE  0x00040000u  /* 256 KB */

static uint16_t scan_snapshot[EWRAM_SIZE / 2];  /* snapshot de todos los uint16 de EWRAM */
static int      scan_has_snapshot = 0;

static uint32_t oe_base(int slot) {
    return FR_OBJECT_EVENTS_BASE + (uint32_t)slot * FR_OBJECT_EVENT_SIZE;
}

void sync_read_player(const struct Emulator *emu, PlayerState *out) {
    uint32_t b     = oe_base(FR_PLAYER_SLOT);
    out->x         = (int16_t)emulator_read16(emu, b + OE_CURRENT_X);
    out->y         = (int16_t)emulator_read16(emu, b + OE_CURRENT_Y);
    out->map_group = emulator_read8(emu, b + OE_MAP_GROUP);
    out->map_num   = emulator_read8(emu, b + OE_MAP_NUM);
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

void sync_scan_snapshot(const struct Emulator *emu) {
    fprintf(stderr, "[SCAN] Capturando snapshot de EWRAM...\n");
    for (uint32_t i = 0; i < EWRAM_SIZE / 2; i++)
        scan_snapshot[i] = (uint16_t)emulator_read16(emu, EWRAM_START + i * 2);
    scan_has_snapshot = 1;
    fprintf(stderr, "[SCAN] Listo. Mové al jugador UN paso y presioná F2.\n");
}

void sync_scan_find(const struct Emulator *emu) {
    if (!scan_has_snapshot) {
        fprintf(stderr, "[SCAN] Primero presioná F1 para capturar snapshot.\n");
        return;
    }
    fprintf(stderr, "[SCAN] Buscando coordenadas que cambiaron en ±1...\n");

    int found = 0;
    for (uint32_t i = 0; i < EWRAM_SIZE / 2 - 1; i++) {
        uint16_t prev_x = scan_snapshot[i];
        uint16_t curr_x = (uint16_t)emulator_read16(emu, EWRAM_START + i * 2);
        int16_t  dx     = (int16_t)(curr_x - prev_x);

        if (dx != 1 && dx != -1) continue;  /* solo cambios de ±1 (un paso) */

        /* el valor actual debe ser razonable como coordenada (0-100) */
        int16_t cx = (int16_t)curr_x;
        if (cx < 0 || cx > 100) continue;

        /* el valor anterior también razonable */
        int16_t px = (int16_t)prev_x;
        if (px < 0 || px > 100) continue;

        /* ver si la dirección adyacente +2 también tiene valor razonable (posible Y) */
        uint16_t cy_raw = (uint16_t)emulator_read16(emu, EWRAM_START + i * 2 + 2);
        int16_t  cy     = (int16_t)cy_raw;

        fprintf(stderr, "[SCAN] Candidato: addr=0x%08X  x_prev=%d x_curr=%d  y_adj=%d\n",
                EWRAM_START + i * 2, px, cx, cy);
        found++;
        if (found >= 20) {
            fprintf(stderr, "[SCAN] (mostrando primeros 20, hay más)\n");
            break;
        }
    }
    if (!found)
        fprintf(stderr, "[SCAN] No se encontraron candidatos. "
                "Asegurate de haber movido exactamente 1 paso.\n");
}

void sync_trade_pokemon(struct Emulator *emu_src,
                        struct Emulator *emu_dst,
                        int src_slot,
                        int dst_slot)
{
    uint32_t src_base = FR_PARTY_BASE + (uint32_t)src_slot * FR_PARTY_POKEMON_SIZE;
    uint32_t dst_base = FR_PARTY_BASE + (uint32_t)dst_slot * FR_PARTY_POKEMON_SIZE;

    uint8_t buf_src[FR_PARTY_POKEMON_SIZE];
    uint8_t buf_dst[FR_PARTY_POKEMON_SIZE];

    for (uint32_t i = 0; i < FR_PARTY_POKEMON_SIZE; i++)
        buf_src[i] = emulator_read8(emu_src, src_base + i);

    for (uint32_t i = 0; i < FR_PARTY_POKEMON_SIZE; i++)
        buf_dst[i] = emulator_read8(emu_dst, dst_base + i);

    for (uint32_t i = 0; i < FR_PARTY_POKEMON_SIZE; i++)
        emulator_write8(emu_src, src_base + i, buf_dst[i]);

    for (uint32_t i = 0; i < FR_PARTY_POKEMON_SIZE; i++)
        emulator_write8(emu_dst, dst_base + i, buf_src[i]);
}
