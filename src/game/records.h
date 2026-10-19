#ifndef FA18_GAME_RECORDS_H
#define FA18_GAME_RECORDS_H

/* Layouts shared by several subsystems (see record.h for how they are read). */

#include "game/record.h"

/* A signed 16-bit point; vertex tables are arrays of these. */
typedef struct GAME_PACKED Point3 {
    union GAME_PACKED {
        uint32_t f00l;
        struct GAME_PACKED {
            int16_t x;
            int16_t y;
        } s00;
    } u00; /* +00 */
    int16_t z; /* +04 */
} Point3;
GAME_RECORD_SIZE(Point3, 0x06);
GAME_FIELD_AT(Point3, f00l, u00.f00l, 0x00);
GAME_FIELD_AT(Point3, x, u00.s00.x, 0x00);
GAME_FIELD_AT(Point3, y, u00.s00.y, 0x02);
GAME_FIELD_AT(Point3, z, z, 0x04);
#define Point3_at_f00l(b) ((gaddr)(b))
#define Point3_get_f00l(b) rd_u32(Point3_at_f00l(b))
#define Point3_set_f00l(b, ...) wr_u32(Point3_at_f00l(b), __VA_ARGS__)
#define Point3_at_x(b) ((gaddr)(b))
#define Point3_get_x(b) rd_s16(Point3_at_x(b))
#define Point3_set_x(b, ...) wr_s16(Point3_at_x(b), __VA_ARGS__)
#define Point3_at_y(b) ((gaddr)(b) + 0x02u)
#define Point3_get_y(b) rd_s16(Point3_at_y(b))
#define Point3_set_y(b, ...) wr_s16(Point3_at_y(b), __VA_ARGS__)
#define Point3_at_z(b) ((gaddr)(b) + 0x04u)
#define Point3_get_z(b) rd_s16(Point3_at_z(b))
#define Point3_set_z(b, ...) wr_s16(Point3_at_z(b), __VA_ARGS__)

/* A control record (CONTROL_RECORD_BYTES). The 32-byte workspace records
 * share its prefix up to +$10 (cell, fraction and height fields), which is
 * why one layout serves both there. Fields without a documented use keep
 * their offset as name. */
