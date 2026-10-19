#ifndef FA18_RENDER_FRAME_LAYOUTS_H
#define FA18_RENDER_FRAME_LAYOUTS_H

/* Stack-frame layouts of the original routines in render/: arguments above the frame pointer, locals below it. */

#include "game/record.h"

/* The stack frame corner_draw_layers works in (render/corner_view.c):
 * arguments above the frame base, locals below it. */
typedef struct GAME_PACKED CornerDrawLayersFrame {
    uint16_t l02; /* +00 */
} CornerDrawLayersFrame;
GAME_RECORD_SIZE(CornerDrawLayersFrame, 0x02);
/* The base address points 0x2 bytes into CornerDrawLayersFrame: locals lie below it. */
GAME_FIELD_AT(CornerDrawLayersFrame, l02, l02, 0x00);
#define CornerDrawLayersFrame_at_l02(b) ((gaddr)(b) - 0x02u)
#define CornerDrawLayersFrame_get_l02(b) rd_u16(CornerDrawLayersFrame_at_l02(b))
#define CornerDrawLayersFrame_set_l02(b, ...) wr_u16(CornerDrawLayersFrame_at_l02(b), __VA_ARGS__)

/* The stack frame corner_draw_record_pairs works in (render/corner_view.c):
 * arguments above the frame base, locals below it. */
typedef struct GAME_PACKED CornerDrawRecordPairsFrame {
    uint16_t l0A; /* +00 */
    int16_t l08; /* +02 */
    int16_t l06; /* +04 */
    uint16_t l04; /* +06 */
} CornerDrawRecordPairsFrame;
GAME_RECORD_SIZE(CornerDrawRecordPairsFrame, 0x08);
/* The base address points 0xA bytes into CornerDrawRecordPairsFrame: locals lie below it. */
GAME_FIELD_AT(CornerDrawRecordPairsFrame, l0A, l0A, 0x00);
GAME_FIELD_AT(CornerDrawRecordPairsFrame, l08, l08, 0x02);
GAME_FIELD_AT(CornerDrawRecordPairsFrame, l06, l06, 0x04);
GAME_FIELD_AT(CornerDrawRecordPairsFrame, l04, l04, 0x06);
#define CornerDrawRecordPairsFrame_at_l0A(b) ((gaddr)(b) - 0x0Au)
#define CornerDrawRecordPairsFrame_get_l0A(b) rd_u16(CornerDrawRecordPairsFrame_at_l0A(b))
#define CornerDrawRecordPairsFrame_set_l0A(b, ...) wr_u16(CornerDrawRecordPairsFrame_at_l0A(b), __VA_ARGS__)
#define CornerDrawRecordPairsFrame_at_l08(b) ((gaddr)(b) - 0x08u)
#define CornerDrawRecordPairsFrame_get_l08(b) rd_s16(CornerDrawRecordPairsFrame_at_l08(b))
#define CornerDrawRecordPairsFrame_set_l08(b, ...) wr_s16(CornerDrawRecordPairsFrame_at_l08(b), __VA_ARGS__)
#define CornerDrawRecordPairsFrame_at_l06(b) ((gaddr)(b) - 0x06u)
#define CornerDrawRecordPairsFrame_get_l06(b) rd_s16(CornerDrawRecordPairsFrame_at_l06(b))
#define CornerDrawRecordPairsFrame_set_l06(b, ...) wr_s16(CornerDrawRecordPairsFrame_at_l06(b), __VA_ARGS__)
#define CornerDrawRecordPairsFrame_at_l04(b) ((gaddr)(b) - 0x04u)
#define CornerDrawRecordPairsFrame_get_l04(b) rd_u16(CornerDrawRecordPairsFrame_at_l04(b))
#define CornerDrawRecordPairsFrame_set_l04(b, ...) wr_u16(CornerDrawRecordPairsFrame_at_l04(b), __VA_ARGS__)

/* The stack frame corner_project_edges works in (render/corner_view.c):
 * arguments above the frame base, locals below it. */
typedef struct GAME_PACKED CornerProjectEdgesFrame {
    uint8_t l02; /* +00 */
    uint8_t unknown_01[9];
    uint16_t f08; /* +0A */
} CornerProjectEdgesFrame;
GAME_RECORD_SIZE(CornerProjectEdgesFrame, 0x0C);
/* The base address points 0x2 bytes into CornerProjectEdgesFrame: locals lie below it. */
GAME_FIELD_AT(CornerProjectEdgesFrame, l02, l02, 0x00);
GAME_FIELD_AT(CornerProjectEdgesFrame, f08, f08, 0x0A);
#define CornerProjectEdgesFrame_at_l02(b) ((gaddr)(b) - 0x02u)
#define CornerProjectEdgesFrame_get_l02(b) rd_u8(CornerProjectEdgesFrame_at_l02(b))
#define CornerProjectEdgesFrame_set_l02(b, ...) wr_u8(CornerProjectEdgesFrame_at_l02(b), __VA_ARGS__)
#define CornerProjectEdgesFrame_at_f08(b) ((gaddr)(b) + 0x08u)
#define CornerProjectEdgesFrame_get_f08(b) rd_u16(CornerProjectEdgesFrame_at_f08(b))
#define CornerProjectEdgesFrame_set_f08(b, ...) wr_u16(CornerProjectEdgesFrame_at_f08(b), __VA_ARGS__)

/* The stack frame corner_return_list works in (render/corner_view.c):
 * arguments above the frame base, locals below it. */
typedef struct GAME_PACKED CornerReturnListFrame {
    uint16_t l7E; /* +00 */
} CornerReturnListFrame;
GAME_RECORD_SIZE(CornerReturnListFrame, 0x02);
/* The base address points 0x7E bytes into CornerReturnListFrame: locals lie below it. */
GAME_FIELD_AT(CornerReturnListFrame, l7E, l7E, 0x00);
#define CornerReturnListFrame_at_l7E(b) ((gaddr)(b) - 0x7Eu)
#define CornerReturnListFrame_get_l7E(b) rd_u16(CornerReturnListFrame_at_l7E(b))
#define CornerReturnListFrame_set_l7E(b, ...) wr_u16(CornerReturnListFrame_at_l7E(b), __VA_ARGS__)

/* The stack frame record_frame works in (render/corner_view.c): arguments
 * above the frame base, locals below it. */
typedef struct GAME_PACKED RecordFrameFrame {
    uint8_t unknown_00[8];
    uint32_t f08; /* +08 */
} RecordFrameFrame;
GAME_RECORD_SIZE(RecordFrameFrame, 0x0C);
GAME_FIELD_AT(RecordFrameFrame, f08, f08, 0x08);
#define RecordFrameFrame_at_f08(b) ((gaddr)(b) + 0x08u)
#define RecordFrameFrame_get_f08(b) rd_u32(RecordFrameFrame_at_f08(b))
#define RecordFrameFrame_set_f08(b, ...) wr_u32(RecordFrameFrame_at_f08(b), __VA_ARGS__)

/* The stack frame draw_indexed_face_list works in (render/draw_stream.c):
 * arguments above the frame base, locals below it. */
typedef struct GAME_PACKED DrawIndexedFaceListFrame {
    uint16_t l7E; /* +00 */
} DrawIndexedFaceListFrame;
GAME_RECORD_SIZE(DrawIndexedFaceListFrame, 0x02);
/* The base address points 0x7E bytes into DrawIndexedFaceListFrame: locals lie below it. */
GAME_FIELD_AT(DrawIndexedFaceListFrame, l7E, l7E, 0x00);
#define DrawIndexedFaceListFrame_at_l7E(b) ((gaddr)(b) - 0x7Eu)
#define DrawIndexedFaceListFrame_get_l7E(b) rd_u16(DrawIndexedFaceListFrame_at_l7E(b))
#define DrawIndexedFaceListFrame_set_l7E(b, ...) wr_u16(DrawIndexedFaceListFrame_at_l7E(b), __VA_ARGS__)

/* The stack frame draw_interpolated_segments works in
 * (render/draw_stream.c): arguments above the frame base, locals below it. */
typedef struct GAME_PACKED DrawInterpolatedSegmentsFrame {
    uint16_t l7E; /* +00 */
    uint8_t unknown_02[76];
    uint16_t l30; /* +4E */
} DrawInterpolatedSegmentsFrame;
GAME_RECORD_SIZE(DrawInterpolatedSegmentsFrame, 0x50);
/* The base address points 0x7E bytes into DrawInterpolatedSegmentsFrame: locals lie below it. */
GAME_FIELD_AT(DrawInterpolatedSegmentsFrame, l7E, l7E, 0x00);
GAME_FIELD_AT(DrawInterpolatedSegmentsFrame, l30, l30, 0x4E);
#define DrawInterpolatedSegmentsFrame_at_l7E(b) ((gaddr)(b) - 0x7Eu)
#define DrawInterpolatedSegmentsFrame_get_l7E(b) rd_u16(DrawInterpolatedSegmentsFrame_at_l7E(b))
#define DrawInterpolatedSegmentsFrame_set_l7E(b, ...) wr_u16(DrawInterpolatedSegmentsFrame_at_l7E(b), __VA_ARGS__)
#define DrawInterpolatedSegmentsFrame_at_l30(b) ((gaddr)(b) - 0x30u)
#define DrawInterpolatedSegmentsFrame_get_l30(b) rd_u16(DrawInterpolatedSegmentsFrame_at_l30(b))
#define DrawInterpolatedSegmentsFrame_set_l30(b, ...) wr_u16(DrawInterpolatedSegmentsFrame_at_l30(b), __VA_ARGS__)

/* The stack frame draw_record_shadow works in (render/draw_stream.c):
 * arguments above the frame base, locals below it. */
