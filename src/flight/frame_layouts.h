#ifndef FA18_FLIGHT_FRAME_LAYOUTS_H
#define FA18_FLIGHT_FRAME_LAYOUTS_H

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
#define CollideSceneMotionFrame_at_l3C(b) ((gaddr)(b) - 0x3Cu)
#define CollideSceneMotionFrame_get_l3C(b) rd_u32(CollideSceneMotionFrame_at_l3C(b))
#define CollideSceneMotionFrame_set_l3C(b, ...) wr_u32(CollideSceneMotionFrame_at_l3C(b), __VA_ARGS__)
#define CollideSceneMotionFrame_at_l38(b) ((gaddr)(b) - 0x38u)
#define CollideSceneMotionFrame_get_l38(b) rd_u32(CollideSceneMotionFrame_at_l38(b))
#define CollideSceneMotionFrame_set_l38(b, ...) wr_u32(CollideSceneMotionFrame_at_l38(b), __VA_ARGS__)
#define CollideSceneMotionFrame_at_l1E(b) ((gaddr)(b) - 0x1Eu)
#define CollideSceneMotionFrame_get_l1E(b) rd_u16(CollideSceneMotionFrame_at_l1E(b))
#define CollideSceneMotionFrame_set_l1E(b, ...) wr_u16(CollideSceneMotionFrame_at_l1E(b), __VA_ARGS__)
#define CollideSceneMotionFrame_at_l1C(b) ((gaddr)(b) - 0x1Cu)
#define CollideSceneMotionFrame_get_l1C(b) rd_u16(CollideSceneMotionFrame_at_l1C(b))
#define CollideSceneMotionFrame_set_l1C(b, ...) wr_u16(CollideSceneMotionFrame_at_l1C(b), __VA_ARGS__)
#define CollideSceneMotionFrame_at_l0A(b) ((gaddr)(b) - 0x0Au)
#define CollideSceneMotionFrame_get_l0A(b) rd_u16(CollideSceneMotionFrame_at_l0A(b))
#define CollideSceneMotionFrame_set_l0A(b, ...) wr_u16(CollideSceneMotionFrame_at_l0A(b), __VA_ARGS__)
#define CollideSceneMotionFrame_at_l08(b) ((gaddr)(b) - 0x08u)
#define CollideSceneMotionFrame_get_l08(b) rd_u16(CollideSceneMotionFrame_at_l08(b))
#define CollideSceneMotionFrame_set_l08(b, ...) wr_u16(CollideSceneMotionFrame_at_l08(b), __VA_ARGS__)
#define CollideSceneMotionFrame_at_l06(b) ((gaddr)(b) - 0x06u)
#define CollideSceneMotionFrame_get_l06(b) rd_u16(CollideSceneMotionFrame_at_l06(b))
#define CollideSceneMotionFrame_set_l06(b, ...) wr_u16(CollideSceneMotionFrame_at_l06(b), __VA_ARGS__)
#define CollideSceneMotionFrame_at_l04(b) ((gaddr)(b) - 0x04u)
#define CollideSceneMotionFrame_get_l04(b) rd_u8(CollideSceneMotionFrame_at_l04(b))
#define CollideSceneMotionFrame_set_l04(b, ...) wr_u8(CollideSceneMotionFrame_at_l04(b), __VA_ARGS__)
#define CollideSceneMotionFrame_at_l02(b) ((gaddr)(b) - 0x02u)
#define CollideSceneMotionFrame_get_l02(b) rd_u8(CollideSceneMotionFrame_at_l02(b))
#define CollideSceneMotionFrame_set_l02(b, ...) wr_u8(CollideSceneMotionFrame_at_l02(b), __VA_ARGS__)
#define CollideSceneMotionFrame_at_f08(b) ((gaddr)(b) + 0x08u)
#define CollideSceneMotionFrame_get_f08(b) rd_u32(CollideSceneMotionFrame_at_f08(b))
#define CollideSceneMotionFrame_set_f08(b, ...) wr_u32(CollideSceneMotionFrame_at_f08(b), __VA_ARGS__)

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
#define SceneReferenceDistanceFrame_at_l1A(b) ((gaddr)(b) - 0x1Au)
#define SceneReferenceDistanceFrame_get_l1A(b) rd_u16(SceneReferenceDistanceFrame_at_l1A(b))
#define SceneReferenceDistanceFrame_set_l1A(b, ...) wr_u16(SceneReferenceDistanceFrame_at_l1A(b), __VA_ARGS__)
#define SceneReferenceDistanceFrame_at_l16(b) ((gaddr)(b) - 0x16u)
#define SceneReferenceDistanceFrame_get_l16(b) rd_u32(SceneReferenceDistanceFrame_at_l16(b))
#define SceneReferenceDistanceFrame_set_l16(b, ...) wr_u32(SceneReferenceDistanceFrame_at_l16(b), __VA_ARGS__)
#define SceneReferenceDistanceFrame_at_l14(b) ((gaddr)(b) - 0x14u)
#define SceneReferenceDistanceFrame_get_l14(b) rd_u16(SceneReferenceDistanceFrame_at_l14(b))
#define SceneReferenceDistanceFrame_set_l14(b, ...) wr_u16(SceneReferenceDistanceFrame_at_l14(b), __VA_ARGS__)

/* The stack frame candidate_plane_run works in (flight/flight_geometry.c):
 * arguments above the frame base, locals below it. */
typedef struct GAME_PACKED CandidatePlaneRunFrame {
    uint16_t l1E; /* +00 */
} CandidatePlaneRunFrame;
GAME_RECORD_SIZE(CandidatePlaneRunFrame, 0x02);
/* The base address points 0x1E bytes into CandidatePlaneRunFrame: locals lie below it. */
GAME_FIELD_AT(CandidatePlaneRunFrame, l1E, l1E, 0x00);
#define CandidatePlaneRunFrame_at_l1E(b) ((gaddr)(b) - 0x1Eu)
#define CandidatePlaneRunFrame_get_l1E(b) rd_u16(CandidatePlaneRunFrame_at_l1E(b))
#define CandidatePlaneRunFrame_set_l1E(b, ...) wr_u16(CandidatePlaneRunFrame_at_l1E(b), __VA_ARGS__)

/* The stack frame candidate_relative_edge_point works in
 * (flight/flight_geometry.c): arguments above the frame base, locals below
 * it. */
