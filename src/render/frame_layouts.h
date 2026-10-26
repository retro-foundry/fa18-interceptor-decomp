#ifndef FA18_RENDER_FRAME_LAYOUTS_H
#define FA18_RENDER_FRAME_LAYOUTS_H

/* Stack-frame layouts of the original routines in render/: arguments above the frame pointer, locals below it. */

#include "game/record.h"

/* The stack frame draw_indexed_face_list works in (render/draw_stream.c):
 * arguments above the frame base, locals below it. */
typedef struct GAME_PACKED DrawIndexedFaceListFrame {
    uint16_t result; /* +00 */
} DrawIndexedFaceListFrame;
GAME_RECORD_SIZE(DrawIndexedFaceListFrame, 0x02);
/* The base address points 0x7E bytes into DrawIndexedFaceListFrame: locals lie below it. */
GAME_FIELD_AT(DrawIndexedFaceListFrame, result, result, 0x00);

/* The stack frame draw_interpolated_segments works in
 * (render/draw_stream.c): arguments above the frame base, locals below it. */
typedef struct GAME_PACKED DrawInterpolatedSegmentsFrame {
    uint16_t result; /* +00 */
    uint8_t unknown_02[76];
    uint16_t segments_left; /* +4E */
} DrawInterpolatedSegmentsFrame;
GAME_RECORD_SIZE(DrawInterpolatedSegmentsFrame, 0x50);
/* The base address points 0x7E bytes into DrawInterpolatedSegmentsFrame: locals lie below it. */
GAME_FIELD_AT(DrawInterpolatedSegmentsFrame, result, result, 0x00);
GAME_FIELD_AT(DrawInterpolatedSegmentsFrame, segments_left, segments_left, 0x4E);

/* The stack frame draw_record_shadow works in (render/draw_stream.c):
 * arguments above the frame base, locals below it. */
typedef struct GAME_PACKED DrawRecordShadowFrame {
    uint32_t scaled_x; /* +00: the point's x, shifted down by extra when the shadow is far */
    uint8_t unknown_04[124];
    uint16_t screen_x; /* +80: the shadow's x in the projection's units */
    uint8_t unknown_82[4];
    uint16_t faces_left; /* +86 */
    uint8_t unknown_88[10];
    uint16_t shift; /* +92: the bound shift plus extra */
    uint32_t f00l; /* +94 */
} DrawRecordShadowFrame;
GAME_RECORD_SIZE(DrawRecordShadowFrame, 0x98);
/* The base address points 0x94 bytes into DrawRecordShadowFrame: locals lie below it. */
GAME_FIELD_AT(DrawRecordShadowFrame, scaled_x, scaled_x, 0x00);
GAME_FIELD_AT(DrawRecordShadowFrame, screen_x, screen_x, 0x80);
GAME_FIELD_AT(DrawRecordShadowFrame, faces_left, faces_left, 0x86);
GAME_FIELD_AT(DrawRecordShadowFrame, shift, shift, 0x92);
GAME_FIELD_AT(DrawRecordShadowFrame, f00l, f00l, 0x94);

/* The stack frame draw_stream_circles works in (render/draw_stream.c):
 * arguments above the frame base, locals below it. */
typedef struct GAME_PACKED DrawStreamCirclesFrame {
    uint16_t result; /* +00 */
    uint8_t unknown_02[14];
    uint16_t last_circle; /* +10 */
    uint8_t unknown_12[100];
    int16_t scale; /* +76 */
} DrawStreamCirclesFrame;
GAME_RECORD_SIZE(DrawStreamCirclesFrame, 0x78);
/* The base address points 0x7E bytes into DrawStreamCirclesFrame: locals lie below it. */
GAME_FIELD_AT(DrawStreamCirclesFrame, result, result, 0x00);
GAME_FIELD_AT(DrawStreamCirclesFrame, last_circle, last_circle, 0x10);
GAME_FIELD_AT(DrawStreamCirclesFrame, scale, scale, 0x76);

/* The stack frame draw_tested_segment_pairs works in (render/draw_stream.c):
 * arguments above the frame base, locals below it. */
