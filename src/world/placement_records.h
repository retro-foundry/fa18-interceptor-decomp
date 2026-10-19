#ifndef FA18_WORLD_PLACEMENT_RECORDS_H
#define FA18_WORLD_PLACEMENT_RECORDS_H

/* Layouts of the placement cache and the model data it orders. */

#include "game/record.h"

/* One 24-byte placement-cache entry (CACHE / ALTERNATE_LIST at $C4F6CA, and
 * the primary and selected lists). x, y and z are the position; the
 * descriptor pointer is 24-bit, so the ordering pass keeps its relation to
 * the reference in the top two bits of the descriptor's high word. */
typedef struct GAME_PACKED PlacementEntry {
    uint16_t head; /* +00 */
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
    uint16_t f14; /* +14 */
    uint8_t unknown_16[2];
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
#define PlacementEntry_at_head(b) ((gaddr)(b))
#define PlacementEntry_get_head(b) rd_u16(PlacementEntry_at_head(b))
#define PlacementEntry_set_head(b, ...) wr_u16(PlacementEntry_at_head(b), __VA_ARGS__)
#define PlacementEntry_at_descriptor(b) ((gaddr)(b) + 0x02u)
#define PlacementEntry_get_descriptor(b) rd_u32(PlacementEntry_at_descriptor(b))
#define PlacementEntry_set_descriptor(b, ...) wr_u32(PlacementEntry_at_descriptor(b), __VA_ARGS__)
#define PlacementEntry_at_relation(b) ((gaddr)(b) + 0x02u)
#define PlacementEntry_get_relation(b) rd_u16(PlacementEntry_at_relation(b))
#define PlacementEntry_set_relation(b, ...) wr_u16(PlacementEntry_at_relation(b), __VA_ARGS__)
#define PlacementEntry_at_x(b) ((gaddr)(b) + 0x06u)
#define PlacementEntry_get_x(b) rd_s16(PlacementEntry_at_x(b))
#define PlacementEntry_set_x(b, ...) wr_s16(PlacementEntry_at_x(b), __VA_ARGS__)
#define PlacementEntry_at_y(b) ((gaddr)(b) + 0x08u)
#define PlacementEntry_get_y(b) rd_s16(PlacementEntry_at_y(b))
#define PlacementEntry_set_y(b, ...) wr_s16(PlacementEntry_at_y(b), __VA_ARGS__)
#define PlacementEntry_at_z(b) ((gaddr)(b) + 0x0Au)
#define PlacementEntry_get_z(b) rd_s16(PlacementEntry_at_z(b))
#define PlacementEntry_set_z(b, ...) wr_s16(PlacementEntry_at_z(b), __VA_ARGS__)
#define PlacementEntry_at_extra(b) ((gaddr)(b) + 0x0Cu)
#define PlacementEntry_get_extra(b) rd_u32(PlacementEntry_at_extra(b))
#define PlacementEntry_set_extra(b, ...) wr_u32(PlacementEntry_at_extra(b), __VA_ARGS__)
#define PlacementEntry_at_cell(b) ((gaddr)(b) + 0x0Eu)
#define PlacementEntry_get_cell(b) rd_u16(PlacementEntry_at_cell(b))
#define PlacementEntry_set_cell(b, ...) wr_u16(PlacementEntry_at_cell(b), __VA_ARGS__)
#define PlacementEntry_at_distance(b) ((gaddr)(b) + 0x10u)
#define PlacementEntry_get_distance(b) rd_s16(PlacementEntry_at_distance(b))
#define PlacementEntry_set_distance(b, ...) wr_s16(PlacementEntry_at_distance(b), __VA_ARGS__)
#define PlacementEntry_at_f12(b) ((gaddr)(b) + 0x12u)
#define PlacementEntry_get_f12(b) rd_u8(PlacementEntry_at_f12(b))
#define PlacementEntry_set_f12(b, ...) wr_u8(PlacementEntry_at_f12(b), __VA_ARGS__)
#define PlacementEntry_at_f13(b) ((gaddr)(b) + 0x13u)
#define PlacementEntry_get_f13(b) rd_u8(PlacementEntry_at_f13(b))
#define PlacementEntry_set_f13(b, ...) wr_u8(PlacementEntry_at_f13(b), __VA_ARGS__)
#define PlacementEntry_at_f14(b) ((gaddr)(b) + 0x14u)
#define PlacementEntry_get_f14(b) rd_u16(PlacementEntry_at_f14(b))
#define PlacementEntry_set_f14(b, ...) wr_u16(PlacementEntry_at_f14(b), __VA_ARGS__)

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
#define ModelDescriptor_at_f00l(b) ((gaddr)(b))
#define ModelDescriptor_get_f00l(b) rd_u32(ModelDescriptor_at_f00l(b))
#define ModelDescriptor_set_f00l(b, ...) wr_u32(ModelDescriptor_at_f00l(b), __VA_ARGS__)
#define ModelDescriptor_at_f00w(b) ((gaddr)(b))
#define ModelDescriptor_get_f00w(b) rd_s16(ModelDescriptor_at_f00w(b))
#define ModelDescriptor_set_f00w(b, ...) wr_s16(ModelDescriptor_at_f00w(b), __VA_ARGS__)
#define ModelDescriptor_at_data(b) ((gaddr)(b) + 0x04u)
#define ModelDescriptor_get_data(b) rd_u32(ModelDescriptor_at_data(b))
#define ModelDescriptor_set_data(b, ...) wr_u32(ModelDescriptor_at_data(b), __VA_ARGS__)
#define ModelDescriptor_at_f08(b) ((gaddr)(b) + 0x08u)
#define ModelDescriptor_get_f08(b) rd_u32(ModelDescriptor_at_f08(b))
#define ModelDescriptor_set_f08(b, ...) wr_u32(ModelDescriptor_at_f08(b), __VA_ARGS__)
#define ModelDescriptor_at_f0C(b) ((gaddr)(b) + 0x0Cu)
#define ModelDescriptor_get_f0C(b) rd_u32(ModelDescriptor_at_f0C(b))
#define ModelDescriptor_set_f0C(b, ...) wr_u32(ModelDescriptor_at_f0C(b), __VA_ARGS__)
#define ModelDescriptor_at_faces(b) ((gaddr)(b) + 0x10u)
#define ModelDescriptor_get_faces(b) rd_u32(ModelDescriptor_at_faces(b))
#define ModelDescriptor_set_faces(b, ...) wr_u32(ModelDescriptor_at_faces(b), __VA_ARGS__)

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
#define PlacementPlane_at_x(b) ((gaddr)(b))
#define PlacementPlane_get_x(b) rd_s16(PlacementPlane_at_x(b))
#define PlacementPlane_set_x(b, ...) wr_s16(PlacementPlane_at_x(b), __VA_ARGS__)
#define PlacementPlane_at_z(b) ((gaddr)(b) + 0x04u)
#define PlacementPlane_get_z(b) rd_s16(PlacementPlane_at_z(b))
#define PlacementPlane_set_z(b, ...) wr_s16(PlacementPlane_at_z(b), __VA_ARGS__)
#define PlacementPlane_at_normal_x(b) ((gaddr)(b) + 0x06u)
#define PlacementPlane_get_normal_x(b) rd_s16(PlacementPlane_at_normal_x(b))
#define PlacementPlane_set_normal_x(b, ...) wr_s16(PlacementPlane_at_normal_x(b), __VA_ARGS__)
#define PlacementPlane_at_normal_y(b) ((gaddr)(b) + 0x08u)
#define PlacementPlane_get_normal_y(b) rd_s16(PlacementPlane_at_normal_y(b))
#define PlacementPlane_set_normal_y(b, ...) wr_s16(PlacementPlane_at_normal_y(b), __VA_ARGS__)
#define PlacementPlane_at_normal_z(b) ((gaddr)(b) + 0x0Au)
#define PlacementPlane_get_normal_z(b) rd_s16(PlacementPlane_at_normal_z(b))
#define PlacementPlane_set_normal_z(b, ...) wr_s16(PlacementPlane_at_normal_z(b), __VA_ARGS__)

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
#define IndexedFace_at_first(b) ((gaddr)(b) + 0x02u)
#define IndexedFace_get_first(b) rd_s16(IndexedFace_at_first(b))
#define IndexedFace_set_first(b, ...) wr_s16(IndexedFace_at_first(b), __VA_ARGS__)
#define IndexedFace_at_second(b) ((gaddr)(b) + 0x04u)
#define IndexedFace_get_second(b) rd_s16(IndexedFace_at_second(b))
#define IndexedFace_set_second(b, ...) wr_s16(IndexedFace_at_second(b), __VA_ARGS__)
#define IndexedFace_at_third(b) ((gaddr)(b) + 0x06u)
#define IndexedFace_get_third(b) rd_u16(IndexedFace_at_third(b))
#define IndexedFace_set_third(b, ...) wr_u16(IndexedFace_at_third(b), __VA_ARGS__)

#endif
