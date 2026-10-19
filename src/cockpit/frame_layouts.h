#ifndef FA18_COCKPIT_FRAME_LAYOUTS_H
#define FA18_COCKPIT_FRAME_LAYOUTS_H

/* Stack-frame layouts of the original routines in cockpit/: arguments above the frame pointer, locals below it. */

#include "game/record.h"

/* The stack frame draw_record_position_marker works in
 * (cockpit/flight_markers.c): arguments above the frame base, locals below
 * it. */
typedef struct GAME_PACKED DrawRecordPositionMarkerFrame {
    uint16_t l02; /* +00 */
} DrawRecordPositionMarkerFrame;
GAME_RECORD_SIZE(DrawRecordPositionMarkerFrame, 0x02);
/* The base address points 0x2 bytes into DrawRecordPositionMarkerFrame: locals lie below it. */
GAME_FIELD_AT(DrawRecordPositionMarkerFrame, l02, l02, 0x00);
#define DrawRecordPositionMarkerFrame_at_l02(b) ((gaddr)(b) - 0x02u)
#define DrawRecordPositionMarkerFrame_get_l02(b) rd_u16(DrawRecordPositionMarkerFrame_at_l02(b))
#define DrawRecordPositionMarkerFrame_set_l02(b, ...) wr_u16(DrawRecordPositionMarkerFrame_at_l02(b), __VA_ARGS__)

/* The stack frame draw_view_grid_and_markers works in
 * (cockpit/flight_markers.c): arguments above the frame base, locals below
 * it. */
typedef struct GAME_PACKED DrawViewGridAndMarkersFrame {
    uint16_t l08; /* +00 */
    uint16_t l06; /* +02 */
    uint16_t l04; /* +04 */
    uint16_t l02; /* +06 */
} DrawViewGridAndMarkersFrame;
GAME_RECORD_SIZE(DrawViewGridAndMarkersFrame, 0x08);
/* The base address points 0x8 bytes into DrawViewGridAndMarkersFrame: locals lie below it. */
GAME_FIELD_AT(DrawViewGridAndMarkersFrame, l08, l08, 0x00);
GAME_FIELD_AT(DrawViewGridAndMarkersFrame, l06, l06, 0x02);
GAME_FIELD_AT(DrawViewGridAndMarkersFrame, l04, l04, 0x04);
GAME_FIELD_AT(DrawViewGridAndMarkersFrame, l02, l02, 0x06);
#define DrawViewGridAndMarkersFrame_at_l08(b) ((gaddr)(b) - 0x08u)
#define DrawViewGridAndMarkersFrame_get_l08(b) rd_u16(DrawViewGridAndMarkersFrame_at_l08(b))
#define DrawViewGridAndMarkersFrame_set_l08(b, ...) wr_u16(DrawViewGridAndMarkersFrame_at_l08(b), __VA_ARGS__)
#define DrawViewGridAndMarkersFrame_at_l06(b) ((gaddr)(b) - 0x06u)
#define DrawViewGridAndMarkersFrame_get_l06(b) rd_u16(DrawViewGridAndMarkersFrame_at_l06(b))
#define DrawViewGridAndMarkersFrame_set_l06(b, ...) wr_u16(DrawViewGridAndMarkersFrame_at_l06(b), __VA_ARGS__)
#define DrawViewGridAndMarkersFrame_at_l04(b) ((gaddr)(b) - 0x04u)
#define DrawViewGridAndMarkersFrame_get_l04(b) rd_u16(DrawViewGridAndMarkersFrame_at_l04(b))
#define DrawViewGridAndMarkersFrame_set_l04(b, ...) wr_u16(DrawViewGridAndMarkersFrame_at_l04(b), __VA_ARGS__)
#define DrawViewGridAndMarkersFrame_at_l02(b) ((gaddr)(b) - 0x02u)
#define DrawViewGridAndMarkersFrame_get_l02(b) rd_u16(DrawViewGridAndMarkersFrame_at_l02(b))
#define DrawViewGridAndMarkersFrame_set_l02(b, ...) wr_u16(DrawViewGridAndMarkersFrame_at_l02(b), __VA_ARGS__)

/* The stack frame history_drawn works in (cockpit/hud_history_stream.c):
 * arguments above the frame base, locals below it. */
