#ifndef FA18_FLIGHT_RECORD_LAYOUTS_H
#define FA18_FLIGHT_RECORD_LAYOUTS_H

/* Layouts of the control-record logic's tables (see game/records.h for the record itself). */

#include "game/record.h"

/* A waypoint: five words as stored in VIEW_PARAMETER_TABLE and the zone view tables. A record that takes one starts
 * (create_record) or is held (set_record_view copies it into +$2C..+$37) at that cell, fraction and height; a table of
 * them is a route, ended by a negative cell. */
GAME_PACK_BEGIN
typedef struct GAME_PACKED Waypoint {
    int16_t cell_x; /* +00 */
    int16_t cell_z; /* +02 */
    int16_t x_fraction; /* +04 */
    int16_t z_fraction; /* +06 */
    int16_t height; /* +08 */
} Waypoint;
GAME_RECORD_SIZE(Waypoint, 0x0A);
GAME_FIELD_AT(Waypoint, cell_x, cell_x, 0x00);
GAME_FIELD_AT(Waypoint, cell_z, cell_z, 0x02);
GAME_FIELD_AT(Waypoint, x_fraction, x_fraction, 0x04);
GAME_FIELD_AT(Waypoint, z_fraction, z_fraction, 0x06);
GAME_FIELD_AT(Waypoint, height, height, 0x08);

/* A 10-byte zone entry. The first of a zone's entries is its header (bounds: left +00, right +02, top +04, bottom +06, and the exit
 * count +08); each exit that follows holds a record index and a view offset, and a negative first word ends a list. */
typedef struct GAME_PACKED ZoneEntry {
    int16_t marker; /* +00: negative ends the list (the header's left bound) */
    int16_t reserved_02; /* +02: the header's right bound */
    uint16_t record_index; /* +04: the exit's record (the low byte also names a stream mode); the header's top bound */
    int16_t view_offset; /* +06: the exit's view offset in the view parameter table; the header's bottom bound */
    int16_t reserved_08; /* +08: the header's exit count */
} ZoneEntry;
GAME_RECORD_SIZE(ZoneEntry, 0x0A);
GAME_FIELD_AT(ZoneEntry, marker, marker, 0x00);
GAME_FIELD_AT(ZoneEntry, reserved_02, reserved_02, 0x02);
GAME_FIELD_AT(ZoneEntry, record_index, record_index, 0x04);
GAME_FIELD_AT(ZoneEntry, view_offset, view_offset, 0x06);
GAME_FIELD_AT(ZoneEntry, reserved_08, reserved_08, 0x08);

/* A 10-byte entry of a scene record stream (the placements a scene is built from); a negative first word ends the stream. */
typedef struct GAME_PACKED SceneStreamEntry {
    int16_t template_offset; /* +00: the template's offset; negative ends the stream */
    int16_t type_word; /* +02: the record type in the low byte */
    uint16_t source_word; /* +04: kind and source index */
    int16_t geometry_offset; /* +06: the geometry table offset */
    int16_t flags_word; /* +08: flags; the low seven bits are the admission rank */
} SceneStreamEntry;
GAME_RECORD_SIZE(SceneStreamEntry, 0x0A);
GAME_FIELD_AT(SceneStreamEntry, template_offset, template_offset, 0x00);
GAME_FIELD_AT(SceneStreamEntry, type_word, type_word, 0x02);
GAME_FIELD_AT(SceneStreamEntry, source_word, source_word, 0x04);
GAME_FIELD_AT(SceneStreamEntry, geometry_offset, geometry_offset, 0x06);
GAME_FIELD_AT(SceneStreamEntry, flags_word, flags_word, 0x08);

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
 * packed original descriptor address it links to. This is a placement prefix. */
typedef struct GAME_PACKED LevelLink {
    uint16_t flags; /* +00 */
    uint32_t descriptor; /* +02: original address plus placement sorting flags */
} LevelLink;
GAME_RECORD_SIZE(LevelLink, 0x06);
GAME_FIELD_AT(LevelLink, flags, flags, 0x00);
GAME_FIELD_AT(LevelLink, descriptor, descriptor, 0x02);

/* The motion slot a control record gets in SLOT_TABLE (64 bytes, one per record index: C266AE and C28800 walk them
 * while a record's wreckage or debris falls). Positions and velocities carry eight fraction bits; the cell
 * and record fields name the control record the slot follows. */
typedef struct GAME_PACKED RecordSlot {
    int32_t x, y, z;                    /* +00: position */
    int32_t velocity[3];                /* +0C: drifts with a gravity of $100 per step, damped by 1/64 or 1/4 */
    int32_t step_velocity[3];           /* +18: the same in eight sub-steps with a gravity of $20 */
    uint16_t started;                   /* +24: zero until the first step */
    uint16_t flags;                     /* +26: bit 0 live, bits 4 and 5 pick the damping, bit 13 always in range */
    uint16_t age;                       /* +28: how far the slot's effect has run (the corner view draws it while this is at most 58, growing as it rises) */
    uint8_t unused_2A[4];
    uint16_t record;                    /* +2E: index of the control record (shifted left by 9 it is its offset) */
    uint16_t cell_x, cell_z;            /* +30: the cell the slot sits in */
    uint8_t unused_34[12];
} RecordSlot;
GAME_RECORD_SIZE(RecordSlot, 0x40);
GAME_FIELD_AT(RecordSlot, x, x, 0x00);
GAME_FIELD_AT(RecordSlot, y, y, 0x04);
GAME_FIELD_AT(RecordSlot, z, z, 0x08);
GAME_FIELD_AT(RecordSlot, velocity, velocity, 0x0C);
GAME_FIELD_AT(RecordSlot, step_velocity, step_velocity, 0x18);
GAME_FIELD_AT(RecordSlot, started, started, 0x24);
GAME_FIELD_AT(RecordSlot, flags, flags, 0x26);
GAME_FIELD_AT(RecordSlot, age, age, 0x28);
GAME_FIELD_AT(RecordSlot, record, record, 0x2E);
GAME_FIELD_AT(RecordSlot, cell_x, cell_x, 0x30);
GAME_FIELD_AT(RecordSlot, cell_z, cell_z, 0x32);

GAME_PACK_END
#endif
