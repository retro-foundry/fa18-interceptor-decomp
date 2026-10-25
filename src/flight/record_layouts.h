#ifndef FA18_FLIGHT_RECORD_LAYOUTS_H
#define FA18_FLIGHT_RECORD_LAYOUTS_H

/* Layouts of the control-record logic's tables (see game/records.h for the record itself). */

#include "game/record.h"

/* A waypoint: five words as stored in VIEW_PARAMETER_TABLE and the zone view tables. A record that takes one starts
 * (create_record) or is held (set_record_view copies it into +$2C..+$37) at that cell, fraction and height; a table of
 * them is a route, ended by a negative cell. */
typedef struct GAME_PACKED Waypoint {
    union GAME_PACKED {
        uint32_t cells;
        struct GAME_PACKED {
            int16_t cell_x;
            int16_t cell_z;
        } s00;
    } u00; /* +00 */
    union GAME_PACKED {
        uint32_t fractions;
        struct GAME_PACKED {
            int16_t x_fraction;
            int16_t z_fraction;
        } s04;
    } u04; /* +04 */
    int16_t height; /* +08 */
} Waypoint;
GAME_RECORD_SIZE(Waypoint, 0x0A);
GAME_FIELD_AT(Waypoint, cell_x, u00.s00.cell_x, 0x00);
GAME_FIELD_AT(Waypoint, cells, u00.cells, 0x00);
GAME_FIELD_AT(Waypoint, cell_z, u00.s00.cell_z, 0x02);
GAME_FIELD_AT(Waypoint, x_fraction, u04.s04.x_fraction, 0x04);
GAME_FIELD_AT(Waypoint, fractions, u04.fractions, 0x04);
GAME_FIELD_AT(Waypoint, z_fraction, u04.s04.z_fraction, 0x06);
GAME_FIELD_AT(Waypoint, height, height, 0x08);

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

/* The motion slot a control record gets in SLOT_TABLE (64 bytes, one per record index: C266AE and C28800 walk them
 * while a record's wreckage or debris falls). Positions and velocities carry eight fraction bits; the cell
 * and record fields name the control record the slot follows. */
typedef struct GAME_PACKED RecordSlot {
    int32_t x, y, z;                    /* +00: position */
    int32_t velocity[3];                /* +0C: drifts with a gravity of $100 per step, damped by 1/64 or 1/4 */
    int32_t step_velocity[3];           /* +18: the same in eight sub-steps with a gravity of $20 */
    uint16_t started;                   /* +24: zero until the first step */
    uint16_t flags;                     /* +26: bit 0 live, bits 4 and 5 pick the damping, bit 13 always in range */
    uint8_t unknown_28[6];
    uint16_t record;                    /* +2E: index of the control record (shifted left by 9 it is its offset) */
    uint16_t cell_x, cell_z;            /* +30: the cell the slot sits in */
    uint8_t unknown_34[12];
} RecordSlot;
GAME_RECORD_SIZE(RecordSlot, 0x40);
GAME_FIELD_AT(RecordSlot, x, x, 0x00);
GAME_FIELD_AT(RecordSlot, y, y, 0x04);
GAME_FIELD_AT(RecordSlot, z, z, 0x08);
GAME_FIELD_AT(RecordSlot, velocity, velocity, 0x0C);
GAME_FIELD_AT(RecordSlot, step_velocity, step_velocity, 0x18);
GAME_FIELD_AT(RecordSlot, started, started, 0x24);
GAME_FIELD_AT(RecordSlot, flags, flags, 0x26);
GAME_FIELD_AT(RecordSlot, record, record, 0x2E);
GAME_FIELD_AT(RecordSlot, cell_x, cell_x, 0x30);
GAME_FIELD_AT(RecordSlot, cell_z, cell_z, 0x32);

#endif