typedef struct GAME_PACKED CandidateRelativeEdgePointFrame {
    uint16_t l5A; /* +00 */
    uint8_t unknown_02[22];
    uint16_t l42; /* +18 */
} CandidateRelativeEdgePointFrame;
GAME_RECORD_SIZE(CandidateRelativeEdgePointFrame, 0x1A);
/* The base address points 0x5A bytes into CandidateRelativeEdgePointFrame: locals lie below it. */
GAME_FIELD_AT(CandidateRelativeEdgePointFrame, l5A, l5A, 0x00);
GAME_FIELD_AT(CandidateRelativeEdgePointFrame, l42, l42, 0x18);
#define CandidateRelativeEdgePointFrame_at_l5A(b) ((gaddr)(b) - 0x5Au)
#define CandidateRelativeEdgePointFrame_get_l5A(b) rd_u16(CandidateRelativeEdgePointFrame_at_l5A(b))
#define CandidateRelativeEdgePointFrame_set_l5A(b, ...) wr_u16(CandidateRelativeEdgePointFrame_at_l5A(b), __VA_ARGS__)
#define CandidateRelativeEdgePointFrame_at_l42(b) ((gaddr)(b) - 0x42u)
#define CandidateRelativeEdgePointFrame_get_l42(b) rd_u16(CandidateRelativeEdgePointFrame_at_l42(b))
#define CandidateRelativeEdgePointFrame_set_l42(b, ...) wr_u16(CandidateRelativeEdgePointFrame_at_l42(b), __VA_ARGS__)

/* The stack frame candidate_special_point works in
 * (flight/flight_geometry.c): arguments above the frame base, locals below
 * it. */
typedef struct GAME_PACKED CandidateSpecialPointFrame {
    uint32_t l3C; /* +00 */
    uint32_t l38; /* +04 */
} CandidateSpecialPointFrame;
GAME_RECORD_SIZE(CandidateSpecialPointFrame, 0x08);
/* The base address points 0x3C bytes into CandidateSpecialPointFrame: locals lie below it. */
GAME_FIELD_AT(CandidateSpecialPointFrame, l3C, l3C, 0x00);
GAME_FIELD_AT(CandidateSpecialPointFrame, l38, l38, 0x04);
#define CandidateSpecialPointFrame_at_l3C(b) ((gaddr)(b) - 0x3Cu)
#define CandidateSpecialPointFrame_get_l3C(b) rd_u32(CandidateSpecialPointFrame_at_l3C(b))
#define CandidateSpecialPointFrame_set_l3C(b, ...) wr_u32(CandidateSpecialPointFrame_at_l3C(b), __VA_ARGS__)
#define CandidateSpecialPointFrame_at_l38(b) ((gaddr)(b) - 0x38u)
#define CandidateSpecialPointFrame_get_l38(b) rd_u32(CandidateSpecialPointFrame_at_l38(b))
#define CandidateSpecialPointFrame_set_l38(b, ...) wr_u32(CandidateSpecialPointFrame_at_l38(b), __VA_ARGS__)

/* The stack frame test_candidate_faces_complete works in
 * (flight/flight_geometry.c): arguments above the frame base, locals below
 * it. */
typedef struct GAME_PACKED TestCandidateFacesCompleteFrame {
    uint16_t l5A; /* +00 */
    uint8_t unknown_02[22];
    uint16_t l42; /* +18 */
} TestCandidateFacesCompleteFrame;
GAME_RECORD_SIZE(TestCandidateFacesCompleteFrame, 0x1A);
/* The base address points 0x5A bytes into TestCandidateFacesCompleteFrame: locals lie below it. */
GAME_FIELD_AT(TestCandidateFacesCompleteFrame, l5A, l5A, 0x00);
GAME_FIELD_AT(TestCandidateFacesCompleteFrame, l42, l42, 0x18);
#define TestCandidateFacesCompleteFrame_at_l5A(b) ((gaddr)(b) - 0x5Au)
#define TestCandidateFacesCompleteFrame_get_l5A(b) rd_u16(TestCandidateFacesCompleteFrame_at_l5A(b))
#define TestCandidateFacesCompleteFrame_set_l5A(b, ...) wr_u16(TestCandidateFacesCompleteFrame_at_l5A(b), __VA_ARGS__)
#define TestCandidateFacesCompleteFrame_at_l42(b) ((gaddr)(b) - 0x42u)
#define TestCandidateFacesCompleteFrame_get_l42(b) rd_u16(TestCandidateFacesCompleteFrame_at_l42(b))
#define TestCandidateFacesCompleteFrame_set_l42(b, ...) wr_u16(TestCandidateFacesCompleteFrame_at_l42(b), __VA_ARGS__)

/* The stack frame update_candidate_record_complete works in
 * (flight/flight_geometry.c): arguments above the frame base, locals below
 * it. */
