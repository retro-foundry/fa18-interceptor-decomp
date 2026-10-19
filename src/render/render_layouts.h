#ifndef FA18_RENDER_RENDER_LAYOUTS_H
#define FA18_RENDER_RENDER_LAYOUTS_H

/* Layouts of renderer tables (see game/records.h for the shared vertex and matrix types). */

#include "game/record.h"

/* A model's bound record (BOUND_RECORD): a 10-byte header, then the hull
 * points from +$0A. */
typedef struct GAME_PACKED ModelBound {
    uint16_t f00; /* +00 */
    int16_t f02; /* +02 */
    int16_t f04; /* +04 */
    uint8_t f06; /* +06 */
    uint8_t f07; /* +07 */
    int8_t hull_count; /* +08 */
    int8_t visible_count; /* +09 */
    int16_t f0A; /* +0A */
    uint8_t unknown_0C[2];
    int16_t f0E; /* +0E */
} ModelBound;
GAME_RECORD_SIZE(ModelBound, 0x10);
GAME_FIELD_AT(ModelBound, f00, f00, 0x00);
GAME_FIELD_AT(ModelBound, f02, f02, 0x02);
GAME_FIELD_AT(ModelBound, f04, f04, 0x04);
GAME_FIELD_AT(ModelBound, f06, f06, 0x06);
GAME_FIELD_AT(ModelBound, f07, f07, 0x07);
GAME_FIELD_AT(ModelBound, hull_count, hull_count, 0x08);
GAME_FIELD_AT(ModelBound, visible_count, visible_count, 0x09);
GAME_FIELD_AT(ModelBound, f0A, f0A, 0x0A);
GAME_FIELD_AT(ModelBound, f0E, f0E, 0x0E);
#define ModelBound_at_f00(b) ((gaddr)(b))
#define ModelBound_get_f00(b) rd_u16(ModelBound_at_f00(b))
#define ModelBound_set_f00(b, ...) wr_u16(ModelBound_at_f00(b), __VA_ARGS__)
#define ModelBound_at_f02(b) ((gaddr)(b) + 0x02u)
#define ModelBound_get_f02(b) rd_s16(ModelBound_at_f02(b))
#define ModelBound_set_f02(b, ...) wr_s16(ModelBound_at_f02(b), __VA_ARGS__)
#define ModelBound_at_f04(b) ((gaddr)(b) + 0x04u)
#define ModelBound_get_f04(b) rd_s16(ModelBound_at_f04(b))
#define ModelBound_set_f04(b, ...) wr_s16(ModelBound_at_f04(b), __VA_ARGS__)
#define ModelBound_at_f06(b) ((gaddr)(b) + 0x06u)
#define ModelBound_get_f06(b) rd_u8(ModelBound_at_f06(b))
#define ModelBound_set_f06(b, ...) wr_u8(ModelBound_at_f06(b), __VA_ARGS__)
#define ModelBound_at_f07(b) ((gaddr)(b) + 0x07u)
#define ModelBound_get_f07(b) rd_u8(ModelBound_at_f07(b))
#define ModelBound_set_f07(b, ...) wr_u8(ModelBound_at_f07(b), __VA_ARGS__)
#define ModelBound_at_hull_count(b) ((gaddr)(b) + 0x08u)
#define ModelBound_get_hull_count(b) rd_s8(ModelBound_at_hull_count(b))
#define ModelBound_set_hull_count(b, ...) wr_u8(ModelBound_at_hull_count(b), __VA_ARGS__)
#define ModelBound_at_visible_count(b) ((gaddr)(b) + 0x09u)
#define ModelBound_get_visible_count(b) rd_s8(ModelBound_at_visible_count(b))
#define ModelBound_set_visible_count(b, ...) wr_u8(ModelBound_at_visible_count(b), __VA_ARGS__)
#define ModelBound_at_f0A(b) ((gaddr)(b) + 0x0Au)
#define ModelBound_get_f0A(b) rd_s16(ModelBound_at_f0A(b))
#define ModelBound_set_f0A(b, ...) wr_s16(ModelBound_at_f0A(b), __VA_ARGS__)
#define ModelBound_at_f0E(b) ((gaddr)(b) + 0x0Eu)
#define ModelBound_get_f0E(b) rd_s16(ModelBound_at_f0E(b))
#define ModelBound_set_f0E(b, ...) wr_s16(ModelBound_at_f0E(b), __VA_ARGS__)

#endif
