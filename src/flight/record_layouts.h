#ifndef FA18_FLIGHT_RECORD_LAYOUTS_H
#define FA18_FLIGHT_RECORD_LAYOUTS_H

/* Layouts of the control-record logic's tables (see game/records.h for the record itself). */

#include "game/record.h"

/* A five-word view set as stored in VIEW_PARAMETER_TABLE and the zone view
 * tables; set_record_view copies it into a record's +$2C..+$37. */
typedef struct GAME_PACKED ViewParams {
    union GAME_PACKED {
        uint32_t pair_ab;
        struct GAME_PACKED {
            int16_t a;
            int16_t b;
        } s00;
    } u00; /* +00 */
    union GAME_PACKED {
        uint32_t pair_cd;
        struct GAME_PACKED {
            int16_t c;
            int16_t d;
        } s04;
    } u04; /* +04 */
    int16_t e; /* +08 */
} ViewParams;
GAME_RECORD_SIZE(ViewParams, 0x0A);
GAME_FIELD_AT(ViewParams, a, u00.s00.a, 0x00);
GAME_FIELD_AT(ViewParams, pair_ab, u00.pair_ab, 0x00);
GAME_FIELD_AT(ViewParams, b, u00.s00.b, 0x02);
GAME_FIELD_AT(ViewParams, c, u04.s04.c, 0x04);
GAME_FIELD_AT(ViewParams, pair_cd, u04.pair_cd, 0x04);
GAME_FIELD_AT(ViewParams, d, u04.s04.d, 0x06);
GAME_FIELD_AT(ViewParams, e, e, 0x08);
#define ViewParams_at_a(b) ((gaddr)(b))
#define ViewParams_get_a(b) rd_s16(ViewParams_at_a(b))
#define ViewParams_set_a(b, ...) wr_s16(ViewParams_at_a(b), __VA_ARGS__)
#define ViewParams_at_pair_ab(b) ((gaddr)(b))
#define ViewParams_get_pair_ab(b) rd_u32(ViewParams_at_pair_ab(b))
#define ViewParams_set_pair_ab(b, ...) wr_u32(ViewParams_at_pair_ab(b), __VA_ARGS__)
#define ViewParams_at_b(b) ((gaddr)(b) + 0x02u)
#define ViewParams_get_b(b) rd_s16(ViewParams_at_b(b))
#define ViewParams_set_b(b, ...) wr_s16(ViewParams_at_b(b), __VA_ARGS__)
#define ViewParams_at_c(b) ((gaddr)(b) + 0x04u)
#define ViewParams_get_c(b) rd_s16(ViewParams_at_c(b))
#define ViewParams_set_c(b, ...) wr_s16(ViewParams_at_c(b), __VA_ARGS__)
#define ViewParams_at_pair_cd(b) ((gaddr)(b) + 0x04u)
#define ViewParams_get_pair_cd(b) rd_u32(ViewParams_at_pair_cd(b))
#define ViewParams_set_pair_cd(b, ...) wr_u32(ViewParams_at_pair_cd(b), __VA_ARGS__)
#define ViewParams_at_d(b) ((gaddr)(b) + 0x06u)
#define ViewParams_get_d(b) rd_s16(ViewParams_at_d(b))
#define ViewParams_set_d(b, ...) wr_s16(ViewParams_at_d(b), __VA_ARGS__)
#define ViewParams_at_e(b) ((gaddr)(b) + 0x08u)
#define ViewParams_get_e(b) rd_s16(ViewParams_at_e(b))
#define ViewParams_set_e(b, ...) wr_s16(ViewParams_at_e(b), __VA_ARGS__)

/* A 10-byte zone entry. The first of a zone's entries holds its bounds (f00
 * left, f02 right, f04 top, f06 bottom) and the exit count (f08); each exit
 * that follows holds a record index in f04 and a view offset in f06. */