typedef struct GAME_PACKED UpdateCandidateRecordCompleteFrame {
    uint16_t l5A; /* +00 */
    uint32_t l58; /* +02 */
    uint32_t l54; /* +06 */
    uint32_t l50; /* +0A */
    uint8_t unknown_0E[2];
    uint16_t l4A; /* +10 */
    uint16_t l48; /* +12 */
    uint16_t l46; /* +14 */
    int16_t l44; /* +16 */
    uint16_t l42; /* +18 */
    uint16_t l40; /* +1A */
    uint8_t unknown_1C[2];
    uint32_t l3C; /* +1E */
    uint32_t l38; /* +22 */
    uint16_t l34; /* +26 */
    uint16_t l32; /* +28 */
    uint8_t unknown_2A[14];
    uint8_t l22; /* +38 */
    uint8_t unknown_39[7];
    uint8_t l1A; /* +40 */
    uint8_t unknown_41[17];
    uint16_t l08; /* +52 */
    uint16_t l06; /* +54 */
} UpdateCandidateRecordCompleteFrame;
GAME_RECORD_SIZE(UpdateCandidateRecordCompleteFrame, 0x56);
/* The base address points 0x5A bytes into UpdateCandidateRecordCompleteFrame: locals lie below it. */
GAME_FIELD_AT(UpdateCandidateRecordCompleteFrame, l5A, l5A, 0x00);
GAME_FIELD_AT(UpdateCandidateRecordCompleteFrame, l58, l58, 0x02);
GAME_FIELD_AT(UpdateCandidateRecordCompleteFrame, l54, l54, 0x06);
GAME_FIELD_AT(UpdateCandidateRecordCompleteFrame, l50, l50, 0x0A);
GAME_FIELD_AT(UpdateCandidateRecordCompleteFrame, l4A, l4A, 0x10);
GAME_FIELD_AT(UpdateCandidateRecordCompleteFrame, l48, l48, 0x12);
GAME_FIELD_AT(UpdateCandidateRecordCompleteFrame, l46, l46, 0x14);
GAME_FIELD_AT(UpdateCandidateRecordCompleteFrame, l44, l44, 0x16);
GAME_FIELD_AT(UpdateCandidateRecordCompleteFrame, l42, l42, 0x18);
GAME_FIELD_AT(UpdateCandidateRecordCompleteFrame, l40, l40, 0x1A);
GAME_FIELD_AT(UpdateCandidateRecordCompleteFrame, l3C, l3C, 0x1E);
GAME_FIELD_AT(UpdateCandidateRecordCompleteFrame, l38, l38, 0x22);
GAME_FIELD_AT(UpdateCandidateRecordCompleteFrame, l34, l34, 0x26);
GAME_FIELD_AT(UpdateCandidateRecordCompleteFrame, l32, l32, 0x28);
GAME_FIELD_AT(UpdateCandidateRecordCompleteFrame, l22, l22, 0x38);
GAME_FIELD_AT(UpdateCandidateRecordCompleteFrame, l1A, l1A, 0x40);
GAME_FIELD_AT(UpdateCandidateRecordCompleteFrame, l08, l08, 0x52);
GAME_FIELD_AT(UpdateCandidateRecordCompleteFrame, l06, l06, 0x54);
#define UpdateCandidateRecordCompleteFrame_at_l5A(b) ((gaddr)(b) - 0x5Au)
#define UpdateCandidateRecordCompleteFrame_get_l5A(b) rd_u16(UpdateCandidateRecordCompleteFrame_at_l5A(b))
#define UpdateCandidateRecordCompleteFrame_set_l5A(b, ...) wr_u16(UpdateCandidateRecordCompleteFrame_at_l5A(b), __VA_ARGS__)
#define UpdateCandidateRecordCompleteFrame_at_l58(b) ((gaddr)(b) - 0x58u)
#define UpdateCandidateRecordCompleteFrame_get_l58(b) rd_u32(UpdateCandidateRecordCompleteFrame_at_l58(b))
#define UpdateCandidateRecordCompleteFrame_set_l58(b, ...) wr_u32(UpdateCandidateRecordCompleteFrame_at_l58(b), __VA_ARGS__)
#define UpdateCandidateRecordCompleteFrame_at_l54(b) ((gaddr)(b) - 0x54u)
#define UpdateCandidateRecordCompleteFrame_get_l54(b) rd_u32(UpdateCandidateRecordCompleteFrame_at_l54(b))
#define UpdateCandidateRecordCompleteFrame_set_l54(b, ...) wr_u32(UpdateCandidateRecordCompleteFrame_at_l54(b), __VA_ARGS__)
#define UpdateCandidateRecordCompleteFrame_at_l50(b) ((gaddr)(b) - 0x50u)
#define UpdateCandidateRecordCompleteFrame_get_l50(b) rd_u32(UpdateCandidateRecordCompleteFrame_at_l50(b))
#define UpdateCandidateRecordCompleteFrame_set_l50(b, ...) wr_u32(UpdateCandidateRecordCompleteFrame_at_l50(b), __VA_ARGS__)
#define UpdateCandidateRecordCompleteFrame_at_l4A(b) ((gaddr)(b) - 0x4Au)
#define UpdateCandidateRecordCompleteFrame_get_l4A(b) rd_u16(UpdateCandidateRecordCompleteFrame_at_l4A(b))
#define UpdateCandidateRecordCompleteFrame_set_l4A(b, ...) wr_u16(UpdateCandidateRecordCompleteFrame_at_l4A(b), __VA_ARGS__)
#define UpdateCandidateRecordCompleteFrame_at_l48(b) ((gaddr)(b) - 0x48u)
#define UpdateCandidateRecordCompleteFrame_get_l48(b) rd_u16(UpdateCandidateRecordCompleteFrame_at_l48(b))
#define UpdateCandidateRecordCompleteFrame_set_l48(b, ...) wr_u16(UpdateCandidateRecordCompleteFrame_at_l48(b), __VA_ARGS__)
#define UpdateCandidateRecordCompleteFrame_at_l46(b) ((gaddr)(b) - 0x46u)
#define UpdateCandidateRecordCompleteFrame_get_l46(b) rd_u16(UpdateCandidateRecordCompleteFrame_at_l46(b))
#define UpdateCandidateRecordCompleteFrame_set_l46(b, ...) wr_u16(UpdateCandidateRecordCompleteFrame_at_l46(b), __VA_ARGS__)
#define UpdateCandidateRecordCompleteFrame_at_l44(b) ((gaddr)(b) - 0x44u)
#define UpdateCandidateRecordCompleteFrame_get_l44(b) rd_s16(UpdateCandidateRecordCompleteFrame_at_l44(b))
#define UpdateCandidateRecordCompleteFrame_set_l44(b, ...) wr_s16(UpdateCandidateRecordCompleteFrame_at_l44(b), __VA_ARGS__)
#define UpdateCandidateRecordCompleteFrame_at_l42(b) ((gaddr)(b) - 0x42u)
#define UpdateCandidateRecordCompleteFrame_get_l42(b) rd_u16(UpdateCandidateRecordCompleteFrame_at_l42(b))
#define UpdateCandidateRecordCompleteFrame_set_l42(b, ...) wr_u16(UpdateCandidateRecordCompleteFrame_at_l42(b), __VA_ARGS__)
#define UpdateCandidateRecordCompleteFrame_at_l40(b) ((gaddr)(b) - 0x40u)
#define UpdateCandidateRecordCompleteFrame_get_l40(b) rd_u16(UpdateCandidateRecordCompleteFrame_at_l40(b))
#define UpdateCandidateRecordCompleteFrame_set_l40(b, ...) wr_u16(UpdateCandidateRecordCompleteFrame_at_l40(b), __VA_ARGS__)
#define UpdateCandidateRecordCompleteFrame_at_l3C(b) ((gaddr)(b) - 0x3Cu)
#define UpdateCandidateRecordCompleteFrame_get_l3C(b) rd_u32(UpdateCandidateRecordCompleteFrame_at_l3C(b))
#define UpdateCandidateRecordCompleteFrame_set_l3C(b, ...) wr_u32(UpdateCandidateRecordCompleteFrame_at_l3C(b), __VA_ARGS__)
#define UpdateCandidateRecordCompleteFrame_at_l38(b) ((gaddr)(b) - 0x38u)
#define UpdateCandidateRecordCompleteFrame_get_l38(b) rd_u32(UpdateCandidateRecordCompleteFrame_at_l38(b))
#define UpdateCandidateRecordCompleteFrame_set_l38(b, ...) wr_u32(UpdateCandidateRecordCompleteFrame_at_l38(b), __VA_ARGS__)
#define UpdateCandidateRecordCompleteFrame_at_l34(b) ((gaddr)(b) - 0x34u)
#define UpdateCandidateRecordCompleteFrame_get_l34(b) rd_u16(UpdateCandidateRecordCompleteFrame_at_l34(b))
#define UpdateCandidateRecordCompleteFrame_set_l34(b, ...) wr_u16(UpdateCandidateRecordCompleteFrame_at_l34(b), __VA_ARGS__)
#define UpdateCandidateRecordCompleteFrame_at_l32(b) ((gaddr)(b) - 0x32u)
#define UpdateCandidateRecordCompleteFrame_get_l32(b) rd_u16(UpdateCandidateRecordCompleteFrame_at_l32(b))
#define UpdateCandidateRecordCompleteFrame_set_l32(b, ...) wr_u16(UpdateCandidateRecordCompleteFrame_at_l32(b), __VA_ARGS__)
#define UpdateCandidateRecordCompleteFrame_at_l22(b) ((gaddr)(b) - 0x22u)
#define UpdateCandidateRecordCompleteFrame_get_l22(b) rd_u8(UpdateCandidateRecordCompleteFrame_at_l22(b))
#define UpdateCandidateRecordCompleteFrame_set_l22(b, ...) wr_u8(UpdateCandidateRecordCompleteFrame_at_l22(b), __VA_ARGS__)
#define UpdateCandidateRecordCompleteFrame_at_l1A(b) ((gaddr)(b) - 0x1Au)
#define UpdateCandidateRecordCompleteFrame_get_l1A(b) rd_u8(UpdateCandidateRecordCompleteFrame_at_l1A(b))
#define UpdateCandidateRecordCompleteFrame_set_l1A(b, ...) wr_u8(UpdateCandidateRecordCompleteFrame_at_l1A(b), __VA_ARGS__)
#define UpdateCandidateRecordCompleteFrame_at_l08(b) ((gaddr)(b) - 0x08u)
#define UpdateCandidateRecordCompleteFrame_get_l08(b) rd_u16(UpdateCandidateRecordCompleteFrame_at_l08(b))
#define UpdateCandidateRecordCompleteFrame_set_l08(b, ...) wr_u16(UpdateCandidateRecordCompleteFrame_at_l08(b), __VA_ARGS__)
#define UpdateCandidateRecordCompleteFrame_at_l06(b) ((gaddr)(b) - 0x06u)
#define UpdateCandidateRecordCompleteFrame_get_l06(b) rd_u16(UpdateCandidateRecordCompleteFrame_at_l06(b))
#define UpdateCandidateRecordCompleteFrame_set_l06(b, ...) wr_u16(UpdateCandidateRecordCompleteFrame_at_l06(b), __VA_ARGS__)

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
#define ComponentFacesFrame_at_l5A(b) ((gaddr)(b) - 0x5Au)
#define ComponentFacesFrame_get_l5A(b) rd_s16(ComponentFacesFrame_at_l5A(b))
#define ComponentFacesFrame_set_l5A(b, ...) wr_s16(ComponentFacesFrame_at_l5A(b), __VA_ARGS__)
#define ComponentFacesFrame_at_l42(b) ((gaddr)(b) - 0x42u)
#define ComponentFacesFrame_get_l42(b) rd_s16(ComponentFacesFrame_at_l42(b))
#define ComponentFacesFrame_set_l42(b, ...) wr_s16(ComponentFacesFrame_at_l42(b), __VA_ARGS__)

