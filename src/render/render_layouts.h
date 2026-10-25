#ifndef FA18_RENDER_RENDER_LAYOUTS_H
#define FA18_RENDER_RENDER_LAYOUTS_H

/* Layouts of renderer tables (see game/records.h for the shared vertex and matrix types). */

#include "game/record.h"

/* A model's bound record (BOUND_RECORD): a 10-byte header, then the hull
 * points from +$0A. */
typedef struct GAME_PACKED ModelBound {
    uint16_t f00; /* +00 */
    int16_t mid_distance; /* +02: beyond it the detail drops to the second level */
    int16_t far_distance; /* +04: beyond it the detail drops to the lowest level */
    uint8_t detail_levels; /* +06: low nibble the highest detail, high nibble the next */
    uint8_t draw_flags; /* +07 */
    int8_t hull_count; /* +08 */
    int8_t visible_count; /* +09 */
    int16_t f0A; /* +0A */
    uint8_t unknown_0C[2];
    int16_t f0E; /* +0E */
} ModelBound;
GAME_RECORD_SIZE(ModelBound, 0x10);
GAME_FIELD_AT(ModelBound, f00, f00, 0x00);
GAME_FIELD_AT(ModelBound, mid_distance, mid_distance, 0x02);
GAME_FIELD_AT(ModelBound, far_distance, far_distance, 0x04);
GAME_FIELD_AT(ModelBound, detail_levels, detail_levels, 0x06);
GAME_FIELD_AT(ModelBound, draw_flags, draw_flags, 0x07);
GAME_FIELD_AT(ModelBound, hull_count, hull_count, 0x08);
GAME_FIELD_AT(ModelBound, visible_count, visible_count, 0x09);
GAME_FIELD_AT(ModelBound, f0A, f0A, 0x0A);
GAME_FIELD_AT(ModelBound, f0E, f0E, 0x0E);

#endif