typedef struct GAME_PACKED ControlRecord {
    union GAME_PACKED {
        uint32_t f00l;
        struct GAME_PACKED {
            union GAME_PACKED {
                uint16_t head;
                struct GAME_PACKED {
                    uint8_t f00b;
                    uint8_t flags;
                } s00;
            } u00;
            union GAME_PACKED {
                uint16_t f02w;
                struct GAME_PACKED {
                    uint8_t f02b;
                    uint8_t f03;
                } s02;
            } u02;
        } s00;
    } u00; /* +00 */
    union GAME_PACKED {
        uint32_t f04l;
        struct GAME_PACKED {
            union GAME_PACKED {
                uint16_t f04w;
                struct GAME_PACKED {
                    uint8_t state;
                    uint8_t kind;
                } s04;
            } u04;
            union GAME_PACKED {
                uint32_t f06l;
                struct GAME_PACKED {
                    union GAME_PACKED {
                        uint16_t cell_x;
                        struct GAME_PACKED {
                            uint8_t unknown_06[1];
                            uint8_t f07;
                        } s06;
                    } u06;
                    union GAME_PACKED {
                        uint16_t cell_z;
                        struct GAME_PACKED {
                            uint8_t unknown_08[1];
                            uint8_t f09;
                        } s08;
                    } u08;
                } s06;
            } u06;
        } s04;
    } u04; /* +04 */
    union GAME_PACKED {
        uint32_t f0Al;
        struct GAME_PACKED {
            uint8_t f0Ab;
            uint8_t f0B;
            int16_t x_fraction;
        } s0A;
    } u0A; /* +0A */
    int16_t z_fraction; /* +0E */
    int32_t height; /* +10 */
    union GAME_PACKED {
        uint32_t position_x;
        struct GAME_PACKED {
            uint8_t unknown_14[2];
            uint16_t f16;
        } s14;
    } u14; /* +14 */
    int32_t position_y; /* +18 */
    uint32_t position_z; /* +1C */
    uint8_t status; /* +20 */
    uint8_t f21; /* +21 */
    int16_t f22; /* +22 */
    uint16_t f24; /* +24 */
    uint16_t f26; /* +26 */
    uint8_t f28; /* +28 */
    uint8_t f29; /* +29 */
    uint8_t f2A; /* +2A */
    uint8_t f2B; /* +2B */
    union GAME_PACKED {
        uint32_t view_pair_ab;
        struct GAME_PACKED {
            uint16_t view_a;
            uint16_t view_b;
        } s2C;
    } u2C; /* +2C */
    union GAME_PACKED {
        uint32_t view_pair_cd;
        struct GAME_PACKED {
            uint16_t view_c;
            uint16_t view_d;
        } s30;
    } u30; /* +30 */
    uint32_t view_e; /* +34 */
    uint8_t view_link; /* +38 */
    uint8_t f39; /* +39 */
    uint8_t f3A; /* +3A */
    uint8_t unknown_3B[1];
    uint8_t f3C; /* +3C */
    uint8_t f3D; /* +3D */
    int32_t f3E; /* +3E */
    uint32_t f42; /* +42 */
    uint32_t f46; /* +46 */
    int16_t f4A; /* +4A */
    uint16_t f4C; /* +4C */
    uint16_t f4E; /* +4E */
    union GAME_PACKED {
        uint32_t pending_long;
        struct GAME_PACKED {
            uint16_t pending;
            uint16_t f52;
        } s50;
    } u50; /* +50 */
    int16_t pending_sign; /* +54 */
    union GAME_PACKED {
        uint32_t f56l;
        struct GAME_PACKED {
            uint16_t f56w;
            int16_t f58;
        } s56;
    } u56; /* +56 */
    uint16_t f5A; /* +5A */
    uint8_t unknown_5C[1];
    uint8_t zone; /* +5D */
    uint8_t f5E; /* +5E */
    uint8_t f5F; /* +5F */
    uint16_t f60; /* +60 */
    uint8_t f62; /* +62 */
    uint8_t f63; /* +63 */
    uint8_t f64; /* +64 */
    uint8_t controls; /* +65 */
    union GAME_PACKED {
        uint32_t f66l;
        struct GAME_PACKED {
            uint16_t f66w;
            uint16_t f68;
        } s66;
    } u66; /* +66 */
    uint16_t f6A; /* +6A */
    uint16_t f6C; /* +6C */
    uint16_t f6E; /* +6E */
    uint8_t f70; /* +70 */
    uint8_t f71; /* +71 */
    uint32_t f72; /* +72 */
    uint16_t f76; /* +76 */
    uint16_t f78; /* +78 */
    uint8_t f7A; /* +7A */
    uint8_t f7B; /* +7B */
    uint8_t f7C; /* +7C */
    uint8_t detail_shift; /* +7D */
    int16_t f7E; /* +7E */
    int16_t f80; /* +80 */
    uint8_t unknown_82[16];
    int16_t f92; /* +92 */
    uint16_t f94; /* +94 */
    int16_t f96; /* +96 */
    int16_t f98; /* +98 */
    uint16_t f9A; /* +9A */
    int16_t f9C; /* +9C */
    uint16_t f9E; /* +9E */
    uint16_t fA0; /* +A0 */
    int16_t fA2; /* +A2 */
    uint8_t unknown_A4[20];
    uint16_t fB8; /* +B8 */
    uint8_t unknown_BA[326];
} ControlRecord;
GAME_RECORD_SIZE(ControlRecord, 0x200);
GAME_FIELD_AT(ControlRecord, f00b, u00.s00.u00.s00.f00b, 0x00);
GAME_FIELD_AT(ControlRecord, f00l, u00.f00l, 0x00);
GAME_FIELD_AT(ControlRecord, head, u00.s00.u00.head, 0x00);
GAME_FIELD_AT(ControlRecord, flags, u00.s00.u00.s00.flags, 0x01);
GAME_FIELD_AT(ControlRecord, f02b, u00.s00.u02.s02.f02b, 0x02);
GAME_FIELD_AT(ControlRecord, f02w, u00.s00.u02.f02w, 0x02);
GAME_FIELD_AT(ControlRecord, f03, u00.s00.u02.s02.f03, 0x03);
GAME_FIELD_AT(ControlRecord, f04l, u04.f04l, 0x04);
GAME_FIELD_AT(ControlRecord, f04w, u04.s04.u04.f04w, 0x04);
GAME_FIELD_AT(ControlRecord, state, u04.s04.u04.s04.state, 0x04);
GAME_FIELD_AT(ControlRecord, kind, u04.s04.u04.s04.kind, 0x05);
GAME_FIELD_AT(ControlRecord, cell_x, u04.s04.u06.s06.u06.cell_x, 0x06);
GAME_FIELD_AT(ControlRecord, f06l, u04.s04.u06.f06l, 0x06);
GAME_FIELD_AT(ControlRecord, f07, u04.s04.u06.s06.u06.s06.f07, 0x07);
GAME_FIELD_AT(ControlRecord, cell_z, u04.s04.u06.s06.u08.cell_z, 0x08);
GAME_FIELD_AT(ControlRecord, f09, u04.s04.u06.s06.u08.s08.f09, 0x09);
GAME_FIELD_AT(ControlRecord, f0Ab, u0A.s0A.f0Ab, 0x0A);
GAME_FIELD_AT(ControlRecord, f0Al, u0A.f0Al, 0x0A);
GAME_FIELD_AT(ControlRecord, f0B, u0A.s0A.f0B, 0x0B);
GAME_FIELD_AT(ControlRecord, x_fraction, u0A.s0A.x_fraction, 0x0C);
GAME_FIELD_AT(ControlRecord, z_fraction, z_fraction, 0x0E);
GAME_FIELD_AT(ControlRecord, height, height, 0x10);
GAME_FIELD_AT(ControlRecord, position_x, u14.position_x, 0x14);
GAME_FIELD_AT(ControlRecord, f16, u14.s14.f16, 0x16);
GAME_FIELD_AT(ControlRecord, position_y, position_y, 0x18);
GAME_FIELD_AT(ControlRecord, position_z, position_z, 0x1C);
GAME_FIELD_AT(ControlRecord, status, status, 0x20);
GAME_FIELD_AT(ControlRecord, f21, f21, 0x21);
GAME_FIELD_AT(ControlRecord, f22, f22, 0x22);
GAME_FIELD_AT(ControlRecord, f24, f24, 0x24);
GAME_FIELD_AT(ControlRecord, f26, f26, 0x26);
GAME_FIELD_AT(ControlRecord, f28, f28, 0x28);
GAME_FIELD_AT(ControlRecord, f29, f29, 0x29);
GAME_FIELD_AT(ControlRecord, f2A, f2A, 0x2A);
GAME_FIELD_AT(ControlRecord, f2B, f2B, 0x2B);
GAME_FIELD_AT(ControlRecord, view_a, u2C.s2C.view_a, 0x2C);
GAME_FIELD_AT(ControlRecord, view_pair_ab, u2C.view_pair_ab, 0x2C);
GAME_FIELD_AT(ControlRecord, view_b, u2C.s2C.view_b, 0x2E);
GAME_FIELD_AT(ControlRecord, view_c, u30.s30.view_c, 0x30);
GAME_FIELD_AT(ControlRecord, view_pair_cd, u30.view_pair_cd, 0x30);
GAME_FIELD_AT(ControlRecord, view_d, u30.s30.view_d, 0x32);
GAME_FIELD_AT(ControlRecord, view_e, view_e, 0x34);
GAME_FIELD_AT(ControlRecord, view_link, view_link, 0x38);
GAME_FIELD_AT(ControlRecord, f39, f39, 0x39);
GAME_FIELD_AT(ControlRecord, f3A, f3A, 0x3A);
GAME_FIELD_AT(ControlRecord, f3C, f3C, 0x3C);
GAME_FIELD_AT(ControlRecord, f3D, f3D, 0x3D);
GAME_FIELD_AT(ControlRecord, f3E, f3E, 0x3E);
GAME_FIELD_AT(ControlRecord, f42, f42, 0x42);
GAME_FIELD_AT(ControlRecord, f46, f46, 0x46);
GAME_FIELD_AT(ControlRecord, f4A, f4A, 0x4A);
GAME_FIELD_AT(ControlRecord, f4C, f4C, 0x4C);
GAME_FIELD_AT(ControlRecord, f4E, f4E, 0x4E);
GAME_FIELD_AT(ControlRecord, pending, u50.s50.pending, 0x50);
GAME_FIELD_AT(ControlRecord, pending_long, u50.pending_long, 0x50);
GAME_FIELD_AT(ControlRecord, f52, u50.s50.f52, 0x52);
GAME_FIELD_AT(ControlRecord, pending_sign, pending_sign, 0x54);
GAME_FIELD_AT(ControlRecord, f56l, u56.f56l, 0x56);
GAME_FIELD_AT(ControlRecord, f56w, u56.s56.f56w, 0x56);
GAME_FIELD_AT(ControlRecord, f58, u56.s56.f58, 0x58);
GAME_FIELD_AT(ControlRecord, f5A, f5A, 0x5A);
GAME_FIELD_AT(ControlRecord, zone, zone, 0x5D);
GAME_FIELD_AT(ControlRecord, f5E, f5E, 0x5E);
GAME_FIELD_AT(ControlRecord, f5F, f5F, 0x5F);
GAME_FIELD_AT(ControlRecord, f60, f60, 0x60);
GAME_FIELD_AT(ControlRecord, f62, f62, 0x62);
GAME_FIELD_AT(ControlRecord, f63, f63, 0x63);
GAME_FIELD_AT(ControlRecord, f64, f64, 0x64);
GAME_FIELD_AT(ControlRecord, controls, controls, 0x65);
GAME_FIELD_AT(ControlRecord, f66l, u66.f66l, 0x66);
GAME_FIELD_AT(ControlRecord, f66w, u66.s66.f66w, 0x66);
GAME_FIELD_AT(ControlRecord, f68, u66.s66.f68, 0x68);
GAME_FIELD_AT(ControlRecord, f6A, f6A, 0x6A);
GAME_FIELD_AT(ControlRecord, f6C, f6C, 0x6C);
GAME_FIELD_AT(ControlRecord, f6E, f6E, 0x6E);
GAME_FIELD_AT(ControlRecord, f70, f70, 0x70);
GAME_FIELD_AT(ControlRecord, f71, f71, 0x71);
GAME_FIELD_AT(ControlRecord, f72, f72, 0x72);
GAME_FIELD_AT(ControlRecord, f76, f76, 0x76);
GAME_FIELD_AT(ControlRecord, f78, f78, 0x78);
GAME_FIELD_AT(ControlRecord, f7A, f7A, 0x7A);
GAME_FIELD_AT(ControlRecord, f7B, f7B, 0x7B);
GAME_FIELD_AT(ControlRecord, f7C, f7C, 0x7C);
GAME_FIELD_AT(ControlRecord, detail_shift, detail_shift, 0x7D);
GAME_FIELD_AT(ControlRecord, f7E, f7E, 0x7E);
GAME_FIELD_AT(ControlRecord, f80, f80, 0x80);
GAME_FIELD_AT(ControlRecord, f92, f92, 0x92);
GAME_FIELD_AT(ControlRecord, f94, f94, 0x94);
GAME_FIELD_AT(ControlRecord, f96, f96, 0x96);
GAME_FIELD_AT(ControlRecord, f98, f98, 0x98);
GAME_FIELD_AT(ControlRecord, f9A, f9A, 0x9A);
GAME_FIELD_AT(ControlRecord, f9C, f9C, 0x9C);
GAME_FIELD_AT(ControlRecord, f9E, f9E, 0x9E);
GAME_FIELD_AT(ControlRecord, fA0, fA0, 0xA0);
GAME_FIELD_AT(ControlRecord, fA2, fA2, 0xA2);
GAME_FIELD_AT(ControlRecord, fB8, fB8, 0xB8);
#define ControlRecord_at_f00b(b) ((gaddr)(b))
#define ControlRecord_get_f00b(b) rd_u8(ControlRecord_at_f00b(b))
#define ControlRecord_set_f00b(b, ...) wr_u8(ControlRecord_at_f00b(b), __VA_ARGS__)
#define ControlRecord_at_f00l(b) ((gaddr)(b))
#define ControlRecord_get_f00l(b) rd_u32(ControlRecord_at_f00l(b))
#define ControlRecord_set_f00l(b, ...) wr_u32(ControlRecord_at_f00l(b), __VA_ARGS__)
#define ControlRecord_at_head(b) ((gaddr)(b))
#define ControlRecord_get_head(b) rd_u16(ControlRecord_at_head(b))
#define ControlRecord_set_head(b, ...) wr_u16(ControlRecord_at_head(b), __VA_ARGS__)
#define ControlRecord_at_flags(b) ((gaddr)(b) + 0x01u)
#define ControlRecord_get_flags(b) rd_u8(ControlRecord_at_flags(b))
#define ControlRecord_set_flags(b, ...) wr_u8(ControlRecord_at_flags(b), __VA_ARGS__)
#define ControlRecord_at_f02b(b) ((gaddr)(b) + 0x02u)
#define ControlRecord_get_f02b(b) rd_u8(ControlRecord_at_f02b(b))
#define ControlRecord_set_f02b(b, ...) wr_u8(ControlRecord_at_f02b(b), __VA_ARGS__)
#define ControlRecord_at_f02w(b) ((gaddr)(b) + 0x02u)
#define ControlRecord_get_f02w(b) rd_u16(ControlRecord_at_f02w(b))
#define ControlRecord_set_f02w(b, ...) wr_u16(ControlRecord_at_f02w(b), __VA_ARGS__)
#define ControlRecord_at_f03(b) ((gaddr)(b) + 0x03u)
#define ControlRecord_get_f03(b) rd_u8(ControlRecord_at_f03(b))
#define ControlRecord_set_f03(b, ...) wr_u8(ControlRecord_at_f03(b), __VA_ARGS__)
#define ControlRecord_at_f04l(b) ((gaddr)(b) + 0x04u)
#define ControlRecord_get_f04l(b) rd_u32(ControlRecord_at_f04l(b))
#define ControlRecord_set_f04l(b, ...) wr_u32(ControlRecord_at_f04l(b), __VA_ARGS__)
#define ControlRecord_at_f04w(b) ((gaddr)(b) + 0x04u)
#define ControlRecord_get_f04w(b) rd_u16(ControlRecord_at_f04w(b))
#define ControlRecord_set_f04w(b, ...) wr_u16(ControlRecord_at_f04w(b), __VA_ARGS__)
#define ControlRecord_at_state(b) ((gaddr)(b) + 0x04u)
#define ControlRecord_get_state(b) rd_u8(ControlRecord_at_state(b))
#define ControlRecord_set_state(b, ...) wr_u8(ControlRecord_at_state(b), __VA_ARGS__)
#define ControlRecord_at_kind(b) ((gaddr)(b) + 0x05u)
#define ControlRecord_get_kind(b) rd_u8(ControlRecord_at_kind(b))
#define ControlRecord_set_kind(b, ...) wr_u8(ControlRecord_at_kind(b), __VA_ARGS__)
#define ControlRecord_at_cell_x(b) ((gaddr)(b) + 0x06u)
#define ControlRecord_get_cell_x(b) rd_u16(ControlRecord_at_cell_x(b))
#define ControlRecord_set_cell_x(b, ...) wr_u16(ControlRecord_at_cell_x(b), __VA_ARGS__)
#define ControlRecord_at_f06l(b) ((gaddr)(b) + 0x06u)
#define ControlRecord_get_f06l(b) rd_u32(ControlRecord_at_f06l(b))
#define ControlRecord_set_f06l(b, ...) wr_u32(ControlRecord_at_f06l(b), __VA_ARGS__)
#define ControlRecord_at_f07(b) ((gaddr)(b) + 0x07u)
#define ControlRecord_get_f07(b) rd_u8(ControlRecord_at_f07(b))
#define ControlRecord_set_f07(b, ...) wr_u8(ControlRecord_at_f07(b), __VA_ARGS__)
#define ControlRecord_at_cell_z(b) ((gaddr)(b) + 0x08u)
#define ControlRecord_get_cell_z(b) rd_u16(ControlRecord_at_cell_z(b))
#define ControlRecord_set_cell_z(b, ...) wr_u16(ControlRecord_at_cell_z(b), __VA_ARGS__)
#define ControlRecord_at_f09(b) ((gaddr)(b) + 0x09u)
#define ControlRecord_get_f09(b) rd_u8(ControlRecord_at_f09(b))
#define ControlRecord_set_f09(b, ...) wr_u8(ControlRecord_at_f09(b), __VA_ARGS__)
#define ControlRecord_at_f0Ab(b) ((gaddr)(b) + 0x0Au)
#define ControlRecord_get_f0Ab(b) rd_u8(ControlRecord_at_f0Ab(b))
#define ControlRecord_set_f0Ab(b, ...) wr_u8(ControlRecord_at_f0Ab(b), __VA_ARGS__)
#define ControlRecord_at_f0Al(b) ((gaddr)(b) + 0x0Au)
#define ControlRecord_get_f0Al(b) rd_u32(ControlRecord_at_f0Al(b))
#define ControlRecord_set_f0Al(b, ...) wr_u32(ControlRecord_at_f0Al(b), __VA_ARGS__)
#define ControlRecord_at_f0B(b) ((gaddr)(b) + 0x0Bu)
#define ControlRecord_get_f0B(b) rd_u8(ControlRecord_at_f0B(b))
#define ControlRecord_set_f0B(b, ...) wr_u8(ControlRecord_at_f0B(b), __VA_ARGS__)
#define ControlRecord_at_x_fraction(b) ((gaddr)(b) + 0x0Cu)
#define ControlRecord_get_x_fraction(b) rd_s16(ControlRecord_at_x_fraction(b))
#define ControlRecord_set_x_fraction(b, ...) wr_s16(ControlRecord_at_x_fraction(b), __VA_ARGS__)
#define ControlRecord_at_z_fraction(b) ((gaddr)(b) + 0x0Eu)
#define ControlRecord_get_z_fraction(b) rd_s16(ControlRecord_at_z_fraction(b))
#define ControlRecord_set_z_fraction(b, ...) wr_s16(ControlRecord_at_z_fraction(b), __VA_ARGS__)
#define ControlRecord_at_height(b) ((gaddr)(b) + 0x10u)
#define ControlRecord_get_height(b) rd_s32(ControlRecord_at_height(b))
#define ControlRecord_set_height(b, ...) wr_s32(ControlRecord_at_height(b), __VA_ARGS__)
#define ControlRecord_at_position_x(b) ((gaddr)(b) + 0x14u)
#define ControlRecord_get_position_x(b) rd_u32(ControlRecord_at_position_x(b))
#define ControlRecord_set_position_x(b, ...) wr_u32(ControlRecord_at_position_x(b), __VA_ARGS__)
#define ControlRecord_at_f16(b) ((gaddr)(b) + 0x16u)
#define ControlRecord_get_f16(b) rd_u16(ControlRecord_at_f16(b))
#define ControlRecord_set_f16(b, ...) wr_u16(ControlRecord_at_f16(b), __VA_ARGS__)
#define ControlRecord_at_position_y(b) ((gaddr)(b) + 0x18u)
#define ControlRecord_get_position_y(b) rd_s32(ControlRecord_at_position_y(b))
#define ControlRecord_set_position_y(b, ...) wr_s32(ControlRecord_at_position_y(b), __VA_ARGS__)
#define ControlRecord_at_position_z(b) ((gaddr)(b) + 0x1Cu)
#define ControlRecord_get_position_z(b) rd_u32(ControlRecord_at_position_z(b))
#define ControlRecord_set_position_z(b, ...) wr_u32(ControlRecord_at_position_z(b), __VA_ARGS__)
#define ControlRecord_at_status(b) ((gaddr)(b) + 0x20u)
#define ControlRecord_get_status(b) rd_u8(ControlRecord_at_status(b))
#define ControlRecord_set_status(b, ...) wr_u8(ControlRecord_at_status(b), __VA_ARGS__)
#define ControlRecord_at_f21(b) ((gaddr)(b) + 0x21u)
#define ControlRecord_get_f21(b) rd_u8(ControlRecord_at_f21(b))
#define ControlRecord_set_f21(b, ...) wr_u8(ControlRecord_at_f21(b), __VA_ARGS__)
#define ControlRecord_at_f22(b) ((gaddr)(b) + 0x22u)
#define ControlRecord_get_f22(b) rd_s16(ControlRecord_at_f22(b))
#define ControlRecord_set_f22(b, ...) wr_s16(ControlRecord_at_f22(b), __VA_ARGS__)
#define ControlRecord_at_f24(b) ((gaddr)(b) + 0x24u)
#define ControlRecord_get_f24(b) rd_u16(ControlRecord_at_f24(b))
#define ControlRecord_set_f24(b, ...) wr_u16(ControlRecord_at_f24(b), __VA_ARGS__)
#define ControlRecord_at_f26(b) ((gaddr)(b) + 0x26u)
#define ControlRecord_get_f26(b) rd_u16(ControlRecord_at_f26(b))
#define ControlRecord_set_f26(b, ...) wr_u16(ControlRecord_at_f26(b), __VA_ARGS__)
#define ControlRecord_at_f28(b) ((gaddr)(b) + 0x28u)
#define ControlRecord_get_f28(b) rd_u8(ControlRecord_at_f28(b))
#define ControlRecord_set_f28(b, ...) wr_u8(ControlRecord_at_f28(b), __VA_ARGS__)
#define ControlRecord_at_f29(b) ((gaddr)(b) + 0x29u)
#define ControlRecord_get_f29(b) rd_u8(ControlRecord_at_f29(b))
#define ControlRecord_set_f29(b, ...) wr_u8(ControlRecord_at_f29(b), __VA_ARGS__)
#define ControlRecord_at_f2A(b) ((gaddr)(b) + 0x2Au)
#define ControlRecord_get_f2A(b) rd_u8(ControlRecord_at_f2A(b))
#define ControlRecord_set_f2A(b, ...) wr_u8(ControlRecord_at_f2A(b), __VA_ARGS__)
#define ControlRecord_at_f2B(b) ((gaddr)(b) + 0x2Bu)
#define ControlRecord_get_f2B(b) rd_u8(ControlRecord_at_f2B(b))
#define ControlRecord_set_f2B(b, ...) wr_u8(ControlRecord_at_f2B(b), __VA_ARGS__)
#define ControlRecord_at_view_a(b) ((gaddr)(b) + 0x2Cu)
#define ControlRecord_get_view_a(b) rd_u16(ControlRecord_at_view_a(b))
#define ControlRecord_set_view_a(b, ...) wr_u16(ControlRecord_at_view_a(b), __VA_ARGS__)
#define ControlRecord_at_view_pair_ab(b) ((gaddr)(b) + 0x2Cu)
#define ControlRecord_get_view_pair_ab(b) rd_u32(ControlRecord_at_view_pair_ab(b))
#define ControlRecord_set_view_pair_ab(b, ...) wr_u32(ControlRecord_at_view_pair_ab(b), __VA_ARGS__)
#define ControlRecord_at_view_b(b) ((gaddr)(b) + 0x2Eu)
#define ControlRecord_get_view_b(b) rd_u16(ControlRecord_at_view_b(b))
#define ControlRecord_set_view_b(b, ...) wr_u16(ControlRecord_at_view_b(b), __VA_ARGS__)
#define ControlRecord_at_view_c(b) ((gaddr)(b) + 0x30u)
#define ControlRecord_get_view_c(b) rd_u16(ControlRecord_at_view_c(b))
#define ControlRecord_set_view_c(b, ...) wr_u16(ControlRecord_at_view_c(b), __VA_ARGS__)
#define ControlRecord_at_view_pair_cd(b) ((gaddr)(b) + 0x30u)
#define ControlRecord_get_view_pair_cd(b) rd_u32(ControlRecord_at_view_pair_cd(b))
#define ControlRecord_set_view_pair_cd(b, ...) wr_u32(ControlRecord_at_view_pair_cd(b), __VA_ARGS__)
#define ControlRecord_at_view_d(b) ((gaddr)(b) + 0x32u)
#define ControlRecord_get_view_d(b) rd_u16(ControlRecord_at_view_d(b))
#define ControlRecord_set_view_d(b, ...) wr_u16(ControlRecord_at_view_d(b), __VA_ARGS__)
#define ControlRecord_at_view_e(b) ((gaddr)(b) + 0x34u)
#define ControlRecord_get_view_e(b) rd_u32(ControlRecord_at_view_e(b))
#define ControlRecord_set_view_e(b, ...) wr_u32(ControlRecord_at_view_e(b), __VA_ARGS__)
#define ControlRecord_at_view_link(b) ((gaddr)(b) + 0x38u)
#define ControlRecord_get_view_link(b) rd_u8(ControlRecord_at_view_link(b))
#define ControlRecord_set_view_link(b, ...) wr_u8(ControlRecord_at_view_link(b), __VA_ARGS__)
#define ControlRecord_at_f39(b) ((gaddr)(b) + 0x39u)
#define ControlRecord_get_f39(b) rd_u8(ControlRecord_at_f39(b))
#define ControlRecord_set_f39(b, ...) wr_u8(ControlRecord_at_f39(b), __VA_ARGS__)
#define ControlRecord_at_f3A(b) ((gaddr)(b) + 0x3Au)
#define ControlRecord_get_f3A(b) rd_u8(ControlRecord_at_f3A(b))
#define ControlRecord_set_f3A(b, ...) wr_u8(ControlRecord_at_f3A(b), __VA_ARGS__)
#define ControlRecord_at_f3C(b) ((gaddr)(b) + 0x3Cu)
#define ControlRecord_get_f3C(b) rd_u8(ControlRecord_at_f3C(b))
#define ControlRecord_set_f3C(b, ...) wr_u8(ControlRecord_at_f3C(b), __VA_ARGS__)
#define ControlRecord_at_f3D(b) ((gaddr)(b) + 0x3Du)
#define ControlRecord_get_f3D(b) rd_u8(ControlRecord_at_f3D(b))
#define ControlRecord_set_f3D(b, ...) wr_u8(ControlRecord_at_f3D(b), __VA_ARGS__)
#define ControlRecord_at_f3E(b) ((gaddr)(b) + 0x3Eu)
#define ControlRecord_get_f3E(b) rd_s32(ControlRecord_at_f3E(b))
#define ControlRecord_set_f3E(b, ...) wr_s32(ControlRecord_at_f3E(b), __VA_ARGS__)
#define ControlRecord_at_f42(b) ((gaddr)(b) + 0x42u)
#define ControlRecord_get_f42(b) rd_u32(ControlRecord_at_f42(b))
#define ControlRecord_set_f42(b, ...) wr_u32(ControlRecord_at_f42(b), __VA_ARGS__)
#define ControlRecord_at_f46(b) ((gaddr)(b) + 0x46u)
#define ControlRecord_get_f46(b) rd_u32(ControlRecord_at_f46(b))
#define ControlRecord_set_f46(b, ...) wr_u32(ControlRecord_at_f46(b), __VA_ARGS__)
#define ControlRecord_at_f4A(b) ((gaddr)(b) + 0x4Au)
#define ControlRecord_get_f4A(b) rd_s16(ControlRecord_at_f4A(b))
#define ControlRecord_set_f4A(b, ...) wr_s16(ControlRecord_at_f4A(b), __VA_ARGS__)
#define ControlRecord_at_f4C(b) ((gaddr)(b) + 0x4Cu)
#define ControlRecord_get_f4C(b) rd_u16(ControlRecord_at_f4C(b))
#define ControlRecord_set_f4C(b, ...) wr_u16(ControlRecord_at_f4C(b), __VA_ARGS__)
#define ControlRecord_at_f4E(b) ((gaddr)(b) + 0x4Eu)
#define ControlRecord_get_f4E(b) rd_u16(ControlRecord_at_f4E(b))
#define ControlRecord_set_f4E(b, ...) wr_u16(ControlRecord_at_f4E(b), __VA_ARGS__)
#define ControlRecord_at_pending(b) ((gaddr)(b) + 0x50u)
#define ControlRecord_get_pending(b) rd_u16(ControlRecord_at_pending(b))
#define ControlRecord_set_pending(b, ...) wr_u16(ControlRecord_at_pending(b), __VA_ARGS__)
#define ControlRecord_at_pending_long(b) ((gaddr)(b) + 0x50u)
#define ControlRecord_get_pending_long(b) rd_u32(ControlRecord_at_pending_long(b))
#define ControlRecord_set_pending_long(b, ...) wr_u32(ControlRecord_at_pending_long(b), __VA_ARGS__)
#define ControlRecord_at_f52(b) ((gaddr)(b) + 0x52u)
#define ControlRecord_get_f52(b) rd_u16(ControlRecord_at_f52(b))
#define ControlRecord_set_f52(b, ...) wr_u16(ControlRecord_at_f52(b), __VA_ARGS__)
#define ControlRecord_at_pending_sign(b) ((gaddr)(b) + 0x54u)
#define ControlRecord_get_pending_sign(b) rd_s16(ControlRecord_at_pending_sign(b))
#define ControlRecord_set_pending_sign(b, ...) wr_s16(ControlRecord_at_pending_sign(b), __VA_ARGS__)
#define ControlRecord_at_f56l(b) ((gaddr)(b) + 0x56u)
#define ControlRecord_get_f56l(b) rd_u32(ControlRecord_at_f56l(b))
#define ControlRecord_set_f56l(b, ...) wr_u32(ControlRecord_at_f56l(b), __VA_ARGS__)
#define ControlRecord_at_f56w(b) ((gaddr)(b) + 0x56u)
#define ControlRecord_get_f56w(b) rd_u16(ControlRecord_at_f56w(b))
#define ControlRecord_set_f56w(b, ...) wr_u16(ControlRecord_at_f56w(b), __VA_ARGS__)
#define ControlRecord_at_f58(b) ((gaddr)(b) + 0x58u)
#define ControlRecord_get_f58(b) rd_s16(ControlRecord_at_f58(b))
#define ControlRecord_set_f58(b, ...) wr_s16(ControlRecord_at_f58(b), __VA_ARGS__)
#define ControlRecord_at_f5A(b) ((gaddr)(b) + 0x5Au)
#define ControlRecord_get_f5A(b) rd_u16(ControlRecord_at_f5A(b))
#define ControlRecord_set_f5A(b, ...) wr_u16(ControlRecord_at_f5A(b), __VA_ARGS__)
#define ControlRecord_at_zone(b) ((gaddr)(b) + 0x5Du)
#define ControlRecord_get_zone(b) rd_u8(ControlRecord_at_zone(b))
#define ControlRecord_set_zone(b, ...) wr_u8(ControlRecord_at_zone(b), __VA_ARGS__)
#define ControlRecord_at_f5E(b) ((gaddr)(b) + 0x5Eu)
#define ControlRecord_get_f5E(b) rd_u8(ControlRecord_at_f5E(b))
#define ControlRecord_set_f5E(b, ...) wr_u8(ControlRecord_at_f5E(b), __VA_ARGS__)
#define ControlRecord_at_f5F(b) ((gaddr)(b) + 0x5Fu)
#define ControlRecord_get_f5F(b) rd_u8(ControlRecord_at_f5F(b))
#define ControlRecord_set_f5F(b, ...) wr_u8(ControlRecord_at_f5F(b), __VA_ARGS__)
#define ControlRecord_at_f60(b) ((gaddr)(b) + 0x60u)
#define ControlRecord_get_f60(b) rd_u16(ControlRecord_at_f60(b))
#define ControlRecord_set_f60(b, ...) wr_u16(ControlRecord_at_f60(b), __VA_ARGS__)
#define ControlRecord_at_f62(b) ((gaddr)(b) + 0x62u)
#define ControlRecord_get_f62(b) rd_u8(ControlRecord_at_f62(b))
#define ControlRecord_set_f62(b, ...) wr_u8(ControlRecord_at_f62(b), __VA_ARGS__)
#define ControlRecord_at_f63(b) ((gaddr)(b) + 0x63u)
#define ControlRecord_get_f63(b) rd_u8(ControlRecord_at_f63(b))
#define ControlRecord_set_f63(b, ...) wr_u8(ControlRecord_at_f63(b), __VA_ARGS__)
#define ControlRecord_at_f64(b) ((gaddr)(b) + 0x64u)
#define ControlRecord_get_f64(b) rd_u8(ControlRecord_at_f64(b))
#define ControlRecord_set_f64(b, ...) wr_u8(ControlRecord_at_f64(b), __VA_ARGS__)
#define ControlRecord_at_controls(b) ((gaddr)(b) + 0x65u)
#define ControlRecord_get_controls(b) rd_u8(ControlRecord_at_controls(b))
#define ControlRecord_set_controls(b, ...) wr_u8(ControlRecord_at_controls(b), __VA_ARGS__)
#define ControlRecord_at_f66l(b) ((gaddr)(b) + 0x66u)
#define ControlRecord_get_f66l(b) rd_u32(ControlRecord_at_f66l(b))
#define ControlRecord_set_f66l(b, ...) wr_u32(ControlRecord_at_f66l(b), __VA_ARGS__)
#define ControlRecord_at_f66w(b) ((gaddr)(b) + 0x66u)
#define ControlRecord_get_f66w(b) rd_u16(ControlRecord_at_f66w(b))
#define ControlRecord_set_f66w(b, ...) wr_u16(ControlRecord_at_f66w(b), __VA_ARGS__)
#define ControlRecord_at_f68(b) ((gaddr)(b) + 0x68u)
#define ControlRecord_get_f68(b) rd_u16(ControlRecord_at_f68(b))
#define ControlRecord_set_f68(b, ...) wr_u16(ControlRecord_at_f68(b), __VA_ARGS__)
#define ControlRecord_at_f6A(b) ((gaddr)(b) + 0x6Au)
#define ControlRecord_get_f6A(b) rd_u16(ControlRecord_at_f6A(b))
#define ControlRecord_set_f6A(b, ...) wr_u16(ControlRecord_at_f6A(b), __VA_ARGS__)
#define ControlRecord_at_f6C(b) ((gaddr)(b) + 0x6Cu)
#define ControlRecord_get_f6C(b) rd_u16(ControlRecord_at_f6C(b))
#define ControlRecord_set_f6C(b, ...) wr_u16(ControlRecord_at_f6C(b), __VA_ARGS__)
#define ControlRecord_at_f6E(b) ((gaddr)(b) + 0x6Eu)
#define ControlRecord_get_f6E(b) rd_u16(ControlRecord_at_f6E(b))
#define ControlRecord_set_f6E(b, ...) wr_u16(ControlRecord_at_f6E(b), __VA_ARGS__)
#define ControlRecord_at_f70(b) ((gaddr)(b) + 0x70u)
#define ControlRecord_get_f70(b) rd_u8(ControlRecord_at_f70(b))
#define ControlRecord_set_f70(b, ...) wr_u8(ControlRecord_at_f70(b), __VA_ARGS__)
#define ControlRecord_at_f71(b) ((gaddr)(b) + 0x71u)
#define ControlRecord_get_f71(b) rd_u8(ControlRecord_at_f71(b))
#define ControlRecord_set_f71(b, ...) wr_u8(ControlRecord_at_f71(b), __VA_ARGS__)
#define ControlRecord_at_f72(b) ((gaddr)(b) + 0x72u)
#define ControlRecord_get_f72(b) rd_u32(ControlRecord_at_f72(b))
#define ControlRecord_set_f72(b, ...) wr_u32(ControlRecord_at_f72(b), __VA_ARGS__)
#define ControlRecord_at_f76(b) ((gaddr)(b) + 0x76u)
#define ControlRecord_get_f76(b) rd_u16(ControlRecord_at_f76(b))
#define ControlRecord_set_f76(b, ...) wr_u16(ControlRecord_at_f76(b), __VA_ARGS__)
#define ControlRecord_at_f78(b) ((gaddr)(b) + 0x78u)
#define ControlRecord_get_f78(b) rd_u16(ControlRecord_at_f78(b))
#define ControlRecord_set_f78(b, ...) wr_u16(ControlRecord_at_f78(b), __VA_ARGS__)
#define ControlRecord_at_f7A(b) ((gaddr)(b) + 0x7Au)
#define ControlRecord_get_f7A(b) rd_u8(ControlRecord_at_f7A(b))
#define ControlRecord_set_f7A(b, ...) wr_u8(ControlRecord_at_f7A(b), __VA_ARGS__)
#define ControlRecord_at_f7B(b) ((gaddr)(b) + 0x7Bu)
#define ControlRecord_get_f7B(b) rd_u8(ControlRecord_at_f7B(b))
#define ControlRecord_set_f7B(b, ...) wr_u8(ControlRecord_at_f7B(b), __VA_ARGS__)
#define ControlRecord_at_f7C(b) ((gaddr)(b) + 0x7Cu)
#define ControlRecord_get_f7C(b) rd_u8(ControlRecord_at_f7C(b))
#define ControlRecord_set_f7C(b, ...) wr_u8(ControlRecord_at_f7C(b), __VA_ARGS__)
#define ControlRecord_at_detail_shift(b) ((gaddr)(b) + 0x7Du)
#define ControlRecord_get_detail_shift(b) rd_u8(ControlRecord_at_detail_shift(b))
#define ControlRecord_set_detail_shift(b, ...) wr_u8(ControlRecord_at_detail_shift(b), __VA_ARGS__)
#define ControlRecord_at_f7E(b) ((gaddr)(b) + 0x7Eu)
#define ControlRecord_get_f7E(b) rd_s16(ControlRecord_at_f7E(b))
#define ControlRecord_set_f7E(b, ...) wr_s16(ControlRecord_at_f7E(b), __VA_ARGS__)
#define ControlRecord_at_f80(b) ((gaddr)(b) + 0x80u)
#define ControlRecord_get_f80(b) rd_s16(ControlRecord_at_f80(b))
#define ControlRecord_set_f80(b, ...) wr_s16(ControlRecord_at_f80(b), __VA_ARGS__)
#define ControlRecord_at_f92(b) ((gaddr)(b) + 0x92u)
#define ControlRecord_get_f92(b) rd_s16(ControlRecord_at_f92(b))
#define ControlRecord_set_f92(b, ...) wr_s16(ControlRecord_at_f92(b), __VA_ARGS__)
#define ControlRecord_at_f94(b) ((gaddr)(b) + 0x94u)
#define ControlRecord_get_f94(b) rd_u16(ControlRecord_at_f94(b))
#define ControlRecord_set_f94(b, ...) wr_u16(ControlRecord_at_f94(b), __VA_ARGS__)
#define ControlRecord_at_f96(b) ((gaddr)(b) + 0x96u)
#define ControlRecord_get_f96(b) rd_s16(ControlRecord_at_f96(b))
#define ControlRecord_set_f96(b, ...) wr_s16(ControlRecord_at_f96(b), __VA_ARGS__)
#define ControlRecord_at_f98(b) ((gaddr)(b) + 0x98u)
#define ControlRecord_get_f98(b) rd_s16(ControlRecord_at_f98(b))
#define ControlRecord_set_f98(b, ...) wr_s16(ControlRecord_at_f98(b), __VA_ARGS__)
#define ControlRecord_at_f9A(b) ((gaddr)(b) + 0x9Au)
#define ControlRecord_get_f9A(b) rd_u16(ControlRecord_at_f9A(b))
#define ControlRecord_set_f9A(b, ...) wr_u16(ControlRecord_at_f9A(b), __VA_ARGS__)
#define ControlRecord_at_f9C(b) ((gaddr)(b) + 0x9Cu)
#define ControlRecord_get_f9C(b) rd_s16(ControlRecord_at_f9C(b))
#define ControlRecord_set_f9C(b, ...) wr_s16(ControlRecord_at_f9C(b), __VA_ARGS__)
#define ControlRecord_at_f9E(b) ((gaddr)(b) + 0x9Eu)
#define ControlRecord_get_f9E(b) rd_u16(ControlRecord_at_f9E(b))
#define ControlRecord_set_f9E(b, ...) wr_u16(ControlRecord_at_f9E(b), __VA_ARGS__)
#define ControlRecord_at_fA0(b) ((gaddr)(b) + 0xA0u)
#define ControlRecord_get_fA0(b) rd_u16(ControlRecord_at_fA0(b))
#define ControlRecord_set_fA0(b, ...) wr_u16(ControlRecord_at_fA0(b), __VA_ARGS__)
#define ControlRecord_at_fA2(b) ((gaddr)(b) + 0xA2u)
#define ControlRecord_get_fA2(b) rd_s16(ControlRecord_at_fA2(b))
#define ControlRecord_set_fA2(b, ...) wr_s16(ControlRecord_at_fA2(b), __VA_ARGS__)
#define ControlRecord_at_fB8(b) ((gaddr)(b) + 0xB8u)
#define ControlRecord_get_fB8(b) rd_u16(ControlRecord_at_fB8(b))
#define ControlRecord_set_fB8(b, ...) wr_u16(ControlRecord_at_fB8(b), __VA_ARGS__)

