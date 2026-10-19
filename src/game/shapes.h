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
#define Shape_l0_at_l0(b) ((gaddr)(b))
#define Shape_l0_get_l0(b) rd_u32(Shape_l0_at_l0(b))
#define Shape_l0_set_l0(b, ...) wr_u32(Shape_l0_at_l0(b), __VA_ARGS__)

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_l0_l4 {
    uint32_t l0; /* +00 */
    uint32_t l4; /* +04 */
} Shape_l0_l4;
GAME_RECORD_SIZE(Shape_l0_l4, 0x08);
GAME_FIELD_AT(Shape_l0_l4, l0, l0, 0x00);
GAME_FIELD_AT(Shape_l0_l4, l4, l4, 0x04);
#define Shape_l0_l4_at_l0(b) ((gaddr)(b))
#define Shape_l0_l4_get_l0(b) rd_u32(Shape_l0_l4_at_l0(b))
#define Shape_l0_l4_set_l0(b, ...) wr_u32(Shape_l0_l4_at_l0(b), __VA_ARGS__)
#define Shape_l0_l4_at_l4(b) ((gaddr)(b) + 0x04u)
#define Shape_l0_l4_get_l4(b) rd_u32(Shape_l0_l4_at_l4(b))
#define Shape_l0_l4_set_l4(b, ...) wr_u32(Shape_l0_l4_at_l4(b), __VA_ARGS__)

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_l4 {
    uint8_t unknown_00[4];
    uint32_t l4; /* +04 */
} Shape_l4;
GAME_RECORD_SIZE(Shape_l4, 0x08);
GAME_FIELD_AT(Shape_l4, l4, l4, 0x04);
#define Shape_l4_at_l4(b) ((gaddr)(b) + 0x04u)
#define Shape_l4_get_l4(b) rd_u32(Shape_l4_at_l4(b))
#define Shape_l4_set_l4(b, ...) wr_u32(Shape_l4_at_l4(b), __VA_ARGS__)

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_l8 {
    uint8_t unknown_00[8];
    uint32_t l8; /* +08 */
} Shape_l8;
GAME_RECORD_SIZE(Shape_l8, 0x0C);
GAME_FIELD_AT(Shape_l8, l8, l8, 0x08);
#define Shape_l8_at_l8(b) ((gaddr)(b) + 0x08u)
#define Shape_l8_get_l8(b) rd_u32(Shape_l8_at_l8(b))
#define Shape_l8_set_l8(b, ...) wr_u32(Shape_l8_at_l8(b), __VA_ARGS__)

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_lC {
    uint8_t unknown_00[12];
    uint32_t lC; /* +0C */
} Shape_lC;
GAME_RECORD_SIZE(Shape_lC, 0x10);
GAME_FIELD_AT(Shape_lC, lC, lC, 0x0C);
#define Shape_lC_at_lC(b) ((gaddr)(b) + 0x0Cu)
#define Shape_lC_get_lC(b) rd_u32(Shape_lC_at_lC(b))
#define Shape_lC_set_lC(b, ...) wr_u32(Shape_lC_at_lC(b), __VA_ARGS__)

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
#define Shape_w6_w8_at_w6(b) ((gaddr)(b) + 0x06u)
#define Shape_w6_w8_get_w6(b) rd_u16(Shape_w6_w8_at_w6(b))
#define Shape_w6_w8_set_w6(b, ...) wr_u16(Shape_w6_w8_at_w6(b), __VA_ARGS__)
#define Shape_w6_w8_at_w8(b) ((gaddr)(b) + 0x08u)
#define Shape_w6_w8_get_w8(b) rd_u16(Shape_w6_w8_at_w8(b))
#define Shape_w6_w8_set_w8(b, ...) wr_u16(Shape_w6_w8_at_w8(b), __VA_ARGS__)

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_b0 {
    uint8_t b0; /* +00 */
} Shape_b0;
GAME_RECORD_SIZE(Shape_b0, 0x01);
GAME_FIELD_AT(Shape_b0, b0, b0, 0x00);
#define Shape_b0_at_b0(b) ((gaddr)(b))
#define Shape_b0_get_b0(b) rd_u8(Shape_b0_at_b0(b))
#define Shape_b0_set_b0(b, ...) wr_u8(Shape_b0_at_b0(b), __VA_ARGS__)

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
#define Shape_l8_l10_l14_l20_at_l8(b) ((gaddr)(b) + 0x08u)
#define Shape_l8_l10_l14_l20_get_l8(b) rd_u32(Shape_l8_l10_l14_l20_at_l8(b))
#define Shape_l8_l10_l14_l20_set_l8(b, ...) wr_u32(Shape_l8_l10_l14_l20_at_l8(b), __VA_ARGS__)
#define Shape_l8_l10_l14_l20_at_l10(b) ((gaddr)(b) + 0x10u)
#define Shape_l8_l10_l14_l20_get_l10(b) rd_u32(Shape_l8_l10_l14_l20_at_l10(b))
#define Shape_l8_l10_l14_l20_set_l10(b, ...) wr_u32(Shape_l8_l10_l14_l20_at_l10(b), __VA_ARGS__)
#define Shape_l8_l10_l14_l20_at_l14(b) ((gaddr)(b) + 0x14u)
#define Shape_l8_l10_l14_l20_get_l14(b) rd_u32(Shape_l8_l10_l14_l20_at_l14(b))
#define Shape_l8_l10_l14_l20_set_l14(b, ...) wr_u32(Shape_l8_l10_l14_l20_at_l14(b), __VA_ARGS__)
#define Shape_l8_l10_l14_l20_at_l20(b) ((gaddr)(b) + 0x20u)
#define Shape_l8_l10_l14_l20_get_l20(b) rd_u32(Shape_l8_l10_l14_l20_at_l20(b))
#define Shape_l8_l10_l14_l20_set_l20(b, ...) wr_u32(Shape_l8_l10_l14_l20_at_l20(b), __VA_ARGS__)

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
#define Shape_w0_w2_b5_l8_at_w0(b) ((gaddr)(b))
#define Shape_w0_w2_b5_l8_get_w0(b) rd_u16(Shape_w0_w2_b5_l8_at_w0(b))
#define Shape_w0_w2_b5_l8_set_w0(b, ...) wr_u16(Shape_w0_w2_b5_l8_at_w0(b), __VA_ARGS__)
#define Shape_w0_w2_b5_l8_at_w2(b) ((gaddr)(b) + 0x02u)
#define Shape_w0_w2_b5_l8_get_w2(b) rd_u16(Shape_w0_w2_b5_l8_at_w2(b))
#define Shape_w0_w2_b5_l8_set_w2(b, ...) wr_u16(Shape_w0_w2_b5_l8_at_w2(b), __VA_ARGS__)
#define Shape_w0_w2_b5_l8_at_b5(b) ((gaddr)(b) + 0x05u)
#define Shape_w0_w2_b5_l8_get_b5(b) rd_u8(Shape_w0_w2_b5_l8_at_b5(b))
#define Shape_w0_w2_b5_l8_set_b5(b, ...) wr_u8(Shape_w0_w2_b5_l8_at_b5(b), __VA_ARGS__)
#define Shape_w0_w2_b5_l8_at_l8(b) ((gaddr)(b) + 0x08u)
#define Shape_w0_w2_b5_l8_get_l8(b) rd_u32(Shape_w0_w2_b5_l8_at_l8(b))
#define Shape_w0_w2_b5_l8_set_l8(b, ...) wr_u32(Shape_w0_w2_b5_l8_at_l8(b), __VA_ARGS__)

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_b7C {
    uint8_t unknown_00[124];
    uint8_t b7C; /* +7C */
} Shape_b7C;
GAME_RECORD_SIZE(Shape_b7C, 0x7D);
GAME_FIELD_AT(Shape_b7C, b7C, b7C, 0x7C);
#define Shape_b7C_at_b7C(b) ((gaddr)(b) + 0x7Cu)
#define Shape_b7C_get_b7C(b) rd_u8(Shape_b7C_at_b7C(b))
#define Shape_b7C_set_b7C(b, ...) wr_u8(Shape_b7C_at_b7C(b), __VA_ARGS__)

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_w0 {
    uint16_t w0; /* +00 */
} Shape_w0;
GAME_RECORD_SIZE(Shape_w0, 0x02);
GAME_FIELD_AT(Shape_w0, w0, w0, 0x00);
#define Shape_w0_at_w0(b) ((gaddr)(b))
#define Shape_w0_get_w0(b) rd_u16(Shape_w0_at_w0(b))
#define Shape_w0_set_w0(b, ...) wr_u16(Shape_w0_at_w0(b), __VA_ARGS__)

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
#define Shape_b0_w0_at_b0(b) ((gaddr)(b))
#define Shape_b0_w0_get_b0(b) rd_u8(Shape_b0_w0_at_b0(b))
#define Shape_b0_w0_set_b0(b, ...) wr_u8(Shape_b0_w0_at_b0(b), __VA_ARGS__)
#define Shape_b0_w0_at_w0(b) ((gaddr)(b))
#define Shape_b0_w0_get_w0(b) rd_u16(Shape_b0_w0_at_w0(b))
#define Shape_b0_w0_set_w0(b, ...) wr_u16(Shape_b0_w0_at_w0(b), __VA_ARGS__)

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
#define Shape_w0_l0_at_l0(b) ((gaddr)(b))
#define Shape_w0_l0_get_l0(b) rd_u32(Shape_w0_l0_at_l0(b))
#define Shape_w0_l0_set_l0(b, ...) wr_u32(Shape_w0_l0_at_l0(b), __VA_ARGS__)
#define Shape_w0_l0_at_w0(b) ((gaddr)(b))
#define Shape_w0_l0_get_w0(b) rd_u16(Shape_w0_l0_at_w0(b))
#define Shape_w0_l0_set_w0(b, ...) wr_u16(Shape_w0_l0_at_w0(b), __VA_ARGS__)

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
#define Shape_w0_w2_w4_w6_at_w0(b) ((gaddr)(b))
#define Shape_w0_w2_w4_w6_get_w0(b) rd_s16(Shape_w0_w2_w4_w6_at_w0(b))
#define Shape_w0_w2_w4_w6_set_w0(b, ...) wr_s16(Shape_w0_w2_w4_w6_at_w0(b), __VA_ARGS__)
#define Shape_w0_w2_w4_w6_at_w2(b) ((gaddr)(b) + 0x02u)
#define Shape_w0_w2_w4_w6_get_w2(b) rd_s16(Shape_w0_w2_w4_w6_at_w2(b))
#define Shape_w0_w2_w4_w6_set_w2(b, ...) wr_s16(Shape_w0_w2_w4_w6_at_w2(b), __VA_ARGS__)
#define Shape_w0_w2_w4_w6_at_w4(b) ((gaddr)(b) + 0x04u)
#define Shape_w0_w2_w4_w6_get_w4(b) rd_s16(Shape_w0_w2_w4_w6_at_w4(b))
#define Shape_w0_w2_w4_w6_set_w4(b, ...) wr_s16(Shape_w0_w2_w4_w6_at_w4(b), __VA_ARGS__)
#define Shape_w0_w2_w4_w6_at_w6(b) ((gaddr)(b) + 0x06u)
#define Shape_w0_w2_w4_w6_get_w6(b) rd_s16(Shape_w0_w2_w4_w6_at_w6(b))
#define Shape_w0_w2_w4_w6_set_w6(b, ...) wr_s16(Shape_w0_w2_w4_w6_at_w6(b), __VA_ARGS__)

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_w0_w2 {
    int16_t w0; /* +00 */
    int16_t w2; /* +02 */
} Shape_w0_w2;
GAME_RECORD_SIZE(Shape_w0_w2, 0x04);
GAME_FIELD_AT(Shape_w0_w2, w0, w0, 0x00);
GAME_FIELD_AT(Shape_w0_w2, w2, w2, 0x02);
#define Shape_w0_w2_at_w0(b) ((gaddr)(b))
#define Shape_w0_w2_get_w0(b) rd_s16(Shape_w0_w2_at_w0(b))
#define Shape_w0_w2_set_w0(b, ...) wr_s16(Shape_w0_w2_at_w0(b), __VA_ARGS__)
#define Shape_w0_w2_at_w2(b) ((gaddr)(b) + 0x02u)
#define Shape_w0_w2_get_w2(b) rd_s16(Shape_w0_w2_at_w2(b))
#define Shape_w0_w2_set_w2(b, ...) wr_s16(Shape_w0_w2_at_w2(b), __VA_ARGS__)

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
#define Shape_b0_w0_l0_at_b0(b) ((gaddr)(b))
#define Shape_b0_w0_l0_get_b0(b) rd_u8(Shape_b0_w0_l0_at_b0(b))
#define Shape_b0_w0_l0_set_b0(b, ...) wr_u8(Shape_b0_w0_l0_at_b0(b), __VA_ARGS__)
#define Shape_b0_w0_l0_at_l0(b) ((gaddr)(b))
#define Shape_b0_w0_l0_get_l0(b) rd_u32(Shape_b0_w0_l0_at_l0(b))
#define Shape_b0_w0_l0_set_l0(b, ...) wr_u32(Shape_b0_w0_l0_at_l0(b), __VA_ARGS__)
#define Shape_b0_w0_l0_at_w0(b) ((gaddr)(b))
#define Shape_b0_w0_l0_get_w0(b) rd_u16(Shape_b0_w0_l0_at_w0(b))
#define Shape_b0_w0_l0_set_w0(b, ...) wr_u16(Shape_b0_w0_l0_at_w0(b), __VA_ARGS__)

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
#define Shape_w2_w4_w8_wA_wE_w10_at_w2(b) ((gaddr)(b) + 0x02u)
#define Shape_w2_w4_w8_wA_wE_w10_get_w2(b) rd_u16(Shape_w2_w4_w8_wA_wE_w10_at_w2(b))
#define Shape_w2_w4_w8_wA_wE_w10_set_w2(b, ...) wr_u16(Shape_w2_w4_w8_wA_wE_w10_at_w2(b), __VA_ARGS__)
#define Shape_w2_w4_w8_wA_wE_w10_at_w4(b) ((gaddr)(b) + 0x04u)
#define Shape_w2_w4_w8_wA_wE_w10_get_w4(b) rd_u16(Shape_w2_w4_w8_wA_wE_w10_at_w4(b))
#define Shape_w2_w4_w8_wA_wE_w10_set_w4(b, ...) wr_u16(Shape_w2_w4_w8_wA_wE_w10_at_w4(b), __VA_ARGS__)
#define Shape_w2_w4_w8_wA_wE_w10_at_w8(b) ((gaddr)(b) + 0x08u)
#define Shape_w2_w4_w8_wA_wE_w10_get_w8(b) rd_u16(Shape_w2_w4_w8_wA_wE_w10_at_w8(b))
#define Shape_w2_w4_w8_wA_wE_w10_set_w8(b, ...) wr_u16(Shape_w2_w4_w8_wA_wE_w10_at_w8(b), __VA_ARGS__)
#define Shape_w2_w4_w8_wA_wE_w10_at_wA(b) ((gaddr)(b) + 0x0Au)
#define Shape_w2_w4_w8_wA_wE_w10_get_wA(b) rd_u16(Shape_w2_w4_w8_wA_wE_w10_at_wA(b))
#define Shape_w2_w4_w8_wA_wE_w10_set_wA(b, ...) wr_u16(Shape_w2_w4_w8_wA_wE_w10_at_wA(b), __VA_ARGS__)
#define Shape_w2_w4_w8_wA_wE_w10_at_wE(b) ((gaddr)(b) + 0x0Eu)
#define Shape_w2_w4_w8_wA_wE_w10_get_wE(b) rd_u16(Shape_w2_w4_w8_wA_wE_w10_at_wE(b))
#define Shape_w2_w4_w8_wA_wE_w10_set_wE(b, ...) wr_u16(Shape_w2_w4_w8_wA_wE_w10_at_wE(b), __VA_ARGS__)
#define Shape_w2_w4_w8_wA_wE_w10_at_w10(b) ((gaddr)(b) + 0x10u)
#define Shape_w2_w4_w8_wA_wE_w10_get_w10(b) rd_u16(Shape_w2_w4_w8_wA_wE_w10_at_w10(b))
#define Shape_w2_w4_w8_wA_wE_w10_set_w10(b, ...) wr_u16(Shape_w2_w4_w8_wA_wE_w10_at_w10(b), __VA_ARGS__)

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
#define Shape_w0_w2_w4_at_w0(b) ((gaddr)(b))
#define Shape_w0_w2_w4_get_w0(b) rd_s16(Shape_w0_w2_w4_at_w0(b))
#define Shape_w0_w2_w4_set_w0(b, ...) wr_s16(Shape_w0_w2_w4_at_w0(b), __VA_ARGS__)
#define Shape_w0_w2_w4_at_w2(b) ((gaddr)(b) + 0x02u)
#define Shape_w0_w2_w4_get_w2(b) rd_s16(Shape_w0_w2_w4_at_w2(b))
#define Shape_w0_w2_w4_set_w2(b, ...) wr_s16(Shape_w0_w2_w4_at_w2(b), __VA_ARGS__)
#define Shape_w0_w2_w4_at_w4(b) ((gaddr)(b) + 0x04u)
#define Shape_w0_w2_w4_get_w4(b) rd_s16(Shape_w0_w2_w4_at_w4(b))
#define Shape_w0_w2_w4_set_w4(b, ...) wr_s16(Shape_w0_w2_w4_at_w4(b), __VA_ARGS__)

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
#define Shape_b0_l0_w68_at_b0(b) ((gaddr)(b))
#define Shape_b0_l0_w68_get_b0(b) rd_u8(Shape_b0_l0_w68_at_b0(b))
#define Shape_b0_l0_w68_set_b0(b, ...) wr_u8(Shape_b0_l0_w68_at_b0(b), __VA_ARGS__)
#define Shape_b0_l0_w68_at_l0(b) ((gaddr)(b))
#define Shape_b0_l0_w68_get_l0(b) rd_u32(Shape_b0_l0_w68_at_l0(b))
#define Shape_b0_l0_w68_set_l0(b, ...) wr_u32(Shape_b0_l0_w68_at_l0(b), __VA_ARGS__)
#define Shape_b0_l0_w68_at_w68(b) ((gaddr)(b) + 0x68u)
#define Shape_b0_l0_w68_get_w68(b) rd_u16(Shape_b0_l0_w68_at_w68(b))
#define Shape_b0_l0_w68_set_w68(b, ...) wr_u16(Shape_b0_l0_w68_at_w68(b), __VA_ARGS__)

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_l72 {
    uint8_t unknown_00[114];
    uint32_t l72; /* +72 */
} Shape_l72;
GAME_RECORD_SIZE(Shape_l72, 0x76);
GAME_FIELD_AT(Shape_l72, l72, l72, 0x72);
#define Shape_l72_at_l72(b) ((gaddr)(b) + 0x72u)
#define Shape_l72_get_l72(b) rd_u32(Shape_l72_at_l72(b))
#define Shape_l72_set_l72(b, ...) wr_u32(Shape_l72_at_l72(b), __VA_ARGS__)

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_w60 {
    uint8_t unknown_00[96];
    uint16_t w60; /* +60 */
} Shape_w60;
GAME_RECORD_SIZE(Shape_w60, 0x62);
GAME_FIELD_AT(Shape_w60, w60, w60, 0x60);
#define Shape_w60_at_w60(b) ((gaddr)(b) + 0x60u)
#define Shape_w60_get_w60(b) rd_u16(Shape_w60_at_w60(b))
#define Shape_w60_set_w60(b, ...) wr_u16(Shape_w60_at_w60(b), __VA_ARGS__)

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
#define Shape_l14_l18_l1C_and_4_more_a92fcb_at_l14(b) ((gaddr)(b) + 0x14u)
#define Shape_l14_l18_l1C_and_4_more_a92fcb_get_l14(b) rd_u32(Shape_l14_l18_l1C_and_4_more_a92fcb_at_l14(b))
#define Shape_l14_l18_l1C_and_4_more_a92fcb_set_l14(b, ...) wr_u32(Shape_l14_l18_l1C_and_4_more_a92fcb_at_l14(b), __VA_ARGS__)
#define Shape_l14_l18_l1C_and_4_more_a92fcb_at_l18(b) ((gaddr)(b) + 0x18u)
#define Shape_l14_l18_l1C_and_4_more_a92fcb_get_l18(b) rd_s32(Shape_l14_l18_l1C_and_4_more_a92fcb_at_l18(b))
#define Shape_l14_l18_l1C_and_4_more_a92fcb_set_l18(b, ...) wr_s32(Shape_l14_l18_l1C_and_4_more_a92fcb_at_l18(b), __VA_ARGS__)
#define Shape_l14_l18_l1C_and_4_more_a92fcb_at_l1C(b) ((gaddr)(b) + 0x1Cu)
#define Shape_l14_l18_l1C_and_4_more_a92fcb_get_l1C(b) rd_u32(Shape_l14_l18_l1C_and_4_more_a92fcb_at_l1C(b))
#define Shape_l14_l18_l1C_and_4_more_a92fcb_set_l1C(b, ...) wr_u32(Shape_l14_l18_l1C_and_4_more_a92fcb_at_l1C(b), __VA_ARGS__)
#define Shape_l14_l18_l1C_and_4_more_a92fcb_at_b2B(b) ((gaddr)(b) + 0x2Bu)
#define Shape_l14_l18_l1C_and_4_more_a92fcb_get_b2B(b) rd_u8(Shape_l14_l18_l1C_and_4_more_a92fcb_at_b2B(b))
#define Shape_l14_l18_l1C_and_4_more_a92fcb_set_b2B(b, ...) wr_u8(Shape_l14_l18_l1C_and_4_more_a92fcb_at_b2B(b), __VA_ARGS__)
#define Shape_l14_l18_l1C_and_4_more_a92fcb_at_b63(b) ((gaddr)(b) + 0x63u)
#define Shape_l14_l18_l1C_and_4_more_a92fcb_get_b63(b) rd_u8(Shape_l14_l18_l1C_and_4_more_a92fcb_at_b63(b))
#define Shape_l14_l18_l1C_and_4_more_a92fcb_set_b63(b, ...) wr_u8(Shape_l14_l18_l1C_and_4_more_a92fcb_at_b63(b), __VA_ARGS__)
#define Shape_l14_l18_l1C_and_4_more_a92fcb_at_w68(b) ((gaddr)(b) + 0x68u)
#define Shape_l14_l18_l1C_and_4_more_a92fcb_get_w68(b) rd_s16(Shape_l14_l18_l1C_and_4_more_a92fcb_at_w68(b))
#define Shape_l14_l18_l1C_and_4_more_a92fcb_set_w68(b, ...) wr_s16(Shape_l14_l18_l1C_and_4_more_a92fcb_at_w68(b), __VA_ARGS__)
#define Shape_l14_l18_l1C_and_4_more_a92fcb_at_l72(b) ((gaddr)(b) + 0x72u)
#define Shape_l14_l18_l1C_and_4_more_a92fcb_get_l72(b) rd_s32(Shape_l14_l18_l1C_and_4_more_a92fcb_at_l72(b))
#define Shape_l14_l18_l1C_and_4_more_a92fcb_set_l72(b, ...) wr_s32(Shape_l14_l18_l1C_and_4_more_a92fcb_at_l72(b), __VA_ARGS__)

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
#define Shape_b0_w0_l0_w2_w4_w6_at_b0(b) ((gaddr)(b))
#define Shape_b0_w0_l0_w2_w4_w6_get_b0(b) rd_u8(Shape_b0_w0_l0_w2_w4_w6_at_b0(b))
#define Shape_b0_w0_l0_w2_w4_w6_set_b0(b, ...) wr_u8(Shape_b0_w0_l0_w2_w4_w6_at_b0(b), __VA_ARGS__)
#define Shape_b0_w0_l0_w2_w4_w6_at_l0(b) ((gaddr)(b))
#define Shape_b0_w0_l0_w2_w4_w6_get_l0(b) rd_u32(Shape_b0_w0_l0_w2_w4_w6_at_l0(b))
#define Shape_b0_w0_l0_w2_w4_w6_set_l0(b, ...) wr_u32(Shape_b0_w0_l0_w2_w4_w6_at_l0(b), __VA_ARGS__)
#define Shape_b0_w0_l0_w2_w4_w6_at_w0(b) ((gaddr)(b))
#define Shape_b0_w0_l0_w2_w4_w6_get_w0(b) rd_u16(Shape_b0_w0_l0_w2_w4_w6_at_w0(b))
#define Shape_b0_w0_l0_w2_w4_w6_set_w0(b, ...) wr_u16(Shape_b0_w0_l0_w2_w4_w6_at_w0(b), __VA_ARGS__)
#define Shape_b0_w0_l0_w2_w4_w6_at_w2(b) ((gaddr)(b) + 0x02u)
#define Shape_b0_w0_l0_w2_w4_w6_get_w2(b) rd_u16(Shape_b0_w0_l0_w2_w4_w6_at_w2(b))
#define Shape_b0_w0_l0_w2_w4_w6_set_w2(b, ...) wr_u16(Shape_b0_w0_l0_w2_w4_w6_at_w2(b), __VA_ARGS__)
#define Shape_b0_w0_l0_w2_w4_w6_at_w4(b) ((gaddr)(b) + 0x04u)
#define Shape_b0_w0_l0_w2_w4_w6_get_w4(b) rd_u16(Shape_b0_w0_l0_w2_w4_w6_at_w4(b))
#define Shape_b0_w0_l0_w2_w4_w6_set_w4(b, ...) wr_u16(Shape_b0_w0_l0_w2_w4_w6_at_w4(b), __VA_ARGS__)
#define Shape_b0_w0_l0_w2_w4_w6_at_w6(b) ((gaddr)(b) + 0x06u)
#define Shape_b0_w0_l0_w2_w4_w6_get_w6(b) rd_u16(Shape_b0_w0_l0_w2_w4_w6_at_w6(b))
#define Shape_b0_w0_l0_w2_w4_w6_set_w6(b, ...) wr_u16(Shape_b0_w0_l0_w2_w4_w6_at_w6(b), __VA_ARGS__)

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
#define Shape_b0_l0_at_b0(b) ((gaddr)(b))
#define Shape_b0_l0_get_b0(b) rd_u8(Shape_b0_l0_at_b0(b))
#define Shape_b0_l0_set_b0(b, ...) wr_u8(Shape_b0_l0_at_b0(b), __VA_ARGS__)
#define Shape_b0_l0_at_l0(b) ((gaddr)(b))
#define Shape_b0_l0_get_l0(b) rd_u32(Shape_b0_l0_at_l0(b))
#define Shape_b0_l0_set_l0(b, ...) wr_u32(Shape_b0_l0_at_l0(b), __VA_ARGS__)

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
#define Shape_lnC_w0_at_lnC(b) ((gaddr)(b) - 0x0Cu)
#define Shape_lnC_w0_get_lnC(b) rd_s32(Shape_lnC_w0_at_lnC(b))
#define Shape_lnC_w0_set_lnC(b, ...) wr_s32(Shape_lnC_w0_at_lnC(b), __VA_ARGS__)
#define Shape_lnC_w0_at_w0(b) ((gaddr)(b))
#define Shape_lnC_w0_get_w0(b) rd_u16(Shape_lnC_w0_at_w0(b))
#define Shape_lnC_w0_set_w0(b, ...) wr_u16(Shape_lnC_w0_at_w0(b), __VA_ARGS__)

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
#define Shape_l0_l4_l8_wC_at_l0(b) ((gaddr)(b))
#define Shape_l0_l4_l8_wC_get_l0(b) rd_u32(Shape_l0_l4_l8_wC_at_l0(b))
#define Shape_l0_l4_l8_wC_set_l0(b, ...) wr_u32(Shape_l0_l4_l8_wC_at_l0(b), __VA_ARGS__)
#define Shape_l0_l4_l8_wC_at_l4(b) ((gaddr)(b) + 0x04u)
#define Shape_l0_l4_l8_wC_get_l4(b) rd_u32(Shape_l0_l4_l8_wC_at_l4(b))
#define Shape_l0_l4_l8_wC_set_l4(b, ...) wr_u32(Shape_l0_l4_l8_wC_at_l4(b), __VA_ARGS__)
#define Shape_l0_l4_l8_wC_at_l8(b) ((gaddr)(b) + 0x08u)
#define Shape_l0_l4_l8_wC_get_l8(b) rd_u32(Shape_l0_l4_l8_wC_at_l8(b))
#define Shape_l0_l4_l8_wC_set_l8(b, ...) wr_u32(Shape_l0_l4_l8_wC_at_l8(b), __VA_ARGS__)
#define Shape_l0_l4_l8_wC_at_wC(b) ((gaddr)(b) + 0x0Cu)
#define Shape_l0_l4_l8_wC_get_wC(b) rd_u16(Shape_l0_l4_l8_wC_at_wC(b))
#define Shape_l0_l4_l8_wC_set_wC(b, ...) wr_u16(Shape_l0_l4_l8_wC_at_wC(b), __VA_ARGS__)

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_bn1 {
    uint8_t bn1; /* +00 */
} Shape_bn1;
GAME_RECORD_SIZE(Shape_bn1, 0x01);
/* The base address points 0x1 bytes into Shape_bn1: locals lie below it. */
GAME_FIELD_AT(Shape_bn1, bn1, bn1, 0x00);
#define Shape_bn1_at_bn1(b) ((gaddr)(b) - 0x01u)
#define Shape_bn1_get_bn1(b) rd_u8(Shape_bn1_at_bn1(b))
#define Shape_bn1_set_bn1(b, ...) wr_u8(Shape_bn1_at_bn1(b), __VA_ARGS__)

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_b0_b1 {
    uint8_t b0; /* +00 */
    uint8_t b1; /* +01 */
} Shape_b0_b1;
GAME_RECORD_SIZE(Shape_b0_b1, 0x02);
GAME_FIELD_AT(Shape_b0_b1, b0, b0, 0x00);
GAME_FIELD_AT(Shape_b0_b1, b1, b1, 0x01);
#define Shape_b0_b1_at_b0(b) ((gaddr)(b))
#define Shape_b0_b1_get_b0(b) rd_u8(Shape_b0_b1_at_b0(b))
#define Shape_b0_b1_set_b0(b, ...) wr_u8(Shape_b0_b1_at_b0(b), __VA_ARGS__)
#define Shape_b0_b1_at_b1(b) ((gaddr)(b) + 0x01u)
#define Shape_b0_b1_get_b1(b) rd_u8(Shape_b0_b1_at_b1(b))
#define Shape_b0_b1_set_b1(b, ...) wr_u8(Shape_b0_b1_at_b1(b), __VA_ARGS__)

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
#define Shape_bn2_bn1_b0_b1_at_bn2(b) ((gaddr)(b) - 0x02u)
#define Shape_bn2_bn1_b0_b1_get_bn2(b) rd_u8(Shape_bn2_bn1_b0_b1_at_bn2(b))
#define Shape_bn2_bn1_b0_b1_set_bn2(b, ...) wr_u8(Shape_bn2_bn1_b0_b1_at_bn2(b), __VA_ARGS__)
#define Shape_bn2_bn1_b0_b1_at_bn1(b) ((gaddr)(b) - 0x01u)
#define Shape_bn2_bn1_b0_b1_get_bn1(b) rd_u8(Shape_bn2_bn1_b0_b1_at_bn1(b))
#define Shape_bn2_bn1_b0_b1_set_bn1(b, ...) wr_u8(Shape_bn2_bn1_b0_b1_at_bn1(b), __VA_ARGS__)
#define Shape_bn2_bn1_b0_b1_at_b0(b) ((gaddr)(b))
#define Shape_bn2_bn1_b0_b1_get_b0(b) rd_u8(Shape_bn2_bn1_b0_b1_at_b0(b))
#define Shape_bn2_bn1_b0_b1_set_b0(b, ...) wr_u8(Shape_bn2_bn1_b0_b1_at_b0(b), __VA_ARGS__)
#define Shape_bn2_bn1_b0_b1_at_b1(b) ((gaddr)(b) + 0x01u)
#define Shape_bn2_bn1_b0_b1_get_b1(b) rd_u8(Shape_bn2_bn1_b0_b1_at_b1(b))
#define Shape_bn2_bn1_b0_b1_set_b1(b, ...) wr_u8(Shape_bn2_bn1_b0_b1_at_b1(b), __VA_ARGS__)

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_wE {
    uint8_t unknown_00[14];
    int16_t wE; /* +0E */
} Shape_wE;
GAME_RECORD_SIZE(Shape_wE, 0x10);
GAME_FIELD_AT(Shape_wE, wE, wE, 0x0E);
#define Shape_wE_at_wE(b) ((gaddr)(b) + 0x0Eu)
#define Shape_wE_get_wE(b) rd_s16(Shape_wE_at_wE(b))
#define Shape_wE_set_wE(b, ...) wr_s16(Shape_wE_at_wE(b), __VA_ARGS__)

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
#define Shape_b0_lA_at_b0(b) ((gaddr)(b))
#define Shape_b0_lA_get_b0(b) rd_u8(Shape_b0_lA_at_b0(b))
#define Shape_b0_lA_set_b0(b, ...) wr_u8(Shape_b0_lA_at_b0(b), __VA_ARGS__)
#define Shape_b0_lA_at_lA(b) ((gaddr)(b) + 0x0Au)
#define Shape_b0_lA_get_lA(b) rd_u32(Shape_b0_lA_at_lA(b))
#define Shape_b0_lA_set_lA(b, ...) wr_u32(Shape_b0_lA_at_lA(b), __VA_ARGS__)

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_lA {
    uint8_t unknown_00[10];
    uint32_t lA; /* +0A */
} Shape_lA;
GAME_RECORD_SIZE(Shape_lA, 0x0E);
GAME_FIELD_AT(Shape_lA, lA, lA, 0x0A);
#define Shape_lA_at_lA(b) ((gaddr)(b) + 0x0Au)
#define Shape_lA_get_lA(b) rd_u32(Shape_lA_at_lA(b))
#define Shape_lA_set_lA(b, ...) wr_u32(Shape_lA_at_lA(b), __VA_ARGS__)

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
#define Shape_w0_w2_w4_b7_at_w0(b) ((gaddr)(b))
#define Shape_w0_w2_w4_b7_get_w0(b) rd_s16(Shape_w0_w2_w4_b7_at_w0(b))
#define Shape_w0_w2_w4_b7_set_w0(b, ...) wr_s16(Shape_w0_w2_w4_b7_at_w0(b), __VA_ARGS__)
#define Shape_w0_w2_w4_b7_at_w2(b) ((gaddr)(b) + 0x02u)
#define Shape_w0_w2_w4_b7_get_w2(b) rd_s16(Shape_w0_w2_w4_b7_at_w2(b))
#define Shape_w0_w2_w4_b7_set_w2(b, ...) wr_s16(Shape_w0_w2_w4_b7_at_w2(b), __VA_ARGS__)
#define Shape_w0_w2_w4_b7_at_w4(b) ((gaddr)(b) + 0x04u)
#define Shape_w0_w2_w4_b7_get_w4(b) rd_s16(Shape_w0_w2_w4_b7_at_w4(b))
#define Shape_w0_w2_w4_b7_set_w4(b, ...) wr_s16(Shape_w0_w2_w4_b7_at_w4(b), __VA_ARGS__)
#define Shape_w0_w2_w4_b7_at_b7(b) ((gaddr)(b) + 0x07u)
#define Shape_w0_w2_w4_b7_get_b7(b) rd_u8(Shape_w0_w2_w4_b7_at_b7(b))
#define Shape_w0_w2_w4_b7_set_b7(b, ...) wr_u8(Shape_w0_w2_w4_b7_at_b7(b), __VA_ARGS__)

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
#define Shape_w40_w44_w48_at_w40(b) ((gaddr)(b) + 0x40u)
#define Shape_w40_w44_w48_get_w40(b) rd_u16(Shape_w40_w44_w48_at_w40(b))
#define Shape_w40_w44_w48_set_w40(b, ...) wr_u16(Shape_w40_w44_w48_at_w40(b), __VA_ARGS__)
#define Shape_w40_w44_w48_at_w44(b) ((gaddr)(b) + 0x44u)
#define Shape_w40_w44_w48_get_w44(b) rd_u16(Shape_w40_w44_w48_at_w44(b))
#define Shape_w40_w44_w48_set_w44(b, ...) wr_u16(Shape_w40_w44_w48_at_w44(b), __VA_ARGS__)
#define Shape_w40_w44_w48_at_w48(b) ((gaddr)(b) + 0x48u)
#define Shape_w40_w44_w48_get_w48(b) rd_u16(Shape_w40_w44_w48_at_w48(b))
#define Shape_w40_w44_w48_set_w48(b, ...) wr_u16(Shape_w40_w44_w48_at_w48(b), __VA_ARGS__)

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
#define Shape_wC_wE_at_wC(b) ((gaddr)(b) + 0x0Cu)
#define Shape_wC_wE_get_wC(b) rd_s16(Shape_wC_wE_at_wC(b))
#define Shape_wC_wE_set_wC(b, ...) wr_s16(Shape_wC_wE_at_wC(b), __VA_ARGS__)
#define Shape_wC_wE_at_wE(b) ((gaddr)(b) + 0x0Eu)
#define Shape_wC_wE_get_wE(b) rd_s16(Shape_wC_wE_at_wE(b))
#define Shape_wC_wE_set_wE(b, ...) wr_s16(Shape_wC_wE_at_wE(b), __VA_ARGS__)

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
#define Shape_wn14_wn2_l8_at_wn14(b) ((gaddr)(b) - 0x14u)
#define Shape_wn14_wn2_l8_get_wn14(b) rd_s16(Shape_wn14_wn2_l8_at_wn14(b))
#define Shape_wn14_wn2_l8_set_wn14(b, ...) wr_s16(Shape_wn14_wn2_l8_at_wn14(b), __VA_ARGS__)
#define Shape_wn14_wn2_l8_at_wn2(b) ((gaddr)(b) - 0x02u)
#define Shape_wn14_wn2_l8_get_wn2(b) rd_s16(Shape_wn14_wn2_l8_at_wn2(b))
#define Shape_wn14_wn2_l8_set_wn2(b, ...) wr_s16(Shape_wn14_wn2_l8_at_wn2(b), __VA_ARGS__)
#define Shape_wn14_wn2_l8_at_l8(b) ((gaddr)(b) + 0x08u)
#define Shape_wn14_wn2_l8_get_l8(b) rd_u32(Shape_wn14_wn2_l8_at_l8(b))
#define Shape_wn14_wn2_l8_set_l8(b, ...) wr_u32(Shape_wn14_wn2_l8_at_l8(b), __VA_ARGS__)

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
#define Shape_l8_lC_at_l8(b) ((gaddr)(b) + 0x08u)
#define Shape_l8_lC_get_l8(b) rd_u32(Shape_l8_lC_at_l8(b))
#define Shape_l8_lC_set_l8(b, ...) wr_u32(Shape_l8_lC_at_l8(b), __VA_ARGS__)
#define Shape_l8_lC_at_lC(b) ((gaddr)(b) + 0x0Cu)
#define Shape_l8_lC_get_lC(b) rd_u32(Shape_l8_lC_at_lC(b))
#define Shape_l8_lC_set_lC(b, ...) wr_u32(Shape_l8_lC_at_lC(b), __VA_ARGS__)

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_wn10 {
    int16_t wn10; /* +00 */
} Shape_wn10;
GAME_RECORD_SIZE(Shape_wn10, 0x02);
/* The base address points 0x10 bytes into Shape_wn10: locals lie below it. */
GAME_FIELD_AT(Shape_wn10, wn10, wn10, 0x00);
#define Shape_wn10_at_wn10(b) ((gaddr)(b) - 0x10u)
#define Shape_wn10_get_wn10(b) rd_s16(Shape_wn10_at_wn10(b))
#define Shape_wn10_set_wn10(b, ...) wr_s16(Shape_wn10_at_wn10(b), __VA_ARGS__)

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
#define Shape_b0_b1_b2_at_b0(b) ((gaddr)(b))
#define Shape_b0_b1_b2_get_b0(b) rd_u8(Shape_b0_b1_b2_at_b0(b))
#define Shape_b0_b1_b2_set_b0(b, ...) wr_u8(Shape_b0_b1_b2_at_b0(b), __VA_ARGS__)
#define Shape_b0_b1_b2_at_b1(b) ((gaddr)(b) + 0x01u)
#define Shape_b0_b1_b2_get_b1(b) rd_u8(Shape_b0_b1_b2_at_b1(b))
#define Shape_b0_b1_b2_set_b1(b, ...) wr_u8(Shape_b0_b1_b2_at_b1(b), __VA_ARGS__)
#define Shape_b0_b1_b2_at_b2(b) ((gaddr)(b) + 0x02u)
#define Shape_b0_b1_b2_get_b2(b) rd_u8(Shape_b0_b1_b2_at_b2(b))
#define Shape_b0_b1_b2_set_b2(b, ...) wr_u8(Shape_b0_b1_b2_at_b2(b), __VA_ARGS__)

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
#define Shape_b4_b5_at_b4(b) ((gaddr)(b) + 0x04u)
#define Shape_b4_b5_get_b4(b) rd_u8(Shape_b4_b5_at_b4(b))
#define Shape_b4_b5_set_b4(b, ...) wr_u8(Shape_b4_b5_at_b4(b), __VA_ARGS__)
#define Shape_b4_b5_at_b5(b) ((gaddr)(b) + 0x05u)
#define Shape_b4_b5_get_b5(b) rd_u8(Shape_b4_b5_at_b5(b))
#define Shape_b4_b5_set_b5(b, ...) wr_u8(Shape_b4_b5_at_b5(b), __VA_ARGS__)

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
#define Shape_w0_l1A_at_w0(b) ((gaddr)(b))
#define Shape_w0_l1A_get_w0(b) rd_u16(Shape_w0_l1A_at_w0(b))
#define Shape_w0_l1A_set_w0(b, ...) wr_u16(Shape_w0_l1A_at_w0(b), __VA_ARGS__)
#define Shape_w0_l1A_at_l1A(b) ((gaddr)(b) + 0x1Au)
#define Shape_w0_l1A_get_l1A(b) rd_u32(Shape_w0_l1A_at_l1A(b))
#define Shape_w0_l1A_set_l1A(b, ...) wr_u32(Shape_w0_l1A_at_l1A(b), __VA_ARGS__)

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
#define Shape_w0_l0_w26_w2E_w30_w32_at_l0(b) ((gaddr)(b))
#define Shape_w0_l0_w26_w2E_w30_w32_get_l0(b) rd_u32(Shape_w0_l0_w26_w2E_w30_w32_at_l0(b))
#define Shape_w0_l0_w26_w2E_w30_w32_set_l0(b, ...) wr_u32(Shape_w0_l0_w26_w2E_w30_w32_at_l0(b), __VA_ARGS__)
#define Shape_w0_l0_w26_w2E_w30_w32_at_w0(b) ((gaddr)(b))
#define Shape_w0_l0_w26_w2E_w30_w32_get_w0(b) rd_u16(Shape_w0_l0_w26_w2E_w30_w32_at_w0(b))
#define Shape_w0_l0_w26_w2E_w30_w32_set_w0(b, ...) wr_u16(Shape_w0_l0_w26_w2E_w30_w32_at_w0(b), __VA_ARGS__)
#define Shape_w0_l0_w26_w2E_w30_w32_at_w26(b) ((gaddr)(b) + 0x26u)
#define Shape_w0_l0_w26_w2E_w30_w32_get_w26(b) rd_u16(Shape_w0_l0_w26_w2E_w30_w32_at_w26(b))
#define Shape_w0_l0_w26_w2E_w30_w32_set_w26(b, ...) wr_u16(Shape_w0_l0_w26_w2E_w30_w32_at_w26(b), __VA_ARGS__)
#define Shape_w0_l0_w26_w2E_w30_w32_at_w2E(b) ((gaddr)(b) + 0x2Eu)
#define Shape_w0_l0_w26_w2E_w30_w32_get_w2E(b) rd_u16(Shape_w0_l0_w26_w2E_w30_w32_at_w2E(b))
#define Shape_w0_l0_w26_w2E_w30_w32_set_w2E(b, ...) wr_u16(Shape_w0_l0_w26_w2E_w30_w32_at_w2E(b), __VA_ARGS__)
#define Shape_w0_l0_w26_w2E_w30_w32_at_w30(b) ((gaddr)(b) + 0x30u)
#define Shape_w0_l0_w26_w2E_w30_w32_get_w30(b) rd_u16(Shape_w0_l0_w26_w2E_w30_w32_at_w30(b))
#define Shape_w0_l0_w26_w2E_w30_w32_set_w30(b, ...) wr_u16(Shape_w0_l0_w26_w2E_w30_w32_at_w30(b), __VA_ARGS__)
#define Shape_w0_l0_w26_w2E_w30_w32_at_w32(b) ((gaddr)(b) + 0x32u)
#define Shape_w0_l0_w26_w2E_w30_w32_get_w32(b) rd_u16(Shape_w0_l0_w26_w2E_w30_w32_at_w32(b))
#define Shape_w0_l0_w26_w2E_w30_w32_set_w32(b, ...) wr_u16(Shape_w0_l0_w26_w2E_w30_w32_at_w32(b), __VA_ARGS__)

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
#define Shape_w0_w4_at_w0(b) ((gaddr)(b))
#define Shape_w0_w4_get_w0(b) rd_u16(Shape_w0_w4_at_w0(b))
#define Shape_w0_w4_set_w0(b, ...) wr_u16(Shape_w0_w4_at_w0(b), __VA_ARGS__)
#define Shape_w0_w4_at_w4(b) ((gaddr)(b) + 0x04u)
#define Shape_w0_w4_get_w4(b) rd_s16(Shape_w0_w4_at_w4(b))
#define Shape_w0_w4_set_w4(b, ...) wr_s16(Shape_w0_w4_at_w4(b), __VA_ARGS__)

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
#define Shape_l0_l4_l8_at_l0(b) ((gaddr)(b))
#define Shape_l0_l4_l8_get_l0(b) rd_u32(Shape_l0_l4_l8_at_l0(b))
#define Shape_l0_l4_l8_set_l0(b, ...) wr_u32(Shape_l0_l4_l8_at_l0(b), __VA_ARGS__)
#define Shape_l0_l4_l8_at_l4(b) ((gaddr)(b) + 0x04u)
#define Shape_l0_l4_l8_get_l4(b) rd_u32(Shape_l0_l4_l8_at_l4(b))
#define Shape_l0_l4_l8_set_l4(b, ...) wr_u32(Shape_l0_l4_l8_at_l4(b), __VA_ARGS__)
#define Shape_l0_l4_l8_at_l8(b) ((gaddr)(b) + 0x08u)
#define Shape_l0_l4_l8_get_l8(b) rd_u32(Shape_l0_l4_l8_at_l8(b))
#define Shape_l0_l4_l8_set_l8(b, ...) wr_u32(Shape_l0_l4_l8_at_l8(b), __VA_ARGS__)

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
#define Shape_w0_l0_w2_and_14_more_066012_at_l0(b) ((gaddr)(b))
#define Shape_w0_l0_w2_and_14_more_066012_get_l0(b) rd_u32(Shape_w0_l0_w2_and_14_more_066012_at_l0(b))
#define Shape_w0_l0_w2_and_14_more_066012_set_l0(b, ...) wr_u32(Shape_w0_l0_w2_and_14_more_066012_at_l0(b), __VA_ARGS__)
#define Shape_w0_l0_w2_and_14_more_066012_at_w0(b) ((gaddr)(b))
#define Shape_w0_l0_w2_and_14_more_066012_get_w0(b) rd_u16(Shape_w0_l0_w2_and_14_more_066012_at_w0(b))
#define Shape_w0_l0_w2_and_14_more_066012_set_w0(b, ...) wr_u16(Shape_w0_l0_w2_and_14_more_066012_at_w0(b), __VA_ARGS__)
#define Shape_w0_l0_w2_and_14_more_066012_at_w2(b) ((gaddr)(b) + 0x02u)
#define Shape_w0_l0_w2_and_14_more_066012_get_w2(b) rd_u16(Shape_w0_l0_w2_and_14_more_066012_at_w2(b))
#define Shape_w0_l0_w2_and_14_more_066012_set_w2(b, ...) wr_u16(Shape_w0_l0_w2_and_14_more_066012_at_w2(b), __VA_ARGS__)
#define Shape_w0_l0_w2_and_14_more_066012_at_w4(b) ((gaddr)(b) + 0x04u)
#define Shape_w0_l0_w2_and_14_more_066012_get_w4(b) rd_u16(Shape_w0_l0_w2_and_14_more_066012_at_w4(b))
#define Shape_w0_l0_w2_and_14_more_066012_set_w4(b, ...) wr_u16(Shape_w0_l0_w2_and_14_more_066012_at_w4(b), __VA_ARGS__)
#define Shape_w0_l0_w2_and_14_more_066012_at_b7(b) ((gaddr)(b) + 0x07u)
#define Shape_w0_l0_w2_and_14_more_066012_get_b7(b) rd_u8(Shape_w0_l0_w2_and_14_more_066012_at_b7(b))
#define Shape_w0_l0_w2_and_14_more_066012_set_b7(b, ...) wr_u8(Shape_w0_l0_w2_and_14_more_066012_at_b7(b), __VA_ARGS__)
#define Shape_w0_l0_w2_and_14_more_066012_at_b9(b) ((gaddr)(b) + 0x09u)
#define Shape_w0_l0_w2_and_14_more_066012_get_b9(b) rd_u8(Shape_w0_l0_w2_and_14_more_066012_at_b9(b))
#define Shape_w0_l0_w2_and_14_more_066012_set_b9(b, ...) wr_u8(Shape_w0_l0_w2_and_14_more_066012_at_b9(b), __VA_ARGS__)
#define Shape_w0_l0_w2_and_14_more_066012_at_wC(b) ((gaddr)(b) + 0x0Cu)
#define Shape_w0_l0_w2_and_14_more_066012_get_wC(b) rd_u16(Shape_w0_l0_w2_and_14_more_066012_at_wC(b))
#define Shape_w0_l0_w2_and_14_more_066012_set_wC(b, ...) wr_u16(Shape_w0_l0_w2_and_14_more_066012_at_wC(b), __VA_ARGS__)
#define Shape_w0_l0_w2_and_14_more_066012_at_wE(b) ((gaddr)(b) + 0x0Eu)
#define Shape_w0_l0_w2_and_14_more_066012_get_wE(b) rd_u16(Shape_w0_l0_w2_and_14_more_066012_at_wE(b))
#define Shape_w0_l0_w2_and_14_more_066012_set_wE(b, ...) wr_u16(Shape_w0_l0_w2_and_14_more_066012_at_wE(b), __VA_ARGS__)
#define Shape_w0_l0_w2_and_14_more_066012_at_l10(b) ((gaddr)(b) + 0x10u)
#define Shape_w0_l0_w2_and_14_more_066012_get_l10(b) rd_u32(Shape_w0_l0_w2_and_14_more_066012_at_l10(b))
#define Shape_w0_l0_w2_and_14_more_066012_set_l10(b, ...) wr_u32(Shape_w0_l0_w2_and_14_more_066012_at_l10(b), __VA_ARGS__)
#define Shape_w0_l0_w2_and_14_more_066012_at_b62(b) ((gaddr)(b) + 0x62u)
#define Shape_w0_l0_w2_and_14_more_066012_get_b62(b) rd_u8(Shape_w0_l0_w2_and_14_more_066012_at_b62(b))
#define Shape_w0_l0_w2_and_14_more_066012_set_b62(b, ...) wr_u8(Shape_w0_l0_w2_and_14_more_066012_at_b62(b), __VA_ARGS__)
#define Shape_w0_l0_w2_and_14_more_066012_at_b7B(b) ((gaddr)(b) + 0x7Bu)
#define Shape_w0_l0_w2_and_14_more_066012_get_b7B(b) rd_u8(Shape_w0_l0_w2_and_14_more_066012_at_b7B(b))
#define Shape_w0_l0_w2_and_14_more_066012_set_b7B(b, ...) wr_u8(Shape_w0_l0_w2_and_14_more_066012_at_b7B(b), __VA_ARGS__)
#define Shape_w0_l0_w2_and_14_more_066012_at_b7D(b) ((gaddr)(b) + 0x7Du)
#define Shape_w0_l0_w2_and_14_more_066012_get_b7D(b) rd_u8(Shape_w0_l0_w2_and_14_more_066012_at_b7D(b))
#define Shape_w0_l0_w2_and_14_more_066012_set_b7D(b, ...) wr_u8(Shape_w0_l0_w2_and_14_more_066012_at_b7D(b), __VA_ARGS__)
#define Shape_w0_l0_w2_and_14_more_066012_at_wA4(b) ((gaddr)(b) + 0xA4u)
#define Shape_w0_l0_w2_and_14_more_066012_get_wA4(b) rd_u16(Shape_w0_l0_w2_and_14_more_066012_at_wA4(b))
#define Shape_w0_l0_w2_and_14_more_066012_set_wA4(b, ...) wr_u16(Shape_w0_l0_w2_and_14_more_066012_at_wA4(b), __VA_ARGS__)
#define Shape_w0_l0_w2_and_14_more_066012_at_wA6(b) ((gaddr)(b) + 0xA6u)
#define Shape_w0_l0_w2_and_14_more_066012_get_wA6(b) rd_u16(Shape_w0_l0_w2_and_14_more_066012_at_wA6(b))
#define Shape_w0_l0_w2_and_14_more_066012_set_wA6(b, ...) wr_u16(Shape_w0_l0_w2_and_14_more_066012_at_wA6(b), __VA_ARGS__)
#define Shape_w0_l0_w2_and_14_more_066012_at_wA8(b) ((gaddr)(b) + 0xA8u)
#define Shape_w0_l0_w2_and_14_more_066012_get_wA8(b) rd_u16(Shape_w0_l0_w2_and_14_more_066012_at_wA8(b))
#define Shape_w0_l0_w2_and_14_more_066012_set_wA8(b, ...) wr_u16(Shape_w0_l0_w2_and_14_more_066012_at_wA8(b), __VA_ARGS__)
#define Shape_w0_l0_w2_and_14_more_066012_at_wAC(b) ((gaddr)(b) + 0xACu)
#define Shape_w0_l0_w2_and_14_more_066012_get_wAC(b) rd_u16(Shape_w0_l0_w2_and_14_more_066012_at_wAC(b))
#define Shape_w0_l0_w2_and_14_more_066012_set_wAC(b, ...) wr_u16(Shape_w0_l0_w2_and_14_more_066012_at_wAC(b), __VA_ARGS__)
#define Shape_w0_l0_w2_and_14_more_066012_at_wB2(b) ((gaddr)(b) + 0xB2u)
#define Shape_w0_l0_w2_and_14_more_066012_get_wB2(b) rd_u16(Shape_w0_l0_w2_and_14_more_066012_at_wB2(b))
#define Shape_w0_l0_w2_and_14_more_066012_set_wB2(b, ...) wr_u16(Shape_w0_l0_w2_and_14_more_066012_at_wB2(b), __VA_ARGS__)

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
#define Shape_w0_l0_w2_w4_at_l0(b) ((gaddr)(b))
#define Shape_w0_l0_w2_w4_get_l0(b) rd_u32(Shape_w0_l0_w2_w4_at_l0(b))
#define Shape_w0_l0_w2_w4_set_l0(b, ...) wr_u32(Shape_w0_l0_w2_w4_at_l0(b), __VA_ARGS__)
#define Shape_w0_l0_w2_w4_at_w0(b) ((gaddr)(b))
#define Shape_w0_l0_w2_w4_get_w0(b) rd_u16(Shape_w0_l0_w2_w4_at_w0(b))
#define Shape_w0_l0_w2_w4_set_w0(b, ...) wr_u16(Shape_w0_l0_w2_w4_at_w0(b), __VA_ARGS__)
#define Shape_w0_l0_w2_w4_at_w2(b) ((gaddr)(b) + 0x02u)
#define Shape_w0_l0_w2_w4_get_w2(b) rd_u16(Shape_w0_l0_w2_w4_at_w2(b))
#define Shape_w0_l0_w2_w4_set_w2(b, ...) wr_u16(Shape_w0_l0_w2_w4_at_w2(b), __VA_ARGS__)
#define Shape_w0_l0_w2_w4_at_w4(b) ((gaddr)(b) + 0x04u)
#define Shape_w0_l0_w2_w4_get_w4(b) rd_u16(Shape_w0_l0_w2_w4_at_w4(b))
#define Shape_w0_l0_w2_w4_set_w4(b, ...) wr_u16(Shape_w0_l0_w2_w4_at_w4(b), __VA_ARGS__)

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
#define Shape_w0_l0_w2_l10_at_l0(b) ((gaddr)(b))
#define Shape_w0_l0_w2_l10_get_l0(b) rd_u32(Shape_w0_l0_w2_l10_at_l0(b))
#define Shape_w0_l0_w2_l10_set_l0(b, ...) wr_u32(Shape_w0_l0_w2_l10_at_l0(b), __VA_ARGS__)
#define Shape_w0_l0_w2_l10_at_w0(b) ((gaddr)(b))
#define Shape_w0_l0_w2_l10_get_w0(b) rd_u16(Shape_w0_l0_w2_l10_at_w0(b))
#define Shape_w0_l0_w2_l10_set_w0(b, ...) wr_u16(Shape_w0_l0_w2_l10_at_w0(b), __VA_ARGS__)
#define Shape_w0_l0_w2_l10_at_w2(b) ((gaddr)(b) + 0x02u)
#define Shape_w0_l0_w2_l10_get_w2(b) rd_u16(Shape_w0_l0_w2_l10_at_w2(b))
#define Shape_w0_l0_w2_l10_set_w2(b, ...) wr_u16(Shape_w0_l0_w2_l10_at_w2(b), __VA_ARGS__)
#define Shape_w0_l0_w2_l10_at_l10(b) ((gaddr)(b) + 0x10u)
#define Shape_w0_l0_w2_l10_get_l10(b) rd_u32(Shape_w0_l0_w2_l10_at_l10(b))
#define Shape_w0_l0_w2_l10_set_l10(b, ...) wr_u32(Shape_w0_l0_w2_l10_at_l10(b), __VA_ARGS__)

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
#define Shape_l4_lC_l10_l14_at_l4(b) ((gaddr)(b) + 0x04u)
#define Shape_l4_lC_l10_l14_get_l4(b) rd_u32(Shape_l4_lC_l10_l14_at_l4(b))
#define Shape_l4_lC_l10_l14_set_l4(b, ...) wr_u32(Shape_l4_lC_l10_l14_at_l4(b), __VA_ARGS__)
#define Shape_l4_lC_l10_l14_at_lC(b) ((gaddr)(b) + 0x0Cu)
#define Shape_l4_lC_l10_l14_get_lC(b) rd_u32(Shape_l4_lC_l10_l14_at_lC(b))
#define Shape_l4_lC_l10_l14_set_lC(b, ...) wr_u32(Shape_l4_lC_l10_l14_at_lC(b), __VA_ARGS__)
#define Shape_l4_lC_l10_l14_at_l10(b) ((gaddr)(b) + 0x10u)
#define Shape_l4_lC_l10_l14_get_l10(b) rd_u32(Shape_l4_lC_l10_l14_at_l10(b))
#define Shape_l4_lC_l10_l14_set_l10(b, ...) wr_u32(Shape_l4_lC_l10_l14_at_l10(b), __VA_ARGS__)
#define Shape_l4_lC_l10_l14_at_l14(b) ((gaddr)(b) + 0x14u)
#define Shape_l4_lC_l10_l14_get_l14(b) rd_u32(Shape_l4_lC_l10_l14_at_l14(b))
#define Shape_l4_lC_l10_l14_set_l14(b, ...) wr_u32(Shape_l4_lC_l10_l14_at_l14(b), __VA_ARGS__)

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
#define Shape_l0_b1_at_l0(b) ((gaddr)(b))
#define Shape_l0_b1_get_l0(b) rd_u32(Shape_l0_b1_at_l0(b))
#define Shape_l0_b1_set_l0(b, ...) wr_u32(Shape_l0_b1_at_l0(b), __VA_ARGS__)
#define Shape_l0_b1_at_b1(b) ((gaddr)(b) + 0x01u)
#define Shape_l0_b1_get_b1(b) rd_u8(Shape_l0_b1_at_b1(b))
#define Shape_l0_b1_set_b1(b, ...) wr_u8(Shape_l0_b1_at_b1(b), __VA_ARGS__)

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
#define Shape_w0_l0_w2_and_4_more_1cff93_at_l0(b) ((gaddr)(b))
#define Shape_w0_l0_w2_and_4_more_1cff93_get_l0(b) rd_u32(Shape_w0_l0_w2_and_4_more_1cff93_at_l0(b))
#define Shape_w0_l0_w2_and_4_more_1cff93_set_l0(b, ...) wr_u32(Shape_w0_l0_w2_and_4_more_1cff93_at_l0(b), __VA_ARGS__)
#define Shape_w0_l0_w2_and_4_more_1cff93_at_w0(b) ((gaddr)(b))
#define Shape_w0_l0_w2_and_4_more_1cff93_get_w0(b) rd_u16(Shape_w0_l0_w2_and_4_more_1cff93_at_w0(b))
#define Shape_w0_l0_w2_and_4_more_1cff93_set_w0(b, ...) wr_u16(Shape_w0_l0_w2_and_4_more_1cff93_at_w0(b), __VA_ARGS__)
#define Shape_w0_l0_w2_and_4_more_1cff93_at_w2(b) ((gaddr)(b) + 0x02u)
#define Shape_w0_l0_w2_and_4_more_1cff93_get_w2(b) rd_u16(Shape_w0_l0_w2_and_4_more_1cff93_at_w2(b))
#define Shape_w0_l0_w2_and_4_more_1cff93_set_w2(b, ...) wr_u16(Shape_w0_l0_w2_and_4_more_1cff93_at_w2(b), __VA_ARGS__)
#define Shape_w0_l0_w2_and_4_more_1cff93_at_l4(b) ((gaddr)(b) + 0x04u)
#define Shape_w0_l0_w2_and_4_more_1cff93_get_l4(b) rd_u32(Shape_w0_l0_w2_and_4_more_1cff93_at_l4(b))
#define Shape_w0_l0_w2_and_4_more_1cff93_set_l4(b, ...) wr_u32(Shape_w0_l0_w2_and_4_more_1cff93_at_l4(b), __VA_ARGS__)
#define Shape_w0_l0_w2_and_4_more_1cff93_at_l8(b) ((gaddr)(b) + 0x08u)
#define Shape_w0_l0_w2_and_4_more_1cff93_get_l8(b) rd_u32(Shape_w0_l0_w2_and_4_more_1cff93_at_l8(b))
#define Shape_w0_l0_w2_and_4_more_1cff93_set_l8(b, ...) wr_u32(Shape_w0_l0_w2_and_4_more_1cff93_at_l8(b), __VA_ARGS__)
#define Shape_w0_l0_w2_and_4_more_1cff93_at_lC(b) ((gaddr)(b) + 0x0Cu)
#define Shape_w0_l0_w2_and_4_more_1cff93_get_lC(b) rd_u32(Shape_w0_l0_w2_and_4_more_1cff93_at_lC(b))
#define Shape_w0_l0_w2_and_4_more_1cff93_set_lC(b, ...) wr_u32(Shape_w0_l0_w2_and_4_more_1cff93_at_lC(b), __VA_ARGS__)
#define Shape_w0_l0_w2_and_4_more_1cff93_at_l10(b) ((gaddr)(b) + 0x10u)
#define Shape_w0_l0_w2_and_4_more_1cff93_get_l10(b) rd_u32(Shape_w0_l0_w2_and_4_more_1cff93_at_l10(b))
#define Shape_w0_l0_w2_and_4_more_1cff93_set_l10(b, ...) wr_u32(Shape_w0_l0_w2_and_4_more_1cff93_at_l10(b), __VA_ARGS__)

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
#define Shape_w0_l0_l4_l8_lC_l10_at_l0(b) ((gaddr)(b))
#define Shape_w0_l0_l4_l8_lC_l10_get_l0(b) rd_u32(Shape_w0_l0_l4_l8_lC_l10_at_l0(b))
#define Shape_w0_l0_l4_l8_lC_l10_set_l0(b, ...) wr_u32(Shape_w0_l0_l4_l8_lC_l10_at_l0(b), __VA_ARGS__)
#define Shape_w0_l0_l4_l8_lC_l10_at_w0(b) ((gaddr)(b))
#define Shape_w0_l0_l4_l8_lC_l10_get_w0(b) rd_s16(Shape_w0_l0_l4_l8_lC_l10_at_w0(b))
#define Shape_w0_l0_l4_l8_lC_l10_set_w0(b, ...) wr_s16(Shape_w0_l0_l4_l8_lC_l10_at_w0(b), __VA_ARGS__)
#define Shape_w0_l0_l4_l8_lC_l10_at_l4(b) ((gaddr)(b) + 0x04u)
#define Shape_w0_l0_l4_l8_lC_l10_get_l4(b) rd_u32(Shape_w0_l0_l4_l8_lC_l10_at_l4(b))
#define Shape_w0_l0_l4_l8_lC_l10_set_l4(b, ...) wr_u32(Shape_w0_l0_l4_l8_lC_l10_at_l4(b), __VA_ARGS__)
#define Shape_w0_l0_l4_l8_lC_l10_at_l8(b) ((gaddr)(b) + 0x08u)
#define Shape_w0_l0_l4_l8_lC_l10_get_l8(b) rd_u32(Shape_w0_l0_l4_l8_lC_l10_at_l8(b))
#define Shape_w0_l0_l4_l8_lC_l10_set_l8(b, ...) wr_u32(Shape_w0_l0_l4_l8_lC_l10_at_l8(b), __VA_ARGS__)
#define Shape_w0_l0_l4_l8_lC_l10_at_lC(b) ((gaddr)(b) + 0x0Cu)
#define Shape_w0_l0_l4_l8_lC_l10_get_lC(b) rd_u32(Shape_w0_l0_l4_l8_lC_l10_at_lC(b))
#define Shape_w0_l0_l4_l8_lC_l10_set_lC(b, ...) wr_u32(Shape_w0_l0_l4_l8_lC_l10_at_lC(b), __VA_ARGS__)
#define Shape_w0_l0_l4_l8_lC_l10_at_l10(b) ((gaddr)(b) + 0x10u)
#define Shape_w0_l0_l4_l8_lC_l10_get_l10(b) rd_u32(Shape_w0_l0_l4_l8_lC_l10_at_l10(b))
#define Shape_w0_l0_l4_l8_lC_l10_set_l10(b, ...) wr_u32(Shape_w0_l0_l4_l8_lC_l10_at_l10(b), __VA_ARGS__)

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
#define Shape_b0_l0_l4_at_b0(b) ((gaddr)(b))
#define Shape_b0_l0_l4_get_b0(b) rd_u8(Shape_b0_l0_l4_at_b0(b))
#define Shape_b0_l0_l4_set_b0(b, ...) wr_u8(Shape_b0_l0_l4_at_b0(b), __VA_ARGS__)
#define Shape_b0_l0_l4_at_l0(b) ((gaddr)(b))
#define Shape_b0_l0_l4_get_l0(b) rd_u32(Shape_b0_l0_l4_at_l0(b))
#define Shape_b0_l0_l4_set_l0(b, ...) wr_u32(Shape_b0_l0_l4_at_l0(b), __VA_ARGS__)
#define Shape_b0_l0_l4_at_l4(b) ((gaddr)(b) + 0x04u)
#define Shape_b0_l0_l4_get_l4(b) rd_u32(Shape_b0_l0_l4_at_l4(b))
#define Shape_b0_l0_l4_set_l4(b, ...) wr_u32(Shape_b0_l0_l4_at_l4(b), __VA_ARGS__)

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_w2 {
    uint8_t unknown_00[2];
    uint16_t w2; /* +02 */
} Shape_w2;
GAME_RECORD_SIZE(Shape_w2, 0x04);
GAME_FIELD_AT(Shape_w2, w2, w2, 0x02);
#define Shape_w2_at_w2(b) ((gaddr)(b) + 0x02u)
#define Shape_w2_get_w2(b) rd_u16(Shape_w2_at_w2(b))
#define Shape_w2_set_w2(b, ...) wr_u16(Shape_w2_at_w2(b), __VA_ARGS__)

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
#define Shape_w0_l0_w2_and_9_more_f09e51_at_l0(b) ((gaddr)(b))
#define Shape_w0_l0_w2_and_9_more_f09e51_get_l0(b) rd_u32(Shape_w0_l0_w2_and_9_more_f09e51_at_l0(b))
#define Shape_w0_l0_w2_and_9_more_f09e51_set_l0(b, ...) wr_u32(Shape_w0_l0_w2_and_9_more_f09e51_at_l0(b), __VA_ARGS__)
#define Shape_w0_l0_w2_and_9_more_f09e51_at_w0(b) ((gaddr)(b))
#define Shape_w0_l0_w2_and_9_more_f09e51_get_w0(b) rd_u16(Shape_w0_l0_w2_and_9_more_f09e51_at_w0(b))
#define Shape_w0_l0_w2_and_9_more_f09e51_set_w0(b, ...) wr_u16(Shape_w0_l0_w2_and_9_more_f09e51_at_w0(b), __VA_ARGS__)
#define Shape_w0_l0_w2_and_9_more_f09e51_at_w2(b) ((gaddr)(b) + 0x02u)
#define Shape_w0_l0_w2_and_9_more_f09e51_get_w2(b) rd_u16(Shape_w0_l0_w2_and_9_more_f09e51_at_w2(b))
#define Shape_w0_l0_w2_and_9_more_f09e51_set_w2(b, ...) wr_u16(Shape_w0_l0_w2_and_9_more_f09e51_at_w2(b), __VA_ARGS__)
#define Shape_w0_l0_w2_and_9_more_f09e51_at_l4(b) ((gaddr)(b) + 0x04u)
#define Shape_w0_l0_w2_and_9_more_f09e51_get_l4(b) rd_u32(Shape_w0_l0_w2_and_9_more_f09e51_at_l4(b))
#define Shape_w0_l0_w2_and_9_more_f09e51_set_l4(b, ...) wr_u32(Shape_w0_l0_w2_and_9_more_f09e51_at_l4(b), __VA_ARGS__)
#define Shape_w0_l0_w2_and_9_more_f09e51_at_w4(b) ((gaddr)(b) + 0x04u)
#define Shape_w0_l0_w2_and_9_more_f09e51_get_w4(b) rd_u16(Shape_w0_l0_w2_and_9_more_f09e51_at_w4(b))
#define Shape_w0_l0_w2_and_9_more_f09e51_set_w4(b, ...) wr_u16(Shape_w0_l0_w2_and_9_more_f09e51_at_w4(b), __VA_ARGS__)
#define Shape_w0_l0_w2_and_9_more_f09e51_at_w6(b) ((gaddr)(b) + 0x06u)
#define Shape_w0_l0_w2_and_9_more_f09e51_get_w6(b) rd_u16(Shape_w0_l0_w2_and_9_more_f09e51_at_w6(b))
#define Shape_w0_l0_w2_and_9_more_f09e51_set_w6(b, ...) wr_u16(Shape_w0_l0_w2_and_9_more_f09e51_at_w6(b), __VA_ARGS__)
#define Shape_w0_l0_w2_and_9_more_f09e51_at_w8(b) ((gaddr)(b) + 0x08u)
#define Shape_w0_l0_w2_and_9_more_f09e51_get_w8(b) rd_u16(Shape_w0_l0_w2_and_9_more_f09e51_at_w8(b))
#define Shape_w0_l0_w2_and_9_more_f09e51_set_w8(b, ...) wr_u16(Shape_w0_l0_w2_and_9_more_f09e51_at_w8(b), __VA_ARGS__)
#define Shape_w0_l0_w2_and_9_more_f09e51_at_wA(b) ((gaddr)(b) + 0x0Au)
#define Shape_w0_l0_w2_and_9_more_f09e51_get_wA(b) rd_u16(Shape_w0_l0_w2_and_9_more_f09e51_at_wA(b))
#define Shape_w0_l0_w2_and_9_more_f09e51_set_wA(b, ...) wr_u16(Shape_w0_l0_w2_and_9_more_f09e51_at_wA(b), __VA_ARGS__)
#define Shape_w0_l0_w2_and_9_more_f09e51_at_wC(b) ((gaddr)(b) + 0x0Cu)
#define Shape_w0_l0_w2_and_9_more_f09e51_get_wC(b) rd_u16(Shape_w0_l0_w2_and_9_more_f09e51_at_wC(b))
#define Shape_w0_l0_w2_and_9_more_f09e51_set_wC(b, ...) wr_u16(Shape_w0_l0_w2_and_9_more_f09e51_at_wC(b), __VA_ARGS__)
#define Shape_w0_l0_w2_and_9_more_f09e51_at_wE(b) ((gaddr)(b) + 0x0Eu)
#define Shape_w0_l0_w2_and_9_more_f09e51_get_wE(b) rd_u16(Shape_w0_l0_w2_and_9_more_f09e51_at_wE(b))
#define Shape_w0_l0_w2_and_9_more_f09e51_set_wE(b, ...) wr_u16(Shape_w0_l0_w2_and_9_more_f09e51_at_wE(b), __VA_ARGS__)
#define Shape_w0_l0_w2_and_9_more_f09e51_at_w10(b) ((gaddr)(b) + 0x10u)
#define Shape_w0_l0_w2_and_9_more_f09e51_get_w10(b) rd_u16(Shape_w0_l0_w2_and_9_more_f09e51_at_w10(b))
#define Shape_w0_l0_w2_and_9_more_f09e51_set_w10(b, ...) wr_u16(Shape_w0_l0_w2_and_9_more_f09e51_at_w10(b), __VA_ARGS__)
#define Shape_w0_l0_w2_and_9_more_f09e51_at_w12(b) ((gaddr)(b) + 0x12u)
#define Shape_w0_l0_w2_and_9_more_f09e51_get_w12(b) rd_u16(Shape_w0_l0_w2_and_9_more_f09e51_at_w12(b))
#define Shape_w0_l0_w2_and_9_more_f09e51_set_w12(b, ...) wr_u16(Shape_w0_l0_w2_and_9_more_f09e51_at_w12(b), __VA_ARGS__)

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
#define Shape_w0_l0_w4_and_14_more_c88487_at_l0(b) ((gaddr)(b))
#define Shape_w0_l0_w4_and_14_more_c88487_get_l0(b) rd_u32(Shape_w0_l0_w4_and_14_more_c88487_at_l0(b))
#define Shape_w0_l0_w4_and_14_more_c88487_set_l0(b, ...) wr_u32(Shape_w0_l0_w4_and_14_more_c88487_at_l0(b), __VA_ARGS__)
#define Shape_w0_l0_w4_and_14_more_c88487_at_w0(b) ((gaddr)(b))
#define Shape_w0_l0_w4_and_14_more_c88487_get_w0(b) rd_u16(Shape_w0_l0_w4_and_14_more_c88487_at_w0(b))
#define Shape_w0_l0_w4_and_14_more_c88487_set_w0(b, ...) wr_u16(Shape_w0_l0_w4_and_14_more_c88487_at_w0(b), __VA_ARGS__)
#define Shape_w0_l0_w4_and_14_more_c88487_at_l4(b) ((gaddr)(b) + 0x04u)
#define Shape_w0_l0_w4_and_14_more_c88487_get_l4(b) rd_u32(Shape_w0_l0_w4_and_14_more_c88487_at_l4(b))
#define Shape_w0_l0_w4_and_14_more_c88487_set_l4(b, ...) wr_u32(Shape_w0_l0_w4_and_14_more_c88487_at_l4(b), __VA_ARGS__)
#define Shape_w0_l0_w4_and_14_more_c88487_at_w4(b) ((gaddr)(b) + 0x04u)
#define Shape_w0_l0_w4_and_14_more_c88487_get_w4(b) rd_u16(Shape_w0_l0_w4_and_14_more_c88487_at_w4(b))
#define Shape_w0_l0_w4_and_14_more_c88487_set_w4(b, ...) wr_u16(Shape_w0_l0_w4_and_14_more_c88487_at_w4(b), __VA_ARGS__)
#define Shape_w0_l0_w4_and_14_more_c88487_at_w6(b) ((gaddr)(b) + 0x06u)
#define Shape_w0_l0_w4_and_14_more_c88487_get_w6(b) rd_u16(Shape_w0_l0_w4_and_14_more_c88487_at_w6(b))
#define Shape_w0_l0_w4_and_14_more_c88487_set_w6(b, ...) wr_u16(Shape_w0_l0_w4_and_14_more_c88487_at_w6(b), __VA_ARGS__)
#define Shape_w0_l0_w4_and_14_more_c88487_at_l8(b) ((gaddr)(b) + 0x08u)
#define Shape_w0_l0_w4_and_14_more_c88487_get_l8(b) rd_u32(Shape_w0_l0_w4_and_14_more_c88487_at_l8(b))
#define Shape_w0_l0_w4_and_14_more_c88487_set_l8(b, ...) wr_u32(Shape_w0_l0_w4_and_14_more_c88487_at_l8(b), __VA_ARGS__)
#define Shape_w0_l0_w4_and_14_more_c88487_at_w8(b) ((gaddr)(b) + 0x08u)
#define Shape_w0_l0_w4_and_14_more_c88487_get_w8(b) rd_u16(Shape_w0_l0_w4_and_14_more_c88487_at_w8(b))
#define Shape_w0_l0_w4_and_14_more_c88487_set_w8(b, ...) wr_u16(Shape_w0_l0_w4_and_14_more_c88487_at_w8(b), __VA_ARGS__)
#define Shape_w0_l0_w4_and_14_more_c88487_at_wC(b) ((gaddr)(b) + 0x0Cu)
#define Shape_w0_l0_w4_and_14_more_c88487_get_wC(b) rd_u16(Shape_w0_l0_w4_and_14_more_c88487_at_wC(b))
#define Shape_w0_l0_w4_and_14_more_c88487_set_wC(b, ...) wr_u16(Shape_w0_l0_w4_and_14_more_c88487_at_wC(b), __VA_ARGS__)
#define Shape_w0_l0_w4_and_14_more_c88487_at_wE(b) ((gaddr)(b) + 0x0Eu)
#define Shape_w0_l0_w4_and_14_more_c88487_get_wE(b) rd_u16(Shape_w0_l0_w4_and_14_more_c88487_at_wE(b))
#define Shape_w0_l0_w4_and_14_more_c88487_set_wE(b, ...) wr_u16(Shape_w0_l0_w4_and_14_more_c88487_at_wE(b), __VA_ARGS__)
#define Shape_w0_l0_w4_and_14_more_c88487_at_l10(b) ((gaddr)(b) + 0x10u)
#define Shape_w0_l0_w4_and_14_more_c88487_get_l10(b) rd_u32(Shape_w0_l0_w4_and_14_more_c88487_at_l10(b))
#define Shape_w0_l0_w4_and_14_more_c88487_set_l10(b, ...) wr_u32(Shape_w0_l0_w4_and_14_more_c88487_at_l10(b), __VA_ARGS__)
#define Shape_w0_l0_w4_and_14_more_c88487_at_w16(b) ((gaddr)(b) + 0x16u)
#define Shape_w0_l0_w4_and_14_more_c88487_get_w16(b) rd_u16(Shape_w0_l0_w4_and_14_more_c88487_at_w16(b))
#define Shape_w0_l0_w4_and_14_more_c88487_set_w16(b, ...) wr_u16(Shape_w0_l0_w4_and_14_more_c88487_at_w16(b), __VA_ARGS__)
#define Shape_w0_l0_w4_and_14_more_c88487_at_b28(b) ((gaddr)(b) + 0x28u)
#define Shape_w0_l0_w4_and_14_more_c88487_get_b28(b) rd_u8(Shape_w0_l0_w4_and_14_more_c88487_at_b28(b))
#define Shape_w0_l0_w4_and_14_more_c88487_set_b28(b, ...) wr_u8(Shape_w0_l0_w4_and_14_more_c88487_at_b28(b), __VA_ARGS__)
#define Shape_w0_l0_w4_and_14_more_c88487_at_b2A(b) ((gaddr)(b) + 0x2Au)
#define Shape_w0_l0_w4_and_14_more_c88487_get_b2A(b) rd_u8(Shape_w0_l0_w4_and_14_more_c88487_at_b2A(b))
#define Shape_w0_l0_w4_and_14_more_c88487_set_b2A(b, ...) wr_u8(Shape_w0_l0_w4_and_14_more_c88487_at_b2A(b), __VA_ARGS__)
#define Shape_w0_l0_w4_and_14_more_c88487_at_w30(b) ((gaddr)(b) + 0x30u)
#define Shape_w0_l0_w4_and_14_more_c88487_get_w30(b) rd_u16(Shape_w0_l0_w4_and_14_more_c88487_at_w30(b))
#define Shape_w0_l0_w4_and_14_more_c88487_set_w30(b, ...) wr_u16(Shape_w0_l0_w4_and_14_more_c88487_at_w30(b), __VA_ARGS__)
#define Shape_w0_l0_w4_and_14_more_c88487_at_w32(b) ((gaddr)(b) + 0x32u)
#define Shape_w0_l0_w4_and_14_more_c88487_get_w32(b) rd_u16(Shape_w0_l0_w4_and_14_more_c88487_at_w32(b))
#define Shape_w0_l0_w4_and_14_more_c88487_set_w32(b, ...) wr_u16(Shape_w0_l0_w4_and_14_more_c88487_at_w32(b), __VA_ARGS__)
#define Shape_w0_l0_w4_and_14_more_c88487_at_w4A(b) ((gaddr)(b) + 0x4Au)
#define Shape_w0_l0_w4_and_14_more_c88487_get_w4A(b) rd_u16(Shape_w0_l0_w4_and_14_more_c88487_at_w4A(b))
#define Shape_w0_l0_w4_and_14_more_c88487_set_w4A(b, ...) wr_u16(Shape_w0_l0_w4_and_14_more_c88487_at_w4A(b), __VA_ARGS__)
#define Shape_w0_l0_w4_and_14_more_c88487_at_w6C(b) ((gaddr)(b) + 0x6Cu)
#define Shape_w0_l0_w4_and_14_more_c88487_get_w6C(b) rd_u16(Shape_w0_l0_w4_and_14_more_c88487_at_w6C(b))
#define Shape_w0_l0_w4_and_14_more_c88487_set_w6C(b, ...) wr_u16(Shape_w0_l0_w4_and_14_more_c88487_at_w6C(b), __VA_ARGS__)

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
#define Shape_b1_w2_at_b1(b) ((gaddr)(b) + 0x01u)
#define Shape_b1_w2_get_b1(b) rd_u8(Shape_b1_w2_at_b1(b))
#define Shape_b1_w2_set_b1(b, ...) wr_u8(Shape_b1_w2_at_b1(b), __VA_ARGS__)
#define Shape_b1_w2_at_w2(b) ((gaddr)(b) + 0x02u)
#define Shape_b1_w2_get_w2(b) rd_u16(Shape_b1_w2_at_w2(b))
#define Shape_b1_w2_set_w2(b, ...) wr_u16(Shape_b1_w2_at_w2(b), __VA_ARGS__)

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
#define Shape_w3E_w42_at_w3E(b) ((gaddr)(b) + 0x3Eu)
#define Shape_w3E_w42_get_w3E(b) rd_u16(Shape_w3E_w42_at_w3E(b))
#define Shape_w3E_w42_set_w3E(b, ...) wr_u16(Shape_w3E_w42_at_w3E(b), __VA_ARGS__)
#define Shape_w3E_w42_at_w42(b) ((gaddr)(b) + 0x42u)
#define Shape_w3E_w42_get_w42(b) rd_u16(Shape_w3E_w42_at_w42(b))
#define Shape_w3E_w42_set_w42(b, ...) wr_u16(Shape_w3E_w42_at_w42(b), __VA_ARGS__)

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
#define Shape_w4_b1E_at_w4(b) ((gaddr)(b) + 0x04u)
#define Shape_w4_b1E_get_w4(b) rd_u16(Shape_w4_b1E_at_w4(b))
#define Shape_w4_b1E_set_w4(b, ...) wr_u16(Shape_w4_b1E_at_w4(b), __VA_ARGS__)
#define Shape_w4_b1E_at_b1E(b) ((gaddr)(b) + 0x1Eu)
#define Shape_w4_b1E_get_b1E(b) rd_u8(Shape_w4_b1E_at_b1E(b))
#define Shape_w4_b1E_set_b1E(b, ...) wr_u8(Shape_w4_b1E_at_b1E(b), __VA_ARGS__)

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_w20 {
    uint8_t unknown_00[32];
    uint16_t w20; /* +20 */
} Shape_w20;
GAME_RECORD_SIZE(Shape_w20, 0x22);
GAME_FIELD_AT(Shape_w20, w20, w20, 0x20);
#define Shape_w20_at_w20(b) ((gaddr)(b) + 0x20u)
#define Shape_w20_get_w20(b) rd_u16(Shape_w20_at_w20(b))
#define Shape_w20_set_w20(b, ...) wr_u16(Shape_w20_at_w20(b), __VA_ARGS__)

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_w3A {
    uint8_t unknown_00[58];
    uint16_t w3A; /* +3A */
} Shape_w3A;
GAME_RECORD_SIZE(Shape_w3A, 0x3C);
GAME_FIELD_AT(Shape_w3A, w3A, w3A, 0x3A);
#define Shape_w3A_at_w3A(b) ((gaddr)(b) + 0x3Au)
#define Shape_w3A_get_w3A(b) rd_u16(Shape_w3A_at_w3A(b))
#define Shape_w3A_set_w3A(b, ...) wr_u16(Shape_w3A_at_w3A(b), __VA_ARGS__)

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
#define Shape_b0_w2_at_b0(b) ((gaddr)(b))
#define Shape_b0_w2_get_b0(b) rd_u8(Shape_b0_w2_at_b0(b))
#define Shape_b0_w2_set_b0(b, ...) wr_u8(Shape_b0_w2_at_b0(b), __VA_ARGS__)
#define Shape_b0_w2_at_w2(b) ((gaddr)(b) + 0x02u)
#define Shape_b0_w2_get_w2(b) rd_u16(Shape_b0_w2_at_w2(b))
#define Shape_b0_w2_set_w2(b, ...) wr_u16(Shape_b0_w2_at_w2(b), __VA_ARGS__)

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
#define Shape_w0_w2_w4_w6_w8_at_w0(b) ((gaddr)(b))
#define Shape_w0_w2_w4_w6_w8_get_w0(b) rd_s16(Shape_w0_w2_w4_w6_w8_at_w0(b))
#define Shape_w0_w2_w4_w6_w8_set_w0(b, ...) wr_s16(Shape_w0_w2_w4_w6_w8_at_w0(b), __VA_ARGS__)
#define Shape_w0_w2_w4_w6_w8_at_w2(b) ((gaddr)(b) + 0x02u)
#define Shape_w0_w2_w4_w6_w8_get_w2(b) rd_s16(Shape_w0_w2_w4_w6_w8_at_w2(b))
#define Shape_w0_w2_w4_w6_w8_set_w2(b, ...) wr_s16(Shape_w0_w2_w4_w6_w8_at_w2(b), __VA_ARGS__)
#define Shape_w0_w2_w4_w6_w8_at_w4(b) ((gaddr)(b) + 0x04u)
#define Shape_w0_w2_w4_w6_w8_get_w4(b) rd_s16(Shape_w0_w2_w4_w6_w8_at_w4(b))
#define Shape_w0_w2_w4_w6_w8_set_w4(b, ...) wr_s16(Shape_w0_w2_w4_w6_w8_at_w4(b), __VA_ARGS__)
#define Shape_w0_w2_w4_w6_w8_at_w6(b) ((gaddr)(b) + 0x06u)
#define Shape_w0_w2_w4_w6_w8_get_w6(b) rd_s16(Shape_w0_w2_w4_w6_w8_at_w6(b))
#define Shape_w0_w2_w4_w6_w8_set_w6(b, ...) wr_s16(Shape_w0_w2_w4_w6_w8_at_w6(b), __VA_ARGS__)
#define Shape_w0_w2_w4_w6_w8_at_w8(b) ((gaddr)(b) + 0x08u)
#define Shape_w0_w2_w4_w6_w8_get_w8(b) rd_s16(Shape_w0_w2_w4_w6_w8_at_w8(b))
#define Shape_w0_w2_w4_w6_w8_set_w8(b, ...) wr_s16(Shape_w0_w2_w4_w6_w8_at_w8(b), __VA_ARGS__)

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
#define Shape_b0_b1B_at_b0(b) ((gaddr)(b))
#define Shape_b0_b1B_get_b0(b) rd_u8(Shape_b0_b1B_at_b0(b))
#define Shape_b0_b1B_set_b0(b, ...) wr_u8(Shape_b0_b1B_at_b0(b), __VA_ARGS__)
#define Shape_b0_b1B_at_b1B(b) ((gaddr)(b) + 0x1Bu)
#define Shape_b0_b1B_get_b1B(b) rd_u8(Shape_b0_b1B_at_b1B(b))
#define Shape_b0_b1B_set_b1B(b, ...) wr_u8(Shape_b0_b1B_at_b1B(b), __VA_ARGS__)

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
#define Shape_w0_w6_w8_wA_w10_at_w0(b) ((gaddr)(b))
#define Shape_w0_w6_w8_wA_w10_get_w0(b) rd_u16(Shape_w0_w6_w8_wA_w10_at_w0(b))
#define Shape_w0_w6_w8_wA_w10_set_w0(b, ...) wr_u16(Shape_w0_w6_w8_wA_w10_at_w0(b), __VA_ARGS__)
#define Shape_w0_w6_w8_wA_w10_at_w6(b) ((gaddr)(b) + 0x06u)
#define Shape_w0_w6_w8_wA_w10_get_w6(b) rd_s16(Shape_w0_w6_w8_wA_w10_at_w6(b))
#define Shape_w0_w6_w8_wA_w10_set_w6(b, ...) wr_s16(Shape_w0_w6_w8_wA_w10_at_w6(b), __VA_ARGS__)
#define Shape_w0_w6_w8_wA_w10_at_w8(b) ((gaddr)(b) + 0x08u)
#define Shape_w0_w6_w8_wA_w10_get_w8(b) rd_s16(Shape_w0_w6_w8_wA_w10_at_w8(b))
#define Shape_w0_w6_w8_wA_w10_set_w8(b, ...) wr_s16(Shape_w0_w6_w8_wA_w10_at_w8(b), __VA_ARGS__)
#define Shape_w0_w6_w8_wA_w10_at_wA(b) ((gaddr)(b) + 0x0Au)
#define Shape_w0_w6_w8_wA_w10_get_wA(b) rd_s16(Shape_w0_w6_w8_wA_w10_at_wA(b))
#define Shape_w0_w6_w8_wA_w10_set_wA(b, ...) wr_s16(Shape_w0_w6_w8_wA_w10_at_wA(b), __VA_ARGS__)
#define Shape_w0_w6_w8_wA_w10_at_w10(b) ((gaddr)(b) + 0x10u)
#define Shape_w0_w6_w8_wA_w10_get_w10(b) rd_s16(Shape_w0_w6_w8_wA_w10_at_w10(b))
#define Shape_w0_w6_w8_wA_w10_set_w10(b, ...) wr_s16(Shape_w0_w6_w8_wA_w10_at_w10(b), __VA_ARGS__)

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_b12 {
    uint8_t unknown_00[18];
    uint8_t b12; /* +12 */
} Shape_b12;
GAME_RECORD_SIZE(Shape_b12, 0x13);
GAME_FIELD_AT(Shape_b12, b12, b12, 0x12);
#define Shape_b12_at_b12(b) ((gaddr)(b) + 0x12u)
#define Shape_b12_get_b12(b) rd_u8(Shape_b12_at_b12(b))
#define Shape_b12_set_b12(b, ...) wr_u8(Shape_b12_at_b12(b), __VA_ARGS__)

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
#define Shape_w0_w2C_at_w0(b) ((gaddr)(b))
#define Shape_w0_w2C_get_w0(b) rd_u16(Shape_w0_w2C_at_w0(b))
#define Shape_w0_w2C_set_w0(b, ...) wr_u16(Shape_w0_w2C_at_w0(b), __VA_ARGS__)
#define Shape_w0_w2C_at_w2C(b) ((gaddr)(b) + 0x2Cu)
#define Shape_w0_w2C_get_w2C(b) rd_u16(Shape_w0_w2C_at_w2C(b))
#define Shape_w0_w2C_set_w2C(b, ...) wr_u16(Shape_w0_w2C_at_w2C(b), __VA_ARGS__)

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
#define Shape_w0_l0_w4_at_l0(b) ((gaddr)(b))
#define Shape_w0_l0_w4_get_l0(b) rd_u32(Shape_w0_l0_w4_at_l0(b))
#define Shape_w0_l0_w4_set_l0(b, ...) wr_u32(Shape_w0_l0_w4_at_l0(b), __VA_ARGS__)
#define Shape_w0_l0_w4_at_w0(b) ((gaddr)(b))
#define Shape_w0_l0_w4_get_w0(b) rd_u16(Shape_w0_l0_w4_at_w0(b))
#define Shape_w0_l0_w4_set_w0(b, ...) wr_u16(Shape_w0_l0_w4_at_w0(b), __VA_ARGS__)
#define Shape_w0_l0_w4_at_w4(b) ((gaddr)(b) + 0x04u)
#define Shape_w0_l0_w4_get_w4(b) rd_u16(Shape_w0_l0_w4_at_w4(b))
#define Shape_w0_l0_w4_set_w4(b, ...) wr_u16(Shape_w0_l0_w4_at_w4(b), __VA_ARGS__)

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
#define Shape_b0_lC_at_b0(b) ((gaddr)(b))
#define Shape_b0_lC_get_b0(b) rd_u8(Shape_b0_lC_at_b0(b))
#define Shape_b0_lC_set_b0(b, ...) wr_u8(Shape_b0_lC_at_b0(b), __VA_ARGS__)
#define Shape_b0_lC_at_lC(b) ((gaddr)(b) + 0x0Cu)
#define Shape_b0_lC_get_lC(b) rd_u32(Shape_b0_lC_at_lC(b))
#define Shape_b0_lC_set_lC(b, ...) wr_u32(Shape_b0_lC_at_lC(b), __VA_ARGS__)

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
#define Shape_l0_l8_at_l0(b) ((gaddr)(b))
#define Shape_l0_l8_get_l0(b) rd_u32(Shape_l0_l8_at_l0(b))
#define Shape_l0_l8_set_l0(b, ...) wr_u32(Shape_l0_l8_at_l0(b), __VA_ARGS__)
#define Shape_l0_l8_at_l8(b) ((gaddr)(b) + 0x08u)
#define Shape_l0_l8_get_l8(b) rd_u32(Shape_l0_l8_at_l8(b))
#define Shape_l0_l8_set_l8(b, ...) wr_u32(Shape_l0_l8_at_l8(b), __VA_ARGS__)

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
#define Shape_w0_b6_at_w0(b) ((gaddr)(b))
#define Shape_w0_b6_get_w0(b) rd_s16(Shape_w0_b6_at_w0(b))
#define Shape_w0_b6_set_w0(b, ...) wr_s16(Shape_w0_b6_at_w0(b), __VA_ARGS__)
#define Shape_w0_b6_at_b6(b) ((gaddr)(b) + 0x06u)
#define Shape_w0_b6_get_b6(b) rd_u8(Shape_w0_b6_at_b6(b))
#define Shape_w0_b6_set_b6(b, ...) wr_u8(Shape_w0_b6_at_b6(b), __VA_ARGS__)

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_w6 {
    uint8_t unknown_00[6];
    uint16_t w6; /* +06 */
} Shape_w6;
GAME_RECORD_SIZE(Shape_w6, 0x08);
GAME_FIELD_AT(Shape_w6, w6, w6, 0x06);
#define Shape_w6_at_w6(b) ((gaddr)(b) + 0x06u)
#define Shape_w6_get_w6(b) rd_u16(Shape_w6_at_w6(b))
#define Shape_w6_set_w6(b, ...) wr_u16(Shape_w6_at_w6(b), __VA_ARGS__)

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
#define Shape_b0_w0_l2_at_b0(b) ((gaddr)(b))
#define Shape_b0_w0_l2_get_b0(b) rd_u8(Shape_b0_w0_l2_at_b0(b))
#define Shape_b0_w0_l2_set_b0(b, ...) wr_u8(Shape_b0_w0_l2_at_b0(b), __VA_ARGS__)
#define Shape_b0_w0_l2_at_w0(b) ((gaddr)(b))
#define Shape_b0_w0_l2_get_w0(b) rd_s16(Shape_b0_w0_l2_at_w0(b))
#define Shape_b0_w0_l2_set_w0(b, ...) wr_s16(Shape_b0_w0_l2_at_w0(b), __VA_ARGS__)
#define Shape_b0_w0_l2_at_l2(b) ((gaddr)(b) + 0x02u)
#define Shape_b0_w0_l2_get_l2(b) rd_s32(Shape_b0_w0_l2_at_l2(b))
#define Shape_b0_w0_l2_set_l2(b, ...) wr_s32(Shape_b0_w0_l2_at_l2(b), __VA_ARGS__)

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
#define Shape_l0_l4_l8_and_5_more_009f6f_at_l0(b) ((gaddr)(b))
#define Shape_l0_l4_l8_and_5_more_009f6f_get_l0(b) rd_s32(Shape_l0_l4_l8_and_5_more_009f6f_at_l0(b))
#define Shape_l0_l4_l8_and_5_more_009f6f_set_l0(b, ...) wr_s32(Shape_l0_l4_l8_and_5_more_009f6f_at_l0(b), __VA_ARGS__)
#define Shape_l0_l4_l8_and_5_more_009f6f_at_l4(b) ((gaddr)(b) + 0x04u)
#define Shape_l0_l4_l8_and_5_more_009f6f_get_l4(b) rd_s32(Shape_l0_l4_l8_and_5_more_009f6f_at_l4(b))
#define Shape_l0_l4_l8_and_5_more_009f6f_set_l4(b, ...) wr_s32(Shape_l0_l4_l8_and_5_more_009f6f_at_l4(b), __VA_ARGS__)
#define Shape_l0_l4_l8_and_5_more_009f6f_at_l8(b) ((gaddr)(b) + 0x08u)
#define Shape_l0_l4_l8_and_5_more_009f6f_get_l8(b) rd_s32(Shape_l0_l4_l8_and_5_more_009f6f_at_l8(b))
#define Shape_l0_l4_l8_and_5_more_009f6f_set_l8(b, ...) wr_s32(Shape_l0_l4_l8_and_5_more_009f6f_at_l8(b), __VA_ARGS__)
#define Shape_l0_l4_l8_and_5_more_009f6f_at_b26(b) ((gaddr)(b) + 0x26u)
#define Shape_l0_l4_l8_and_5_more_009f6f_get_b26(b) rd_u8(Shape_l0_l4_l8_and_5_more_009f6f_at_b26(b))
#define Shape_l0_l4_l8_and_5_more_009f6f_set_b26(b, ...) wr_u8(Shape_l0_l4_l8_and_5_more_009f6f_at_b26(b), __VA_ARGS__)
#define Shape_l0_l4_l8_and_5_more_009f6f_at_b27(b) ((gaddr)(b) + 0x27u)
#define Shape_l0_l4_l8_and_5_more_009f6f_get_b27(b) rd_u8(Shape_l0_l4_l8_and_5_more_009f6f_at_b27(b))
#define Shape_l0_l4_l8_and_5_more_009f6f_set_b27(b, ...) wr_u8(Shape_l0_l4_l8_and_5_more_009f6f_at_b27(b), __VA_ARGS__)
#define Shape_l0_l4_l8_and_5_more_009f6f_at_w2E(b) ((gaddr)(b) + 0x2Eu)
#define Shape_l0_l4_l8_and_5_more_009f6f_get_w2E(b) rd_s16(Shape_l0_l4_l8_and_5_more_009f6f_at_w2E(b))
#define Shape_l0_l4_l8_and_5_more_009f6f_set_w2E(b, ...) wr_s16(Shape_l0_l4_l8_and_5_more_009f6f_at_w2E(b), __VA_ARGS__)
#define Shape_l0_l4_l8_and_5_more_009f6f_at_w30(b) ((gaddr)(b) + 0x30u)
#define Shape_l0_l4_l8_and_5_more_009f6f_get_w30(b) rd_s16(Shape_l0_l4_l8_and_5_more_009f6f_at_w30(b))
#define Shape_l0_l4_l8_and_5_more_009f6f_set_w30(b, ...) wr_s16(Shape_l0_l4_l8_and_5_more_009f6f_at_w30(b), __VA_ARGS__)
#define Shape_l0_l4_l8_and_5_more_009f6f_at_w32(b) ((gaddr)(b) + 0x32u)
#define Shape_l0_l4_l8_and_5_more_009f6f_get_w32(b) rd_s16(Shape_l0_l4_l8_and_5_more_009f6f_at_w32(b))
#define Shape_l0_l4_l8_and_5_more_009f6f_set_w32(b, ...) wr_s16(Shape_l0_l4_l8_and_5_more_009f6f_at_w32(b), __VA_ARGS__)

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_l14 {
    uint8_t unknown_00[20];
    int32_t l14; /* +14 */
} Shape_l14;
GAME_RECORD_SIZE(Shape_l14, 0x18);
GAME_FIELD_AT(Shape_l14, l14, l14, 0x14);
#define Shape_l14_at_l14(b) ((gaddr)(b) + 0x14u)
#define Shape_l14_get_l14(b) rd_s32(Shape_l14_at_l14(b))
#define Shape_l14_set_l14(b, ...) wr_s32(Shape_l14_at_l14(b), __VA_ARGS__)

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_w10 {
    uint8_t unknown_00[16];
    uint16_t w10; /* +10 */
} Shape_w10;
GAME_RECORD_SIZE(Shape_w10, 0x12);
GAME_FIELD_AT(Shape_w10, w10, w10, 0x10);
#define Shape_w10_at_w10(b) ((gaddr)(b) + 0x10u)
#define Shape_w10_get_w10(b) rd_u16(Shape_w10_at_w10(b))
#define Shape_w10_set_w10(b, ...) wr_u16(Shape_w10_at_w10(b), __VA_ARGS__)

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_w36 {
    uint8_t unknown_00[54];
    uint16_t w36; /* +36 */
} Shape_w36;
GAME_RECORD_SIZE(Shape_w36, 0x38);
GAME_FIELD_AT(Shape_w36, w36, w36, 0x36);
#define Shape_w36_at_w36(b) ((gaddr)(b) + 0x36u)
#define Shape_w36_get_w36(b) rd_u16(Shape_w36_at_w36(b))
#define Shape_w36_set_w36(b, ...) wr_u16(Shape_w36_at_w36(b), __VA_ARGS__)

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_w4 {
    uint8_t unknown_00[4];
    int16_t w4; /* +04 */
} Shape_w4;
GAME_RECORD_SIZE(Shape_w4, 0x06);
GAME_FIELD_AT(Shape_w4, w4, w4, 0x04);
#define Shape_w4_at_w4(b) ((gaddr)(b) + 0x04u)
#define Shape_w4_get_w4(b) rd_s16(Shape_w4_at_w4(b))
#define Shape_w4_set_w4(b, ...) wr_s16(Shape_w4_at_w4(b), __VA_ARGS__)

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
#define Shape_w0_l8_w46_w48_at_w0(b) ((gaddr)(b))
#define Shape_w0_l8_w46_w48_get_w0(b) rd_u16(Shape_w0_l8_w46_w48_at_w0(b))
#define Shape_w0_l8_w46_w48_set_w0(b, ...) wr_u16(Shape_w0_l8_w46_w48_at_w0(b), __VA_ARGS__)
#define Shape_w0_l8_w46_w48_at_l8(b) ((gaddr)(b) + 0x08u)
#define Shape_w0_l8_w46_w48_get_l8(b) rd_u32(Shape_w0_l8_w46_w48_at_l8(b))
#define Shape_w0_l8_w46_w48_set_l8(b, ...) wr_u32(Shape_w0_l8_w46_w48_at_l8(b), __VA_ARGS__)
#define Shape_w0_l8_w46_w48_at_w46(b) ((gaddr)(b) + 0x46u)
#define Shape_w0_l8_w46_w48_get_w46(b) rd_u16(Shape_w0_l8_w46_w48_at_w46(b))
#define Shape_w0_l8_w46_w48_set_w46(b, ...) wr_u16(Shape_w0_l8_w46_w48_at_w46(b), __VA_ARGS__)
#define Shape_w0_l8_w46_w48_at_w48(b) ((gaddr)(b) + 0x48u)
#define Shape_w0_l8_w46_w48_get_w48(b) rd_u16(Shape_w0_l8_w46_w48_at_w48(b))
#define Shape_w0_l8_w46_w48_set_w48(b, ...) wr_u16(Shape_w0_l8_w46_w48_at_w48(b), __VA_ARGS__)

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
#define Shape_w0_l0_w2_at_l0(b) ((gaddr)(b))
#define Shape_w0_l0_w2_get_l0(b) rd_u32(Shape_w0_l0_w2_at_l0(b))
#define Shape_w0_l0_w2_set_l0(b, ...) wr_u32(Shape_w0_l0_w2_at_l0(b), __VA_ARGS__)
#define Shape_w0_l0_w2_at_w0(b) ((gaddr)(b))
#define Shape_w0_l0_w2_get_w0(b) rd_s16(Shape_w0_l0_w2_at_w0(b))
#define Shape_w0_l0_w2_set_w0(b, ...) wr_s16(Shape_w0_l0_w2_at_w0(b), __VA_ARGS__)
#define Shape_w0_l0_w2_at_w2(b) ((gaddr)(b) + 0x02u)
#define Shape_w0_l0_w2_get_w2(b) rd_s16(Shape_w0_l0_w2_at_w2(b))
#define Shape_w0_l0_w2_set_w2(b, ...) wr_s16(Shape_w0_l0_w2_at_w2(b), __VA_ARGS__)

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
#define Shape_l0_lC_at_l0(b) ((gaddr)(b))
#define Shape_l0_lC_get_l0(b) rd_u32(Shape_l0_lC_at_l0(b))
#define Shape_l0_lC_set_l0(b, ...) wr_u32(Shape_l0_lC_at_l0(b), __VA_ARGS__)
#define Shape_l0_lC_at_lC(b) ((gaddr)(b) + 0x0Cu)
#define Shape_l0_lC_get_lC(b) rd_u32(Shape_l0_lC_at_lC(b))
#define Shape_l0_lC_set_lC(b, ...) wr_u32(Shape_l0_lC_at_lC(b), __VA_ARGS__)

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_w0_l2 {
    uint16_t w0; /* +00 */
    uint32_t l2; /* +02 */
} Shape_w0_l2;
GAME_RECORD_SIZE(Shape_w0_l2, 0x06);
GAME_FIELD_AT(Shape_w0_l2, w0, w0, 0x00);
GAME_FIELD_AT(Shape_w0_l2, l2, l2, 0x02);
#define Shape_w0_l2_at_w0(b) ((gaddr)(b))
#define Shape_w0_l2_get_w0(b) rd_u16(Shape_w0_l2_at_w0(b))
#define Shape_w0_l2_set_w0(b, ...) wr_u16(Shape_w0_l2_at_w0(b), __VA_ARGS__)
#define Shape_w0_l2_at_l2(b) ((gaddr)(b) + 0x02u)
#define Shape_w0_l2_get_l2(b) rd_u32(Shape_w0_l2_at_l2(b))
#define Shape_w0_l2_set_l2(b, ...) wr_u32(Shape_w0_l2_at_l2(b), __VA_ARGS__)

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
#define Shape_l0_l4_l8_and_4_more_af48e0_at_l0(b) ((gaddr)(b))
#define Shape_l0_l4_l8_and_4_more_af48e0_get_l0(b) rd_u32(Shape_l0_l4_l8_and_4_more_af48e0_at_l0(b))
#define Shape_l0_l4_l8_and_4_more_af48e0_set_l0(b, ...) wr_u32(Shape_l0_l4_l8_and_4_more_af48e0_at_l0(b), __VA_ARGS__)
#define Shape_l0_l4_l8_and_4_more_af48e0_at_l4(b) ((gaddr)(b) + 0x04u)
#define Shape_l0_l4_l8_and_4_more_af48e0_get_l4(b) rd_u32(Shape_l0_l4_l8_and_4_more_af48e0_at_l4(b))
#define Shape_l0_l4_l8_and_4_more_af48e0_set_l4(b, ...) wr_u32(Shape_l0_l4_l8_and_4_more_af48e0_at_l4(b), __VA_ARGS__)
#define Shape_l0_l4_l8_and_4_more_af48e0_at_l8(b) ((gaddr)(b) + 0x08u)
#define Shape_l0_l4_l8_and_4_more_af48e0_get_l8(b) rd_u32(Shape_l0_l4_l8_and_4_more_af48e0_at_l8(b))
#define Shape_l0_l4_l8_and_4_more_af48e0_set_l8(b, ...) wr_u32(Shape_l0_l4_l8_and_4_more_af48e0_at_l8(b), __VA_ARGS__)
#define Shape_l0_l4_l8_and_4_more_af48e0_at_w26(b) ((gaddr)(b) + 0x26u)
#define Shape_l0_l4_l8_and_4_more_af48e0_get_w26(b) rd_u16(Shape_l0_l4_l8_and_4_more_af48e0_at_w26(b))
#define Shape_l0_l4_l8_and_4_more_af48e0_set_w26(b, ...) wr_u16(Shape_l0_l4_l8_and_4_more_af48e0_at_w26(b), __VA_ARGS__)
#define Shape_l0_l4_l8_and_4_more_af48e0_at_w28(b) ((gaddr)(b) + 0x28u)
#define Shape_l0_l4_l8_and_4_more_af48e0_get_w28(b) rd_s16(Shape_l0_l4_l8_and_4_more_af48e0_at_w28(b))
#define Shape_l0_l4_l8_and_4_more_af48e0_set_w28(b, ...) wr_s16(Shape_l0_l4_l8_and_4_more_af48e0_at_w28(b), __VA_ARGS__)
#define Shape_l0_l4_l8_and_4_more_af48e0_at_w30(b) ((gaddr)(b) + 0x30u)
#define Shape_l0_l4_l8_and_4_more_af48e0_get_w30(b) rd_u16(Shape_l0_l4_l8_and_4_more_af48e0_at_w30(b))
#define Shape_l0_l4_l8_and_4_more_af48e0_set_w30(b, ...) wr_u16(Shape_l0_l4_l8_and_4_more_af48e0_at_w30(b), __VA_ARGS__)
#define Shape_l0_l4_l8_and_4_more_af48e0_at_w32(b) ((gaddr)(b) + 0x32u)
#define Shape_l0_l4_l8_and_4_more_af48e0_get_w32(b) rd_u16(Shape_l0_l4_l8_and_4_more_af48e0_at_w32(b))
#define Shape_l0_l4_l8_and_4_more_af48e0_set_w32(b, ...) wr_u16(Shape_l0_l4_l8_and_4_more_af48e0_at_w32(b), __VA_ARGS__)

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_wn2 {
    uint16_t wn2; /* +00 */
} Shape_wn2;
GAME_RECORD_SIZE(Shape_wn2, 0x02);
/* The base address points 0x2 bytes into Shape_wn2: locals lie below it. */
GAME_FIELD_AT(Shape_wn2, wn2, wn2, 0x00);
#define Shape_wn2_at_wn2(b) ((gaddr)(b) - 0x02u)
#define Shape_wn2_get_wn2(b) rd_u16(Shape_wn2_at_wn2(b))
#define Shape_wn2_set_wn2(b, ...) wr_u16(Shape_wn2_at_wn2(b), __VA_ARGS__)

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
#define Shape_w0_w8_wA_wC_wE_at_w0(b) ((gaddr)(b))
#define Shape_w0_w8_wA_wC_wE_get_w0(b) rd_u16(Shape_w0_w8_wA_wC_wE_at_w0(b))
#define Shape_w0_w8_wA_wC_wE_set_w0(b, ...) wr_u16(Shape_w0_w8_wA_wC_wE_at_w0(b), __VA_ARGS__)
#define Shape_w0_w8_wA_wC_wE_at_w8(b) ((gaddr)(b) + 0x08u)
#define Shape_w0_w8_wA_wC_wE_get_w8(b) rd_u16(Shape_w0_w8_wA_wC_wE_at_w8(b))
#define Shape_w0_w8_wA_wC_wE_set_w8(b, ...) wr_u16(Shape_w0_w8_wA_wC_wE_at_w8(b), __VA_ARGS__)
#define Shape_w0_w8_wA_wC_wE_at_wA(b) ((gaddr)(b) + 0x0Au)
#define Shape_w0_w8_wA_wC_wE_get_wA(b) rd_u16(Shape_w0_w8_wA_wC_wE_at_wA(b))
#define Shape_w0_w8_wA_wC_wE_set_wA(b, ...) wr_u16(Shape_w0_w8_wA_wC_wE_at_wA(b), __VA_ARGS__)
#define Shape_w0_w8_wA_wC_wE_at_wC(b) ((gaddr)(b) + 0x0Cu)
#define Shape_w0_w8_wA_wC_wE_get_wC(b) rd_u16(Shape_w0_w8_wA_wC_wE_at_wC(b))
#define Shape_w0_w8_wA_wC_wE_set_wC(b, ...) wr_u16(Shape_w0_w8_wA_wC_wE_at_wC(b), __VA_ARGS__)
#define Shape_w0_w8_wA_wC_wE_at_wE(b) ((gaddr)(b) + 0x0Eu)
#define Shape_w0_w8_wA_wC_wE_get_wE(b) rd_u16(Shape_w0_w8_wA_wC_wE_at_wE(b))
#define Shape_w0_w8_wA_wC_wE_set_wE(b, ...) wr_u16(Shape_w0_w8_wA_wC_wE_at_wE(b), __VA_ARGS__)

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
#define Shape_w4_wA_w10_w16_at_w4(b) ((gaddr)(b) + 0x04u)
#define Shape_w4_wA_w10_w16_get_w4(b) rd_u16(Shape_w4_wA_w10_w16_at_w4(b))
#define Shape_w4_wA_w10_w16_set_w4(b, ...) wr_u16(Shape_w4_wA_w10_w16_at_w4(b), __VA_ARGS__)
#define Shape_w4_wA_w10_w16_at_wA(b) ((gaddr)(b) + 0x0Au)
#define Shape_w4_wA_w10_w16_get_wA(b) rd_u16(Shape_w4_wA_w10_w16_at_wA(b))
#define Shape_w4_wA_w10_w16_set_wA(b, ...) wr_u16(Shape_w4_wA_w10_w16_at_wA(b), __VA_ARGS__)
#define Shape_w4_wA_w10_w16_at_w10(b) ((gaddr)(b) + 0x10u)
#define Shape_w4_wA_w10_w16_get_w10(b) rd_u16(Shape_w4_wA_w10_w16_at_w10(b))
#define Shape_w4_wA_w10_w16_set_w10(b, ...) wr_u16(Shape_w4_wA_w10_w16_at_w10(b), __VA_ARGS__)
#define Shape_w4_wA_w10_w16_at_w16(b) ((gaddr)(b) + 0x16u)
#define Shape_w4_wA_w10_w16_get_w16(b) rd_u16(Shape_w4_wA_w10_w16_at_w16(b))
#define Shape_w4_wA_w10_w16_set_w16(b, ...) wr_u16(Shape_w4_wA_w10_w16_at_w16(b), __VA_ARGS__)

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
#define Shape_w1C_w22_w28_at_w1C(b) ((gaddr)(b) + 0x1Cu)
#define Shape_w1C_w22_w28_get_w1C(b) rd_u16(Shape_w1C_w22_w28_at_w1C(b))
#define Shape_w1C_w22_w28_set_w1C(b, ...) wr_u16(Shape_w1C_w22_w28_at_w1C(b), __VA_ARGS__)
#define Shape_w1C_w22_w28_at_w22(b) ((gaddr)(b) + 0x22u)
#define Shape_w1C_w22_w28_get_w22(b) rd_u16(Shape_w1C_w22_w28_at_w22(b))
#define Shape_w1C_w22_w28_set_w22(b, ...) wr_u16(Shape_w1C_w22_w28_at_w22(b), __VA_ARGS__)
#define Shape_w1C_w22_w28_at_w28(b) ((gaddr)(b) + 0x28u)
#define Shape_w1C_w22_w28_get_w28(b) rd_u16(Shape_w1C_w22_w28_at_w28(b))
#define Shape_w1C_w22_w28_set_w28(b, ...) wr_u16(Shape_w1C_w22_w28_at_w28(b), __VA_ARGS__)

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
#define Shape_w4_wA_w10_at_w4(b) ((gaddr)(b) + 0x04u)
#define Shape_w4_wA_w10_get_w4(b) rd_u16(Shape_w4_wA_w10_at_w4(b))
#define Shape_w4_wA_w10_set_w4(b, ...) wr_u16(Shape_w4_wA_w10_at_w4(b), __VA_ARGS__)
#define Shape_w4_wA_w10_at_wA(b) ((gaddr)(b) + 0x0Au)
#define Shape_w4_wA_w10_get_wA(b) rd_u16(Shape_w4_wA_w10_at_wA(b))
#define Shape_w4_wA_w10_set_wA(b, ...) wr_u16(Shape_w4_wA_w10_at_wA(b), __VA_ARGS__)
#define Shape_w4_wA_w10_at_w10(b) ((gaddr)(b) + 0x10u)
#define Shape_w4_wA_w10_get_w10(b) rd_u16(Shape_w4_wA_w10_at_w10(b))
#define Shape_w4_wA_w10_set_w10(b, ...) wr_u16(Shape_w4_wA_w10_at_w10(b), __VA_ARGS__)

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
#define Shape_w0_l0_w2_and_4_more_d896b2_at_l0(b) ((gaddr)(b))
#define Shape_w0_l0_w2_and_4_more_d896b2_get_l0(b) rd_u32(Shape_w0_l0_w2_and_4_more_d896b2_at_l0(b))
#define Shape_w0_l0_w2_and_4_more_d896b2_set_l0(b, ...) wr_u32(Shape_w0_l0_w2_and_4_more_d896b2_at_l0(b), __VA_ARGS__)
#define Shape_w0_l0_w2_and_4_more_d896b2_at_w0(b) ((gaddr)(b))
#define Shape_w0_l0_w2_and_4_more_d896b2_get_w0(b) rd_u16(Shape_w0_l0_w2_and_4_more_d896b2_at_w0(b))
#define Shape_w0_l0_w2_and_4_more_d896b2_set_w0(b, ...) wr_u16(Shape_w0_l0_w2_and_4_more_d896b2_at_w0(b), __VA_ARGS__)
#define Shape_w0_l0_w2_and_4_more_d896b2_at_w2(b) ((gaddr)(b) + 0x02u)
#define Shape_w0_l0_w2_and_4_more_d896b2_get_w2(b) rd_u16(Shape_w0_l0_w2_and_4_more_d896b2_at_w2(b))
#define Shape_w0_l0_w2_and_4_more_d896b2_set_w2(b, ...) wr_u16(Shape_w0_l0_w2_and_4_more_d896b2_at_w2(b), __VA_ARGS__)
#define Shape_w0_l0_w2_and_4_more_d896b2_at_w4(b) ((gaddr)(b) + 0x04u)
#define Shape_w0_l0_w2_and_4_more_d896b2_get_w4(b) rd_u16(Shape_w0_l0_w2_and_4_more_d896b2_at_w4(b))
#define Shape_w0_l0_w2_and_4_more_d896b2_set_w4(b, ...) wr_u16(Shape_w0_l0_w2_and_4_more_d896b2_at_w4(b), __VA_ARGS__)
#define Shape_w0_l0_w2_and_4_more_d896b2_at_w6(b) ((gaddr)(b) + 0x06u)
#define Shape_w0_l0_w2_and_4_more_d896b2_get_w6(b) rd_u16(Shape_w0_l0_w2_and_4_more_d896b2_at_w6(b))
#define Shape_w0_l0_w2_and_4_more_d896b2_set_w6(b, ...) wr_u16(Shape_w0_l0_w2_and_4_more_d896b2_at_w6(b), __VA_ARGS__)
#define Shape_w0_l0_w2_and_4_more_d896b2_at_w8(b) ((gaddr)(b) + 0x08u)
#define Shape_w0_l0_w2_and_4_more_d896b2_get_w8(b) rd_u16(Shape_w0_l0_w2_and_4_more_d896b2_at_w8(b))
#define Shape_w0_l0_w2_and_4_more_d896b2_set_w8(b, ...) wr_u16(Shape_w0_l0_w2_and_4_more_d896b2_at_w8(b), __VA_ARGS__)
#define Shape_w0_l0_w2_and_4_more_d896b2_at_wA(b) ((gaddr)(b) + 0x0Au)
#define Shape_w0_l0_w2_and_4_more_d896b2_get_wA(b) rd_u16(Shape_w0_l0_w2_and_4_more_d896b2_at_wA(b))
#define Shape_w0_l0_w2_and_4_more_d896b2_set_wA(b, ...) wr_u16(Shape_w0_l0_w2_and_4_more_d896b2_at_wA(b), __VA_ARGS__)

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
#define Shape_wnC_wn8_wn6_and_5_more_b4c27c_at_wnC(b) ((gaddr)(b) - 0x0Cu)
#define Shape_wnC_wn8_wn6_and_5_more_b4c27c_get_wnC(b) rd_u16(Shape_wnC_wn8_wn6_and_5_more_b4c27c_at_wnC(b))
#define Shape_wnC_wn8_wn6_and_5_more_b4c27c_set_wnC(b, ...) wr_u16(Shape_wnC_wn8_wn6_and_5_more_b4c27c_at_wnC(b), __VA_ARGS__)
#define Shape_wnC_wn8_wn6_and_5_more_b4c27c_at_wn8(b) ((gaddr)(b) - 0x08u)
#define Shape_wnC_wn8_wn6_and_5_more_b4c27c_get_wn8(b) rd_u16(Shape_wnC_wn8_wn6_and_5_more_b4c27c_at_wn8(b))
#define Shape_wnC_wn8_wn6_and_5_more_b4c27c_set_wn8(b, ...) wr_u16(Shape_wnC_wn8_wn6_and_5_more_b4c27c_at_wn8(b), __VA_ARGS__)
#define Shape_wnC_wn8_wn6_and_5_more_b4c27c_at_wn6(b) ((gaddr)(b) - 0x06u)
#define Shape_wnC_wn8_wn6_and_5_more_b4c27c_get_wn6(b) rd_u16(Shape_wnC_wn8_wn6_and_5_more_b4c27c_at_wn6(b))
#define Shape_wnC_wn8_wn6_and_5_more_b4c27c_set_wn6(b, ...) wr_u16(Shape_wnC_wn8_wn6_and_5_more_b4c27c_at_wn6(b), __VA_ARGS__)
#define Shape_wnC_wn8_wn6_and_5_more_b4c27c_at_wn2(b) ((gaddr)(b) - 0x02u)
#define Shape_wnC_wn8_wn6_and_5_more_b4c27c_get_wn2(b) rd_u16(Shape_wnC_wn8_wn6_and_5_more_b4c27c_at_wn2(b))
#define Shape_wnC_wn8_wn6_and_5_more_b4c27c_set_wn2(b, ...) wr_u16(Shape_wnC_wn8_wn6_and_5_more_b4c27c_at_wn2(b), __VA_ARGS__)
#define Shape_wnC_wn8_wn6_and_5_more_b4c27c_at_w0(b) ((gaddr)(b))
#define Shape_wnC_wn8_wn6_and_5_more_b4c27c_get_w0(b) rd_u16(Shape_wnC_wn8_wn6_and_5_more_b4c27c_at_w0(b))
#define Shape_wnC_wn8_wn6_and_5_more_b4c27c_set_w0(b, ...) wr_u16(Shape_wnC_wn8_wn6_and_5_more_b4c27c_at_w0(b), __VA_ARGS__)
#define Shape_wnC_wn8_wn6_and_5_more_b4c27c_at_wA(b) ((gaddr)(b) + 0x0Au)
#define Shape_wnC_wn8_wn6_and_5_more_b4c27c_get_wA(b) rd_u16(Shape_wnC_wn8_wn6_and_5_more_b4c27c_at_wA(b))
#define Shape_wnC_wn8_wn6_and_5_more_b4c27c_set_wA(b, ...) wr_u16(Shape_wnC_wn8_wn6_and_5_more_b4c27c_at_wA(b), __VA_ARGS__)
#define Shape_wnC_wn8_wn6_and_5_more_b4c27c_at_w10(b) ((gaddr)(b) + 0x10u)
#define Shape_wnC_wn8_wn6_and_5_more_b4c27c_get_w10(b) rd_u16(Shape_wnC_wn8_wn6_and_5_more_b4c27c_at_w10(b))
#define Shape_wnC_wn8_wn6_and_5_more_b4c27c_set_w10(b, ...) wr_u16(Shape_wnC_wn8_wn6_and_5_more_b4c27c_at_w10(b), __VA_ARGS__)
#define Shape_wnC_wn8_wn6_and_5_more_b4c27c_at_w16(b) ((gaddr)(b) + 0x16u)
#define Shape_wnC_wn8_wn6_and_5_more_b4c27c_get_w16(b) rd_u16(Shape_wnC_wn8_wn6_and_5_more_b4c27c_at_w16(b))
#define Shape_wnC_wn8_wn6_and_5_more_b4c27c_set_w16(b, ...) wr_u16(Shape_wnC_wn8_wn6_and_5_more_b4c27c_at_w16(b), __VA_ARGS__)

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
#define Shape_w0_w2_w4_w6_w8_wA_at_w0(b) ((gaddr)(b))
#define Shape_w0_w2_w4_w6_w8_wA_get_w0(b) rd_u16(Shape_w0_w2_w4_w6_w8_wA_at_w0(b))
#define Shape_w0_w2_w4_w6_w8_wA_set_w0(b, ...) wr_u16(Shape_w0_w2_w4_w6_w8_wA_at_w0(b), __VA_ARGS__)
#define Shape_w0_w2_w4_w6_w8_wA_at_w2(b) ((gaddr)(b) + 0x02u)
#define Shape_w0_w2_w4_w6_w8_wA_get_w2(b) rd_u16(Shape_w0_w2_w4_w6_w8_wA_at_w2(b))
#define Shape_w0_w2_w4_w6_w8_wA_set_w2(b, ...) wr_u16(Shape_w0_w2_w4_w6_w8_wA_at_w2(b), __VA_ARGS__)
#define Shape_w0_w2_w4_w6_w8_wA_at_w4(b) ((gaddr)(b) + 0x04u)
#define Shape_w0_w2_w4_w6_w8_wA_get_w4(b) rd_u16(Shape_w0_w2_w4_w6_w8_wA_at_w4(b))
#define Shape_w0_w2_w4_w6_w8_wA_set_w4(b, ...) wr_u16(Shape_w0_w2_w4_w6_w8_wA_at_w4(b), __VA_ARGS__)
#define Shape_w0_w2_w4_w6_w8_wA_at_w6(b) ((gaddr)(b) + 0x06u)
#define Shape_w0_w2_w4_w6_w8_wA_get_w6(b) rd_u16(Shape_w0_w2_w4_w6_w8_wA_at_w6(b))
#define Shape_w0_w2_w4_w6_w8_wA_set_w6(b, ...) wr_u16(Shape_w0_w2_w4_w6_w8_wA_at_w6(b), __VA_ARGS__)
#define Shape_w0_w2_w4_w6_w8_wA_at_w8(b) ((gaddr)(b) + 0x08u)
#define Shape_w0_w2_w4_w6_w8_wA_get_w8(b) rd_u16(Shape_w0_w2_w4_w6_w8_wA_at_w8(b))
#define Shape_w0_w2_w4_w6_w8_wA_set_w8(b, ...) wr_u16(Shape_w0_w2_w4_w6_w8_wA_at_w8(b), __VA_ARGS__)
#define Shape_w0_w2_w4_w6_w8_wA_at_wA(b) ((gaddr)(b) + 0x0Au)
#define Shape_w0_w2_w4_w6_w8_wA_get_wA(b) rd_u16(Shape_w0_w2_w4_w6_w8_wA_at_wA(b))
#define Shape_w0_w2_w4_w6_w8_wA_set_wA(b, ...) wr_u16(Shape_w0_w2_w4_w6_w8_wA_at_wA(b), __VA_ARGS__)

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
#define Shape_w0_l0_b6_wA_wE_at_l0(b) ((gaddr)(b))
#define Shape_w0_l0_b6_wA_wE_get_l0(b) rd_u32(Shape_w0_l0_b6_wA_wE_at_l0(b))
#define Shape_w0_l0_b6_wA_wE_set_l0(b, ...) wr_u32(Shape_w0_l0_b6_wA_wE_at_l0(b), __VA_ARGS__)
#define Shape_w0_l0_b6_wA_wE_at_w0(b) ((gaddr)(b))
#define Shape_w0_l0_b6_wA_wE_get_w0(b) rd_u16(Shape_w0_l0_b6_wA_wE_at_w0(b))
#define Shape_w0_l0_b6_wA_wE_set_w0(b, ...) wr_u16(Shape_w0_l0_b6_wA_wE_at_w0(b), __VA_ARGS__)
#define Shape_w0_l0_b6_wA_wE_at_b6(b) ((gaddr)(b) + 0x06u)
#define Shape_w0_l0_b6_wA_wE_get_b6(b) rd_u8(Shape_w0_l0_b6_wA_wE_at_b6(b))
#define Shape_w0_l0_b6_wA_wE_set_b6(b, ...) wr_u8(Shape_w0_l0_b6_wA_wE_at_b6(b), __VA_ARGS__)
#define Shape_w0_l0_b6_wA_wE_at_wA(b) ((gaddr)(b) + 0x0Au)
#define Shape_w0_l0_b6_wA_wE_get_wA(b) rd_u16(Shape_w0_l0_b6_wA_wE_at_wA(b))
#define Shape_w0_l0_b6_wA_wE_set_wA(b, ...) wr_u16(Shape_w0_l0_b6_wA_wE_at_wA(b), __VA_ARGS__)
#define Shape_w0_l0_b6_wA_wE_at_wE(b) ((gaddr)(b) + 0x0Eu)
#define Shape_w0_l0_b6_wA_wE_get_wE(b) rd_u16(Shape_w0_l0_b6_wA_wE_at_wE(b))
#define Shape_w0_l0_b6_wA_wE_set_wE(b, ...) wr_u16(Shape_w0_l0_b6_wA_wE_at_wE(b), __VA_ARGS__)

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_l0_w4 {
    uint32_t l0; /* +00 */
    uint16_t w4; /* +04 */
} Shape_l0_w4;
GAME_RECORD_SIZE(Shape_l0_w4, 0x06);
GAME_FIELD_AT(Shape_l0_w4, l0, l0, 0x00);
GAME_FIELD_AT(Shape_l0_w4, w4, w4, 0x04);
#define Shape_l0_w4_at_l0(b) ((gaddr)(b))
#define Shape_l0_w4_get_l0(b) rd_u32(Shape_l0_w4_at_l0(b))
#define Shape_l0_w4_set_l0(b, ...) wr_u32(Shape_l0_w4_at_l0(b), __VA_ARGS__)
#define Shape_l0_w4_at_w4(b) ((gaddr)(b) + 0x04u)
#define Shape_l0_w4_get_w4(b) rd_u16(Shape_l0_w4_at_w4(b))
#define Shape_l0_w4_set_w4(b, ...) wr_u16(Shape_l0_w4_at_w4(b), __VA_ARGS__)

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
#define Shape_w0_w6_w1E_w24_at_w0(b) ((gaddr)(b))
#define Shape_w0_w6_w1E_w24_get_w0(b) rd_s16(Shape_w0_w6_w1E_w24_at_w0(b))
#define Shape_w0_w6_w1E_w24_set_w0(b, ...) wr_s16(Shape_w0_w6_w1E_w24_at_w0(b), __VA_ARGS__)
#define Shape_w0_w6_w1E_w24_at_w6(b) ((gaddr)(b) + 0x06u)
#define Shape_w0_w6_w1E_w24_get_w6(b) rd_s16(Shape_w0_w6_w1E_w24_at_w6(b))
#define Shape_w0_w6_w1E_w24_set_w6(b, ...) wr_s16(Shape_w0_w6_w1E_w24_at_w6(b), __VA_ARGS__)
#define Shape_w0_w6_w1E_w24_at_w1E(b) ((gaddr)(b) + 0x1Eu)
#define Shape_w0_w6_w1E_w24_get_w1E(b) rd_s16(Shape_w0_w6_w1E_w24_at_w1E(b))
#define Shape_w0_w6_w1E_w24_set_w1E(b, ...) wr_s16(Shape_w0_w6_w1E_w24_at_w1E(b), __VA_ARGS__)
#define Shape_w0_w6_w1E_w24_at_w24(b) ((gaddr)(b) + 0x24u)
#define Shape_w0_w6_w1E_w24_get_w24(b) rd_s16(Shape_w0_w6_w1E_w24_at_w24(b))
#define Shape_w0_w6_w1E_w24_set_w24(b, ...) wr_s16(Shape_w0_w6_w1E_w24_at_w24(b), __VA_ARGS__)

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
#define Shape_wnC_wn6_w0_w6_at_wnC(b) ((gaddr)(b) - 0x0Cu)
#define Shape_wnC_wn6_w0_w6_get_wnC(b) rd_s16(Shape_wnC_wn6_w0_w6_at_wnC(b))
#define Shape_wnC_wn6_w0_w6_set_wnC(b, ...) wr_s16(Shape_wnC_wn6_w0_w6_at_wnC(b), __VA_ARGS__)
#define Shape_wnC_wn6_w0_w6_at_wn6(b) ((gaddr)(b) - 0x06u)
#define Shape_wnC_wn6_w0_w6_get_wn6(b) rd_s16(Shape_wnC_wn6_w0_w6_at_wn6(b))
#define Shape_wnC_wn6_w0_w6_set_wn6(b, ...) wr_s16(Shape_wnC_wn6_w0_w6_at_wn6(b), __VA_ARGS__)
#define Shape_wnC_wn6_w0_w6_at_w0(b) ((gaddr)(b))
#define Shape_wnC_wn6_w0_w6_get_w0(b) rd_s16(Shape_wnC_wn6_w0_w6_at_w0(b))
#define Shape_wnC_wn6_w0_w6_set_w0(b, ...) wr_s16(Shape_wnC_wn6_w0_w6_at_w0(b), __VA_ARGS__)
#define Shape_wnC_wn6_w0_w6_at_w6(b) ((gaddr)(b) + 0x06u)
#define Shape_wnC_wn6_w0_w6_get_w6(b) rd_s16(Shape_wnC_wn6_w0_w6_at_w6(b))
#define Shape_wnC_wn6_w0_w6_set_w6(b, ...) wr_s16(Shape_wnC_wn6_w0_w6_at_w6(b), __VA_ARGS__)

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_wn7C {
    uint16_t wn7C; /* +00 */
} Shape_wn7C;
GAME_RECORD_SIZE(Shape_wn7C, 0x02);
/* The base address points 0x7C bytes into Shape_wn7C: locals lie below it. */
GAME_FIELD_AT(Shape_wn7C, wn7C, wn7C, 0x00);
#define Shape_wn7C_at_wn7C(b) ((gaddr)(b) - 0x7Cu)
#define Shape_wn7C_get_wn7C(b) rd_u16(Shape_wn7C_at_wn7C(b))
#define Shape_wn7C_set_wn7C(b, ...) wr_u16(Shape_wn7C_at_wn7C(b), __VA_ARGS__)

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
#define Shape_w0_w28_at_w0(b) ((gaddr)(b))
#define Shape_w0_w28_get_w0(b) rd_u16(Shape_w0_w28_at_w0(b))
#define Shape_w0_w28_set_w0(b, ...) wr_u16(Shape_w0_w28_at_w0(b), __VA_ARGS__)
#define Shape_w0_w28_at_w28(b) ((gaddr)(b) + 0x28u)
#define Shape_w0_w28_get_w28(b) rd_u16(Shape_w0_w28_at_w28(b))
#define Shape_w0_w28_set_w28(b, ...) wr_u16(Shape_w0_w28_at_w28(b), __VA_ARGS__)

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
#define Shape_wn4_w0_at_wn4(b) ((gaddr)(b) - 0x04u)
#define Shape_wn4_w0_get_wn4(b) rd_u16(Shape_wn4_w0_at_wn4(b))
#define Shape_wn4_w0_set_wn4(b, ...) wr_u16(Shape_wn4_w0_at_wn4(b), __VA_ARGS__)
#define Shape_wn4_w0_at_w0(b) ((gaddr)(b))
#define Shape_wn4_w0_get_w0(b) rd_s16(Shape_wn4_w0_at_w0(b))
#define Shape_wn4_w0_set_w0(b, ...) wr_s16(Shape_wn4_w0_at_w0(b), __VA_ARGS__)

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
#define Shape_w0_w6_at_w0(b) ((gaddr)(b))
#define Shape_w0_w6_get_w0(b) rd_s16(Shape_w0_w6_at_w0(b))
#define Shape_w0_w6_set_w0(b, ...) wr_s16(Shape_w0_w6_at_w0(b), __VA_ARGS__)
#define Shape_w0_w6_at_w6(b) ((gaddr)(b) + 0x06u)
#define Shape_w0_w6_get_w6(b) rd_s16(Shape_w0_w6_at_w6(b))
#define Shape_w0_w6_set_w6(b, ...) wr_s16(Shape_w0_w6_at_w6(b), __VA_ARGS__)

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
#define Shape_wnE_wn8_wn2_and_9_more_84d2a3_at_wnE(b) ((gaddr)(b) - 0x0Eu)
#define Shape_wnE_wn8_wn2_and_9_more_84d2a3_get_wnE(b) rd_u16(Shape_wnE_wn8_wn2_and_9_more_84d2a3_at_wnE(b))
#define Shape_wnE_wn8_wn2_and_9_more_84d2a3_set_wnE(b, ...) wr_u16(Shape_wnE_wn8_wn2_and_9_more_84d2a3_at_wnE(b), __VA_ARGS__)
#define Shape_wnE_wn8_wn2_and_9_more_84d2a3_at_wn8(b) ((gaddr)(b) - 0x08u)
#define Shape_wnE_wn8_wn2_and_9_more_84d2a3_get_wn8(b) rd_u16(Shape_wnE_wn8_wn2_and_9_more_84d2a3_at_wn8(b))
#define Shape_wnE_wn8_wn2_and_9_more_84d2a3_set_wn8(b, ...) wr_u16(Shape_wnE_wn8_wn2_and_9_more_84d2a3_at_wn8(b), __VA_ARGS__)
#define Shape_wnE_wn8_wn2_and_9_more_84d2a3_at_wn2(b) ((gaddr)(b) - 0x02u)
#define Shape_wnE_wn8_wn2_and_9_more_84d2a3_get_wn2(b) rd_u16(Shape_wnE_wn8_wn2_and_9_more_84d2a3_at_wn2(b))
#define Shape_wnE_wn8_wn2_and_9_more_84d2a3_set_wn2(b, ...) wr_u16(Shape_wnE_wn8_wn2_and_9_more_84d2a3_at_wn2(b), __VA_ARGS__)
#define Shape_wnE_wn8_wn2_and_9_more_84d2a3_at_w0(b) ((gaddr)(b))
#define Shape_wnE_wn8_wn2_and_9_more_84d2a3_get_w0(b) rd_u16(Shape_wnE_wn8_wn2_and_9_more_84d2a3_at_w0(b))
#define Shape_wnE_wn8_wn2_and_9_more_84d2a3_set_w0(b, ...) wr_u16(Shape_wnE_wn8_wn2_and_9_more_84d2a3_at_w0(b), __VA_ARGS__)
#define Shape_wnE_wn8_wn2_and_9_more_84d2a3_at_w2(b) ((gaddr)(b) + 0x02u)
#define Shape_wnE_wn8_wn2_and_9_more_84d2a3_get_w2(b) rd_u16(Shape_wnE_wn8_wn2_and_9_more_84d2a3_at_w2(b))
#define Shape_wnE_wn8_wn2_and_9_more_84d2a3_set_w2(b, ...) wr_u16(Shape_wnE_wn8_wn2_and_9_more_84d2a3_at_w2(b), __VA_ARGS__)
#define Shape_wnE_wn8_wn2_and_9_more_84d2a3_at_w4(b) ((gaddr)(b) + 0x04u)
#define Shape_wnE_wn8_wn2_and_9_more_84d2a3_get_w4(b) rd_u16(Shape_wnE_wn8_wn2_and_9_more_84d2a3_at_w4(b))
#define Shape_wnE_wn8_wn2_and_9_more_84d2a3_set_w4(b, ...) wr_u16(Shape_wnE_wn8_wn2_and_9_more_84d2a3_at_w4(b), __VA_ARGS__)
#define Shape_wnE_wn8_wn2_and_9_more_84d2a3_at_b6(b) ((gaddr)(b) + 0x06u)
#define Shape_wnE_wn8_wn2_and_9_more_84d2a3_get_b6(b) rd_u8(Shape_wnE_wn8_wn2_and_9_more_84d2a3_at_b6(b))
#define Shape_wnE_wn8_wn2_and_9_more_84d2a3_set_b6(b, ...) wr_u8(Shape_wnE_wn8_wn2_and_9_more_84d2a3_at_b6(b), __VA_ARGS__)
#define Shape_wnE_wn8_wn2_and_9_more_84d2a3_at_wC(b) ((gaddr)(b) + 0x0Cu)
#define Shape_wnE_wn8_wn2_and_9_more_84d2a3_get_wC(b) rd_u16(Shape_wnE_wn8_wn2_and_9_more_84d2a3_at_wC(b))
#define Shape_wnE_wn8_wn2_and_9_more_84d2a3_set_wC(b, ...) wr_u16(Shape_wnE_wn8_wn2_and_9_more_84d2a3_at_wC(b), __VA_ARGS__)
#define Shape_wnE_wn8_wn2_and_9_more_84d2a3_at_wE(b) ((gaddr)(b) + 0x0Eu)
#define Shape_wnE_wn8_wn2_and_9_more_84d2a3_get_wE(b) rd_u16(Shape_wnE_wn8_wn2_and_9_more_84d2a3_at_wE(b))
#define Shape_wnE_wn8_wn2_and_9_more_84d2a3_set_wE(b, ...) wr_u16(Shape_wnE_wn8_wn2_and_9_more_84d2a3_at_wE(b), __VA_ARGS__)
#define Shape_wnE_wn8_wn2_and_9_more_84d2a3_at_w10(b) ((gaddr)(b) + 0x10u)
#define Shape_wnE_wn8_wn2_and_9_more_84d2a3_get_w10(b) rd_u16(Shape_wnE_wn8_wn2_and_9_more_84d2a3_at_w10(b))
#define Shape_wnE_wn8_wn2_and_9_more_84d2a3_set_w10(b, ...) wr_u16(Shape_wnE_wn8_wn2_and_9_more_84d2a3_at_w10(b), __VA_ARGS__)
#define Shape_wnE_wn8_wn2_and_9_more_84d2a3_at_l12(b) ((gaddr)(b) + 0x12u)
#define Shape_wnE_wn8_wn2_and_9_more_84d2a3_get_l12(b) rd_u32(Shape_wnE_wn8_wn2_and_9_more_84d2a3_at_l12(b))
#define Shape_wnE_wn8_wn2_and_9_more_84d2a3_set_l12(b, ...) wr_u32(Shape_wnE_wn8_wn2_and_9_more_84d2a3_at_l12(b), __VA_ARGS__)
#define Shape_wnE_wn8_wn2_and_9_more_84d2a3_at_w16(b) ((gaddr)(b) + 0x16u)
#define Shape_wnE_wn8_wn2_and_9_more_84d2a3_get_w16(b) rd_u16(Shape_wnE_wn8_wn2_and_9_more_84d2a3_at_w16(b))
#define Shape_wnE_wn8_wn2_and_9_more_84d2a3_set_w16(b, ...) wr_u16(Shape_wnE_wn8_wn2_and_9_more_84d2a3_at_w16(b), __VA_ARGS__)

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
#define Shape_b0_b1_b2_b6_wA_wE_at_b0(b) ((gaddr)(b))
#define Shape_b0_b1_b2_b6_wA_wE_get_b0(b) rd_u8(Shape_b0_b1_b2_b6_wA_wE_at_b0(b))
#define Shape_b0_b1_b2_b6_wA_wE_set_b0(b, ...) wr_u8(Shape_b0_b1_b2_b6_wA_wE_at_b0(b), __VA_ARGS__)
#define Shape_b0_b1_b2_b6_wA_wE_at_b1(b) ((gaddr)(b) + 0x01u)
#define Shape_b0_b1_b2_b6_wA_wE_get_b1(b) rd_u8(Shape_b0_b1_b2_b6_wA_wE_at_b1(b))
#define Shape_b0_b1_b2_b6_wA_wE_set_b1(b, ...) wr_u8(Shape_b0_b1_b2_b6_wA_wE_at_b1(b), __VA_ARGS__)
#define Shape_b0_b1_b2_b6_wA_wE_at_b2(b) ((gaddr)(b) + 0x02u)
#define Shape_b0_b1_b2_b6_wA_wE_get_b2(b) rd_u8(Shape_b0_b1_b2_b6_wA_wE_at_b2(b))
#define Shape_b0_b1_b2_b6_wA_wE_set_b2(b, ...) wr_u8(Shape_b0_b1_b2_b6_wA_wE_at_b2(b), __VA_ARGS__)
#define Shape_b0_b1_b2_b6_wA_wE_at_b6(b) ((gaddr)(b) + 0x06u)
#define Shape_b0_b1_b2_b6_wA_wE_get_b6(b) rd_u8(Shape_b0_b1_b2_b6_wA_wE_at_b6(b))
#define Shape_b0_b1_b2_b6_wA_wE_set_b6(b, ...) wr_u8(Shape_b0_b1_b2_b6_wA_wE_at_b6(b), __VA_ARGS__)
#define Shape_b0_b1_b2_b6_wA_wE_at_wA(b) ((gaddr)(b) + 0x0Au)
#define Shape_b0_b1_b2_b6_wA_wE_get_wA(b) rd_u16(Shape_b0_b1_b2_b6_wA_wE_at_wA(b))
#define Shape_b0_b1_b2_b6_wA_wE_set_wA(b, ...) wr_u16(Shape_b0_b1_b2_b6_wA_wE_at_wA(b), __VA_ARGS__)
#define Shape_b0_b1_b2_b6_wA_wE_at_wE(b) ((gaddr)(b) + 0x0Eu)
#define Shape_b0_b1_b2_b6_wA_wE_get_wE(b) rd_u16(Shape_b0_b1_b2_b6_wA_wE_at_wE(b))
#define Shape_b0_b1_b2_b6_wA_wE_set_wE(b, ...) wr_u16(Shape_b0_b1_b2_b6_wA_wE_at_wE(b), __VA_ARGS__)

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
#define Shape_w0_b7_at_w0(b) ((gaddr)(b))
#define Shape_w0_b7_get_w0(b) rd_u16(Shape_w0_b7_at_w0(b))
#define Shape_w0_b7_set_w0(b, ...) wr_u16(Shape_w0_b7_at_w0(b), __VA_ARGS__)
#define Shape_w0_b7_at_b7(b) ((gaddr)(b) + 0x07u)
#define Shape_w0_b7_get_b7(b) rd_u8(Shape_w0_b7_at_b7(b))
#define Shape_w0_b7_set_b7(b, ...) wr_u8(Shape_w0_b7_at_b7(b), __VA_ARGS__)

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
#define Shape_w0_w6_w8_wA_at_w0(b) ((gaddr)(b))
#define Shape_w0_w6_w8_wA_get_w0(b) rd_u16(Shape_w0_w6_w8_wA_at_w0(b))
#define Shape_w0_w6_w8_wA_set_w0(b, ...) wr_u16(Shape_w0_w6_w8_wA_at_w0(b), __VA_ARGS__)
#define Shape_w0_w6_w8_wA_at_w6(b) ((gaddr)(b) + 0x06u)
#define Shape_w0_w6_w8_wA_get_w6(b) rd_u16(Shape_w0_w6_w8_wA_at_w6(b))
#define Shape_w0_w6_w8_wA_set_w6(b, ...) wr_u16(Shape_w0_w6_w8_wA_at_w6(b), __VA_ARGS__)
#define Shape_w0_w6_w8_wA_at_w8(b) ((gaddr)(b) + 0x08u)
#define Shape_w0_w6_w8_wA_get_w8(b) rd_u16(Shape_w0_w6_w8_wA_at_w8(b))
#define Shape_w0_w6_w8_wA_set_w8(b, ...) wr_u16(Shape_w0_w6_w8_wA_at_w8(b), __VA_ARGS__)
#define Shape_w0_w6_w8_wA_at_wA(b) ((gaddr)(b) + 0x0Au)
#define Shape_w0_w6_w8_wA_get_wA(b) rd_u16(Shape_w0_w6_w8_wA_at_wA(b))
#define Shape_w0_w6_w8_wA_set_wA(b, ...) wr_u16(Shape_w0_w6_w8_wA_at_wA(b), __VA_ARGS__)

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
#define Shape_ln10_wA_wE_w12_w16_at_ln10(b) ((gaddr)(b) - 0x10u)
#define Shape_ln10_wA_wE_w12_w16_get_ln10(b) rd_u32(Shape_ln10_wA_wE_w12_w16_at_ln10(b))
#define Shape_ln10_wA_wE_w12_w16_set_ln10(b, ...) wr_u32(Shape_ln10_wA_wE_w12_w16_at_ln10(b), __VA_ARGS__)
#define Shape_ln10_wA_wE_w12_w16_at_wA(b) ((gaddr)(b) + 0x0Au)
#define Shape_ln10_wA_wE_w12_w16_get_wA(b) rd_s16(Shape_ln10_wA_wE_w12_w16_at_wA(b))
#define Shape_ln10_wA_wE_w12_w16_set_wA(b, ...) wr_s16(Shape_ln10_wA_wE_w12_w16_at_wA(b), __VA_ARGS__)
#define Shape_ln10_wA_wE_w12_w16_at_wE(b) ((gaddr)(b) + 0x0Eu)
#define Shape_ln10_wA_wE_w12_w16_get_wE(b) rd_s16(Shape_ln10_wA_wE_w12_w16_at_wE(b))
#define Shape_ln10_wA_wE_w12_w16_set_wE(b, ...) wr_s16(Shape_ln10_wA_wE_w12_w16_at_wE(b), __VA_ARGS__)
#define Shape_ln10_wA_wE_w12_w16_at_w12(b) ((gaddr)(b) + 0x12u)
#define Shape_ln10_wA_wE_w12_w16_get_w12(b) rd_s16(Shape_ln10_wA_wE_w12_w16_at_w12(b))
#define Shape_ln10_wA_wE_w12_w16_set_w12(b, ...) wr_s16(Shape_ln10_wA_wE_w12_w16_at_w12(b), __VA_ARGS__)
#define Shape_ln10_wA_wE_w12_w16_at_w16(b) ((gaddr)(b) + 0x16u)
#define Shape_ln10_wA_wE_w12_w16_get_w16(b) rd_s16(Shape_ln10_wA_wE_w12_w16_at_w16(b))
#define Shape_ln10_wA_wE_w12_w16_set_w16(b, ...) wr_s16(Shape_ln10_wA_wE_w12_w16_at_w16(b), __VA_ARGS__)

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
#define Shape_w0_w6_wC_at_w0(b) ((gaddr)(b))
#define Shape_w0_w6_wC_get_w0(b) rd_s16(Shape_w0_w6_wC_at_w0(b))
#define Shape_w0_w6_wC_set_w0(b, ...) wr_s16(Shape_w0_w6_wC_at_w0(b), __VA_ARGS__)
#define Shape_w0_w6_wC_at_w6(b) ((gaddr)(b) + 0x06u)
#define Shape_w0_w6_wC_get_w6(b) rd_s16(Shape_w0_w6_wC_at_w6(b))
#define Shape_w0_w6_wC_set_w6(b, ...) wr_s16(Shape_w0_w6_wC_at_w6(b), __VA_ARGS__)
#define Shape_w0_w6_wC_at_wC(b) ((gaddr)(b) + 0x0Cu)
#define Shape_w0_w6_wC_get_wC(b) rd_s16(Shape_w0_w6_wC_at_wC(b))
#define Shape_w0_w6_wC_set_wC(b, ...) wr_s16(Shape_w0_w6_wC_at_wC(b), __VA_ARGS__)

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
#define Shape_w0_l0_l4_l8_lC_at_l0(b) ((gaddr)(b))
#define Shape_w0_l0_l4_l8_lC_get_l0(b) rd_u32(Shape_w0_l0_l4_l8_lC_at_l0(b))
#define Shape_w0_l0_l4_l8_lC_set_l0(b, ...) wr_u32(Shape_w0_l0_l4_l8_lC_at_l0(b), __VA_ARGS__)
#define Shape_w0_l0_l4_l8_lC_at_w0(b) ((gaddr)(b))
#define Shape_w0_l0_l4_l8_lC_get_w0(b) rd_s16(Shape_w0_l0_l4_l8_lC_at_w0(b))
#define Shape_w0_l0_l4_l8_lC_set_w0(b, ...) wr_s16(Shape_w0_l0_l4_l8_lC_at_w0(b), __VA_ARGS__)
#define Shape_w0_l0_l4_l8_lC_at_l4(b) ((gaddr)(b) + 0x04u)
#define Shape_w0_l0_l4_l8_lC_get_l4(b) rd_u32(Shape_w0_l0_l4_l8_lC_at_l4(b))
#define Shape_w0_l0_l4_l8_lC_set_l4(b, ...) wr_u32(Shape_w0_l0_l4_l8_lC_at_l4(b), __VA_ARGS__)
#define Shape_w0_l0_l4_l8_lC_at_l8(b) ((gaddr)(b) + 0x08u)
#define Shape_w0_l0_l4_l8_lC_get_l8(b) rd_u32(Shape_w0_l0_l4_l8_lC_at_l8(b))
#define Shape_w0_l0_l4_l8_lC_set_l8(b, ...) wr_u32(Shape_w0_l0_l4_l8_lC_at_l8(b), __VA_ARGS__)
#define Shape_w0_l0_l4_l8_lC_at_lC(b) ((gaddr)(b) + 0x0Cu)
#define Shape_w0_l0_l4_l8_lC_get_lC(b) rd_u32(Shape_w0_l0_l4_l8_lC_at_lC(b))
#define Shape_w0_l0_l4_l8_lC_set_lC(b, ...) wr_u32(Shape_w0_l0_l4_l8_lC_at_lC(b), __VA_ARGS__)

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
#define Shape_w0_l0_l2_l4_at_l0(b) ((gaddr)(b))
#define Shape_w0_l0_l2_l4_get_l0(b) rd_u32(Shape_w0_l0_l2_l4_at_l0(b))
#define Shape_w0_l0_l2_l4_set_l0(b, ...) wr_u32(Shape_w0_l0_l2_l4_at_l0(b), __VA_ARGS__)
#define Shape_w0_l0_l2_l4_at_w0(b) ((gaddr)(b))
#define Shape_w0_l0_l2_l4_get_w0(b) rd_u16(Shape_w0_l0_l2_l4_at_w0(b))
#define Shape_w0_l0_l2_l4_set_w0(b, ...) wr_u16(Shape_w0_l0_l2_l4_at_w0(b), __VA_ARGS__)
#define Shape_w0_l0_l2_l4_at_l2(b) ((gaddr)(b) + 0x02u)
#define Shape_w0_l0_l2_l4_get_l2(b) rd_s32(Shape_w0_l0_l2_l4_at_l2(b))
#define Shape_w0_l0_l2_l4_set_l2(b, ...) wr_s32(Shape_w0_l0_l2_l4_at_l2(b), __VA_ARGS__)
#define Shape_w0_l0_l2_l4_at_l4(b) ((gaddr)(b) + 0x04u)
#define Shape_w0_l0_l2_l4_get_l4(b) rd_u32(Shape_w0_l0_l2_l4_at_l4(b))
#define Shape_w0_l0_l2_l4_set_l4(b, ...) wr_u32(Shape_w0_l0_l2_l4_at_l4(b), __VA_ARGS__)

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
#define Shape_wn4_w0_w2_w4_w8_at_wn4(b) ((gaddr)(b) - 0x04u)
#define Shape_wn4_w0_w2_w4_w8_get_wn4(b) rd_u16(Shape_wn4_w0_w2_w4_w8_at_wn4(b))
#define Shape_wn4_w0_w2_w4_w8_set_wn4(b, ...) wr_u16(Shape_wn4_w0_w2_w4_w8_at_wn4(b), __VA_ARGS__)
#define Shape_wn4_w0_w2_w4_w8_at_w0(b) ((gaddr)(b))
#define Shape_wn4_w0_w2_w4_w8_get_w0(b) rd_s16(Shape_wn4_w0_w2_w4_w8_at_w0(b))
#define Shape_wn4_w0_w2_w4_w8_set_w0(b, ...) wr_s16(Shape_wn4_w0_w2_w4_w8_at_w0(b), __VA_ARGS__)
#define Shape_wn4_w0_w2_w4_w8_at_w2(b) ((gaddr)(b) + 0x02u)
#define Shape_wn4_w0_w2_w4_w8_get_w2(b) rd_u16(Shape_wn4_w0_w2_w4_w8_at_w2(b))
#define Shape_wn4_w0_w2_w4_w8_set_w2(b, ...) wr_u16(Shape_wn4_w0_w2_w4_w8_at_w2(b), __VA_ARGS__)
#define Shape_wn4_w0_w2_w4_w8_at_w4(b) ((gaddr)(b) + 0x04u)
#define Shape_wn4_w0_w2_w4_w8_get_w4(b) rd_u16(Shape_wn4_w0_w2_w4_w8_at_w4(b))
#define Shape_wn4_w0_w2_w4_w8_set_w4(b, ...) wr_u16(Shape_wn4_w0_w2_w4_w8_at_w4(b), __VA_ARGS__)
#define Shape_wn4_w0_w2_w4_w8_at_w8(b) ((gaddr)(b) + 0x08u)
#define Shape_wn4_w0_w2_w4_w8_get_w8(b) rd_u16(Shape_wn4_w0_w2_w4_w8_at_w8(b))
#define Shape_wn4_w0_w2_w4_w8_set_w8(b, ...) wr_u16(Shape_wn4_w0_w2_w4_w8_at_w8(b), __VA_ARGS__)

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
#define Shape_w0_w8_at_w0(b) ((gaddr)(b))
#define Shape_w0_w8_get_w0(b) rd_u16(Shape_w0_w8_at_w0(b))
#define Shape_w0_w8_set_w0(b, ...) wr_u16(Shape_w0_w8_at_w0(b), __VA_ARGS__)
#define Shape_w0_w8_at_w8(b) ((gaddr)(b) + 0x08u)
#define Shape_w0_w8_get_w8(b) rd_u16(Shape_w0_w8_at_w8(b))
#define Shape_w0_w8_set_w8(b, ...) wr_u16(Shape_w0_w8_at_w8(b), __VA_ARGS__)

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
#define Shape_w0_w2_w4_b6_at_w0(b) ((gaddr)(b))
#define Shape_w0_w2_w4_b6_get_w0(b) rd_s16(Shape_w0_w2_w4_b6_at_w0(b))
#define Shape_w0_w2_w4_b6_set_w0(b, ...) wr_s16(Shape_w0_w2_w4_b6_at_w0(b), __VA_ARGS__)
#define Shape_w0_w2_w4_b6_at_w2(b) ((gaddr)(b) + 0x02u)
#define Shape_w0_w2_w4_b6_get_w2(b) rd_s16(Shape_w0_w2_w4_b6_at_w2(b))
#define Shape_w0_w2_w4_b6_set_w2(b, ...) wr_s16(Shape_w0_w2_w4_b6_at_w2(b), __VA_ARGS__)
#define Shape_w0_w2_w4_b6_at_w4(b) ((gaddr)(b) + 0x04u)
#define Shape_w0_w2_w4_b6_get_w4(b) rd_s16(Shape_w0_w2_w4_b6_at_w4(b))
#define Shape_w0_w2_w4_b6_set_w4(b, ...) wr_s16(Shape_w0_w2_w4_b6_at_w4(b), __VA_ARGS__)
#define Shape_w0_w2_w4_b6_at_b6(b) ((gaddr)(b) + 0x06u)
#define Shape_w0_w2_w4_b6_get_b6(b) rd_u8(Shape_w0_w2_w4_b6_at_b6(b))
#define Shape_w0_w2_w4_b6_set_b6(b, ...) wr_u8(Shape_w0_w2_w4_b6_at_b6(b), __VA_ARGS__)

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_wA {
    uint8_t unknown_00[10];
    int16_t wA; /* +0A */
} Shape_wA;
GAME_RECORD_SIZE(Shape_wA, 0x0C);
GAME_FIELD_AT(Shape_wA, wA, wA, 0x0A);
#define Shape_wA_at_wA(b) ((gaddr)(b) + 0x0Au)
#define Shape_wA_get_wA(b) rd_s16(Shape_wA_at_wA(b))
#define Shape_wA_set_wA(b, ...) wr_s16(Shape_wA_at_wA(b), __VA_ARGS__)

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_l2 {
    uint8_t unknown_00[2];
    int32_t l2; /* +02 */
} Shape_l2;
GAME_RECORD_SIZE(Shape_l2, 0x06);
GAME_FIELD_AT(Shape_l2, l2, l2, 0x02);
#define Shape_l2_at_l2(b) ((gaddr)(b) + 0x02u)
#define Shape_l2_get_l2(b) rd_s32(Shape_l2_at_l2(b))
#define Shape_l2_set_l2(b, ...) wr_s32(Shape_l2_at_l2(b), __VA_ARGS__)

