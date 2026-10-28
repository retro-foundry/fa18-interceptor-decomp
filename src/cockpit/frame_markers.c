/* C2B564 between lost-target cleanup and the timer owner: the value the input system sees afterwards. */
#include "cockpit/frame_markers.h"
#include "cockpit/frame_labels.h"
#include "cockpit/flight_markers.h"
#include "game/globals.h"
#include "render/projection.h"
#include "render/render_line.h"
#include "game/records.h"
#include "game/game_vars.h"
#include <stdlib.h>
#include "game/game_image.h"

static NativeInputReturn line_return(LineDrawResult line) {
    if(line.kind==LINE_DRAW_SIZE) return (NativeInputReturn){(uint8_t)line.size,NATIVE_INPUT_RETURN_GRID_MARKER};
    if(line.kind==LINE_DRAW_X_DELTA) return (NativeInputReturn){(uint8_t)line.x_delta,NATIVE_INPUT_RETURN_GRID_MARKER};
    return (NativeInputReturn){0};
}
NativeInputReturn native_frame_grid_and_markers(NativeInputReturn prior) {
    MarkerDrawOutput output={0};
    if(!draw_view_grid_and_markers(&output)) return prior;
    uint8_t value;
    switch(output.kind) {
    case MARKER_DRAW_DEPTH: value=(uint8_t)output.depth;break;
    case MARKER_DRAW_HEADING: value=(uint8_t)output.heading;break;
    case MARKER_DRAW_SHAPE_OFFSET: value=(uint8_t)output.shape_offset;break;
    case MARKER_DRAW_SEGMENT:
        if(output.segment.kind==SEGMENT_DRAW_LINE) return line_return(output.segment.line);
        value=(uint8_t)output.segment.y;break;
    case MARKER_DRAW_NUMBER:
        if(output.number.kind==TEXT_DRAW_CHARACTER) value=output.number.character;
        else if(output.number.kind==TEXT_DRAW_GLYPH) value=(uint8_t)native_address((uint32_t)(uintptr_t)(output.number.glyph));
        else return (NativeInputReturn){0};
        break;
    case MARKER_DRAW_LINE: return line_return(output.line);
    default: return (NativeInputReturn){0};
    }
    return (NativeInputReturn){value,NATIVE_INPUT_RETURN_GRID_MARKER};
}