/* A signed 32-bit point (a long[3] block such as TARGET_POINT). */
typedef struct GAME_PACKED Point3L {
    int32_t x; /* +00 */
    int32_t y; /* +04 */
    uint32_t z; /* +08 */
} Point3L;
GAME_RECORD_SIZE(Point3L, 0x0C);
GAME_FIELD_AT(Point3L, x, x, 0x00);
GAME_FIELD_AT(Point3L, y, y, 0x04);
GAME_FIELD_AT(Point3L, z, z, 0x08);
#define Point3L_at_x(b) ((gaddr)(b))
#define Point3L_get_x(b) rd_s32(Point3L_at_x(b))
#define Point3L_set_x(b, ...) wr_s32(Point3L_at_x(b), __VA_ARGS__)
#define Point3L_at_y(b) ((gaddr)(b) + 0x04u)
#define Point3L_get_y(b) rd_s32(Point3L_at_y(b))
#define Point3L_set_y(b, ...) wr_s32(Point3L_at_y(b), __VA_ARGS__)
#define Point3L_at_z(b) ((gaddr)(b) + 0x08u)
#define Point3L_get_z(b) rd_u32(Point3L_at_z(b))
#define Point3L_set_z(b, ...) wr_u32(Point3L_at_z(b), __VA_ARGS__)

