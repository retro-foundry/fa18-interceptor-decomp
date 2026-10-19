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
typedef struct GAME_PACKED Shape_l4 {
    uint8_t unknown_00[4];
    uint32_t l4; /* +04 */
} Shape_l4;
GAME_RECORD_SIZE(Shape_l4, 0x08);
GAME_FIELD_AT(Shape_l4, l4, l4, 0x04);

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
typedef struct GAME_PACKED Shape_lC {
    uint8_t unknown_00[12];
    uint32_t lC; /* +0C */
} Shape_lC;
GAME_RECORD_SIZE(Shape_lC, 0x10);
GAME_FIELD_AT(Shape_lC, lC, lC, 0x0C);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_w6_w8 {
    uint8_t unknown_00[6];
    uint16_t w6; /* +06 */
    uint16_t w8; /* +08 */
} Shape_w6_w8;
GAME_RECORD_SIZE(Shape_w6_w8, 0x0A);
GAME_FIELD_AT(Shape_w6_w8, w6, w6, 0x06);
GAME_FIELD_AT(Shape_w6_w8, w8, w8, 0x08);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_b0 {
    uint8_t b0; /* +00 */
} Shape_b0;
GAME_RECORD_SIZE(Shape_b0, 0x01);
GAME_FIELD_AT(Shape_b0, b0, b0, 0x00);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_l8_l10_l14_l20 {
    uint8_t unknown_00[8];
    uint32_t l8; /* +08 */
    uint8_t unknown_0C[4];
    uint32_t l10; /* +10 */
    uint32_t l14; /* +14 */
    uint8_t unknown_18[8];
    uint32_t l20; /* +20 */
} Shape_l8_l10_l14_l20;
GAME_RECORD_SIZE(Shape_l8_l10_l14_l20, 0x24);
GAME_FIELD_AT(Shape_l8_l10_l14_l20, l8, l8, 0x08);
GAME_FIELD_AT(Shape_l8_l10_l14_l20, l10, l10, 0x10);
GAME_FIELD_AT(Shape_l8_l10_l14_l20, l14, l14, 0x14);
GAME_FIELD_AT(Shape_l8_l10_l14_l20, l20, l20, 0x20);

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
typedef struct GAME_PACKED Shape_b7C {
    uint8_t unknown_00[124];
    uint8_t b7C; /* +7C */
} Shape_b7C;
GAME_RECORD_SIZE(Shape_b7C, 0x7D);
GAME_FIELD_AT(Shape_b7C, b7C, b7C, 0x7C);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_w0 {
    uint16_t w0; /* +00 */
} Shape_w0;
GAME_RECORD_SIZE(Shape_w0, 0x02);
GAME_FIELD_AT(Shape_w0, w0, w0, 0x00);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_b0_w0 {
    union GAME_PACKED {
        uint16_t w0;
        uint8_t b0;
    } u00; /* +00 */
} Shape_b0_w0;
GAME_RECORD_SIZE(Shape_b0_w0, 0x02);
GAME_FIELD_AT(Shape_b0_w0, b0, u00.b0, 0x00);
GAME_FIELD_AT(Shape_b0_w0, w0, u00.w0, 0x00);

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
typedef struct GAME_PACKED Shape_w0_w2_w4_w6 {
    int16_t w0; /* +00 */
    int16_t w2; /* +02 */
    int16_t w4; /* +04 */
    int16_t w6; /* +06 */
} Shape_w0_w2_w4_w6;
GAME_RECORD_SIZE(Shape_w0_w2_w4_w6, 0x08);
GAME_FIELD_AT(Shape_w0_w2_w4_w6, w0, w0, 0x00);
GAME_FIELD_AT(Shape_w0_w2_w4_w6, w2, w2, 0x02);
GAME_FIELD_AT(Shape_w0_w2_w4_w6, w4, w4, 0x04);
GAME_FIELD_AT(Shape_w0_w2_w4_w6, w6, w6, 0x06);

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
typedef struct GAME_PACKED Shape_w2_w4_w8_wA_wE_w10 {
    uint8_t unknown_00[2];
    uint16_t w2; /* +02 */
    uint16_t w4; /* +04 */
    uint8_t unknown_06[2];
    uint16_t w8; /* +08 */
    uint16_t wA; /* +0A */
    uint8_t unknown_0C[2];
    uint16_t wE; /* +0E */
    uint16_t w10; /* +10 */
} Shape_w2_w4_w8_wA_wE_w10;
GAME_RECORD_SIZE(Shape_w2_w4_w8_wA_wE_w10, 0x12);
GAME_FIELD_AT(Shape_w2_w4_w8_wA_wE_w10, w2, w2, 0x02);
GAME_FIELD_AT(Shape_w2_w4_w8_wA_wE_w10, w4, w4, 0x04);
GAME_FIELD_AT(Shape_w2_w4_w8_wA_wE_w10, w8, w8, 0x08);
GAME_FIELD_AT(Shape_w2_w4_w8_wA_wE_w10, wA, wA, 0x0A);
GAME_FIELD_AT(Shape_w2_w4_w8_wA_wE_w10, wE, wE, 0x0E);
GAME_FIELD_AT(Shape_w2_w4_w8_wA_wE_w10, w10, w10, 0x10);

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
typedef struct GAME_PACKED Shape_b0_l0_w68 {
    union GAME_PACKED {
        uint32_t l0;
        uint8_t b0;
    } u00; /* +00 */
    uint8_t unknown_04[100];
    uint16_t w68; /* +68 */
} Shape_b0_l0_w68;
GAME_RECORD_SIZE(Shape_b0_l0_w68, 0x6A);
GAME_FIELD_AT(Shape_b0_l0_w68, b0, u00.b0, 0x00);
GAME_FIELD_AT(Shape_b0_l0_w68, l0, u00.l0, 0x00);
GAME_FIELD_AT(Shape_b0_l0_w68, w68, w68, 0x68);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_l72 {
    uint8_t unknown_00[114];
    uint32_t l72; /* +72 */
} Shape_l72;
GAME_RECORD_SIZE(Shape_l72, 0x76);
GAME_FIELD_AT(Shape_l72, l72, l72, 0x72);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_w60 {
    uint8_t unknown_00[96];
    uint16_t w60; /* +60 */
} Shape_w60;
GAME_RECORD_SIZE(Shape_w60, 0x62);
GAME_FIELD_AT(Shape_w60, w60, w60, 0x60);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_l14_l18_l1C_and_4_more_a92fcb {
    uint8_t unknown_00[20];
    uint32_t l14; /* +14 */
    int32_t l18; /* +18 */
    uint32_t l1C; /* +1C */
    uint8_t unknown_20[11];
    uint8_t b2B; /* +2B */
    uint8_t unknown_2C[55];
    uint8_t b63; /* +63 */
    uint8_t unknown_64[4];
    int16_t w68; /* +68 */
    uint8_t unknown_6A[8];
    int32_t l72; /* +72 */
} Shape_l14_l18_l1C_and_4_more_a92fcb;
GAME_RECORD_SIZE(Shape_l14_l18_l1C_and_4_more_a92fcb, 0x76);
GAME_FIELD_AT(Shape_l14_l18_l1C_and_4_more_a92fcb, l14, l14, 0x14);
GAME_FIELD_AT(Shape_l14_l18_l1C_and_4_more_a92fcb, l18, l18, 0x18);
GAME_FIELD_AT(Shape_l14_l18_l1C_and_4_more_a92fcb, l1C, l1C, 0x1C);
GAME_FIELD_AT(Shape_l14_l18_l1C_and_4_more_a92fcb, b2B, b2B, 0x2B);
GAME_FIELD_AT(Shape_l14_l18_l1C_and_4_more_a92fcb, b63, b63, 0x63);
GAME_FIELD_AT(Shape_l14_l18_l1C_and_4_more_a92fcb, w68, w68, 0x68);
GAME_FIELD_AT(Shape_l14_l18_l1C_and_4_more_a92fcb, l72, l72, 0x72);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_b0_w0_l0_w2_w4_w6 {
    union GAME_PACKED {
        uint32_t l0;
        struct GAME_PACKED {
            union GAME_PACKED {
                uint16_t w0;
                uint8_t b0;
            } u00;
            uint16_t w2;
        } s00;
    } u00; /* +00 */
    uint16_t w4; /* +04 */
    uint16_t w6; /* +06 */
} Shape_b0_w0_l0_w2_w4_w6;
GAME_RECORD_SIZE(Shape_b0_w0_l0_w2_w4_w6, 0x08);
GAME_FIELD_AT(Shape_b0_w0_l0_w2_w4_w6, b0, u00.s00.u00.b0, 0x00);
GAME_FIELD_AT(Shape_b0_w0_l0_w2_w4_w6, l0, u00.l0, 0x00);
GAME_FIELD_AT(Shape_b0_w0_l0_w2_w4_w6, w0, u00.s00.u00.w0, 0x00);
GAME_FIELD_AT(Shape_b0_w0_l0_w2_w4_w6, w2, u00.s00.w2, 0x02);
GAME_FIELD_AT(Shape_b0_w0_l0_w2_w4_w6, w4, w4, 0x04);
GAME_FIELD_AT(Shape_b0_w0_l0_w2_w4_w6, w6, w6, 0x06);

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
typedef struct GAME_PACKED Shape_l0_l4_l8_wC {
    uint32_t l0; /* +00 */
    uint32_t l4; /* +04 */
    uint32_t l8; /* +08 */
    uint16_t wC; /* +0C */
} Shape_l0_l4_l8_wC;
GAME_RECORD_SIZE(Shape_l0_l4_l8_wC, 0x0E);
GAME_FIELD_AT(Shape_l0_l4_l8_wC, l0, l0, 0x00);
GAME_FIELD_AT(Shape_l0_l4_l8_wC, l4, l4, 0x04);
GAME_FIELD_AT(Shape_l0_l4_l8_wC, l8, l8, 0x08);
GAME_FIELD_AT(Shape_l0_l4_l8_wC, wC, wC, 0x0C);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_bn1 {
    uint8_t bn1; /* +00 */
} Shape_bn1;
GAME_RECORD_SIZE(Shape_bn1, 0x01);
/* The base address points 0x1 bytes into Shape_bn1: locals lie below it. */
GAME_FIELD_AT(Shape_bn1, bn1, bn1, 0x00);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_b0_b1 {
    uint8_t b0; /* +00 */
    uint8_t b1; /* +01 */
} Shape_b0_b1;
GAME_RECORD_SIZE(Shape_b0_b1, 0x02);
GAME_FIELD_AT(Shape_b0_b1, b0, b0, 0x00);
GAME_FIELD_AT(Shape_b0_b1, b1, b1, 0x01);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_bn2_bn1_b0_b1 {
    uint8_t bn2; /* +00 */
    uint8_t bn1; /* +01 */
    uint8_t b0; /* +02 */
    uint8_t b1; /* +03 */
} Shape_bn2_bn1_b0_b1;
GAME_RECORD_SIZE(Shape_bn2_bn1_b0_b1, 0x04);
/* The base address points 0x2 bytes into Shape_bn2_bn1_b0_b1: locals lie below it. */
GAME_FIELD_AT(Shape_bn2_bn1_b0_b1, bn2, bn2, 0x00);
GAME_FIELD_AT(Shape_bn2_bn1_b0_b1, bn1, bn1, 0x01);
GAME_FIELD_AT(Shape_bn2_bn1_b0_b1, b0, b0, 0x02);
GAME_FIELD_AT(Shape_bn2_bn1_b0_b1, b1, b1, 0x03);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_wE {
    uint8_t unknown_00[14];
    int16_t wE; /* +0E */
} Shape_wE;
GAME_RECORD_SIZE(Shape_wE, 0x10);
GAME_FIELD_AT(Shape_wE, wE, wE, 0x0E);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_b0_lA {
    uint8_t b0; /* +00 */
    uint8_t unknown_01[9];
    uint32_t lA; /* +0A */
} Shape_b0_lA;
GAME_RECORD_SIZE(Shape_b0_lA, 0x0E);
GAME_FIELD_AT(Shape_b0_lA, b0, b0, 0x00);
GAME_FIELD_AT(Shape_b0_lA, lA, lA, 0x0A);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_lA {
    uint8_t unknown_00[10];
    uint32_t lA; /* +0A */
} Shape_lA;
GAME_RECORD_SIZE(Shape_lA, 0x0E);
GAME_FIELD_AT(Shape_lA, lA, lA, 0x0A);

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
typedef struct GAME_PACKED Shape_w40_w44_w48 {
    uint8_t unknown_00[64];
    uint16_t w40; /* +40 */
    uint8_t unknown_42[2];
    uint16_t w44; /* +44 */
    uint8_t unknown_46[2];
    uint16_t w48; /* +48 */
} Shape_w40_w44_w48;
GAME_RECORD_SIZE(Shape_w40_w44_w48, 0x4A);
GAME_FIELD_AT(Shape_w40_w44_w48, w40, w40, 0x40);
GAME_FIELD_AT(Shape_w40_w44_w48, w44, w44, 0x44);
GAME_FIELD_AT(Shape_w40_w44_w48, w48, w48, 0x48);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_wC_wE {
    uint8_t unknown_00[12];
    int16_t wC; /* +0C */
    int16_t wE; /* +0E */
} Shape_wC_wE;
GAME_RECORD_SIZE(Shape_wC_wE, 0x10);
GAME_FIELD_AT(Shape_wC_wE, wC, wC, 0x0C);
GAME_FIELD_AT(Shape_wC_wE, wE, wE, 0x0E);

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
typedef struct GAME_PACKED Shape_wn10 {
    int16_t wn10; /* +00 */
} Shape_wn10;
GAME_RECORD_SIZE(Shape_wn10, 0x02);
/* The base address points 0x10 bytes into Shape_wn10: locals lie below it. */
GAME_FIELD_AT(Shape_wn10, wn10, wn10, 0x00);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_b0_b1_b2 {
    uint8_t b0; /* +00 */
    uint8_t b1; /* +01 */
    uint8_t b2; /* +02 */
} Shape_b0_b1_b2;
GAME_RECORD_SIZE(Shape_b0_b1_b2, 0x03);
GAME_FIELD_AT(Shape_b0_b1_b2, b0, b0, 0x00);
GAME_FIELD_AT(Shape_b0_b1_b2, b1, b1, 0x01);
GAME_FIELD_AT(Shape_b0_b1_b2, b2, b2, 0x02);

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
typedef struct GAME_PACKED Shape_w0_l1A {
    uint16_t w0; /* +00 */
    uint8_t unknown_02[24];
    uint32_t l1A; /* +1A */
} Shape_w0_l1A;
GAME_RECORD_SIZE(Shape_w0_l1A, 0x1E);
GAME_FIELD_AT(Shape_w0_l1A, w0, w0, 0x00);
GAME_FIELD_AT(Shape_w0_l1A, l1A, l1A, 0x1A);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_w0_l0_w26_w2E_w30_w32 {
    union GAME_PACKED {
        uint32_t l0;
        uint16_t w0;
    } u00; /* +00 */
    uint8_t unknown_04[34];
    uint16_t w26; /* +26 */
    uint8_t unknown_28[6];
    uint16_t w2E; /* +2E */
    uint16_t w30; /* +30 */
    uint16_t w32; /* +32 */
} Shape_w0_l0_w26_w2E_w30_w32;
GAME_RECORD_SIZE(Shape_w0_l0_w26_w2E_w30_w32, 0x34);
GAME_FIELD_AT(Shape_w0_l0_w26_w2E_w30_w32, l0, u00.l0, 0x00);
GAME_FIELD_AT(Shape_w0_l0_w26_w2E_w30_w32, w0, u00.w0, 0x00);
GAME_FIELD_AT(Shape_w0_l0_w26_w2E_w30_w32, w26, w26, 0x26);
GAME_FIELD_AT(Shape_w0_l0_w26_w2E_w30_w32, w2E, w2E, 0x2E);
GAME_FIELD_AT(Shape_w0_l0_w26_w2E_w30_w32, w30, w30, 0x30);
GAME_FIELD_AT(Shape_w0_l0_w26_w2E_w30_w32, w32, w32, 0x32);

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
typedef struct GAME_PACKED Shape_w0_l0_w2_and_14_more_066012 {
    union GAME_PACKED {
        uint32_t l0;
        struct GAME_PACKED {
            uint16_t w0;
            uint16_t w2;
        } s00;
    } u00; /* +00 */
    uint16_t w4; /* +04 */
    uint8_t unknown_06[1];
    uint8_t b7; /* +07 */
    uint8_t unknown_08[1];
    uint8_t b9; /* +09 */
    uint8_t unknown_0A[2];
    uint16_t wC; /* +0C */
    uint16_t wE; /* +0E */
    uint32_t l10; /* +10 */
    uint8_t unknown_14[78];
    uint8_t b62; /* +62 */
    uint8_t unknown_63[24];
    uint8_t b7B; /* +7B */
    uint8_t unknown_7C[1];
    uint8_t b7D; /* +7D */
    uint8_t unknown_7E[38];
    uint16_t wA4; /* +A4 */
    uint16_t wA6; /* +A6 */
    uint16_t wA8; /* +A8 */
    uint8_t unknown_AA[2];
    uint16_t wAC; /* +AC */
    uint8_t unknown_AE[4];
    uint16_t wB2; /* +B2 */
} Shape_w0_l0_w2_and_14_more_066012;
GAME_RECORD_SIZE(Shape_w0_l0_w2_and_14_more_066012, 0xB4);
GAME_FIELD_AT(Shape_w0_l0_w2_and_14_more_066012, l0, u00.l0, 0x00);
GAME_FIELD_AT(Shape_w0_l0_w2_and_14_more_066012, w0, u00.s00.w0, 0x00);
GAME_FIELD_AT(Shape_w0_l0_w2_and_14_more_066012, w2, u00.s00.w2, 0x02);
GAME_FIELD_AT(Shape_w0_l0_w2_and_14_more_066012, w4, w4, 0x04);
GAME_FIELD_AT(Shape_w0_l0_w2_and_14_more_066012, b7, b7, 0x07);
GAME_FIELD_AT(Shape_w0_l0_w2_and_14_more_066012, b9, b9, 0x09);
GAME_FIELD_AT(Shape_w0_l0_w2_and_14_more_066012, wC, wC, 0x0C);
GAME_FIELD_AT(Shape_w0_l0_w2_and_14_more_066012, wE, wE, 0x0E);
GAME_FIELD_AT(Shape_w0_l0_w2_and_14_more_066012, l10, l10, 0x10);
GAME_FIELD_AT(Shape_w0_l0_w2_and_14_more_066012, b62, b62, 0x62);
GAME_FIELD_AT(Shape_w0_l0_w2_and_14_more_066012, b7B, b7B, 0x7B);
GAME_FIELD_AT(Shape_w0_l0_w2_and_14_more_066012, b7D, b7D, 0x7D);
GAME_FIELD_AT(Shape_w0_l0_w2_and_14_more_066012, wA4, wA4, 0xA4);
GAME_FIELD_AT(Shape_w0_l0_w2_and_14_more_066012, wA6, wA6, 0xA6);
GAME_FIELD_AT(Shape_w0_l0_w2_and_14_more_066012, wA8, wA8, 0xA8);
GAME_FIELD_AT(Shape_w0_l0_w2_and_14_more_066012, wAC, wAC, 0xAC);
GAME_FIELD_AT(Shape_w0_l0_w2_and_14_more_066012, wB2, wB2, 0xB2);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_w0_l0_w2_w4 {
    union GAME_PACKED {
        uint32_t l0;
        struct GAME_PACKED {
            uint16_t w0;
            uint16_t w2;
        } s00;
    } u00; /* +00 */
    uint16_t w4; /* +04 */
} Shape_w0_l0_w2_w4;
GAME_RECORD_SIZE(Shape_w0_l0_w2_w4, 0x06);
GAME_FIELD_AT(Shape_w0_l0_w2_w4, l0, u00.l0, 0x00);
GAME_FIELD_AT(Shape_w0_l0_w2_w4, w0, u00.s00.w0, 0x00);
GAME_FIELD_AT(Shape_w0_l0_w2_w4, w2, u00.s00.w2, 0x02);
GAME_FIELD_AT(Shape_w0_l0_w2_w4, w4, w4, 0x04);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_w0_l0_w2_l10 {
    union GAME_PACKED {
        uint32_t l0;
        struct GAME_PACKED {
            uint16_t w0;
            uint16_t w2;
        } s00;
    } u00; /* +00 */
    uint8_t unknown_04[12];
    uint32_t l10; /* +10 */
} Shape_w0_l0_w2_l10;
GAME_RECORD_SIZE(Shape_w0_l0_w2_l10, 0x14);
GAME_FIELD_AT(Shape_w0_l0_w2_l10, l0, u00.l0, 0x00);
GAME_FIELD_AT(Shape_w0_l0_w2_l10, w0, u00.s00.w0, 0x00);
GAME_FIELD_AT(Shape_w0_l0_w2_l10, w2, u00.s00.w2, 0x02);
GAME_FIELD_AT(Shape_w0_l0_w2_l10, l10, l10, 0x10);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_l4_lC_l10_l14 {
    uint8_t unknown_00[4];
    uint32_t l4; /* +04 */
    uint8_t unknown_08[4];
    uint32_t lC; /* +0C */
    uint32_t l10; /* +10 */
    uint32_t l14; /* +14 */
} Shape_l4_lC_l10_l14;
GAME_RECORD_SIZE(Shape_l4_lC_l10_l14, 0x18);
GAME_FIELD_AT(Shape_l4_lC_l10_l14, l4, l4, 0x04);
GAME_FIELD_AT(Shape_l4_lC_l10_l14, lC, lC, 0x0C);
GAME_FIELD_AT(Shape_l4_lC_l10_l14, l10, l10, 0x10);
GAME_FIELD_AT(Shape_l4_lC_l10_l14, l14, l14, 0x14);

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
typedef struct GAME_PACKED Shape_w0_l0_l4_l8_lC_l10 {
    union GAME_PACKED {
        uint32_t l0;
        int16_t w0;
    } u00; /* +00 */
    uint32_t l4; /* +04 */
    uint32_t l8; /* +08 */
    uint32_t lC; /* +0C */
    uint32_t l10; /* +10 */
} Shape_w0_l0_l4_l8_lC_l10;
GAME_RECORD_SIZE(Shape_w0_l0_l4_l8_lC_l10, 0x14);
GAME_FIELD_AT(Shape_w0_l0_l4_l8_lC_l10, l0, u00.l0, 0x00);
GAME_FIELD_AT(Shape_w0_l0_l4_l8_lC_l10, w0, u00.w0, 0x00);
GAME_FIELD_AT(Shape_w0_l0_l4_l8_lC_l10, l4, l4, 0x04);
GAME_FIELD_AT(Shape_w0_l0_l4_l8_lC_l10, l8, l8, 0x08);
GAME_FIELD_AT(Shape_w0_l0_l4_l8_lC_l10, lC, lC, 0x0C);
GAME_FIELD_AT(Shape_w0_l0_l4_l8_lC_l10, l10, l10, 0x10);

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
typedef struct GAME_PACKED Shape_w2 {
    uint8_t unknown_00[2];
    uint16_t w2; /* +02 */
} Shape_w2;
GAME_RECORD_SIZE(Shape_w2, 0x04);
GAME_FIELD_AT(Shape_w2, w2, w2, 0x02);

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
typedef struct GAME_PACKED Shape_b1_w2 {
    uint8_t unknown_00[1];
    uint8_t b1; /* +01 */
    uint16_t w2; /* +02 */
} Shape_b1_w2;
GAME_RECORD_SIZE(Shape_b1_w2, 0x04);
GAME_FIELD_AT(Shape_b1_w2, b1, b1, 0x01);
GAME_FIELD_AT(Shape_b1_w2, w2, w2, 0x02);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_w3E_w42 {
    uint8_t unknown_00[62];
    uint16_t w3E; /* +3E */
    uint8_t unknown_40[2];
    uint16_t w42; /* +42 */
} Shape_w3E_w42;
GAME_RECORD_SIZE(Shape_w3E_w42, 0x44);
GAME_FIELD_AT(Shape_w3E_w42, w3E, w3E, 0x3E);
GAME_FIELD_AT(Shape_w3E_w42, w42, w42, 0x42);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_w4_b1E {
    uint8_t unknown_00[4];
    uint16_t w4; /* +04 */
    uint8_t unknown_06[24];
    uint8_t b1E; /* +1E */
} Shape_w4_b1E;
GAME_RECORD_SIZE(Shape_w4_b1E, 0x1F);
GAME_FIELD_AT(Shape_w4_b1E, w4, w4, 0x04);
GAME_FIELD_AT(Shape_w4_b1E, b1E, b1E, 0x1E);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_w20 {
    uint8_t unknown_00[32];
    uint16_t w20; /* +20 */
} Shape_w20;
GAME_RECORD_SIZE(Shape_w20, 0x22);
GAME_FIELD_AT(Shape_w20, w20, w20, 0x20);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_w3A {
    uint8_t unknown_00[58];
    uint16_t w3A; /* +3A */
} Shape_w3A;
GAME_RECORD_SIZE(Shape_w3A, 0x3C);
GAME_FIELD_AT(Shape_w3A, w3A, w3A, 0x3A);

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
typedef struct GAME_PACKED Shape_w0_w6_w8_wA_w10 {
    uint16_t w0; /* +00 */
    uint8_t unknown_02[4];
    int16_t w6; /* +06 */
    int16_t w8; /* +08 */
    int16_t wA; /* +0A */
    uint8_t unknown_0C[4];
    int16_t w10; /* +10 */
} Shape_w0_w6_w8_wA_w10;
GAME_RECORD_SIZE(Shape_w0_w6_w8_wA_w10, 0x12);
GAME_FIELD_AT(Shape_w0_w6_w8_wA_w10, w0, w0, 0x00);
GAME_FIELD_AT(Shape_w0_w6_w8_wA_w10, w6, w6, 0x06);
GAME_FIELD_AT(Shape_w0_w6_w8_wA_w10, w8, w8, 0x08);
GAME_FIELD_AT(Shape_w0_w6_w8_wA_w10, wA, wA, 0x0A);
GAME_FIELD_AT(Shape_w0_w6_w8_wA_w10, w10, w10, 0x10);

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
typedef struct GAME_PACKED Shape_w0_w2C {
    uint16_t w0; /* +00 */
    uint8_t unknown_02[42];
    uint16_t w2C; /* +2C */
} Shape_w0_w2C;
GAME_RECORD_SIZE(Shape_w0_w2C, 0x2E);
GAME_FIELD_AT(Shape_w0_w2C, w0, w0, 0x00);
GAME_FIELD_AT(Shape_w0_w2C, w2C, w2C, 0x2C);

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
typedef struct GAME_PACKED Shape_l0_l8 {
    uint32_t l0; /* +00 */
    uint8_t unknown_04[4];
    uint32_t l8; /* +08 */
} Shape_l0_l8;
GAME_RECORD_SIZE(Shape_l0_l8, 0x0C);
GAME_FIELD_AT(Shape_l0_l8, l0, l0, 0x00);
GAME_FIELD_AT(Shape_l0_l8, l8, l8, 0x08);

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
typedef struct GAME_PACKED Shape_w6 {
    uint8_t unknown_00[6];
    uint16_t w6; /* +06 */
} Shape_w6;
GAME_RECORD_SIZE(Shape_w6, 0x08);
GAME_FIELD_AT(Shape_w6, w6, w6, 0x06);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_b0_w0_l2 {
    union GAME_PACKED {
        int16_t w0;
        uint8_t b0;
    } u00; /* +00 */
    int32_t l2; /* +02 */
} Shape_b0_w0_l2;
GAME_RECORD_SIZE(Shape_b0_w0_l2, 0x06);
GAME_FIELD_AT(Shape_b0_w0_l2, b0, u00.b0, 0x00);
GAME_FIELD_AT(Shape_b0_w0_l2, w0, u00.w0, 0x00);
GAME_FIELD_AT(Shape_b0_w0_l2, l2, l2, 0x02);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_l0_l4_l8_and_5_more_009f6f {
    int32_t l0; /* +00 */
    int32_t l4; /* +04 */
    int32_t l8; /* +08 */
    uint8_t unknown_0C[26];
    uint8_t b26; /* +26 */
    uint8_t b27; /* +27 */
    uint8_t unknown_28[6];
    int16_t w2E; /* +2E */
    int16_t w30; /* +30 */
    int16_t w32; /* +32 */
} Shape_l0_l4_l8_and_5_more_009f6f;
GAME_RECORD_SIZE(Shape_l0_l4_l8_and_5_more_009f6f, 0x34);
GAME_FIELD_AT(Shape_l0_l4_l8_and_5_more_009f6f, l0, l0, 0x00);
GAME_FIELD_AT(Shape_l0_l4_l8_and_5_more_009f6f, l4, l4, 0x04);
GAME_FIELD_AT(Shape_l0_l4_l8_and_5_more_009f6f, l8, l8, 0x08);
GAME_FIELD_AT(Shape_l0_l4_l8_and_5_more_009f6f, b26, b26, 0x26);
GAME_FIELD_AT(Shape_l0_l4_l8_and_5_more_009f6f, b27, b27, 0x27);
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
typedef struct GAME_PACKED Shape_w10 {
    uint8_t unknown_00[16];
    uint16_t w10; /* +10 */
} Shape_w10;
GAME_RECORD_SIZE(Shape_w10, 0x12);
GAME_FIELD_AT(Shape_w10, w10, w10, 0x10);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_w36 {
    uint8_t unknown_00[54];
    uint16_t w36; /* +36 */
} Shape_w36;
GAME_RECORD_SIZE(Shape_w36, 0x38);
GAME_FIELD_AT(Shape_w36, w36, w36, 0x36);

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
typedef struct GAME_PACKED Shape_l0_lC {
    uint32_t l0; /* +00 */
    uint8_t unknown_04[8];
    uint32_t lC; /* +0C */
} Shape_l0_lC;
GAME_RECORD_SIZE(Shape_l0_lC, 0x10);
GAME_FIELD_AT(Shape_l0_lC, l0, l0, 0x00);
GAME_FIELD_AT(Shape_l0_lC, lC, lC, 0x0C);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_w0_l2 {
    uint16_t w0; /* +00 */
    uint32_t l2; /* +02 */
} Shape_w0_l2;
GAME_RECORD_SIZE(Shape_w0_l2, 0x06);
GAME_FIELD_AT(Shape_w0_l2, w0, w0, 0x00);
GAME_FIELD_AT(Shape_w0_l2, l2, l2, 0x02);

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
typedef struct GAME_PACKED Shape_wn2 {
    uint16_t wn2; /* +00 */
} Shape_wn2;
GAME_RECORD_SIZE(Shape_wn2, 0x02);
/* The base address points 0x2 bytes into Shape_wn2: locals lie below it. */
GAME_FIELD_AT(Shape_wn2, wn2, wn2, 0x00);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_w0_w8_wA_wC_wE {
    uint16_t w0; /* +00 */
    uint8_t unknown_02[6];
    uint16_t w8; /* +08 */
    uint16_t wA; /* +0A */
    uint16_t wC; /* +0C */
    uint16_t wE; /* +0E */
} Shape_w0_w8_wA_wC_wE;
GAME_RECORD_SIZE(Shape_w0_w8_wA_wC_wE, 0x10);
GAME_FIELD_AT(Shape_w0_w8_wA_wC_wE, w0, w0, 0x00);
GAME_FIELD_AT(Shape_w0_w8_wA_wC_wE, w8, w8, 0x08);
GAME_FIELD_AT(Shape_w0_w8_wA_wC_wE, wA, wA, 0x0A);
GAME_FIELD_AT(Shape_w0_w8_wA_wC_wE, wC, wC, 0x0C);
GAME_FIELD_AT(Shape_w0_w8_wA_wC_wE, wE, wE, 0x0E);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_w4_wA_w10_w16 {
    uint8_t unknown_00[4];
    uint16_t w4; /* +04 */
    uint8_t unknown_06[4];
    uint16_t wA; /* +0A */
    uint8_t unknown_0C[4];
    uint16_t w10; /* +10 */
    uint8_t unknown_12[4];
    uint16_t w16; /* +16 */
} Shape_w4_wA_w10_w16;
GAME_RECORD_SIZE(Shape_w4_wA_w10_w16, 0x18);
GAME_FIELD_AT(Shape_w4_wA_w10_w16, w4, w4, 0x04);
GAME_FIELD_AT(Shape_w4_wA_w10_w16, wA, wA, 0x0A);
GAME_FIELD_AT(Shape_w4_wA_w10_w16, w10, w10, 0x10);
GAME_FIELD_AT(Shape_w4_wA_w10_w16, w16, w16, 0x16);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_w1C_w22_w28 {
    uint8_t unknown_00[28];
    uint16_t w1C; /* +1C */
    uint8_t unknown_1E[4];
    uint16_t w22; /* +22 */
    uint8_t unknown_24[4];
    uint16_t w28; /* +28 */
} Shape_w1C_w22_w28;
GAME_RECORD_SIZE(Shape_w1C_w22_w28, 0x2A);
GAME_FIELD_AT(Shape_w1C_w22_w28, w1C, w1C, 0x1C);
GAME_FIELD_AT(Shape_w1C_w22_w28, w22, w22, 0x22);
GAME_FIELD_AT(Shape_w1C_w22_w28, w28, w28, 0x28);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_w4_wA_w10 {
    uint8_t unknown_00[4];
    uint16_t w4; /* +04 */
    uint8_t unknown_06[4];
    uint16_t wA; /* +0A */
    uint8_t unknown_0C[4];
    uint16_t w10; /* +10 */
} Shape_w4_wA_w10;
GAME_RECORD_SIZE(Shape_w4_wA_w10, 0x12);
GAME_FIELD_AT(Shape_w4_wA_w10, w4, w4, 0x04);
GAME_FIELD_AT(Shape_w4_wA_w10, wA, wA, 0x0A);
GAME_FIELD_AT(Shape_w4_wA_w10, w10, w10, 0x10);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_w0_l0_w2_and_4_more_d896b2 {
    union GAME_PACKED {
        uint32_t l0;
        struct GAME_PACKED {
            uint16_t w0;
            uint16_t w2;
        } s00;
    } u00; /* +00 */
    uint16_t w4; /* +04 */
    uint16_t w6; /* +06 */
    uint16_t w8; /* +08 */
    uint16_t wA; /* +0A */
} Shape_w0_l0_w2_and_4_more_d896b2;
GAME_RECORD_SIZE(Shape_w0_l0_w2_and_4_more_d896b2, 0x0C);
GAME_FIELD_AT(Shape_w0_l0_w2_and_4_more_d896b2, l0, u00.l0, 0x00);
GAME_FIELD_AT(Shape_w0_l0_w2_and_4_more_d896b2, w0, u00.s00.w0, 0x00);
GAME_FIELD_AT(Shape_w0_l0_w2_and_4_more_d896b2, w2, u00.s00.w2, 0x02);
GAME_FIELD_AT(Shape_w0_l0_w2_and_4_more_d896b2, w4, w4, 0x04);
GAME_FIELD_AT(Shape_w0_l0_w2_and_4_more_d896b2, w6, w6, 0x06);
GAME_FIELD_AT(Shape_w0_l0_w2_and_4_more_d896b2, w8, w8, 0x08);
GAME_FIELD_AT(Shape_w0_l0_w2_and_4_more_d896b2, wA, wA, 0x0A);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_wnC_wn8_wn6_and_5_more_b4c27c {
    uint16_t wnC; /* +00 */
    uint8_t unknown_02[2];
    uint16_t wn8; /* +04 */
    uint16_t wn6; /* +06 */
    uint8_t unknown_08[2];
    uint16_t wn2; /* +0A */
    uint16_t w0; /* +0C */
    uint8_t unknown_0E[8];
    uint16_t wA; /* +16 */
    uint8_t unknown_18[4];
    uint16_t w10; /* +1C */
    uint8_t unknown_1E[4];
    uint16_t w16; /* +22 */
} Shape_wnC_wn8_wn6_and_5_more_b4c27c;
GAME_RECORD_SIZE(Shape_wnC_wn8_wn6_and_5_more_b4c27c, 0x24);
/* The base address points 0xC bytes into Shape_wnC_wn8_wn6_and_5_more_b4c27c: locals lie below it. */
GAME_FIELD_AT(Shape_wnC_wn8_wn6_and_5_more_b4c27c, wnC, wnC, 0x00);
GAME_FIELD_AT(Shape_wnC_wn8_wn6_and_5_more_b4c27c, wn8, wn8, 0x04);
GAME_FIELD_AT(Shape_wnC_wn8_wn6_and_5_more_b4c27c, wn6, wn6, 0x06);
GAME_FIELD_AT(Shape_wnC_wn8_wn6_and_5_more_b4c27c, wn2, wn2, 0x0A);
GAME_FIELD_AT(Shape_wnC_wn8_wn6_and_5_more_b4c27c, w0, w0, 0x0C);
GAME_FIELD_AT(Shape_wnC_wn8_wn6_and_5_more_b4c27c, wA, wA, 0x16);
GAME_FIELD_AT(Shape_wnC_wn8_wn6_and_5_more_b4c27c, w10, w10, 0x1C);
GAME_FIELD_AT(Shape_wnC_wn8_wn6_and_5_more_b4c27c, w16, w16, 0x22);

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
typedef struct GAME_PACKED Shape_w0_l0_b6_wA_wE {
    union GAME_PACKED {
        uint32_t l0;
        uint16_t w0;
    } u00; /* +00 */
    uint8_t unknown_04[2];
    uint8_t b6; /* +06 */
    uint8_t unknown_07[3];
    uint16_t wA; /* +0A */
    uint8_t unknown_0C[2];
    uint16_t wE; /* +0E */
} Shape_w0_l0_b6_wA_wE;
GAME_RECORD_SIZE(Shape_w0_l0_b6_wA_wE, 0x10);
GAME_FIELD_AT(Shape_w0_l0_b6_wA_wE, l0, u00.l0, 0x00);
GAME_FIELD_AT(Shape_w0_l0_b6_wA_wE, w0, u00.w0, 0x00);
GAME_FIELD_AT(Shape_w0_l0_b6_wA_wE, b6, b6, 0x06);
GAME_FIELD_AT(Shape_w0_l0_b6_wA_wE, wA, wA, 0x0A);
GAME_FIELD_AT(Shape_w0_l0_b6_wA_wE, wE, wE, 0x0E);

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
typedef struct GAME_PACKED Shape_w0_w6_w1E_w24 {
    int16_t w0; /* +00 */
    uint8_t unknown_02[4];
    int16_t w6; /* +06 */
    uint8_t unknown_08[22];
    int16_t w1E; /* +1E */
    uint8_t unknown_20[4];
    int16_t w24; /* +24 */
} Shape_w0_w6_w1E_w24;
GAME_RECORD_SIZE(Shape_w0_w6_w1E_w24, 0x26);
GAME_FIELD_AT(Shape_w0_w6_w1E_w24, w0, w0, 0x00);
GAME_FIELD_AT(Shape_w0_w6_w1E_w24, w6, w6, 0x06);
GAME_FIELD_AT(Shape_w0_w6_w1E_w24, w1E, w1E, 0x1E);
GAME_FIELD_AT(Shape_w0_w6_w1E_w24, w24, w24, 0x24);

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
typedef struct GAME_PACKED Shape_wn7C {
    uint16_t wn7C; /* +00 */
} Shape_wn7C;
GAME_RECORD_SIZE(Shape_wn7C, 0x02);
/* The base address points 0x7C bytes into Shape_wn7C: locals lie below it. */
GAME_FIELD_AT(Shape_wn7C, wn7C, wn7C, 0x00);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_w0_w28 {
    uint16_t w0; /* +00 */
    uint8_t unknown_02[38];
    uint16_t w28; /* +28 */
} Shape_w0_w28;
GAME_RECORD_SIZE(Shape_w0_w28, 0x2A);
GAME_FIELD_AT(Shape_w0_w28, w0, w0, 0x00);
GAME_FIELD_AT(Shape_w0_w28, w28, w28, 0x28);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_wn4_w0 {
    uint16_t wn4; /* +00 */
    uint8_t unknown_02[2];
    int16_t w0; /* +04 */
} Shape_wn4_w0;
GAME_RECORD_SIZE(Shape_wn4_w0, 0x06);
/* The base address points 0x4 bytes into Shape_wn4_w0: locals lie below it. */
GAME_FIELD_AT(Shape_wn4_w0, wn4, wn4, 0x00);
GAME_FIELD_AT(Shape_wn4_w0, w0, w0, 0x04);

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
typedef struct GAME_PACKED Shape_wnE_wn8_wn2_and_9_more_84d2a3 {
    uint16_t wnE; /* +00 */
    uint8_t unknown_02[4];
    uint16_t wn8; /* +06 */
    uint8_t unknown_08[4];
    uint16_t wn2; /* +0C */
    uint16_t w0; /* +0E */
    uint16_t w2; /* +10 */
    uint16_t w4; /* +12 */
    uint8_t b6; /* +14 */
    uint8_t unknown_15[5];
    uint16_t wC; /* +1A */
    uint16_t wE; /* +1C */
    uint16_t w10; /* +1E */
    uint32_t l12; /* +20 */
    uint16_t w16; /* +24 */
} Shape_wnE_wn8_wn2_and_9_more_84d2a3;
GAME_RECORD_SIZE(Shape_wnE_wn8_wn2_and_9_more_84d2a3, 0x26);
/* The base address points 0xE bytes into Shape_wnE_wn8_wn2_and_9_more_84d2a3: locals lie below it. */
GAME_FIELD_AT(Shape_wnE_wn8_wn2_and_9_more_84d2a3, wnE, wnE, 0x00);
GAME_FIELD_AT(Shape_wnE_wn8_wn2_and_9_more_84d2a3, wn8, wn8, 0x06);
GAME_FIELD_AT(Shape_wnE_wn8_wn2_and_9_more_84d2a3, wn2, wn2, 0x0C);
GAME_FIELD_AT(Shape_wnE_wn8_wn2_and_9_more_84d2a3, w0, w0, 0x0E);
GAME_FIELD_AT(Shape_wnE_wn8_wn2_and_9_more_84d2a3, w2, w2, 0x10);
GAME_FIELD_AT(Shape_wnE_wn8_wn2_and_9_more_84d2a3, w4, w4, 0x12);
GAME_FIELD_AT(Shape_wnE_wn8_wn2_and_9_more_84d2a3, b6, b6, 0x14);
GAME_FIELD_AT(Shape_wnE_wn8_wn2_and_9_more_84d2a3, wC, wC, 0x1A);
GAME_FIELD_AT(Shape_wnE_wn8_wn2_and_9_more_84d2a3, wE, wE, 0x1C);
GAME_FIELD_AT(Shape_wnE_wn8_wn2_and_9_more_84d2a3, w10, w10, 0x1E);
GAME_FIELD_AT(Shape_wnE_wn8_wn2_and_9_more_84d2a3, l12, l12, 0x20);
GAME_FIELD_AT(Shape_wnE_wn8_wn2_and_9_more_84d2a3, w16, w16, 0x24);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_b0_b1_b2_b6_wA_wE {
    uint8_t b0; /* +00 */
    uint8_t b1; /* +01 */
    uint8_t b2; /* +02 */
    uint8_t unknown_03[3];
    uint8_t b6; /* +06 */
    uint8_t unknown_07[3];
    uint16_t wA; /* +0A */
    uint8_t unknown_0C[2];
    uint16_t wE; /* +0E */
} Shape_b0_b1_b2_b6_wA_wE;
GAME_RECORD_SIZE(Shape_b0_b1_b2_b6_wA_wE, 0x10);
GAME_FIELD_AT(Shape_b0_b1_b2_b6_wA_wE, b0, b0, 0x00);
GAME_FIELD_AT(Shape_b0_b1_b2_b6_wA_wE, b1, b1, 0x01);
GAME_FIELD_AT(Shape_b0_b1_b2_b6_wA_wE, b2, b2, 0x02);
GAME_FIELD_AT(Shape_b0_b1_b2_b6_wA_wE, b6, b6, 0x06);
GAME_FIELD_AT(Shape_b0_b1_b2_b6_wA_wE, wA, wA, 0x0A);
GAME_FIELD_AT(Shape_b0_b1_b2_b6_wA_wE, wE, wE, 0x0E);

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
typedef struct GAME_PACKED Shape_w0_w6_w8_wA {
    uint16_t w0; /* +00 */
    uint8_t unknown_02[4];
    uint16_t w6; /* +06 */
    uint16_t w8; /* +08 */
    uint16_t wA; /* +0A */
} Shape_w0_w6_w8_wA;
GAME_RECORD_SIZE(Shape_w0_w6_w8_wA, 0x0C);
GAME_FIELD_AT(Shape_w0_w6_w8_wA, w0, w0, 0x00);
GAME_FIELD_AT(Shape_w0_w6_w8_wA, w6, w6, 0x06);
GAME_FIELD_AT(Shape_w0_w6_w8_wA, w8, w8, 0x08);
GAME_FIELD_AT(Shape_w0_w6_w8_wA, wA, wA, 0x0A);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_ln10_wA_wE_w12_w16 {
    uint32_t ln10; /* +00 */
    uint8_t unknown_04[22];
    int16_t wA; /* +1A */
    uint8_t unknown_1C[2];
    int16_t wE; /* +1E */
    uint8_t unknown_20[2];
    int16_t w12; /* +22 */
    uint8_t unknown_24[2];
    int16_t w16; /* +26 */
} Shape_ln10_wA_wE_w12_w16;
GAME_RECORD_SIZE(Shape_ln10_wA_wE_w12_w16, 0x28);
/* The base address points 0x10 bytes into Shape_ln10_wA_wE_w12_w16: locals lie below it. */
GAME_FIELD_AT(Shape_ln10_wA_wE_w12_w16, ln10, ln10, 0x00);
GAME_FIELD_AT(Shape_ln10_wA_wE_w12_w16, wA, wA, 0x1A);
GAME_FIELD_AT(Shape_ln10_wA_wE_w12_w16, wE, wE, 0x1E);
GAME_FIELD_AT(Shape_ln10_wA_wE_w12_w16, w12, w12, 0x22);
GAME_FIELD_AT(Shape_ln10_wA_wE_w12_w16, w16, w16, 0x26);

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
typedef struct GAME_PACKED Shape_w0_l0_l4_l8_lC {
    union GAME_PACKED {
        uint32_t l0;
        int16_t w0;
    } u00; /* +00 */
    uint32_t l4; /* +04 */
    uint32_t l8; /* +08 */
    uint32_t lC; /* +0C */
} Shape_w0_l0_l4_l8_lC;
GAME_RECORD_SIZE(Shape_w0_l0_l4_l8_lC, 0x10);
GAME_FIELD_AT(Shape_w0_l0_l4_l8_lC, l0, u00.l0, 0x00);
GAME_FIELD_AT(Shape_w0_l0_l4_l8_lC, w0, u00.w0, 0x00);
GAME_FIELD_AT(Shape_w0_l0_l4_l8_lC, l4, l4, 0x04);
GAME_FIELD_AT(Shape_w0_l0_l4_l8_lC, l8, l8, 0x08);
GAME_FIELD_AT(Shape_w0_l0_l4_l8_lC, lC, lC, 0x0C);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_w0_l0_l2_l4 {
    union GAME_PACKED {
        uint32_t l0;
        struct GAME_PACKED {
            uint16_t w0;
            union GAME_PACKED {
                int32_t l2;
                struct GAME_PACKED {
                    uint8_t unknown_02[2];
                    uint32_t l4;
                } s02;
            } u02;
        } s00;
    } u00; /* +00 */
} Shape_w0_l0_l2_l4;
GAME_RECORD_SIZE(Shape_w0_l0_l2_l4, 0x08);
GAME_FIELD_AT(Shape_w0_l0_l2_l4, l0, u00.l0, 0x00);
GAME_FIELD_AT(Shape_w0_l0_l2_l4, w0, u00.s00.w0, 0x00);
GAME_FIELD_AT(Shape_w0_l0_l2_l4, l2, u00.s00.u02.l2, 0x02);
GAME_FIELD_AT(Shape_w0_l0_l2_l4, l4, u00.s00.u02.s02.l4, 0x04);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_wn4_w0_w2_w4_w8 {
    uint16_t wn4; /* +00 */
    uint8_t unknown_02[2];
    int16_t w0; /* +04 */
    uint16_t w2; /* +06 */
    uint16_t w4; /* +08 */
    uint8_t unknown_0A[2];
    uint16_t w8; /* +0C */
} Shape_wn4_w0_w2_w4_w8;
GAME_RECORD_SIZE(Shape_wn4_w0_w2_w4_w8, 0x0E);
/* The base address points 0x4 bytes into Shape_wn4_w0_w2_w4_w8: locals lie below it. */
GAME_FIELD_AT(Shape_wn4_w0_w2_w4_w8, wn4, wn4, 0x00);
GAME_FIELD_AT(Shape_wn4_w0_w2_w4_w8, w0, w0, 0x04);
GAME_FIELD_AT(Shape_wn4_w0_w2_w4_w8, w2, w2, 0x06);
GAME_FIELD_AT(Shape_wn4_w0_w2_w4_w8, w4, w4, 0x08);
GAME_FIELD_AT(Shape_wn4_w0_w2_w4_w8, w8, w8, 0x0C);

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
typedef struct GAME_PACKED Shape_l2 {
    uint8_t unknown_00[2];
    int32_t l2; /* +02 */
} Shape_l2;
GAME_RECORD_SIZE(Shape_l2, 0x06);
GAME_FIELD_AT(Shape_l2, l2, l2, 0x02);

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
typedef struct GAME_PACKED Shape_b0_w0_l0_w2 {
    union GAME_PACKED {
        uint32_t l0;
        struct GAME_PACKED {
            union GAME_PACKED {
                int16_t w0;
                int8_t b0;
            } u00;
            uint16_t w2;
        } s00;
    } u00; /* +00 */
} Shape_b0_w0_l0_w2;
GAME_RECORD_SIZE(Shape_b0_w0_l0_w2, 0x04);
GAME_FIELD_AT(Shape_b0_w0_l0_w2, b0, u00.s00.u00.b0, 0x00);
GAME_FIELD_AT(Shape_b0_w0_l0_w2, l0, u00.l0, 0x00);
GAME_FIELD_AT(Shape_b0_w0_l0_w2, w0, u00.s00.u00.w0, 0x00);
GAME_FIELD_AT(Shape_b0_w0_l0_w2, w2, u00.s00.w2, 0x02);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_w0_b1_l2_and_8_more_770eb5 {
    union GAME_PACKED {
        uint16_t w0;
        struct GAME_PACKED {
            uint8_t unknown_00[1];
            uint8_t b1;
        } s00;
    } u00; /* +00 */
    uint32_t l2; /* +02 */
    int16_t w6; /* +06 */
    int16_t w8; /* +08 */
    int16_t wA; /* +0A */
    uint32_t lC; /* +0C */
    uint16_t w10; /* +10 */
    uint8_t b12; /* +12 */
    uint8_t b13; /* +13 */
    uint32_t l14; /* +14 */
} Shape_w0_b1_l2_and_8_more_770eb5;
GAME_RECORD_SIZE(Shape_w0_b1_l2_and_8_more_770eb5, 0x18);
GAME_FIELD_AT(Shape_w0_b1_l2_and_8_more_770eb5, w0, u00.w0, 0x00);
GAME_FIELD_AT(Shape_w0_b1_l2_and_8_more_770eb5, b1, u00.s00.b1, 0x01);
GAME_FIELD_AT(Shape_w0_b1_l2_and_8_more_770eb5, l2, l2, 0x02);
GAME_FIELD_AT(Shape_w0_b1_l2_and_8_more_770eb5, w6, w6, 0x06);
GAME_FIELD_AT(Shape_w0_b1_l2_and_8_more_770eb5, w8, w8, 0x08);
GAME_FIELD_AT(Shape_w0_b1_l2_and_8_more_770eb5, wA, wA, 0x0A);
GAME_FIELD_AT(Shape_w0_b1_l2_and_8_more_770eb5, lC, lC, 0x0C);
GAME_FIELD_AT(Shape_w0_b1_l2_and_8_more_770eb5, w10, w10, 0x10);
GAME_FIELD_AT(Shape_w0_b1_l2_and_8_more_770eb5, b12, b12, 0x12);
GAME_FIELD_AT(Shape_w0_b1_l2_and_8_more_770eb5, b13, b13, 0x13);
GAME_FIELD_AT(Shape_w0_b1_l2_and_8_more_770eb5, l14, l14, 0x14);

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_b1_wC_wE_l10 {
    uint8_t unknown_00[1];
    uint8_t b1; /* +01 */
    uint8_t unknown_02[10];
    uint16_t wC; /* +0C */
    uint16_t wE; /* +0E */
    int32_t l10; /* +10 */
} Shape_b1_wC_wE_l10;
GAME_RECORD_SIZE(Shape_b1_wC_wE_l10, 0x14);
GAME_FIELD_AT(Shape_b1_wC_wE_l10, b1, b1, 0x01);
GAME_FIELD_AT(Shape_b1_wC_wE_l10, wC, wC, 0x0C);
GAME_FIELD_AT(Shape_b1_wC_wE_l10, wE, wE, 0x0E);
GAME_FIELD_AT(Shape_b1_wC_wE_l10, l10, l10, 0x10);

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
