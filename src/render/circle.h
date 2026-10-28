#ifndef FA18_GAME_CIRCLE_H
#define FA18_GAME_CIRCLE_H

#include <stdint.h>

#include "game/record.h"

/* The work table behind circle_spans_ptr: the radius, then the left and right extent of each row. */
GAME_PACK_BEGIN
typedef struct GAME_PACKED CircleSpan { int16_t left, right; } CircleSpan;
typedef struct GAME_PACKED CircleTable {
    int16_t radius;
    CircleSpan spans[256];
} CircleTable;

/* Draw the filled four-plane circle at a screen position ($C2F1C0). */
void draw_filled_circle(int16_t x, int16_t y, int16_t radius);

GAME_PACK_END
#endif
