#ifndef FA18_GAME_SHAPES_H
#define FA18_GAME_SHAPES_H

/* Shapes of data reached through pointers whose records are not yet understood. */

#include "game/record.h"

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_w0 {
    uint16_t w0; /* +00 */
} Shape_w0;
GAME_RECORD_SIZE(Shape_w0, 0x02);
GAME_FIELD_AT(Shape_w0, w0, w0, 0x00);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_w0_l0 {
    uint32_t l0; /* +00 */
} Shape_w0_l0;
GAME_RECORD_SIZE(Shape_w0_l0, 0x04);
GAME_FIELD_AT(Shape_w0_l0, l0, l0, 0x00);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED LineSegment {
    int16_t x0; /* +00 */
    int16_t y0; /* +02 */
    int16_t x1; /* +04 */
    int16_t y1; /* +06 */
} LineSegment;
GAME_RECORD_SIZE(LineSegment, 0x08);
GAME_FIELD_AT(LineSegment, x0, x0, 0x00);
GAME_FIELD_AT(LineSegment, y0, y0, 0x02);
GAME_FIELD_AT(LineSegment, x1, x1, 0x04);
GAME_FIELD_AT(LineSegment, y1, y1, 0x06);

/* A 16-byte entry of the region shape table (the polygons a region is made of): the selector of its model descriptor, then its position
 * in cells, the index of its adjustment pair and its offsets; a cell of -1 ends the table and any other negative cell skips the entry. */
typedef struct GAME_PACKED RegionShapeEntry {
    int16_t descriptor_selector; /* +00: offset into the model descriptors */
    int16_t cell_x; /* +02 */
    int16_t cell_z; /* +04 */
    int16_t adjustment; /* +06: index (times 4) into grid_adjust_words */
    int16_t offset_x; /* +08 */
    int16_t offset_z; /* +0A */
    uint8_t unknown_0C[4];
} RegionShapeEntry;
GAME_RECORD_SIZE(RegionShapeEntry, 0x10);
GAME_FIELD_AT(RegionShapeEntry, descriptor_selector, descriptor_selector, 0x00);
GAME_FIELD_AT(RegionShapeEntry, cell_x, cell_x, 0x02);
GAME_FIELD_AT(RegionShapeEntry, cell_z, cell_z, 0x04);
GAME_FIELD_AT(RegionShapeEntry, adjustment, adjustment, 0x06);
GAME_FIELD_AT(RegionShapeEntry, offset_x, offset_x, 0x08);
GAME_FIELD_AT(RegionShapeEntry, offset_z, offset_z, 0x0A);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_w0_w2_w4 {
    int16_t w0; /* +00 */
    int16_t w2; /* +02 */
    int16_t w4; /* +04 */
} Shape_w0_w2_w4;
GAME_RECORD_SIZE(Shape_w0_w2_w4, 0x06);
GAME_FIELD_AT(Shape_w0_w2_w4, w0, w0, 0x00);
GAME_FIELD_AT(Shape_w0_w2_w4, w2, w2, 0x02);
GAME_FIELD_AT(Shape_w0_w2_w4, w4, w4, 0x04);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_b0_l0 {
    uint32_t l0; /* +00 */
} Shape_b0_l0;
GAME_RECORD_SIZE(Shape_b0_l0, 0x04);
GAME_FIELD_AT(Shape_b0_l0, l0, l0, 0x00);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
/* A 16-byte entry of the list buffer: the view-space x and depth of a point (y is unused), and the tag word that
 * names the record it belongs to (a zero entry ends the list). */