/* The stack frame project_scene_motion works in
 * (flight/flight_motion_helpers.c): arguments above the frame base, locals
 * below it. */
typedef struct GAME_PACKED ProjectSceneMotionFrame {
    uint8_t unknown_00[8];
    uint32_t f08; /* +08 */
} ProjectSceneMotionFrame;
GAME_RECORD_SIZE(ProjectSceneMotionFrame, 0x0C);
GAME_FIELD_AT(ProjectSceneMotionFrame, f08, f08, 0x08);
#define ProjectSceneMotionFrame_at_f08(b) ((gaddr)(b) + 0x08u)
#define ProjectSceneMotionFrame_get_f08(b) rd_u32(ProjectSceneMotionFrame_at_f08(b))
#define ProjectSceneMotionFrame_set_f08(b, ...) wr_u32(ProjectSceneMotionFrame_at_f08(b), __VA_ARGS__)

/* The stack frame test_face_motion works in
 * (flight/flight_motion_helpers.c): arguments above the frame base, locals
 * below it. */
typedef struct GAME_PACKED TestFaceMotionFrame {
    uint16_t l3E; /* +00 */
} TestFaceMotionFrame;
GAME_RECORD_SIZE(TestFaceMotionFrame, 0x02);
/* The base address points 0x3E bytes into TestFaceMotionFrame: locals lie below it. */
GAME_FIELD_AT(TestFaceMotionFrame, l3E, l3E, 0x00);
#define TestFaceMotionFrame_at_l3E(b) ((gaddr)(b) - 0x3Eu)
#define TestFaceMotionFrame_get_l3E(b) rd_u16(TestFaceMotionFrame_at_l3E(b))
#define TestFaceMotionFrame_set_l3E(b, ...) wr_u16(TestFaceMotionFrame_at_l3E(b), __VA_ARGS__)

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
#define NormaliseFlightRecordDirectionFrame_at_f08l(b) ((gaddr)(b) + 0x08u)
#define NormaliseFlightRecordDirectionFrame_get_f08l(b) rd_u32(NormaliseFlightRecordDirectionFrame_at_f08l(b))
#define NormaliseFlightRecordDirectionFrame_set_f08l(b, ...) wr_u32(NormaliseFlightRecordDirectionFrame_at_f08l(b), __VA_ARGS__)
#define NormaliseFlightRecordDirectionFrame_at_f08w(b) ((gaddr)(b) + 0x08u)
#define NormaliseFlightRecordDirectionFrame_get_f08w(b) rd_u16(NormaliseFlightRecordDirectionFrame_at_f08w(b))
#define NormaliseFlightRecordDirectionFrame_set_f08w(b, ...) wr_u16(NormaliseFlightRecordDirectionFrame_at_f08w(b), __VA_ARGS__)
#define NormaliseFlightRecordDirectionFrame_at_f0C(b) ((gaddr)(b) + 0x0Cu)
#define NormaliseFlightRecordDirectionFrame_get_f0C(b) rd_u32(NormaliseFlightRecordDirectionFrame_at_f0C(b))
#define NormaliseFlightRecordDirectionFrame_set_f0C(b, ...) wr_u32(NormaliseFlightRecordDirectionFrame_at_f0C(b), __VA_ARGS__)
#define NormaliseFlightRecordDirectionFrame_at_f10(b) ((gaddr)(b) + 0x10u)
#define NormaliseFlightRecordDirectionFrame_get_f10(b) rd_u32(NormaliseFlightRecordDirectionFrame_at_f10(b))
#define NormaliseFlightRecordDirectionFrame_set_f10(b, ...) wr_u32(NormaliseFlightRecordDirectionFrame_at_f10(b), __VA_ARGS__)
#define NormaliseFlightRecordDirectionFrame_at_f14(b) ((gaddr)(b) + 0x14u)
#define NormaliseFlightRecordDirectionFrame_get_f14(b) rd_u32(NormaliseFlightRecordDirectionFrame_at_f14(b))
#define NormaliseFlightRecordDirectionFrame_set_f14(b, ...) wr_u32(NormaliseFlightRecordDirectionFrame_at_f14(b), __VA_ARGS__)