typedef struct GAME_PACKED DrawRecordShadowFrame {
    uint32_t l94; /* +00 */
    uint8_t unknown_04[124];
    uint16_t l14; /* +80 */
    uint8_t unknown_82[4];
    uint16_t l0E; /* +86 */
    uint8_t unknown_88[10];
    uint16_t l02; /* +92 */
    union GAME_PACKED {
        uint32_t f00l;
        uint16_t f00w;
    } u94; /* +94 */
} DrawRecordShadowFrame;
GAME_RECORD_SIZE(DrawRecordShadowFrame, 0x98);
/* The base address points 0x94 bytes into DrawRecordShadowFrame: locals lie below it. */
GAME_FIELD_AT(DrawRecordShadowFrame, l94, l94, 0x00);
GAME_FIELD_AT(DrawRecordShadowFrame, l14, l14, 0x80);
GAME_FIELD_AT(DrawRecordShadowFrame, l0E, l0E, 0x86);
GAME_FIELD_AT(DrawRecordShadowFrame, l02, l02, 0x92);
GAME_FIELD_AT(DrawRecordShadowFrame, f00l, u94.f00l, 0x94);
GAME_FIELD_AT(DrawRecordShadowFrame, f00w, u94.f00w, 0x94);
#define DrawRecordShadowFrame_at_l94(b) ((gaddr)(b) - 0x94u)
#define DrawRecordShadowFrame_get_l94(b) rd_u32(DrawRecordShadowFrame_at_l94(b))
#define DrawRecordShadowFrame_set_l94(b, ...) wr_u32(DrawRecordShadowFrame_at_l94(b), __VA_ARGS__)
#define DrawRecordShadowFrame_at_l14(b) ((gaddr)(b) - 0x14u)
#define DrawRecordShadowFrame_get_l14(b) rd_u16(DrawRecordShadowFrame_at_l14(b))
#define DrawRecordShadowFrame_set_l14(b, ...) wr_u16(DrawRecordShadowFrame_at_l14(b), __VA_ARGS__)
#define DrawRecordShadowFrame_at_l0E(b) ((gaddr)(b) - 0x0Eu)
#define DrawRecordShadowFrame_get_l0E(b) rd_u16(DrawRecordShadowFrame_at_l0E(b))
#define DrawRecordShadowFrame_set_l0E(b, ...) wr_u16(DrawRecordShadowFrame_at_l0E(b), __VA_ARGS__)
#define DrawRecordShadowFrame_at_l02(b) ((gaddr)(b) - 0x02u)
#define DrawRecordShadowFrame_get_l02(b) rd_u16(DrawRecordShadowFrame_at_l02(b))
#define DrawRecordShadowFrame_set_l02(b, ...) wr_u16(DrawRecordShadowFrame_at_l02(b), __VA_ARGS__)
#define DrawRecordShadowFrame_at_f00l(b) ((gaddr)(b))
#define DrawRecordShadowFrame_get_f00l(b) rd_u32(DrawRecordShadowFrame_at_f00l(b))
#define DrawRecordShadowFrame_set_f00l(b, ...) wr_u32(DrawRecordShadowFrame_at_f00l(b), __VA_ARGS__)
#define DrawRecordShadowFrame_at_f00w(b) ((gaddr)(b))
#define DrawRecordShadowFrame_get_f00w(b) rd_u16(DrawRecordShadowFrame_at_f00w(b))
#define DrawRecordShadowFrame_set_f00w(b, ...) wr_u16(DrawRecordShadowFrame_at_f00w(b), __VA_ARGS__)

/* The stack frame draw_stream_circles works in (render/draw_stream.c):
 * arguments above the frame base, locals below it. */
typedef struct GAME_PACKED DrawStreamCirclesFrame {
    uint16_t l7E; /* +00 */
    uint8_t unknown_02[14];
    uint16_t l6E; /* +10 */
    uint8_t unknown_12[100];
    int16_t l08; /* +76 */
} DrawStreamCirclesFrame;
GAME_RECORD_SIZE(DrawStreamCirclesFrame, 0x78);
/* The base address points 0x7E bytes into DrawStreamCirclesFrame: locals lie below it. */
GAME_FIELD_AT(DrawStreamCirclesFrame, l7E, l7E, 0x00);
GAME_FIELD_AT(DrawStreamCirclesFrame, l6E, l6E, 0x10);
GAME_FIELD_AT(DrawStreamCirclesFrame, l08, l08, 0x76);
#define DrawStreamCirclesFrame_at_l7E(b) ((gaddr)(b) - 0x7Eu)
#define DrawStreamCirclesFrame_get_l7E(b) rd_u16(DrawStreamCirclesFrame_at_l7E(b))
#define DrawStreamCirclesFrame_set_l7E(b, ...) wr_u16(DrawStreamCirclesFrame_at_l7E(b), __VA_ARGS__)
#define DrawStreamCirclesFrame_at_l6E(b) ((gaddr)(b) - 0x6Eu)
#define DrawStreamCirclesFrame_get_l6E(b) rd_u16(DrawStreamCirclesFrame_at_l6E(b))
#define DrawStreamCirclesFrame_set_l6E(b, ...) wr_u16(DrawStreamCirclesFrame_at_l6E(b), __VA_ARGS__)
#define DrawStreamCirclesFrame_at_l08(b) ((gaddr)(b) - 0x08u)
#define DrawStreamCirclesFrame_get_l08(b) rd_s16(DrawStreamCirclesFrame_at_l08(b))
#define DrawStreamCirclesFrame_set_l08(b, ...) wr_s16(DrawStreamCirclesFrame_at_l08(b), __VA_ARGS__)

/* The stack frame draw_tested_segment_pairs works in (render/draw_stream.c):
 * arguments above the frame base, locals below it. */
typedef struct GAME_PACKED DrawTestedSegmentPairsFrame {
    uint16_t l34; /* +00 */
    uint16_t l32; /* +02 */
    uint8_t unknown_04[4];
    uint32_t l2C; /* +08 */
    uint8_t unknown_0C[2];
    int16_t l26; /* +0E */
    uint8_t unknown_10[26];
    int16_t l0A; /* +2A */
} DrawTestedSegmentPairsFrame;
GAME_RECORD_SIZE(DrawTestedSegmentPairsFrame, 0x2C);
/* The base address points 0x34 bytes into DrawTestedSegmentPairsFrame: locals lie below it. */
GAME_FIELD_AT(DrawTestedSegmentPairsFrame, l34, l34, 0x00);
GAME_FIELD_AT(DrawTestedSegmentPairsFrame, l32, l32, 0x02);
GAME_FIELD_AT(DrawTestedSegmentPairsFrame, l2C, l2C, 0x08);
GAME_FIELD_AT(DrawTestedSegmentPairsFrame, l26, l26, 0x0E);
GAME_FIELD_AT(DrawTestedSegmentPairsFrame, l0A, l0A, 0x2A);
#define DrawTestedSegmentPairsFrame_at_l34(b) ((gaddr)(b) - 0x34u)
#define DrawTestedSegmentPairsFrame_get_l34(b) rd_u16(DrawTestedSegmentPairsFrame_at_l34(b))
#define DrawTestedSegmentPairsFrame_set_l34(b, ...) wr_u16(DrawTestedSegmentPairsFrame_at_l34(b), __VA_ARGS__)
#define DrawTestedSegmentPairsFrame_at_l32(b) ((gaddr)(b) - 0x32u)
#define DrawTestedSegmentPairsFrame_get_l32(b) rd_u16(DrawTestedSegmentPairsFrame_at_l32(b))
#define DrawTestedSegmentPairsFrame_set_l32(b, ...) wr_u16(DrawTestedSegmentPairsFrame_at_l32(b), __VA_ARGS__)
#define DrawTestedSegmentPairsFrame_at_l2C(b) ((gaddr)(b) - 0x2Cu)
#define DrawTestedSegmentPairsFrame_get_l2C(b) rd_u32(DrawTestedSegmentPairsFrame_at_l2C(b))
#define DrawTestedSegmentPairsFrame_set_l2C(b, ...) wr_u32(DrawTestedSegmentPairsFrame_at_l2C(b), __VA_ARGS__)
#define DrawTestedSegmentPairsFrame_at_l26(b) ((gaddr)(b) - 0x26u)
#define DrawTestedSegmentPairsFrame_get_l26(b) rd_s16(DrawTestedSegmentPairsFrame_at_l26(b))
#define DrawTestedSegmentPairsFrame_set_l26(b, ...) wr_s16(DrawTestedSegmentPairsFrame_at_l26(b), __VA_ARGS__)
#define DrawTestedSegmentPairsFrame_at_l0A(b) ((gaddr)(b) - 0x0Au)
#define DrawTestedSegmentPairsFrame_get_l0A(b) rd_s16(DrawTestedSegmentPairsFrame_at_l0A(b))
#define DrawTestedSegmentPairsFrame_set_l0A(b, ...) wr_s16(DrawTestedSegmentPairsFrame_at_l0A(b), __VA_ARGS__)

/* The stack frame face_colour works in (render/draw_stream.c): arguments
 * above the frame base, locals below it. */
typedef struct GAME_PACKED FaceColourFrame {
    uint32_t l2C; /* +00 */
    uint8_t unknown_04[2];
    int16_t l26; /* +06 */
} FaceColourFrame;
GAME_RECORD_SIZE(FaceColourFrame, 0x08);
/* The base address points 0x2C bytes into FaceColourFrame: locals lie below it. */
GAME_FIELD_AT(FaceColourFrame, l2C, l2C, 0x00);
GAME_FIELD_AT(FaceColourFrame, l26, l26, 0x06);
#define FaceColourFrame_at_l2C(b) ((gaddr)(b) - 0x2Cu)
#define FaceColourFrame_get_l2C(b) rd_u32(FaceColourFrame_at_l2C(b))
#define FaceColourFrame_set_l2C(b, ...) wr_u32(FaceColourFrame_at_l2C(b), __VA_ARGS__)
#define FaceColourFrame_at_l26(b) ((gaddr)(b) - 0x26u)
#define FaceColourFrame_get_l26(b) rd_s16(FaceColourFrame_at_l26(b))
#define FaceColourFrame_set_l26(b, ...) wr_s16(FaceColourFrame_at_l26(b), __VA_ARGS__)

/* The stack frame stream_face_result works in (render/draw_stream.c):
 * arguments above the frame base, locals below it. */
typedef struct GAME_PACKED StreamFaceResultFrame {
    uint32_t l2C; /* +00 */
    uint8_t unknown_04[2];
    int16_t l26; /* +06 */
} StreamFaceResultFrame;
GAME_RECORD_SIZE(StreamFaceResultFrame, 0x08);
/* The base address points 0x2C bytes into StreamFaceResultFrame: locals lie below it. */
GAME_FIELD_AT(StreamFaceResultFrame, l2C, l2C, 0x00);
GAME_FIELD_AT(StreamFaceResultFrame, l26, l26, 0x06);
#define StreamFaceResultFrame_at_l2C(b) ((gaddr)(b) - 0x2Cu)
#define StreamFaceResultFrame_get_l2C(b) rd_u32(StreamFaceResultFrame_at_l2C(b))
#define StreamFaceResultFrame_set_l2C(b, ...) wr_u32(StreamFaceResultFrame_at_l2C(b), __VA_ARGS__)
#define StreamFaceResultFrame_at_l26(b) ((gaddr)(b) - 0x26u)
#define StreamFaceResultFrame_get_l26(b) rd_s16(StreamFaceResultFrame_at_l26(b))
#define StreamFaceResultFrame_set_l26(b, ...) wr_s16(StreamFaceResultFrame_at_l26(b), __VA_ARGS__)