typedef struct GAME_PACKED ZoneEntry {
    int16_t f00; /* +00 */
    int16_t f02; /* +02 */
    uint16_t f04; /* +04 */
    int16_t f06; /* +06 */
    int16_t f08; /* +08 */
} ZoneEntry;
GAME_RECORD_SIZE(ZoneEntry, 0x0A);
GAME_FIELD_AT(ZoneEntry, f00, f00, 0x00);
GAME_FIELD_AT(ZoneEntry, f02, f02, 0x02);
GAME_FIELD_AT(ZoneEntry, f04, f04, 0x04);
GAME_FIELD_AT(ZoneEntry, f06, f06, 0x06);
GAME_FIELD_AT(ZoneEntry, f08, f08, 0x08);
#define ZoneEntry_at_f00(b) ((gaddr)(b))
#define ZoneEntry_get_f00(b) rd_s16(ZoneEntry_at_f00(b))
#define ZoneEntry_set_f00(b, ...) wr_s16(ZoneEntry_at_f00(b), __VA_ARGS__)
#define ZoneEntry_at_f02(b) ((gaddr)(b) + 0x02u)
#define ZoneEntry_get_f02(b) rd_s16(ZoneEntry_at_f02(b))
#define ZoneEntry_set_f02(b, ...) wr_s16(ZoneEntry_at_f02(b), __VA_ARGS__)
#define ZoneEntry_at_f04(b) ((gaddr)(b) + 0x04u)
#define ZoneEntry_get_f04(b) rd_u16(ZoneEntry_at_f04(b))
#define ZoneEntry_set_f04(b, ...) wr_u16(ZoneEntry_at_f04(b), __VA_ARGS__)
#define ZoneEntry_at_f06(b) ((gaddr)(b) + 0x06u)
#define ZoneEntry_get_f06(b) rd_s16(ZoneEntry_at_f06(b))
#define ZoneEntry_set_f06(b, ...) wr_s16(ZoneEntry_at_f06(b), __VA_ARGS__)
#define ZoneEntry_at_f08(b) ((gaddr)(b) + 0x08u)
#define ZoneEntry_get_f08(b) rd_s16(ZoneEntry_at_f08(b))
#define ZoneEntry_set_f08(b, ...) wr_s16(ZoneEntry_at_f08(b), __VA_ARGS__)

/* A row of the in-sight status table at $C2BB98: the word stored to a
 * record's +$4C and the kind it takes. */
typedef struct GAME_PACKED StatusRow {
    uint16_t word; /* +00 */
    uint8_t unknown_02[1];
    uint8_t kind; /* +03 */
} StatusRow;
GAME_RECORD_SIZE(StatusRow, 0x04);
GAME_FIELD_AT(StatusRow, word, word, 0x00);
GAME_FIELD_AT(StatusRow, kind, kind, 0x03);
#define StatusRow_at_word(b) ((gaddr)(b))
#define StatusRow_get_word(b) rd_u16(StatusRow_at_word(b))
#define StatusRow_set_word(b, ...) wr_u16(StatusRow_at_word(b), __VA_ARGS__)
#define StatusRow_at_kind(b) ((gaddr)(b) + 0x03u)
#define StatusRow_get_kind(b) rd_u8(StatusRow_at_kind(b))
#define StatusRow_set_kind(b, ...) wr_u8(StatusRow_at_kind(b), __VA_ARGS__)

/* A byte pair a flagged template entry expands to ($C1D8B6). */
typedef struct GAME_PACKED TemplatePair {
    uint8_t first; /* +00 */
    uint8_t second; /* +01 */
} TemplatePair;
GAME_RECORD_SIZE(TemplatePair, 0x02);
GAME_FIELD_AT(TemplatePair, first, first, 0x00);
GAME_FIELD_AT(TemplatePair, second, second, 0x01);
#define TemplatePair_at_first(b) ((gaddr)(b))
#define TemplatePair_get_first(b) rd_u8(TemplatePair_at_first(b))
#define TemplatePair_set_first(b, ...) wr_u8(TemplatePair_at_first(b), __VA_ARGS__)
#define TemplatePair_at_second(b) ((gaddr)(b) + 0x01u)
#define TemplatePair_get_second(b) rd_u8(TemplatePair_at_second(b))
#define TemplatePair_set_second(b, ...) wr_u8(TemplatePair_at_second(b), __VA_ARGS__)

