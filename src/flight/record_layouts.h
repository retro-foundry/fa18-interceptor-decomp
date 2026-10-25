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

/* A row of the in-sight status table at $C2BB98: the word stored to a
 * record's +$4C and the kind it takes. */
typedef struct GAME_PACKED StatusRow {
    uint16_t word; /* +00 */
    uint16_t kind_word; /* +02: the kind is its low byte */
} StatusRow;
GAME_RECORD_SIZE(StatusRow, 0x04);
GAME_FIELD_AT(StatusRow, word, word, 0x00);
GAME_FIELD_AT(StatusRow, kind_word, kind_word, 0x02);

/* A byte pair a flagged template entry expands to ($C1D8B6). */
typedef struct GAME_PACKED TemplatePair {
    uint8_t first; /* +00 */
    uint8_t second; /* +01 */
} TemplatePair;
GAME_RECORD_SIZE(TemplatePair, 0x02);
GAME_FIELD_AT(TemplatePair, first, first, 0x00);
GAME_FIELD_AT(TemplatePair, second, second, 0x01);

/* The bounds of a candidate volume (point_inside_bounds): a height limit at
 * +0 then x and z ranges. */
typedef struct GAME_PACKED VolumeBounds {
    int16_t height_limit; /* +00 */
    int16_t x_min; /* +02 */
    int16_t x_max; /* +04 */
    int16_t z_min; /* +06 */
    int16_t z_max; /* +08 */
} VolumeBounds;
GAME_RECORD_SIZE(VolumeBounds, 0x0A);
GAME_FIELD_AT(VolumeBounds, height_limit, height_limit, 0x00);
GAME_FIELD_AT(VolumeBounds, x_min, x_min, 0x02);
GAME_FIELD_AT(VolumeBounds, x_max, x_max, 0x04);
GAME_FIELD_AT(VolumeBounds, z_min, z_min, 0x06);
GAME_FIELD_AT(VolumeBounds, z_max, z_max, 0x08);

/* A level-list entry: flags (bits $50 mark a record reference) and the model
 * descriptor it links to. */
typedef struct GAME_PACKED LevelLink {
    uint16_t flags; /* +00 */
    struct ModelDescriptor *linked; /* +02 */
} LevelLink;
GAME_RECORD_SIZE(LevelLink, 0x06);
GAME_FIELD_AT(LevelLink, flags, flags, 0x00);
GAME_FIELD_AT(LevelLink, linked, linked, 0x02);

#endif