/* The stack frame advance_main_loop_flight_controls works in
 * (flight/main_loop_flight_controls.c): arguments above the frame base,
 * locals below it. */
typedef struct GAME_PACKED AdvanceMainLoopFlightControlsFrame {
    uint32_t l34; /* +00 */
    uint32_t l30; /* +04 */
    uint32_t l2C; /* +08 */
    uint32_t l28; /* +0C */
    uint16_t l24; /* +10 */
    uint16_t l22; /* +12 */
    uint32_t l20; /* +14 */
    uint8_t unknown_18[8];
    uint32_t l14; /* +20 */
    uint32_t l10; /* +24 */
    uint16_t l0C; /* +28 */
    uint16_t l0A; /* +2A */
    uint16_t l08; /* +2C */
    uint16_t l06; /* +2E */
    uint16_t l04; /* +30 */
} AdvanceMainLoopFlightControlsFrame;
GAME_RECORD_SIZE(AdvanceMainLoopFlightControlsFrame, 0x32);
/* The base address points 0x34 bytes into AdvanceMainLoopFlightControlsFrame: locals lie below it. */
GAME_FIELD_AT(AdvanceMainLoopFlightControlsFrame, l34, l34, 0x00);
GAME_FIELD_AT(AdvanceMainLoopFlightControlsFrame, l30, l30, 0x04);
GAME_FIELD_AT(AdvanceMainLoopFlightControlsFrame, l2C, l2C, 0x08);
GAME_FIELD_AT(AdvanceMainLoopFlightControlsFrame, l28, l28, 0x0C);
GAME_FIELD_AT(AdvanceMainLoopFlightControlsFrame, l24, l24, 0x10);
GAME_FIELD_AT(AdvanceMainLoopFlightControlsFrame, l22, l22, 0x12);
GAME_FIELD_AT(AdvanceMainLoopFlightControlsFrame, l20, l20, 0x14);
GAME_FIELD_AT(AdvanceMainLoopFlightControlsFrame, l14, l14, 0x20);
GAME_FIELD_AT(AdvanceMainLoopFlightControlsFrame, l10, l10, 0x24);
GAME_FIELD_AT(AdvanceMainLoopFlightControlsFrame, l0C, l0C, 0x28);
GAME_FIELD_AT(AdvanceMainLoopFlightControlsFrame, l0A, l0A, 0x2A);
GAME_FIELD_AT(AdvanceMainLoopFlightControlsFrame, l08, l08, 0x2C);
GAME_FIELD_AT(AdvanceMainLoopFlightControlsFrame, l06, l06, 0x2E);
GAME_FIELD_AT(AdvanceMainLoopFlightControlsFrame, l04, l04, 0x30);
#define AdvanceMainLoopFlightControlsFrame_at_l34(b) ((gaddr)(b) - 0x34u)
#define AdvanceMainLoopFlightControlsFrame_get_l34(b) rd_u32(AdvanceMainLoopFlightControlsFrame_at_l34(b))
#define AdvanceMainLoopFlightControlsFrame_set_l34(b, ...) wr_u32(AdvanceMainLoopFlightControlsFrame_at_l34(b), __VA_ARGS__)
#define AdvanceMainLoopFlightControlsFrame_at_l30(b) ((gaddr)(b) - 0x30u)
#define AdvanceMainLoopFlightControlsFrame_get_l30(b) rd_u32(AdvanceMainLoopFlightControlsFrame_at_l30(b))
#define AdvanceMainLoopFlightControlsFrame_set_l30(b, ...) wr_u32(AdvanceMainLoopFlightControlsFrame_at_l30(b), __VA_ARGS__)
#define AdvanceMainLoopFlightControlsFrame_at_l2C(b) ((gaddr)(b) - 0x2Cu)
#define AdvanceMainLoopFlightControlsFrame_get_l2C(b) rd_u32(AdvanceMainLoopFlightControlsFrame_at_l2C(b))
#define AdvanceMainLoopFlightControlsFrame_set_l2C(b, ...) wr_u32(AdvanceMainLoopFlightControlsFrame_at_l2C(b), __VA_ARGS__)
#define AdvanceMainLoopFlightControlsFrame_at_l28(b) ((gaddr)(b) - 0x28u)
#define AdvanceMainLoopFlightControlsFrame_get_l28(b) rd_u32(AdvanceMainLoopFlightControlsFrame_at_l28(b))
#define AdvanceMainLoopFlightControlsFrame_set_l28(b, ...) wr_u32(AdvanceMainLoopFlightControlsFrame_at_l28(b), __VA_ARGS__)
#define AdvanceMainLoopFlightControlsFrame_at_l24(b) ((gaddr)(b) - 0x24u)
#define AdvanceMainLoopFlightControlsFrame_get_l24(b) rd_u16(AdvanceMainLoopFlightControlsFrame_at_l24(b))
#define AdvanceMainLoopFlightControlsFrame_set_l24(b, ...) wr_u16(AdvanceMainLoopFlightControlsFrame_at_l24(b), __VA_ARGS__)
#define AdvanceMainLoopFlightControlsFrame_at_l22(b) ((gaddr)(b) - 0x22u)
#define AdvanceMainLoopFlightControlsFrame_get_l22(b) rd_u16(AdvanceMainLoopFlightControlsFrame_at_l22(b))
#define AdvanceMainLoopFlightControlsFrame_set_l22(b, ...) wr_u16(AdvanceMainLoopFlightControlsFrame_at_l22(b), __VA_ARGS__)
#define AdvanceMainLoopFlightControlsFrame_at_l20(b) ((gaddr)(b) - 0x20u)
#define AdvanceMainLoopFlightControlsFrame_get_l20(b) rd_u32(AdvanceMainLoopFlightControlsFrame_at_l20(b))
#define AdvanceMainLoopFlightControlsFrame_set_l20(b, ...) wr_u32(AdvanceMainLoopFlightControlsFrame_at_l20(b), __VA_ARGS__)
#define AdvanceMainLoopFlightControlsFrame_at_l14(b) ((gaddr)(b) - 0x14u)
#define AdvanceMainLoopFlightControlsFrame_get_l14(b) rd_u32(AdvanceMainLoopFlightControlsFrame_at_l14(b))
#define AdvanceMainLoopFlightControlsFrame_set_l14(b, ...) wr_u32(AdvanceMainLoopFlightControlsFrame_at_l14(b), __VA_ARGS__)
#define AdvanceMainLoopFlightControlsFrame_at_l10(b) ((gaddr)(b) - 0x10u)
#define AdvanceMainLoopFlightControlsFrame_get_l10(b) rd_u32(AdvanceMainLoopFlightControlsFrame_at_l10(b))
#define AdvanceMainLoopFlightControlsFrame_set_l10(b, ...) wr_u32(AdvanceMainLoopFlightControlsFrame_at_l10(b), __VA_ARGS__)
#define AdvanceMainLoopFlightControlsFrame_at_l0C(b) ((gaddr)(b) - 0x0Cu)
#define AdvanceMainLoopFlightControlsFrame_get_l0C(b) rd_u16(AdvanceMainLoopFlightControlsFrame_at_l0C(b))
#define AdvanceMainLoopFlightControlsFrame_set_l0C(b, ...) wr_u16(AdvanceMainLoopFlightControlsFrame_at_l0C(b), __VA_ARGS__)
#define AdvanceMainLoopFlightControlsFrame_at_l0A(b) ((gaddr)(b) - 0x0Au)
#define AdvanceMainLoopFlightControlsFrame_get_l0A(b) rd_u16(AdvanceMainLoopFlightControlsFrame_at_l0A(b))
#define AdvanceMainLoopFlightControlsFrame_set_l0A(b, ...) wr_u16(AdvanceMainLoopFlightControlsFrame_at_l0A(b), __VA_ARGS__)
#define AdvanceMainLoopFlightControlsFrame_at_l08(b) ((gaddr)(b) - 0x08u)
#define AdvanceMainLoopFlightControlsFrame_get_l08(b) rd_u16(AdvanceMainLoopFlightControlsFrame_at_l08(b))
#define AdvanceMainLoopFlightControlsFrame_set_l08(b, ...) wr_u16(AdvanceMainLoopFlightControlsFrame_at_l08(b), __VA_ARGS__)
#define AdvanceMainLoopFlightControlsFrame_at_l06(b) ((gaddr)(b) - 0x06u)
#define AdvanceMainLoopFlightControlsFrame_get_l06(b) rd_u16(AdvanceMainLoopFlightControlsFrame_at_l06(b))
#define AdvanceMainLoopFlightControlsFrame_set_l06(b, ...) wr_u16(AdvanceMainLoopFlightControlsFrame_at_l06(b), __VA_ARGS__)
#define AdvanceMainLoopFlightControlsFrame_at_l04(b) ((gaddr)(b) - 0x04u)
#define AdvanceMainLoopFlightControlsFrame_get_l04(b) rd_u16(AdvanceMainLoopFlightControlsFrame_at_l04(b))
#define AdvanceMainLoopFlightControlsFrame_set_l04(b, ...) wr_u16(AdvanceMainLoopFlightControlsFrame_at_l04(b), __VA_ARGS__)

