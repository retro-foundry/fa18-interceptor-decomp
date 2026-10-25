#ifndef FA18_GAME_RECORDS_H
#define FA18_GAME_RECORDS_H

/* Layouts shared by several subsystems (see record.h for how they are read). */

#include "game/record.h"

/* A signed 16-bit point; vertex tables are arrays of these. */
typedef struct GAME_PACKED Point3 {
    union GAME_PACKED {
        struct GAME_PACKED {
            union GAME_PACKED {
                uint32_t f00l;
                struct GAME_PACKED {
                    int16_t x;
                    int16_t y;

                } s00;
            } u00; /* +00 */
            int16_t z; /* +04 */
        };
        int16_t w[3]; /* x, y, z by index */
    };
} Point3;
GAME_RECORD_SIZE(Point3, 0x06);
GAME_FIELD_AT(Point3, f00l, u00.f00l, 0x00);
GAME_FIELD_AT(Point3, x, u00.s00.x, 0x00);
GAME_FIELD_AT(Point3, y, u00.s00.y, 0x02);
GAME_FIELD_AT(Point3, z, z, 0x04);

/* A signed 16-bit (x, y) pair: the vertices of a flat polygon. */
typedef struct GAME_PACKED Point2 {
    int16_t x; /* +00 */
    int16_t y; /* +02 */
} Point2;
GAME_RECORD_SIZE(Point2, 0x04);
GAME_FIELD_AT(Point2, x, x, 0x00);
GAME_FIELD_AT(Point2, y, y, 0x02);

/* A 3x3 word rotation matrix, row by row, 8 fraction bits (CAMERA_MATRIX,
 * VIEW_ANGLE_MATRIX). */