/* One row of a 3x3 word matrix (8 fraction bits). */
typedef struct GAME_PACKED MatrixRow {
    int16_t x; /* +00 */
    int16_t y; /* +02 */
    int16_t z; /* +04 */
} MatrixRow;
GAME_RECORD_SIZE(MatrixRow, 0x06);
GAME_FIELD_AT(MatrixRow, x, x, 0x00);
GAME_FIELD_AT(MatrixRow, y, y, 0x02);
GAME_FIELD_AT(MatrixRow, z, z, 0x04);
#define MatrixRow_at_x(b) ((gaddr)(b))
#define MatrixRow_get_x(b) rd_s16(MatrixRow_at_x(b))
#define MatrixRow_set_x(b, ...) wr_s16(MatrixRow_at_x(b), __VA_ARGS__)
#define MatrixRow_at_y(b) ((gaddr)(b) + 0x02u)
#define MatrixRow_get_y(b) rd_s16(MatrixRow_at_y(b))
#define MatrixRow_set_y(b, ...) wr_s16(MatrixRow_at_y(b), __VA_ARGS__)
#define MatrixRow_at_z(b) ((gaddr)(b) + 0x04u)
#define MatrixRow_get_z(b) rd_s16(MatrixRow_at_z(b))
#define MatrixRow_set_z(b, ...) wr_s16(MatrixRow_at_z(b), __VA_ARGS__)