typedef struct GAME_PACKED ListPoint {
    uint32_t x; /* +00 */
    uint32_t y; /* +04 */
    uint32_t z; /* +08 */
    uint16_t tag; /* +0C */
} ListPoint;
GAME_RECORD_SIZE(ListPoint, 0x0E);
GAME_FIELD_AT(ListPoint, x, x, 0x00);
GAME_FIELD_AT(ListPoint, y, y, 0x04);
GAME_FIELD_AT(ListPoint, z, z, 0x08);
GAME_FIELD_AT(ListPoint, tag, tag, 0x0C);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED MarkOffset {
    uint8_t dx; /* +00 */
    uint8_t dy; /* +01 */
} MarkOffset;
GAME_RECORD_SIZE(MarkOffset, 0x02);
GAME_FIELD_AT(MarkOffset, dx, dx, 0x00);
GAME_FIELD_AT(MarkOffset, dy, dy, 0x01);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_w0_l0_w2_and_4_more_1cff93 {
    uint32_t l0; /* +00 */
    uint32_t l4; /* +04 */
    uint32_t l8; /* +08 */
    uint32_t lC; /* +0C */
    uint32_t l10; /* +10 */
} Shape_w0_l0_w2_and_4_more_1cff93;
GAME_RECORD_SIZE(Shape_w0_l0_w2_and_4_more_1cff93, 0x14);
GAME_FIELD_AT(Shape_w0_l0_w2_and_4_more_1cff93, l0, l0, 0x00);
GAME_FIELD_AT(Shape_w0_l0_w2_and_4_more_1cff93, l4, l4, 0x04);
GAME_FIELD_AT(Shape_w0_l0_w2_and_4_more_1cff93, l8, l8, 0x08);
GAME_FIELD_AT(Shape_w0_l0_w2_and_4_more_1cff93, lC, lC, 0x0C);
GAME_FIELD_AT(Shape_w0_l0_w2_and_4_more_1cff93, l10, l10, 0x10);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_b0_l0_l4 {
    uint32_t l0; /* +00 */
    uint32_t l4; /* +04 */
} Shape_b0_l0_l4;
GAME_RECORD_SIZE(Shape_b0_l0_l4, 0x08);
GAME_FIELD_AT(Shape_b0_l0_l4, l0, l0, 0x00);
GAME_FIELD_AT(Shape_b0_l0_l4, l4, l4, 0x04);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED PlayerLogHeader {
    uint8_t unknown_00[4];
    uint16_t enlistments; /* +04: zero until the first enlistment is finished */
    uint8_t unknown_06[24];
    uint8_t callsign; /* +1E: the first character of the pilot name */
} PlayerLogHeader;
GAME_RECORD_SIZE(PlayerLogHeader, 0x1F);
GAME_FIELD_AT(PlayerLogHeader, enlistments, enlistments, 0x04);
GAME_FIELD_AT(PlayerLogHeader, callsign, callsign, 0x1E);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_b0_w2 {
    uint8_t b0; /* +00 */
    uint8_t unknown_01[1];
    uint16_t w2; /* +02 */
} Shape_b0_w2;
GAME_RECORD_SIZE(Shape_b0_w2, 0x04);
GAME_FIELD_AT(Shape_b0_w2, b0, b0, 0x00);
GAME_FIELD_AT(Shape_b0_w2, w2, w2, 0x02);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_b0_b1B {
    uint8_t b0; /* +00 */
    uint8_t unknown_01[26];
    uint8_t b1B; /* +1B */
} Shape_b0_b1B;
GAME_RECORD_SIZE(Shape_b0_b1B, 0x1C);
GAME_FIELD_AT(Shape_b0_b1B, b0, b0, 0x00);
GAME_FIELD_AT(Shape_b0_b1B, b1B, b1B, 0x1B);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_b12 {
    uint8_t unknown_00[18];
    uint8_t b12; /* +12 */
} Shape_b12;
GAME_RECORD_SIZE(Shape_b12, 0x13);
GAME_FIELD_AT(Shape_b12, b12, b12, 0x12);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_w0_l0_w4 {
    uint32_t l0; /* +00 */
    uint16_t w4; /* +04 */
} Shape_w0_l0_w4;
GAME_RECORD_SIZE(Shape_w0_l0_w4, 0x06);
GAME_FIELD_AT(Shape_w0_l0_w4, l0, l0, 0x00);
GAME_FIELD_AT(Shape_w0_l0_w4, w4, w4, 0x04);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_w0_l0_w2 {
    uint32_t l0; /* +00 */
} Shape_w0_l0_w2;
GAME_RECORD_SIZE(Shape_w0_l0_w2, 0x04);
GAME_FIELD_AT(Shape_w0_l0_w2, l0, l0, 0x00);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_l0_l4_l8_and_4_more_af48e0 {
    uint32_t l0; /* +00 */
    uint32_t l4; /* +04 */
    uint32_t l8; /* +08 */
    uint8_t unknown_0C[26];
    uint16_t w26; /* +26 */
    int16_t w28; /* +28 */
    uint8_t unknown_2A[6];
    uint16_t w30; /* +30 */
    uint16_t w32; /* +32 */
} Shape_l0_l4_l8_and_4_more_af48e0;
GAME_RECORD_SIZE(Shape_l0_l4_l8_and_4_more_af48e0, 0x34);
GAME_FIELD_AT(Shape_l0_l4_l8_and_4_more_af48e0, l0, l0, 0x00);
GAME_FIELD_AT(Shape_l0_l4_l8_and_4_more_af48e0, l4, l4, 0x04);
GAME_FIELD_AT(Shape_l0_l4_l8_and_4_more_af48e0, l8, l8, 0x08);
GAME_FIELD_AT(Shape_l0_l4_l8_and_4_more_af48e0, w26, w26, 0x26);
GAME_FIELD_AT(Shape_l0_l4_l8_and_4_more_af48e0, w28, w28, 0x28);
GAME_FIELD_AT(Shape_l0_l4_l8_and_4_more_af48e0, w30, w30, 0x30);
GAME_FIELD_AT(Shape_l0_l4_l8_and_4_more_af48e0, w32, w32, 0x32);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_w0_w6 {
    int16_t w0; /* +00 */
    uint8_t unknown_02[4];
    int16_t w6; /* +06 */
} Shape_w0_w6;
GAME_RECORD_SIZE(Shape_w0_w6, 0x08);
GAME_FIELD_AT(Shape_w0_w6, w0, w0, 0x00);
GAME_FIELD_AT(Shape_w0_w6, w6, w6, 0x06);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_w0_b7 {
    uint16_t w0; /* +00 */
    uint8_t unknown_02[5];
    uint8_t b7; /* +07 */
} Shape_w0_b7;
GAME_RECORD_SIZE(Shape_w0_b7, 0x08);
GAME_FIELD_AT(Shape_w0_b7, w0, w0, 0x00);
GAME_FIELD_AT(Shape_w0_b7, b7, b7, 0x07);