typedef struct GAME_PACKED HistoryDrawnFrame {
    uint16_t l1E; /* +00 */
} HistoryDrawnFrame;
GAME_RECORD_SIZE(HistoryDrawnFrame, 0x02);
/* The base address points 0x1E bytes into HistoryDrawnFrame: locals lie below it. */
GAME_FIELD_AT(HistoryDrawnFrame, l1E, l1E, 0x00);
#define HistoryDrawnFrame_at_l1E(b) ((gaddr)(b) - 0x1Eu)
#define HistoryDrawnFrame_get_l1E(b) rd_u16(HistoryDrawnFrame_at_l1E(b))
#define HistoryDrawnFrame_set_l1E(b, ...) wr_u16(HistoryDrawnFrame_at_l1E(b), __VA_ARGS__)

/* The stack frame hud_history_projection works in
 * (cockpit/hud_history_stream.c): arguments above the frame base, locals
 * below it. */
typedef struct GAME_PACKED HudHistoryProjectionFrame {
    uint16_t l26; /* +00 */
    uint8_t unknown_02[2];
    uint16_t l22; /* +04 */
    uint8_t l20; /* +06 */
    uint8_t unknown_07[1];
    uint16_t l1E; /* +08 */
    uint8_t unknown_0A[18];
    uint8_t l0A; /* +1C */
} HudHistoryProjectionFrame;
GAME_RECORD_SIZE(HudHistoryProjectionFrame, 0x1D);
/* The base address points 0x26 bytes into HudHistoryProjectionFrame: locals lie below it. */
GAME_FIELD_AT(HudHistoryProjectionFrame, l26, l26, 0x00);
GAME_FIELD_AT(HudHistoryProjectionFrame, l22, l22, 0x04);
GAME_FIELD_AT(HudHistoryProjectionFrame, l20, l20, 0x06);
GAME_FIELD_AT(HudHistoryProjectionFrame, l1E, l1E, 0x08);
GAME_FIELD_AT(HudHistoryProjectionFrame, l0A, l0A, 0x1C);
#define HudHistoryProjectionFrame_at_l26(b) ((gaddr)(b) - 0x26u)
#define HudHistoryProjectionFrame_get_l26(b) rd_u16(HudHistoryProjectionFrame_at_l26(b))
#define HudHistoryProjectionFrame_set_l26(b, ...) wr_u16(HudHistoryProjectionFrame_at_l26(b), __VA_ARGS__)
#define HudHistoryProjectionFrame_at_l22(b) ((gaddr)(b) - 0x22u)
#define HudHistoryProjectionFrame_get_l22(b) rd_u16(HudHistoryProjectionFrame_at_l22(b))
#define HudHistoryProjectionFrame_set_l22(b, ...) wr_u16(HudHistoryProjectionFrame_at_l22(b), __VA_ARGS__)
#define HudHistoryProjectionFrame_at_l20(b) ((gaddr)(b) - 0x20u)
#define HudHistoryProjectionFrame_get_l20(b) rd_u8(HudHistoryProjectionFrame_at_l20(b))
#define HudHistoryProjectionFrame_set_l20(b, ...) wr_u8(HudHistoryProjectionFrame_at_l20(b), __VA_ARGS__)
#define HudHistoryProjectionFrame_at_l1E(b) ((gaddr)(b) - 0x1Eu)
#define HudHistoryProjectionFrame_get_l1E(b) rd_u16(HudHistoryProjectionFrame_at_l1E(b))
#define HudHistoryProjectionFrame_set_l1E(b, ...) wr_u16(HudHistoryProjectionFrame_at_l1E(b), __VA_ARGS__)
#define HudHistoryProjectionFrame_at_l0A(b) ((gaddr)(b) - 0x0Au)
#define HudHistoryProjectionFrame_get_l0A(b) rd_u8(HudHistoryProjectionFrame_at_l0A(b))
#define HudHistoryProjectionFrame_set_l0A(b, ...) wr_u8(HudHistoryProjectionFrame_at_l0A(b), __VA_ARGS__)

/* The stack frame hud_scaled_circle works in
 * (cockpit/hud_projection_parents.c): arguments above the frame base, locals
 * below it. */