/* The stack frame normalise_main_loop_control_vector works in
 * (flight/main_loop_flight_controls.c): arguments above the frame base,
 * locals below it. */
typedef struct GAME_PACKED NormaliseMainLoopControlVectorFrame {
    uint16_t l02; /* +00 */
    uint8_t unknown_02[8];
    union GAME_PACKED {
        uint32_t f08l;
        uint16_t f08w;
    } u0A; /* +0A */
    uint32_t f0C; /* +0E */
    uint32_t f10; /* +12 */
    uint32_t f14; /* +16 */
} NormaliseMainLoopControlVectorFrame;
GAME_RECORD_SIZE(NormaliseMainLoopControlVectorFrame, 0x1A);
/* The base address points 0x2 bytes into NormaliseMainLoopControlVectorFrame: locals lie below it. */
GAME_FIELD_AT(NormaliseMainLoopControlVectorFrame, l02, l02, 0x00);
GAME_FIELD_AT(NormaliseMainLoopControlVectorFrame, f08l, u0A.f08l, 0x0A);
GAME_FIELD_AT(NormaliseMainLoopControlVectorFrame, f08w, u0A.f08w, 0x0A);
GAME_FIELD_AT(NormaliseMainLoopControlVectorFrame, f0C, f0C, 0x0E);
GAME_FIELD_AT(NormaliseMainLoopControlVectorFrame, f10, f10, 0x12);
GAME_FIELD_AT(NormaliseMainLoopControlVectorFrame, f14, f14, 0x16);
#define NormaliseMainLoopControlVectorFrame_at_l02(b) ((gaddr)(b) - 0x02u)
#define NormaliseMainLoopControlVectorFrame_get_l02(b) rd_u16(NormaliseMainLoopControlVectorFrame_at_l02(b))
#define NormaliseMainLoopControlVectorFrame_set_l02(b, ...) wr_u16(NormaliseMainLoopControlVectorFrame_at_l02(b), __VA_ARGS__)
#define NormaliseMainLoopControlVectorFrame_at_f08l(b) ((gaddr)(b) + 0x08u)
#define NormaliseMainLoopControlVectorFrame_get_f08l(b) rd_u32(NormaliseMainLoopControlVectorFrame_at_f08l(b))
#define NormaliseMainLoopControlVectorFrame_set_f08l(b, ...) wr_u32(NormaliseMainLoopControlVectorFrame_at_f08l(b), __VA_ARGS__)
#define NormaliseMainLoopControlVectorFrame_at_f08w(b) ((gaddr)(b) + 0x08u)
#define NormaliseMainLoopControlVectorFrame_get_f08w(b) rd_u16(NormaliseMainLoopControlVectorFrame_at_f08w(b))
#define NormaliseMainLoopControlVectorFrame_set_f08w(b, ...) wr_u16(NormaliseMainLoopControlVectorFrame_at_f08w(b), __VA_ARGS__)
#define NormaliseMainLoopControlVectorFrame_at_f0C(b) ((gaddr)(b) + 0x0Cu)
#define NormaliseMainLoopControlVectorFrame_get_f0C(b) rd_u32(NormaliseMainLoopControlVectorFrame_at_f0C(b))
#define NormaliseMainLoopControlVectorFrame_set_f0C(b, ...) wr_u32(NormaliseMainLoopControlVectorFrame_at_f0C(b), __VA_ARGS__)
#define NormaliseMainLoopControlVectorFrame_at_f10(b) ((gaddr)(b) + 0x10u)
#define NormaliseMainLoopControlVectorFrame_get_f10(b) rd_u32(NormaliseMainLoopControlVectorFrame_at_f10(b))
#define NormaliseMainLoopControlVectorFrame_set_f10(b, ...) wr_u32(NormaliseMainLoopControlVectorFrame_at_f10(b), __VA_ARGS__)
#define NormaliseMainLoopControlVectorFrame_at_f14(b) ((gaddr)(b) + 0x14u)
#define NormaliseMainLoopControlVectorFrame_get_f14(b) rd_u32(NormaliseMainLoopControlVectorFrame_at_f14(b))
#define NormaliseMainLoopControlVectorFrame_set_f14(b, ...) wr_u32(NormaliseMainLoopControlVectorFrame_at_f14(b), __VA_ARGS__)