/* The stack frame tested_face_tail works in (render/draw_stream.c):
 * arguments above the frame base, locals below it. */
typedef struct GAME_PACKED TestedFaceTailFrame {
    uint16_t l34; /* +00 */
    uint16_t l32; /* +02 */
} TestedFaceTailFrame;
GAME_RECORD_SIZE(TestedFaceTailFrame, 0x04);
/* The base address points 0x34 bytes into TestedFaceTailFrame: locals lie below it. */
GAME_FIELD_AT(TestedFaceTailFrame, l34, l34, 0x00);
GAME_FIELD_AT(TestedFaceTailFrame, l32, l32, 0x02);
#define TestedFaceTailFrame_at_l34(b) ((gaddr)(b) - 0x34u)
#define TestedFaceTailFrame_get_l34(b) rd_u16(TestedFaceTailFrame_at_l34(b))
#define TestedFaceTailFrame_set_l34(b, ...) wr_u16(TestedFaceTailFrame_at_l34(b), __VA_ARGS__)
#define TestedFaceTailFrame_at_l32(b) ((gaddr)(b) - 0x32u)
#define TestedFaceTailFrame_get_l32(b) rd_u16(TestedFaceTailFrame_at_l32(b))
#define TestedFaceTailFrame_set_l32(b, ...) wr_u16(TestedFaceTailFrame_at_l32(b), __VA_ARGS__)

/* The stack frame face_grid_body works in (render/face_list_parents.c):
 * arguments above the frame base, locals below it. */
typedef struct GAME_PACKED FaceGridBodyFrame {
    uint16_t l7E; /* +00 */
    uint8_t unknown_02[42];
    uint16_t l52; /* +2C */
    uint16_t l50; /* +2E */
    uint16_t l4E; /* +30 */
    uint8_t unknown_32[6];
    uint16_t l46; /* +38 */
    uint16_t l44; /* +3A */
    uint16_t l42; /* +3C */
    uint16_t l40; /* +3E */
    uint16_t l3E; /* +40 */
    uint16_t l3C; /* +42 */
} FaceGridBodyFrame;
GAME_RECORD_SIZE(FaceGridBodyFrame, 0x44);
/* The base address points 0x7E bytes into FaceGridBodyFrame: locals lie below it. */
GAME_FIELD_AT(FaceGridBodyFrame, l7E, l7E, 0x00);
GAME_FIELD_AT(FaceGridBodyFrame, l52, l52, 0x2C);
GAME_FIELD_AT(FaceGridBodyFrame, l50, l50, 0x2E);
GAME_FIELD_AT(FaceGridBodyFrame, l4E, l4E, 0x30);
GAME_FIELD_AT(FaceGridBodyFrame, l46, l46, 0x38);
GAME_FIELD_AT(FaceGridBodyFrame, l44, l44, 0x3A);
GAME_FIELD_AT(FaceGridBodyFrame, l42, l42, 0x3C);
GAME_FIELD_AT(FaceGridBodyFrame, l40, l40, 0x3E);
GAME_FIELD_AT(FaceGridBodyFrame, l3E, l3E, 0x40);
GAME_FIELD_AT(FaceGridBodyFrame, l3C, l3C, 0x42);
#define FaceGridBodyFrame_at_l7E(b) ((gaddr)(b) - 0x7Eu)
#define FaceGridBodyFrame_get_l7E(b) rd_u16(FaceGridBodyFrame_at_l7E(b))
#define FaceGridBodyFrame_set_l7E(b, ...) wr_u16(FaceGridBodyFrame_at_l7E(b), __VA_ARGS__)
#define FaceGridBodyFrame_at_l52(b) ((gaddr)(b) - 0x52u)
#define FaceGridBodyFrame_get_l52(b) rd_u16(FaceGridBodyFrame_at_l52(b))
#define FaceGridBodyFrame_set_l52(b, ...) wr_u16(FaceGridBodyFrame_at_l52(b), __VA_ARGS__)
#define FaceGridBodyFrame_at_l50(b) ((gaddr)(b) - 0x50u)
#define FaceGridBodyFrame_get_l50(b) rd_u16(FaceGridBodyFrame_at_l50(b))
#define FaceGridBodyFrame_set_l50(b, ...) wr_u16(FaceGridBodyFrame_at_l50(b), __VA_ARGS__)
#define FaceGridBodyFrame_at_l4E(b) ((gaddr)(b) - 0x4Eu)
#define FaceGridBodyFrame_get_l4E(b) rd_u16(FaceGridBodyFrame_at_l4E(b))
#define FaceGridBodyFrame_set_l4E(b, ...) wr_u16(FaceGridBodyFrame_at_l4E(b), __VA_ARGS__)
#define FaceGridBodyFrame_at_l46(b) ((gaddr)(b) - 0x46u)
#define FaceGridBodyFrame_get_l46(b) rd_u16(FaceGridBodyFrame_at_l46(b))
#define FaceGridBodyFrame_set_l46(b, ...) wr_u16(FaceGridBodyFrame_at_l46(b), __VA_ARGS__)
#define FaceGridBodyFrame_at_l44(b) ((gaddr)(b) - 0x44u)
#define FaceGridBodyFrame_get_l44(b) rd_u16(FaceGridBodyFrame_at_l44(b))
#define FaceGridBodyFrame_set_l44(b, ...) wr_u16(FaceGridBodyFrame_at_l44(b), __VA_ARGS__)
#define FaceGridBodyFrame_at_l42(b) ((gaddr)(b) - 0x42u)
#define FaceGridBodyFrame_get_l42(b) rd_u16(FaceGridBodyFrame_at_l42(b))
#define FaceGridBodyFrame_set_l42(b, ...) wr_u16(FaceGridBodyFrame_at_l42(b), __VA_ARGS__)
#define FaceGridBodyFrame_at_l40(b) ((gaddr)(b) - 0x40u)
#define FaceGridBodyFrame_get_l40(b) rd_u16(FaceGridBodyFrame_at_l40(b))
#define FaceGridBodyFrame_set_l40(b, ...) wr_u16(FaceGridBodyFrame_at_l40(b), __VA_ARGS__)
#define FaceGridBodyFrame_at_l3E(b) ((gaddr)(b) - 0x3Eu)
#define FaceGridBodyFrame_get_l3E(b) rd_u16(FaceGridBodyFrame_at_l3E(b))
#define FaceGridBodyFrame_set_l3E(b, ...) wr_u16(FaceGridBodyFrame_at_l3E(b), __VA_ARGS__)
#define FaceGridBodyFrame_at_l3C(b) ((gaddr)(b) - 0x3Cu)
#define FaceGridBodyFrame_get_l3C(b) rd_u16(FaceGridBodyFrame_at_l3C(b))
#define FaceGridBodyFrame_set_l3C(b, ...) wr_u16(FaceGridBodyFrame_at_l3C(b), __VA_ARGS__)

/* The stack frame face_lattice_body works in (render/face_list_parents.c):
 * arguments above the frame base, locals below it. */
typedef struct GAME_PACKED FaceLatticeBodyFrame {
    uint16_t l7E; /* +00 */
    uint8_t unknown_02[54];
    uint16_t l46; /* +38 */
    uint16_t l44; /* +3A */
    uint16_t l42; /* +3C */
    uint16_t l40; /* +3E */
    uint16_t l3E; /* +40 */
    uint16_t l3C; /* +42 */
} FaceLatticeBodyFrame;
GAME_RECORD_SIZE(FaceLatticeBodyFrame, 0x44);
/* The base address points 0x7E bytes into FaceLatticeBodyFrame: locals lie below it. */
GAME_FIELD_AT(FaceLatticeBodyFrame, l7E, l7E, 0x00);
GAME_FIELD_AT(FaceLatticeBodyFrame, l46, l46, 0x38);
GAME_FIELD_AT(FaceLatticeBodyFrame, l44, l44, 0x3A);
GAME_FIELD_AT(FaceLatticeBodyFrame, l42, l42, 0x3C);
GAME_FIELD_AT(FaceLatticeBodyFrame, l40, l40, 0x3E);
GAME_FIELD_AT(FaceLatticeBodyFrame, l3E, l3E, 0x40);
GAME_FIELD_AT(FaceLatticeBodyFrame, l3C, l3C, 0x42);
#define FaceLatticeBodyFrame_at_l7E(b) ((gaddr)(b) - 0x7Eu)
#define FaceLatticeBodyFrame_get_l7E(b) rd_u16(FaceLatticeBodyFrame_at_l7E(b))
#define FaceLatticeBodyFrame_set_l7E(b, ...) wr_u16(FaceLatticeBodyFrame_at_l7E(b), __VA_ARGS__)
#define FaceLatticeBodyFrame_at_l46(b) ((gaddr)(b) - 0x46u)
#define FaceLatticeBodyFrame_get_l46(b) rd_u16(FaceLatticeBodyFrame_at_l46(b))
#define FaceLatticeBodyFrame_set_l46(b, ...) wr_u16(FaceLatticeBodyFrame_at_l46(b), __VA_ARGS__)
#define FaceLatticeBodyFrame_at_l44(b) ((gaddr)(b) - 0x44u)
#define FaceLatticeBodyFrame_get_l44(b) rd_u16(FaceLatticeBodyFrame_at_l44(b))
#define FaceLatticeBodyFrame_set_l44(b, ...) wr_u16(FaceLatticeBodyFrame_at_l44(b), __VA_ARGS__)
#define FaceLatticeBodyFrame_at_l42(b) ((gaddr)(b) - 0x42u)
#define FaceLatticeBodyFrame_get_l42(b) rd_u16(FaceLatticeBodyFrame_at_l42(b))
#define FaceLatticeBodyFrame_set_l42(b, ...) wr_u16(FaceLatticeBodyFrame_at_l42(b), __VA_ARGS__)
#define FaceLatticeBodyFrame_at_l40(b) ((gaddr)(b) - 0x40u)
#define FaceLatticeBodyFrame_get_l40(b) rd_u16(FaceLatticeBodyFrame_at_l40(b))
#define FaceLatticeBodyFrame_set_l40(b, ...) wr_u16(FaceLatticeBodyFrame_at_l40(b), __VA_ARGS__)
#define FaceLatticeBodyFrame_at_l3E(b) ((gaddr)(b) - 0x3Eu)
#define FaceLatticeBodyFrame_get_l3E(b) rd_u16(FaceLatticeBodyFrame_at_l3E(b))
#define FaceLatticeBodyFrame_set_l3E(b, ...) wr_u16(FaceLatticeBodyFrame_at_l3E(b), __VA_ARGS__)
#define FaceLatticeBodyFrame_at_l3C(b) ((gaddr)(b) - 0x3Cu)
#define FaceLatticeBodyFrame_get_l3C(b) rd_u16(FaceLatticeBodyFrame_at_l3C(b))
#define FaceLatticeBodyFrame_set_l3C(b, ...) wr_u16(FaceLatticeBodyFrame_at_l3C(b), __VA_ARGS__)

