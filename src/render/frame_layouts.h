#ifndef FA18_RENDER_FRAME_LAYOUTS_H
#define FA18_RENDER_FRAME_LAYOUTS_H

/* Stack-frame layouts of the original routines in render/: arguments above the frame pointer, locals below it. */

#include <stddef.h>
#include "game/record.h"

/* The stack frame of the original's model drawing: draw_model, its command sequences and the draw-stream handlers
 * (from $C1FB8C on) share one link a6 frame. This is the frame seen from 0x96 bytes below the frame pointer (locals
 * below it, the caller's frame pointer at +0x96). Locals the handlers use but the native does not name are local_XX after
 * their distance below a6; the rest is filler. model.c addresses it as frame + DRAW_FRAME_AT(field). */
GAME_PACK_BEGIN
typedef struct GAME_PACKED DrawFrame {
    uint16_t magnitude; /* +00: set from the global magnitude when the model starts */
    int32_t scaled_point[3]; /* +02: the shadow's point (x, y, z), shifted down by extra when the shadow is far */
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
    uint16_t stream_colour; /* +38: the colour word of a lattice command (copied to current_colour) */
    uint8_t unknown_3A[4];
    int16_t lattice_offset[3]; /* +3E: lattice commands: the running offset along edge_b (used halved) */
    int16_t lattice_start_b[3]; /* +44: lattice commands: the start of the second family of lines */
    int16_t lattice_start_a[3]; /* +4A: lattice commands: the start of the first family of lines */
    int16_t edge_a[3]; /* +50: lattice commands: the first edge vector (second workspace point minus the corner) */
    int16_t edge_b[3]; /* +56: lattice commands: the second edge vector (third point minus the corner) */
    uint16_t second_pass_left; /* +5C: lattice commands: lines left in the second pass (starts as the stream count) */
    uint16_t first_pass_left; /* +5E: lattice commands: lines left in the first pass (starts as the stream count) */
    uint8_t unknown_60[2];
    uint16_t failed; /* +62 */
    uint16_t tested; /* +64 */
    uint16_t segments_left; /* +66 */
    uint8_t unknown_68[2];
    uint32_t test_table; /* +6A: the model parameter block (model.c stores `parameters` here) */
    int16_t range; /* +6E: the distance range the details are chosen by */
    int16_t eye[3]; /* +70: the viewer's position in the object's units (the negated origin >> 8) */
    int32_t origin[3]; /* +76: the model origin, per axis */
    int16_t screen_origin[3]; /* +82: the model origin shifted down for the projection (draw_model stores it; the shadow uses x, transform_bound_points y) */
    uint16_t faces_left; /* +88 */
    uint8_t unknown_8A[2];
    int16_t pairs_left; /* +8C */
    int16_t view_shift; /* +8E: the bound shift plus the detail adjustment (draw_model stores it; circles and transform_bound_points shift by it) */
    int16_t scale; /* +90: transform_bound_points shifts down by 8 minus this */
    uint8_t unknown_92[2];
    uint16_t shadow_shift; /* +94: the bound shift plus extra (the shadow's own copy) */
    uint32_t saved_frame; /* +96: the caller's frame pointer (a6 itself) */
} DrawFrame;
GAME_RECORD_SIZE(DrawFrame, 0x9A);
/* The base address points 0x96 bytes into DrawFrame: the frame pointer a6 is its +0x96. */
GAME_FIELD_AT(DrawFrame, magnitude, magnitude, 0x00);
GAME_FIELD_AT(DrawFrame, scaled_point, scaled_point, 0x02);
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
GAME_FIELD_AT(DrawFrame, stream_colour, stream_colour, 0x38);
GAME_FIELD_AT(DrawFrame, lattice_offset, lattice_offset, 0x3E);
GAME_FIELD_AT(DrawFrame, lattice_start_b, lattice_start_b, 0x44);
GAME_FIELD_AT(DrawFrame, lattice_start_a, lattice_start_a, 0x4A);
GAME_FIELD_AT(DrawFrame, edge_a, edge_a, 0x50);
GAME_FIELD_AT(DrawFrame, edge_b, edge_b, 0x56);
GAME_FIELD_AT(DrawFrame, second_pass_left, second_pass_left, 0x5C);
GAME_FIELD_AT(DrawFrame, first_pass_left, first_pass_left, 0x5E);
GAME_FIELD_AT(DrawFrame, failed, failed, 0x62);
GAME_FIELD_AT(DrawFrame, tested, tested, 0x64);
GAME_FIELD_AT(DrawFrame, segments_left, segments_left, 0x66);
GAME_FIELD_AT(DrawFrame, test_table, test_table, 0x6A);
GAME_FIELD_AT(DrawFrame, range, range, 0x6E);
GAME_FIELD_AT(DrawFrame, eye, eye, 0x70);
GAME_FIELD_AT(DrawFrame, origin, origin, 0x76);
GAME_FIELD_AT(DrawFrame, screen_origin, screen_origin, 0x82);
GAME_FIELD_AT(DrawFrame, faces_left, faces_left, 0x88);
GAME_FIELD_AT(DrawFrame, pairs_left, pairs_left, 0x8C);
GAME_FIELD_AT(DrawFrame, view_shift, view_shift, 0x8E);
GAME_FIELD_AT(DrawFrame, scale, scale, 0x90);
GAME_FIELD_AT(DrawFrame, shadow_shift, shadow_shift, 0x94);
GAME_FIELD_AT(DrawFrame, saved_frame, saved_frame, 0x96);
/* The byte offset of a DrawFrame field from the frame pointer. */
#define DRAW_FRAME_AT(field) ((int)offsetof(DrawFrame, field) - 0x96)

GAME_PACK_END
#endif
