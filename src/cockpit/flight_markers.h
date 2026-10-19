#ifndef FA18_FLIGHT_MARKERS_H
#define FA18_FLIGHT_MARKERS_H
#include "game/records.h"
#include "game/memory.h"
#include "cockpit/text.h"
#include "render/render_line.h"

/* What the last drawing operation of the grid/aircraft-marker pass left in the
 * source's result register. The input system reads it back after the pass
 * (frame_markers.c turns it into the value C0EFD4 sees), so the pass tracks
 * it as it draws. Projection mode -5 preserves it. */
enum MarkerDrawKind { MARKER_DRAW_NONE, MARKER_DRAW_DEPTH, MARKER_DRAW_HEADING,
    MARKER_DRAW_SHAPE_OFFSET, MARKER_DRAW_SEGMENT, MARKER_DRAW_NUMBER, MARKER_DRAW_LINE };
typedef struct {
    enum MarkerDrawKind kind;
    int32_t depth;
    int16_t heading,shape_offset;
    SegmentDrawResult segment;
    TextDrawResult number;
    LineDrawResult line;
} MarkerDrawOutput;

/* C2B564: the two grids of labelled lines, then a marker for each active
 * control record. Returns 0, drawing nothing, when the map is off. */
int draw_view_grid_and_markers(MarkerDrawOutput *output);

/* C2B3C2's last row-Z load, Z matrix product or number renderer output.
 * NO_OUTPUT gates/skip exits preserve the caller's preceding drawing output. */
enum SceneLabelOutput { SCENE_LABEL_NO_OUTPUT, SCENE_LABEL_ROW_Z,
                        SCENE_LABEL_MATRIX_Z, SCENE_LABEL_NUMBER };
typedef struct { enum SceneLabelOutput kind; int32_t component_z; TextDrawResult number; } SceneLabelResult;

/* C2B3C2: project the 16-byte scene-position stream and number visible rows. */
SceneLabelResult draw_scene_position_labels(void);
#endif