/* A 3x3 word rotation matrix, row by row, 8 fraction bits (CAMERA_MATRIX,
 * VIEW_ANGLE_MATRIX). */
typedef struct GAME_PACKED Matrix3 {
    int16_t m00; /* +00 */
    int16_t m01; /* +02 */
    int16_t m02; /* +04 */
    int16_t m10; /* +06 */
    int16_t m11; /* +08 */
    int16_t m12; /* +0A */
    int16_t m20; /* +0C */
    int16_t m21; /* +0E */
    int16_t m22; /* +10 */
} Matrix3;
GAME_RECORD_SIZE(Matrix3, 0x12);
GAME_FIELD_AT(Matrix3, m00, m00, 0x00);
GAME_FIELD_AT(Matrix3, m01, m01, 0x02);
GAME_FIELD_AT(Matrix3, m02, m02, 0x04);
GAME_FIELD_AT(Matrix3, m10, m10, 0x06);
GAME_FIELD_AT(Matrix3, m11, m11, 0x08);
GAME_FIELD_AT(Matrix3, m12, m12, 0x0A);
GAME_FIELD_AT(Matrix3, m20, m20, 0x0C);
GAME_FIELD_AT(Matrix3, m21, m21, 0x0E);
GAME_FIELD_AT(Matrix3, m22, m22, 0x10);
#define Matrix3_at_m00(b) ((gaddr)(b))
#define Matrix3_get_m00(b) rd_s16(Matrix3_at_m00(b))
#define Matrix3_set_m00(b, ...) wr_s16(Matrix3_at_m00(b), __VA_ARGS__)
#define Matrix3_at_m01(b) ((gaddr)(b) + 0x02u)
#define Matrix3_get_m01(b) rd_s16(Matrix3_at_m01(b))
#define Matrix3_set_m01(b, ...) wr_s16(Matrix3_at_m01(b), __VA_ARGS__)
#define Matrix3_at_m02(b) ((gaddr)(b) + 0x04u)
#define Matrix3_get_m02(b) rd_s16(Matrix3_at_m02(b))
#define Matrix3_set_m02(b, ...) wr_s16(Matrix3_at_m02(b), __VA_ARGS__)
#define Matrix3_at_m10(b) ((gaddr)(b) + 0x06u)
#define Matrix3_get_m10(b) rd_s16(Matrix3_at_m10(b))
#define Matrix3_set_m10(b, ...) wr_s16(Matrix3_at_m10(b), __VA_ARGS__)
#define Matrix3_at_m11(b) ((gaddr)(b) + 0x08u)
#define Matrix3_get_m11(b) rd_s16(Matrix3_at_m11(b))
#define Matrix3_set_m11(b, ...) wr_s16(Matrix3_at_m11(b), __VA_ARGS__)
#define Matrix3_at_m12(b) ((gaddr)(b) + 0x0Au)
#define Matrix3_get_m12(b) rd_s16(Matrix3_at_m12(b))
#define Matrix3_set_m12(b, ...) wr_s16(Matrix3_at_m12(b), __VA_ARGS__)
#define Matrix3_at_m20(b) ((gaddr)(b) + 0x0Cu)
#define Matrix3_get_m20(b) rd_s16(Matrix3_at_m20(b))
#define Matrix3_set_m20(b, ...) wr_s16(Matrix3_at_m20(b), __VA_ARGS__)
#define Matrix3_at_m21(b) ((gaddr)(b) + 0x0Eu)
#define Matrix3_get_m21(b) rd_s16(Matrix3_at_m21(b))
#define Matrix3_set_m21(b, ...) wr_s16(Matrix3_at_m21(b), __VA_ARGS__)
#define Matrix3_at_m22(b) ((gaddr)(b) + 0x10u)
#define Matrix3_get_m22(b) rd_s16(Matrix3_at_m22(b))
#define Matrix3_set_m22(b, ...) wr_s16(Matrix3_at_m22(b), __VA_ARGS__)