/* The stack frame face_list_edge_alignment works in
 * (render/face_list_parents.c): arguments above the frame base, locals below
 * it. */
typedef struct GAME_PACKED FaceListEdgeAlignmentFrame {
    uint16_t l28; /* +00 */
    uint16_t l26; /* +02 */
    uint8_t unknown_04[2];
    uint16_t l22; /* +06 */
} FaceListEdgeAlignmentFrame;
GAME_RECORD_SIZE(FaceListEdgeAlignmentFrame, 0x08);
/* The base address points 0x28 bytes into FaceListEdgeAlignmentFrame: locals lie below it. */
GAME_FIELD_AT(FaceListEdgeAlignmentFrame, l28, l28, 0x00);
GAME_FIELD_AT(FaceListEdgeAlignmentFrame, l26, l26, 0x02);
GAME_FIELD_AT(FaceListEdgeAlignmentFrame, l22, l22, 0x06);
#define FaceListEdgeAlignmentFrame_at_l28(b) ((gaddr)(b) - 0x28u)
#define FaceListEdgeAlignmentFrame_get_l28(b) rd_u16(FaceListEdgeAlignmentFrame_at_l28(b))
#define FaceListEdgeAlignmentFrame_set_l28(b, ...) wr_u16(FaceListEdgeAlignmentFrame_at_l28(b), __VA_ARGS__)
#define FaceListEdgeAlignmentFrame_at_l26(b) ((gaddr)(b) - 0x26u)
#define FaceListEdgeAlignmentFrame_get_l26(b) rd_u16(FaceListEdgeAlignmentFrame_at_l26(b))
#define FaceListEdgeAlignmentFrame_set_l26(b, ...) wr_u16(FaceListEdgeAlignmentFrame_at_l26(b), __VA_ARGS__)
#define FaceListEdgeAlignmentFrame_at_l22(b) ((gaddr)(b) - 0x22u)
#define FaceListEdgeAlignmentFrame_get_l22(b) rd_u16(FaceListEdgeAlignmentFrame_at_l22(b))
#define FaceListEdgeAlignmentFrame_set_l22(b, ...) wr_u16(FaceListEdgeAlignmentFrame_at_l22(b), __VA_ARGS__)

/* The stack frame face_list_indexed_face_list works in
 * (render/face_list_parents.c): arguments above the frame base, locals below
 * it. */
typedef struct GAME_PACKED FaceListIndexedFaceListFrame {
    uint16_t l7E; /* +00 */
} FaceListIndexedFaceListFrame;
GAME_RECORD_SIZE(FaceListIndexedFaceListFrame, 0x02);
/* The base address points 0x7E bytes into FaceListIndexedFaceListFrame: locals lie below it. */
GAME_FIELD_AT(FaceListIndexedFaceListFrame, l7E, l7E, 0x00);
#define FaceListIndexedFaceListFrame_at_l7E(b) ((gaddr)(b) - 0x7Eu)
#define FaceListIndexedFaceListFrame_get_l7E(b) rd_u16(FaceListIndexedFaceListFrame_at_l7E(b))
#define FaceListIndexedFaceListFrame_set_l7E(b, ...) wr_u16(FaceListIndexedFaceListFrame_at_l7E(b), __VA_ARGS__)

/* The stack frame face_list_quad_list works in (render/face_list_parents.c):
 * arguments above the frame base, locals below it. */
typedef struct GAME_PACKED FaceListQuadListFrame {
    uint16_t l7E; /* +00 */
} FaceListQuadListFrame;
GAME_RECORD_SIZE(FaceListQuadListFrame, 0x02);
/* The base address points 0x7E bytes into FaceListQuadListFrame: locals lie below it. */
GAME_FIELD_AT(FaceListQuadListFrame, l7E, l7E, 0x00);
#define FaceListQuadListFrame_at_l7E(b) ((gaddr)(b) - 0x7Eu)
#define FaceListQuadListFrame_get_l7E(b) rd_u16(FaceListQuadListFrame_at_l7E(b))
#define FaceListQuadListFrame_set_l7E(b, ...) wr_u16(FaceListQuadListFrame_at_l7E(b), __VA_ARGS__)

/* The stack frame result_word works in (render/face_list_parents.c):
 * arguments above the frame base, locals below it. */
typedef struct GAME_PACKED ResultWordFrame {
    uint16_t l7E; /* +00 */
} ResultWordFrame;
GAME_RECORD_SIZE(ResultWordFrame, 0x02);
/* The base address points 0x7E bytes into ResultWordFrame: locals lie below it. */
GAME_FIELD_AT(ResultWordFrame, l7E, l7E, 0x00);
#define ResultWordFrame_at_l7E(b) ((gaddr)(b) - 0x7Eu)
#define ResultWordFrame_get_l7E(b) rd_u16(ResultWordFrame_at_l7E(b))
#define ResultWordFrame_set_l7E(b, ...) wr_u16(ResultWordFrame_at_l7E(b), __VA_ARGS__)

/* The stack frame face_stream_offset_segments works in
 * (render/face_stream_parents.c): arguments above the frame base, locals
 * below it. */
typedef struct GAME_PACKED FaceStreamOffsetSegmentsFrame {
    uint16_t l7E; /* +00 */
    uint8_t unknown_02[14];
    uint16_t l6E; /* +10 */
} FaceStreamOffsetSegmentsFrame;
GAME_RECORD_SIZE(FaceStreamOffsetSegmentsFrame, 0x12);
/* The base address points 0x7E bytes into FaceStreamOffsetSegmentsFrame: locals lie below it. */
GAME_FIELD_AT(FaceStreamOffsetSegmentsFrame, l7E, l7E, 0x00);
GAME_FIELD_AT(FaceStreamOffsetSegmentsFrame, l6E, l6E, 0x10);
#define FaceStreamOffsetSegmentsFrame_at_l7E(b) ((gaddr)(b) - 0x7Eu)
#define FaceStreamOffsetSegmentsFrame_get_l7E(b) rd_u16(FaceStreamOffsetSegmentsFrame_at_l7E(b))
#define FaceStreamOffsetSegmentsFrame_set_l7E(b, ...) wr_u16(FaceStreamOffsetSegmentsFrame_at_l7E(b), __VA_ARGS__)
#define FaceStreamOffsetSegmentsFrame_at_l6E(b) ((gaddr)(b) - 0x6Eu)
#define FaceStreamOffsetSegmentsFrame_get_l6E(b) rd_u16(FaceStreamOffsetSegmentsFrame_at_l6E(b))
#define FaceStreamOffsetSegmentsFrame_set_l6E(b, ...) wr_u16(FaceStreamOffsetSegmentsFrame_at_l6E(b), __VA_ARGS__)

/* The stack frame face_stream_quad_strip works in
 * (render/face_stream_parents.c): arguments above the frame base, locals
 * below it. */
typedef struct GAME_PACKED FaceStreamQuadStripFrame {
    uint16_t l7E; /* +00 */
    uint8_t unknown_02[42];
    uint16_t l52; /* +2C */
    uint16_t l50; /* +2E */
    uint16_t l4E; /* +30 */
    uint8_t unknown_32[6];
    uint16_t l46; /* +38 */
    uint16_t l44; /* +3A */
    uint16_t l42; /* +3C */
} FaceStreamQuadStripFrame;
GAME_RECORD_SIZE(FaceStreamQuadStripFrame, 0x3E);
/* The base address points 0x7E bytes into FaceStreamQuadStripFrame: locals lie below it. */
GAME_FIELD_AT(FaceStreamQuadStripFrame, l7E, l7E, 0x00);
GAME_FIELD_AT(FaceStreamQuadStripFrame, l52, l52, 0x2C);
GAME_FIELD_AT(FaceStreamQuadStripFrame, l50, l50, 0x2E);
GAME_FIELD_AT(FaceStreamQuadStripFrame, l4E, l4E, 0x30);
GAME_FIELD_AT(FaceStreamQuadStripFrame, l46, l46, 0x38);
GAME_FIELD_AT(FaceStreamQuadStripFrame, l44, l44, 0x3A);
GAME_FIELD_AT(FaceStreamQuadStripFrame, l42, l42, 0x3C);
#define FaceStreamQuadStripFrame_at_l7E(b) ((gaddr)(b) - 0x7Eu)
#define FaceStreamQuadStripFrame_get_l7E(b) rd_u16(FaceStreamQuadStripFrame_at_l7E(b))
#define FaceStreamQuadStripFrame_set_l7E(b, ...) wr_u16(FaceStreamQuadStripFrame_at_l7E(b), __VA_ARGS__)
#define FaceStreamQuadStripFrame_at_l52(b) ((gaddr)(b) - 0x52u)
#define FaceStreamQuadStripFrame_get_l52(b) rd_u16(FaceStreamQuadStripFrame_at_l52(b))
#define FaceStreamQuadStripFrame_set_l52(b, ...) wr_u16(FaceStreamQuadStripFrame_at_l52(b), __VA_ARGS__)
#define FaceStreamQuadStripFrame_at_l50(b) ((gaddr)(b) - 0x50u)
#define FaceStreamQuadStripFrame_get_l50(b) rd_u16(FaceStreamQuadStripFrame_at_l50(b))
#define FaceStreamQuadStripFrame_set_l50(b, ...) wr_u16(FaceStreamQuadStripFrame_at_l50(b), __VA_ARGS__)
#define FaceStreamQuadStripFrame_at_l4E(b) ((gaddr)(b) - 0x4Eu)
#define FaceStreamQuadStripFrame_get_l4E(b) rd_u16(FaceStreamQuadStripFrame_at_l4E(b))
#define FaceStreamQuadStripFrame_set_l4E(b, ...) wr_u16(FaceStreamQuadStripFrame_at_l4E(b), __VA_ARGS__)
#define FaceStreamQuadStripFrame_at_l46(b) ((gaddr)(b) - 0x46u)
#define FaceStreamQuadStripFrame_get_l46(b) rd_u16(FaceStreamQuadStripFrame_at_l46(b))
#define FaceStreamQuadStripFrame_set_l46(b, ...) wr_u16(FaceStreamQuadStripFrame_at_l46(b), __VA_ARGS__)
#define FaceStreamQuadStripFrame_at_l44(b) ((gaddr)(b) - 0x44u)
#define FaceStreamQuadStripFrame_get_l44(b) rd_u16(FaceStreamQuadStripFrame_at_l44(b))
#define FaceStreamQuadStripFrame_set_l44(b, ...) wr_u16(FaceStreamQuadStripFrame_at_l44(b), __VA_ARGS__)
#define FaceStreamQuadStripFrame_at_l42(b) ((gaddr)(b) - 0x42u)
#define FaceStreamQuadStripFrame_get_l42(b) rd_u16(FaceStreamQuadStripFrame_at_l42(b))
#define FaceStreamQuadStripFrame_set_l42(b, ...) wr_u16(FaceStreamQuadStripFrame_at_l42(b), __VA_ARGS__)

