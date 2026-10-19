#ifndef FA18_WORLD_PLACEMENT_RECORDS_H
#define FA18_WORLD_PLACEMENT_RECORDS_H

/* Layouts of the placement cache and the model data it orders. */

#include "game/record.h"

/* One 24-byte placement-cache entry (CACHE / ALTERNATE_LIST at $C4F6CA, and
 * the primary and selected lists). x, y and z are the position; the
 * descriptor pointer is 24-bit, so the ordering pass keeps its relation to
 * the reference in the top two bits of the descriptor's high word. */
typedef struct GAME_PACKED PlacementEntry {
    union GAME_PACKED {
        uint16_t head; /* +00: the model index in the high byte, the flags in the low */
        struct GAME_PACKED { uint8_t index; uint8_t flags; };
    };
    union GAME_PACKED {
        uint32_t descriptor;
        uint16_t relation;
    } u02; /* +02 */
    int16_t x; /* +06 */
    int16_t y; /* +08 */
    int16_t z; /* +0A */
    union GAME_PACKED {
        uint32_t extra;
        struct GAME_PACKED {
            uint8_t unknown_0C[2];
            uint16_t cell;
        } s0C;
    } u0C; /* +0C */
    int16_t distance; /* +10 */
    uint8_t f12; /* +12 */
    uint8_t f13; /* +13 */
    union GAME_PACKED {
        uint32_t l14; /* +14 */
        struct GAME_PACKED { uint16_t f14; uint8_t unknown_16[2]; };
    };
} PlacementEntry;
GAME_RECORD_SIZE(PlacementEntry, 0x18);
GAME_FIELD_AT(PlacementEntry, head, head, 0x00);
GAME_FIELD_AT(PlacementEntry, descriptor, u02.descriptor, 0x02);
GAME_FIELD_AT(PlacementEntry, relation, u02.relation, 0x02);
GAME_FIELD_AT(PlacementEntry, x, x, 0x06);
GAME_FIELD_AT(PlacementEntry, y, y, 0x08);
GAME_FIELD_AT(PlacementEntry, z, z, 0x0A);
GAME_FIELD_AT(PlacementEntry, extra, u0C.extra, 0x0C);
GAME_FIELD_AT(PlacementEntry, cell, u0C.s0C.cell, 0x0E);
GAME_FIELD_AT(PlacementEntry, distance, distance, 0x10);
GAME_FIELD_AT(PlacementEntry, f12, f12, 0x12);
GAME_FIELD_AT(PlacementEntry, f13, f13, 0x13);
GAME_FIELD_AT(PlacementEntry, f14, f14, 0x14);

/* A model descriptor: a pointer to the model's data (its header word picks
 * the attribute table) and its face list. */
typedef struct GAME_PACKED ModelDescriptor {
    union GAME_PACKED {
        uint32_t f00l;
        int16_t f00w;
    } u00; /* +00 */
    uint32_t data; /* +04 */
    uint32_t f08; /* +08 */
    uint32_t f0C; /* +0C */
    uint32_t faces; /* +10 */
} ModelDescriptor;
GAME_RECORD_SIZE(ModelDescriptor, 0x14);
GAME_FIELD_AT(ModelDescriptor, f00l, u00.f00l, 0x00);
GAME_FIELD_AT(ModelDescriptor, f00w, u00.f00w, 0x00);
GAME_FIELD_AT(ModelDescriptor, data, data, 0x04);
GAME_FIELD_AT(ModelDescriptor, f08, f08, 0x08);
GAME_FIELD_AT(ModelDescriptor, f0C, f0C, 0x0C);
GAME_FIELD_AT(ModelDescriptor, faces, faces, 0x10);

/* A plane of a plane-list model: a point (x, z) and its normal. */
typedef struct GAME_PACKED PlacementPlane {
    int16_t x; /* +00 */
    uint8_t unknown_02[2];
    int16_t z; /* +04 */
    int16_t normal_x; /* +06 */
    int16_t normal_y; /* +08 */
    int16_t normal_z; /* +0A */
} PlacementPlane;
GAME_RECORD_SIZE(PlacementPlane, 0x0C);
GAME_FIELD_AT(PlacementPlane, x, x, 0x00);
GAME_FIELD_AT(PlacementPlane, z, z, 0x04);
GAME_FIELD_AT(PlacementPlane, normal_x, normal_x, 0x06);
GAME_FIELD_AT(PlacementPlane, normal_y, normal_y, 0x08);
GAME_FIELD_AT(PlacementPlane, normal_z, normal_z, 0x0A);

/* A triangle of an indexed model: three vertex offsets from the point table. */
typedef struct GAME_PACKED IndexedFace {
    uint8_t unknown_00[2];
    int16_t first; /* +02 */
    int16_t second; /* +04 */
    uint16_t third; /* +06 */
} IndexedFace;
GAME_RECORD_SIZE(IndexedFace, 0x08);
GAME_FIELD_AT(IndexedFace, first, first, 0x02);
GAME_FIELD_AT(IndexedFace, second, second, 0x04);
GAME_FIELD_AT(IndexedFace, third, third, 0x06);

#endif