typedef struct GAME_PACKED HudScaledCircleFrame {
    uint16_t l08; /* +00 */
} HudScaledCircleFrame;
GAME_RECORD_SIZE(HudScaledCircleFrame, 0x02);
/* The base address points 0x8 bytes into HudScaledCircleFrame: locals lie below it. */
GAME_FIELD_AT(HudScaledCircleFrame, l08, l08, 0x00);
#define HudScaledCircleFrame_at_l08(b) ((gaddr)(b) - 0x08u)
#define HudScaledCircleFrame_get_l08(b) rd_u16(HudScaledCircleFrame_at_l08(b))
#define HudScaledCircleFrame_set_l08(b, ...) wr_u16(HudScaledCircleFrame_at_l08(b), __VA_ARGS__)

/* The stack frame hud_render_ground_points works in
 * (cockpit/hud_render_parents.c): arguments above the frame base, locals
 * below it. */
typedef struct GAME_PACKED HudRenderGroundPointsFrame {
    uint16_t l86; /* +00 */
    uint8_t unknown_02[2];
    uint16_t l82; /* +04 */
    uint8_t unknown_06[12];
    uint16_t l74; /* +12 */
    uint8_t unknown_14[106];
    uint16_t l08; /* +7E */
} HudRenderGroundPointsFrame;
GAME_RECORD_SIZE(HudRenderGroundPointsFrame, 0x80);
/* The base address points 0x86 bytes into HudRenderGroundPointsFrame: locals lie below it. */
GAME_FIELD_AT(HudRenderGroundPointsFrame, l86, l86, 0x00);
GAME_FIELD_AT(HudRenderGroundPointsFrame, l82, l82, 0x04);
GAME_FIELD_AT(HudRenderGroundPointsFrame, l74, l74, 0x12);
GAME_FIELD_AT(HudRenderGroundPointsFrame, l08, l08, 0x7E);
#define HudRenderGroundPointsFrame_at_l86(b) ((gaddr)(b) - 0x86u)
#define HudRenderGroundPointsFrame_get_l86(b) rd_u16(HudRenderGroundPointsFrame_at_l86(b))
#define HudRenderGroundPointsFrame_set_l86(b, ...) wr_u16(HudRenderGroundPointsFrame_at_l86(b), __VA_ARGS__)
#define HudRenderGroundPointsFrame_at_l82(b) ((gaddr)(b) - 0x82u)
#define HudRenderGroundPointsFrame_get_l82(b) rd_u16(HudRenderGroundPointsFrame_at_l82(b))
#define HudRenderGroundPointsFrame_set_l82(b, ...) wr_u16(HudRenderGroundPointsFrame_at_l82(b), __VA_ARGS__)
#define HudRenderGroundPointsFrame_at_l74(b) ((gaddr)(b) - 0x74u)
#define HudRenderGroundPointsFrame_get_l74(b) rd_u16(HudRenderGroundPointsFrame_at_l74(b))
#define HudRenderGroundPointsFrame_set_l74(b, ...) wr_u16(HudRenderGroundPointsFrame_at_l74(b), __VA_ARGS__)
#define HudRenderGroundPointsFrame_at_l08(b) ((gaddr)(b) - 0x08u)
#define HudRenderGroundPointsFrame_get_l08(b) rd_u16(HudRenderGroundPointsFrame_at_l08(b))
#define HudRenderGroundPointsFrame_set_l08(b, ...) wr_u16(HudRenderGroundPointsFrame_at_l08(b), __VA_ARGS__)

/* The stack frame hud_render_ring works in (cockpit/hud_render_parents.c):
 * arguments above the frame base, locals below it. */