/* The header of the polygon clipper's input: a shift and a vertex count; the
 * vertices (Point3) follow. */
typedef struct GAME_PACKED ClipInput {
    union GAME_PACKED {
        uint32_t f00l;
        struct GAME_PACKED {
            uint16_t shift;
            uint16_t count;
        } s00;
    } u00; /* +00 */
} ClipInput;
GAME_RECORD_SIZE(ClipInput, 0x04);
GAME_FIELD_AT(ClipInput, f00l, u00.f00l, 0x00);
GAME_FIELD_AT(ClipInput, shift, u00.s00.shift, 0x00);
GAME_FIELD_AT(ClipInput, count, u00.s00.count, 0x02);
#define ClipInput_at_f00l(b) ((gaddr)(b))
#define ClipInput_get_f00l(b) rd_u32(ClipInput_at_f00l(b))
#define ClipInput_set_f00l(b, ...) wr_u32(ClipInput_at_f00l(b), __VA_ARGS__)
#define ClipInput_at_shift(b) ((gaddr)(b))
#define ClipInput_get_shift(b) rd_u16(ClipInput_at_shift(b))
#define ClipInput_set_shift(b, ...) wr_u16(ClipInput_at_shift(b), __VA_ARGS__)
#define ClipInput_at_count(b) ((gaddr)(b) + 0x02u)
#define ClipInput_get_count(b) rd_u16(ClipInput_at_count(b))
#define ClipInput_set_count(b, ...) wr_u16(ClipInput_at_count(b), __VA_ARGS__)

