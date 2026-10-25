#ifndef FA18_FLIGHT_FRAME_LAYOUTS_H
#define FA18_FLIGHT_FRAME_LAYOUTS_H
#include "game/records.h"

/* Stack-frame layouts of the original routines in flight/: arguments above the frame pointer, locals below it. */

#include "game/record.h"

/* The locals of collide_scene_motion (C266AE), which scene_reference_distance (its child) shares: the structure starts at
 * the original's A6 minus 60 and ends with the record index it was handed, so the base address a pointer to it
 * carries is 60 bytes in. Several fields overlap as they do in the 68000 code (a long cleared over two words). */
typedef struct GAME_PACKED SceneMotionLocals {
    int32_t shift_z;                    /* -3C: the cell offset in z, scaled to the position's fraction */
    int32_t shift_x;                    /* -38 */
    uint8_t unknown_34[22];
    uint16_t plane_count;               /* -1E: the plane tests left for the current model */
    uint16_t mesh_retries;              /* -1C: starts at 8 */
    uint16_t player_x_fraction;         /* -1A: the player's x fraction, copied at the start */
    uint8_t unknown_18[2];
    union GAME_PACKED {
        uint32_t player_height;         /* -16 */
        struct GAME_PACKED {
            uint8_t unknown_16[2];
            uint16_t player_z_fraction; /* -14: overwrites the low half of the height copy, as the original does */
        } s16;
    } u16;
    uint8_t unknown_12[8];
    union GAME_PACKED {
        uint32_t counters;              /* -0A: cleared as one long */
        struct GAME_PACKED {
            uint16_t records_seen;      /* -0A: record descriptors visited (at most 6) */
            uint16_t visited;           /* -08: descriptors scanned */
        } s0A;
    } u0A;
    uint16_t limit;                     /* -06: the number of descriptors to scan (emitted count) */
    uint8_t model_flags;                /* -04: the model's flag byte (bit 4 the convex mesh test) */
    uint8_t unknown_03[1];
    union GAME_PACKED {
        uint16_t head;                  /* -02: the placement head word */
        struct GAME_PACKED {
            uint8_t head_index;         /* -02: its first byte, as the 68000 holds it */
            uint8_t head_flags;         /* -01: its second byte (bit 4 a record, bit 6 skip) */
        } s02;
    } u02;
    uint8_t unknown_3C[8];
    uint32_t argument_index;            /* +08 from A6: the record index the routine was handed */
} SceneMotionLocals;
GAME_RECORD_SIZE(SceneMotionLocals, 0x48);
GAME_FIELD_AT(SceneMotionLocals, shift_z, shift_z, 0x00);
GAME_FIELD_AT(SceneMotionLocals, shift_x, shift_x, 0x04);
GAME_FIELD_AT(SceneMotionLocals, plane_count, plane_count, 0x1E);
GAME_FIELD_AT(SceneMotionLocals, mesh_retries, mesh_retries, 0x20);
GAME_FIELD_AT(SceneMotionLocals, player_x_fraction, player_x_fraction, 0x22);
GAME_FIELD_AT(SceneMotionLocals, player_height, u16.player_height, 0x26);
GAME_FIELD_AT(SceneMotionLocals, player_z_fraction, u16.s16.player_z_fraction, 0x28);
GAME_FIELD_AT(SceneMotionLocals, records_seen, u0A.s0A.records_seen, 0x32);
GAME_FIELD_AT(SceneMotionLocals, visited, u0A.s0A.visited, 0x34);
GAME_FIELD_AT(SceneMotionLocals, limit, limit, 0x36);
GAME_FIELD_AT(SceneMotionLocals, model_flags, model_flags, 0x38);
GAME_FIELD_AT(SceneMotionLocals, head, u02.head, 0x3A);
GAME_FIELD_AT(SceneMotionLocals, head_index, u02.s02.head_index, 0x3A);
GAME_FIELD_AT(SceneMotionLocals, head_flags, u02.s02.head_flags, 0x3B);
GAME_FIELD_AT(SceneMotionLocals, argument_index, argument_index, 0x44);

/* The stack frame project_scene_motion works in
 * (flight/flight_motion_helpers.c): arguments above the frame base, locals
 * below it. */
typedef struct GAME_PACKED ProjectSceneMotionFrame {
    uint8_t unknown_00[8];
    uint32_t f08; /* +08 */
} ProjectSceneMotionFrame;
GAME_RECORD_SIZE(ProjectSceneMotionFrame, 0x0C);
GAME_FIELD_AT(ProjectSceneMotionFrame, f08, f08, 0x08);

/* The stack frame normalise_flight_record_direction works in
 * (flight/flight_record_actions.c): arguments above the frame base, locals
 * below it. */
typedef struct GAME_PACKED NormaliseFlightRecordDirectionFrame {
    uint8_t unknown_00[8];
    union GAME_PACKED {
        uint32_t f08l;
        uint16_t f08w;
    } u08; /* +08 */
    uint32_t f0C; /* +0C */
    uint32_t f10; /* +10 */
    uint32_t f14; /* +14 */
} NormaliseFlightRecordDirectionFrame;
GAME_RECORD_SIZE(NormaliseFlightRecordDirectionFrame, 0x18);
GAME_FIELD_AT(NormaliseFlightRecordDirectionFrame, f08l, u08.f08l, 0x08);
GAME_FIELD_AT(NormaliseFlightRecordDirectionFrame, f08w, u08.f08w, 0x08);
GAME_FIELD_AT(NormaliseFlightRecordDirectionFrame, f0C, f0C, 0x0C);
GAME_FIELD_AT(NormaliseFlightRecordDirectionFrame, f10, f10, 0x10);
GAME_FIELD_AT(NormaliseFlightRecordDirectionFrame, f14, f14, 0x14);

/* The stack frame start_control_record_alert works in
 * (flight/record_control_actions.c): arguments above the frame base, locals
 * below it. */
typedef struct GAME_PACKED StartControlRecordAlertFrame {
    uint8_t unknown_00[8];
    uint32_t f08; /* +08 */
    uint32_t f0C; /* +0C */
} StartControlRecordAlertFrame;
GAME_RECORD_SIZE(StartControlRecordAlertFrame, 0x10);
GAME_FIELD_AT(StartControlRecordAlertFrame, f08, f08, 0x08);
GAME_FIELD_AT(StartControlRecordAlertFrame, f0C, f0C, 0x0C);

#endif