typedef struct GAME_PACKED HudRenderRingFrame {
    uint16_t l0C; /* +00 */
    uint16_t l0A; /* +02 */
    uint16_t l08; /* +04 */
    uint16_t l06; /* +06 */
    uint16_t l04; /* +08 */
    uint16_t l02; /* +0A */
} HudRenderRingFrame;
GAME_RECORD_SIZE(HudRenderRingFrame, 0x0C);
/* The base address points 0xC bytes into HudRenderRingFrame: locals lie below it. */
GAME_FIELD_AT(HudRenderRingFrame, l0C, l0C, 0x00);
GAME_FIELD_AT(HudRenderRingFrame, l0A, l0A, 0x02);
GAME_FIELD_AT(HudRenderRingFrame, l08, l08, 0x04);
GAME_FIELD_AT(HudRenderRingFrame, l06, l06, 0x06);
GAME_FIELD_AT(HudRenderRingFrame, l04, l04, 0x08);
GAME_FIELD_AT(HudRenderRingFrame, l02, l02, 0x0A);
#define HudRenderRingFrame_at_l0C(b) ((gaddr)(b) - 0x0Cu)
#define HudRenderRingFrame_get_l0C(b) rd_u16(HudRenderRingFrame_at_l0C(b))
#define HudRenderRingFrame_set_l0C(b, ...) wr_u16(HudRenderRingFrame_at_l0C(b), __VA_ARGS__)
#define HudRenderRingFrame_at_l0A(b) ((gaddr)(b) - 0x0Au)
#define HudRenderRingFrame_get_l0A(b) rd_u16(HudRenderRingFrame_at_l0A(b))
#define HudRenderRingFrame_set_l0A(b, ...) wr_u16(HudRenderRingFrame_at_l0A(b), __VA_ARGS__)
#define HudRenderRingFrame_at_l08(b) ((gaddr)(b) - 0x08u)
#define HudRenderRingFrame_get_l08(b) rd_u16(HudRenderRingFrame_at_l08(b))
#define HudRenderRingFrame_set_l08(b, ...) wr_u16(HudRenderRingFrame_at_l08(b), __VA_ARGS__)
#define HudRenderRingFrame_at_l06(b) ((gaddr)(b) - 0x06u)
#define HudRenderRingFrame_get_l06(b) rd_u16(HudRenderRingFrame_at_l06(b))
#define HudRenderRingFrame_set_l06(b, ...) wr_u16(HudRenderRingFrame_at_l06(b), __VA_ARGS__)
#define HudRenderRingFrame_at_l04(b) ((gaddr)(b) - 0x04u)
#define HudRenderRingFrame_get_l04(b) rd_u16(HudRenderRingFrame_at_l04(b))
#define HudRenderRingFrame_set_l04(b, ...) wr_u16(HudRenderRingFrame_at_l04(b), __VA_ARGS__)
#define HudRenderRingFrame_at_l02(b) ((gaddr)(b) - 0x02u)
#define HudRenderRingFrame_get_l02(b) rd_u16(HudRenderRingFrame_at_l02(b))
#define HudRenderRingFrame_set_l02(b, ...) wr_u16(HudRenderRingFrame_at_l02(b), __VA_ARGS__)

/* The stack frame hud_render_ring_point works in
 * (cockpit/hud_render_parents.c): arguments above the frame base, locals
 * below it. */
typedef struct GAME_PACKED HudRenderRingPointFrame {
    uint16_t l0C; /* +00 */
    uint16_t l0A; /* +02 */
    uint16_t l08; /* +04 */
    uint16_t l06; /* +06 */
    uint16_t l04; /* +08 */
    uint16_t l02; /* +0A */
} HudRenderRingPointFrame;
GAME_RECORD_SIZE(HudRenderRingPointFrame, 0x0C);
/* The base address points 0xC bytes into HudRenderRingPointFrame: locals lie below it. */
GAME_FIELD_AT(HudRenderRingPointFrame, l0C, l0C, 0x00);
GAME_FIELD_AT(HudRenderRingPointFrame, l0A, l0A, 0x02);
GAME_FIELD_AT(HudRenderRingPointFrame, l08, l08, 0x04);
GAME_FIELD_AT(HudRenderRingPointFrame, l06, l06, 0x06);
GAME_FIELD_AT(HudRenderRingPointFrame, l04, l04, 0x08);
GAME_FIELD_AT(HudRenderRingPointFrame, l02, l02, 0x0A);
#define HudRenderRingPointFrame_at_l0C(b) ((gaddr)(b) - 0x0Cu)
#define HudRenderRingPointFrame_get_l0C(b) rd_u16(HudRenderRingPointFrame_at_l0C(b))
#define HudRenderRingPointFrame_set_l0C(b, ...) wr_u16(HudRenderRingPointFrame_at_l0C(b), __VA_ARGS__)
#define HudRenderRingPointFrame_at_l0A(b) ((gaddr)(b) - 0x0Au)
#define HudRenderRingPointFrame_get_l0A(b) rd_u16(HudRenderRingPointFrame_at_l0A(b))
#define HudRenderRingPointFrame_set_l0A(b, ...) wr_u16(HudRenderRingPointFrame_at_l0A(b), __VA_ARGS__)
#define HudRenderRingPointFrame_at_l08(b) ((gaddr)(b) - 0x08u)
#define HudRenderRingPointFrame_get_l08(b) rd_u16(HudRenderRingPointFrame_at_l08(b))
#define HudRenderRingPointFrame_set_l08(b, ...) wr_u16(HudRenderRingPointFrame_at_l08(b), __VA_ARGS__)
#define HudRenderRingPointFrame_at_l06(b) ((gaddr)(b) - 0x06u)
#define HudRenderRingPointFrame_get_l06(b) rd_u16(HudRenderRingPointFrame_at_l06(b))
#define HudRenderRingPointFrame_set_l06(b, ...) wr_u16(HudRenderRingPointFrame_at_l06(b), __VA_ARGS__)
#define HudRenderRingPointFrame_at_l04(b) ((gaddr)(b) - 0x04u)
#define HudRenderRingPointFrame_get_l04(b) rd_u16(HudRenderRingPointFrame_at_l04(b))
#define HudRenderRingPointFrame_set_l04(b, ...) wr_u16(HudRenderRingPointFrame_at_l04(b), __VA_ARGS__)
#define HudRenderRingPointFrame_at_l02(b) ((gaddr)(b) - 0x02u)
#define HudRenderRingPointFrame_get_l02(b) rd_u16(HudRenderRingPointFrame_at_l02(b))
#define HudRenderRingPointFrame_set_l02(b, ...) wr_u16(HudRenderRingPointFrame_at_l02(b), __VA_ARGS__)

