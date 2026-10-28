#ifndef FA18_FLIGHT_FRAME_LAYOUTS_H
#define FA18_FLIGHT_FRAME_LAYOUTS_H
#include "game/records.h"

/* Stack-frame layouts of the original routines in flight/: arguments above the frame pointer, locals below it. */

#include "game/record.h"

/* The locals of collide_scene_motion (C266AE), which scene_reference_distance (its child) shares: the structure starts at
 * the original's A6 minus 60 and ends with the record index it was handed, so the base address a pointer to it
 * carries is 60 bytes in. Several fields overlap as they do in the 68000 code (a long cleared over two words). */
GAME_PACK_BEGIN
typedef struct GAME_PACKED SceneMotionLocals {
    int32_t shift_z;                    /* -3C: the cell offset in z, scaled to the position's fraction */
    int32_t shift_x;                    /* -38 */
    uint8_t unknown_34[22];
    uint16_t plane_count;               /* -1E: the plane tests left for the current model */
    uint16_t mesh_retries;              /* -1C: starts at 8 */
    uint16_t player_x_fraction;         /* -1A: the player's x fraction, copied at the start */
    uint8_t unknown_18[2];
    uint32_t player_height;             /* -16: the player's height copy; its low half (-14) is then overwritten with the z fraction, as the original does */
    uint16_t extent;                    /* -12: the word at motion_extent, compared against each axis in the overlap tests */
    uint16_t reference[3];              /* -10: the three motion_reference_words, one per axis in the overlap tests */
    uint16_t records_seen;              /* -0A: record descriptors visited (at most 6) */
    uint16_t visited;                   /* -08: descriptors scanned */
    uint16_t limit;                     /* -06: the number of descriptors to scan (emitted count) */
    uint8_t model_flags;                /* -04: the model's flag byte (bit 4 the convex mesh test) */
    uint8_t unknown_03[1];
    uint16_t head;                      /* -02: the placement head word: the model index in the high byte, the flags (bit 4 a record, bit 6 skip) in the low */
    uint8_t unknown_3C[8];
    uint32_t argument_index;            /* +08 from A6: the record index the routine was handed */
} SceneMotionLocals;
GAME_RECORD_SIZE(SceneMotionLocals, 0x48);
GAME_FIELD_AT(SceneMotionLocals, shift_z, shift_z, 0x00);
GAME_FIELD_AT(SceneMotionLocals, shift_x, shift_x, 0x04);
GAME_FIELD_AT(SceneMotionLocals, plane_count, plane_count, 0x1E);
GAME_FIELD_AT(SceneMotionLocals, mesh_retries, mesh_retries, 0x20);
GAME_FIELD_AT(SceneMotionLocals, player_x_fraction, player_x_fraction, 0x22);
GAME_FIELD_AT(SceneMotionLocals, player_height, player_height, 0x26);
GAME_FIELD_AT(SceneMotionLocals, extent, extent, 0x2A);
GAME_FIELD_AT(SceneMotionLocals, reference, reference, 0x2C);
GAME_FIELD_AT(SceneMotionLocals, records_seen, records_seen, 0x32);
GAME_FIELD_AT(SceneMotionLocals, visited, visited, 0x34);
GAME_FIELD_AT(SceneMotionLocals, limit, limit, 0x36);
GAME_FIELD_AT(SceneMotionLocals, model_flags, model_flags, 0x38);
GAME_FIELD_AT(SceneMotionLocals, head, head, 0x3A);
GAME_FIELD_AT(SceneMotionLocals, argument_index, argument_index, 0x44);

/* The stack frame project_scene_motion works in
 * (flight/flight_motion_helpers.c): arguments above the frame base, locals
 * below it. */
typedef struct GAME_PACKED ProjectSceneMotionFrame {
    uint32_t saved_frame; /* +00: the caller's frame pointer */
    uint32_t return_address; /* +04 */
    uint32_t slot_index; /* +08 */
} ProjectSceneMotionFrame;
GAME_RECORD_SIZE(ProjectSceneMotionFrame, 0x0C);
GAME_FIELD_AT(ProjectSceneMotionFrame, slot_index, slot_index, 0x08);

/* The stack frame normalise_flight_record_direction works in
 * (flight/flight_record_actions.c): arguments above the frame base, locals
 * below it. */
typedef struct GAME_PACKED NormaliseFlightRecordDirectionFrame {
    uint32_t saved_frame; /* +00: the caller's frame pointer */
    uint32_t return_address; /* +04 */
    uint32_t length_word; /* +08 */
    uint32_t vector_x; /* +0C */
    uint32_t vector_y; /* +10 */
    uint32_t vector_z; /* +14 */
} NormaliseFlightRecordDirectionFrame;
GAME_RECORD_SIZE(NormaliseFlightRecordDirectionFrame, 0x18);
GAME_FIELD_AT(NormaliseFlightRecordDirectionFrame, length_word, length_word, 0x08);
GAME_FIELD_AT(NormaliseFlightRecordDirectionFrame, vector_x, vector_x, 0x0C);
GAME_FIELD_AT(NormaliseFlightRecordDirectionFrame, vector_y, vector_y, 0x10);
GAME_FIELD_AT(NormaliseFlightRecordDirectionFrame, vector_z, vector_z, 0x14);

/* The stack frame start_control_record_alert works in
 * (flight/record_control_actions.c): arguments above the frame base, locals
 * below it. */
typedef struct GAME_PACKED StartControlRecordAlertFrame {
    uint32_t saved_frame; /* +00: the caller's frame pointer */
    uint32_t return_address; /* +04 */
    uint32_t loop_count; /* +08: written into the voice's loop counters (VOICE_LOOP_COUNTERS, +24): the alert repeats 6 times */
    uint32_t volume; /* +0C: the integer part of the alert's volume (30 or 22), written shifted into the volume step */
} StartControlRecordAlertFrame;
GAME_RECORD_SIZE(StartControlRecordAlertFrame, 0x10);
GAME_FIELD_AT(StartControlRecordAlertFrame, loop_count, loop_count, 0x08);
GAME_FIELD_AT(StartControlRecordAlertFrame, volume, volume, 0x0C);

GAME_PACK_END
#endif