/* Placeholder: the offsets and widths the code reads through a pointer;
 * fields are named by width (b w l) and offset until the data is understood. */
typedef struct GAME_PACKED Shape_b1 {
    uint8_t unknown_00[1];
    uint8_t b1; /* +01 */
} Shape_b1;
GAME_RECORD_SIZE(Shape_b1, 0x02);
GAME_FIELD_AT(Shape_b1, b1, b1, 0x01);
#define Shape_b1_at_b1(b) ((gaddr)(b) + 0x01u)
#define Shape_b1_get_b1(b) rd_u8(Shape_b1_at_b1(b))
#define Shape_b1_set_b1(b, ...) wr_u8(Shape_b1_at_b1(b), __VA_ARGS__)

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
#define Shape_b0_w0_l0_w2_at_b0(b) ((gaddr)(b))
#define Shape_b0_w0_l0_w2_get_b0(b) rd_s8(Shape_b0_w0_l0_w2_at_b0(b))
#define Shape_b0_w0_l0_w2_set_b0(b, ...) wr_u8(Shape_b0_w0_l0_w2_at_b0(b), __VA_ARGS__)
#define Shape_b0_w0_l0_w2_at_l0(b) ((gaddr)(b))
#define Shape_b0_w0_l0_w2_get_l0(b) rd_u32(Shape_b0_w0_l0_w2_at_l0(b))
#define Shape_b0_w0_l0_w2_set_l0(b, ...) wr_u32(Shape_b0_w0_l0_w2_at_l0(b), __VA_ARGS__)
#define Shape_b0_w0_l0_w2_at_w0(b) ((gaddr)(b))
#define Shape_b0_w0_l0_w2_get_w0(b) rd_s16(Shape_b0_w0_l0_w2_at_w0(b))
#define Shape_b0_w0_l0_w2_set_w0(b, ...) wr_s16(Shape_b0_w0_l0_w2_at_w0(b), __VA_ARGS__)
#define Shape_b0_w0_l0_w2_at_w2(b) ((gaddr)(b) + 0x02u)
#define Shape_b0_w0_l0_w2_get_w2(b) rd_u16(Shape_b0_w0_l0_w2_at_w2(b))
#define Shape_b0_w0_l0_w2_set_w2(b, ...) wr_u16(Shape_b0_w0_l0_w2_at_w2(b), __VA_ARGS__)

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
#define Shape_w0_b1_l2_and_8_more_770eb5_at_w0(b) ((gaddr)(b))
#define Shape_w0_b1_l2_and_8_more_770eb5_get_w0(b) rd_u16(Shape_w0_b1_l2_and_8_more_770eb5_at_w0(b))
#define Shape_w0_b1_l2_and_8_more_770eb5_set_w0(b, ...) wr_u16(Shape_w0_b1_l2_and_8_more_770eb5_at_w0(b), __VA_ARGS__)
#define Shape_w0_b1_l2_and_8_more_770eb5_at_b1(b) ((gaddr)(b) + 0x01u)
#define Shape_w0_b1_l2_and_8_more_770eb5_get_b1(b) rd_u8(Shape_w0_b1_l2_and_8_more_770eb5_at_b1(b))
#define Shape_w0_b1_l2_and_8_more_770eb5_set_b1(b, ...) wr_u8(Shape_w0_b1_l2_and_8_more_770eb5_at_b1(b), __VA_ARGS__)
#define Shape_w0_b1_l2_and_8_more_770eb5_at_l2(b) ((gaddr)(b) + 0x02u)
#define Shape_w0_b1_l2_and_8_more_770eb5_get_l2(b) rd_u32(Shape_w0_b1_l2_and_8_more_770eb5_at_l2(b))
#define Shape_w0_b1_l2_and_8_more_770eb5_set_l2(b, ...) wr_u32(Shape_w0_b1_l2_and_8_more_770eb5_at_l2(b), __VA_ARGS__)
#define Shape_w0_b1_l2_and_8_more_770eb5_at_w6(b) ((gaddr)(b) + 0x06u)
#define Shape_w0_b1_l2_and_8_more_770eb5_get_w6(b) rd_s16(Shape_w0_b1_l2_and_8_more_770eb5_at_w6(b))
#define Shape_w0_b1_l2_and_8_more_770eb5_set_w6(b, ...) wr_s16(Shape_w0_b1_l2_and_8_more_770eb5_at_w6(b), __VA_ARGS__)
#define Shape_w0_b1_l2_and_8_more_770eb5_at_w8(b) ((gaddr)(b) + 0x08u)
#define Shape_w0_b1_l2_and_8_more_770eb5_get_w8(b) rd_s16(Shape_w0_b1_l2_and_8_more_770eb5_at_w8(b))
#define Shape_w0_b1_l2_and_8_more_770eb5_set_w8(b, ...) wr_s16(Shape_w0_b1_l2_and_8_more_770eb5_at_w8(b), __VA_ARGS__)
#define Shape_w0_b1_l2_and_8_more_770eb5_at_wA(b) ((gaddr)(b) + 0x0Au)
#define Shape_w0_b1_l2_and_8_more_770eb5_get_wA(b) rd_s16(Shape_w0_b1_l2_and_8_more_770eb5_at_wA(b))
#define Shape_w0_b1_l2_and_8_more_770eb5_set_wA(b, ...) wr_s16(Shape_w0_b1_l2_and_8_more_770eb5_at_wA(b), __VA_ARGS__)
#define Shape_w0_b1_l2_and_8_more_770eb5_at_lC(b) ((gaddr)(b) + 0x0Cu)
#define Shape_w0_b1_l2_and_8_more_770eb5_get_lC(b) rd_u32(Shape_w0_b1_l2_and_8_more_770eb5_at_lC(b))
#define Shape_w0_b1_l2_and_8_more_770eb5_set_lC(b, ...) wr_u32(Shape_w0_b1_l2_and_8_more_770eb5_at_lC(b), __VA_ARGS__)
#define Shape_w0_b1_l2_and_8_more_770eb5_at_w10(b) ((gaddr)(b) + 0x10u)
#define Shape_w0_b1_l2_and_8_more_770eb5_get_w10(b) rd_u16(Shape_w0_b1_l2_and_8_more_770eb5_at_w10(b))
#define Shape_w0_b1_l2_and_8_more_770eb5_set_w10(b, ...) wr_u16(Shape_w0_b1_l2_and_8_more_770eb5_at_w10(b), __VA_ARGS__)
#define Shape_w0_b1_l2_and_8_more_770eb5_at_b12(b) ((gaddr)(b) + 0x12u)
#define Shape_w0_b1_l2_and_8_more_770eb5_get_b12(b) rd_u8(Shape_w0_b1_l2_and_8_more_770eb5_at_b12(b))
#define Shape_w0_b1_l2_and_8_more_770eb5_set_b12(b, ...) wr_u8(Shape_w0_b1_l2_and_8_more_770eb5_at_b12(b), __VA_ARGS__)
#define Shape_w0_b1_l2_and_8_more_770eb5_at_b13(b) ((gaddr)(b) + 0x13u)
#define Shape_w0_b1_l2_and_8_more_770eb5_get_b13(b) rd_u8(Shape_w0_b1_l2_and_8_more_770eb5_at_b13(b))
#define Shape_w0_b1_l2_and_8_more_770eb5_set_b13(b, ...) wr_u8(Shape_w0_b1_l2_and_8_more_770eb5_at_b13(b), __VA_ARGS__)
#define Shape_w0_b1_l2_and_8_more_770eb5_at_l14(b) ((gaddr)(b) + 0x14u)
#define Shape_w0_b1_l2_and_8_more_770eb5_get_l14(b) rd_u32(Shape_w0_b1_l2_and_8_more_770eb5_at_l14(b))
#define Shape_w0_b1_l2_and_8_more_770eb5_set_l14(b, ...) wr_u32(Shape_w0_b1_l2_and_8_more_770eb5_at_l14(b), __VA_ARGS__)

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
#define Shape_b1_wC_wE_l10_at_b1(b) ((gaddr)(b) + 0x01u)
#define Shape_b1_wC_wE_l10_get_b1(b) rd_u8(Shape_b1_wC_wE_l10_at_b1(b))
#define Shape_b1_wC_wE_l10_set_b1(b, ...) wr_u8(Shape_b1_wC_wE_l10_at_b1(b), __VA_ARGS__)
#define Shape_b1_wC_wE_l10_at_wC(b) ((gaddr)(b) + 0x0Cu)
#define Shape_b1_wC_wE_l10_get_wC(b) rd_u16(Shape_b1_wC_wE_l10_at_wC(b))
#define Shape_b1_wC_wE_l10_set_wC(b, ...) wr_u16(Shape_b1_wC_wE_l10_at_wC(b), __VA_ARGS__)
#define Shape_b1_wC_wE_l10_at_wE(b) ((gaddr)(b) + 0x0Eu)
#define Shape_b1_wC_wE_l10_get_wE(b) rd_u16(Shape_b1_wC_wE_l10_at_wE(b))
#define Shape_b1_wC_wE_l10_set_wE(b, ...) wr_u16(Shape_b1_wC_wE_l10_at_wE(b), __VA_ARGS__)
#define Shape_b1_wC_wE_l10_at_l10(b) ((gaddr)(b) + 0x10u)
#define Shape_b1_wC_wE_l10_get_l10(b) rd_s32(Shape_b1_wC_wE_l10_at_l10(b))
#define Shape_b1_wC_wE_l10_set_l10(b, ...) wr_s32(Shape_b1_wC_wE_l10_at_l10(b), __VA_ARGS__)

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
#define Shape_w0_l14_b3C_at_w0(b) ((gaddr)(b))
#define Shape_w0_l14_b3C_get_w0(b) rd_u16(Shape_w0_l14_b3C_at_w0(b))
#define Shape_w0_l14_b3C_set_w0(b, ...) wr_u16(Shape_w0_l14_b3C_at_w0(b), __VA_ARGS__)
#define Shape_w0_l14_b3C_at_l14(b) ((gaddr)(b) + 0x14u)
#define Shape_w0_l14_b3C_get_l14(b) rd_s32(Shape_w0_l14_b3C_at_l14(b))
#define Shape_w0_l14_b3C_set_l14(b, ...) wr_s32(Shape_w0_l14_b3C_at_l14(b), __VA_ARGS__)
#define Shape_w0_l14_b3C_at_b3C(b) ((gaddr)(b) + 0x3Cu)
#define Shape_w0_l14_b3C_get_b3C(b) rd_u8(Shape_w0_l14_b3C_at_b3C(b))
#define Shape_w0_l14_b3C_set_b3C(b, ...) wr_u8(Shape_w0_l14_b3C_at_b3C(b), __VA_ARGS__)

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
#define Shape_w0_l3E_at_w0(b) ((gaddr)(b))
#define Shape_w0_l3E_get_w0(b) rd_u16(Shape_w0_l3E_at_w0(b))
#define Shape_w0_l3E_set_w0(b, ...) wr_u16(Shape_w0_l3E_at_w0(b), __VA_ARGS__)
#define Shape_w0_l3E_at_l3E(b) ((gaddr)(b) + 0x3Eu)
#define Shape_w0_l3E_get_l3E(b) rd_s32(Shape_w0_l3E_at_l3E(b))
#define Shape_w0_l3E_set_l3E(b, ...) wr_s32(Shape_w0_l3E_at_l3E(b), __VA_ARGS__)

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
#define Shape_lC_l10_l14_w26_w28_at_lC(b) ((gaddr)(b) + 0x0Cu)
#define Shape_lC_l10_l14_w26_w28_get_lC(b) rd_s32(Shape_lC_l10_l14_w26_w28_at_lC(b))
#define Shape_lC_l10_l14_w26_w28_set_lC(b, ...) wr_s32(Shape_lC_l10_l14_w26_w28_at_lC(b), __VA_ARGS__)
#define Shape_lC_l10_l14_w26_w28_at_l10(b) ((gaddr)(b) + 0x10u)
#define Shape_lC_l10_l14_w26_w28_get_l10(b) rd_s32(Shape_lC_l10_l14_w26_w28_at_l10(b))
#define Shape_lC_l10_l14_w26_w28_set_l10(b, ...) wr_s32(Shape_lC_l10_l14_w26_w28_at_l10(b), __VA_ARGS__)
#define Shape_lC_l10_l14_w26_w28_at_l14(b) ((gaddr)(b) + 0x14u)
#define Shape_lC_l10_l14_w26_w28_get_l14(b) rd_s32(Shape_lC_l10_l14_w26_w28_at_l14(b))
#define Shape_lC_l10_l14_w26_w28_set_l14(b, ...) wr_s32(Shape_lC_l10_l14_w26_w28_at_l14(b), __VA_ARGS__)
#define Shape_lC_l10_l14_w26_w28_at_w26(b) ((gaddr)(b) + 0x26u)
#define Shape_lC_l10_l14_w26_w28_get_w26(b) rd_u16(Shape_lC_l10_l14_w26_w28_at_w26(b))
#define Shape_lC_l10_l14_w26_w28_set_w26(b, ...) wr_u16(Shape_lC_l10_l14_w26_w28_at_w26(b), __VA_ARGS__)
#define Shape_lC_l10_l14_w26_w28_at_w28(b) ((gaddr)(b) + 0x28u)
#define Shape_lC_l10_l14_w26_w28_get_w28(b) rd_s16(Shape_lC_l10_l14_w26_w28_at_w28(b))
#define Shape_lC_l10_l14_w26_w28_set_w28(b, ...) wr_s16(Shape_lC_l10_l14_w26_w28_at_w28(b), __VA_ARGS__)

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
#define Shape_l14_b7D_w96_w1E8_at_l14(b) ((gaddr)(b) + 0x14u)
#define Shape_l14_b7D_w96_w1E8_get_l14(b) rd_s32(Shape_l14_b7D_w96_w1E8_at_l14(b))
#define Shape_l14_b7D_w96_w1E8_set_l14(b, ...) wr_s32(Shape_l14_b7D_w96_w1E8_at_l14(b), __VA_ARGS__)
#define Shape_l14_b7D_w96_w1E8_at_b7D(b) ((gaddr)(b) + 0x7Du)
#define Shape_l14_b7D_w96_w1E8_get_b7D(b) rd_u8(Shape_l14_b7D_w96_w1E8_at_b7D(b))
#define Shape_l14_b7D_w96_w1E8_set_b7D(b, ...) wr_u8(Shape_l14_b7D_w96_w1E8_at_b7D(b), __VA_ARGS__)
#define Shape_l14_b7D_w96_w1E8_at_w96(b) ((gaddr)(b) + 0x96u)
#define Shape_l14_b7D_w96_w1E8_get_w96(b) rd_s16(Shape_l14_b7D_w96_w1E8_at_w96(b))
#define Shape_l14_b7D_w96_w1E8_set_w96(b, ...) wr_s16(Shape_l14_b7D_w96_w1E8_at_w96(b), __VA_ARGS__)
#define Shape_l14_b7D_w96_w1E8_at_w1E8(b) ((gaddr)(b) + 0x1E8u)
#define Shape_l14_b7D_w96_w1E8_get_w1E8(b) rd_s16(Shape_l14_b7D_w96_w1E8_at_w1E8(b))
#define Shape_l14_b7D_w96_w1E8_set_w1E8(b, ...) wr_s16(Shape_l14_b7D_w96_w1E8_at_w1E8(b), __VA_ARGS__)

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
#define Shape_w0_b1_w2_and_14_more_687f20_at_w0(b) ((gaddr)(b))
#define Shape_w0_b1_w2_and_14_more_687f20_get_w0(b) rd_u16(Shape_w0_b1_w2_and_14_more_687f20_at_w0(b))
#define Shape_w0_b1_w2_and_14_more_687f20_set_w0(b, ...) wr_u16(Shape_w0_b1_w2_and_14_more_687f20_at_w0(b), __VA_ARGS__)
#define Shape_w0_b1_w2_and_14_more_687f20_at_b1(b) ((gaddr)(b) + 0x01u)
#define Shape_w0_b1_w2_and_14_more_687f20_get_b1(b) rd_u8(Shape_w0_b1_w2_and_14_more_687f20_at_b1(b))
#define Shape_w0_b1_w2_and_14_more_687f20_set_b1(b, ...) wr_u8(Shape_w0_b1_w2_and_14_more_687f20_at_b1(b), __VA_ARGS__)
#define Shape_w0_b1_w2_and_14_more_687f20_at_w2(b) ((gaddr)(b) + 0x02u)
#define Shape_w0_b1_w2_and_14_more_687f20_get_w2(b) rd_u16(Shape_w0_b1_w2_and_14_more_687f20_at_w2(b))
#define Shape_w0_b1_w2_and_14_more_687f20_set_w2(b, ...) wr_u16(Shape_w0_b1_w2_and_14_more_687f20_at_w2(b), __VA_ARGS__)
#define Shape_w0_b1_w2_and_14_more_687f20_at_b4(b) ((gaddr)(b) + 0x04u)
#define Shape_w0_b1_w2_and_14_more_687f20_get_b4(b) rd_u8(Shape_w0_b1_w2_and_14_more_687f20_at_b4(b))
#define Shape_w0_b1_w2_and_14_more_687f20_set_b4(b, ...) wr_u8(Shape_w0_b1_w2_and_14_more_687f20_at_b4(b), __VA_ARGS__)
#define Shape_w0_b1_w2_and_14_more_687f20_at_l14(b) ((gaddr)(b) + 0x14u)
#define Shape_w0_b1_w2_and_14_more_687f20_get_l14(b) rd_s32(Shape_w0_b1_w2_and_14_more_687f20_at_l14(b))
#define Shape_w0_b1_w2_and_14_more_687f20_set_l14(b, ...) wr_s32(Shape_w0_b1_w2_and_14_more_687f20_at_l14(b), __VA_ARGS__)
#define Shape_w0_b1_w2_and_14_more_687f20_at_l18(b) ((gaddr)(b) + 0x18u)
#define Shape_w0_b1_w2_and_14_more_687f20_get_l18(b) rd_s32(Shape_w0_b1_w2_and_14_more_687f20_at_l18(b))
#define Shape_w0_b1_w2_and_14_more_687f20_set_l18(b, ...) wr_s32(Shape_w0_b1_w2_and_14_more_687f20_at_l18(b), __VA_ARGS__)
#define Shape_w0_b1_w2_and_14_more_687f20_at_l1C(b) ((gaddr)(b) + 0x1Cu)
#define Shape_w0_b1_w2_and_14_more_687f20_get_l1C(b) rd_s32(Shape_w0_b1_w2_and_14_more_687f20_at_l1C(b))
#define Shape_w0_b1_w2_and_14_more_687f20_set_l1C(b, ...) wr_s32(Shape_w0_b1_w2_and_14_more_687f20_at_l1C(b), __VA_ARGS__)
#define Shape_w0_b1_w2_and_14_more_687f20_at_b20(b) ((gaddr)(b) + 0x20u)
#define Shape_w0_b1_w2_and_14_more_687f20_get_b20(b) rd_u8(Shape_w0_b1_w2_and_14_more_687f20_at_b20(b))
#define Shape_w0_b1_w2_and_14_more_687f20_set_b20(b, ...) wr_u8(Shape_w0_b1_w2_and_14_more_687f20_at_b20(b), __VA_ARGS__)
#define Shape_w0_b1_w2_and_14_more_687f20_at_b38(b) ((gaddr)(b) + 0x38u)
#define Shape_w0_b1_w2_and_14_more_687f20_get_b38(b) rd_u8(Shape_w0_b1_w2_and_14_more_687f20_at_b38(b))
#define Shape_w0_b1_w2_and_14_more_687f20_set_b38(b, ...) wr_u8(Shape_w0_b1_w2_and_14_more_687f20_at_b38(b), __VA_ARGS__)
#define Shape_w0_b1_w2_and_14_more_687f20_at_b3C(b) ((gaddr)(b) + 0x3Cu)
#define Shape_w0_b1_w2_and_14_more_687f20_get_b3C(b) rd_u8(Shape_w0_b1_w2_and_14_more_687f20_at_b3C(b))
#define Shape_w0_b1_w2_and_14_more_687f20_set_b3C(b, ...) wr_u8(Shape_w0_b1_w2_and_14_more_687f20_at_b3C(b), __VA_ARGS__)
#define Shape_w0_b1_w2_and_14_more_687f20_at_w4C(b) ((gaddr)(b) + 0x4Cu)
#define Shape_w0_b1_w2_and_14_more_687f20_get_w4C(b) rd_s16(Shape_w0_b1_w2_and_14_more_687f20_at_w4C(b))
#define Shape_w0_b1_w2_and_14_more_687f20_set_w4C(b, ...) wr_s16(Shape_w0_b1_w2_and_14_more_687f20_at_w4C(b), __VA_ARGS__)
#define Shape_w0_b1_w2_and_14_more_687f20_at_b62(b) ((gaddr)(b) + 0x62u)
#define Shape_w0_b1_w2_and_14_more_687f20_get_b62(b) rd_u8(Shape_w0_b1_w2_and_14_more_687f20_at_b62(b))
#define Shape_w0_b1_w2_and_14_more_687f20_set_b62(b, ...) wr_u8(Shape_w0_b1_w2_and_14_more_687f20_at_b62(b), __VA_ARGS__)
#define Shape_w0_b1_w2_and_14_more_687f20_at_w66(b) ((gaddr)(b) + 0x66u)
#define Shape_w0_b1_w2_and_14_more_687f20_get_w66(b) rd_s16(Shape_w0_b1_w2_and_14_more_687f20_at_w66(b))
#define Shape_w0_b1_w2_and_14_more_687f20_set_w66(b, ...) wr_s16(Shape_w0_b1_w2_and_14_more_687f20_at_w66(b), __VA_ARGS__)
#define Shape_w0_b1_w2_and_14_more_687f20_at_w68(b) ((gaddr)(b) + 0x68u)
#define Shape_w0_b1_w2_and_14_more_687f20_get_w68(b) rd_s16(Shape_w0_b1_w2_and_14_more_687f20_at_w68(b))
#define Shape_w0_b1_w2_and_14_more_687f20_set_w68(b, ...) wr_s16(Shape_w0_b1_w2_and_14_more_687f20_at_w68(b), __VA_ARGS__)
#define Shape_w0_b1_w2_and_14_more_687f20_at_w6A(b) ((gaddr)(b) + 0x6Au)
#define Shape_w0_b1_w2_and_14_more_687f20_get_w6A(b) rd_s16(Shape_w0_b1_w2_and_14_more_687f20_at_w6A(b))
#define Shape_w0_b1_w2_and_14_more_687f20_set_w6A(b, ...) wr_s16(Shape_w0_b1_w2_and_14_more_687f20_at_w6A(b), __VA_ARGS__)
#define Shape_w0_b1_w2_and_14_more_687f20_at_w6C(b) ((gaddr)(b) + 0x6Cu)
#define Shape_w0_b1_w2_and_14_more_687f20_get_w6C(b) rd_s16(Shape_w0_b1_w2_and_14_more_687f20_at_w6C(b))
#define Shape_w0_b1_w2_and_14_more_687f20_set_w6C(b, ...) wr_s16(Shape_w0_b1_w2_and_14_more_687f20_at_w6C(b), __VA_ARGS__)
#define Shape_w0_b1_w2_and_14_more_687f20_at_w6E(b) ((gaddr)(b) + 0x6Eu)
#define Shape_w0_b1_w2_and_14_more_687f20_get_w6E(b) rd_s16(Shape_w0_b1_w2_and_14_more_687f20_at_w6E(b))
#define Shape_w0_b1_w2_and_14_more_687f20_set_w6E(b, ...) wr_s16(Shape_w0_b1_w2_and_14_more_687f20_at_w6E(b), __VA_ARGS__)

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
#define Shape_b1_b5E_at_b1(b) ((gaddr)(b) + 0x01u)
#define Shape_b1_b5E_get_b1(b) rd_u8(Shape_b1_b5E_at_b1(b))
#define Shape_b1_b5E_set_b1(b, ...) wr_u8(Shape_b1_b5E_at_b1(b), __VA_ARGS__)
#define Shape_b1_b5E_at_b5E(b) ((gaddr)(b) + 0x5Eu)
#define Shape_b1_b5E_get_b5E(b) rd_u8(Shape_b1_b5E_at_b5E(b))
#define Shape_b1_b5E_set_b5E(b, ...) wr_u8(Shape_b1_b5E_at_b5E(b), __VA_ARGS__)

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
#define Shape_w2_l14_l18_and_4_more_166fd0_at_w2(b) ((gaddr)(b) + 0x02u)
#define Shape_w2_l14_l18_and_4_more_166fd0_get_w2(b) rd_u16(Shape_w2_l14_l18_and_4_more_166fd0_at_w2(b))
#define Shape_w2_l14_l18_and_4_more_166fd0_set_w2(b, ...) wr_u16(Shape_w2_l14_l18_and_4_more_166fd0_at_w2(b), __VA_ARGS__)
#define Shape_w2_l14_l18_and_4_more_166fd0_at_l14(b) ((gaddr)(b) + 0x14u)
#define Shape_w2_l14_l18_and_4_more_166fd0_get_l14(b) rd_s32(Shape_w2_l14_l18_and_4_more_166fd0_at_l14(b))
#define Shape_w2_l14_l18_and_4_more_166fd0_set_l14(b, ...) wr_s32(Shape_w2_l14_l18_and_4_more_166fd0_at_l14(b), __VA_ARGS__)
#define Shape_w2_l14_l18_and_4_more_166fd0_at_l18(b) ((gaddr)(b) + 0x18u)
#define Shape_w2_l14_l18_and_4_more_166fd0_get_l18(b) rd_s32(Shape_w2_l14_l18_and_4_more_166fd0_at_l18(b))
#define Shape_w2_l14_l18_and_4_more_166fd0_set_l18(b, ...) wr_s32(Shape_w2_l14_l18_and_4_more_166fd0_at_l18(b), __VA_ARGS__)
#define Shape_w2_l14_l18_and_4_more_166fd0_at_l1C(b) ((gaddr)(b) + 0x1Cu)
#define Shape_w2_l14_l18_and_4_more_166fd0_get_l1C(b) rd_s32(Shape_w2_l14_l18_and_4_more_166fd0_at_l1C(b))
#define Shape_w2_l14_l18_and_4_more_166fd0_set_l1C(b, ...) wr_s32(Shape_w2_l14_l18_and_4_more_166fd0_at_l1C(b), __VA_ARGS__)
#define Shape_w2_l14_l18_and_4_more_166fd0_at_b3C(b) ((gaddr)(b) + 0x3Cu)
#define Shape_w2_l14_l18_and_4_more_166fd0_get_b3C(b) rd_u8(Shape_w2_l14_l18_and_4_more_166fd0_at_b3C(b))
#define Shape_w2_l14_l18_and_4_more_166fd0_set_b3C(b, ...) wr_u8(Shape_w2_l14_l18_and_4_more_166fd0_at_b3C(b), __VA_ARGS__)
#define Shape_w2_l14_l18_and_4_more_166fd0_at_l3E(b) ((gaddr)(b) + 0x3Eu)
#define Shape_w2_l14_l18_and_4_more_166fd0_get_l3E(b) rd_s32(Shape_w2_l14_l18_and_4_more_166fd0_at_l3E(b))
#define Shape_w2_l14_l18_and_4_more_166fd0_set_l3E(b, ...) wr_s32(Shape_w2_l14_l18_and_4_more_166fd0_at_l3E(b), __VA_ARGS__)
#define Shape_w2_l14_l18_and_4_more_166fd0_at_w6E(b) ((gaddr)(b) + 0x6Eu)
#define Shape_w2_l14_l18_and_4_more_166fd0_get_w6E(b) rd_s16(Shape_w2_l14_l18_and_4_more_166fd0_at_w6E(b))
#define Shape_w2_l14_l18_and_4_more_166fd0_set_w6E(b, ...) wr_s16(Shape_w2_l14_l18_and_4_more_166fd0_at_w6E(b), __VA_ARGS__)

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
#define Shape_b12_w38_w3C_w44_at_b12(b) ((gaddr)(b) + 0x12u)
#define Shape_b12_w38_w3C_w44_get_b12(b) rd_u8(Shape_b12_w38_w3C_w44_at_b12(b))
#define Shape_b12_w38_w3C_w44_set_b12(b, ...) wr_u8(Shape_b12_w38_w3C_w44_at_b12(b), __VA_ARGS__)
#define Shape_b12_w38_w3C_w44_at_w38(b) ((gaddr)(b) + 0x38u)
#define Shape_b12_w38_w3C_w44_get_w38(b) rd_u16(Shape_b12_w38_w3C_w44_at_w38(b))
#define Shape_b12_w38_w3C_w44_set_w38(b, ...) wr_u16(Shape_b12_w38_w3C_w44_at_w38(b), __VA_ARGS__)
#define Shape_b12_w38_w3C_w44_at_w3C(b) ((gaddr)(b) + 0x3Cu)
#define Shape_b12_w38_w3C_w44_get_w3C(b) rd_u16(Shape_b12_w38_w3C_w44_at_w3C(b))
#define Shape_b12_w38_w3C_w44_set_w3C(b, ...) wr_u16(Shape_b12_w38_w3C_w44_at_w3C(b), __VA_ARGS__)
#define Shape_b12_w38_w3C_w44_at_w44(b) ((gaddr)(b) + 0x44u)
#define Shape_b12_w38_w3C_w44_get_w44(b) rd_u16(Shape_b12_w38_w3C_w44_at_w44(b))
#define Shape_b12_w38_w3C_w44_set_w44(b, ...) wr_u16(Shape_b12_w38_w3C_w44_at_w44(b), __VA_ARGS__)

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
#define Shape_w0_l14_b38_w4C_b62_at_w0(b) ((gaddr)(b))
#define Shape_w0_l14_b38_w4C_b62_get_w0(b) rd_u16(Shape_w0_l14_b38_w4C_b62_at_w0(b))
#define Shape_w0_l14_b38_w4C_b62_set_w0(b, ...) wr_u16(Shape_w0_l14_b38_w4C_b62_at_w0(b), __VA_ARGS__)
#define Shape_w0_l14_b38_w4C_b62_at_l14(b) ((gaddr)(b) + 0x14u)
#define Shape_w0_l14_b38_w4C_b62_get_l14(b) rd_s32(Shape_w0_l14_b38_w4C_b62_at_l14(b))
#define Shape_w0_l14_b38_w4C_b62_set_l14(b, ...) wr_s32(Shape_w0_l14_b38_w4C_b62_at_l14(b), __VA_ARGS__)
#define Shape_w0_l14_b38_w4C_b62_at_b38(b) ((gaddr)(b) + 0x38u)
#define Shape_w0_l14_b38_w4C_b62_get_b38(b) rd_u8(Shape_w0_l14_b38_w4C_b62_at_b38(b))
#define Shape_w0_l14_b38_w4C_b62_set_b38(b, ...) wr_u8(Shape_w0_l14_b38_w4C_b62_at_b38(b), __VA_ARGS__)
#define Shape_w0_l14_b38_w4C_b62_at_w4C(b) ((gaddr)(b) + 0x4Cu)
#define Shape_w0_l14_b38_w4C_b62_get_w4C(b) rd_s16(Shape_w0_l14_b38_w4C_b62_at_w4C(b))
#define Shape_w0_l14_b38_w4C_b62_set_w4C(b, ...) wr_s16(Shape_w0_l14_b38_w4C_b62_at_w4C(b), __VA_ARGS__)
#define Shape_w0_l14_b38_w4C_b62_at_b62(b) ((gaddr)(b) + 0x62u)
#define Shape_w0_l14_b38_w4C_b62_get_b62(b) rd_u8(Shape_w0_l14_b38_w4C_b62_at_b62(b))
#define Shape_w0_l14_b38_w4C_b62_set_b62(b, ...) wr_u8(Shape_w0_l14_b38_w4C_b62_at_b62(b), __VA_ARGS__)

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
#define Shape_w0_b3_b20_w6E_at_w0(b) ((gaddr)(b))
#define Shape_w0_b3_b20_w6E_get_w0(b) rd_u16(Shape_w0_b3_b20_w6E_at_w0(b))
#define Shape_w0_b3_b20_w6E_set_w0(b, ...) wr_u16(Shape_w0_b3_b20_w6E_at_w0(b), __VA_ARGS__)
#define Shape_w0_b3_b20_w6E_at_b3(b) ((gaddr)(b) + 0x03u)
#define Shape_w0_b3_b20_w6E_get_b3(b) rd_u8(Shape_w0_b3_b20_w6E_at_b3(b))
#define Shape_w0_b3_b20_w6E_set_b3(b, ...) wr_u8(Shape_w0_b3_b20_w6E_at_b3(b), __VA_ARGS__)
#define Shape_w0_b3_b20_w6E_at_b20(b) ((gaddr)(b) + 0x20u)
#define Shape_w0_b3_b20_w6E_get_b20(b) rd_u8(Shape_w0_b3_b20_w6E_at_b20(b))
#define Shape_w0_b3_b20_w6E_set_b20(b, ...) wr_u8(Shape_w0_b3_b20_w6E_at_b20(b), __VA_ARGS__)
#define Shape_w0_b3_b20_w6E_at_w6E(b) ((gaddr)(b) + 0x6Eu)
#define Shape_w0_b3_b20_w6E_get_w6E(b) rd_u16(Shape_w0_b3_b20_w6E_at_w6E(b))
#define Shape_w0_b3_b20_w6E_set_w6E(b, ...) wr_u16(Shape_w0_b3_b20_w6E_at_w6E(b), __VA_ARGS__)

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
#define Shape_b0_w0_w4_w38_at_b0(b) ((gaddr)(b))
#define Shape_b0_w0_w4_w38_get_b0(b) rd_u8(Shape_b0_w0_w4_w38_at_b0(b))
#define Shape_b0_w0_w4_w38_set_b0(b, ...) wr_u8(Shape_b0_w0_w4_w38_at_b0(b), __VA_ARGS__)
#define Shape_b0_w0_w4_w38_at_w0(b) ((gaddr)(b))
#define Shape_b0_w0_w4_w38_get_w0(b) rd_u16(Shape_b0_w0_w4_w38_at_w0(b))
#define Shape_b0_w0_w4_w38_set_w0(b, ...) wr_u16(Shape_b0_w0_w4_w38_at_w0(b), __VA_ARGS__)
#define Shape_b0_w0_w4_w38_at_w4(b) ((gaddr)(b) + 0x04u)
#define Shape_b0_w0_w4_w38_get_w4(b) rd_u16(Shape_b0_w0_w4_w38_at_w4(b))
#define Shape_b0_w0_w4_w38_set_w4(b, ...) wr_u16(Shape_b0_w0_w4_w38_at_w4(b), __VA_ARGS__)
#define Shape_b0_w0_w4_w38_at_w38(b) ((gaddr)(b) + 0x38u)
#define Shape_b0_w0_w4_w38_get_w38(b) rd_u16(Shape_b0_w0_w4_w38_at_w38(b))
#define Shape_b0_w0_w4_w38_set_w38(b, ...) wr_u16(Shape_b0_w0_w4_w38_at_w38(b), __VA_ARGS__)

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
#define Shape_b6_b12_w38_at_b6(b) ((gaddr)(b) + 0x06u)
#define Shape_b6_b12_w38_get_b6(b) rd_u8(Shape_b6_b12_w38_at_b6(b))
#define Shape_b6_b12_w38_set_b6(b, ...) wr_u8(Shape_b6_b12_w38_at_b6(b), __VA_ARGS__)
#define Shape_b6_b12_w38_at_b12(b) ((gaddr)(b) + 0x12u)
#define Shape_b6_b12_w38_get_b12(b) rd_u8(Shape_b6_b12_w38_at_b12(b))
#define Shape_b6_b12_w38_set_b12(b, ...) wr_u8(Shape_b6_b12_w38_at_b12(b), __VA_ARGS__)
#define Shape_b6_b12_w38_at_w38(b) ((gaddr)(b) + 0x38u)
#define Shape_b6_b12_w38_get_w38(b) rd_u16(Shape_b6_b12_w38_at_w38(b))
#define Shape_b6_b12_w38_set_w38(b, ...) wr_u16(Shape_b6_b12_w38_at_w38(b), __VA_ARGS__)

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
#define Shape_wn2_w0_at_wn2(b) ((gaddr)(b) - 0x02u)
#define Shape_wn2_w0_get_wn2(b) rd_u16(Shape_wn2_w0_at_wn2(b))
#define Shape_wn2_w0_set_wn2(b, ...) wr_u16(Shape_wn2_w0_at_wn2(b), __VA_ARGS__)
#define Shape_wn2_w0_at_w0(b) ((gaddr)(b))
#define Shape_wn2_w0_get_w0(b) rd_u16(Shape_wn2_w0_at_w0(b))
#define Shape_wn2_w0_set_w0(b, ...) wr_u16(Shape_wn2_w0_at_w0(b), __VA_ARGS__)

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
#define Shape_b0_l0_l4_and_5_more_9fd2a3_at_b0(b) ((gaddr)(b))
#define Shape_b0_l0_l4_and_5_more_9fd2a3_get_b0(b) rd_u8(Shape_b0_l0_l4_and_5_more_9fd2a3_at_b0(b))
#define Shape_b0_l0_l4_and_5_more_9fd2a3_set_b0(b, ...) wr_u8(Shape_b0_l0_l4_and_5_more_9fd2a3_at_b0(b), __VA_ARGS__)
#define Shape_b0_l0_l4_and_5_more_9fd2a3_at_l0(b) ((gaddr)(b))
#define Shape_b0_l0_l4_and_5_more_9fd2a3_get_l0(b) rd_u32(Shape_b0_l0_l4_and_5_more_9fd2a3_at_l0(b))
#define Shape_b0_l0_l4_and_5_more_9fd2a3_set_l0(b, ...) wr_u32(Shape_b0_l0_l4_and_5_more_9fd2a3_at_l0(b), __VA_ARGS__)
#define Shape_b0_l0_l4_and_5_more_9fd2a3_at_l4(b) ((gaddr)(b) + 0x04u)
#define Shape_b0_l0_l4_and_5_more_9fd2a3_get_l4(b) rd_u32(Shape_b0_l0_l4_and_5_more_9fd2a3_at_l4(b))
#define Shape_b0_l0_l4_and_5_more_9fd2a3_set_l4(b, ...) wr_u32(Shape_b0_l0_l4_and_5_more_9fd2a3_at_l4(b), __VA_ARGS__)
#define Shape_b0_l0_l4_and_5_more_9fd2a3_at_l8(b) ((gaddr)(b) + 0x08u)
#define Shape_b0_l0_l4_and_5_more_9fd2a3_get_l8(b) rd_u32(Shape_b0_l0_l4_and_5_more_9fd2a3_at_l8(b))
#define Shape_b0_l0_l4_and_5_more_9fd2a3_set_l8(b, ...) wr_u32(Shape_b0_l0_l4_and_5_more_9fd2a3_at_l8(b), __VA_ARGS__)
#define Shape_b0_l0_l4_and_5_more_9fd2a3_at_w26(b) ((gaddr)(b) + 0x26u)
#define Shape_b0_l0_l4_and_5_more_9fd2a3_get_w26(b) rd_u16(Shape_b0_l0_l4_and_5_more_9fd2a3_at_w26(b))
#define Shape_b0_l0_l4_and_5_more_9fd2a3_set_w26(b, ...) wr_u16(Shape_b0_l0_l4_and_5_more_9fd2a3_at_w26(b), __VA_ARGS__)
#define Shape_b0_l0_l4_and_5_more_9fd2a3_at_w28(b) ((gaddr)(b) + 0x28u)
#define Shape_b0_l0_l4_and_5_more_9fd2a3_get_w28(b) rd_u16(Shape_b0_l0_l4_and_5_more_9fd2a3_at_w28(b))
#define Shape_b0_l0_l4_and_5_more_9fd2a3_set_w28(b, ...) wr_u16(Shape_b0_l0_l4_and_5_more_9fd2a3_at_w28(b), __VA_ARGS__)
#define Shape_b0_l0_l4_and_5_more_9fd2a3_at_w30(b) ((gaddr)(b) + 0x30u)
#define Shape_b0_l0_l4_and_5_more_9fd2a3_get_w30(b) rd_u16(Shape_b0_l0_l4_and_5_more_9fd2a3_at_w30(b))
#define Shape_b0_l0_l4_and_5_more_9fd2a3_set_w30(b, ...) wr_u16(Shape_b0_l0_l4_and_5_more_9fd2a3_at_w30(b), __VA_ARGS__)
#define Shape_b0_l0_l4_and_5_more_9fd2a3_at_w32(b) ((gaddr)(b) + 0x32u)
#define Shape_b0_l0_l4_and_5_more_9fd2a3_get_w32(b) rd_u16(Shape_b0_l0_l4_and_5_more_9fd2a3_at_w32(b))
#define Shape_b0_l0_l4_and_5_more_9fd2a3_set_w32(b, ...) wr_u16(Shape_b0_l0_l4_and_5_more_9fd2a3_at_w32(b), __VA_ARGS__)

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
#define Shape_w0_w6_w8_and_4_more_72db24_at_w0(b) ((gaddr)(b))
#define Shape_w0_w6_w8_and_4_more_72db24_get_w0(b) rd_u16(Shape_w0_w6_w8_and_4_more_72db24_at_w0(b))
#define Shape_w0_w6_w8_and_4_more_72db24_set_w0(b, ...) wr_u16(Shape_w0_w6_w8_and_4_more_72db24_at_w0(b), __VA_ARGS__)
#define Shape_w0_w6_w8_and_4_more_72db24_at_w6(b) ((gaddr)(b) + 0x06u)
#define Shape_w0_w6_w8_and_4_more_72db24_get_w6(b) rd_u16(Shape_w0_w6_w8_and_4_more_72db24_at_w6(b))
#define Shape_w0_w6_w8_and_4_more_72db24_set_w6(b, ...) wr_u16(Shape_w0_w6_w8_and_4_more_72db24_at_w6(b), __VA_ARGS__)
#define Shape_w0_w6_w8_and_4_more_72db24_at_w8(b) ((gaddr)(b) + 0x08u)
#define Shape_w0_w6_w8_and_4_more_72db24_get_w8(b) rd_u16(Shape_w0_w6_w8_and_4_more_72db24_at_w8(b))
#define Shape_w0_w6_w8_and_4_more_72db24_set_w8(b, ...) wr_u16(Shape_w0_w6_w8_and_4_more_72db24_at_w8(b), __VA_ARGS__)
#define Shape_w0_w6_w8_and_4_more_72db24_at_wC(b) ((gaddr)(b) + 0x0Cu)
#define Shape_w0_w6_w8_and_4_more_72db24_get_wC(b) rd_s16(Shape_w0_w6_w8_and_4_more_72db24_at_wC(b))
#define Shape_w0_w6_w8_and_4_more_72db24_set_wC(b, ...) wr_s16(Shape_w0_w6_w8_and_4_more_72db24_at_wC(b), __VA_ARGS__)
#define Shape_w0_w6_w8_and_4_more_72db24_at_wE(b) ((gaddr)(b) + 0x0Eu)
#define Shape_w0_w6_w8_and_4_more_72db24_get_wE(b) rd_s16(Shape_w0_w6_w8_and_4_more_72db24_at_wE(b))
#define Shape_w0_w6_w8_and_4_more_72db24_set_wE(b, ...) wr_s16(Shape_w0_w6_w8_and_4_more_72db24_at_wE(b), __VA_ARGS__)
#define Shape_w0_w6_w8_and_4_more_72db24_at_l10(b) ((gaddr)(b) + 0x10u)
#define Shape_w0_w6_w8_and_4_more_72db24_get_l10(b) rd_u32(Shape_w0_w6_w8_and_4_more_72db24_at_l10(b))
#define Shape_w0_w6_w8_and_4_more_72db24_set_l10(b, ...) wr_u32(Shape_w0_w6_w8_and_4_more_72db24_at_l10(b), __VA_ARGS__)
#define Shape_w0_w6_w8_and_4_more_72db24_at_b7B(b) ((gaddr)(b) + 0x7Bu)
#define Shape_w0_w6_w8_and_4_more_72db24_get_b7B(b) rd_u8(Shape_w0_w6_w8_and_4_more_72db24_at_b7B(b))
#define Shape_w0_w6_w8_and_4_more_72db24_set_b7B(b, ...) wr_u8(Shape_w0_w6_w8_and_4_more_72db24_at_b7B(b), __VA_ARGS__)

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
#define Shape_b0_b20_w6C_w6E_at_b0(b) ((gaddr)(b))
#define Shape_b0_b20_w6C_w6E_get_b0(b) rd_u8(Shape_b0_b20_w6C_w6E_at_b0(b))
#define Shape_b0_b20_w6C_w6E_set_b0(b, ...) wr_u8(Shape_b0_b20_w6C_w6E_at_b0(b), __VA_ARGS__)
#define Shape_b0_b20_w6C_w6E_at_b20(b) ((gaddr)(b) + 0x20u)
#define Shape_b0_b20_w6C_w6E_get_b20(b) rd_u8(Shape_b0_b20_w6C_w6E_at_b20(b))
#define Shape_b0_b20_w6C_w6E_set_b20(b, ...) wr_u8(Shape_b0_b20_w6C_w6E_at_b20(b), __VA_ARGS__)
#define Shape_b0_b20_w6C_w6E_at_w6C(b) ((gaddr)(b) + 0x6Cu)
#define Shape_b0_b20_w6C_w6E_get_w6C(b) rd_s16(Shape_b0_b20_w6C_w6E_at_w6C(b))
#define Shape_b0_b20_w6C_w6E_set_w6C(b, ...) wr_s16(Shape_b0_b20_w6C_w6E_at_w6C(b), __VA_ARGS__)
#define Shape_b0_b20_w6C_w6E_at_w6E(b) ((gaddr)(b) + 0x6Eu)
#define Shape_b0_b20_w6C_w6E_get_w6E(b) rd_u16(Shape_b0_b20_w6C_w6E_at_w6E(b))
#define Shape_b0_b20_w6C_w6E_set_w6E(b, ...) wr_u16(Shape_b0_b20_w6C_w6E_at_w6E(b), __VA_ARGS__)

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
#define Shape_w0_w2_b5_b20_b62_at_w0(b) ((gaddr)(b))
#define Shape_w0_w2_b5_b20_b62_get_w0(b) rd_u16(Shape_w0_w2_b5_b20_b62_at_w0(b))
#define Shape_w0_w2_b5_b20_b62_set_w0(b, ...) wr_u16(Shape_w0_w2_b5_b20_b62_at_w0(b), __VA_ARGS__)
#define Shape_w0_w2_b5_b20_b62_at_w2(b) ((gaddr)(b) + 0x02u)
#define Shape_w0_w2_b5_b20_b62_get_w2(b) rd_u16(Shape_w0_w2_b5_b20_b62_at_w2(b))
#define Shape_w0_w2_b5_b20_b62_set_w2(b, ...) wr_u16(Shape_w0_w2_b5_b20_b62_at_w2(b), __VA_ARGS__)
#define Shape_w0_w2_b5_b20_b62_at_b5(b) ((gaddr)(b) + 0x05u)
#define Shape_w0_w2_b5_b20_b62_get_b5(b) rd_u8(Shape_w0_w2_b5_b20_b62_at_b5(b))
#define Shape_w0_w2_b5_b20_b62_set_b5(b, ...) wr_u8(Shape_w0_w2_b5_b20_b62_at_b5(b), __VA_ARGS__)
#define Shape_w0_w2_b5_b20_b62_at_b20(b) ((gaddr)(b) + 0x20u)
#define Shape_w0_w2_b5_b20_b62_get_b20(b) rd_u8(Shape_w0_w2_b5_b20_b62_at_b20(b))
#define Shape_w0_w2_b5_b20_b62_set_b20(b, ...) wr_u8(Shape_w0_w2_b5_b20_b62_at_b20(b), __VA_ARGS__)
#define Shape_w0_w2_b5_b20_b62_at_b62(b) ((gaddr)(b) + 0x62u)
#define Shape_w0_w2_b5_b20_b62_get_b62(b) rd_u8(Shape_w0_w2_b5_b20_b62_at_b62(b))
#define Shape_w0_w2_b5_b20_b62_set_b62(b, ...) wr_u8(Shape_w0_w2_b5_b20_b62_at_b62(b), __VA_ARGS__)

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
#define Shape_ln28_wn22_ln14_ln10_lnC_at_ln28(b) ((gaddr)(b) - 0x28u)
#define Shape_ln28_wn22_ln14_ln10_lnC_get_ln28(b) rd_u32(Shape_ln28_wn22_ln14_ln10_lnC_at_ln28(b))
#define Shape_ln28_wn22_ln14_ln10_lnC_set_ln28(b, ...) wr_u32(Shape_ln28_wn22_ln14_ln10_lnC_at_ln28(b), __VA_ARGS__)
#define Shape_ln28_wn22_ln14_ln10_lnC_at_wn22(b) ((gaddr)(b) - 0x22u)
#define Shape_ln28_wn22_ln14_ln10_lnC_get_wn22(b) rd_u16(Shape_ln28_wn22_ln14_ln10_lnC_at_wn22(b))
#define Shape_ln28_wn22_ln14_ln10_lnC_set_wn22(b, ...) wr_u16(Shape_ln28_wn22_ln14_ln10_lnC_at_wn22(b), __VA_ARGS__)
#define Shape_ln28_wn22_ln14_ln10_lnC_at_ln14(b) ((gaddr)(b) - 0x14u)
#define Shape_ln28_wn22_ln14_ln10_lnC_get_ln14(b) rd_u32(Shape_ln28_wn22_ln14_ln10_lnC_at_ln14(b))
#define Shape_ln28_wn22_ln14_ln10_lnC_set_ln14(b, ...) wr_u32(Shape_ln28_wn22_ln14_ln10_lnC_at_ln14(b), __VA_ARGS__)
#define Shape_ln28_wn22_ln14_ln10_lnC_at_ln10(b) ((gaddr)(b) - 0x10u)
#define Shape_ln28_wn22_ln14_ln10_lnC_get_ln10(b) rd_u32(Shape_ln28_wn22_ln14_ln10_lnC_at_ln10(b))
#define Shape_ln28_wn22_ln14_ln10_lnC_set_ln10(b, ...) wr_u32(Shape_ln28_wn22_ln14_ln10_lnC_at_ln10(b), __VA_ARGS__)
#define Shape_ln28_wn22_ln14_ln10_lnC_at_lnC(b) ((gaddr)(b) - 0x0Cu)
#define Shape_ln28_wn22_ln14_ln10_lnC_get_lnC(b) rd_u32(Shape_ln28_wn22_ln14_ln10_lnC_at_lnC(b))
#define Shape_ln28_wn22_ln14_ln10_lnC_set_lnC(b, ...) wr_u32(Shape_ln28_wn22_ln14_ln10_lnC_at_lnC(b), __VA_ARGS__)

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
#define Shape_b19_w3A_w3C_at_b19(b) ((gaddr)(b) + 0x19u)
#define Shape_b19_w3A_w3C_get_b19(b) rd_u8(Shape_b19_w3A_w3C_at_b19(b))
#define Shape_b19_w3A_w3C_set_b19(b, ...) wr_u8(Shape_b19_w3A_w3C_at_b19(b), __VA_ARGS__)
#define Shape_b19_w3A_w3C_at_w3A(b) ((gaddr)(b) + 0x3Au)
#define Shape_b19_w3A_w3C_get_w3A(b) rd_u16(Shape_b19_w3A_w3C_at_w3A(b))
#define Shape_b19_w3A_w3C_set_w3A(b, ...) wr_u16(Shape_b19_w3A_w3C_at_w3A(b), __VA_ARGS__)
#define Shape_b19_w3A_w3C_at_w3C(b) ((gaddr)(b) + 0x3Cu)
#define Shape_b19_w3A_w3C_get_w3C(b) rd_u16(Shape_b19_w3A_w3C_at_w3C(b))
#define Shape_b19_w3A_w3C_set_w3C(b, ...) wr_u16(Shape_b19_w3A_w3C_at_w3C(b), __VA_ARGS__)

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
#define Shape_b4_w4A_b63_at_b4(b) ((gaddr)(b) + 0x04u)
#define Shape_b4_w4A_b63_get_b4(b) rd_u8(Shape_b4_w4A_b63_at_b4(b))
#define Shape_b4_w4A_b63_set_b4(b, ...) wr_u8(Shape_b4_w4A_b63_at_b4(b), __VA_ARGS__)
#define Shape_b4_w4A_b63_at_w4A(b) ((gaddr)(b) + 0x4Au)
#define Shape_b4_w4A_b63_get_w4A(b) rd_s16(Shape_b4_w4A_b63_at_w4A(b))
#define Shape_b4_w4A_b63_set_w4A(b, ...) wr_s16(Shape_b4_w4A_b63_at_w4A(b), __VA_ARGS__)
#define Shape_b4_w4A_b63_at_b63(b) ((gaddr)(b) + 0x63u)
#define Shape_b4_w4A_b63_get_b63(b) rd_u8(Shape_b4_w4A_b63_at_b63(b))
#define Shape_b4_w4A_b63_set_b63(b, ...) wr_u8(Shape_b4_w4A_b63_at_b63(b), __VA_ARGS__)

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
#define Shape_b0_b12_w38_at_b0(b) ((gaddr)(b))
#define Shape_b0_b12_w38_get_b0(b) rd_u8(Shape_b0_b12_w38_at_b0(b))
#define Shape_b0_b12_w38_set_b0(b, ...) wr_u8(Shape_b0_b12_w38_at_b0(b), __VA_ARGS__)
#define Shape_b0_b12_w38_at_b12(b) ((gaddr)(b) + 0x12u)
#define Shape_b0_b12_w38_get_b12(b) rd_u8(Shape_b0_b12_w38_at_b12(b))
#define Shape_b0_b12_w38_set_b12(b, ...) wr_u8(Shape_b0_b12_w38_at_b12(b), __VA_ARGS__)
#define Shape_b0_b12_w38_at_w38(b) ((gaddr)(b) + 0x38u)
#define Shape_b0_b12_w38_get_w38(b) rd_u16(Shape_b0_b12_w38_at_w38(b))
#define Shape_b0_b12_w38_set_w38(b, ...) wr_u16(Shape_b0_b12_w38_at_w38(b), __VA_ARGS__)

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
#define Shape_w0_b12_w38_w3C_w40_w44_at_w0(b) ((gaddr)(b))
#define Shape_w0_b12_w38_w3C_w40_w44_get_w0(b) rd_u16(Shape_w0_b12_w38_w3C_w40_w44_at_w0(b))
#define Shape_w0_b12_w38_w3C_w40_w44_set_w0(b, ...) wr_u16(Shape_w0_b12_w38_w3C_w40_w44_at_w0(b), __VA_ARGS__)
#define Shape_w0_b12_w38_w3C_w40_w44_at_b12(b) ((gaddr)(b) + 0x12u)
#define Shape_w0_b12_w38_w3C_w40_w44_get_b12(b) rd_u8(Shape_w0_b12_w38_w3C_w40_w44_at_b12(b))
#define Shape_w0_b12_w38_w3C_w40_w44_set_b12(b, ...) wr_u8(Shape_w0_b12_w38_w3C_w40_w44_at_b12(b), __VA_ARGS__)
#define Shape_w0_b12_w38_w3C_w40_w44_at_w38(b) ((gaddr)(b) + 0x38u)
#define Shape_w0_b12_w38_w3C_w40_w44_get_w38(b) rd_u16(Shape_w0_b12_w38_w3C_w40_w44_at_w38(b))
#define Shape_w0_b12_w38_w3C_w40_w44_set_w38(b, ...) wr_u16(Shape_w0_b12_w38_w3C_w40_w44_at_w38(b), __VA_ARGS__)
#define Shape_w0_b12_w38_w3C_w40_w44_at_w3C(b) ((gaddr)(b) + 0x3Cu)
#define Shape_w0_b12_w38_w3C_w40_w44_get_w3C(b) rd_u16(Shape_w0_b12_w38_w3C_w40_w44_at_w3C(b))
#define Shape_w0_b12_w38_w3C_w40_w44_set_w3C(b, ...) wr_u16(Shape_w0_b12_w38_w3C_w40_w44_at_w3C(b), __VA_ARGS__)
#define Shape_w0_b12_w38_w3C_w40_w44_at_w40(b) ((gaddr)(b) + 0x40u)
#define Shape_w0_b12_w38_w3C_w40_w44_get_w40(b) rd_u16(Shape_w0_b12_w38_w3C_w40_w44_at_w40(b))
#define Shape_w0_b12_w38_w3C_w40_w44_set_w40(b, ...) wr_u16(Shape_w0_b12_w38_w3C_w40_w44_at_w40(b), __VA_ARGS__)
#define Shape_w0_b12_w38_w3C_w40_w44_at_w44(b) ((gaddr)(b) + 0x44u)
#define Shape_w0_b12_w38_w3C_w40_w44_get_w44(b) rd_u16(Shape_w0_b12_w38_w3C_w40_w44_at_w44(b))
#define Shape_w0_b12_w38_w3C_w40_w44_set_w44(b, ...) wr_u16(Shape_w0_b12_w38_w3C_w40_w44_at_w44(b), __VA_ARGS__)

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
#define Shape_w0_b20_at_w0(b) ((gaddr)(b))
#define Shape_w0_b20_get_w0(b) rd_u16(Shape_w0_b20_at_w0(b))
#define Shape_w0_b20_set_w0(b, ...) wr_u16(Shape_w0_b20_at_w0(b), __VA_ARGS__)
#define Shape_w0_b20_at_b20(b) ((gaddr)(b) + 0x20u)
#define Shape_w0_b20_get_b20(b) rd_u8(Shape_w0_b20_at_b20(b))
#define Shape_w0_b20_set_b20(b, ...) wr_u8(Shape_w0_b20_at_b20(b), __VA_ARGS__)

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
#define Shape_b0_w4_b6_and_5_more_fb4583_at_b0(b) ((gaddr)(b))
#define Shape_b0_w4_b6_and_5_more_fb4583_get_b0(b) rd_u8(Shape_b0_w4_b6_and_5_more_fb4583_at_b0(b))
#define Shape_b0_w4_b6_and_5_more_fb4583_set_b0(b, ...) wr_u8(Shape_b0_w4_b6_and_5_more_fb4583_at_b0(b), __VA_ARGS__)
#define Shape_b0_w4_b6_and_5_more_fb4583_at_w4(b) ((gaddr)(b) + 0x04u)
#define Shape_b0_w4_b6_and_5_more_fb4583_get_w4(b) rd_u16(Shape_b0_w4_b6_and_5_more_fb4583_at_w4(b))
#define Shape_b0_w4_b6_and_5_more_fb4583_set_w4(b, ...) wr_u16(Shape_b0_w4_b6_and_5_more_fb4583_at_w4(b), __VA_ARGS__)
#define Shape_b0_w4_b6_and_5_more_fb4583_at_b6(b) ((gaddr)(b) + 0x06u)
#define Shape_b0_w4_b6_and_5_more_fb4583_get_b6(b) rd_u8(Shape_b0_w4_b6_and_5_more_fb4583_at_b6(b))
#define Shape_b0_w4_b6_and_5_more_fb4583_set_b6(b, ...) wr_u8(Shape_b0_w4_b6_and_5_more_fb4583_at_b6(b), __VA_ARGS__)
#define Shape_b0_w4_b6_and_5_more_fb4583_at_b12(b) ((gaddr)(b) + 0x12u)
#define Shape_b0_w4_b6_and_5_more_fb4583_get_b12(b) rd_u8(Shape_b0_w4_b6_and_5_more_fb4583_at_b12(b))
#define Shape_b0_w4_b6_and_5_more_fb4583_set_b12(b, ...) wr_u8(Shape_b0_w4_b6_and_5_more_fb4583_at_b12(b), __VA_ARGS__)
#define Shape_b0_w4_b6_and_5_more_fb4583_at_w38(b) ((gaddr)(b) + 0x38u)
#define Shape_b0_w4_b6_and_5_more_fb4583_get_w38(b) rd_u16(Shape_b0_w4_b6_and_5_more_fb4583_at_w38(b))
#define Shape_b0_w4_b6_and_5_more_fb4583_set_w38(b, ...) wr_u16(Shape_b0_w4_b6_and_5_more_fb4583_at_w38(b), __VA_ARGS__)
#define Shape_b0_w4_b6_and_5_more_fb4583_at_w3C(b) ((gaddr)(b) + 0x3Cu)
#define Shape_b0_w4_b6_and_5_more_fb4583_get_w3C(b) rd_u16(Shape_b0_w4_b6_and_5_more_fb4583_at_w3C(b))
#define Shape_b0_w4_b6_and_5_more_fb4583_set_w3C(b, ...) wr_u16(Shape_b0_w4_b6_and_5_more_fb4583_at_w3C(b), __VA_ARGS__)
#define Shape_b0_w4_b6_and_5_more_fb4583_at_w40(b) ((gaddr)(b) + 0x40u)
#define Shape_b0_w4_b6_and_5_more_fb4583_get_w40(b) rd_u16(Shape_b0_w4_b6_and_5_more_fb4583_at_w40(b))
#define Shape_b0_w4_b6_and_5_more_fb4583_set_w40(b, ...) wr_u16(Shape_b0_w4_b6_and_5_more_fb4583_at_w40(b), __VA_ARGS__)
#define Shape_b0_w4_b6_and_5_more_fb4583_at_w44(b) ((gaddr)(b) + 0x44u)
#define Shape_b0_w4_b6_and_5_more_fb4583_get_w44(b) rd_u16(Shape_b0_w4_b6_and_5_more_fb4583_at_w44(b))
#define Shape_b0_w4_b6_and_5_more_fb4583_set_w44(b, ...) wr_u16(Shape_b0_w4_b6_and_5_more_fb4583_at_w44(b), __VA_ARGS__)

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
#define Shape_b0_b6_b7_b12_w38_at_b0(b) ((gaddr)(b))
#define Shape_b0_b6_b7_b12_w38_get_b0(b) rd_u8(Shape_b0_b6_b7_b12_w38_at_b0(b))
#define Shape_b0_b6_b7_b12_w38_set_b0(b, ...) wr_u8(Shape_b0_b6_b7_b12_w38_at_b0(b), __VA_ARGS__)
#define Shape_b0_b6_b7_b12_w38_at_b6(b) ((gaddr)(b) + 0x06u)
#define Shape_b0_b6_b7_b12_w38_get_b6(b) rd_u8(Shape_b0_b6_b7_b12_w38_at_b6(b))
#define Shape_b0_b6_b7_b12_w38_set_b6(b, ...) wr_u8(Shape_b0_b6_b7_b12_w38_at_b6(b), __VA_ARGS__)
#define Shape_b0_b6_b7_b12_w38_at_b7(b) ((gaddr)(b) + 0x07u)
#define Shape_b0_b6_b7_b12_w38_get_b7(b) rd_u8(Shape_b0_b6_b7_b12_w38_at_b7(b))
#define Shape_b0_b6_b7_b12_w38_set_b7(b, ...) wr_u8(Shape_b0_b6_b7_b12_w38_at_b7(b), __VA_ARGS__)
#define Shape_b0_b6_b7_b12_w38_at_b12(b) ((gaddr)(b) + 0x12u)
#define Shape_b0_b6_b7_b12_w38_get_b12(b) rd_u8(Shape_b0_b6_b7_b12_w38_at_b12(b))
#define Shape_b0_b6_b7_b12_w38_set_b12(b, ...) wr_u8(Shape_b0_b6_b7_b12_w38_at_b12(b), __VA_ARGS__)
#define Shape_b0_b6_b7_b12_w38_at_w38(b) ((gaddr)(b) + 0x38u)
#define Shape_b0_b6_b7_b12_w38_get_w38(b) rd_u16(Shape_b0_b6_b7_b12_w38_at_w38(b))
#define Shape_b0_b6_b7_b12_w38_set_w38(b, ...) wr_u16(Shape_b0_b6_b7_b12_w38_at_w38(b), __VA_ARGS__)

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
#define Shape_w0_b1_w6_and_7_more_fb1652_at_w0(b) ((gaddr)(b))
#define Shape_w0_b1_w6_and_7_more_fb1652_get_w0(b) rd_u16(Shape_w0_b1_w6_and_7_more_fb1652_at_w0(b))
#define Shape_w0_b1_w6_and_7_more_fb1652_set_w0(b, ...) wr_u16(Shape_w0_b1_w6_and_7_more_fb1652_at_w0(b), __VA_ARGS__)
#define Shape_w0_b1_w6_and_7_more_fb1652_at_b1(b) ((gaddr)(b) + 0x01u)
#define Shape_w0_b1_w6_and_7_more_fb1652_get_b1(b) rd_u8(Shape_w0_b1_w6_and_7_more_fb1652_at_b1(b))
#define Shape_w0_b1_w6_and_7_more_fb1652_set_b1(b, ...) wr_u8(Shape_w0_b1_w6_and_7_more_fb1652_at_b1(b), __VA_ARGS__)
#define Shape_w0_b1_w6_and_7_more_fb1652_at_w6(b) ((gaddr)(b) + 0x06u)
#define Shape_w0_b1_w6_and_7_more_fb1652_get_w6(b) rd_u16(Shape_w0_b1_w6_and_7_more_fb1652_at_w6(b))
#define Shape_w0_b1_w6_and_7_more_fb1652_set_w6(b, ...) wr_u16(Shape_w0_b1_w6_and_7_more_fb1652_at_w6(b), __VA_ARGS__)
#define Shape_w0_b1_w6_and_7_more_fb1652_at_wC(b) ((gaddr)(b) + 0x0Cu)
#define Shape_w0_b1_w6_and_7_more_fb1652_get_wC(b) rd_u16(Shape_w0_b1_w6_and_7_more_fb1652_at_wC(b))
#define Shape_w0_b1_w6_and_7_more_fb1652_set_wC(b, ...) wr_u16(Shape_w0_b1_w6_and_7_more_fb1652_at_wC(b), __VA_ARGS__)
#define Shape_w0_b1_w6_and_7_more_fb1652_at_l14(b) ((gaddr)(b) + 0x14u)
#define Shape_w0_b1_w6_and_7_more_fb1652_get_l14(b) rd_s32(Shape_w0_b1_w6_and_7_more_fb1652_at_l14(b))
#define Shape_w0_b1_w6_and_7_more_fb1652_set_l14(b, ...) wr_s32(Shape_w0_b1_w6_and_7_more_fb1652_at_l14(b), __VA_ARGS__)
#define Shape_w0_b1_w6_and_7_more_fb1652_at_l18(b) ((gaddr)(b) + 0x18u)
#define Shape_w0_b1_w6_and_7_more_fb1652_get_l18(b) rd_s32(Shape_w0_b1_w6_and_7_more_fb1652_at_l18(b))
#define Shape_w0_b1_w6_and_7_more_fb1652_set_l18(b, ...) wr_s32(Shape_w0_b1_w6_and_7_more_fb1652_at_l18(b), __VA_ARGS__)
#define Shape_w0_b1_w6_and_7_more_fb1652_at_l1C(b) ((gaddr)(b) + 0x1Cu)
#define Shape_w0_b1_w6_and_7_more_fb1652_get_l1C(b) rd_s32(Shape_w0_b1_w6_and_7_more_fb1652_at_l1C(b))
#define Shape_w0_b1_w6_and_7_more_fb1652_set_l1C(b, ...) wr_s32(Shape_w0_b1_w6_and_7_more_fb1652_at_l1C(b), __VA_ARGS__)
#define Shape_w0_b1_w6_and_7_more_fb1652_at_b20(b) ((gaddr)(b) + 0x20u)
#define Shape_w0_b1_w6_and_7_more_fb1652_get_b20(b) rd_u8(Shape_w0_b1_w6_and_7_more_fb1652_at_b20(b))
#define Shape_w0_b1_w6_and_7_more_fb1652_set_b20(b, ...) wr_u8(Shape_w0_b1_w6_and_7_more_fb1652_at_b20(b), __VA_ARGS__)
#define Shape_w0_b1_w6_and_7_more_fb1652_at_w4C(b) ((gaddr)(b) + 0x4Cu)
#define Shape_w0_b1_w6_and_7_more_fb1652_get_w4C(b) rd_s16(Shape_w0_b1_w6_and_7_more_fb1652_at_w4C(b))
#define Shape_w0_b1_w6_and_7_more_fb1652_set_w4C(b, ...) wr_s16(Shape_w0_b1_w6_and_7_more_fb1652_at_w4C(b), __VA_ARGS__)
#define Shape_w0_b1_w6_and_7_more_fb1652_at_b62(b) ((gaddr)(b) + 0x62u)
#define Shape_w0_b1_w6_and_7_more_fb1652_get_b62(b) rd_u8(Shape_w0_b1_w6_and_7_more_fb1652_at_b62(b))
#define Shape_w0_b1_w6_and_7_more_fb1652_set_b62(b, ...) wr_u8(Shape_w0_b1_w6_and_7_more_fb1652_at_b62(b), __VA_ARGS__)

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
#define Shape_w0_w2_w6_wC_w6C_at_w0(b) ((gaddr)(b))
#define Shape_w0_w2_w6_wC_w6C_get_w0(b) rd_u16(Shape_w0_w2_w6_wC_w6C_at_w0(b))
#define Shape_w0_w2_w6_wC_w6C_set_w0(b, ...) wr_u16(Shape_w0_w2_w6_wC_w6C_at_w0(b), __VA_ARGS__)
#define Shape_w0_w2_w6_wC_w6C_at_w2(b) ((gaddr)(b) + 0x02u)
#define Shape_w0_w2_w6_wC_w6C_get_w2(b) rd_u16(Shape_w0_w2_w6_wC_w6C_at_w2(b))
#define Shape_w0_w2_w6_wC_w6C_set_w2(b, ...) wr_u16(Shape_w0_w2_w6_wC_w6C_at_w2(b), __VA_ARGS__)
#define Shape_w0_w2_w6_wC_w6C_at_w6(b) ((gaddr)(b) + 0x06u)
#define Shape_w0_w2_w6_wC_w6C_get_w6(b) rd_u16(Shape_w0_w2_w6_wC_w6C_at_w6(b))
#define Shape_w0_w2_w6_wC_w6C_set_w6(b, ...) wr_u16(Shape_w0_w2_w6_wC_w6C_at_w6(b), __VA_ARGS__)
#define Shape_w0_w2_w6_wC_w6C_at_wC(b) ((gaddr)(b) + 0x0Cu)
#define Shape_w0_w2_w6_wC_w6C_get_wC(b) rd_u16(Shape_w0_w2_w6_wC_w6C_at_wC(b))
#define Shape_w0_w2_w6_wC_w6C_set_wC(b, ...) wr_u16(Shape_w0_w2_w6_wC_w6C_at_wC(b), __VA_ARGS__)
#define Shape_w0_w2_w6_wC_w6C_at_w6C(b) ((gaddr)(b) + 0x6Cu)
#define Shape_w0_w2_w6_wC_w6C_get_w6C(b) rd_u16(Shape_w0_w2_w6_wC_w6C_at_w6C(b))
#define Shape_w0_w2_w6_wC_w6C_set_w6C(b, ...) wr_u16(Shape_w0_w2_w6_wC_w6C_at_w6C(b), __VA_ARGS__)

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
#define Shape_w0_l14_l18_l1C_w4C_b62_at_w0(b) ((gaddr)(b))
#define Shape_w0_l14_l18_l1C_w4C_b62_get_w0(b) rd_u16(Shape_w0_l14_l18_l1C_w4C_b62_at_w0(b))
#define Shape_w0_l14_l18_l1C_w4C_b62_set_w0(b, ...) wr_u16(Shape_w0_l14_l18_l1C_w4C_b62_at_w0(b), __VA_ARGS__)
#define Shape_w0_l14_l18_l1C_w4C_b62_at_l14(b) ((gaddr)(b) + 0x14u)
#define Shape_w0_l14_l18_l1C_w4C_b62_get_l14(b) rd_s32(Shape_w0_l14_l18_l1C_w4C_b62_at_l14(b))
#define Shape_w0_l14_l18_l1C_w4C_b62_set_l14(b, ...) wr_s32(Shape_w0_l14_l18_l1C_w4C_b62_at_l14(b), __VA_ARGS__)
#define Shape_w0_l14_l18_l1C_w4C_b62_at_l18(b) ((gaddr)(b) + 0x18u)
#define Shape_w0_l14_l18_l1C_w4C_b62_get_l18(b) rd_s32(Shape_w0_l14_l18_l1C_w4C_b62_at_l18(b))
#define Shape_w0_l14_l18_l1C_w4C_b62_set_l18(b, ...) wr_s32(Shape_w0_l14_l18_l1C_w4C_b62_at_l18(b), __VA_ARGS__)
#define Shape_w0_l14_l18_l1C_w4C_b62_at_l1C(b) ((gaddr)(b) + 0x1Cu)
#define Shape_w0_l14_l18_l1C_w4C_b62_get_l1C(b) rd_s32(Shape_w0_l14_l18_l1C_w4C_b62_at_l1C(b))
#define Shape_w0_l14_l18_l1C_w4C_b62_set_l1C(b, ...) wr_s32(Shape_w0_l14_l18_l1C_w4C_b62_at_l1C(b), __VA_ARGS__)
#define Shape_w0_l14_l18_l1C_w4C_b62_at_w4C(b) ((gaddr)(b) + 0x4Cu)
#define Shape_w0_l14_l18_l1C_w4C_b62_get_w4C(b) rd_s16(Shape_w0_l14_l18_l1C_w4C_b62_at_w4C(b))
#define Shape_w0_l14_l18_l1C_w4C_b62_set_w4C(b, ...) wr_s16(Shape_w0_l14_l18_l1C_w4C_b62_at_w4C(b), __VA_ARGS__)
#define Shape_w0_l14_l18_l1C_w4C_b62_at_b62(b) ((gaddr)(b) + 0x62u)
#define Shape_w0_l14_l18_l1C_w4C_b62_get_b62(b) rd_u8(Shape_w0_l14_l18_l1C_w4C_b62_at_b62(b))
#define Shape_w0_l14_l18_l1C_w4C_b62_set_b62(b, ...) wr_u8(Shape_w0_l14_l18_l1C_w4C_b62_at_b62(b), __VA_ARGS__)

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
#define Shape_w0_w2_w4C_b62_at_w0(b) ((gaddr)(b))
#define Shape_w0_w2_w4C_b62_get_w0(b) rd_u16(Shape_w0_w2_w4C_b62_at_w0(b))
#define Shape_w0_w2_w4C_b62_set_w0(b, ...) wr_u16(Shape_w0_w2_w4C_b62_at_w0(b), __VA_ARGS__)
#define Shape_w0_w2_w4C_b62_at_w2(b) ((gaddr)(b) + 0x02u)
#define Shape_w0_w2_w4C_b62_get_w2(b) rd_u16(Shape_w0_w2_w4C_b62_at_w2(b))
#define Shape_w0_w2_w4C_b62_set_w2(b, ...) wr_u16(Shape_w0_w2_w4C_b62_at_w2(b), __VA_ARGS__)
#define Shape_w0_w2_w4C_b62_at_w4C(b) ((gaddr)(b) + 0x4Cu)
#define Shape_w0_w2_w4C_b62_get_w4C(b) rd_s16(Shape_w0_w2_w4C_b62_at_w4C(b))
#define Shape_w0_w2_w4C_b62_set_w4C(b, ...) wr_s16(Shape_w0_w2_w4C_b62_at_w4C(b), __VA_ARGS__)
#define Shape_w0_w2_w4C_b62_at_b62(b) ((gaddr)(b) + 0x62u)
#define Shape_w0_w2_w4C_b62_get_b62(b) rd_u8(Shape_w0_w2_w4C_b62_at_b62(b))
#define Shape_w0_w2_w4C_b62_set_b62(b, ...) wr_u8(Shape_w0_w2_w4C_b62_at_b62(b), __VA_ARGS__)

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
#define Shape_l14_l18_l1C_at_l14(b) ((gaddr)(b) + 0x14u)
#define Shape_l14_l18_l1C_get_l14(b) rd_s32(Shape_l14_l18_l1C_at_l14(b))
#define Shape_l14_l18_l1C_set_l14(b, ...) wr_s32(Shape_l14_l18_l1C_at_l14(b), __VA_ARGS__)
#define Shape_l14_l18_l1C_at_l18(b) ((gaddr)(b) + 0x18u)
#define Shape_l14_l18_l1C_get_l18(b) rd_s32(Shape_l14_l18_l1C_at_l18(b))
#define Shape_l14_l18_l1C_set_l18(b, ...) wr_s32(Shape_l14_l18_l1C_at_l18(b), __VA_ARGS__)
#define Shape_l14_l18_l1C_at_l1C(b) ((gaddr)(b) + 0x1Cu)
#define Shape_l14_l18_l1C_get_l1C(b) rd_s32(Shape_l14_l18_l1C_at_l1C(b))
#define Shape_l14_l18_l1C_set_l1C(b, ...) wr_s32(Shape_l14_l18_l1C_at_l1C(b), __VA_ARGS__)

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
#define Shape_w0_b1_b5_and_14_more_af83c8_at_w0(b) ((gaddr)(b))
#define Shape_w0_b1_b5_and_14_more_af83c8_get_w0(b) rd_u16(Shape_w0_b1_b5_and_14_more_af83c8_at_w0(b))
#define Shape_w0_b1_b5_and_14_more_af83c8_set_w0(b, ...) wr_u16(Shape_w0_b1_b5_and_14_more_af83c8_at_w0(b), __VA_ARGS__)
#define Shape_w0_b1_b5_and_14_more_af83c8_at_b1(b) ((gaddr)(b) + 0x01u)
#define Shape_w0_b1_b5_and_14_more_af83c8_get_b1(b) rd_u8(Shape_w0_b1_b5_and_14_more_af83c8_at_b1(b))
#define Shape_w0_b1_b5_and_14_more_af83c8_set_b1(b, ...) wr_u8(Shape_w0_b1_b5_and_14_more_af83c8_at_b1(b), __VA_ARGS__)
#define Shape_w0_b1_b5_and_14_more_af83c8_at_b5(b) ((gaddr)(b) + 0x05u)
#define Shape_w0_b1_b5_and_14_more_af83c8_get_b5(b) rd_u8(Shape_w0_b1_b5_and_14_more_af83c8_at_b5(b))
#define Shape_w0_b1_b5_and_14_more_af83c8_set_b5(b, ...) wr_u8(Shape_w0_b1_b5_and_14_more_af83c8_at_b5(b), __VA_ARGS__)
#define Shape_w0_b1_b5_and_14_more_af83c8_at_w6(b) ((gaddr)(b) + 0x06u)
#define Shape_w0_b1_b5_and_14_more_af83c8_get_w6(b) rd_s16(Shape_w0_b1_b5_and_14_more_af83c8_at_w6(b))
#define Shape_w0_b1_b5_and_14_more_af83c8_set_w6(b, ...) wr_s16(Shape_w0_b1_b5_and_14_more_af83c8_at_w6(b), __VA_ARGS__)
#define Shape_w0_b1_b5_and_14_more_af83c8_at_w8(b) ((gaddr)(b) + 0x08u)
#define Shape_w0_b1_b5_and_14_more_af83c8_get_w8(b) rd_s16(Shape_w0_b1_b5_and_14_more_af83c8_at_w8(b))
#define Shape_w0_b1_b5_and_14_more_af83c8_set_w8(b, ...) wr_s16(Shape_w0_b1_b5_and_14_more_af83c8_at_w8(b), __VA_ARGS__)
#define Shape_w0_b1_b5_and_14_more_af83c8_at_l14(b) ((gaddr)(b) + 0x14u)
#define Shape_w0_b1_b5_and_14_more_af83c8_get_l14(b) rd_u32(Shape_w0_b1_b5_and_14_more_af83c8_at_l14(b))
#define Shape_w0_b1_b5_and_14_more_af83c8_set_l14(b, ...) wr_u32(Shape_w0_b1_b5_and_14_more_af83c8_at_l14(b), __VA_ARGS__)
#define Shape_w0_b1_b5_and_14_more_af83c8_at_l18(b) ((gaddr)(b) + 0x18u)
#define Shape_w0_b1_b5_and_14_more_af83c8_get_l18(b) rd_s32(Shape_w0_b1_b5_and_14_more_af83c8_at_l18(b))
#define Shape_w0_b1_b5_and_14_more_af83c8_set_l18(b, ...) wr_s32(Shape_w0_b1_b5_and_14_more_af83c8_at_l18(b), __VA_ARGS__)
#define Shape_w0_b1_b5_and_14_more_af83c8_at_b38(b) ((gaddr)(b) + 0x38u)
#define Shape_w0_b1_b5_and_14_more_af83c8_get_b38(b) rd_u8(Shape_w0_b1_b5_and_14_more_af83c8_at_b38(b))
#define Shape_w0_b1_b5_and_14_more_af83c8_set_b38(b, ...) wr_u8(Shape_w0_b1_b5_and_14_more_af83c8_at_b38(b), __VA_ARGS__)
#define Shape_w0_b1_b5_and_14_more_af83c8_at_b3C(b) ((gaddr)(b) + 0x3Cu)
#define Shape_w0_b1_b5_and_14_more_af83c8_get_b3C(b) rd_u8(Shape_w0_b1_b5_and_14_more_af83c8_at_b3C(b))
#define Shape_w0_b1_b5_and_14_more_af83c8_set_b3C(b, ...) wr_u8(Shape_w0_b1_b5_and_14_more_af83c8_at_b3C(b), __VA_ARGS__)
#define Shape_w0_b1_b5_and_14_more_af83c8_at_l42(b) ((gaddr)(b) + 0x42u)
#define Shape_w0_b1_b5_and_14_more_af83c8_get_l42(b) rd_s32(Shape_w0_b1_b5_and_14_more_af83c8_at_l42(b))
#define Shape_w0_b1_b5_and_14_more_af83c8_set_l42(b, ...) wr_s32(Shape_w0_b1_b5_and_14_more_af83c8_at_l42(b), __VA_ARGS__)
#define Shape_w0_b1_b5_and_14_more_af83c8_at_w4C(b) ((gaddr)(b) + 0x4Cu)
#define Shape_w0_b1_b5_and_14_more_af83c8_get_w4C(b) rd_s16(Shape_w0_b1_b5_and_14_more_af83c8_at_w4C(b))
#define Shape_w0_b1_b5_and_14_more_af83c8_set_w4C(b, ...) wr_s16(Shape_w0_b1_b5_and_14_more_af83c8_at_w4C(b), __VA_ARGS__)
#define Shape_w0_b1_b5_and_14_more_af83c8_at_b5D(b) ((gaddr)(b) + 0x5Du)
#define Shape_w0_b1_b5_and_14_more_af83c8_get_b5D(b) rd_u8(Shape_w0_b1_b5_and_14_more_af83c8_at_b5D(b))
#define Shape_w0_b1_b5_and_14_more_af83c8_set_b5D(b, ...) wr_u8(Shape_w0_b1_b5_and_14_more_af83c8_at_b5D(b), __VA_ARGS__)
#define Shape_w0_b1_b5_and_14_more_af83c8_at_b62(b) ((gaddr)(b) + 0x62u)
#define Shape_w0_b1_b5_and_14_more_af83c8_get_b62(b) rd_u8(Shape_w0_b1_b5_and_14_more_af83c8_at_b62(b))
#define Shape_w0_b1_b5_and_14_more_af83c8_set_b62(b, ...) wr_u8(Shape_w0_b1_b5_and_14_more_af83c8_at_b62(b), __VA_ARGS__)
#define Shape_w0_b1_b5_and_14_more_af83c8_at_w66(b) ((gaddr)(b) + 0x66u)
#define Shape_w0_b1_b5_and_14_more_af83c8_get_w66(b) rd_s16(Shape_w0_b1_b5_and_14_more_af83c8_at_w66(b))
#define Shape_w0_b1_b5_and_14_more_af83c8_set_w66(b, ...) wr_s16(Shape_w0_b1_b5_and_14_more_af83c8_at_w66(b), __VA_ARGS__)
#define Shape_w0_b1_b5_and_14_more_af83c8_at_w6A(b) ((gaddr)(b) + 0x6Au)
#define Shape_w0_b1_b5_and_14_more_af83c8_get_w6A(b) rd_s16(Shape_w0_b1_b5_and_14_more_af83c8_at_w6A(b))
#define Shape_w0_b1_b5_and_14_more_af83c8_set_w6A(b, ...) wr_s16(Shape_w0_b1_b5_and_14_more_af83c8_at_w6A(b), __VA_ARGS__)
#define Shape_w0_b1_b5_and_14_more_af83c8_at_w6C(b) ((gaddr)(b) + 0x6Cu)
#define Shape_w0_b1_b5_and_14_more_af83c8_get_w6C(b) rd_s16(Shape_w0_b1_b5_and_14_more_af83c8_at_w6C(b))
#define Shape_w0_b1_b5_and_14_more_af83c8_set_w6C(b, ...) wr_s16(Shape_w0_b1_b5_and_14_more_af83c8_at_w6C(b), __VA_ARGS__)
#define Shape_w0_b1_b5_and_14_more_af83c8_at_b7A(b) ((gaddr)(b) + 0x7Au)
#define Shape_w0_b1_b5_and_14_more_af83c8_get_b7A(b) rd_u8(Shape_w0_b1_b5_and_14_more_af83c8_at_b7A(b))
#define Shape_w0_b1_b5_and_14_more_af83c8_set_b7A(b, ...) wr_u8(Shape_w0_b1_b5_and_14_more_af83c8_at_b7A(b), __VA_ARGS__)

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
#define Shape_w10_b12_w3A_w3C_at_w10(b) ((gaddr)(b) + 0x10u)
#define Shape_w10_b12_w3A_w3C_get_w10(b) rd_u16(Shape_w10_b12_w3A_w3C_at_w10(b))
#define Shape_w10_b12_w3A_w3C_set_w10(b, ...) wr_u16(Shape_w10_b12_w3A_w3C_at_w10(b), __VA_ARGS__)
#define Shape_w10_b12_w3A_w3C_at_b12(b) ((gaddr)(b) + 0x12u)
#define Shape_w10_b12_w3A_w3C_get_b12(b) rd_u8(Shape_w10_b12_w3A_w3C_at_b12(b))
#define Shape_w10_b12_w3A_w3C_set_b12(b, ...) wr_u8(Shape_w10_b12_w3A_w3C_at_b12(b), __VA_ARGS__)
#define Shape_w10_b12_w3A_w3C_at_w3A(b) ((gaddr)(b) + 0x3Au)
#define Shape_w10_b12_w3A_w3C_get_w3A(b) rd_u16(Shape_w10_b12_w3A_w3C_at_w3A(b))
#define Shape_w10_b12_w3A_w3C_set_w3A(b, ...) wr_u16(Shape_w10_b12_w3A_w3C_at_w3A(b), __VA_ARGS__)
#define Shape_w10_b12_w3A_w3C_at_w3C(b) ((gaddr)(b) + 0x3Cu)
#define Shape_w10_b12_w3A_w3C_get_w3C(b) rd_u16(Shape_w10_b12_w3A_w3C_at_w3C(b))
#define Shape_w10_b12_w3A_w3C_set_w3C(b, ...) wr_u16(Shape_w10_b12_w3A_w3C_at_w3C(b), __VA_ARGS__)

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
#define Shape_w0_b12_w3A_w3E_w42_at_w0(b) ((gaddr)(b))
#define Shape_w0_b12_w3A_w3E_w42_get_w0(b) rd_u16(Shape_w0_b12_w3A_w3E_w42_at_w0(b))
#define Shape_w0_b12_w3A_w3E_w42_set_w0(b, ...) wr_u16(Shape_w0_b12_w3A_w3E_w42_at_w0(b), __VA_ARGS__)
#define Shape_w0_b12_w3A_w3E_w42_at_b12(b) ((gaddr)(b) + 0x12u)
#define Shape_w0_b12_w3A_w3E_w42_get_b12(b) rd_u8(Shape_w0_b12_w3A_w3E_w42_at_b12(b))
#define Shape_w0_b12_w3A_w3E_w42_set_b12(b, ...) wr_u8(Shape_w0_b12_w3A_w3E_w42_at_b12(b), __VA_ARGS__)
#define Shape_w0_b12_w3A_w3E_w42_at_w3A(b) ((gaddr)(b) + 0x3Au)
#define Shape_w0_b12_w3A_w3E_w42_get_w3A(b) rd_u16(Shape_w0_b12_w3A_w3E_w42_at_w3A(b))
#define Shape_w0_b12_w3A_w3E_w42_set_w3A(b, ...) wr_u16(Shape_w0_b12_w3A_w3E_w42_at_w3A(b), __VA_ARGS__)
#define Shape_w0_b12_w3A_w3E_w42_at_w3E(b) ((gaddr)(b) + 0x3Eu)
#define Shape_w0_b12_w3A_w3E_w42_get_w3E(b) rd_u16(Shape_w0_b12_w3A_w3E_w42_at_w3E(b))
#define Shape_w0_b12_w3A_w3E_w42_set_w3E(b, ...) wr_u16(Shape_w0_b12_w3A_w3E_w42_at_w3E(b), __VA_ARGS__)
#define Shape_w0_b12_w3A_w3E_w42_at_w42(b) ((gaddr)(b) + 0x42u)
#define Shape_w0_b12_w3A_w3E_w42_get_w42(b) rd_u16(Shape_w0_b12_w3A_w3E_w42_at_w42(b))
#define Shape_w0_b12_w3A_w3E_w42_set_w42(b, ...) wr_u16(Shape_w0_b12_w3A_w3E_w42_at_w42(b), __VA_ARGS__)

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
#define Shape_b1_b5E_b62_at_b1(b) ((gaddr)(b) + 0x01u)
#define Shape_b1_b5E_b62_get_b1(b) rd_u8(Shape_b1_b5E_b62_at_b1(b))
#define Shape_b1_b5E_b62_set_b1(b, ...) wr_u8(Shape_b1_b5E_b62_at_b1(b), __VA_ARGS__)
#define Shape_b1_b5E_b62_at_b5E(b) ((gaddr)(b) + 0x5Eu)
#define Shape_b1_b5E_b62_get_b5E(b) rd_u8(Shape_b1_b5E_b62_at_b5E(b))
#define Shape_b1_b5E_b62_set_b5E(b, ...) wr_u8(Shape_b1_b5E_b62_at_b5E(b), __VA_ARGS__)
#define Shape_b1_b5E_b62_at_b62(b) ((gaddr)(b) + 0x62u)
#define Shape_b1_b5E_b62_get_b62(b) rd_u8(Shape_b1_b5E_b62_at_b62(b))
#define Shape_b1_b5E_b62_set_b62(b, ...) wr_u8(Shape_b1_b5E_b62_at_b62(b), __VA_ARGS__)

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
#define Shape_w0_b3C_w4C_at_w0(b) ((gaddr)(b))
#define Shape_w0_b3C_w4C_get_w0(b) rd_u16(Shape_w0_b3C_w4C_at_w0(b))
#define Shape_w0_b3C_w4C_set_w0(b, ...) wr_u16(Shape_w0_b3C_w4C_at_w0(b), __VA_ARGS__)
#define Shape_w0_b3C_w4C_at_b3C(b) ((gaddr)(b) + 0x3Cu)
#define Shape_w0_b3C_w4C_get_b3C(b) rd_u8(Shape_w0_b3C_w4C_at_b3C(b))
#define Shape_w0_b3C_w4C_set_b3C(b, ...) wr_u8(Shape_w0_b3C_w4C_at_b3C(b), __VA_ARGS__)
#define Shape_w0_b3C_w4C_at_w4C(b) ((gaddr)(b) + 0x4Cu)
#define Shape_w0_b3C_w4C_get_w4C(b) rd_s16(Shape_w0_b3C_w4C_at_w4C(b))
#define Shape_w0_b3C_w4C_set_w4C(b, ...) wr_s16(Shape_w0_b3C_w4C_at_w4C(b), __VA_ARGS__)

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
#define Shape_l0_l4_l8_lC_l10_at_l0(b) ((gaddr)(b))
#define Shape_l0_l4_l8_lC_l10_get_l0(b) rd_u32(Shape_l0_l4_l8_lC_l10_at_l0(b))
#define Shape_l0_l4_l8_lC_l10_set_l0(b, ...) wr_u32(Shape_l0_l4_l8_lC_l10_at_l0(b), __VA_ARGS__)
#define Shape_l0_l4_l8_lC_l10_at_l4(b) ((gaddr)(b) + 0x04u)
#define Shape_l0_l4_l8_lC_l10_get_l4(b) rd_u32(Shape_l0_l4_l8_lC_l10_at_l4(b))
#define Shape_l0_l4_l8_lC_l10_set_l4(b, ...) wr_u32(Shape_l0_l4_l8_lC_l10_at_l4(b), __VA_ARGS__)
#define Shape_l0_l4_l8_lC_l10_at_l8(b) ((gaddr)(b) + 0x08u)
#define Shape_l0_l4_l8_lC_l10_get_l8(b) rd_u32(Shape_l0_l4_l8_lC_l10_at_l8(b))
#define Shape_l0_l4_l8_lC_l10_set_l8(b, ...) wr_u32(Shape_l0_l4_l8_lC_l10_at_l8(b), __VA_ARGS__)
#define Shape_l0_l4_l8_lC_l10_at_lC(b) ((gaddr)(b) + 0x0Cu)
#define Shape_l0_l4_l8_lC_l10_get_lC(b) rd_u32(Shape_l0_l4_l8_lC_l10_at_lC(b))
#define Shape_l0_l4_l8_lC_l10_set_lC(b, ...) wr_u32(Shape_l0_l4_l8_lC_l10_at_lC(b), __VA_ARGS__)
#define Shape_l0_l4_l8_lC_l10_at_l10(b) ((gaddr)(b) + 0x10u)
#define Shape_l0_l4_l8_lC_l10_get_l10(b) rd_u32(Shape_l0_l4_l8_lC_l10_at_l10(b))
#define Shape_l0_l4_l8_lC_l10_set_l10(b, ...) wr_u32(Shape_l0_l4_l8_lC_l10_at_l10(b), __VA_ARGS__)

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
#define Shape_w2C_l34_b3A_at_w2C(b) ((gaddr)(b) + 0x2Cu)
#define Shape_w2C_l34_b3A_get_w2C(b) rd_u16(Shape_w2C_l34_b3A_at_w2C(b))
#define Shape_w2C_l34_b3A_set_w2C(b, ...) wr_u16(Shape_w2C_l34_b3A_at_w2C(b), __VA_ARGS__)
#define Shape_w2C_l34_b3A_at_l34(b) ((gaddr)(b) + 0x34u)
#define Shape_w2C_l34_b3A_get_l34(b) rd_u32(Shape_w2C_l34_b3A_at_l34(b))
#define Shape_w2C_l34_b3A_set_l34(b, ...) wr_u32(Shape_w2C_l34_b3A_at_l34(b), __VA_ARGS__)
#define Shape_w2C_l34_b3A_at_b3A(b) ((gaddr)(b) + 0x3Au)
#define Shape_w2C_l34_b3A_get_b3A(b) rd_u8(Shape_w2C_l34_b3A_at_b3A(b))
#define Shape_w2C_l34_b3A_set_b3A(b, ...) wr_u8(Shape_w2C_l34_b3A_at_b3A(b), __VA_ARGS__)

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
#define Shape_b1_b3_l14_w6C_at_b1(b) ((gaddr)(b) + 0x01u)
#define Shape_b1_b3_l14_w6C_get_b1(b) rd_u8(Shape_b1_b3_l14_w6C_at_b1(b))
#define Shape_b1_b3_l14_w6C_set_b1(b, ...) wr_u8(Shape_b1_b3_l14_w6C_at_b1(b), __VA_ARGS__)
#define Shape_b1_b3_l14_w6C_at_b3(b) ((gaddr)(b) + 0x03u)
#define Shape_b1_b3_l14_w6C_get_b3(b) rd_u8(Shape_b1_b3_l14_w6C_at_b3(b))
#define Shape_b1_b3_l14_w6C_set_b3(b, ...) wr_u8(Shape_b1_b3_l14_w6C_at_b3(b), __VA_ARGS__)
#define Shape_b1_b3_l14_w6C_at_l14(b) ((gaddr)(b) + 0x14u)
#define Shape_b1_b3_l14_w6C_get_l14(b) rd_u32(Shape_b1_b3_l14_w6C_at_l14(b))
#define Shape_b1_b3_l14_w6C_set_l14(b, ...) wr_u32(Shape_b1_b3_l14_w6C_at_l14(b), __VA_ARGS__)
#define Shape_b1_b3_l14_w6C_at_w6C(b) ((gaddr)(b) + 0x6Cu)
#define Shape_b1_b3_l14_w6C_get_w6C(b) rd_u16(Shape_b1_b3_l14_w6C_at_w6C(b))
#define Shape_b1_b3_l14_w6C_set_w6C(b, ...) wr_u16(Shape_b1_b3_l14_w6C_at_w6C(b), __VA_ARGS__)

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
#define Shape_b0_l18_w68_w6E_at_b0(b) ((gaddr)(b))
#define Shape_b0_l18_w68_w6E_get_b0(b) rd_u8(Shape_b0_l18_w68_w6E_at_b0(b))
#define Shape_b0_l18_w68_w6E_set_b0(b, ...) wr_u8(Shape_b0_l18_w68_w6E_at_b0(b), __VA_ARGS__)
#define Shape_b0_l18_w68_w6E_at_l18(b) ((gaddr)(b) + 0x18u)
#define Shape_b0_l18_w68_w6E_get_l18(b) rd_s32(Shape_b0_l18_w68_w6E_at_l18(b))
#define Shape_b0_l18_w68_w6E_set_l18(b, ...) wr_s32(Shape_b0_l18_w68_w6E_at_l18(b), __VA_ARGS__)
#define Shape_b0_l18_w68_w6E_at_w68(b) ((gaddr)(b) + 0x68u)
#define Shape_b0_l18_w68_w6E_get_w68(b) rd_s16(Shape_b0_l18_w68_w6E_at_w68(b))
#define Shape_b0_l18_w68_w6E_set_w68(b, ...) wr_s16(Shape_b0_l18_w68_w6E_at_w68(b), __VA_ARGS__)
#define Shape_b0_l18_w68_w6E_at_w6E(b) ((gaddr)(b) + 0x6Eu)
#define Shape_b0_l18_w68_w6E_get_w6E(b) rd_s16(Shape_b0_l18_w68_w6E_at_w6E(b))
#define Shape_b0_l18_w68_w6E_set_w6E(b, ...) wr_s16(Shape_b0_l18_w68_w6E_at_w6E(b), __VA_ARGS__)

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
#define Shape_w0_l14_w4C_at_w0(b) ((gaddr)(b))
#define Shape_w0_l14_w4C_get_w0(b) rd_u16(Shape_w0_l14_w4C_at_w0(b))
#define Shape_w0_l14_w4C_set_w0(b, ...) wr_u16(Shape_w0_l14_w4C_at_w0(b), __VA_ARGS__)
#define Shape_w0_l14_w4C_at_l14(b) ((gaddr)(b) + 0x14u)
#define Shape_w0_l14_w4C_get_l14(b) rd_s32(Shape_w0_l14_w4C_at_l14(b))
#define Shape_w0_l14_w4C_set_l14(b, ...) wr_s32(Shape_w0_l14_w4C_at_l14(b), __VA_ARGS__)
#define Shape_w0_l14_w4C_at_w4C(b) ((gaddr)(b) + 0x4Cu)
#define Shape_w0_l14_w4C_get_w4C(b) rd_s16(Shape_w0_l14_w4C_at_w4C(b))
#define Shape_w0_l14_w4C_set_w4C(b, ...) wr_s16(Shape_w0_l14_w4C_at_w4C(b), __VA_ARGS__)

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
#define Shape_w0_w4C_at_w0(b) ((gaddr)(b))
#define Shape_w0_w4C_get_w0(b) rd_u16(Shape_w0_w4C_at_w0(b))
#define Shape_w0_w4C_set_w0(b, ...) wr_u16(Shape_w0_w4C_at_w0(b), __VA_ARGS__)
#define Shape_w0_w4C_at_w4C(b) ((gaddr)(b) + 0x4Cu)
#define Shape_w0_w4C_get_w4C(b) rd_u16(Shape_w0_w4C_at_w4C(b))
#define Shape_w0_w4C_set_w4C(b, ...) wr_u16(Shape_w0_w4C_at_w4C(b), __VA_ARGS__)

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
#define Shape_b8_b9_wA_at_b8(b) ((gaddr)(b) + 0x08u)
#define Shape_b8_b9_wA_get_b8(b) rd_u8(Shape_b8_b9_wA_at_b8(b))
#define Shape_b8_b9_wA_set_b8(b, ...) wr_u8(Shape_b8_b9_wA_at_b8(b), __VA_ARGS__)
#define Shape_b8_b9_wA_at_b9(b) ((gaddr)(b) + 0x09u)
#define Shape_b8_b9_wA_get_b9(b) rd_u8(Shape_b8_b9_wA_at_b9(b))
#define Shape_b8_b9_wA_set_b9(b, ...) wr_u8(Shape_b8_b9_wA_at_b9(b), __VA_ARGS__)
#define Shape_b8_b9_wA_at_wA(b) ((gaddr)(b) + 0x0Au)
#define Shape_b8_b9_wA_get_wA(b) rd_s16(Shape_b8_b9_wA_at_wA(b))
#define Shape_b8_b9_wA_set_wA(b, ...) wr_s16(Shape_b8_b9_wA_at_wA(b), __VA_ARGS__)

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
#define Shape_w0_w92_bA4_at_w0(b) ((gaddr)(b))
#define Shape_w0_w92_bA4_get_w0(b) rd_u16(Shape_w0_w92_bA4_at_w0(b))
#define Shape_w0_w92_bA4_set_w0(b, ...) wr_u16(Shape_w0_w92_bA4_at_w0(b), __VA_ARGS__)
#define Shape_w0_w92_bA4_at_w92(b) ((gaddr)(b) + 0x92u)
#define Shape_w0_w92_bA4_get_w92(b) rd_s16(Shape_w0_w92_bA4_at_w92(b))
#define Shape_w0_w92_bA4_set_w92(b, ...) wr_s16(Shape_w0_w92_bA4_at_w92(b), __VA_ARGS__)
#define Shape_w0_w92_bA4_at_bA4(b) ((gaddr)(b) + 0xA4u)
#define Shape_w0_w92_bA4_get_bA4(b) rd_u8(Shape_w0_w92_bA4_at_bA4(b))
#define Shape_w0_w92_bA4_set_bA4(b, ...) wr_u8(Shape_w0_w92_bA4_at_bA4(b), __VA_ARGS__)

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
#define Shape_b12_w38_at_b12(b) ((gaddr)(b) + 0x12u)
#define Shape_b12_w38_get_b12(b) rd_u8(Shape_b12_w38_at_b12(b))
#define Shape_b12_w38_set_b12(b, ...) wr_u8(Shape_b12_w38_at_b12(b), __VA_ARGS__)
#define Shape_b12_w38_at_w38(b) ((gaddr)(b) + 0x38u)
#define Shape_b12_w38_get_w38(b) rd_u16(Shape_b12_w38_at_w38(b))
#define Shape_b12_w38_set_w38(b, ...) wr_u16(Shape_b12_w38_at_w38(b), __VA_ARGS__)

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
#define Shape_b3_b5_w26_and_6_more_e2fded_at_b3(b) ((gaddr)(b) + 0x03u)
#define Shape_b3_b5_w26_and_6_more_e2fded_get_b3(b) rd_u8(Shape_b3_b5_w26_and_6_more_e2fded_at_b3(b))
#define Shape_b3_b5_w26_and_6_more_e2fded_set_b3(b, ...) wr_u8(Shape_b3_b5_w26_and_6_more_e2fded_at_b3(b), __VA_ARGS__)
#define Shape_b3_b5_w26_and_6_more_e2fded_at_b5(b) ((gaddr)(b) + 0x05u)
#define Shape_b3_b5_w26_and_6_more_e2fded_get_b5(b) rd_u8(Shape_b3_b5_w26_and_6_more_e2fded_at_b5(b))
#define Shape_b3_b5_w26_and_6_more_e2fded_set_b5(b, ...) wr_u8(Shape_b3_b5_w26_and_6_more_e2fded_at_b5(b), __VA_ARGS__)
#define Shape_b3_b5_w26_and_6_more_e2fded_at_w26(b) ((gaddr)(b) + 0x26u)
#define Shape_b3_b5_w26_and_6_more_e2fded_get_w26(b) rd_u16(Shape_b3_b5_w26_and_6_more_e2fded_at_w26(b))
#define Shape_b3_b5_w26_and_6_more_e2fded_set_w26(b, ...) wr_u16(Shape_b3_b5_w26_and_6_more_e2fded_at_w26(b), __VA_ARGS__)
#define Shape_b3_b5_w26_and_6_more_e2fded_at_l50(b) ((gaddr)(b) + 0x50u)
#define Shape_b3_b5_w26_and_6_more_e2fded_get_l50(b) rd_u32(Shape_b3_b5_w26_and_6_more_e2fded_at_l50(b))
#define Shape_b3_b5_w26_and_6_more_e2fded_set_l50(b, ...) wr_u32(Shape_b3_b5_w26_and_6_more_e2fded_at_l50(b), __VA_ARGS__)
#define Shape_b3_b5_w26_and_6_more_e2fded_at_w54(b) ((gaddr)(b) + 0x54u)
#define Shape_b3_b5_w26_and_6_more_e2fded_get_w54(b) rd_u16(Shape_b3_b5_w26_and_6_more_e2fded_at_w54(b))
#define Shape_b3_b5_w26_and_6_more_e2fded_set_w54(b, ...) wr_u16(Shape_b3_b5_w26_and_6_more_e2fded_at_w54(b), __VA_ARGS__)
#define Shape_b3_b5_w26_and_6_more_e2fded_at_l56(b) ((gaddr)(b) + 0x56u)
#define Shape_b3_b5_w26_and_6_more_e2fded_get_l56(b) rd_u32(Shape_b3_b5_w26_and_6_more_e2fded_at_l56(b))
#define Shape_b3_b5_w26_and_6_more_e2fded_set_l56(b, ...) wr_u32(Shape_b3_b5_w26_and_6_more_e2fded_at_l56(b), __VA_ARGS__)
#define Shape_b3_b5_w26_and_6_more_e2fded_at_w5A(b) ((gaddr)(b) + 0x5Au)
#define Shape_b3_b5_w26_and_6_more_e2fded_get_w5A(b) rd_u16(Shape_b3_b5_w26_and_6_more_e2fded_at_w5A(b))
#define Shape_b3_b5_w26_and_6_more_e2fded_set_w5A(b, ...) wr_u16(Shape_b3_b5_w26_and_6_more_e2fded_at_w5A(b), __VA_ARGS__)
#define Shape_b3_b5_w26_and_6_more_e2fded_at_b62(b) ((gaddr)(b) + 0x62u)
#define Shape_b3_b5_w26_and_6_more_e2fded_get_b62(b) rd_u8(Shape_b3_b5_w26_and_6_more_e2fded_at_b62(b))
#define Shape_b3_b5_w26_and_6_more_e2fded_set_b62(b, ...) wr_u8(Shape_b3_b5_w26_and_6_more_e2fded_at_b62(b), __VA_ARGS__)
#define Shape_b3_b5_w26_and_6_more_e2fded_at_w66(b) ((gaddr)(b) + 0x66u)
#define Shape_b3_b5_w26_and_6_more_e2fded_get_w66(b) rd_u16(Shape_b3_b5_w26_and_6_more_e2fded_at_w66(b))
#define Shape_b3_b5_w26_and_6_more_e2fded_set_w66(b, ...) wr_u16(Shape_b3_b5_w26_and_6_more_e2fded_at_w66(b), __VA_ARGS__)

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
#define Shape_b1_l14_b62_w6E_at_b1(b) ((gaddr)(b) + 0x01u)
#define Shape_b1_l14_b62_w6E_get_b1(b) rd_u8(Shape_b1_l14_b62_w6E_at_b1(b))
#define Shape_b1_l14_b62_w6E_set_b1(b, ...) wr_u8(Shape_b1_l14_b62_w6E_at_b1(b), __VA_ARGS__)
#define Shape_b1_l14_b62_w6E_at_l14(b) ((gaddr)(b) + 0x14u)
#define Shape_b1_l14_b62_w6E_get_l14(b) rd_u32(Shape_b1_l14_b62_w6E_at_l14(b))
#define Shape_b1_l14_b62_w6E_set_l14(b, ...) wr_u32(Shape_b1_l14_b62_w6E_at_l14(b), __VA_ARGS__)
#define Shape_b1_l14_b62_w6E_at_b62(b) ((gaddr)(b) + 0x62u)
#define Shape_b1_l14_b62_w6E_get_b62(b) rd_u8(Shape_b1_l14_b62_w6E_at_b62(b))
#define Shape_b1_l14_b62_w6E_set_b62(b, ...) wr_u8(Shape_b1_l14_b62_w6E_at_b62(b), __VA_ARGS__)
#define Shape_b1_l14_b62_w6E_at_w6E(b) ((gaddr)(b) + 0x6Eu)
#define Shape_b1_l14_b62_w6E_get_w6E(b) rd_u16(Shape_b1_l14_b62_w6E_at_w6E(b))
#define Shape_b1_l14_b62_w6E_set_w6E(b, ...) wr_u16(Shape_b1_l14_b62_w6E_at_w6E(b), __VA_ARGS__)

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
#define Shape_l14_l1C_at_l14(b) ((gaddr)(b) + 0x14u)
#define Shape_l14_l1C_get_l14(b) rd_u32(Shape_l14_l1C_at_l14(b))
#define Shape_l14_l1C_set_l14(b, ...) wr_u32(Shape_l14_l1C_at_l14(b), __VA_ARGS__)
#define Shape_l14_l1C_at_l1C(b) ((gaddr)(b) + 0x1Cu)
#define Shape_l14_l1C_get_l1C(b) rd_u32(Shape_l14_l1C_at_l1C(b))
#define Shape_l14_l1C_set_l1C(b, ...) wr_u32(Shape_l14_l1C_at_l1C(b), __VA_ARGS__)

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
#define Shape_w0_b12_w14_at_w0(b) ((gaddr)(b))
#define Shape_w0_b12_w14_get_w0(b) rd_u16(Shape_w0_b12_w14_at_w0(b))
#define Shape_w0_b12_w14_set_w0(b, ...) wr_u16(Shape_w0_b12_w14_at_w0(b), __VA_ARGS__)
#define Shape_w0_b12_w14_at_b12(b) ((gaddr)(b) + 0x12u)
#define Shape_w0_b12_w14_get_b12(b) rd_u8(Shape_w0_b12_w14_at_b12(b))
#define Shape_w0_b12_w14_set_b12(b, ...) wr_u8(Shape_w0_b12_w14_at_b12(b), __VA_ARGS__)
#define Shape_w0_b12_w14_at_w14(b) ((gaddr)(b) + 0x14u)
#define Shape_w0_b12_w14_get_w14(b) rd_s16(Shape_w0_b12_w14_at_w14(b))
#define Shape_w0_b12_w14_set_w14(b, ...) wr_s16(Shape_w0_b12_w14_at_w14(b), __VA_ARGS__)

#endif
