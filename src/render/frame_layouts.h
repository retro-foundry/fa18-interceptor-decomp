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

/* The stack frame corner_return_list works in (render/corner_view.c):
 * arguments above the frame base, locals below it. */
typedef struct GAME_PACKED CornerReturnListFrame {
    uint16_t l7E; /* +00 */
} CornerReturnListFrame;
GAME_RECORD_SIZE(CornerReturnListFrame, 0x02);
/* The base address points 0x7E bytes into CornerReturnListFrame: locals lie below it. */
GAME_FIELD_AT(CornerReturnListFrame, l7E, l7E, 0x00);

/* The stack frame record_frame works in (render/corner_view.c): arguments
 * above the frame base, locals below it. */
typedef struct GAME_PACKED RecordFrameFrame {
    uint8_t unknown_00[8];
    uint32_t f08; /* +08 */
} RecordFrameFrame;
GAME_RECORD_SIZE(RecordFrameFrame, 0x0C);
GAME_FIELD_AT(RecordFrameFrame, f08, f08, 0x08);

/* The stack frame draw_indexed_face_list works in (render/draw_stream.c):
 * arguments above the frame base, locals below it. */
typedef struct GAME_PACKED DrawIndexedFaceListFrame {
    uint16_t l7E; /* +00 */
} DrawIndexedFaceListFrame;
GAME_RECORD_SIZE(DrawIndexedFaceListFrame, 0x02);
/* The base address points 0x7E bytes into DrawIndexedFaceListFrame: locals lie below it. */
GAME_FIELD_AT(DrawIndexedFaceListFrame, l7E, l7E, 0x00);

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

/* The stack frame face_list_indexed_face_list works in
 * (render/face_list_parents.c): arguments above the frame base, locals below
 * it. */
typedef struct GAME_PACKED FaceListIndexedFaceListFrame {
    uint16_t l7E; /* +00 */
} FaceListIndexedFaceListFrame;
GAME_RECORD_SIZE(FaceListIndexedFaceListFrame, 0x02);
/* The base address points 0x7E bytes into FaceListIndexedFaceListFrame: locals lie below it. */
GAME_FIELD_AT(FaceListIndexedFaceListFrame, l7E, l7E, 0x00);

/* The stack frame face_list_quad_list works in (render/face_list_parents.c):
 * arguments above the frame base, locals below it. */
typedef struct GAME_PACKED FaceListQuadListFrame {
    uint16_t l7E; /* +00 */
} FaceListQuadListFrame;
GAME_RECORD_SIZE(FaceListQuadListFrame, 0x02);
/* The base address points 0x7E bytes into FaceListQuadListFrame: locals lie below it. */
GAME_FIELD_AT(FaceListQuadListFrame, l7E, l7E, 0x00);

/* The stack frame result_word works in (render/face_list_parents.c):
 * arguments above the frame base, locals below it. */
typedef struct GAME_PACKED ResultWordFrame {
    uint16_t l7E; /* +00 */
} ResultWordFrame;
GAME_RECORD_SIZE(ResultWordFrame, 0x02);
/* The base address points 0x7E bytes into ResultWordFrame: locals lie below it. */
GAME_FIELD_AT(ResultWordFrame, l7E, l7E, 0x00);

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

/* The stack frame face_stream_segment_run works in
 * (render/face_stream_parents.c): arguments above the frame base, locals
 * below it. */
typedef struct GAME_PACKED FaceStreamSegmentRunFrame {
    uint16_t l7E; /* +00 */
} FaceStreamSegmentRunFrame;
GAME_RECORD_SIZE(FaceStreamSegmentRunFrame, 0x02);
/* The base address points 0x7E bytes into FaceStreamSegmentRunFrame: locals lie below it. */
GAME_FIELD_AT(FaceStreamSegmentRunFrame, l7E, l7E, 0x00);

/* The stack frame result_word works in (render/face_stream_parents.c):
 * arguments above the frame base, locals below it. */
typedef struct GAME_PACKED FaceStreamParentsResultWordFrame {
    uint16_t l7E; /* +00 */
} FaceStreamParentsResultWordFrame;
GAME_RECORD_SIZE(FaceStreamParentsResultWordFrame, 0x02);
/* The base address points 0x7E bytes into FaceStreamParentsResultWordFrame: locals lie below it. */
GAME_FIELD_AT(FaceStreamParentsResultWordFrame, l7E, l7E, 0x00);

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

/* The stack frame finish_point_projection works in
 * (render/projection_readouts.c): arguments above the frame base, locals
 * below it. */
typedef struct GAME_PACKED FinishPointProjectionFrame {
    uint16_t l28; /* +00 */
} FinishPointProjectionFrame;
GAME_RECORD_SIZE(FinishPointProjectionFrame, 0x02);
/* The base address points 0x28 bytes into FinishPointProjectionFrame: locals lie below it. */
GAME_FIELD_AT(FinishPointProjectionFrame, l28, l28, 0x00);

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

/* The stack frame render_offset_run works in (render/render_parents.c):
 * arguments above the frame base, locals below it. */
typedef struct GAME_PACKED RenderOffsetRunFrame {
    uint16_t l7E; /* +00 */
} RenderOffsetRunFrame;
GAME_RECORD_SIZE(RenderOffsetRunFrame, 0x02);
/* The base address points 0x7E bytes into RenderOffsetRunFrame: locals lie below it. */
GAME_FIELD_AT(RenderOffsetRunFrame, l7E, l7E, 0x00);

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

/* The stack frame square_status works in (render/render_parents.c):
 * arguments above the frame base, locals below it. */
typedef struct GAME_PACKED SquareStatusFrame {
    uint16_t l7E; /* +00 */
} SquareStatusFrame;
GAME_RECORD_SIZE(SquareStatusFrame, 0x02);
/* The base address points 0x7E bytes into SquareStatusFrame: locals lie below it. */
GAME_FIELD_AT(SquareStatusFrame, l7E, l7E, 0x00);

/* The stack frame segment_clipped works in (render/segment_projection.c):
 * arguments above the frame base, locals below it. */
typedef struct GAME_PACKED SegmentClippedFrame {
    uint16_t l02; /* +00 */
} SegmentClippedFrame;
GAME_RECORD_SIZE(SegmentClippedFrame, 0x02);
/* The base address points 0x2 bytes into SegmentClippedFrame: locals lie below it. */
GAME_FIELD_AT(SegmentClippedFrame, l02, l02, 0x00);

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

#endif