/* The stack frame face_stream_segment_grid works in
 * (render/face_stream_parents.c): arguments above the frame base, locals
 * below it. */
typedef struct GAME_PACKED FaceStreamSegmentGridFrame {
    uint16_t l7E; /* +00 */
    uint8_t unknown_02[42];
    uint16_t l52; /* +2C */
    uint16_t l50; /* +2E */
    uint16_t l4E; /* +30 */
    uint8_t unknown_32[12];
    uint16_t l40; /* +3E */
    uint16_t l3E; /* +40 */
    uint16_t l3C; /* +42 */
} FaceStreamSegmentGridFrame;
GAME_RECORD_SIZE(FaceStreamSegmentGridFrame, 0x44);
/* The base address points 0x7E bytes into FaceStreamSegmentGridFrame: locals lie below it. */
GAME_FIELD_AT(FaceStreamSegmentGridFrame, l7E, l7E, 0x00);
GAME_FIELD_AT(FaceStreamSegmentGridFrame, l52, l52, 0x2C);
GAME_FIELD_AT(FaceStreamSegmentGridFrame, l50, l50, 0x2E);
GAME_FIELD_AT(FaceStreamSegmentGridFrame, l4E, l4E, 0x30);
GAME_FIELD_AT(FaceStreamSegmentGridFrame, l40, l40, 0x3E);
GAME_FIELD_AT(FaceStreamSegmentGridFrame, l3E, l3E, 0x40);
GAME_FIELD_AT(FaceStreamSegmentGridFrame, l3C, l3C, 0x42);
#define FaceStreamSegmentGridFrame_at_l7E(b) ((gaddr)(b) - 0x7Eu)
#define FaceStreamSegmentGridFrame_get_l7E(b) rd_u16(FaceStreamSegmentGridFrame_at_l7E(b))
#define FaceStreamSegmentGridFrame_set_l7E(b, ...) wr_u16(FaceStreamSegmentGridFrame_at_l7E(b), __VA_ARGS__)
#define FaceStreamSegmentGridFrame_at_l52(b) ((gaddr)(b) - 0x52u)
#define FaceStreamSegmentGridFrame_get_l52(b) rd_u16(FaceStreamSegmentGridFrame_at_l52(b))
#define FaceStreamSegmentGridFrame_set_l52(b, ...) wr_u16(FaceStreamSegmentGridFrame_at_l52(b), __VA_ARGS__)
#define FaceStreamSegmentGridFrame_at_l50(b) ((gaddr)(b) - 0x50u)
#define FaceStreamSegmentGridFrame_get_l50(b) rd_u16(FaceStreamSegmentGridFrame_at_l50(b))
#define FaceStreamSegmentGridFrame_set_l50(b, ...) wr_u16(FaceStreamSegmentGridFrame_at_l50(b), __VA_ARGS__)
#define FaceStreamSegmentGridFrame_at_l4E(b) ((gaddr)(b) - 0x4Eu)
#define FaceStreamSegmentGridFrame_get_l4E(b) rd_u16(FaceStreamSegmentGridFrame_at_l4E(b))
#define FaceStreamSegmentGridFrame_set_l4E(b, ...) wr_u16(FaceStreamSegmentGridFrame_at_l4E(b), __VA_ARGS__)
#define FaceStreamSegmentGridFrame_at_l40(b) ((gaddr)(b) - 0x40u)
#define FaceStreamSegmentGridFrame_get_l40(b) rd_u16(FaceStreamSegmentGridFrame_at_l40(b))
#define FaceStreamSegmentGridFrame_set_l40(b, ...) wr_u16(FaceStreamSegmentGridFrame_at_l40(b), __VA_ARGS__)
#define FaceStreamSegmentGridFrame_at_l3E(b) ((gaddr)(b) - 0x3Eu)
#define FaceStreamSegmentGridFrame_get_l3E(b) rd_u16(FaceStreamSegmentGridFrame_at_l3E(b))
#define FaceStreamSegmentGridFrame_set_l3E(b, ...) wr_u16(FaceStreamSegmentGridFrame_at_l3E(b), __VA_ARGS__)
#define FaceStreamSegmentGridFrame_at_l3C(b) ((gaddr)(b) - 0x3Cu)
#define FaceStreamSegmentGridFrame_get_l3C(b) rd_u16(FaceStreamSegmentGridFrame_at_l3C(b))
#define FaceStreamSegmentGridFrame_set_l3C(b, ...) wr_u16(FaceStreamSegmentGridFrame_at_l3C(b), __VA_ARGS__)

/* The stack frame face_stream_segment_lattice works in
 * (render/face_stream_parents.c): arguments above the frame base, locals
 * below it. */
typedef struct GAME_PACKED FaceStreamSegmentLatticeFrame {
    uint16_t l7E; /* +00 */
    uint8_t unknown_02[54];
    uint16_t l46; /* +38 */
    uint16_t l44; /* +3A */
    uint16_t l42; /* +3C */
    uint16_t l40; /* +3E */
    uint16_t l3E; /* +40 */
    uint16_t l3C; /* +42 */
} FaceStreamSegmentLatticeFrame;
GAME_RECORD_SIZE(FaceStreamSegmentLatticeFrame, 0x44);
/* The base address points 0x7E bytes into FaceStreamSegmentLatticeFrame: locals lie below it. */
GAME_FIELD_AT(FaceStreamSegmentLatticeFrame, l7E, l7E, 0x00);
GAME_FIELD_AT(FaceStreamSegmentLatticeFrame, l46, l46, 0x38);
GAME_FIELD_AT(FaceStreamSegmentLatticeFrame, l44, l44, 0x3A);
GAME_FIELD_AT(FaceStreamSegmentLatticeFrame, l42, l42, 0x3C);
GAME_FIELD_AT(FaceStreamSegmentLatticeFrame, l40, l40, 0x3E);
GAME_FIELD_AT(FaceStreamSegmentLatticeFrame, l3E, l3E, 0x40);
GAME_FIELD_AT(FaceStreamSegmentLatticeFrame, l3C, l3C, 0x42);
#define FaceStreamSegmentLatticeFrame_at_l7E(b) ((gaddr)(b) - 0x7Eu)
#define FaceStreamSegmentLatticeFrame_get_l7E(b) rd_u16(FaceStreamSegmentLatticeFrame_at_l7E(b))
#define FaceStreamSegmentLatticeFrame_set_l7E(b, ...) wr_u16(FaceStreamSegmentLatticeFrame_at_l7E(b), __VA_ARGS__)
#define FaceStreamSegmentLatticeFrame_at_l46(b) ((gaddr)(b) - 0x46u)
#define FaceStreamSegmentLatticeFrame_get_l46(b) rd_u16(FaceStreamSegmentLatticeFrame_at_l46(b))
#define FaceStreamSegmentLatticeFrame_set_l46(b, ...) wr_u16(FaceStreamSegmentLatticeFrame_at_l46(b), __VA_ARGS__)
#define FaceStreamSegmentLatticeFrame_at_l44(b) ((gaddr)(b) - 0x44u)
#define FaceStreamSegmentLatticeFrame_get_l44(b) rd_u16(FaceStreamSegmentLatticeFrame_at_l44(b))
#define FaceStreamSegmentLatticeFrame_set_l44(b, ...) wr_u16(FaceStreamSegmentLatticeFrame_at_l44(b), __VA_ARGS__)
#define FaceStreamSegmentLatticeFrame_at_l42(b) ((gaddr)(b) - 0x42u)
#define FaceStreamSegmentLatticeFrame_get_l42(b) rd_u16(FaceStreamSegmentLatticeFrame_at_l42(b))
#define FaceStreamSegmentLatticeFrame_set_l42(b, ...) wr_u16(FaceStreamSegmentLatticeFrame_at_l42(b), __VA_ARGS__)
#define FaceStreamSegmentLatticeFrame_at_l40(b) ((gaddr)(b) - 0x40u)
#define FaceStreamSegmentLatticeFrame_get_l40(b) rd_u16(FaceStreamSegmentLatticeFrame_at_l40(b))
#define FaceStreamSegmentLatticeFrame_set_l40(b, ...) wr_u16(FaceStreamSegmentLatticeFrame_at_l40(b), __VA_ARGS__)
#define FaceStreamSegmentLatticeFrame_at_l3E(b) ((gaddr)(b) - 0x3Eu)
#define FaceStreamSegmentLatticeFrame_get_l3E(b) rd_u16(FaceStreamSegmentLatticeFrame_at_l3E(b))
#define FaceStreamSegmentLatticeFrame_set_l3E(b, ...) wr_u16(FaceStreamSegmentLatticeFrame_at_l3E(b), __VA_ARGS__)
#define FaceStreamSegmentLatticeFrame_at_l3C(b) ((gaddr)(b) - 0x3Cu)
#define FaceStreamSegmentLatticeFrame_get_l3C(b) rd_u16(FaceStreamSegmentLatticeFrame_at_l3C(b))
#define FaceStreamSegmentLatticeFrame_set_l3C(b, ...) wr_u16(FaceStreamSegmentLatticeFrame_at_l3C(b), __VA_ARGS__)

/* The stack frame face_stream_segment_pairs works in
 * (render/face_stream_parents.c): arguments above the frame base, locals
 * below it. */