/* A scene descriptor: the position of the scene (x, y, z) and then a table of attribute bytes (the low nibble is the detail shift). */
typedef struct GAME_PACKED SceneDescriptor {
    int16_t x; /* +00 */
    int16_t y; /* +02 */
    int16_t z; /* +04 */
    uint8_t attributes[1]; /* +06: indexed by the entry's offset */
} SceneDescriptor;
GAME_RECORD_SIZE(SceneDescriptor, 0x07);
GAME_FIELD_AT(SceneDescriptor, x, x, 0x00);
GAME_FIELD_AT(SceneDescriptor, y, y, 0x02);
GAME_FIELD_AT(SceneDescriptor, z, z, 0x04);
GAME_FIELD_AT(SceneDescriptor, attributes, attributes, 0x06);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_w0_b3_b20_w6E {
    uint16_t w0; /* +00 */
    uint8_t unknown_02[1];
    uint8_t b3; /* +03 */
    uint8_t unknown_04[28];
    uint8_t b20; /* +20 */
    uint8_t unknown_21[77];
    uint16_t w6E; /* +6E */
} Shape_w0_b3_b20_w6E;
GAME_RECORD_SIZE(Shape_w0_b3_b20_w6E, 0x70);
GAME_FIELD_AT(Shape_w0_b3_b20_w6E, w0, w0, 0x00);
GAME_FIELD_AT(Shape_w0_b3_b20_w6E, b3, b3, 0x03);
GAME_FIELD_AT(Shape_w0_b3_b20_w6E, b20, b20, 0x20);
GAME_FIELD_AT(Shape_w0_b3_b20_w6E, w6E, w6E, 0x6E);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_w0_w4C {
    uint16_t w0; /* +00 */
    uint8_t unknown_02[74];
    uint16_t w4C; /* +4C */
} Shape_w0_w4C;
GAME_RECORD_SIZE(Shape_w0_w4C, 0x4E);
GAME_FIELD_AT(Shape_w0_w4C, w0, w0, 0x00);
GAME_FIELD_AT(Shape_w0_w4C, w4C, w4C, 0x4C);


/* One step of the cockpit slide animation (slide_table, 8 bytes each): the pointer to the byte that bounds it and the pointer to its row offsets. */
typedef struct GAME_PACKED SlideEntry {
    uint32_t limit; /* +00: the address of the byte that bounds the step */
    GamePointer rows; /* +04 */
} SlideEntry;
GAME_RECORD_SIZE(SlideEntry, 0x08);
GAME_FIELD_AT(SlideEntry, limit, limit, 0x00);
GAME_FIELD_AT(SlideEntry, rows, rows, 0x04);

/* A loaded ILBM-style picture object (the instrument panel and its frame): a header, then the pointers to its four bitplanes. */
typedef struct GAME_PACKED ImageObject {
    uint8_t unknown_00[8];
    GamePointer plane[4]; /* +08 */
} ImageObject;
GAME_RECORD_SIZE(ImageObject, 0x18);
GAME_FIELD_AT(ImageObject, plane, plane, 0x08);

#endif
