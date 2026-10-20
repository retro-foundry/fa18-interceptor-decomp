/* View frame coordinate lists. */
#include "render/screen_frame.h"

#include "game/globals.h"
#include "game/shapes.h"

static gaddr frame_point(int16_t index) {
    return FRAME_POINTS + (gaddr)(int32_t)(int16_t)(index * 8);
}

void append_point(gaddr *cursor, int16_t x, int16_t y) {
    Shape_w0_w2 *cursor_ref = GAME_REF(Shape_w0_w2, *cursor);
cursor_ref->w0 = x;
    cursor_ref->w2 = y;
    *cursor += 4;
}

void append_mirrored_points(gaddr *cursor, int16_t first, int16_t second) {
    gaddr a = frame_point(first);
    gaddr b = frame_point(second);
    append_point(cursor, (int16_t)(VIEW_RIGHT - GAME_REF(Shape_w0_w2, a)->w0), (int16_t)(VIEW_BOTTOM - GAME_REF(Shape_w0_w2, a)->w2));
    append_point(cursor, (int16_t)(VIEW_RIGHT - GAME_REF(Shape_w0_w2, b)->w0), (int16_t)(VIEW_BOTTOM - GAME_REF(Shape_w0_w2, b)->w2));
}