typedef struct GAME_PACKED FaceStreamSegmentPairsFrame {
    uint16_t l7E; /* +00 */
    uint8_t unknown_02[14];
    uint16_t l6E; /* +10 */
} FaceStreamSegmentPairsFrame;
GAME_RECORD_SIZE(FaceStreamSegmentPairsFrame, 0x12);
/* The base address points 0x7E bytes into FaceStreamSegmentPairsFrame: locals lie below it. */
GAME_FIELD_AT(FaceStreamSegmentPairsFrame, l7E, l7E, 0x00);
GAME_FIELD_AT(FaceStreamSegmentPairsFrame, l6E, l6E, 0x10);
#define FaceStreamSegmentPairsFrame_at_l7E(b) ((gaddr)(b) - 0x7Eu)
#define FaceStreamSegmentPairsFrame_get_l7E(b) rd_u16(FaceStreamSegmentPairsFrame_at_l7E(b))
#define FaceStreamSegmentPairsFrame_set_l7E(b, ...) wr_u16(FaceStreamSegmentPairsFrame_at_l7E(b), __VA_ARGS__)
#define FaceStreamSegmentPairsFrame_at_l6E(b) ((gaddr)(b) - 0x6Eu)
#define FaceStreamSegmentPairsFrame_get_l6E(b) rd_u16(FaceStreamSegmentPairsFrame_at_l6E(b))
#define FaceStreamSegmentPairsFrame_set_l6E(b, ...) wr_u16(FaceStreamSegmentPairsFrame_at_l6E(b), __VA_ARGS__)

/* The stack frame face_stream_segment_run works in
 * (render/face_stream_parents.c): arguments above the frame base, locals
 * below it. */
typedef struct GAME_PACKED FaceStreamSegmentRunFrame {
    uint16_t l7E; /* +00 */
} FaceStreamSegmentRunFrame;
GAME_RECORD_SIZE(FaceStreamSegmentRunFrame, 0x02);
/* The base address points 0x7E bytes into FaceStreamSegmentRunFrame: locals lie below it. */
GAME_FIELD_AT(FaceStreamSegmentRunFrame, l7E, l7E, 0x00);
#define FaceStreamSegmentRunFrame_at_l7E(b) ((gaddr)(b) - 0x7Eu)
#define FaceStreamSegmentRunFrame_get_l7E(b) rd_u16(FaceStreamSegmentRunFrame_at_l7E(b))
#define FaceStreamSegmentRunFrame_set_l7E(b, ...) wr_u16(FaceStreamSegmentRunFrame_at_l7E(b), __VA_ARGS__)

/* The stack frame result_word works in (render/face_stream_parents.c):
 * arguments above the frame base, locals below it. */
typedef struct GAME_PACKED FaceStreamParentsResultWordFrame {
    uint16_t l7E; /* +00 */
} FaceStreamParentsResultWordFrame;
GAME_RECORD_SIZE(FaceStreamParentsResultWordFrame, 0x02);
/* The base address points 0x7E bytes into FaceStreamParentsResultWordFrame: locals lie below it. */
GAME_FIELD_AT(FaceStreamParentsResultWordFrame, l7E, l7E, 0x00);
#define FaceStreamParentsResultWordFrame_at_l7E(b) ((gaddr)(b) - 0x7Eu)
#define FaceStreamParentsResultWordFrame_get_l7E(b) rd_u16(FaceStreamParentsResultWordFrame_at_l7E(b))
#define FaceStreamParentsResultWordFrame_set_l7E(b, ...) wr_u16(FaceStreamParentsResultWordFrame_at_l7E(b), __VA_ARGS__)

/* The stack frame draw_bounded_readout_sweep works in
 * (render/projection_readouts.c): arguments above the frame base, locals
 * below it. */
typedef struct GAME_PACKED DrawBoundedReadoutSweepFrame {
    uint16_t l06; /* +00 */
    uint16_t l04; /* +02 */
    uint16_t l02; /* +04 */
} DrawBoundedReadoutSweepFrame;
GAME_RECORD_SIZE(DrawBoundedReadoutSweepFrame, 0x06);
/* The base address points 0x6 bytes into DrawBoundedReadoutSweepFrame: locals lie below it. */
GAME_FIELD_AT(DrawBoundedReadoutSweepFrame, l06, l06, 0x00);
GAME_FIELD_AT(DrawBoundedReadoutSweepFrame, l04, l04, 0x02);
GAME_FIELD_AT(DrawBoundedReadoutSweepFrame, l02, l02, 0x04);
#define DrawBoundedReadoutSweepFrame_at_l06(b) ((gaddr)(b) - 0x06u)
#define DrawBoundedReadoutSweepFrame_get_l06(b) rd_u16(DrawBoundedReadoutSweepFrame_at_l06(b))
#define DrawBoundedReadoutSweepFrame_set_l06(b, ...) wr_u16(DrawBoundedReadoutSweepFrame_at_l06(b), __VA_ARGS__)
#define DrawBoundedReadoutSweepFrame_at_l04(b) ((gaddr)(b) - 0x04u)
#define DrawBoundedReadoutSweepFrame_get_l04(b) rd_u16(DrawBoundedReadoutSweepFrame_at_l04(b))
#define DrawBoundedReadoutSweepFrame_set_l04(b, ...) wr_u16(DrawBoundedReadoutSweepFrame_at_l04(b), __VA_ARGS__)
#define DrawBoundedReadoutSweepFrame_at_l02(b) ((gaddr)(b) - 0x02u)
#define DrawBoundedReadoutSweepFrame_get_l02(b) rd_u16(DrawBoundedReadoutSweepFrame_at_l02(b))
#define DrawBoundedReadoutSweepFrame_set_l02(b, ...) wr_u16(DrawBoundedReadoutSweepFrame_at_l02(b), __VA_ARGS__)

/* The stack frame finish_point_projection works in
 * (render/projection_readouts.c): arguments above the frame base, locals
 * below it. */
typedef struct GAME_PACKED FinishPointProjectionFrame {
    uint16_t l28; /* +00 */
} FinishPointProjectionFrame;
GAME_RECORD_SIZE(FinishPointProjectionFrame, 0x02);
/* The base address points 0x28 bytes into FinishPointProjectionFrame: locals lie below it. */
GAME_FIELD_AT(FinishPointProjectionFrame, l28, l28, 0x00);
#define FinishPointProjectionFrame_at_l28(b) ((gaddr)(b) - 0x28u)
#define FinishPointProjectionFrame_get_l28(b) rd_u16(FinishPointProjectionFrame_at_l28(b))
#define FinishPointProjectionFrame_set_l28(b, ...) wr_u16(FinishPointProjectionFrame_at_l28(b), __VA_ARGS__)

/* The stack frame render_face_side works in (render/render_parents.c):
 * arguments above the frame base, locals below it. */
typedef struct GAME_PACKED RenderFaceSideFrame {
    uint32_t l2C; /* +00 */
    uint8_t unknown_04[2];
    uint16_t l26; /* +06 */
    uint16_t l24; /* +08 */
    uint16_t l22; /* +0A */
} RenderFaceSideFrame;
GAME_RECORD_SIZE(RenderFaceSideFrame, 0x0C);
/* The base address points 0x2C bytes into RenderFaceSideFrame: locals lie below it. */
GAME_FIELD_AT(RenderFaceSideFrame, l2C, l2C, 0x00);
GAME_FIELD_AT(RenderFaceSideFrame, l26, l26, 0x06);
GAME_FIELD_AT(RenderFaceSideFrame, l24, l24, 0x08);
GAME_FIELD_AT(RenderFaceSideFrame, l22, l22, 0x0A);
#define RenderFaceSideFrame_at_l2C(b) ((gaddr)(b) - 0x2Cu)
#define RenderFaceSideFrame_get_l2C(b) rd_u32(RenderFaceSideFrame_at_l2C(b))
#define RenderFaceSideFrame_set_l2C(b, ...) wr_u32(RenderFaceSideFrame_at_l2C(b), __VA_ARGS__)
#define RenderFaceSideFrame_at_l26(b) ((gaddr)(b) - 0x26u)
#define RenderFaceSideFrame_get_l26(b) rd_u16(RenderFaceSideFrame_at_l26(b))
#define RenderFaceSideFrame_set_l26(b, ...) wr_u16(RenderFaceSideFrame_at_l26(b), __VA_ARGS__)
#define RenderFaceSideFrame_at_l24(b) ((gaddr)(b) - 0x24u)
#define RenderFaceSideFrame_get_l24(b) rd_u16(RenderFaceSideFrame_at_l24(b))
#define RenderFaceSideFrame_set_l24(b, ...) wr_u16(RenderFaceSideFrame_at_l24(b), __VA_ARGS__)
#define RenderFaceSideFrame_at_l22(b) ((gaddr)(b) - 0x22u)
#define RenderFaceSideFrame_get_l22(b) rd_u16(RenderFaceSideFrame_at_l22(b))
#define RenderFaceSideFrame_set_l22(b, ...) wr_u16(RenderFaceSideFrame_at_l22(b), __VA_ARGS__)

/* The stack frame render_offset_run works in (render/render_parents.c):
 * arguments above the frame base, locals below it. */
typedef struct GAME_PACKED RenderOffsetRunFrame {
    uint16_t l7E; /* +00 */
} RenderOffsetRunFrame;
GAME_RECORD_SIZE(RenderOffsetRunFrame, 0x02);
/* The base address points 0x7E bytes into RenderOffsetRunFrame: locals lie below it. */
GAME_FIELD_AT(RenderOffsetRunFrame, l7E, l7E, 0x00);
#define RenderOffsetRunFrame_at_l7E(b) ((gaddr)(b) - 0x7Eu)
#define RenderOffsetRunFrame_get_l7E(b) rd_u16(RenderOffsetRunFrame_at_l7E(b))
#define RenderOffsetRunFrame_set_l7E(b, ...) wr_u16(RenderOffsetRunFrame_at_l7E(b), __VA_ARGS__)

/* The stack frame render_record_shadow works in (render/render_parents.c):
 * arguments above the frame base, locals below it. */