/* The stack frame advance_control_record_action works in
 * (flight/record_control_actions.c): arguments above the frame base, locals
 * below it. */
typedef struct GAME_PACKED AdvanceControlRecordActionFrame {
    uint32_t l12; /* +00 */
    uint32_t l0E; /* +04 */
    uint32_t l0A; /* +08 */
    uint8_t unknown_0C[2];
    uint32_t l04; /* +0E */
} AdvanceControlRecordActionFrame;
GAME_RECORD_SIZE(AdvanceControlRecordActionFrame, 0x12);
/* The base address points 0x12 bytes into AdvanceControlRecordActionFrame: locals lie below it. */
GAME_FIELD_AT(AdvanceControlRecordActionFrame, l12, l12, 0x00);
GAME_FIELD_AT(AdvanceControlRecordActionFrame, l0E, l0E, 0x04);
GAME_FIELD_AT(AdvanceControlRecordActionFrame, l0A, l0A, 0x08);
GAME_FIELD_AT(AdvanceControlRecordActionFrame, l04, l04, 0x0E);
#define AdvanceControlRecordActionFrame_at_l12(b) ((gaddr)(b) - 0x12u)
#define AdvanceControlRecordActionFrame_get_l12(b) rd_u32(AdvanceControlRecordActionFrame_at_l12(b))
#define AdvanceControlRecordActionFrame_set_l12(b, ...) wr_u32(AdvanceControlRecordActionFrame_at_l12(b), __VA_ARGS__)
#define AdvanceControlRecordActionFrame_at_l0E(b) ((gaddr)(b) - 0x0Eu)
#define AdvanceControlRecordActionFrame_get_l0E(b) rd_u32(AdvanceControlRecordActionFrame_at_l0E(b))
#define AdvanceControlRecordActionFrame_set_l0E(b, ...) wr_u32(AdvanceControlRecordActionFrame_at_l0E(b), __VA_ARGS__)
#define AdvanceControlRecordActionFrame_at_l0A(b) ((gaddr)(b) - 0x0Au)
#define AdvanceControlRecordActionFrame_get_l0A(b) rd_u32(AdvanceControlRecordActionFrame_at_l0A(b))
#define AdvanceControlRecordActionFrame_set_l0A(b, ...) wr_u32(AdvanceControlRecordActionFrame_at_l0A(b), __VA_ARGS__)
#define AdvanceControlRecordActionFrame_at_l04(b) ((gaddr)(b) - 0x04u)
#define AdvanceControlRecordActionFrame_get_l04(b) rd_u32(AdvanceControlRecordActionFrame_at_l04(b))
#define AdvanceControlRecordActionFrame_set_l04(b, ...) wr_u32(AdvanceControlRecordActionFrame_at_l04(b), __VA_ARGS__)

/* The stack frame aim_control_record_action works in
 * (flight/record_control_actions.c): arguments above the frame base, locals
 * below it. */
typedef struct GAME_PACKED AimControlRecordActionFrame {
    uint16_t l14; /* +00 */
    uint8_t unknown_02[8];
    uint32_t l0A; /* +0A */
    uint16_t l06; /* +0E */
} AimControlRecordActionFrame;
GAME_RECORD_SIZE(AimControlRecordActionFrame, 0x10);
/* The base address points 0x14 bytes into AimControlRecordActionFrame: locals lie below it. */
GAME_FIELD_AT(AimControlRecordActionFrame, l14, l14, 0x00);
GAME_FIELD_AT(AimControlRecordActionFrame, l0A, l0A, 0x0A);
GAME_FIELD_AT(AimControlRecordActionFrame, l06, l06, 0x0E);
#define AimControlRecordActionFrame_at_l14(b) ((gaddr)(b) - 0x14u)
#define AimControlRecordActionFrame_get_l14(b) rd_u16(AimControlRecordActionFrame_at_l14(b))
#define AimControlRecordActionFrame_set_l14(b, ...) wr_u16(AimControlRecordActionFrame_at_l14(b), __VA_ARGS__)
#define AimControlRecordActionFrame_at_l0A(b) ((gaddr)(b) - 0x0Au)
#define AimControlRecordActionFrame_get_l0A(b) rd_u32(AimControlRecordActionFrame_at_l0A(b))
#define AimControlRecordActionFrame_set_l0A(b, ...) wr_u32(AimControlRecordActionFrame_at_l0A(b), __VA_ARGS__)
#define AimControlRecordActionFrame_at_l06(b) ((gaddr)(b) - 0x06u)
#define AimControlRecordActionFrame_get_l06(b) rd_u16(AimControlRecordActionFrame_at_l06(b))
#define AimControlRecordActionFrame_set_l06(b, ...) wr_u16(AimControlRecordActionFrame_at_l06(b), __VA_ARGS__)

/* The stack frame attenuate_control_record_offset works in
 * (flight/record_control_actions.c): arguments above the frame base, locals
 * below it. */
typedef struct GAME_PACKED AttenuateControlRecordOffsetFrame {
    uint16_t l04; /* +00 */
    uint8_t unknown_02[16];
    uint16_t f0E; /* +12 */
} AttenuateControlRecordOffsetFrame;
GAME_RECORD_SIZE(AttenuateControlRecordOffsetFrame, 0x14);
/* The base address points 0x4 bytes into AttenuateControlRecordOffsetFrame: locals lie below it. */
GAME_FIELD_AT(AttenuateControlRecordOffsetFrame, l04, l04, 0x00);
GAME_FIELD_AT(AttenuateControlRecordOffsetFrame, f0E, f0E, 0x12);
#define AttenuateControlRecordOffsetFrame_at_l04(b) ((gaddr)(b) - 0x04u)
#define AttenuateControlRecordOffsetFrame_get_l04(b) rd_u16(AttenuateControlRecordOffsetFrame_at_l04(b))
#define AttenuateControlRecordOffsetFrame_set_l04(b, ...) wr_u16(AttenuateControlRecordOffsetFrame_at_l04(b), __VA_ARGS__)
#define AttenuateControlRecordOffsetFrame_at_f0E(b) ((gaddr)(b) + 0x0Eu)
#define AttenuateControlRecordOffsetFrame_get_f0E(b) rd_u16(AttenuateControlRecordOffsetFrame_at_f0E(b))
#define AttenuateControlRecordOffsetFrame_set_f0E(b, ...) wr_u16(AttenuateControlRecordOffsetFrame_at_f0E(b), __VA_ARGS__)

