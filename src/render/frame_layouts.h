#ifndef FA18_RENDER_FRAME_LAYOUTS_H
#define FA18_RENDER_FRAME_LAYOUTS_H

/* Stack-frame layouts of the original routines in render/: arguments above the frame pointer, locals below it. */

#include <stddef.h>
#include "game/record.h"

/* The stack frame of the original's model drawing: draw_model, its command sequences and the draw-stream handlers
 * (from $C1FB8C on) share one link a6 frame. This is the frame seen from 0x96 bytes below the frame pointer (locals
 * below it, the caller's frame pointer at +0x96). Locals the handlers use but the native does not name are local_XX after
 * their distance below a6; the rest is filler. model.c addresses it as frame + DRAW_FRAME_AT(field). */
typedef struct GAME_PACKED DrawFrame {
    uint16_t magnitude; /* +00: set from the global magnitude when the model starts */
    uint32_t scaled_x; /* +02: the point's x, shifted down by extra when the shadow is far */
    uint32_t local_90; /* +06: a6-0x90 */
    uint32_t local_8C; /* +0A: a6-0x8C */
    uint8_t model_flags; /* +0E: copied from the bound record's first byte */
    uint8_t unknown_0F[1];
    int16_t origin_words[3]; /* +10: the model origin >> 8, per axis */
    uint16_t camera_flags; /* +16: bit 0: drawn from the camera (its low byte is also tested as "attached") */
    uint16_t result; /* +18 */
    uint16_t drawn; /* +1A: the OR of the sequences drawn so far */
    uint16_t flagged_view_latch; /* +1C: set when the viewed record is flagged; stops later surfaces */
    int16_t horizontal[3]; /* +1E: the height scaled by the view matrix column, per axis */
    uint8_t unknown_24[4];
    uint16_t last_circle; /* +28 */
    uint8_t unknown_2A[8];
    uint8_t draw_flags; /* +32: the bound record's draw flags */
    uint8_t unknown_33[1];
    uint16_t reject_first; /* +34: nonzero when the first surface may be rejected */
    uint8_t unknown_36[2];
    uint16_t local_5E; /* +38: a6-0x5E */
    uint8_t unknown_3A[4];
    uint16_t local_58; /* +3E: a6-0x58 */
    uint8_t unknown_40[4];
    uint16_t local_52; /* +44: a6-0x52 */
    uint16_t local_50; /* +46: a6-0x50 */
    uint16_t local_4E; /* +48: a6-0x4E */
    uint16_t local_4C; /* +4A: a6-0x4C */
    uint8_t unknown_4C[4];
    uint16_t local_46; /* +50: a6-0x46 */
    uint16_t local_44; /* +52: a6-0x44 */
    uint16_t local_42; /* +54: a6-0x42 */
    uint16_t local_40; /* +56: a6-0x40 */
    uint16_t local_3E; /* +58: a6-0x3E */
    uint16_t local_3C; /* +5A: a6-0x3C */
    uint16_t local_3A; /* +5C: a6-0x3A */
    uint16_t local_38; /* +5E: a6-0x38 */
    uint8_t unknown_60[2];
    uint16_t failed; /* +62 */
    uint16_t tested; /* +64 */
    uint16_t segments_left; /* +66 */
    uint8_t unknown_68[2];
    uint32_t test_table; /* +6A: the model parameter block (model.c stores `parameters` here) */
    int16_t range; /* +6E: the distance range the details are chosen by */
    int16_t eye[3]; /* +70: the viewer's position in the object's units (the negated origin >> 8) */
    int32_t origin[3]; /* +76: the model origin, per axis */
    uint16_t screen_x; /* +82: the shadow's x in the projection's units; the next two words are y and z */
    uint16_t local_12; /* +84: a6-0x12 */
    uint16_t local_10; /* +86: a6-0x10 */
    uint16_t faces_left; /* +88 */
    uint8_t unknown_8A[2];
    int16_t pairs_left; /* +8C */
    int16_t scale; /* +8E */
    uint16_t local_06; /* +90: a6-0x6 */
    uint8_t unknown_92[2];
    uint16_t shift; /* +94: the bound shift plus extra */
    uint32_t saved_frame; /* +96: the caller's frame pointer (a6 itself) */
} DrawFrame;
GAME_RECORD_SIZE(DrawFrame, 0x9A);
/* The base address points 0x96 bytes into DrawFrame: the frame pointer a6 is its +0x96. */
GAME_FIELD_AT(DrawFrame, magnitude, magnitude, 0x00);
GAME_FIELD_AT(DrawFrame, scaled_x, scaled_x, 0x02);
GAME_FIELD_AT(DrawFrame, local_90, local_90, 0x06);
GAME_FIELD_AT(DrawFrame, local_8C, local_8C, 0x0A);
GAME_FIELD_AT(DrawFrame, model_flags, model_flags, 0x0E);
GAME_FIELD_AT(DrawFrame, origin_words, origin_words, 0x10);
GAME_FIELD_AT(DrawFrame, camera_flags, camera_flags, 0x16);
GAME_FIELD_AT(DrawFrame, result, result, 0x18);
GAME_FIELD_AT(DrawFrame, drawn, drawn, 0x1A);
GAME_FIELD_AT(DrawFrame, flagged_view_latch, flagged_view_latch, 0x1C);
GAME_FIELD_AT(DrawFrame, horizontal, horizontal, 0x1E);
GAME_FIELD_AT(DrawFrame, last_circle, last_circle, 0x28);
GAME_FIELD_AT(DrawFrame, draw_flags, draw_flags, 0x32);
GAME_FIELD_AT(DrawFrame, reject_first, reject_first, 0x34);
GAME_FIELD_AT(DrawFrame, local_5E, local_5E, 0x38);
GAME_FIELD_AT(DrawFrame, local_58, local_58, 0x3E);
GAME_FIELD_AT(DrawFrame, local_52, local_52, 0x44);
GAME_FIELD_AT(DrawFrame, local_50, local_50, 0x46);
GAME_FIELD_AT(DrawFrame, local_4E, local_4E, 0x48);
GAME_FIELD_AT(DrawFrame, local_4C, local_4C, 0x4A);
GAME_FIELD_AT(DrawFrame, local_46, local_46, 0x50);
GAME_FIELD_AT(DrawFrame, local_44, local_44, 0x52);
GAME_FIELD_AT(DrawFrame, local_42, local_42, 0x54);
GAME_FIELD_AT(DrawFrame, local_40, local_40, 0x56);
GAME_FIELD_AT(DrawFrame, local_3E, local_3E, 0x58);
GAME_FIELD_AT(DrawFrame, local_3C, local_3C, 0x5A);
GAME_FIELD_AT(DrawFrame, local_3A, local_3A, 0x5C);
GAME_FIELD_AT(DrawFrame, local_38, local_38, 0x5E);
GAME_FIELD_AT(DrawFrame, failed, failed, 0x62);
GAME_FIELD_AT(DrawFrame, tested, tested, 0x64);
GAME_FIELD_AT(DrawFrame, segments_left, segments_left, 0x66);
GAME_FIELD_AT(DrawFrame, test_table, test_table, 0x6A);
GAME_FIELD_AT(DrawFrame, range, range, 0x6E);
GAME_FIELD_AT(DrawFrame, eye, eye, 0x70);
GAME_FIELD_AT(DrawFrame, origin, origin, 0x76);
GAME_FIELD_AT(DrawFrame, screen_x, screen_x, 0x82);
GAME_FIELD_AT(DrawFrame, local_12, local_12, 0x84);
GAME_FIELD_AT(DrawFrame, local_10, local_10, 0x86);
GAME_FIELD_AT(DrawFrame, faces_left, faces_left, 0x88);
GAME_FIELD_AT(DrawFrame, pairs_left, pairs_left, 0x8C);
GAME_FIELD_AT(DrawFrame, scale, scale, 0x8E);
GAME_FIELD_AT(DrawFrame, local_06, local_06, 0x90);
GAME_FIELD_AT(DrawFrame, shift, shift, 0x94);
GAME_FIELD_AT(DrawFrame, saved_frame, saved_frame, 0x96);
/* The byte offset of a DrawFrame field from the frame pointer. */
#define DRAW_FRAME_AT(field) ((int)offsetof(DrawFrame, field) - 0x96)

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