typedef struct GAME_PACKED RenderRecordShadowFrame {
    uint32_t l20; /* +00 */
    uint32_t l1C; /* +04 */
    uint32_t l18; /* +08 */
    uint16_t l14; /* +0C */
    uint16_t l12; /* +0E */
    uint16_t l10; /* +10 */
    uint8_t unknown_12[6];
    uint16_t l08; /* +18 */
    uint16_t l06; /* +1A */
    uint8_t unknown_1C[2];
    uint16_t l02; /* +1E */
} RenderRecordShadowFrame;
GAME_RECORD_SIZE(RenderRecordShadowFrame, 0x20);
/* The base address points 0x20 bytes into RenderRecordShadowFrame: locals lie below it. */
GAME_FIELD_AT(RenderRecordShadowFrame, l20, l20, 0x00);
GAME_FIELD_AT(RenderRecordShadowFrame, l1C, l1C, 0x04);
GAME_FIELD_AT(RenderRecordShadowFrame, l18, l18, 0x08);
GAME_FIELD_AT(RenderRecordShadowFrame, l14, l14, 0x0C);
GAME_FIELD_AT(RenderRecordShadowFrame, l12, l12, 0x0E);
GAME_FIELD_AT(RenderRecordShadowFrame, l10, l10, 0x10);
GAME_FIELD_AT(RenderRecordShadowFrame, l08, l08, 0x18);
GAME_FIELD_AT(RenderRecordShadowFrame, l06, l06, 0x1A);
GAME_FIELD_AT(RenderRecordShadowFrame, l02, l02, 0x1E);
#define RenderRecordShadowFrame_at_l20(b) ((gaddr)(b) - 0x20u)
#define RenderRecordShadowFrame_get_l20(b) rd_u32(RenderRecordShadowFrame_at_l20(b))
#define RenderRecordShadowFrame_set_l20(b, ...) wr_u32(RenderRecordShadowFrame_at_l20(b), __VA_ARGS__)
#define RenderRecordShadowFrame_at_l1C(b) ((gaddr)(b) - 0x1Cu)
#define RenderRecordShadowFrame_get_l1C(b) rd_u32(RenderRecordShadowFrame_at_l1C(b))
#define RenderRecordShadowFrame_set_l1C(b, ...) wr_u32(RenderRecordShadowFrame_at_l1C(b), __VA_ARGS__)
#define RenderRecordShadowFrame_at_l18(b) ((gaddr)(b) - 0x18u)
#define RenderRecordShadowFrame_get_l18(b) rd_u32(RenderRecordShadowFrame_at_l18(b))
#define RenderRecordShadowFrame_set_l18(b, ...) wr_u32(RenderRecordShadowFrame_at_l18(b), __VA_ARGS__)
#define RenderRecordShadowFrame_at_l14(b) ((gaddr)(b) - 0x14u)
#define RenderRecordShadowFrame_get_l14(b) rd_u16(RenderRecordShadowFrame_at_l14(b))
#define RenderRecordShadowFrame_set_l14(b, ...) wr_u16(RenderRecordShadowFrame_at_l14(b), __VA_ARGS__)
#define RenderRecordShadowFrame_at_l12(b) ((gaddr)(b) - 0x12u)
#define RenderRecordShadowFrame_get_l12(b) rd_u16(RenderRecordShadowFrame_at_l12(b))
#define RenderRecordShadowFrame_set_l12(b, ...) wr_u16(RenderRecordShadowFrame_at_l12(b), __VA_ARGS__)
#define RenderRecordShadowFrame_at_l10(b) ((gaddr)(b) - 0x10u)
#define RenderRecordShadowFrame_get_l10(b) rd_u16(RenderRecordShadowFrame_at_l10(b))
#define RenderRecordShadowFrame_set_l10(b, ...) wr_u16(RenderRecordShadowFrame_at_l10(b), __VA_ARGS__)
#define RenderRecordShadowFrame_at_l08(b) ((gaddr)(b) - 0x08u)
#define RenderRecordShadowFrame_get_l08(b) rd_u16(RenderRecordShadowFrame_at_l08(b))
#define RenderRecordShadowFrame_set_l08(b, ...) wr_u16(RenderRecordShadowFrame_at_l08(b), __VA_ARGS__)
#define RenderRecordShadowFrame_at_l06(b) ((gaddr)(b) - 0x06u)
#define RenderRecordShadowFrame_get_l06(b) rd_u16(RenderRecordShadowFrame_at_l06(b))
#define RenderRecordShadowFrame_set_l06(b, ...) wr_u16(RenderRecordShadowFrame_at_l06(b), __VA_ARGS__)
#define RenderRecordShadowFrame_at_l02(b) ((gaddr)(b) - 0x02u)
#define RenderRecordShadowFrame_get_l02(b) rd_u16(RenderRecordShadowFrame_at_l02(b))
#define RenderRecordShadowFrame_set_l02(b, ...) wr_u16(RenderRecordShadowFrame_at_l02(b), __VA_ARGS__)

/* The stack frame render_shape works in (render/render_parents.c): arguments
 * above the frame base, locals below it. */
typedef struct GAME_PACKED RenderShapeFrame {
    uint16_t l3C; /* +00 */
    uint8_t unknown_02[2];
    uint32_t l38; /* +04 */
    uint32_t l34; /* +08 */
    uint16_t l30; /* +0C */
    uint8_t l2E; /* +0E */
    uint8_t unknown_0F[15];
    uint16_t l1E; /* +1E */
    uint8_t unknown_20[4];
    uint16_t l18; /* +24 */
    uint8_t unknown_26[12];
    uint16_t l0A; /* +32 */
    uint16_t l08; /* +34 */
    uint16_t l06; /* +36 */
    uint16_t l04; /* +38 */
    uint16_t l02; /* +3A */
} RenderShapeFrame;
GAME_RECORD_SIZE(RenderShapeFrame, 0x3C);
/* The base address points 0x3C bytes into RenderShapeFrame: locals lie below it. */
GAME_FIELD_AT(RenderShapeFrame, l3C, l3C, 0x00);
GAME_FIELD_AT(RenderShapeFrame, l38, l38, 0x04);
GAME_FIELD_AT(RenderShapeFrame, l34, l34, 0x08);
GAME_FIELD_AT(RenderShapeFrame, l30, l30, 0x0C);
GAME_FIELD_AT(RenderShapeFrame, l2E, l2E, 0x0E);
GAME_FIELD_AT(RenderShapeFrame, l1E, l1E, 0x1E);
GAME_FIELD_AT(RenderShapeFrame, l18, l18, 0x24);
GAME_FIELD_AT(RenderShapeFrame, l0A, l0A, 0x32);
GAME_FIELD_AT(RenderShapeFrame, l08, l08, 0x34);
GAME_FIELD_AT(RenderShapeFrame, l06, l06, 0x36);
GAME_FIELD_AT(RenderShapeFrame, l04, l04, 0x38);
GAME_FIELD_AT(RenderShapeFrame, l02, l02, 0x3A);
#define RenderShapeFrame_at_l3C(b) ((gaddr)(b) - 0x3Cu)
#define RenderShapeFrame_get_l3C(b) rd_u16(RenderShapeFrame_at_l3C(b))
#define RenderShapeFrame_set_l3C(b, ...) wr_u16(RenderShapeFrame_at_l3C(b), __VA_ARGS__)
#define RenderShapeFrame_at_l38(b) ((gaddr)(b) - 0x38u)
#define RenderShapeFrame_get_l38(b) rd_u32(RenderShapeFrame_at_l38(b))
#define RenderShapeFrame_set_l38(b, ...) wr_u32(RenderShapeFrame_at_l38(b), __VA_ARGS__)
#define RenderShapeFrame_at_l34(b) ((gaddr)(b) - 0x34u)
#define RenderShapeFrame_get_l34(b) rd_u32(RenderShapeFrame_at_l34(b))
#define RenderShapeFrame_set_l34(b, ...) wr_u32(RenderShapeFrame_at_l34(b), __VA_ARGS__)
#define RenderShapeFrame_at_l30(b) ((gaddr)(b) - 0x30u)
#define RenderShapeFrame_get_l30(b) rd_u16(RenderShapeFrame_at_l30(b))
#define RenderShapeFrame_set_l30(b, ...) wr_u16(RenderShapeFrame_at_l30(b), __VA_ARGS__)
#define RenderShapeFrame_at_l2E(b) ((gaddr)(b) - 0x2Eu)
#define RenderShapeFrame_get_l2E(b) rd_u8(RenderShapeFrame_at_l2E(b))
#define RenderShapeFrame_set_l2E(b, ...) wr_u8(RenderShapeFrame_at_l2E(b), __VA_ARGS__)
#define RenderShapeFrame_at_l1E(b) ((gaddr)(b) - 0x1Eu)
#define RenderShapeFrame_get_l1E(b) rd_u16(RenderShapeFrame_at_l1E(b))
#define RenderShapeFrame_set_l1E(b, ...) wr_u16(RenderShapeFrame_at_l1E(b), __VA_ARGS__)
#define RenderShapeFrame_at_l18(b) ((gaddr)(b) - 0x18u)
#define RenderShapeFrame_get_l18(b) rd_u16(RenderShapeFrame_at_l18(b))
#define RenderShapeFrame_set_l18(b, ...) wr_u16(RenderShapeFrame_at_l18(b), __VA_ARGS__)
#define RenderShapeFrame_at_l0A(b) ((gaddr)(b) - 0x0Au)
#define RenderShapeFrame_get_l0A(b) rd_u16(RenderShapeFrame_at_l0A(b))
#define RenderShapeFrame_set_l0A(b, ...) wr_u16(RenderShapeFrame_at_l0A(b), __VA_ARGS__)
#define RenderShapeFrame_at_l08(b) ((gaddr)(b) - 0x08u)
#define RenderShapeFrame_get_l08(b) rd_u16(RenderShapeFrame_at_l08(b))
#define RenderShapeFrame_set_l08(b, ...) wr_u16(RenderShapeFrame_at_l08(b), __VA_ARGS__)
#define RenderShapeFrame_at_l06(b) ((gaddr)(b) - 0x06u)
#define RenderShapeFrame_get_l06(b) rd_u16(RenderShapeFrame_at_l06(b))
#define RenderShapeFrame_set_l06(b, ...) wr_u16(RenderShapeFrame_at_l06(b), __VA_ARGS__)
#define RenderShapeFrame_at_l04(b) ((gaddr)(b) - 0x04u)
#define RenderShapeFrame_get_l04(b) rd_u16(RenderShapeFrame_at_l04(b))
#define RenderShapeFrame_set_l04(b, ...) wr_u16(RenderShapeFrame_at_l04(b), __VA_ARGS__)
#define RenderShapeFrame_at_l02(b) ((gaddr)(b) - 0x02u)
#define RenderShapeFrame_get_l02(b) rd_u16(RenderShapeFrame_at_l02(b))
#define RenderShapeFrame_set_l02(b, ...) wr_u16(RenderShapeFrame_at_l02(b), __VA_ARGS__)

/* The stack frame render_square_faces works in (render/render_parents.c):
 * arguments above the frame base, locals below it. */