/* The stack frame initialise_control_record_action works in
 * (flight/record_control_actions.c): arguments above the frame base, locals
 * below it. */
typedef struct GAME_PACKED InitialiseControlRecordActionFrame {
    uint32_t l0A; /* +00 */
    int16_t l06; /* +04 */
    uint16_t l04; /* +06 */
    int16_t l02; /* +08 */
} InitialiseControlRecordActionFrame;
GAME_RECORD_SIZE(InitialiseControlRecordActionFrame, 0x0A);
/* The base address points 0xA bytes into InitialiseControlRecordActionFrame: locals lie below it. */
GAME_FIELD_AT(InitialiseControlRecordActionFrame, l0A, l0A, 0x00);
GAME_FIELD_AT(InitialiseControlRecordActionFrame, l06, l06, 0x04);
GAME_FIELD_AT(InitialiseControlRecordActionFrame, l04, l04, 0x06);
GAME_FIELD_AT(InitialiseControlRecordActionFrame, l02, l02, 0x08);
#define InitialiseControlRecordActionFrame_at_l0A(b) ((gaddr)(b) - 0x0Au)
#define InitialiseControlRecordActionFrame_get_l0A(b) rd_u32(InitialiseControlRecordActionFrame_at_l0A(b))
#define InitialiseControlRecordActionFrame_set_l0A(b, ...) wr_u32(InitialiseControlRecordActionFrame_at_l0A(b), __VA_ARGS__)
#define InitialiseControlRecordActionFrame_at_l06(b) ((gaddr)(b) - 0x06u)
#define InitialiseControlRecordActionFrame_get_l06(b) rd_s16(InitialiseControlRecordActionFrame_at_l06(b))
#define InitialiseControlRecordActionFrame_set_l06(b, ...) wr_s16(InitialiseControlRecordActionFrame_at_l06(b), __VA_ARGS__)
#define InitialiseControlRecordActionFrame_at_l04(b) ((gaddr)(b) - 0x04u)
#define InitialiseControlRecordActionFrame_get_l04(b) rd_u16(InitialiseControlRecordActionFrame_at_l04(b))
#define InitialiseControlRecordActionFrame_set_l04(b, ...) wr_u16(InitialiseControlRecordActionFrame_at_l04(b), __VA_ARGS__)
#define InitialiseControlRecordActionFrame_at_l02(b) ((gaddr)(b) - 0x02u)
#define InitialiseControlRecordActionFrame_get_l02(b) rd_s16(InitialiseControlRecordActionFrame_at_l02(b))
#define InitialiseControlRecordActionFrame_set_l02(b, ...) wr_s16(InitialiseControlRecordActionFrame_at_l02(b), __VA_ARGS__)

/* The stack frame publish_control_record_direction works in
 * (flight/record_control_actions.c): arguments above the frame base, locals
 * below it. */
typedef struct GAME_PACKED PublishControlRecordDirectionFrame {
    uint32_t l0C; /* +00 */
} PublishControlRecordDirectionFrame;
GAME_RECORD_SIZE(PublishControlRecordDirectionFrame, 0x04);
/* The base address points 0xC bytes into PublishControlRecordDirectionFrame: locals lie below it. */
GAME_FIELD_AT(PublishControlRecordDirectionFrame, l0C, l0C, 0x00);
#define PublishControlRecordDirectionFrame_at_l0C(b) ((gaddr)(b) - 0x0Cu)
#define PublishControlRecordDirectionFrame_get_l0C(b) rd_u32(PublishControlRecordDirectionFrame_at_l0C(b))
#define PublishControlRecordDirectionFrame_set_l0C(b, ...) wr_u32(PublishControlRecordDirectionFrame_at_l0C(b), __VA_ARGS__)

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
#define StartControlRecordAlertFrame_at_f08(b) ((gaddr)(b) + 0x08u)
#define StartControlRecordAlertFrame_get_f08(b) rd_u32(StartControlRecordAlertFrame_at_f08(b))
#define StartControlRecordAlertFrame_set_f08(b, ...) wr_u32(StartControlRecordAlertFrame_at_f08(b), __VA_ARGS__)
#define StartControlRecordAlertFrame_at_f0C(b) ((gaddr)(b) + 0x0Cu)
#define StartControlRecordAlertFrame_get_f0C(b) rd_u32(StartControlRecordAlertFrame_at_f0C(b))
#define StartControlRecordAlertFrame_set_f0C(b, ...) wr_u32(StartControlRecordAlertFrame_at_f0C(b), __VA_ARGS__)

/* The stack frame root_control_child works in (flight/records.c): arguments
 * above the frame base, locals below it. */
typedef struct GAME_PACKED RootControlChildFrame {
    uint8_t unknown_00[8];
    uint32_t f08; /* +08 */
    uint32_t f0C; /* +0C */
    uint32_t f10; /* +10 */
    uint32_t f14; /* +14 */
} RootControlChildFrame;
GAME_RECORD_SIZE(RootControlChildFrame, 0x18);
GAME_FIELD_AT(RootControlChildFrame, f08, f08, 0x08);
GAME_FIELD_AT(RootControlChildFrame, f0C, f0C, 0x0C);
GAME_FIELD_AT(RootControlChildFrame, f10, f10, 0x10);
GAME_FIELD_AT(RootControlChildFrame, f14, f14, 0x14);
#define RootControlChildFrame_at_f08(b) ((gaddr)(b) + 0x08u)
#define RootControlChildFrame_get_f08(b) rd_u32(RootControlChildFrame_at_f08(b))
#define RootControlChildFrame_set_f08(b, ...) wr_u32(RootControlChildFrame_at_f08(b), __VA_ARGS__)
#define RootControlChildFrame_at_f0C(b) ((gaddr)(b) + 0x0Cu)
#define RootControlChildFrame_get_f0C(b) rd_u32(RootControlChildFrame_at_f0C(b))
#define RootControlChildFrame_set_f0C(b, ...) wr_u32(RootControlChildFrame_at_f0C(b), __VA_ARGS__)
#define RootControlChildFrame_at_f10(b) ((gaddr)(b) + 0x10u)
#define RootControlChildFrame_get_f10(b) rd_u32(RootControlChildFrame_at_f10(b))
#define RootControlChildFrame_set_f10(b, ...) wr_u32(RootControlChildFrame_at_f10(b), __VA_ARGS__)
#define RootControlChildFrame_at_f14(b) ((gaddr)(b) + 0x14u)
#define RootControlChildFrame_get_f14(b) rd_u32(RootControlChildFrame_at_f14(b))
#define RootControlChildFrame_set_f14(b, ...) wr_u32(RootControlChildFrame_at_f14(b), __VA_ARGS__)

#endif