/* The bounds of a candidate volume (point_inside_bounds): a height limit at
 * +0 then x and z ranges. */
typedef struct GAME_PACKED VolumeBounds {
    int16_t f00; /* +00 */
    int16_t f02; /* +02 */
    int16_t f04; /* +04 */
    int16_t f06; /* +06 */
    int16_t f08; /* +08 */
} VolumeBounds;
GAME_RECORD_SIZE(VolumeBounds, 0x0A);
GAME_FIELD_AT(VolumeBounds, f00, f00, 0x00);
GAME_FIELD_AT(VolumeBounds, f02, f02, 0x02);
GAME_FIELD_AT(VolumeBounds, f04, f04, 0x04);
GAME_FIELD_AT(VolumeBounds, f06, f06, 0x06);
GAME_FIELD_AT(VolumeBounds, f08, f08, 0x08);
#define VolumeBounds_at_f00(b) ((gaddr)(b))
#define VolumeBounds_get_f00(b) rd_s16(VolumeBounds_at_f00(b))
#define VolumeBounds_set_f00(b, ...) wr_s16(VolumeBounds_at_f00(b), __VA_ARGS__)
#define VolumeBounds_at_f02(b) ((gaddr)(b) + 0x02u)
#define VolumeBounds_get_f02(b) rd_s16(VolumeBounds_at_f02(b))
#define VolumeBounds_set_f02(b, ...) wr_s16(VolumeBounds_at_f02(b), __VA_ARGS__)
#define VolumeBounds_at_f04(b) ((gaddr)(b) + 0x04u)
#define VolumeBounds_get_f04(b) rd_s16(VolumeBounds_at_f04(b))
#define VolumeBounds_set_f04(b, ...) wr_s16(VolumeBounds_at_f04(b), __VA_ARGS__)
#define VolumeBounds_at_f06(b) ((gaddr)(b) + 0x06u)
#define VolumeBounds_get_f06(b) rd_s16(VolumeBounds_at_f06(b))
#define VolumeBounds_set_f06(b, ...) wr_s16(VolumeBounds_at_f06(b), __VA_ARGS__)
#define VolumeBounds_at_f08(b) ((gaddr)(b) + 0x08u)
#define VolumeBounds_get_f08(b) rd_s16(VolumeBounds_at_f08(b))
#define VolumeBounds_set_f08(b, ...) wr_s16(VolumeBounds_at_f08(b), __VA_ARGS__)

/* A level-list entry: flags (bits $50 mark a record reference) and the model
 * descriptor it links to. */
typedef struct GAME_PACKED LevelLink {
    uint16_t flags; /* +00 */
    uint32_t linked; /* +02 */
} LevelLink;
GAME_RECORD_SIZE(LevelLink, 0x06);
GAME_FIELD_AT(LevelLink, flags, flags, 0x00);
GAME_FIELD_AT(LevelLink, linked, linked, 0x02);
#define LevelLink_at_flags(b) ((gaddr)(b))
#define LevelLink_get_flags(b) rd_u16(LevelLink_at_flags(b))
#define LevelLink_set_flags(b, ...) wr_u16(LevelLink_at_flags(b), __VA_ARGS__)
#define LevelLink_at_linked(b) ((gaddr)(b) + 0x02u)
#define LevelLink_get_linked(b) rd_u32(LevelLink_at_linked(b))
#define LevelLink_set_linked(b, ...) wr_u32(LevelLink_at_linked(b), __VA_ARGS__)

#endif