typedef struct GAME_PACKED RenderSquareFacesFrame {
    uint16_t l7E; /* +00 */
    uint8_t unknown_02[30];
    uint16_t l5E; /* +20 */
} RenderSquareFacesFrame;
GAME_RECORD_SIZE(RenderSquareFacesFrame, 0x22);
/* The base address points 0x7E bytes into RenderSquareFacesFrame: locals lie below it. */
GAME_FIELD_AT(RenderSquareFacesFrame, l7E, l7E, 0x00);
GAME_FIELD_AT(RenderSquareFacesFrame, l5E, l5E, 0x20);
#define RenderSquareFacesFrame_at_l7E(b) ((gaddr)(b) - 0x7Eu)
#define RenderSquareFacesFrame_get_l7E(b) rd_u16(RenderSquareFacesFrame_at_l7E(b))
#define RenderSquareFacesFrame_set_l7E(b, ...) wr_u16(RenderSquareFacesFrame_at_l7E(b), __VA_ARGS__)
#define RenderSquareFacesFrame_at_l5E(b) ((gaddr)(b) - 0x5Eu)
#define RenderSquareFacesFrame_get_l5E(b) rd_u16(RenderSquareFacesFrame_at_l5E(b))
#define RenderSquareFacesFrame_set_l5E(b, ...) wr_u16(RenderSquareFacesFrame_at_l5E(b), __VA_ARGS__)

/* The stack frame render_vertices works in (render/render_parents.c):
 * arguments above the frame base, locals below it. */
typedef struct GAME_PACKED RenderVerticesFrame {
    uint16_t l74; /* +00 */
    uint8_t unknown_02[96];
    uint16_t l12; /* +62 */
    uint8_t unknown_64[8];
    uint16_t l08; /* +6C */
    uint16_t l06; /* +6E */
} RenderVerticesFrame;
GAME_RECORD_SIZE(RenderVerticesFrame, 0x70);
/* The base address points 0x74 bytes into RenderVerticesFrame: locals lie below it. */
GAME_FIELD_AT(RenderVerticesFrame, l74, l74, 0x00);
GAME_FIELD_AT(RenderVerticesFrame, l12, l12, 0x62);
GAME_FIELD_AT(RenderVerticesFrame, l08, l08, 0x6C);
GAME_FIELD_AT(RenderVerticesFrame, l06, l06, 0x6E);
#define RenderVerticesFrame_at_l74(b) ((gaddr)(b) - 0x74u)
#define RenderVerticesFrame_get_l74(b) rd_u16(RenderVerticesFrame_at_l74(b))
#define RenderVerticesFrame_set_l74(b, ...) wr_u16(RenderVerticesFrame_at_l74(b), __VA_ARGS__)
#define RenderVerticesFrame_at_l12(b) ((gaddr)(b) - 0x12u)
#define RenderVerticesFrame_get_l12(b) rd_u16(RenderVerticesFrame_at_l12(b))
#define RenderVerticesFrame_set_l12(b, ...) wr_u16(RenderVerticesFrame_at_l12(b), __VA_ARGS__)
#define RenderVerticesFrame_at_l08(b) ((gaddr)(b) - 0x08u)
#define RenderVerticesFrame_get_l08(b) rd_u16(RenderVerticesFrame_at_l08(b))
#define RenderVerticesFrame_set_l08(b, ...) wr_u16(RenderVerticesFrame_at_l08(b), __VA_ARGS__)
#define RenderVerticesFrame_at_l06(b) ((gaddr)(b) - 0x06u)
#define RenderVerticesFrame_get_l06(b) rd_u16(RenderVerticesFrame_at_l06(b))
#define RenderVerticesFrame_set_l06(b, ...) wr_u16(RenderVerticesFrame_at_l06(b), __VA_ARGS__)

/* The stack frame square_status works in (render/render_parents.c):
 * arguments above the frame base, locals below it. */
typedef struct GAME_PACKED SquareStatusFrame {
    uint16_t l7E; /* +00 */
} SquareStatusFrame;
GAME_RECORD_SIZE(SquareStatusFrame, 0x02);
/* The base address points 0x7E bytes into SquareStatusFrame: locals lie below it. */
GAME_FIELD_AT(SquareStatusFrame, l7E, l7E, 0x00);
#define SquareStatusFrame_at_l7E(b) ((gaddr)(b) - 0x7Eu)
#define SquareStatusFrame_get_l7E(b) rd_u16(SquareStatusFrame_at_l7E(b))
#define SquareStatusFrame_set_l7E(b, ...) wr_u16(SquareStatusFrame_at_l7E(b), __VA_ARGS__)

/* The stack frame segment_clipped works in (render/segment_projection.c):
 * arguments above the frame base, locals below it. */
typedef struct GAME_PACKED SegmentClippedFrame {
    uint16_t l02; /* +00 */
} SegmentClippedFrame;
GAME_RECORD_SIZE(SegmentClippedFrame, 0x02);
/* The base address points 0x2 bytes into SegmentClippedFrame: locals lie below it. */
GAME_FIELD_AT(SegmentClippedFrame, l02, l02, 0x00);
#define SegmentClippedFrame_at_l02(b) ((gaddr)(b) - 0x02u)
#define SegmentClippedFrame_get_l02(b) rd_u16(SegmentClippedFrame_at_l02(b))
#define SegmentClippedFrame_set_l02(b, ...) wr_u16(SegmentClippedFrame_at_l02(b), __VA_ARGS__)

/* The stack frame transform_bound_points works in (render/view_transform.c):
 * arguments above the frame base, locals below it. */
typedef struct GAME_PACKED TransformBoundPointsFrame {
    uint8_t l7F; /* +00 */
    uint8_t unknown_01[6];
    int16_t l78; /* +07 */
    int16_t l76; /* +09 */
    int16_t l74; /* +0B */
    uint8_t unknown_0D[82];
    int32_t l20; /* +5F */
    int32_t l1C; /* +63 */
    int32_t l18; /* +67 */
    uint8_t unknown_6B[2];
    uint16_t l12; /* +6D */
    uint8_t unknown_6F[8];
    int16_t l08; /* +77 */
    int16_t l06; /* +79 */
} TransformBoundPointsFrame;
GAME_RECORD_SIZE(TransformBoundPointsFrame, 0x7B);
/* The base address points 0x7F bytes into TransformBoundPointsFrame: locals lie below it. */
GAME_FIELD_AT(TransformBoundPointsFrame, l7F, l7F, 0x00);
GAME_FIELD_AT(TransformBoundPointsFrame, l78, l78, 0x07);
GAME_FIELD_AT(TransformBoundPointsFrame, l76, l76, 0x09);
GAME_FIELD_AT(TransformBoundPointsFrame, l74, l74, 0x0B);
GAME_FIELD_AT(TransformBoundPointsFrame, l20, l20, 0x5F);
GAME_FIELD_AT(TransformBoundPointsFrame, l1C, l1C, 0x63);
GAME_FIELD_AT(TransformBoundPointsFrame, l18, l18, 0x67);
GAME_FIELD_AT(TransformBoundPointsFrame, l12, l12, 0x6D);
GAME_FIELD_AT(TransformBoundPointsFrame, l08, l08, 0x77);
GAME_FIELD_AT(TransformBoundPointsFrame, l06, l06, 0x79);
#define TransformBoundPointsFrame_at_l7F(b) ((gaddr)(b) - 0x7Fu)
#define TransformBoundPointsFrame_get_l7F(b) rd_u8(TransformBoundPointsFrame_at_l7F(b))
#define TransformBoundPointsFrame_set_l7F(b, ...) wr_u8(TransformBoundPointsFrame_at_l7F(b), __VA_ARGS__)
#define TransformBoundPointsFrame_at_l78(b) ((gaddr)(b) - 0x78u)
#define TransformBoundPointsFrame_get_l78(b) rd_s16(TransformBoundPointsFrame_at_l78(b))
#define TransformBoundPointsFrame_set_l78(b, ...) wr_s16(TransformBoundPointsFrame_at_l78(b), __VA_ARGS__)
#define TransformBoundPointsFrame_at_l76(b) ((gaddr)(b) - 0x76u)
#define TransformBoundPointsFrame_get_l76(b) rd_s16(TransformBoundPointsFrame_at_l76(b))
#define TransformBoundPointsFrame_set_l76(b, ...) wr_s16(TransformBoundPointsFrame_at_l76(b), __VA_ARGS__)
#define TransformBoundPointsFrame_at_l74(b) ((gaddr)(b) - 0x74u)
#define TransformBoundPointsFrame_get_l74(b) rd_s16(TransformBoundPointsFrame_at_l74(b))
#define TransformBoundPointsFrame_set_l74(b, ...) wr_s16(TransformBoundPointsFrame_at_l74(b), __VA_ARGS__)
#define TransformBoundPointsFrame_at_l20(b) ((gaddr)(b) - 0x20u)
#define TransformBoundPointsFrame_get_l20(b) rd_s32(TransformBoundPointsFrame_at_l20(b))
#define TransformBoundPointsFrame_set_l20(b, ...) wr_s32(TransformBoundPointsFrame_at_l20(b), __VA_ARGS__)
#define TransformBoundPointsFrame_at_l1C(b) ((gaddr)(b) - 0x1Cu)
#define TransformBoundPointsFrame_get_l1C(b) rd_s32(TransformBoundPointsFrame_at_l1C(b))
#define TransformBoundPointsFrame_set_l1C(b, ...) wr_s32(TransformBoundPointsFrame_at_l1C(b), __VA_ARGS__)
#define TransformBoundPointsFrame_at_l18(b) ((gaddr)(b) - 0x18u)
#define TransformBoundPointsFrame_get_l18(b) rd_s32(TransformBoundPointsFrame_at_l18(b))
#define TransformBoundPointsFrame_set_l18(b, ...) wr_s32(TransformBoundPointsFrame_at_l18(b), __VA_ARGS__)
#define TransformBoundPointsFrame_at_l12(b) ((gaddr)(b) - 0x12u)
#define TransformBoundPointsFrame_get_l12(b) rd_u16(TransformBoundPointsFrame_at_l12(b))
#define TransformBoundPointsFrame_set_l12(b, ...) wr_u16(TransformBoundPointsFrame_at_l12(b), __VA_ARGS__)
#define TransformBoundPointsFrame_at_l08(b) ((gaddr)(b) - 0x08u)
#define TransformBoundPointsFrame_get_l08(b) rd_s16(TransformBoundPointsFrame_at_l08(b))
#define TransformBoundPointsFrame_set_l08(b, ...) wr_s16(TransformBoundPointsFrame_at_l08(b), __VA_ARGS__)
#define TransformBoundPointsFrame_at_l06(b) ((gaddr)(b) - 0x06u)
#define TransformBoundPointsFrame_get_l06(b) rd_s16(TransformBoundPointsFrame_at_l06(b))
#define TransformBoundPointsFrame_set_l06(b, ...) wr_s16(TransformBoundPointsFrame_at_l06(b), __VA_ARGS__)

#endif