/* The stack frame hud_render_symbol works in (cockpit/hud_render_parents.c):
 * arguments above the frame base, locals below it. */
typedef struct GAME_PACKED HudRenderSymbolFrame {
    uint16_t l04; /* +00 */
    uint16_t l02; /* +02 */
} HudRenderSymbolFrame;
GAME_RECORD_SIZE(HudRenderSymbolFrame, 0x04);
/* The base address points 0x4 bytes into HudRenderSymbolFrame: locals lie below it. */
GAME_FIELD_AT(HudRenderSymbolFrame, l04, l04, 0x00);
GAME_FIELD_AT(HudRenderSymbolFrame, l02, l02, 0x02);
#define HudRenderSymbolFrame_at_l04(b) ((gaddr)(b) - 0x04u)
#define HudRenderSymbolFrame_get_l04(b) rd_u16(HudRenderSymbolFrame_at_l04(b))
#define HudRenderSymbolFrame_set_l04(b, ...) wr_u16(HudRenderSymbolFrame_at_l04(b), __VA_ARGS__)
#define HudRenderSymbolFrame_at_l02(b) ((gaddr)(b) - 0x02u)
#define HudRenderSymbolFrame_get_l02(b) rd_u16(HudRenderSymbolFrame_at_l02(b))
#define HudRenderSymbolFrame_set_l02(b, ...) wr_u16(HudRenderSymbolFrame_at_l02(b), __VA_ARGS__)

/* The stack frame hud_render_tick_row works in
 * (cockpit/hud_render_parents.c): arguments above the frame base, locals
 * below it. */
typedef struct GAME_PACKED HudRenderTickRowFrame {
    uint16_t l04; /* +00 */
    uint16_t l02; /* +02 */
} HudRenderTickRowFrame;
GAME_RECORD_SIZE(HudRenderTickRowFrame, 0x04);
/* The base address points 0x4 bytes into HudRenderTickRowFrame: locals lie below it. */
GAME_FIELD_AT(HudRenderTickRowFrame, l04, l04, 0x00);
GAME_FIELD_AT(HudRenderTickRowFrame, l02, l02, 0x02);
#define HudRenderTickRowFrame_at_l04(b) ((gaddr)(b) - 0x04u)
#define HudRenderTickRowFrame_get_l04(b) rd_u16(HudRenderTickRowFrame_at_l04(b))
#define HudRenderTickRowFrame_set_l04(b, ...) wr_u16(HudRenderTickRowFrame_at_l04(b), __VA_ARGS__)
#define HudRenderTickRowFrame_at_l02(b) ((gaddr)(b) - 0x02u)
#define HudRenderTickRowFrame_get_l02(b) rd_u16(HudRenderTickRowFrame_at_l02(b))
#define HudRenderTickRowFrame_set_l02(b, ...) wr_u16(HudRenderTickRowFrame_at_l02(b), __VA_ARGS__)

#endif
