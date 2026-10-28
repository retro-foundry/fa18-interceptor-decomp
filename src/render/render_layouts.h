#ifndef FA18_RENDER_RENDER_LAYOUTS_H
#define FA18_RENDER_RENDER_LAYOUTS_H

/* Layouts of renderer tables (see game/records.h for the shared vertex and matrix types). */

#include "game/record.h"

/* A model's bound record (BOUND_RECORD): a 10-byte header, then the hull
 * points from +$0A. */
GAME_PACK_BEGIN
typedef struct GAME_PACKED ModelBound {
    uint16_t model_flags; /* +00: its low byte is copied to the record's model_flags (draw_model) */
    int16_t mid_distance; /* +02: beyond it the detail drops to the second level */
    int16_t far_distance; /* +04: beyond it the detail drops to the lowest level */
    uint8_t detail_levels; /* +06: low nibble the highest detail, high nibble the next */
    uint8_t draw_flags; /* +07 */
    int8_t hull_count; /* +08 */
    int8_t visible_count; /* +09 */
    int16_t hull_x; /* +0A: the first hull point; the others follow at 6-byte steps */
    int16_t hull_y; /* +0C */
    int16_t hull_z; /* +0E */
} ModelBound;
GAME_RECORD_SIZE(ModelBound, 0x10);
GAME_FIELD_AT(ModelBound, model_flags, model_flags, 0x00);
GAME_FIELD_AT(ModelBound, mid_distance, mid_distance, 0x02);
GAME_FIELD_AT(ModelBound, far_distance, far_distance, 0x04);
GAME_FIELD_AT(ModelBound, detail_levels, detail_levels, 0x06);
GAME_FIELD_AT(ModelBound, draw_flags, draw_flags, 0x07);
GAME_FIELD_AT(ModelBound, hull_count, hull_count, 0x08);
GAME_FIELD_AT(ModelBound, visible_count, visible_count, 0x09);
GAME_FIELD_AT(ModelBound, hull_x, hull_x, 0x0A);
GAME_FIELD_AT(ModelBound, hull_y, hull_y, 0x0C);
GAME_FIELD_AT(ModelBound, hull_z, hull_z, 0x0E);

GAME_PACK_END
#endif