typedef struct GAME_PACKED DrawTestedSegmentPairsFrame {
    uint16_t failed; /* +00 */
    uint16_t tested; /* +02 */
    uint8_t unknown_04[4];
    uint32_t test_table; /* +08 */
    uint8_t unknown_0C[2];
    int16_t eye; /* +0E */
    uint8_t unknown_10[26];
    int16_t pairs_left; /* +2A */
} DrawTestedSegmentPairsFrame;
GAME_RECORD_SIZE(DrawTestedSegmentPairsFrame, 0x2C);
/* The base address points 0x34 bytes into DrawTestedSegmentPairsFrame: locals lie below it. */
GAME_FIELD_AT(DrawTestedSegmentPairsFrame, failed, failed, 0x00);
GAME_FIELD_AT(DrawTestedSegmentPairsFrame, tested, tested, 0x02);
GAME_FIELD_AT(DrawTestedSegmentPairsFrame, test_table, test_table, 0x08);
GAME_FIELD_AT(DrawTestedSegmentPairsFrame, eye, eye, 0x0E);
GAME_FIELD_AT(DrawTestedSegmentPairsFrame, pairs_left, pairs_left, 0x2A);

/* The stack frame face_colour works in (render/draw_stream.c): arguments
 * above the frame base, locals below it. */
typedef struct GAME_PACKED FaceColourFrame {
    uint32_t test_table; /* +00 */
    uint8_t unknown_04[2];
    int16_t eye; /* +06 */
} FaceColourFrame;
GAME_RECORD_SIZE(FaceColourFrame, 0x08);
/* The base address points 0x2C bytes into FaceColourFrame: locals lie below it. */
GAME_FIELD_AT(FaceColourFrame, test_table, test_table, 0x00);
GAME_FIELD_AT(FaceColourFrame, eye, eye, 0x06);

/* The stack frame stream_face_result works in (render/draw_stream.c):
 * arguments above the frame base, locals below it. */
typedef struct GAME_PACKED StreamFaceResultFrame {
    uint32_t test_table; /* +00 */
    uint8_t unknown_04[2];
    int16_t eye; /* +06 */
} StreamFaceResultFrame;
GAME_RECORD_SIZE(StreamFaceResultFrame, 0x08);
/* The base address points 0x2C bytes into StreamFaceResultFrame: locals lie below it. */
GAME_FIELD_AT(StreamFaceResultFrame, test_table, test_table, 0x00);
GAME_FIELD_AT(StreamFaceResultFrame, eye, eye, 0x06);

/* The stack frame tested_face_tail works in (render/draw_stream.c):
 * arguments above the frame base, locals below it. */
typedef struct GAME_PACKED TestedFaceTailFrame {
    uint16_t failed; /* +00 */
    uint16_t tested; /* +02 */
} TestedFaceTailFrame;
GAME_RECORD_SIZE(TestedFaceTailFrame, 0x04);
/* The base address points 0x34 bytes into TestedFaceTailFrame: locals lie below it. */
GAME_FIELD_AT(TestedFaceTailFrame, failed, failed, 0x00);
GAME_FIELD_AT(TestedFaceTailFrame, tested, tested, 0x02);

/* The stack frame transform_bound_points works in (render/view_transform.c):
 * arguments above the frame base, locals below it. */
typedef struct GAME_PACKED TransformBoundPointsFrame {
    uint8_t mode_bits; /* +00: bit 0 picks view_transform over the matrix rotation for the bound points */
    uint8_t unknown_01[6];
    int16_t view_offset_x; /* +07 */
    int16_t view_offset_y; /* +09 */
    int16_t view_offset_z; /* +0B */
    uint8_t unknown_0D[82];
    int32_t point_x; /* +5F */
    int32_t point_y; /* +63 */
    int32_t point_z; /* +67 */
    uint8_t unknown_6B[2];
    uint16_t scaled_y; /* +6D */
    uint8_t unknown_6F[8];
    int16_t shift; /* +77 */
    int16_t scale; /* +79 */
} TransformBoundPointsFrame;
GAME_RECORD_SIZE(TransformBoundPointsFrame, 0x7B);
/* The base address points 0x7F bytes into TransformBoundPointsFrame: locals lie below it. */
GAME_FIELD_AT(TransformBoundPointsFrame, mode_bits, mode_bits, 0x00);
GAME_FIELD_AT(TransformBoundPointsFrame, view_offset_x, view_offset_x, 0x07);
GAME_FIELD_AT(TransformBoundPointsFrame, view_offset_y, view_offset_y, 0x09);
GAME_FIELD_AT(TransformBoundPointsFrame, view_offset_z, view_offset_z, 0x0B);
GAME_FIELD_AT(TransformBoundPointsFrame, point_x, point_x, 0x5F);
GAME_FIELD_AT(TransformBoundPointsFrame, point_y, point_y, 0x63);
GAME_FIELD_AT(TransformBoundPointsFrame, point_z, point_z, 0x67);
GAME_FIELD_AT(TransformBoundPointsFrame, scaled_y, scaled_y, 0x6D);
GAME_FIELD_AT(TransformBoundPointsFrame, shift, shift, 0x77);
GAME_FIELD_AT(TransformBoundPointsFrame, scale, scale, 0x79);

#endif