/* A screen position as two words (PROJECTED_PAIR, SEEKER_MARK);
 * PROJECTED_PAIR holds -1 in both when off screen. */
typedef struct GAME_PACKED ScreenPair {
    union GAME_PACKED {
        uint32_t f00l;
        struct GAME_PACKED {
            int16_t x;
            int16_t y;
        } s00;
    } u00; /* +00 */
} ScreenPair;
GAME_RECORD_SIZE(ScreenPair, 0x04);
GAME_FIELD_AT(ScreenPair, f00l, u00.f00l, 0x00);
GAME_FIELD_AT(ScreenPair, x, u00.s00.x, 0x00);
GAME_FIELD_AT(ScreenPair, y, u00.s00.y, 0x02);
#define ScreenPair_at_f00l(b) ((gaddr)(b))
#define ScreenPair_get_f00l(b) rd_u32(ScreenPair_at_f00l(b))
#define ScreenPair_set_f00l(b, ...) wr_u32(ScreenPair_at_f00l(b), __VA_ARGS__)
#define ScreenPair_at_x(b) ((gaddr)(b))
#define ScreenPair_get_x(b) rd_s16(ScreenPair_at_x(b))
#define ScreenPair_set_x(b, ...) wr_s16(ScreenPair_at_x(b), __VA_ARGS__)
#define ScreenPair_at_y(b) ((gaddr)(b) + 0x02u)
#define ScreenPair_get_y(b) rd_s16(ScreenPair_at_y(b))
#define ScreenPair_set_y(b, ...) wr_s16(ScreenPair_at_y(b), __VA_ARGS__)

/* The observer (OBSERVER): the viewpoint's negated in-cell offsets
 * (set_observer_position) and its world position at +$0C. */
typedef struct GAME_PACKED Observer {
    int32_t offset_x; /* +00 */
    int32_t offset_y; /* +04 */
    int32_t offset_z; /* +08 */
    int32_t position_x; /* +0C */
    int32_t position_y; /* +10 */
    int32_t position_z; /* +14 */
} Observer;
GAME_RECORD_SIZE(Observer, 0x18);
GAME_FIELD_AT(Observer, offset_x, offset_x, 0x00);
GAME_FIELD_AT(Observer, offset_y, offset_y, 0x04);
GAME_FIELD_AT(Observer, offset_z, offset_z, 0x08);
GAME_FIELD_AT(Observer, position_x, position_x, 0x0C);
GAME_FIELD_AT(Observer, position_y, position_y, 0x10);
GAME_FIELD_AT(Observer, position_z, position_z, 0x14);
#define Observer_at_offset_x(b) ((gaddr)(b))
#define Observer_get_offset_x(b) rd_s32(Observer_at_offset_x(b))
#define Observer_set_offset_x(b, ...) wr_s32(Observer_at_offset_x(b), __VA_ARGS__)
#define Observer_at_offset_y(b) ((gaddr)(b) + 0x04u)
#define Observer_get_offset_y(b) rd_s32(Observer_at_offset_y(b))
#define Observer_set_offset_y(b, ...) wr_s32(Observer_at_offset_y(b), __VA_ARGS__)
#define Observer_at_offset_z(b) ((gaddr)(b) + 0x08u)
#define Observer_get_offset_z(b) rd_s32(Observer_at_offset_z(b))
#define Observer_set_offset_z(b, ...) wr_s32(Observer_at_offset_z(b), __VA_ARGS__)
#define Observer_at_position_x(b) ((gaddr)(b) + 0x0Cu)
#define Observer_get_position_x(b) rd_s32(Observer_at_position_x(b))
#define Observer_set_position_x(b, ...) wr_s32(Observer_at_position_x(b), __VA_ARGS__)
#define Observer_at_position_y(b) ((gaddr)(b) + 0x10u)
#define Observer_get_position_y(b) rd_s32(Observer_at_position_y(b))
#define Observer_set_position_y(b, ...) wr_s32(Observer_at_position_y(b), __VA_ARGS__)
#define Observer_at_position_z(b) ((gaddr)(b) + 0x14u)
#define Observer_get_position_z(b) rd_s32(Observer_at_position_z(b))
#define Observer_set_position_z(b, ...) wr_s32(Observer_at_position_z(b), __VA_ARGS__)

