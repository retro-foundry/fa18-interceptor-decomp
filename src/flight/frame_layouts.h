#ifndef FA18_FLIGHT_FRAME_LAYOUTS_H
#define FA18_FLIGHT_FRAME_LAYOUTS_H
#include "game/records.h"

/* Stack-frame layouts of the original routines in flight/: arguments above the frame pointer, locals below it. */

#include "game/record.h"

/* The stack frame collide_scene_motion works in (flight/flight_dynamics.c):
 * arguments above the frame base, locals below it. */
typedef struct GAME_PACKED CollideSceneMotionFrame {
    uint32_t l3C; /* +00 */
    uint32_t l38; /* +04 */
    uint8_t unknown_08[22];
    uint16_t l1E; /* +1E */
    uint16_t l1C; /* +20 */
    uint8_t unknown_22[16];
    uint16_t l0A; /* +32 */
    uint16_t l08; /* +34 */
    uint16_t l06; /* +36 */
    uint8_t l04; /* +38 */
    uint8_t unknown_39[1];
    uint8_t l02; /* +3A */
    uint8_t unknown_3B[9];
    uint32_t f08; /* +44 */
} CollideSceneMotionFrame;
GAME_RECORD_SIZE(CollideSceneMotionFrame, 0x48);
/* The base address points 0x3C bytes into CollideSceneMotionFrame: locals lie below it. */
GAME_FIELD_AT(CollideSceneMotionFrame, l3C, l3C, 0x00);
GAME_FIELD_AT(CollideSceneMotionFrame, l38, l38, 0x04);
GAME_FIELD_AT(CollideSceneMotionFrame, l1E, l1E, 0x1E);
GAME_FIELD_AT(CollideSceneMotionFrame, l1C, l1C, 0x20);
GAME_FIELD_AT(CollideSceneMotionFrame, l0A, l0A, 0x32);
GAME_FIELD_AT(CollideSceneMotionFrame, l08, l08, 0x34);
GAME_FIELD_AT(CollideSceneMotionFrame, l06, l06, 0x36);
GAME_FIELD_AT(CollideSceneMotionFrame, l04, l04, 0x38);
GAME_FIELD_AT(CollideSceneMotionFrame, l02, l02, 0x3A);
GAME_FIELD_AT(CollideSceneMotionFrame, f08, f08, 0x44);

/* The stack frame scene_reference_distance works in
 * (flight/flight_dynamics.c): arguments above the frame base, locals below
 * it. */
typedef struct GAME_PACKED SceneReferenceDistanceFrame {
    uint16_t l1A; /* +00 */
    uint8_t unknown_02[2];
    union GAME_PACKED {
        uint32_t l16;
        struct GAME_PACKED {
            uint8_t unknown_04[2];
            uint16_t l14;
        } s04;
    } u04; /* +04 */
} SceneReferenceDistanceFrame;
GAME_RECORD_SIZE(SceneReferenceDistanceFrame, 0x08);
/* The base address points 0x1A bytes into SceneReferenceDistanceFrame: locals lie below it. */
GAME_FIELD_AT(SceneReferenceDistanceFrame, l1A, l1A, 0x00);
GAME_FIELD_AT(SceneReferenceDistanceFrame, l16, u04.l16, 0x04);
GAME_FIELD_AT(SceneReferenceDistanceFrame, l14, u04.s04.l14, 0x06);

/* The stack frame component_faces works in (flight/flight_motion_helpers.c):
 * arguments above the frame base, locals below it. */
typedef struct GAME_PACKED ComponentFacesFrame {
    int16_t l5A; /* +00 */
    uint8_t unknown_02[22];
    int16_t l42; /* +18 */
} ComponentFacesFrame;
GAME_RECORD_SIZE(ComponentFacesFrame, 0x1A);
/* The base address points 0x5A bytes into ComponentFacesFrame: locals lie below it. */
GAME_FIELD_AT(ComponentFacesFrame, l5A, l5A, 0x00);
GAME_FIELD_AT(ComponentFacesFrame, l42, l42, 0x18);

/* The stack frame project_scene_motion works in
 * (flight/flight_motion_helpers.c): arguments above the frame base, locals
 * below it. */
typedef struct GAME_PACKED ProjectSceneMotionFrame {
    uint8_t unknown_00[8];
    uint32_t f08; /* +08 */
} ProjectSceneMotionFrame;
GAME_RECORD_SIZE(ProjectSceneMotionFrame, 0x0C);
GAME_FIELD_AT(ProjectSceneMotionFrame, f08, f08, 0x08);

/* The stack frame test_face_motion works in
 * (flight/flight_motion_helpers.c): arguments above the frame base, locals
 * below it. */
typedef struct GAME_PACKED TestFaceMotionFrame {
    uint16_t l3E; /* +00 */
} TestFaceMotionFrame;
GAME_RECORD_SIZE(TestFaceMotionFrame, 0x02);
/* The base address points 0x3E bytes into TestFaceMotionFrame: locals lie below it. */
GAME_FIELD_AT(TestFaceMotionFrame, l3E, l3E, 0x00);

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
