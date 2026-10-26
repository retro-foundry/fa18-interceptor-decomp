#ifndef FA18_GAME_SHAPES_H
#define FA18_GAME_SHAPES_H

/* Shapes of data reached through pointers whose records are not yet understood. */

#include "game/record.h"

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_l0 {
    uint32_t l0; /* +00 */
} Shape_l0;
GAME_RECORD_SIZE(Shape_l0, 0x04);
GAME_FIELD_AT(Shape_l0, l0, l0, 0x00);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_l0_l4 {
    uint32_t l0; /* +00 */
    uint32_t l4; /* +04 */
} Shape_l0_l4;
GAME_RECORD_SIZE(Shape_l0_l4, 0x08);
GAME_FIELD_AT(Shape_l0_l4, l0, l0, 0x00);
GAME_FIELD_AT(Shape_l0_l4, l4, l4, 0x04);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_l8 {
    uint8_t unknown_00[8];
    uint32_t l8; /* +08 */
} Shape_l8;
GAME_RECORD_SIZE(Shape_l8, 0x0C);
GAME_FIELD_AT(Shape_l8, l8, l8, 0x08);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_b0 {
    uint8_t b0; /* +00 */
} Shape_b0;
GAME_RECORD_SIZE(Shape_b0, 0x01);
GAME_FIELD_AT(Shape_b0, b0, b0, 0x00);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_w0_w2_b5_l8 {
    uint16_t w0; /* +00 */
    uint16_t w2; /* +02 */
    uint8_t unknown_04[1];
    uint8_t b5; /* +05 */
    uint8_t unknown_06[2];
    uint32_t l8; /* +08 */
} Shape_w0_w2_b5_l8;
GAME_RECORD_SIZE(Shape_w0_w2_b5_l8, 0x0C);
GAME_FIELD_AT(Shape_w0_w2_b5_l8, w0, w0, 0x00);
GAME_FIELD_AT(Shape_w0_w2_b5_l8, w2, w2, 0x02);
GAME_FIELD_AT(Shape_w0_w2_b5_l8, b5, b5, 0x05);
GAME_FIELD_AT(Shape_w0_w2_b5_l8, l8, l8, 0x08);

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

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_w0_w2 {
    int16_t w0; /* +00 */
    int16_t w2; /* +02 */
} Shape_w0_w2;
GAME_RECORD_SIZE(Shape_w0_w2, 0x04);
GAME_FIELD_AT(Shape_w0_w2, w0, w0, 0x00);
GAME_FIELD_AT(Shape_w0_w2, w2, w2, 0x02);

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

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_w0_w2_w4_b6 {
    int16_t w0; /* +00 */
    int16_t w2; /* +02 */
    int16_t w4; /* +04 */
    uint8_t b6; /* +06 */
} Shape_w0_w2_w4_b6;
GAME_RECORD_SIZE(Shape_w0_w2_w4_b6, 0x07);
GAME_FIELD_AT(Shape_w0_w2_w4_b6, w0, w0, 0x00);
GAME_FIELD_AT(Shape_w0_w2_w4_b6, w2, w2, 0x02);
GAME_FIELD_AT(Shape_w0_w2_w4_b6, w4, w4, 0x04);
GAME_FIELD_AT(Shape_w0_w2_w4_b6, b6, b6, 0x06);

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


#endif