/* A 3x3 matrix of longs, row by row (MATRIX_TRANSFORM_PRODUCT). */
typedef struct GAME_PACKED Matrix3L {
    uint32_t m00; /* +00 */
    int32_t m01; /* +04 */
    uint8_t unknown_08[8];
    int32_t m11; /* +10 */
    uint8_t unknown_14[4];
    int32_t m20; /* +18 */
    uint32_t m21; /* +1C */
    int32_t m22; /* +20 */
} Matrix3L;
GAME_RECORD_SIZE(Matrix3L, 0x24);
GAME_FIELD_AT(Matrix3L, m00, m00, 0x00);
GAME_FIELD_AT(Matrix3L, m01, m01, 0x04);
GAME_FIELD_AT(Matrix3L, m11, m11, 0x10);
GAME_FIELD_AT(Matrix3L, m20, m20, 0x18);
GAME_FIELD_AT(Matrix3L, m21, m21, 0x1C);
GAME_FIELD_AT(Matrix3L, m22, m22, 0x20);
#define Matrix3L_at_m00(b) ((gaddr)(b))
#define Matrix3L_get_m00(b) rd_u32(Matrix3L_at_m00(b))
#define Matrix3L_set_m00(b, ...) wr_u32(Matrix3L_at_m00(b), __VA_ARGS__)
#define Matrix3L_at_m01(b) ((gaddr)(b) + 0x04u)
#define Matrix3L_get_m01(b) rd_s32(Matrix3L_at_m01(b))
#define Matrix3L_set_m01(b, ...) wr_s32(Matrix3L_at_m01(b), __VA_ARGS__)
#define Matrix3L_at_m11(b) ((gaddr)(b) + 0x10u)
#define Matrix3L_get_m11(b) rd_s32(Matrix3L_at_m11(b))
#define Matrix3L_set_m11(b, ...) wr_s32(Matrix3L_at_m11(b), __VA_ARGS__)
#define Matrix3L_at_m20(b) ((gaddr)(b) + 0x18u)
#define Matrix3L_get_m20(b) rd_s32(Matrix3L_at_m20(b))
#define Matrix3L_set_m20(b, ...) wr_s32(Matrix3L_at_m20(b), __VA_ARGS__)
#define Matrix3L_at_m21(b) ((gaddr)(b) + 0x1Cu)
#define Matrix3L_get_m21(b) rd_u32(Matrix3L_at_m21(b))
#define Matrix3L_set_m21(b, ...) wr_u32(Matrix3L_at_m21(b), __VA_ARGS__)
#define Matrix3L_at_m22(b) ((gaddr)(b) + 0x20u)
#define Matrix3L_get_m22(b) rd_s32(Matrix3L_at_m22(b))
#define Matrix3L_set_m22(b, ...) wr_s32(Matrix3L_at_m22(b), __VA_ARGS__)

/* The two view-space points of a segment (SEGMENT_POINTS). */
typedef struct GAME_PACKED SegmentPoints {
    union GAME_PACKED {
        uint32_t f00l;
        struct GAME_PACKED {
            int16_t x0;
            int16_t y0;
        } s00;
    } u00; /* +00 */
    uint16_t z0; /* +04 */
    union GAME_PACKED {
        uint32_t x1;
        struct GAME_PACKED {
            int16_t f06w;
            int16_t y1;
        } s06;
    } u06; /* +06 */
    uint16_t z1; /* +0A */
} SegmentPoints;
GAME_RECORD_SIZE(SegmentPoints, 0x0C);
GAME_FIELD_AT(SegmentPoints, f00l, u00.f00l, 0x00);
GAME_FIELD_AT(SegmentPoints, x0, u00.s00.x0, 0x00);
GAME_FIELD_AT(SegmentPoints, y0, u00.s00.y0, 0x02);
GAME_FIELD_AT(SegmentPoints, z0, z0, 0x04);
GAME_FIELD_AT(SegmentPoints, f06w, u06.s06.f06w, 0x06);
GAME_FIELD_AT(SegmentPoints, x1, u06.x1, 0x06);
GAME_FIELD_AT(SegmentPoints, y1, u06.s06.y1, 0x08);
GAME_FIELD_AT(SegmentPoints, z1, z1, 0x0A);
#define SegmentPoints_at_f00l(b) ((gaddr)(b))
#define SegmentPoints_get_f00l(b) rd_u32(SegmentPoints_at_f00l(b))
#define SegmentPoints_set_f00l(b, ...) wr_u32(SegmentPoints_at_f00l(b), __VA_ARGS__)
#define SegmentPoints_at_x0(b) ((gaddr)(b))
#define SegmentPoints_get_x0(b) rd_s16(SegmentPoints_at_x0(b))
#define SegmentPoints_set_x0(b, ...) wr_s16(SegmentPoints_at_x0(b), __VA_ARGS__)
#define SegmentPoints_at_y0(b) ((gaddr)(b) + 0x02u)
#define SegmentPoints_get_y0(b) rd_s16(SegmentPoints_at_y0(b))
#define SegmentPoints_set_y0(b, ...) wr_s16(SegmentPoints_at_y0(b), __VA_ARGS__)
#define SegmentPoints_at_z0(b) ((gaddr)(b) + 0x04u)
#define SegmentPoints_get_z0(b) rd_u16(SegmentPoints_at_z0(b))
#define SegmentPoints_set_z0(b, ...) wr_u16(SegmentPoints_at_z0(b), __VA_ARGS__)
#define SegmentPoints_at_f06w(b) ((gaddr)(b) + 0x06u)
#define SegmentPoints_get_f06w(b) rd_s16(SegmentPoints_at_f06w(b))
#define SegmentPoints_set_f06w(b, ...) wr_s16(SegmentPoints_at_f06w(b), __VA_ARGS__)
#define SegmentPoints_at_x1(b) ((gaddr)(b) + 0x06u)
#define SegmentPoints_get_x1(b) rd_u32(SegmentPoints_at_x1(b))
#define SegmentPoints_set_x1(b, ...) wr_u32(SegmentPoints_at_x1(b), __VA_ARGS__)
#define SegmentPoints_at_y1(b) ((gaddr)(b) + 0x08u)
#define SegmentPoints_get_y1(b) rd_s16(SegmentPoints_at_y1(b))
#define SegmentPoints_set_y1(b, ...) wr_s16(SegmentPoints_at_y1(b), __VA_ARGS__)
#define SegmentPoints_at_z1(b) ((gaddr)(b) + 0x0Au)
#define SegmentPoints_get_z1(b) rd_u16(SegmentPoints_at_z1(b))
#define SegmentPoints_set_z1(b, ...) wr_u16(SegmentPoints_at_z1(b), __VA_ARGS__)

/* A ground point as an (x, z) word pair (transform_ground_points). */
typedef struct GAME_PACKED GroundPoint {
    int16_t x; /* +00 */
    int16_t z; /* +02 */
} GroundPoint;
GAME_RECORD_SIZE(GroundPoint, 0x04);
GAME_FIELD_AT(GroundPoint, x, x, 0x00);
GAME_FIELD_AT(GroundPoint, z, z, 0x02);
#define GroundPoint_at_x(b) ((gaddr)(b))
#define GroundPoint_get_x(b) rd_s16(GroundPoint_at_x(b))
#define GroundPoint_set_x(b, ...) wr_s16(GroundPoint_at_x(b), __VA_ARGS__)
#define GroundPoint_at_z(b) ((gaddr)(b) + 0x02u)
#define GroundPoint_get_z(b) rd_s16(GroundPoint_at_z(b))
#define GroundPoint_set_z(b, ...) wr_s16(GroundPoint_at_z(b), __VA_ARGS__)

#endif
