#ifndef FA18_WORLD_PLACEMENT_RECORDS_H
#define FA18_WORLD_PLACEMENT_RECORDS_H

/* Layouts of the placement cache and the model data it orders. */

#include "game/records.h"

/* One 24-byte placement-cache entry (CACHE / ALTERNATE_LIST at $C4F6CA, and
 * the primary and selected lists). x, y and z are the position; the
 * descriptor pointer is 24-bit, so the ordering pass keeps its relation to
 * the reference in the top two bits of the descriptor's high word. */
GAME_PACK_BEGIN
typedef struct GAME_PACKED PlacementEntry {
    uint16_t head; /* +00: the model index in the high byte, the flags in the low */
    uint32_t descriptor; /* +02: original-numbered descriptor address and relation flags, never a native pointer */
    int16_t x; /* +06 */
    int16_t y; /* +08 */
    int16_t z; /* +0A */
    uint32_t extra; /* +0C: the low half (+0E) is the cell */
    int16_t distance; /* +10 */
    uint8_t rate_countdown; /* +12 */
    uint8_t visit_counter; /* +13 */
    uint16_t previous_gate; /* +14: read and written in place (the previous result) */
    uint16_t unused_16; /* +16: the entry builder clears it; zero in every entry of a 3000-step demo, and nothing reads it */
} PlacementEntry;
/* C1E7xx/C1EAxx put relation flags in the address's high nibble, then clear
 * it with $0FFFFFFF. Native Fast RAM (e.g. $40000000) occupies those bits.
 * Preserve the original packed value; resolve only at descriptor consumers. */
static inline uint32_t placement_model_address(const ModelDescriptor *descriptor) {
    return 0xc00000u+(uint32_t)((const uint8_t *)descriptor-NATIVE_GAME_IMAGE_BYTES);
}
static inline ModelDescriptor *placement_model_descriptor(uint32_t packed) {
    return (ModelDescriptor *)(NATIVE_GAME_IMAGE_BYTES+((packed&0x0fffffffu)-0xc00000u));
}
GAME_RECORD_SIZE(PlacementEntry, 0x18);
GAME_FIELD_AT(PlacementEntry, head, head, 0x00);
GAME_FIELD_AT(PlacementEntry, descriptor, descriptor, 0x02);
GAME_FIELD_AT(PlacementEntry, x, x, 0x06);
GAME_FIELD_AT(PlacementEntry, y, y, 0x08);
GAME_FIELD_AT(PlacementEntry, z, z, 0x0A);
GAME_FIELD_AT(PlacementEntry, extra, extra, 0x0C);
GAME_FIELD_AT(PlacementEntry, distance, distance, 0x10);
GAME_FIELD_AT(PlacementEntry, rate_countdown, rate_countdown, 0x12);
GAME_FIELD_AT(PlacementEntry, visit_counter, visit_counter, 0x13);


/* A plane of a plane-list model: a point (x, z) and its normal. */
typedef struct GAME_PACKED PlacementPlane {
    int16_t x; /* +00 */
    uint8_t unused_02[2]; /* +02: the point's height; the plane test uses the candidate's height instead ($C1E81C) */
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
    uint16_t count; /* +00: the vertex count, as in the draw stream's indexed face */
    int16_t first; /* +02 */
    int16_t second; /* +04 */
    uint16_t third; /* +06 */
} IndexedFace;
GAME_RECORD_SIZE(IndexedFace, 0x08);
GAME_FIELD_AT(IndexedFace, count, count, 0x00);
GAME_FIELD_AT(IndexedFace, first, first, 0x02);
GAME_FIELD_AT(IndexedFace, second, second, 0x04);
GAME_FIELD_AT(IndexedFace, third, third, 0x06);

GAME_PACK_END
#endif
