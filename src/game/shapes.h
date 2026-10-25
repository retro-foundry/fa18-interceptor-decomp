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
    union GAME_PACKED {
        uint32_t l0;
        uint16_t w0;
    } u00; /* +00 */
} Shape_w0_l0;
GAME_RECORD_SIZE(Shape_w0_l0, 0x04);
GAME_FIELD_AT(Shape_w0_l0, l0, u00.l0, 0x00);
GAME_FIELD_AT(Shape_w0_l0, w0, u00.w0, 0x00);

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
typedef struct GAME_PACKED Shape_b0_w0_l0 {
    union GAME_PACKED {
        uint32_t l0;
        struct GAME_PACKED {
            union GAME_PACKED {
                uint16_t w0;
                uint8_t b0;
            } u00;
        } s00;
    } u00; /* +00 */
} Shape_b0_w0_l0;
GAME_RECORD_SIZE(Shape_b0_w0_l0, 0x04);
GAME_FIELD_AT(Shape_b0_w0_l0, b0, u00.s00.u00.b0, 0x00);
GAME_FIELD_AT(Shape_b0_w0_l0, l0, u00.l0, 0x00);
GAME_FIELD_AT(Shape_b0_w0_l0, w0, u00.s00.u00.w0, 0x00);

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
    union GAME_PACKED {
        uint32_t l0;
        uint8_t b0;
    } u00; /* +00 */
} Shape_b0_l0;
GAME_RECORD_SIZE(Shape_b0_l0, 0x04);
GAME_FIELD_AT(Shape_b0_l0, b0, u00.b0, 0x00);
GAME_FIELD_AT(Shape_b0_l0, l0, u00.l0, 0x00);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_lnC_w0 {
    int32_t lnC; /* +00 */
    uint8_t unknown_04[8];
    uint16_t w0; /* +0C */
} Shape_lnC_w0;
GAME_RECORD_SIZE(Shape_lnC_w0, 0x0E);
/* The base address points 0xC bytes into Shape_lnC_w0: locals lie below it. */
GAME_FIELD_AT(Shape_lnC_w0, lnC, lnC, 0x00);
GAME_FIELD_AT(Shape_lnC_w0, w0, w0, 0x0C);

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
typedef struct GAME_PACKED Shape_w0_w2_w4_b7 {
    int16_t w0; /* +00 */
    int16_t w2; /* +02 */
    int16_t w4; /* +04 */
    uint8_t unknown_06[1];
    uint8_t b7; /* +07 */
} Shape_w0_w2_w4_b7;
GAME_RECORD_SIZE(Shape_w0_w2_w4_b7, 0x08);
GAME_FIELD_AT(Shape_w0_w2_w4_b7, w0, w0, 0x00);
GAME_FIELD_AT(Shape_w0_w2_w4_b7, w2, w2, 0x02);
GAME_FIELD_AT(Shape_w0_w2_w4_b7, w4, w4, 0x04);
GAME_FIELD_AT(Shape_w0_w2_w4_b7, b7, b7, 0x07);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_wn14_wn2_l8 {
    int16_t wn14; /* +00 */
    uint8_t unknown_02[16];
    int16_t wn2; /* +12 */
    uint8_t unknown_14[8];
    uint32_t l8; /* +1C */
} Shape_wn14_wn2_l8;
GAME_RECORD_SIZE(Shape_wn14_wn2_l8, 0x20);
/* The base address points 0x14 bytes into Shape_wn14_wn2_l8: locals lie below it. */
GAME_FIELD_AT(Shape_wn14_wn2_l8, wn14, wn14, 0x00);
GAME_FIELD_AT(Shape_wn14_wn2_l8, wn2, wn2, 0x12);
GAME_FIELD_AT(Shape_wn14_wn2_l8, l8, l8, 0x1C);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_l8_lC {
    uint8_t unknown_00[8];
    uint32_t l8; /* +08 */
    uint32_t lC; /* +0C */
} Shape_l8_lC;
GAME_RECORD_SIZE(Shape_l8_lC, 0x10);
GAME_FIELD_AT(Shape_l8_lC, l8, l8, 0x08);
GAME_FIELD_AT(Shape_l8_lC, lC, lC, 0x0C);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_b4_b5 {
    uint8_t unknown_00[4];
    uint8_t b4; /* +04 */
    uint8_t b5; /* +05 */
} Shape_b4_b5;
GAME_RECORD_SIZE(Shape_b4_b5, 0x06);
GAME_FIELD_AT(Shape_b4_b5, b4, b4, 0x04);
GAME_FIELD_AT(Shape_b4_b5, b5, b5, 0x05);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_w0_w4 {
    uint16_t w0; /* +00 */
    uint8_t unknown_02[2];
    int16_t w4; /* +04 */
} Shape_w0_w4;
GAME_RECORD_SIZE(Shape_w0_w4, 0x06);
GAME_FIELD_AT(Shape_w0_w4, w0, w0, 0x00);
GAME_FIELD_AT(Shape_w0_w4, w4, w4, 0x04);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_l0_l4_l8 {
    uint32_t l0; /* +00 */
    uint32_t l4; /* +04 */
    uint32_t l8; /* +08 */
} Shape_l0_l4_l8;
GAME_RECORD_SIZE(Shape_l0_l4_l8, 0x0C);
GAME_FIELD_AT(Shape_l0_l4_l8, l0, l0, 0x00);
GAME_FIELD_AT(Shape_l0_l4_l8, l4, l4, 0x04);
GAME_FIELD_AT(Shape_l0_l4_l8, l8, l8, 0x08);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_l0_b1 {
    union GAME_PACKED {
        uint32_t l0;
        struct GAME_PACKED {
            uint8_t unknown_00[1];
            uint8_t b1;
        } s00;
    } u00; /* +00 */
} Shape_l0_b1;
GAME_RECORD_SIZE(Shape_l0_b1, 0x04);
GAME_FIELD_AT(Shape_l0_b1, l0, u00.l0, 0x00);
GAME_FIELD_AT(Shape_l0_b1, b1, u00.s00.b1, 0x01);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_w0_l0_w2_and_4_more_1cff93 {
    union GAME_PACKED {
        uint32_t l0;
        struct GAME_PACKED {
            uint16_t w0;
            uint16_t w2;
        } s00;
    } u00; /* +00 */
    uint32_t l4; /* +04 */
    uint32_t l8; /* +08 */
    uint32_t lC; /* +0C */
    uint32_t l10; /* +10 */
} Shape_w0_l0_w2_and_4_more_1cff93;
GAME_RECORD_SIZE(Shape_w0_l0_w2_and_4_more_1cff93, 0x14);
GAME_FIELD_AT(Shape_w0_l0_w2_and_4_more_1cff93, l0, u00.l0, 0x00);
GAME_FIELD_AT(Shape_w0_l0_w2_and_4_more_1cff93, w0, u00.s00.w0, 0x00);
GAME_FIELD_AT(Shape_w0_l0_w2_and_4_more_1cff93, w2, u00.s00.w2, 0x02);
GAME_FIELD_AT(Shape_w0_l0_w2_and_4_more_1cff93, l4, l4, 0x04);
GAME_FIELD_AT(Shape_w0_l0_w2_and_4_more_1cff93, l8, l8, 0x08);
GAME_FIELD_AT(Shape_w0_l0_w2_and_4_more_1cff93, lC, lC, 0x0C);
GAME_FIELD_AT(Shape_w0_l0_w2_and_4_more_1cff93, l10, l10, 0x10);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_b0_l0_l4 {
    union GAME_PACKED {
        uint32_t l0;
        uint8_t b0;
    } u00; /* +00 */
    uint32_t l4; /* +04 */
} Shape_b0_l0_l4;
GAME_RECORD_SIZE(Shape_b0_l0_l4, 0x08);
GAME_FIELD_AT(Shape_b0_l0_l4, b0, u00.b0, 0x00);
GAME_FIELD_AT(Shape_b0_l0_l4, l0, u00.l0, 0x00);
GAME_FIELD_AT(Shape_b0_l0_l4, l4, l4, 0x04);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_w0_l0_w2_and_9_more_f09e51 {
    union GAME_PACKED {
        uint32_t l0;
        struct GAME_PACKED {
            uint16_t w0;
            uint16_t w2;
        } s00;
    } u00; /* +00 */
    union GAME_PACKED {
        uint32_t l4;
        struct GAME_PACKED {
            uint16_t w4;
            uint16_t w6;
        } s04;
    } u04; /* +04 */
    uint16_t w8; /* +08 */
    uint16_t wA; /* +0A */
    uint16_t wC; /* +0C */
    uint16_t wE; /* +0E */
    uint16_t w10; /* +10 */
    uint16_t w12; /* +12 */
} Shape_w0_l0_w2_and_9_more_f09e51;
GAME_RECORD_SIZE(Shape_w0_l0_w2_and_9_more_f09e51, 0x14);
GAME_FIELD_AT(Shape_w0_l0_w2_and_9_more_f09e51, l0, u00.l0, 0x00);
GAME_FIELD_AT(Shape_w0_l0_w2_and_9_more_f09e51, w0, u00.s00.w0, 0x00);
GAME_FIELD_AT(Shape_w0_l0_w2_and_9_more_f09e51, w2, u00.s00.w2, 0x02);
GAME_FIELD_AT(Shape_w0_l0_w2_and_9_more_f09e51, l4, u04.l4, 0x04);
GAME_FIELD_AT(Shape_w0_l0_w2_and_9_more_f09e51, w4, u04.s04.w4, 0x04);
GAME_FIELD_AT(Shape_w0_l0_w2_and_9_more_f09e51, w6, u04.s04.w6, 0x06);
GAME_FIELD_AT(Shape_w0_l0_w2_and_9_more_f09e51, w8, w8, 0x08);
GAME_FIELD_AT(Shape_w0_l0_w2_and_9_more_f09e51, wA, wA, 0x0A);
GAME_FIELD_AT(Shape_w0_l0_w2_and_9_more_f09e51, wC, wC, 0x0C);
GAME_FIELD_AT(Shape_w0_l0_w2_and_9_more_f09e51, wE, wE, 0x0E);
GAME_FIELD_AT(Shape_w0_l0_w2_and_9_more_f09e51, w10, w10, 0x10);
GAME_FIELD_AT(Shape_w0_l0_w2_and_9_more_f09e51, w12, w12, 0x12);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_w0_l0_w4_and_14_more_c88487 {
    union GAME_PACKED {
        uint32_t l0;
        uint16_t w0;
    } u00; /* +00 */
    union GAME_PACKED {
        uint32_t l4;
        struct GAME_PACKED {
            uint16_t w4;
            uint16_t w6;
        } s04;
    } u04; /* +04 */
    union GAME_PACKED {
        uint32_t l8;
        uint16_t w8;
    } u08; /* +08 */
    uint16_t wC; /* +0C */
    uint16_t wE; /* +0E */
    uint32_t l10; /* +10 */
    uint8_t unknown_14[2];
    uint16_t w16; /* +16 */
    uint8_t unknown_18[16];
    uint8_t b28; /* +28 */
    uint8_t unknown_29[1];
    uint8_t b2A; /* +2A */
    uint8_t unknown_2B[5];
    uint16_t w30; /* +30 */
    uint16_t w32; /* +32 */
    uint8_t unknown_34[22];
    uint16_t w4A; /* +4A */
    uint8_t unknown_4C[32];
    uint16_t w6C; /* +6C */
} Shape_w0_l0_w4_and_14_more_c88487;
GAME_RECORD_SIZE(Shape_w0_l0_w4_and_14_more_c88487, 0x6E);
GAME_FIELD_AT(Shape_w0_l0_w4_and_14_more_c88487, l0, u00.l0, 0x00);
GAME_FIELD_AT(Shape_w0_l0_w4_and_14_more_c88487, w0, u00.w0, 0x00);
GAME_FIELD_AT(Shape_w0_l0_w4_and_14_more_c88487, l4, u04.l4, 0x04);
GAME_FIELD_AT(Shape_w0_l0_w4_and_14_more_c88487, w4, u04.s04.w4, 0x04);
GAME_FIELD_AT(Shape_w0_l0_w4_and_14_more_c88487, w6, u04.s04.w6, 0x06);
GAME_FIELD_AT(Shape_w0_l0_w4_and_14_more_c88487, l8, u08.l8, 0x08);
GAME_FIELD_AT(Shape_w0_l0_w4_and_14_more_c88487, w8, u08.w8, 0x08);
GAME_FIELD_AT(Shape_w0_l0_w4_and_14_more_c88487, wC, wC, 0x0C);
GAME_FIELD_AT(Shape_w0_l0_w4_and_14_more_c88487, wE, wE, 0x0E);
GAME_FIELD_AT(Shape_w0_l0_w4_and_14_more_c88487, l10, l10, 0x10);
GAME_FIELD_AT(Shape_w0_l0_w4_and_14_more_c88487, w16, w16, 0x16);
GAME_FIELD_AT(Shape_w0_l0_w4_and_14_more_c88487, b28, b28, 0x28);
GAME_FIELD_AT(Shape_w0_l0_w4_and_14_more_c88487, b2A, b2A, 0x2A);
GAME_FIELD_AT(Shape_w0_l0_w4_and_14_more_c88487, w30, w30, 0x30);
GAME_FIELD_AT(Shape_w0_l0_w4_and_14_more_c88487, w32, w32, 0x32);
GAME_FIELD_AT(Shape_w0_l0_w4_and_14_more_c88487, w4A, w4A, 0x4A);
GAME_FIELD_AT(Shape_w0_l0_w4_and_14_more_c88487, w6C, w6C, 0x6C);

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
typedef struct GAME_PACKED Shape_w0_w2_w4_w6_w8 {
    int16_t w0; /* +00 */
    int16_t w2; /* +02 */
    int16_t w4; /* +04 */
    int16_t w6; /* +06 */
    int16_t w8; /* +08 */
} Shape_w0_w2_w4_w6_w8;
GAME_RECORD_SIZE(Shape_w0_w2_w4_w6_w8, 0x0A);
GAME_FIELD_AT(Shape_w0_w2_w4_w6_w8, w0, w0, 0x00);
GAME_FIELD_AT(Shape_w0_w2_w4_w6_w8, w2, w2, 0x02);
GAME_FIELD_AT(Shape_w0_w2_w4_w6_w8, w4, w4, 0x04);
GAME_FIELD_AT(Shape_w0_w2_w4_w6_w8, w6, w6, 0x06);
GAME_FIELD_AT(Shape_w0_w2_w4_w6_w8, w8, w8, 0x08);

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
    union GAME_PACKED {
        uint32_t l0;
        uint16_t w0;
    } u00; /* +00 */
    uint16_t w4; /* +04 */
} Shape_w0_l0_w4;
GAME_RECORD_SIZE(Shape_w0_l0_w4, 0x06);
GAME_FIELD_AT(Shape_w0_l0_w4, l0, u00.l0, 0x00);
GAME_FIELD_AT(Shape_w0_l0_w4, w0, u00.w0, 0x00);
GAME_FIELD_AT(Shape_w0_l0_w4, w4, w4, 0x04);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_b0_lC {
    uint8_t b0; /* +00 */
    uint8_t unknown_01[11];
    uint32_t lC; /* +0C */
} Shape_b0_lC;
GAME_RECORD_SIZE(Shape_b0_lC, 0x10);
GAME_FIELD_AT(Shape_b0_lC, b0, b0, 0x00);
GAME_FIELD_AT(Shape_b0_lC, lC, lC, 0x0C);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_w0_b6 {
    int16_t w0; /* +00 */
    uint8_t unknown_02[4];
    uint8_t b6; /* +06 */
} Shape_w0_b6;
GAME_RECORD_SIZE(Shape_w0_b6, 0x07);
GAME_FIELD_AT(Shape_w0_b6, w0, w0, 0x00);
GAME_FIELD_AT(Shape_w0_b6, b6, b6, 0x06);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_l0_l4_l8_and_5_more_009f6f {
    int32_t l0; /* +00 */
    int32_t l4; /* +04 */
    int32_t l8; /* +08 */
    uint8_t unknown_0C[26];
    uint16_t w26; /* +26: the flag word (bit 13 and bit 0 are tested) */
    uint8_t unknown_28[6];
    int16_t w2E; /* +2E */
    int16_t w30; /* +30 */
    int16_t w32; /* +32 */
} Shape_l0_l4_l8_and_5_more_009f6f;
GAME_RECORD_SIZE(Shape_l0_l4_l8_and_5_more_009f6f, 0x34);
GAME_FIELD_AT(Shape_l0_l4_l8_and_5_more_009f6f, l0, l0, 0x00);
GAME_FIELD_AT(Shape_l0_l4_l8_and_5_more_009f6f, l4, l4, 0x04);
GAME_FIELD_AT(Shape_l0_l4_l8_and_5_more_009f6f, l8, l8, 0x08);
GAME_FIELD_AT(Shape_l0_l4_l8_and_5_more_009f6f, w26, w26, 0x26);
GAME_FIELD_AT(Shape_l0_l4_l8_and_5_more_009f6f, w2E, w2E, 0x2E);
GAME_FIELD_AT(Shape_l0_l4_l8_and_5_more_009f6f, w30, w30, 0x30);
GAME_FIELD_AT(Shape_l0_l4_l8_and_5_more_009f6f, w32, w32, 0x32);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_l14 {
    uint8_t unknown_00[20];
    int32_t l14; /* +14 */
} Shape_l14;
GAME_RECORD_SIZE(Shape_l14, 0x18);
GAME_FIELD_AT(Shape_l14, l14, l14, 0x14);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_w4 {
    uint8_t unknown_00[4];
    int16_t w4; /* +04 */
} Shape_w4;
GAME_RECORD_SIZE(Shape_w4, 0x06);
GAME_FIELD_AT(Shape_w4, w4, w4, 0x04);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_w0_l8_w46_w48 {
    uint16_t w0; /* +00 */
    uint8_t unknown_02[6];
    uint32_t l8; /* +08 */
    uint8_t unknown_0C[58];
    uint16_t w46; /* +46 */
    uint16_t w48; /* +48 */
} Shape_w0_l8_w46_w48;
GAME_RECORD_SIZE(Shape_w0_l8_w46_w48, 0x4A);
GAME_FIELD_AT(Shape_w0_l8_w46_w48, w0, w0, 0x00);
GAME_FIELD_AT(Shape_w0_l8_w46_w48, l8, l8, 0x08);
GAME_FIELD_AT(Shape_w0_l8_w46_w48, w46, w46, 0x46);
GAME_FIELD_AT(Shape_w0_l8_w46_w48, w48, w48, 0x48);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_w0_l0_w2 {
    union GAME_PACKED {
        uint32_t l0;
        struct GAME_PACKED {
            int16_t w0;
            int16_t w2;
        } s00;
    } u00; /* +00 */
} Shape_w0_l0_w2;
GAME_RECORD_SIZE(Shape_w0_l0_w2, 0x04);
GAME_FIELD_AT(Shape_w0_l0_w2, l0, u00.l0, 0x00);
GAME_FIELD_AT(Shape_w0_l0_w2, w0, u00.s00.w0, 0x00);
GAME_FIELD_AT(Shape_w0_l0_w2, w2, u00.s00.w2, 0x02);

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
typedef struct GAME_PACKED Shape_w0_w2_w4_w6_w8_wA {
    uint16_t w0; /* +00 */
    uint16_t w2; /* +02 */
    uint16_t w4; /* +04 */
    uint16_t w6; /* +06 */
    uint16_t w8; /* +08 */
    uint16_t wA; /* +0A */
} Shape_w0_w2_w4_w6_w8_wA;
GAME_RECORD_SIZE(Shape_w0_w2_w4_w6_w8_wA, 0x0C);
GAME_FIELD_AT(Shape_w0_w2_w4_w6_w8_wA, w0, w0, 0x00);
GAME_FIELD_AT(Shape_w0_w2_w4_w6_w8_wA, w2, w2, 0x02);
GAME_FIELD_AT(Shape_w0_w2_w4_w6_w8_wA, w4, w4, 0x04);
GAME_FIELD_AT(Shape_w0_w2_w4_w6_w8_wA, w6, w6, 0x06);
GAME_FIELD_AT(Shape_w0_w2_w4_w6_w8_wA, w8, w8, 0x08);
GAME_FIELD_AT(Shape_w0_w2_w4_w6_w8_wA, wA, wA, 0x0A);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_l0_w4 {
    uint32_t l0; /* +00 */
    uint16_t w4; /* +04 */
} Shape_l0_w4;
GAME_RECORD_SIZE(Shape_l0_w4, 0x06);
GAME_FIELD_AT(Shape_l0_w4, l0, l0, 0x00);
GAME_FIELD_AT(Shape_l0_w4, w4, w4, 0x04);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_wnC_wn6_w0_w6 {
    int16_t wnC; /* +00 */
    uint8_t unknown_02[4];
    int16_t wn6; /* +06 */
    uint8_t unknown_08[4];
    int16_t w0; /* +0C */
    uint8_t unknown_0E[4];
    int16_t w6; /* +12 */
} Shape_wnC_wn6_w0_w6;
GAME_RECORD_SIZE(Shape_wnC_wn6_w0_w6, 0x14);
/* The base address points 0xC bytes into Shape_wnC_wn6_w0_w6: locals lie below it. */
GAME_FIELD_AT(Shape_wnC_wn6_w0_w6, wnC, wnC, 0x00);
GAME_FIELD_AT(Shape_wnC_wn6_w0_w6, wn6, wn6, 0x06);
GAME_FIELD_AT(Shape_wnC_wn6_w0_w6, w0, w0, 0x0C);
GAME_FIELD_AT(Shape_wnC_wn6_w0_w6, w6, w6, 0x12);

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
typedef struct GAME_PACKED Shape_w0_w6_wC {
    int16_t w0; /* +00 */
    uint8_t unknown_02[4];
    int16_t w6; /* +06 */
    uint8_t unknown_08[4];
    int16_t wC; /* +0C */
} Shape_w0_w6_wC;
GAME_RECORD_SIZE(Shape_w0_w6_wC, 0x0E);
GAME_FIELD_AT(Shape_w0_w6_wC, w0, w0, 0x00);
GAME_FIELD_AT(Shape_w0_w6_wC, w6, w6, 0x06);
GAME_FIELD_AT(Shape_w0_w6_wC, wC, wC, 0x0C);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_w0_w8 {
    uint16_t w0; /* +00 */
    uint8_t unknown_02[6];
    uint16_t w8; /* +08 */
} Shape_w0_w8;
GAME_RECORD_SIZE(Shape_w0_w8, 0x0A);
GAME_FIELD_AT(Shape_w0_w8, w0, w0, 0x00);
GAME_FIELD_AT(Shape_w0_w8, w8, w8, 0x08);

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
typedef struct GAME_PACKED Shape_wA {
    uint8_t unknown_00[10];
    int16_t wA; /* +0A */
} Shape_wA;
GAME_RECORD_SIZE(Shape_wA, 0x0C);
GAME_FIELD_AT(Shape_wA, wA, wA, 0x0A);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_b1 {
    uint8_t unknown_00[1];
    uint8_t b1; /* +01 */
} Shape_b1;
GAME_RECORD_SIZE(Shape_b1, 0x02);
GAME_FIELD_AT(Shape_b1, b1, b1, 0x01);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_w0_l14_b3C {
    uint16_t w0; /* +00 */
    uint8_t unknown_02[18];
    int32_t l14; /* +14 */
    uint8_t unknown_18[36];
    uint8_t b3C; /* +3C */
} Shape_w0_l14_b3C;
GAME_RECORD_SIZE(Shape_w0_l14_b3C, 0x3D);
GAME_FIELD_AT(Shape_w0_l14_b3C, w0, w0, 0x00);
GAME_FIELD_AT(Shape_w0_l14_b3C, l14, l14, 0x14);
GAME_FIELD_AT(Shape_w0_l14_b3C, b3C, b3C, 0x3C);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_w0_l3E {
    uint16_t w0; /* +00 */
    uint8_t unknown_02[60];
    int32_t l3E; /* +3E */
} Shape_w0_l3E;
GAME_RECORD_SIZE(Shape_w0_l3E, 0x42);
GAME_FIELD_AT(Shape_w0_l3E, w0, w0, 0x00);
GAME_FIELD_AT(Shape_w0_l3E, l3E, l3E, 0x3E);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_lC_l10_l14_w26_w28 {
    uint8_t unknown_00[12];
    int32_t lC; /* +0C */
    int32_t l10; /* +10 */
    int32_t l14; /* +14 */
    uint8_t unknown_18[14];
    uint16_t w26; /* +26 */
    int16_t w28; /* +28 */
} Shape_lC_l10_l14_w26_w28;
GAME_RECORD_SIZE(Shape_lC_l10_l14_w26_w28, 0x2A);
GAME_FIELD_AT(Shape_lC_l10_l14_w26_w28, lC, lC, 0x0C);
GAME_FIELD_AT(Shape_lC_l10_l14_w26_w28, l10, l10, 0x10);
GAME_FIELD_AT(Shape_lC_l10_l14_w26_w28, l14, l14, 0x14);
GAME_FIELD_AT(Shape_lC_l10_l14_w26_w28, w26, w26, 0x26);
GAME_FIELD_AT(Shape_lC_l10_l14_w26_w28, w28, w28, 0x28);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_l14_b7D_w96_w1E8 {
    uint8_t unknown_00[20];
    int32_t l14; /* +14 */
    uint8_t unknown_18[101];
    uint8_t b7D; /* +7D */
    uint8_t unknown_7E[24];
    int16_t w96; /* +96 */
    uint8_t unknown_98[336];
    int16_t w1E8; /* +1E8 */
} Shape_l14_b7D_w96_w1E8;
GAME_RECORD_SIZE(Shape_l14_b7D_w96_w1E8, 0x1EA);
GAME_FIELD_AT(Shape_l14_b7D_w96_w1E8, l14, l14, 0x14);
GAME_FIELD_AT(Shape_l14_b7D_w96_w1E8, b7D, b7D, 0x7D);
GAME_FIELD_AT(Shape_l14_b7D_w96_w1E8, w96, w96, 0x96);
GAME_FIELD_AT(Shape_l14_b7D_w96_w1E8, w1E8, w1E8, 0x1E8);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_w0_b1_w2_and_14_more_687f20 {
    union GAME_PACKED {
        uint16_t w0;
        struct GAME_PACKED {
            uint8_t unknown_00[1];
            uint8_t b1;
        } s00;
    } u00; /* +00 */
    uint16_t w2; /* +02 */
    uint8_t b4; /* +04 */
    uint8_t unknown_05[15];
    int32_t l14; /* +14 */
    int32_t l18; /* +18 */
    int32_t l1C; /* +1C */
    uint8_t b20; /* +20 */
    uint8_t unknown_21[23];
    uint8_t b38; /* +38 */
    uint8_t unknown_39[3];
    uint8_t b3C; /* +3C */
    uint8_t unknown_3D[15];
    int16_t w4C; /* +4C */
    uint8_t unknown_4E[20];
    uint8_t b62; /* +62 */
    uint8_t unknown_63[3];
    int16_t w66; /* +66 */
    int16_t w68; /* +68 */
    int16_t w6A; /* +6A */
    int16_t w6C; /* +6C */
    int16_t w6E; /* +6E */
} Shape_w0_b1_w2_and_14_more_687f20;
GAME_RECORD_SIZE(Shape_w0_b1_w2_and_14_more_687f20, 0x70);
GAME_FIELD_AT(Shape_w0_b1_w2_and_14_more_687f20, w0, u00.w0, 0x00);
GAME_FIELD_AT(Shape_w0_b1_w2_and_14_more_687f20, b1, u00.s00.b1, 0x01);
GAME_FIELD_AT(Shape_w0_b1_w2_and_14_more_687f20, w2, w2, 0x02);
GAME_FIELD_AT(Shape_w0_b1_w2_and_14_more_687f20, b4, b4, 0x04);
GAME_FIELD_AT(Shape_w0_b1_w2_and_14_more_687f20, l14, l14, 0x14);
GAME_FIELD_AT(Shape_w0_b1_w2_and_14_more_687f20, l18, l18, 0x18);
GAME_FIELD_AT(Shape_w0_b1_w2_and_14_more_687f20, l1C, l1C, 0x1C);
GAME_FIELD_AT(Shape_w0_b1_w2_and_14_more_687f20, b20, b20, 0x20);
GAME_FIELD_AT(Shape_w0_b1_w2_and_14_more_687f20, b38, b38, 0x38);
GAME_FIELD_AT(Shape_w0_b1_w2_and_14_more_687f20, b3C, b3C, 0x3C);
GAME_FIELD_AT(Shape_w0_b1_w2_and_14_more_687f20, w4C, w4C, 0x4C);
GAME_FIELD_AT(Shape_w0_b1_w2_and_14_more_687f20, b62, b62, 0x62);
GAME_FIELD_AT(Shape_w0_b1_w2_and_14_more_687f20, w66, w66, 0x66);
GAME_FIELD_AT(Shape_w0_b1_w2_and_14_more_687f20, w68, w68, 0x68);
GAME_FIELD_AT(Shape_w0_b1_w2_and_14_more_687f20, w6A, w6A, 0x6A);
GAME_FIELD_AT(Shape_w0_b1_w2_and_14_more_687f20, w6C, w6C, 0x6C);
GAME_FIELD_AT(Shape_w0_b1_w2_and_14_more_687f20, w6E, w6E, 0x6E);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_b1_b5E {
    uint8_t unknown_00[1];
    uint8_t b1; /* +01 */
    uint8_t unknown_02[92];
    uint8_t b5E; /* +5E */
} Shape_b1_b5E;
GAME_RECORD_SIZE(Shape_b1_b5E, 0x5F);
GAME_FIELD_AT(Shape_b1_b5E, b1, b1, 0x01);
GAME_FIELD_AT(Shape_b1_b5E, b5E, b5E, 0x5E);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_w2_l14_l18_and_4_more_166fd0 {
    uint8_t unknown_00[2];
    uint16_t w2; /* +02 */
    uint8_t unknown_04[16];
    int32_t l14; /* +14 */
    int32_t l18; /* +18 */
    int32_t l1C; /* +1C */
    uint8_t unknown_20[28];
    uint8_t b3C; /* +3C */
    uint8_t unknown_3D[1];
    int32_t l3E; /* +3E */
    uint8_t unknown_42[44];
    int16_t w6E; /* +6E */
} Shape_w2_l14_l18_and_4_more_166fd0;
GAME_RECORD_SIZE(Shape_w2_l14_l18_and_4_more_166fd0, 0x70);
GAME_FIELD_AT(Shape_w2_l14_l18_and_4_more_166fd0, w2, w2, 0x02);
GAME_FIELD_AT(Shape_w2_l14_l18_and_4_more_166fd0, l14, l14, 0x14);
GAME_FIELD_AT(Shape_w2_l14_l18_and_4_more_166fd0, l18, l18, 0x18);
GAME_FIELD_AT(Shape_w2_l14_l18_and_4_more_166fd0, l1C, l1C, 0x1C);
GAME_FIELD_AT(Shape_w2_l14_l18_and_4_more_166fd0, b3C, b3C, 0x3C);
GAME_FIELD_AT(Shape_w2_l14_l18_and_4_more_166fd0, l3E, l3E, 0x3E);
GAME_FIELD_AT(Shape_w2_l14_l18_and_4_more_166fd0, w6E, w6E, 0x6E);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_b12_w38_w3C_w44 {
    uint8_t unknown_00[18];
    uint8_t b12; /* +12 */
    uint8_t unknown_13[37];
    uint16_t w38; /* +38 */
    uint8_t unknown_3A[2];
    uint16_t w3C; /* +3C */
    uint8_t unknown_3E[6];
    uint16_t w44; /* +44 */
} Shape_b12_w38_w3C_w44;
GAME_RECORD_SIZE(Shape_b12_w38_w3C_w44, 0x46);
GAME_FIELD_AT(Shape_b12_w38_w3C_w44, b12, b12, 0x12);
GAME_FIELD_AT(Shape_b12_w38_w3C_w44, w38, w38, 0x38);
GAME_FIELD_AT(Shape_b12_w38_w3C_w44, w3C, w3C, 0x3C);
GAME_FIELD_AT(Shape_b12_w38_w3C_w44, w44, w44, 0x44);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_w0_l14_b38_w4C_b62 {
    uint16_t w0; /* +00 */
    uint8_t unknown_02[18];
    int32_t l14; /* +14 */
    uint8_t unknown_18[32];
    uint8_t b38; /* +38 */
    uint8_t unknown_39[19];
    int16_t w4C; /* +4C */
    uint8_t unknown_4E[20];
    uint8_t b62; /* +62 */
} Shape_w0_l14_b38_w4C_b62;
GAME_RECORD_SIZE(Shape_w0_l14_b38_w4C_b62, 0x63);
GAME_FIELD_AT(Shape_w0_l14_b38_w4C_b62, w0, w0, 0x00);
GAME_FIELD_AT(Shape_w0_l14_b38_w4C_b62, l14, l14, 0x14);
GAME_FIELD_AT(Shape_w0_l14_b38_w4C_b62, b38, b38, 0x38);
GAME_FIELD_AT(Shape_w0_l14_b38_w4C_b62, w4C, w4C, 0x4C);
GAME_FIELD_AT(Shape_w0_l14_b38_w4C_b62, b62, b62, 0x62);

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
typedef struct GAME_PACKED Shape_b0_w0_w4_w38 {
    union GAME_PACKED {
        uint16_t w0;
        uint8_t b0;
    } u00; /* +00 */
    uint8_t unknown_02[2];
    uint16_t w4; /* +04 */
    uint8_t unknown_06[50];
    uint16_t w38; /* +38 */
} Shape_b0_w0_w4_w38;
GAME_RECORD_SIZE(Shape_b0_w0_w4_w38, 0x3A);
GAME_FIELD_AT(Shape_b0_w0_w4_w38, b0, u00.b0, 0x00);
GAME_FIELD_AT(Shape_b0_w0_w4_w38, w0, u00.w0, 0x00);
GAME_FIELD_AT(Shape_b0_w0_w4_w38, w4, w4, 0x04);
GAME_FIELD_AT(Shape_b0_w0_w4_w38, w38, w38, 0x38);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_b6_b12_w38 {
    uint8_t unknown_00[6];
    uint8_t b6; /* +06 */
    uint8_t unknown_07[11];
    uint8_t b12; /* +12 */
    uint8_t unknown_13[37];
    uint16_t w38; /* +38 */
} Shape_b6_b12_w38;
GAME_RECORD_SIZE(Shape_b6_b12_w38, 0x3A);
GAME_FIELD_AT(Shape_b6_b12_w38, b6, b6, 0x06);
GAME_FIELD_AT(Shape_b6_b12_w38, b12, b12, 0x12);
GAME_FIELD_AT(Shape_b6_b12_w38, w38, w38, 0x38);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_wn2_w0 {
    uint16_t wn2; /* +00 */
    uint16_t w0; /* +02 */
} Shape_wn2_w0;
GAME_RECORD_SIZE(Shape_wn2_w0, 0x04);
/* The base address points 0x2 bytes into Shape_wn2_w0: locals lie below it. */
GAME_FIELD_AT(Shape_wn2_w0, wn2, wn2, 0x00);
GAME_FIELD_AT(Shape_wn2_w0, w0, w0, 0x02);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_b0_l0_l4_and_5_more_9fd2a3 {
    union GAME_PACKED {
        uint32_t l0;
        uint8_t b0;
    } u00; /* +00 */
    uint32_t l4; /* +04 */
    uint32_t l8; /* +08 */
    uint8_t unknown_0C[26];
    uint16_t w26; /* +26 */
    uint16_t w28; /* +28 */
    uint8_t unknown_2A[6];
    uint16_t w30; /* +30 */
    uint16_t w32; /* +32 */
} Shape_b0_l0_l4_and_5_more_9fd2a3;
GAME_RECORD_SIZE(Shape_b0_l0_l4_and_5_more_9fd2a3, 0x34);
GAME_FIELD_AT(Shape_b0_l0_l4_and_5_more_9fd2a3, b0, u00.b0, 0x00);
GAME_FIELD_AT(Shape_b0_l0_l4_and_5_more_9fd2a3, l0, u00.l0, 0x00);
GAME_FIELD_AT(Shape_b0_l0_l4_and_5_more_9fd2a3, l4, l4, 0x04);
GAME_FIELD_AT(Shape_b0_l0_l4_and_5_more_9fd2a3, l8, l8, 0x08);
GAME_FIELD_AT(Shape_b0_l0_l4_and_5_more_9fd2a3, w26, w26, 0x26);
GAME_FIELD_AT(Shape_b0_l0_l4_and_5_more_9fd2a3, w28, w28, 0x28);
GAME_FIELD_AT(Shape_b0_l0_l4_and_5_more_9fd2a3, w30, w30, 0x30);
GAME_FIELD_AT(Shape_b0_l0_l4_and_5_more_9fd2a3, w32, w32, 0x32);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_w0_w6_w8_and_4_more_72db24 {
    uint16_t w0; /* +00 */
    uint8_t unknown_02[4];
    uint16_t w6; /* +06 */
    uint16_t w8; /* +08 */
    uint8_t unknown_0A[2];
    int16_t wC; /* +0C */
    int16_t wE; /* +0E */
    uint32_t l10; /* +10 */
    uint8_t unknown_14[103];
    uint8_t b7B; /* +7B */
} Shape_w0_w6_w8_and_4_more_72db24;
GAME_RECORD_SIZE(Shape_w0_w6_w8_and_4_more_72db24, 0x7C);
GAME_FIELD_AT(Shape_w0_w6_w8_and_4_more_72db24, w0, w0, 0x00);
GAME_FIELD_AT(Shape_w0_w6_w8_and_4_more_72db24, w6, w6, 0x06);
GAME_FIELD_AT(Shape_w0_w6_w8_and_4_more_72db24, w8, w8, 0x08);
GAME_FIELD_AT(Shape_w0_w6_w8_and_4_more_72db24, wC, wC, 0x0C);
GAME_FIELD_AT(Shape_w0_w6_w8_and_4_more_72db24, wE, wE, 0x0E);
GAME_FIELD_AT(Shape_w0_w6_w8_and_4_more_72db24, l10, l10, 0x10);
GAME_FIELD_AT(Shape_w0_w6_w8_and_4_more_72db24, b7B, b7B, 0x7B);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_b0_b20_w6C_w6E {
    uint8_t b0; /* +00 */
    uint8_t unknown_01[31];
    uint8_t b20; /* +20 */
    uint8_t unknown_21[75];
    int16_t w6C; /* +6C */
    uint16_t w6E; /* +6E */
} Shape_b0_b20_w6C_w6E;
GAME_RECORD_SIZE(Shape_b0_b20_w6C_w6E, 0x70);
GAME_FIELD_AT(Shape_b0_b20_w6C_w6E, b0, b0, 0x00);
GAME_FIELD_AT(Shape_b0_b20_w6C_w6E, b20, b20, 0x20);
GAME_FIELD_AT(Shape_b0_b20_w6C_w6E, w6C, w6C, 0x6C);
GAME_FIELD_AT(Shape_b0_b20_w6C_w6E, w6E, w6E, 0x6E);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_w0_w2_b5_b20_b62 {
    uint16_t w0; /* +00 */
    uint16_t w2; /* +02 */
    uint8_t unknown_04[1];
    uint8_t b5; /* +05 */
    uint8_t unknown_06[26];
    uint8_t b20; /* +20 */
    uint8_t unknown_21[65];
    uint8_t b62; /* +62 */
} Shape_w0_w2_b5_b20_b62;
GAME_RECORD_SIZE(Shape_w0_w2_b5_b20_b62, 0x63);
GAME_FIELD_AT(Shape_w0_w2_b5_b20_b62, w0, w0, 0x00);
GAME_FIELD_AT(Shape_w0_w2_b5_b20_b62, w2, w2, 0x02);
GAME_FIELD_AT(Shape_w0_w2_b5_b20_b62, b5, b5, 0x05);
GAME_FIELD_AT(Shape_w0_w2_b5_b20_b62, b20, b20, 0x20);
GAME_FIELD_AT(Shape_w0_w2_b5_b20_b62, b62, b62, 0x62);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_ln28_wn22_ln14_ln10_lnC {
    uint32_t ln28; /* +00 */
    uint8_t unknown_04[2];
    uint16_t wn22; /* +06 */
    uint8_t unknown_08[12];
    uint32_t ln14; /* +14 */
    uint32_t ln10; /* +18 */
    uint32_t lnC; /* +1C */
} Shape_ln28_wn22_ln14_ln10_lnC;
GAME_RECORD_SIZE(Shape_ln28_wn22_ln14_ln10_lnC, 0x20);
/* The base address points 0x28 bytes into Shape_ln28_wn22_ln14_ln10_lnC: locals lie below it. */
GAME_FIELD_AT(Shape_ln28_wn22_ln14_ln10_lnC, ln28, ln28, 0x00);
GAME_FIELD_AT(Shape_ln28_wn22_ln14_ln10_lnC, wn22, wn22, 0x06);
GAME_FIELD_AT(Shape_ln28_wn22_ln14_ln10_lnC, ln14, ln14, 0x14);
GAME_FIELD_AT(Shape_ln28_wn22_ln14_ln10_lnC, ln10, ln10, 0x18);
GAME_FIELD_AT(Shape_ln28_wn22_ln14_ln10_lnC, lnC, lnC, 0x1C);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_b19_w3A_w3C {
    uint8_t unknown_00[25];
    uint8_t b19; /* +19 */
    uint8_t unknown_1A[32];
    uint16_t w3A; /* +3A */
    uint16_t w3C; /* +3C */
} Shape_b19_w3A_w3C;
GAME_RECORD_SIZE(Shape_b19_w3A_w3C, 0x3E);
GAME_FIELD_AT(Shape_b19_w3A_w3C, b19, b19, 0x19);
GAME_FIELD_AT(Shape_b19_w3A_w3C, w3A, w3A, 0x3A);
GAME_FIELD_AT(Shape_b19_w3A_w3C, w3C, w3C, 0x3C);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_b4_w4A_b63 {
    uint8_t unknown_00[4];
    uint8_t b4; /* +04 */
    uint8_t unknown_05[69];
    int16_t w4A; /* +4A */
    uint8_t unknown_4C[23];
    uint8_t b63; /* +63 */
} Shape_b4_w4A_b63;
GAME_RECORD_SIZE(Shape_b4_w4A_b63, 0x64);
GAME_FIELD_AT(Shape_b4_w4A_b63, b4, b4, 0x04);
GAME_FIELD_AT(Shape_b4_w4A_b63, w4A, w4A, 0x4A);
GAME_FIELD_AT(Shape_b4_w4A_b63, b63, b63, 0x63);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_b0_b12_w38 {
    uint8_t b0; /* +00 */
    uint8_t unknown_01[17];
    uint8_t b12; /* +12 */
    uint8_t unknown_13[37];
    uint16_t w38; /* +38 */
} Shape_b0_b12_w38;
GAME_RECORD_SIZE(Shape_b0_b12_w38, 0x3A);
GAME_FIELD_AT(Shape_b0_b12_w38, b0, b0, 0x00);
GAME_FIELD_AT(Shape_b0_b12_w38, b12, b12, 0x12);
GAME_FIELD_AT(Shape_b0_b12_w38, w38, w38, 0x38);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_w0_b12_w38_w3C_w40_w44 {
    uint16_t w0; /* +00 */
    uint8_t unknown_02[16];
    uint8_t b12; /* +12 */
    uint8_t unknown_13[37];
    uint16_t w38; /* +38 */
    uint8_t unknown_3A[2];
    uint16_t w3C; /* +3C */
    uint8_t unknown_3E[2];
    uint16_t w40; /* +40 */
    uint8_t unknown_42[2];
    uint16_t w44; /* +44 */
} Shape_w0_b12_w38_w3C_w40_w44;
GAME_RECORD_SIZE(Shape_w0_b12_w38_w3C_w40_w44, 0x46);
GAME_FIELD_AT(Shape_w0_b12_w38_w3C_w40_w44, w0, w0, 0x00);
GAME_FIELD_AT(Shape_w0_b12_w38_w3C_w40_w44, b12, b12, 0x12);
GAME_FIELD_AT(Shape_w0_b12_w38_w3C_w40_w44, w38, w38, 0x38);
GAME_FIELD_AT(Shape_w0_b12_w38_w3C_w40_w44, w3C, w3C, 0x3C);
GAME_FIELD_AT(Shape_w0_b12_w38_w3C_w40_w44, w40, w40, 0x40);
GAME_FIELD_AT(Shape_w0_b12_w38_w3C_w40_w44, w44, w44, 0x44);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_w0_b20 {
    uint16_t w0; /* +00 */
    uint8_t unknown_02[30];
    uint8_t b20; /* +20 */
} Shape_w0_b20;
GAME_RECORD_SIZE(Shape_w0_b20, 0x21);
GAME_FIELD_AT(Shape_w0_b20, w0, w0, 0x00);
GAME_FIELD_AT(Shape_w0_b20, b20, b20, 0x20);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_b0_w4_b6_and_5_more_fb4583 {
    uint8_t b0; /* +00 */
    uint8_t unknown_01[3];
    uint16_t w4; /* +04 */
    uint8_t b6; /* +06 */
    uint8_t unknown_07[11];
    uint8_t b12; /* +12 */
    uint8_t unknown_13[37];
    uint16_t w38; /* +38 */
    uint8_t unknown_3A[2];
    uint16_t w3C; /* +3C */
    uint8_t unknown_3E[2];
    uint16_t w40; /* +40 */
    uint8_t unknown_42[2];
    uint16_t w44; /* +44 */
} Shape_b0_w4_b6_and_5_more_fb4583;
GAME_RECORD_SIZE(Shape_b0_w4_b6_and_5_more_fb4583, 0x46);
GAME_FIELD_AT(Shape_b0_w4_b6_and_5_more_fb4583, b0, b0, 0x00);
GAME_FIELD_AT(Shape_b0_w4_b6_and_5_more_fb4583, w4, w4, 0x04);
GAME_FIELD_AT(Shape_b0_w4_b6_and_5_more_fb4583, b6, b6, 0x06);
GAME_FIELD_AT(Shape_b0_w4_b6_and_5_more_fb4583, b12, b12, 0x12);
GAME_FIELD_AT(Shape_b0_w4_b6_and_5_more_fb4583, w38, w38, 0x38);
GAME_FIELD_AT(Shape_b0_w4_b6_and_5_more_fb4583, w3C, w3C, 0x3C);
GAME_FIELD_AT(Shape_b0_w4_b6_and_5_more_fb4583, w40, w40, 0x40);
GAME_FIELD_AT(Shape_b0_w4_b6_and_5_more_fb4583, w44, w44, 0x44);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_b0_b6_b7_b12_w38 {
    uint8_t b0; /* +00 */
    uint8_t unknown_01[5];
    uint8_t b6; /* +06 */
    uint8_t b7; /* +07 */
    uint8_t unknown_08[10];
    uint8_t b12; /* +12 */
    uint8_t unknown_13[37];
    uint16_t w38; /* +38 */
} Shape_b0_b6_b7_b12_w38;
GAME_RECORD_SIZE(Shape_b0_b6_b7_b12_w38, 0x3A);
GAME_FIELD_AT(Shape_b0_b6_b7_b12_w38, b0, b0, 0x00);
GAME_FIELD_AT(Shape_b0_b6_b7_b12_w38, b6, b6, 0x06);
GAME_FIELD_AT(Shape_b0_b6_b7_b12_w38, b7, b7, 0x07);
GAME_FIELD_AT(Shape_b0_b6_b7_b12_w38, b12, b12, 0x12);
GAME_FIELD_AT(Shape_b0_b6_b7_b12_w38, w38, w38, 0x38);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_w0_b1_w6_and_7_more_fb1652 {
    union GAME_PACKED {
        uint16_t w0;
        struct GAME_PACKED {
            uint8_t unknown_00[1];
            uint8_t b1;
        } s00;
    } u00; /* +00 */
    uint8_t unknown_02[4];
    uint16_t w6; /* +06 */
    uint8_t unknown_08[4];
    uint16_t wC; /* +0C */
    uint8_t unknown_0E[6];
    int32_t l14; /* +14 */
    int32_t l18; /* +18 */
    int32_t l1C; /* +1C */
    uint8_t b20; /* +20 */
    uint8_t unknown_21[43];
    int16_t w4C; /* +4C */
    uint8_t unknown_4E[20];
    uint8_t b62; /* +62 */
} Shape_w0_b1_w6_and_7_more_fb1652;
GAME_RECORD_SIZE(Shape_w0_b1_w6_and_7_more_fb1652, 0x63);
GAME_FIELD_AT(Shape_w0_b1_w6_and_7_more_fb1652, w0, u00.w0, 0x00);
GAME_FIELD_AT(Shape_w0_b1_w6_and_7_more_fb1652, b1, u00.s00.b1, 0x01);
GAME_FIELD_AT(Shape_w0_b1_w6_and_7_more_fb1652, w6, w6, 0x06);
GAME_FIELD_AT(Shape_w0_b1_w6_and_7_more_fb1652, wC, wC, 0x0C);
GAME_FIELD_AT(Shape_w0_b1_w6_and_7_more_fb1652, l14, l14, 0x14);
GAME_FIELD_AT(Shape_w0_b1_w6_and_7_more_fb1652, l18, l18, 0x18);
GAME_FIELD_AT(Shape_w0_b1_w6_and_7_more_fb1652, l1C, l1C, 0x1C);
GAME_FIELD_AT(Shape_w0_b1_w6_and_7_more_fb1652, b20, b20, 0x20);
GAME_FIELD_AT(Shape_w0_b1_w6_and_7_more_fb1652, w4C, w4C, 0x4C);
GAME_FIELD_AT(Shape_w0_b1_w6_and_7_more_fb1652, b62, b62, 0x62);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_w0_w2_w6_wC_w6C {
    uint16_t w0; /* +00 */
    uint16_t w2; /* +02 */
    uint8_t unknown_04[2];
    uint16_t w6; /* +06 */
    uint8_t unknown_08[4];
    uint16_t wC; /* +0C */
    uint8_t unknown_0E[94];
    uint16_t w6C; /* +6C */
} Shape_w0_w2_w6_wC_w6C;
GAME_RECORD_SIZE(Shape_w0_w2_w6_wC_w6C, 0x6E);
GAME_FIELD_AT(Shape_w0_w2_w6_wC_w6C, w0, w0, 0x00);
GAME_FIELD_AT(Shape_w0_w2_w6_wC_w6C, w2, w2, 0x02);
GAME_FIELD_AT(Shape_w0_w2_w6_wC_w6C, w6, w6, 0x06);
GAME_FIELD_AT(Shape_w0_w2_w6_wC_w6C, wC, wC, 0x0C);
GAME_FIELD_AT(Shape_w0_w2_w6_wC_w6C, w6C, w6C, 0x6C);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_w0_l14_l18_l1C_w4C_b62 {
    uint16_t w0; /* +00 */
    uint8_t unknown_02[18];
    int32_t l14; /* +14 */
    int32_t l18; /* +18 */
    int32_t l1C; /* +1C */
    uint8_t unknown_20[44];
    int16_t w4C; /* +4C */
    uint8_t unknown_4E[20];
    uint8_t b62; /* +62 */
} Shape_w0_l14_l18_l1C_w4C_b62;
GAME_RECORD_SIZE(Shape_w0_l14_l18_l1C_w4C_b62, 0x63);
GAME_FIELD_AT(Shape_w0_l14_l18_l1C_w4C_b62, w0, w0, 0x00);
GAME_FIELD_AT(Shape_w0_l14_l18_l1C_w4C_b62, l14, l14, 0x14);
GAME_FIELD_AT(Shape_w0_l14_l18_l1C_w4C_b62, l18, l18, 0x18);
GAME_FIELD_AT(Shape_w0_l14_l18_l1C_w4C_b62, l1C, l1C, 0x1C);
GAME_FIELD_AT(Shape_w0_l14_l18_l1C_w4C_b62, w4C, w4C, 0x4C);
GAME_FIELD_AT(Shape_w0_l14_l18_l1C_w4C_b62, b62, b62, 0x62);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_w0_w2_w4C_b62 {
    uint16_t w0; /* +00 */
    uint16_t w2; /* +02 */
    uint8_t unknown_04[72];
    int16_t w4C; /* +4C */
    uint8_t unknown_4E[20];
    uint8_t b62; /* +62 */
} Shape_w0_w2_w4C_b62;
GAME_RECORD_SIZE(Shape_w0_w2_w4C_b62, 0x63);
GAME_FIELD_AT(Shape_w0_w2_w4C_b62, w0, w0, 0x00);
GAME_FIELD_AT(Shape_w0_w2_w4C_b62, w2, w2, 0x02);
GAME_FIELD_AT(Shape_w0_w2_w4C_b62, w4C, w4C, 0x4C);
GAME_FIELD_AT(Shape_w0_w2_w4C_b62, b62, b62, 0x62);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_l14_l18_l1C {
    uint8_t unknown_00[20];
    int32_t l14; /* +14 */
    int32_t l18; /* +18 */
    int32_t l1C; /* +1C */
} Shape_l14_l18_l1C;
GAME_RECORD_SIZE(Shape_l14_l18_l1C, 0x20);
GAME_FIELD_AT(Shape_l14_l18_l1C, l14, l14, 0x14);
GAME_FIELD_AT(Shape_l14_l18_l1C, l18, l18, 0x18);
GAME_FIELD_AT(Shape_l14_l18_l1C, l1C, l1C, 0x1C);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_w0_b1_b5_and_14_more_af83c8 {
    union GAME_PACKED {
        uint16_t w0;
        struct GAME_PACKED {
            uint8_t unknown_00[1];
            uint8_t b1;
        } s00;
    } u00; /* +00 */
    uint8_t unknown_02[3];
    uint8_t b5; /* +05 */
    int16_t w6; /* +06 */
    int16_t w8; /* +08 */
    uint8_t unknown_0A[10];
    uint32_t l14; /* +14 */
    int32_t l18; /* +18 */
    uint8_t unknown_1C[28];
    uint8_t b38; /* +38 */
    uint8_t unknown_39[3];
    uint8_t b3C; /* +3C */
    uint8_t unknown_3D[5];
    int32_t l42; /* +42 */
    uint8_t unknown_46[6];
    int16_t w4C; /* +4C */
    uint8_t unknown_4E[15];
    uint8_t b5D; /* +5D */
    uint8_t unknown_5E[4];
    uint8_t b62; /* +62 */
    uint8_t unknown_63[3];
    int16_t w66; /* +66 */
    uint8_t unknown_68[2];
    int16_t w6A; /* +6A */
    int16_t w6C; /* +6C */
    uint8_t unknown_6E[12];
    uint8_t b7A; /* +7A */
} Shape_w0_b1_b5_and_14_more_af83c8;
GAME_RECORD_SIZE(Shape_w0_b1_b5_and_14_more_af83c8, 0x7B);
GAME_FIELD_AT(Shape_w0_b1_b5_and_14_more_af83c8, w0, u00.w0, 0x00);
GAME_FIELD_AT(Shape_w0_b1_b5_and_14_more_af83c8, b1, u00.s00.b1, 0x01);
GAME_FIELD_AT(Shape_w0_b1_b5_and_14_more_af83c8, b5, b5, 0x05);
GAME_FIELD_AT(Shape_w0_b1_b5_and_14_more_af83c8, w6, w6, 0x06);
GAME_FIELD_AT(Shape_w0_b1_b5_and_14_more_af83c8, w8, w8, 0x08);
GAME_FIELD_AT(Shape_w0_b1_b5_and_14_more_af83c8, l14, l14, 0x14);
GAME_FIELD_AT(Shape_w0_b1_b5_and_14_more_af83c8, l18, l18, 0x18);
GAME_FIELD_AT(Shape_w0_b1_b5_and_14_more_af83c8, b38, b38, 0x38);
GAME_FIELD_AT(Shape_w0_b1_b5_and_14_more_af83c8, b3C, b3C, 0x3C);
GAME_FIELD_AT(Shape_w0_b1_b5_and_14_more_af83c8, l42, l42, 0x42);
GAME_FIELD_AT(Shape_w0_b1_b5_and_14_more_af83c8, w4C, w4C, 0x4C);
GAME_FIELD_AT(Shape_w0_b1_b5_and_14_more_af83c8, b5D, b5D, 0x5D);
GAME_FIELD_AT(Shape_w0_b1_b5_and_14_more_af83c8, b62, b62, 0x62);
GAME_FIELD_AT(Shape_w0_b1_b5_and_14_more_af83c8, w66, w66, 0x66);
GAME_FIELD_AT(Shape_w0_b1_b5_and_14_more_af83c8, w6A, w6A, 0x6A);
GAME_FIELD_AT(Shape_w0_b1_b5_and_14_more_af83c8, w6C, w6C, 0x6C);
GAME_FIELD_AT(Shape_w0_b1_b5_and_14_more_af83c8, b7A, b7A, 0x7A);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_w10_b12_w3A_w3C {
    uint8_t unknown_00[16];
    uint16_t w10; /* +10 */
    uint8_t b12; /* +12 */
    uint8_t unknown_13[39];
    uint16_t w3A; /* +3A */
    uint16_t w3C; /* +3C */
} Shape_w10_b12_w3A_w3C;
GAME_RECORD_SIZE(Shape_w10_b12_w3A_w3C, 0x3E);
GAME_FIELD_AT(Shape_w10_b12_w3A_w3C, w10, w10, 0x10);
GAME_FIELD_AT(Shape_w10_b12_w3A_w3C, b12, b12, 0x12);
GAME_FIELD_AT(Shape_w10_b12_w3A_w3C, w3A, w3A, 0x3A);
GAME_FIELD_AT(Shape_w10_b12_w3A_w3C, w3C, w3C, 0x3C);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_w0_b12_w3A_w3E_w42 {
    uint16_t w0; /* +00 */
    uint8_t unknown_02[16];
    uint8_t b12; /* +12 */
    uint8_t unknown_13[39];
    uint16_t w3A; /* +3A */
    uint8_t unknown_3C[2];
    uint16_t w3E; /* +3E */
    uint8_t unknown_40[2];
    uint16_t w42; /* +42 */
} Shape_w0_b12_w3A_w3E_w42;
GAME_RECORD_SIZE(Shape_w0_b12_w3A_w3E_w42, 0x44);
GAME_FIELD_AT(Shape_w0_b12_w3A_w3E_w42, w0, w0, 0x00);
GAME_FIELD_AT(Shape_w0_b12_w3A_w3E_w42, b12, b12, 0x12);
GAME_FIELD_AT(Shape_w0_b12_w3A_w3E_w42, w3A, w3A, 0x3A);
GAME_FIELD_AT(Shape_w0_b12_w3A_w3E_w42, w3E, w3E, 0x3E);
GAME_FIELD_AT(Shape_w0_b12_w3A_w3E_w42, w42, w42, 0x42);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_b1_b5E_b62 {
    uint8_t unknown_00[1];
    uint8_t b1; /* +01 */
    uint8_t unknown_02[92];
    uint8_t b5E; /* +5E */
    uint8_t unknown_5F[3];
    uint8_t b62; /* +62 */
} Shape_b1_b5E_b62;
GAME_RECORD_SIZE(Shape_b1_b5E_b62, 0x63);
GAME_FIELD_AT(Shape_b1_b5E_b62, b1, b1, 0x01);
GAME_FIELD_AT(Shape_b1_b5E_b62, b5E, b5E, 0x5E);
GAME_FIELD_AT(Shape_b1_b5E_b62, b62, b62, 0x62);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_w0_b3C_w4C {
    uint16_t w0; /* +00 */
    uint8_t unknown_02[58];
    uint8_t b3C; /* +3C */
    uint8_t unknown_3D[15];
    int16_t w4C; /* +4C */
} Shape_w0_b3C_w4C;
GAME_RECORD_SIZE(Shape_w0_b3C_w4C, 0x4E);
GAME_FIELD_AT(Shape_w0_b3C_w4C, w0, w0, 0x00);
GAME_FIELD_AT(Shape_w0_b3C_w4C, b3C, b3C, 0x3C);
GAME_FIELD_AT(Shape_w0_b3C_w4C, w4C, w4C, 0x4C);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_l0_l4_l8_lC_l10 {
    uint32_t l0; /* +00 */
    uint32_t l4; /* +04 */
    uint32_t l8; /* +08 */
    uint32_t lC; /* +0C */
    uint32_t l10; /* +10 */
} Shape_l0_l4_l8_lC_l10;
GAME_RECORD_SIZE(Shape_l0_l4_l8_lC_l10, 0x14);
GAME_FIELD_AT(Shape_l0_l4_l8_lC_l10, l0, l0, 0x00);
GAME_FIELD_AT(Shape_l0_l4_l8_lC_l10, l4, l4, 0x04);
GAME_FIELD_AT(Shape_l0_l4_l8_lC_l10, l8, l8, 0x08);
GAME_FIELD_AT(Shape_l0_l4_l8_lC_l10, lC, lC, 0x0C);
GAME_FIELD_AT(Shape_l0_l4_l8_lC_l10, l10, l10, 0x10);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_w2C_l34_b3A {
    uint8_t unknown_00[44];
    uint16_t w2C; /* +2C */
    uint8_t unknown_2E[6];
    uint32_t l34; /* +34 */
    uint8_t unknown_38[2];
    uint8_t b3A; /* +3A */
} Shape_w2C_l34_b3A;
GAME_RECORD_SIZE(Shape_w2C_l34_b3A, 0x3B);
GAME_FIELD_AT(Shape_w2C_l34_b3A, w2C, w2C, 0x2C);
GAME_FIELD_AT(Shape_w2C_l34_b3A, l34, l34, 0x34);
GAME_FIELD_AT(Shape_w2C_l34_b3A, b3A, b3A, 0x3A);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_b1_b3_l14_w6C {
    uint8_t unknown_00[1];
    uint8_t b1; /* +01 */
    uint8_t unknown_02[1];
    uint8_t b3; /* +03 */
    uint8_t unknown_04[16];
    uint32_t l14; /* +14 */
    uint8_t unknown_18[84];
    uint16_t w6C; /* +6C */
} Shape_b1_b3_l14_w6C;
GAME_RECORD_SIZE(Shape_b1_b3_l14_w6C, 0x6E);
GAME_FIELD_AT(Shape_b1_b3_l14_w6C, b1, b1, 0x01);
GAME_FIELD_AT(Shape_b1_b3_l14_w6C, b3, b3, 0x03);
GAME_FIELD_AT(Shape_b1_b3_l14_w6C, l14, l14, 0x14);
GAME_FIELD_AT(Shape_b1_b3_l14_w6C, w6C, w6C, 0x6C);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_b0_l18_w68_w6E {
    uint8_t b0; /* +00 */
    uint8_t unknown_01[23];
    int32_t l18; /* +18 */
    uint8_t unknown_1C[76];
    int16_t w68; /* +68 */
    uint8_t unknown_6A[4];
    int16_t w6E; /* +6E */
} Shape_b0_l18_w68_w6E;
GAME_RECORD_SIZE(Shape_b0_l18_w68_w6E, 0x70);
GAME_FIELD_AT(Shape_b0_l18_w68_w6E, b0, b0, 0x00);
GAME_FIELD_AT(Shape_b0_l18_w68_w6E, l18, l18, 0x18);
GAME_FIELD_AT(Shape_b0_l18_w68_w6E, w68, w68, 0x68);
GAME_FIELD_AT(Shape_b0_l18_w68_w6E, w6E, w6E, 0x6E);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_w0_l14_w4C {
    uint16_t w0; /* +00 */
    uint8_t unknown_02[18];
    int32_t l14; /* +14 */
    uint8_t unknown_18[52];
    int16_t w4C; /* +4C */
} Shape_w0_l14_w4C;
GAME_RECORD_SIZE(Shape_w0_l14_w4C, 0x4E);
GAME_FIELD_AT(Shape_w0_l14_w4C, w0, w0, 0x00);
GAME_FIELD_AT(Shape_w0_l14_w4C, l14, l14, 0x14);
GAME_FIELD_AT(Shape_w0_l14_w4C, w4C, w4C, 0x4C);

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

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_b8_b9_wA {
    uint8_t unknown_00[8];
    uint8_t b8; /* +08 */
    uint8_t b9; /* +09 */
    int16_t wA; /* +0A */
} Shape_b8_b9_wA;
GAME_RECORD_SIZE(Shape_b8_b9_wA, 0x0C);
GAME_FIELD_AT(Shape_b8_b9_wA, b8, b8, 0x08);
GAME_FIELD_AT(Shape_b8_b9_wA, b9, b9, 0x09);
GAME_FIELD_AT(Shape_b8_b9_wA, wA, wA, 0x0A);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_w0_w92_bA4 {
    uint16_t w0; /* +00 */
    uint8_t unknown_02[144];
    int16_t w92; /* +92 */
    uint8_t unknown_94[16];
    uint8_t bA4; /* +A4 */
} Shape_w0_w92_bA4;
GAME_RECORD_SIZE(Shape_w0_w92_bA4, 0xA5);
GAME_FIELD_AT(Shape_w0_w92_bA4, w0, w0, 0x00);
GAME_FIELD_AT(Shape_w0_w92_bA4, w92, w92, 0x92);
GAME_FIELD_AT(Shape_w0_w92_bA4, bA4, bA4, 0xA4);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_b12_w38 {
    uint8_t unknown_00[18];
    uint8_t b12; /* +12 */
    uint8_t unknown_13[37];
    uint16_t w38; /* +38 */
} Shape_b12_w38;
GAME_RECORD_SIZE(Shape_b12_w38, 0x3A);
GAME_FIELD_AT(Shape_b12_w38, b12, b12, 0x12);
GAME_FIELD_AT(Shape_b12_w38, w38, w38, 0x38);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_b3_b5_w26_and_6_more_e2fded {
    uint8_t unknown_00[3];
    uint8_t b3; /* +03 */
    uint8_t unknown_04[1];
    uint8_t b5; /* +05 */
    uint8_t unknown_06[32];
    uint16_t w26; /* +26 */
    uint8_t unknown_28[40];
    uint32_t l50; /* +50 */
    uint16_t w54; /* +54 */
    uint32_t l56; /* +56 */
    uint16_t w5A; /* +5A */
    uint8_t unknown_5C[6];
    uint8_t b62; /* +62 */
    uint8_t unknown_63[3];
    uint16_t w66; /* +66 */
} Shape_b3_b5_w26_and_6_more_e2fded;
GAME_RECORD_SIZE(Shape_b3_b5_w26_and_6_more_e2fded, 0x68);
GAME_FIELD_AT(Shape_b3_b5_w26_and_6_more_e2fded, b3, b3, 0x03);
GAME_FIELD_AT(Shape_b3_b5_w26_and_6_more_e2fded, b5, b5, 0x05);
GAME_FIELD_AT(Shape_b3_b5_w26_and_6_more_e2fded, w26, w26, 0x26);
GAME_FIELD_AT(Shape_b3_b5_w26_and_6_more_e2fded, l50, l50, 0x50);
GAME_FIELD_AT(Shape_b3_b5_w26_and_6_more_e2fded, w54, w54, 0x54);
GAME_FIELD_AT(Shape_b3_b5_w26_and_6_more_e2fded, l56, l56, 0x56);
GAME_FIELD_AT(Shape_b3_b5_w26_and_6_more_e2fded, w5A, w5A, 0x5A);
GAME_FIELD_AT(Shape_b3_b5_w26_and_6_more_e2fded, b62, b62, 0x62);
GAME_FIELD_AT(Shape_b3_b5_w26_and_6_more_e2fded, w66, w66, 0x66);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_b1_l14_b62_w6E {
    uint8_t unknown_00[1];
    uint8_t b1; /* +01 */
    uint8_t unknown_02[18];
    uint32_t l14; /* +14 */
    uint8_t unknown_18[74];
    uint8_t b62; /* +62 */
    uint8_t unknown_63[11];
    uint16_t w6E; /* +6E */
} Shape_b1_l14_b62_w6E;
GAME_RECORD_SIZE(Shape_b1_l14_b62_w6E, 0x70);
GAME_FIELD_AT(Shape_b1_l14_b62_w6E, b1, b1, 0x01);
GAME_FIELD_AT(Shape_b1_l14_b62_w6E, l14, l14, 0x14);
GAME_FIELD_AT(Shape_b1_l14_b62_w6E, b62, b62, 0x62);
GAME_FIELD_AT(Shape_b1_l14_b62_w6E, w6E, w6E, 0x6E);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_l14_l1C {
    uint8_t unknown_00[20];
    uint32_t l14; /* +14 */
    uint8_t unknown_18[4];
    uint32_t l1C; /* +1C */
} Shape_l14_l1C;
GAME_RECORD_SIZE(Shape_l14_l1C, 0x20);
GAME_FIELD_AT(Shape_l14_l1C, l14, l14, 0x14);
GAME_FIELD_AT(Shape_l14_l1C, l1C, l1C, 0x1C);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_w0_b12_w14 {
    uint16_t w0; /* +00 */
    uint8_t unknown_02[16];
    uint8_t b12; /* +12 */
    uint8_t unknown_13[1];
    int16_t w14; /* +14 */
} Shape_w0_b12_w14;
GAME_RECORD_SIZE(Shape_w0_b12_w14, 0x16);
GAME_FIELD_AT(Shape_w0_b12_w14, w0, w0, 0x00);
GAME_FIELD_AT(Shape_w0_b12_w14, b12, b12, 0x12);
GAME_FIELD_AT(Shape_w0_b12_w14, w14, w14, 0x14);

#endif
