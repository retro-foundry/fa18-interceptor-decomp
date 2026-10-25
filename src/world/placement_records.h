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
        /* The byte views of the word, in the order of its value (the 68000 stores the high byte first). */
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
        struct GAME_PACKED { uint8_t flags; uint8_t index; };
#else
        struct GAME_PACKED { uint8_t index; uint8_t flags; };
#endif
    };
    union GAME_PACKED {
        uint32_t descriptor;   /* the model descriptor's address; the ordering pass keeps relation flags in the top bits */
        /* The halves of that long: `relation` is the high half. */
        struct GAME_PACKED {
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
            uint16_t descriptor_low; uint16_t relation;
#else
            uint16_t relation; uint16_t descriptor_low;
#endif
        };
    } u02; /* +02 */
    int16_t x; /* +06 */
    int16_t y; /* +08 */
    int16_t z; /* +0A */
    union GAME_PACKED {
        uint32_t extra;
        struct GAME_PACKED {   /* the halves of that long, in the order of its value */
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
            uint16_t cell;
            uint8_t unknown_0C[2];
#else
            uint8_t unknown_0C[2];
            uint16_t cell;
#endif
        } s0C;
    } u0C; /* +0C */
    int16_t distance; /* +10 */
    uint8_t rate_countdown; /* +12 */
    uint8_t visit_counter; /* +13 */
    union GAME_PACKED {
        uint32_t l14; /* +14 */
        /* The word at +14 is read and written in place (the previous result), so its member keeps memory order. */
        struct GAME_PACKED { uint16_t previous_gate; uint8_t unknown_16[2]; };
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
GAME_FIELD_AT(PlacementEntry, rate_countdown, rate_countdown, 0x12);
GAME_FIELD_AT(PlacementEntry, visit_counter, visit_counter, 0x13);
GAME_FIELD_AT(PlacementEntry, previous_gate, previous_gate, 0x14);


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