typedef struct GAME_PACKED Matrix3 {
    union GAME_PACKED {
        struct GAME_PACKED {
            int16_t m00; /* +00 */
            int16_t m01; /* +02 */
            int16_t m02; /* +04 */
            int16_t m10; /* +06 */
            int16_t m11; /* +08 */
            int16_t m12; /* +0A */
            int16_t m20; /* +0C */
            int16_t m21; /* +0E */
            int16_t m22; /* +10 */
        };
        int16_t m[3][3]; /* the same words by row and column */
    };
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

/* A control record (CONTROL_RECORD_BYTES). The 32-byte workspace records
 * share its prefix up to +$10 (cell, fraction and height fields), which is
 * why one layout serves both there. Fields without a documented use keep
 * their offset as name. */
typedef struct GAME_PACKED ControlRecord {
    union GAME_PACKED {
        uint32_t f00l;
        struct GAME_PACKED {
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__

            union GAME_PACKED {
                uint16_t f02w;
                struct GAME_PACKED {
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__

                    uint8_t f03;
                    uint8_t f02b;
#else

                    uint8_t f02b;
                    uint8_t f03;
#endif
} s02;
            } u02;
            union GAME_PACKED {
                uint16_t head;
                struct GAME_PACKED {
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__

                    uint8_t flags;
                    uint8_t f00b;
#else

                    uint8_t f00b;
                    uint8_t flags;
#endif
} s00;
            } u00;
#else

            union GAME_PACKED {
                uint16_t head;
                struct GAME_PACKED {
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__

                    uint8_t flags;
                    uint8_t f00b;
#else

                    uint8_t f00b;
                    uint8_t flags;
#endif
} s00;
            } u00;
            union GAME_PACKED {
                uint16_t f02w;
                struct GAME_PACKED {
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__

                    uint8_t f03;
                    uint8_t f02b;
#else

                    uint8_t f02b;
                    uint8_t f03;
#endif
} s02;
            } u02;
#endif

        } s00;
    } u00; /* +00 */
    union GAME_PACKED {
        uint32_t f04l;
        struct GAME_PACKED {
            union GAME_PACKED {
                uint16_t f04w;
                struct GAME_PACKED {
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__

                    uint8_t kind;
                    uint8_t state;
#else

                    uint8_t state;
                    uint8_t kind;
#endif
} s04;
            } u04;
            union GAME_PACKED {
                uint32_t f06l;
                struct GAME_PACKED {
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__

                    union GAME_PACKED {
                        uint16_t cell_z;
                        struct GAME_PACKED {
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__

                            uint8_t f09;
                            uint8_t unknown_08[1];
#else

                            uint8_t unknown_08[1];
                            uint8_t f09;
#endif
} s08;
                    } u08;
                    union GAME_PACKED {
                        uint16_t cell_x;
                        struct GAME_PACKED {
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__

                            uint8_t f07;
                            uint8_t unknown_06[1];
#else

                            uint8_t unknown_06[1];
                            uint8_t f07;
#endif
} s06;
                    } u06;
#else

                    union GAME_PACKED {
                        uint16_t cell_x;
                        struct GAME_PACKED {
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__

                            uint8_t f07;
                            uint8_t unknown_06[1];
#else

                            uint8_t unknown_06[1];
                            uint8_t f07;
#endif
} s06;
                    } u06;
                    union GAME_PACKED {
                        uint16_t cell_z;
                        struct GAME_PACKED {
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__

                            uint8_t f09;
                            uint8_t unknown_08[1];
#else

                            uint8_t unknown_08[1];
                            uint8_t f09;
#endif
} s08;
                    } u08;
#endif

                } s06;
            } u06;
        } s04;
    } u04; /* +04 */
    union GAME_PACKED {
        uint32_t f0Al;
        struct GAME_PACKED {
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__

            int16_t x_fraction;
            uint8_t f0B;
            uint8_t f0Ab;
#else

            uint8_t f0Ab;
            uint8_t f0B;
            int16_t x_fraction;
#endif
} s0A;
    } u0A; /* +0A */
    int16_t z_fraction; /* +0E */
    int32_t height; /* +10 */
    union GAME_PACKED {
        struct GAME_PACKED {
            union GAME_PACKED {
                uint32_t position_x;
                struct GAME_PACKED {
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__

                    uint16_t f16;
                    uint8_t unknown_14[2];
#else

                    uint8_t unknown_14[2];
                    uint16_t f16;
#endif
} s14;
            } u14; /* +14 */
            int32_t position_y; /* +18 */
            uint32_t position_z; /* +1C */
        };
        int32_t position[3]; /* x, y, z by axis */
    };
    uint8_t status; /* +20 */
    uint8_t f21; /* +21 */
    int16_t f22; /* +22 */
    uint16_t f24; /* +24 */
    uint16_t f26; /* +26 */
    uint8_t f28; /* +28 */
    uint8_t f29; /* +29 */
    uint8_t f2A; /* +2A */
    uint8_t phase_byte; /* +2B */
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
    union GAME_PACKED {
        struct GAME_PACKED {
            int32_t direction_x; /* +3E: the direction it steers along (the matrix update tracks it, range $7D0) */
            uint32_t direction_y; /* +42 */
            uint32_t direction_z; /* +46 */
        };
        int32_t velocity[3]; /* the three longs by axis */
    };
    int16_t range; /* +4A */
    uint16_t maneuver_timer; /* +4C */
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
    uint8_t record_index; /* +5E: its own slot, written when a region spawns it */
    uint8_t stores; /* +5F: two four-bit store counts (the HUD shows the high and the low nibble) */
    uint16_t gun_rounds; /* +60: 500 at the start; the cannon takes 3 per burst */
    uint8_t object_type; /* +62 */
    uint8_t f63; /* +63 */
    uint8_t control_flags; /* +64 */
    uint8_t controls; /* +65 */
    union GAME_PACKED {
        uint32_t f66l;
        struct GAME_PACKED {
            uint16_t angle_x;
            uint16_t heading;
} s66;
    } u66; /* +66 */
    uint16_t angle_z; /* +6A */
    uint16_t target_speed; /* +6C: the speed the record is steering to; the autopilot picks its turn-rate table by it (it starts at $2000 with the speed) */
    uint16_t speed; /* +6E */
    uint8_t marker_position; /* +70 */
    uint8_t marker_heading; /* +71 */
    uint32_t fuel; /* +72 */
    uint16_t f76; /* +76 */
    uint16_t f78; /* +78 */
    uint8_t region_state; /* +7A: 3 once its region has placed it, 4 or 5 as it is released */
    uint8_t f7B; /* +7B */
    uint8_t f7C; /* +7C */
    uint8_t detail_shift; /* +7D */
    int16_t f7E; /* +7E */
    union GAME_PACKED {
        struct GAME_PACKED {
            int16_t f80; /* +80 */
            uint8_t unknown_82[16];
        };
        Matrix3 orientation; /* +80: the rotation matrix, 2.14 */
    };
    union GAME_PACKED {
        struct GAME_PACKED {
            int16_t f92; /* +92 */
            uint16_t f94; /* +94 */
            int16_t f96; /* +96 */
            int16_t f98; /* +98 */
            uint16_t f9A; /* +9A */
            int16_t f9C; /* +9C */
            uint16_t f9E; /* +9E */
            uint16_t fA0; /* +A0 */
            int16_t fA2; /* +A2 */
        };
        int16_t matrix[9]; /* the nine words, row by row */
        Matrix3 inverse; /* +92: the inverse orientation matrix */
    };
    uint16_t fA4; /* +A4 */
    uint16_t fA6; /* +A6 */
    uint16_t fA8; /* +A8 */
    uint8_t unknown_AA[2];
    uint16_t fAC; /* +AC */
    uint8_t unknown_AE[4];
    uint16_t fB2; /* +B2 */
    uint8_t unknown_B4[4];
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
GAME_FIELD_AT(ControlRecord, phase_byte, phase_byte, 0x2B);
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
GAME_FIELD_AT(ControlRecord, direction_x, direction_x, 0x3E);
GAME_FIELD_AT(ControlRecord, direction_y, direction_y, 0x42);
GAME_FIELD_AT(ControlRecord, direction_z, direction_z, 0x46);
GAME_FIELD_AT(ControlRecord, range, range, 0x4A);
GAME_FIELD_AT(ControlRecord, maneuver_timer, maneuver_timer, 0x4C);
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
GAME_FIELD_AT(ControlRecord, record_index, record_index, 0x5E);
GAME_FIELD_AT(ControlRecord, stores, stores, 0x5F);
GAME_FIELD_AT(ControlRecord, gun_rounds, gun_rounds, 0x60);
GAME_FIELD_AT(ControlRecord, object_type, object_type, 0x62);
GAME_FIELD_AT(ControlRecord, f63, f63, 0x63);
GAME_FIELD_AT(ControlRecord, control_flags, control_flags, 0x64);
GAME_FIELD_AT(ControlRecord, controls, controls, 0x65);
GAME_FIELD_AT(ControlRecord, f66l, u66.f66l, 0x66);
GAME_FIELD_AT(ControlRecord, angle_x, u66.s66.angle_x, 0x66);
GAME_FIELD_AT(ControlRecord, heading, u66.s66.heading, 0x68);
GAME_FIELD_AT(ControlRecord, angle_z, angle_z, 0x6A);
GAME_FIELD_AT(ControlRecord, target_speed, target_speed, 0x6C);
GAME_FIELD_AT(ControlRecord, speed, speed, 0x6E);
GAME_FIELD_AT(ControlRecord, marker_position, marker_position, 0x70);
GAME_FIELD_AT(ControlRecord, marker_heading, marker_heading, 0x71);
GAME_FIELD_AT(ControlRecord, fuel, fuel, 0x72);
GAME_FIELD_AT(ControlRecord, f76, f76, 0x76);
GAME_FIELD_AT(ControlRecord, f78, f78, 0x78);
GAME_FIELD_AT(ControlRecord, region_state, region_state, 0x7A);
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
GAME_FIELD_AT(ControlRecord, fA4, fA4, 0xA4);
GAME_FIELD_AT(ControlRecord, fA6, fA6, 0xA6);
GAME_FIELD_AT(ControlRecord, fA8, fA8, 0xA8);
GAME_FIELD_AT(ControlRecord, fAC, fAC, 0xAC);
GAME_FIELD_AT(ControlRecord, fB2, fB2, 0xB2);
GAME_FIELD_AT(ControlRecord, fB8, fB8, 0xB8);

/* A signed 32-bit point (a long[3] block such as TARGET_POINT). */
typedef struct GAME_PACKED Point3L {
    union GAME_PACKED {
        struct GAME_PACKED {
            int32_t x; /* +00 */
            int32_t y; /* +04 */
            uint32_t z; /* +08 */
        };
        int32_t l[3]; /* x, y, z by index */
    };
} Point3L;
GAME_RECORD_SIZE(Point3L, 0x0C);
GAME_FIELD_AT(Point3L, x, x, 0x00);
GAME_FIELD_AT(Point3L, y, y, 0x04);
GAME_FIELD_AT(Point3L, z, z, 0x08);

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

/* A table of signed words, by index. */
typedef struct GAME_PACKED WordTable {
    int16_t w[];
} WordTable;

/* Tables of longs and of bytes, by index. */
typedef struct GAME_PACKED LongTable {
    uint32_t l[];
} LongTable;
typedef struct GAME_PACKED ByteTable {
    uint8_t b[];
} ByteTable;

/* The four bitplane pointers of one page (page_plane_table's entries), most significant plane first. */
typedef struct GAME_PACKED PlaneTable {
    uint8_t *plane[4];
} PlaneTable;
GAME_RECORD_SIZE(PlaneTable, 0x10);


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
    Point3 vertex[255]; /* +04: the polygon's vertices follow the header */
} ClipInput;
GAME_RECORD_SIZE(ClipInput, 0x5FE);
GAME_FIELD_AT(ClipInput, f00l, u00.f00l, 0x00);
GAME_FIELD_AT(ClipInput, shift, u00.s00.shift, 0x00);
GAME_FIELD_AT(ClipInput, count, u00.s00.count, 0x02);

/* A screen position as two words (PROJECTED_PAIR, SEEKER_MARK);
 * PROJECTED_PAIR holds -1 in both when off screen. */
typedef struct GAME_PACKED ScreenPair {
    union GAME_PACKED {
        struct GAME_PACKED {   /* first: the pair is two words in memory order, so the original's bytes convert word by word */
            int16_t x;
            int16_t y;

} s00;
        uint32_t f00l;
    } u00; /* +00 */
} ScreenPair;
GAME_RECORD_SIZE(ScreenPair, 0x04);
GAME_FIELD_AT(ScreenPair, f00l, u00.f00l, 0x00);
GAME_FIELD_AT(ScreenPair, x, u00.s00.x, 0x00);
GAME_FIELD_AT(ScreenPair, y, u00.s00.y, 0x02);

/* The observer (OBSERVER): the viewpoint's negated in-cell offsets
 * (set_observer_position) and its world position at +$0C. */
typedef struct GAME_PACKED Observer {
    int32_t offset_x; /* +00 */
    int32_t offset_y; /* +04 */
    int32_t offset_z; /* +08 */
    union GAME_PACKED {
        struct GAME_PACKED {
            int32_t position_x; /* +0C */
            int32_t position_y; /* +10 */
            int32_t position_z; /* +14 */
        };
        uint32_t position[3]; /* the same three longs by index */
    };
} Observer;
GAME_RECORD_SIZE(Observer, 0x18);
GAME_FIELD_AT(Observer, offset_x, offset_x, 0x00);
GAME_FIELD_AT(Observer, offset_y, offset_y, 0x04);
GAME_FIELD_AT(Observer, offset_z, offset_z, 0x08);
GAME_FIELD_AT(Observer, position_x, position_x, 0x0C);
GAME_FIELD_AT(Observer, position_y, position_y, 0x10);
GAME_FIELD_AT(Observer, position_z, position_z, 0x14);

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

/* A ground point as an (x, z) word pair (transform_ground_points). */
typedef struct GAME_PACKED GroundPoint {
    int16_t x; /* +00 */
    int16_t z; /* +02 */
} GroundPoint;
GAME_RECORD_SIZE(GroundPoint, 0x04);
GAME_FIELD_AT(GroundPoint, x, x, 0x00);
GAME_FIELD_AT(GroundPoint, z, z, 0x02);


/* Row types of the template selection tables (world/template_placements.c). */
typedef struct GAME_PACKED { uint8_t octant[8]; } RowHelperRow;
typedef struct GAME_PACKED { uint8_t selector[16]; } GroupHelperRow;
typedef struct GAME_PACKED { uint8_t type[24]; } TranslateRow;
/* A message-table entry (cockpit/message_line.c, game/messages.c). */
typedef struct GAME_PACKED { uint8_t bytes[28]; } MessageEntry;
/* A 256-byte descriptor packet. */
typedef struct GAME_PACKED { uint8_t bytes[256]; } DescriptorPacket;


/* A signed (x, y) offset in screen pixels. */
typedef struct GAME_PACKED OffsetPair { int16_t x, y; } OffsetPair;
GAME_RECORD_SIZE(OffsetPair, 0x04);
GAME_FIELD_AT(OffsetPair, x, x, 0x00);
GAME_FIELD_AT(OffsetPair, y, y, 0x02);

/* A model descriptor: the placement routine that draws it, a pointer to the model's data (its header word picks
 * the attribute table), its command stream and auxiliary data, and its face list. */
typedef struct GAME_PACKED ModelDescriptor {
    uint32_t routine; /* +00: the placement routine; a negative value disables the entry */
    uint8_t *data; /* +04 */
    uint8_t *control_stream; /* +08: the model's command stream */
    uint8_t *aux; /* +0C: its auxiliary data */
    uint8_t *faces; /* +10 */
} ModelDescriptor;
GAME_RECORD_SIZE(ModelDescriptor, 0x14);
GAME_FIELD_AT(ModelDescriptor, routine, routine, 0x00);
GAME_FIELD_AT(ModelDescriptor, data, data, 0x04);
GAME_FIELD_AT(ModelDescriptor, control_stream, control_stream, 0x08);
GAME_FIELD_AT(ModelDescriptor, aux, aux, 0x0C);
GAME_FIELD_AT(ModelDescriptor, faces, faces, 0x10);


/* The ILBM bitmap header (BMHD) of a cockpit picture, kept with the loaded bitmap; the fields are
 * converted from the file's big-endian bytes when the picture is loaded. */
typedef struct GAME_PACKED IlbmHeader {
    uint16_t width;
    uint16_t height;
    int16_t x;
    int16_t y;
    uint8_t planes;
    uint8_t masking;
    uint8_t compression;
    uint8_t pad;
    uint16_t transparent;
    uint8_t x_aspect;
    uint8_t y_aspect;
    int16_t page_width;
    int16_t page_height;
} IlbmHeader;
GAME_RECORD_SIZE(IlbmHeader, 20);

#endif
