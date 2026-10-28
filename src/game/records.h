#ifndef FA18_GAME_RECORDS_H
#define FA18_GAME_RECORDS_H

/* Layouts shared by several subsystems (see record.h for how they are read). */

#include "game/record.h"

/* A signed 16-bit point; vertex tables are arrays of these. */
GAME_PACK_BEGIN
typedef struct GAME_PACKED Point3 {
    int16_t x; /* +00 */
    int16_t y; /* +02 */
    int16_t z; /* +04 */
} Point3;
GAME_RECORD_SIZE(Point3, 0x06);
GAME_FIELD_AT(Point3, x, x, 0x00);
GAME_FIELD_AT(Point3, y, y, 0x02);
GAME_FIELD_AT(Point3, z, z, 0x04);

/* A signed 16-bit (x, y) pair: the vertices of a flat polygon. */
typedef struct GAME_PACKED Point2 {
    int16_t x; /* +00 */
    int16_t y; /* +02 */
} Point2;
GAME_RECORD_SIZE(Point2, 0x04);
GAME_FIELD_AT(Point2, x, x, 0x00);
GAME_FIELD_AT(Point2, y, y, 0x02);

/* A 3x3 word rotation matrix, row by row, 8 fraction bits (CAMERA_MATRIX,
 * VIEW_ANGLE_MATRIX). */
typedef struct GAME_PACKED Matrix3 {
    int16_t m[3][3]; /* row by row: m[0][0] +00, m[0][1] +02, m[0][2] +04, m[1][0] +06 ... m[2][2] +10 */
} Matrix3;
GAME_RECORD_SIZE(Matrix3, 0x12);

/* A control record (CONTROL_RECORD_BYTES). The 32-byte workspace records
 * share its prefix up to +$10 (cell, fraction and height fields), which is
 * why one layout serves both there. Fields without a documented use keep
 * their offset as name. */
typedef struct GAME_PACKED ControlRecord {
    /* The two words are the halves of one long (head high); the host keeps that long's value, so the words swap places there. */
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
    uint16_t f02w; /* state word (high byte, low byte) */
    uint16_t head; /* the model index / flags word (high byte, low byte) */
#else
    uint16_t head; /* +00: the model index / flags word (high byte, low byte) */
    uint16_t f02w; /* +02: state word (high byte, low byte) */
#endif
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
    uint8_t kind;
    uint8_t state;
    uint16_t cell_z;
    uint16_t cell_x;
#else
    uint8_t state; /* +04 */
    uint8_t kind; /* +05 */
    uint16_t cell_x; /* +06 */
    uint16_t cell_z; /* +08 */
#endif
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
    int16_t x_fraction;
    uint8_t region_square; /* the square of the cell in its region (15: refresh) */
    uint8_t cell_square;
#else
    uint8_t cell_square; /* +0A */
    uint8_t region_square; /* +0B: the square of the cell in its region (15: refresh) */
    int16_t x_fraction; /* +0C */
#endif
    int16_t z_fraction; /* +0E */
    int32_t height; /* +10 */
    int32_t position[3]; /* +14: x, y and z (x +14, y +18, z +1C) */
    uint8_t status; /* +20 */
    uint8_t status_b; /* +21: the second status byte (bit 0: tested for the player together with bit 7 of the state) */
    int16_t depth_sin; /* +22 */
    uint16_t depth_cos; /* +24 */
    uint16_t pitch_advance; /* +26: added to the first angle (pitch, +66) every update by the matrix update; eased toward $50 (one degree), cleared while the speed is below its threshold; starts at $14 */
    uint8_t pitch_ramp; /* +28: stick Y response ramp, limit 20 */
    uint8_t yaw_ramp; /* +29: rudder keys (bits 6-7), limit 20 */
    uint8_t roll_ramp; /* +2A: stick X response ramp, limit 60 */
    uint8_t throttle_level; /* +2B: the throttle position, 0 to $78 (100%); the F keys set multiples of 12, a stream start sets $60 (80%) */
    uint16_t view_a; /* +2C */
    uint16_t view_b; /* +2E */
    uint16_t view_c; /* +30 */
    uint16_t view_d; /* +32 */
    uint32_t view_e; /* +34 */
    uint8_t view_link; /* +38 */
    uint8_t trim_period; /* +39: low nibble the throttle trim count, high nibble a period counter */
    uint8_t view_entry; /* +3A: index into the view parameter table */
    uint8_t gun_cooldown; /* +3B: the gun cooldown, counted down once per source quantum; the message loop stays active while it is positive */
    uint8_t damage_hits; /* +3C: low nibble the hits taken (3 destroys it) */
    uint8_t history_length; /* +3D: samples in the position history */
    int32_t velocity[3]; /* +3E: the direction it steers along, by axis (the matrix update tracks it, range $7D0) */
    int16_t range; /* +4A */
    uint16_t maneuver_timer; /* +4C */
    uint16_t ground_height; /* +4E: height of the ground under the record (first probe) */
    uint16_t pending; /* +50 */
    uint16_t previous_pending; /* +52 */
    int16_t pending_sign; /* +54 */
    uint16_t pitch_rate; /* +56 */
    int16_t yaw_rate; /* +58 */
    uint16_t roll_rate; /* +5A */
    uint8_t unused_5C[1];
    uint8_t zone; /* +5D */
    uint8_t record_index; /* +5E: its own slot, written when a region spawns it */
    uint8_t stores; /* +5F: two four-bit store counts (the HUD shows the high and the low nibble) */
    uint16_t gun_rounds; /* +60: 500 at the start; the cannon takes 3 per burst */
    uint8_t object_type; /* +62 */
    uint8_t weapon_state; /* +63: weapon class (high nibble: 1 gun), display mode (low nibble) */
    uint8_t control_flags; /* +64 */
    uint8_t controls; /* +65 */
    uint16_t pitch; /* +66: pitch, 1/80 degree (28800 a turn; negative = nose up) */
    uint16_t heading; /* +68 */
    uint16_t roll; /* +6A: roll, 1/80 degree */
    uint16_t target_speed; /* +6C: the speed the record is steering to; the autopilot picks its turn-rate table by it (it starts at $2000 with the speed) */
    uint16_t speed; /* +6E */
    uint8_t marker_position; /* +70 */
    uint8_t marker_heading; /* +71 */
    uint32_t fuel; /* +72 */
    uint16_t speed_offset_target; /* +76: looked up from the speed (TABLE_76_TARGET) */
    uint16_t speed_offset; /* +78: ramps to the target; speed = speed_offset + target_speed */
    uint8_t region_state; /* +7A: 3 once its region has placed it, 4 or 5 as it is released */
    uint8_t model_flags; /* +7B: the model frame flags (bit 7 clear and no low nibble: eligible) */
    uint8_t command_flags; /* +7C: command in the low nibble (the player's record; the update acts on it, $C230E8/$C23116: 1 sets the gun timers, 3 makes a type $30 record, 9 plays a programmed sound, 14 and above make a type $31 record; $0A is set by the eject toggle, $0F by the modified FLARE key), level in bits 4-6, bit 7 a flag */
    uint8_t detail_shift; /* +7D */
    int16_t turn_response_limit; /* +7E: the largest turn response the matrix update applies ($1400 at the start, halved for some types) */
    Matrix3 orientation; /* +80: the rotation matrix, 2.14 */
    Matrix3 inverse; /* +92: the inverse orientation matrix */
    Point3 points[58]; /* +A4: the record's bank of model vertices as words (x, y, z): the first four are the offsets of four parts of the model, shifted down by detail_shift when used; the rest are the working vertices the renderer derives (render/vertex_tail.c) */
} ControlRecord;
GAME_RECORD_SIZE(ControlRecord, 0x200);
GAME_FIELD_AT(ControlRecord, head, head, 0x00);
GAME_FIELD_AT(ControlRecord, f02w, f02w, 0x02);
GAME_FIELD_AT(ControlRecord, state, state, 0x04);
GAME_FIELD_AT(ControlRecord, kind, kind, 0x05);
GAME_FIELD_AT(ControlRecord, cell_x, cell_x, 0x06);
GAME_FIELD_AT(ControlRecord, cell_z, cell_z, 0x08);
GAME_FIELD_AT(ControlRecord, cell_square, cell_square, 0x0A);
GAME_FIELD_AT(ControlRecord, region_square, region_square, 0x0B);
GAME_FIELD_AT(ControlRecord, x_fraction, x_fraction, 0x0C);
GAME_FIELD_AT(ControlRecord, z_fraction, z_fraction, 0x0E);
GAME_FIELD_AT(ControlRecord, height, height, 0x10);
GAME_FIELD_AT(ControlRecord, status, status, 0x20);
GAME_FIELD_AT(ControlRecord, status_b, status_b, 0x21);
GAME_FIELD_AT(ControlRecord, depth_sin, depth_sin, 0x22);
GAME_FIELD_AT(ControlRecord, depth_cos, depth_cos, 0x24);
GAME_FIELD_AT(ControlRecord, pitch_advance, pitch_advance, 0x26);
GAME_FIELD_AT(ControlRecord, pitch_ramp, pitch_ramp, 0x28);
GAME_FIELD_AT(ControlRecord, yaw_ramp, yaw_ramp, 0x29);
GAME_FIELD_AT(ControlRecord, roll_ramp, roll_ramp, 0x2A);
GAME_FIELD_AT(ControlRecord, throttle_level, throttle_level, 0x2B);
GAME_FIELD_AT(ControlRecord, view_a, view_a, 0x2C);
GAME_FIELD_AT(ControlRecord, view_b, view_b, 0x2E);
GAME_FIELD_AT(ControlRecord, view_c, view_c, 0x30);
GAME_FIELD_AT(ControlRecord, view_d, view_d, 0x32);
GAME_FIELD_AT(ControlRecord, view_e, view_e, 0x34);
GAME_FIELD_AT(ControlRecord, view_link, view_link, 0x38);
GAME_FIELD_AT(ControlRecord, trim_period, trim_period, 0x39);
GAME_FIELD_AT(ControlRecord, view_entry, view_entry, 0x3A);
GAME_FIELD_AT(ControlRecord, gun_cooldown, gun_cooldown, 0x3B);
GAME_FIELD_AT(ControlRecord, damage_hits, damage_hits, 0x3C);
GAME_FIELD_AT(ControlRecord, history_length, history_length, 0x3D);
GAME_FIELD_AT(ControlRecord, range, range, 0x4A);
GAME_FIELD_AT(ControlRecord, maneuver_timer, maneuver_timer, 0x4C);
GAME_FIELD_AT(ControlRecord, ground_height, ground_height, 0x4E);
GAME_FIELD_AT(ControlRecord, pending, pending, 0x50);
GAME_FIELD_AT(ControlRecord, previous_pending, previous_pending, 0x52);
GAME_FIELD_AT(ControlRecord, pending_sign, pending_sign, 0x54);
GAME_FIELD_AT(ControlRecord, pitch_rate, pitch_rate, 0x56);
GAME_FIELD_AT(ControlRecord, yaw_rate, yaw_rate, 0x58);
GAME_FIELD_AT(ControlRecord, roll_rate, roll_rate, 0x5A);
GAME_FIELD_AT(ControlRecord, zone, zone, 0x5D);
GAME_FIELD_AT(ControlRecord, record_index, record_index, 0x5E);
GAME_FIELD_AT(ControlRecord, stores, stores, 0x5F);
GAME_FIELD_AT(ControlRecord, gun_rounds, gun_rounds, 0x60);
GAME_FIELD_AT(ControlRecord, object_type, object_type, 0x62);
GAME_FIELD_AT(ControlRecord, weapon_state, weapon_state, 0x63);
GAME_FIELD_AT(ControlRecord, control_flags, control_flags, 0x64);
GAME_FIELD_AT(ControlRecord, controls, controls, 0x65);
GAME_FIELD_AT(ControlRecord, pitch, pitch, 0x66);
GAME_FIELD_AT(ControlRecord, heading, heading, 0x68);
GAME_FIELD_AT(ControlRecord, roll, roll, 0x6A);
GAME_FIELD_AT(ControlRecord, target_speed, target_speed, 0x6C);
GAME_FIELD_AT(ControlRecord, speed, speed, 0x6E);
GAME_FIELD_AT(ControlRecord, marker_position, marker_position, 0x70);
GAME_FIELD_AT(ControlRecord, marker_heading, marker_heading, 0x71);
GAME_FIELD_AT(ControlRecord, fuel, fuel, 0x72);
GAME_FIELD_AT(ControlRecord, speed_offset_target, speed_offset_target, 0x76);
GAME_FIELD_AT(ControlRecord, speed_offset, speed_offset, 0x78);
GAME_FIELD_AT(ControlRecord, region_state, region_state, 0x7A);
GAME_FIELD_AT(ControlRecord, model_flags, model_flags, 0x7B);
GAME_FIELD_AT(ControlRecord, command_flags, command_flags, 0x7C);
GAME_FIELD_AT(ControlRecord, points, points, 0xA4);
GAME_FIELD_AT(ControlRecord, detail_shift, detail_shift, 0x7D);
GAME_FIELD_AT(ControlRecord, turn_response_limit, turn_response_limit, 0x7E);

/* A signed 32-bit point (a long[3] block such as TARGET_POINT). */
typedef struct GAME_PACKED Point3L {
    int32_t l[3]; /* x +00, y +04, z +08 */
} Point3L;
GAME_RECORD_SIZE(Point3L, 0x0C);

/* One row of a 3x3 word matrix (8 fraction bits). */
typedef struct GAME_PACKED MatrixRow {
    int16_t x; /* +00 */
    int16_t y; /* +02 */
    int16_t z; /* +04 */
} MatrixRow;
GAME_RECORD_SIZE(MatrixRow, 0x06);
GAME_FIELD_AT(MatrixRow, x, x, 0x00);
GAME_FIELD_AT(MatrixRow, y, y, 0x02);
GAME_FIELD_AT(MatrixRow, z, z, 0x04);

/* A table of signed words, by index. */
typedef struct GAME_PACKED WordTable {
    int16_t w[];
} WordTable;

/* Tables of longs and of bytes, by index. */
typedef struct GAME_PACKED LongTable {
    uint32_t l[];
} LongTable;
typedef struct GAME_PACKED ByteTable {
    uint8_t b[];
} ByteTable;

/* The four bitplane pointers of one page (page_plane_table's entries), most significant plane first. */
typedef struct GAME_PACKED PlaneTable {
    uint8_t *plane[4];
} PlaneTable;
GAME_RECORD_SIZE(PlaneTable, 0x10);


/* The header of the polygon clipper's input: a shift and a vertex count; the
 * vertices (Point3) follow. */
typedef struct GAME_PACKED ClipInput {
    uint16_t shift; /* +00 */
    uint16_t count; /* +02 */
    Point3 vertex[255]; /* +04: the polygon's vertices follow the header */
} ClipInput;
GAME_RECORD_SIZE(ClipInput, 0x5FE);
GAME_FIELD_AT(ClipInput, shift, shift, 0x00);
GAME_FIELD_AT(ClipInput, count, count, 0x02);

/* A screen position as two words (PROJECTED_PAIR, SEEKER_MARK);
 * PROJECTED_PAIR holds -1 in both when off screen. */
typedef struct GAME_PACKED ScreenPair {
    int16_t x; /* +00 */
    int16_t y; /* +02 */
} ScreenPair;
GAME_RECORD_SIZE(ScreenPair, 0x04);
GAME_FIELD_AT(ScreenPair, x, x, 0x00);
GAME_FIELD_AT(ScreenPair, y, y, 0x02);

/* The observer (OBSERVER): the viewpoint's negated in-cell offsets
 * (set_observer_position) and its world position at +$0C. */
typedef struct GAME_PACKED Observer {
    int32_t offset_x; /* +00 */
    int32_t offset_y; /* +04 */
    int32_t offset_z; /* +08 */
    int32_t position[3]; /* +0C: the world position, x +0C, y +10, z +14 */
} Observer;
GAME_RECORD_SIZE(Observer, 0x18);
GAME_FIELD_AT(Observer, offset_x, offset_x, 0x00);
GAME_FIELD_AT(Observer, offset_y, offset_y, 0x04);
GAME_FIELD_AT(Observer, offset_z, offset_z, 0x08);

/* A 3x3 matrix of longs, row by row (MATRIX_TRANSFORM_PRODUCT). */
typedef struct GAME_PACKED Matrix3L {
    uint32_t m00; /* +00 */
    int32_t m01; /* +04 */
    int32_t m02; /* +08 */
    int32_t m10; /* +0C */
    int32_t m11; /* +10 */
    int32_t m12; /* +14 */
    int32_t m20; /* +18 */
    uint32_t m21; /* +1C */
    int32_t m22; /* +20 */
} Matrix3L;
GAME_RECORD_SIZE(Matrix3L, 0x24);
GAME_FIELD_AT(Matrix3L, m00, m00, 0x00);
GAME_FIELD_AT(Matrix3L, m01, m01, 0x04);
GAME_FIELD_AT(Matrix3L, m02, m02, 0x08);
GAME_FIELD_AT(Matrix3L, m10, m10, 0x0C);
GAME_FIELD_AT(Matrix3L, m11, m11, 0x10);
GAME_FIELD_AT(Matrix3L, m12, m12, 0x14);
GAME_FIELD_AT(Matrix3L, m20, m20, 0x18);
GAME_FIELD_AT(Matrix3L, m21, m21, 0x1C);
GAME_FIELD_AT(Matrix3L, m22, m22, 0x20);

/* The two view-space points of a segment (SEGMENT_POINTS). */
typedef struct GAME_PACKED SegmentPoints {
    int16_t x0; /* +00 */
    int16_t y0; /* +02 */
    uint16_t z0; /* +04 */
    int16_t x1; /* +06 */
    int16_t y1; /* +08 */
    uint16_t z1; /* +0A */
} SegmentPoints;
GAME_RECORD_SIZE(SegmentPoints, 0x0C);
GAME_FIELD_AT(SegmentPoints, x0, x0, 0x00);
GAME_FIELD_AT(SegmentPoints, y0, y0, 0x02);
GAME_FIELD_AT(SegmentPoints, z0, z0, 0x04);
GAME_FIELD_AT(SegmentPoints, x1, x1, 0x06);
GAME_FIELD_AT(SegmentPoints, y1, y1, 0x08);
GAME_FIELD_AT(SegmentPoints, z1, z1, 0x0A);

/* A ground point as an (x, z) word pair (transform_ground_points). */
typedef struct GAME_PACKED GroundPoint {
    int16_t x; /* +00 */
    int16_t z; /* +02 */
} GroundPoint;
GAME_RECORD_SIZE(GroundPoint, 0x04);
GAME_FIELD_AT(GroundPoint, x, x, 0x00);
GAME_FIELD_AT(GroundPoint, z, z, 0x02);


/* Row types of the template selection tables (world/template_placements.c). */
/* Per viewer orientation (four of them, picked through selector_map): the octant a row's helper byte is read at, as a permutation of
 * 0..7 (the identity, its reverse, and the two rotations by four). */
typedef struct GAME_PACKED { uint8_t octant[8]; } RowHelperRow;
/* The same for the sixteen group selectors: a permutation of 0..15 per orientation (rows of a 4x4 cell group reversed and mirrored). */
typedef struct GAME_PACKED { uint8_t selector[16]; } GroupHelperRow;
/* The same for the 21 template types: a permutation of 0..20 per orientation, in rows of 24 with three zero bytes of padding. */
typedef struct GAME_PACKED { uint8_t type[24]; } TranslateRow;
/* One line of a message text: its flags and colour, the characters with the NUL that ends them, and the wait byte that follows. */
#define MSG_LINE(chars) struct GAME_PACKED { uint8_t flags; uint8_t colour; char text[(chars) + 1]; uint8_t wait; }

/* A message-table entry (cockpit/message_line.c, game/messages.c): a flag byte (the low six bits are the display time, bit 6 and
 * bit 7 mark how it is shown), the 26 characters of its line and the sound to play. */
typedef struct GAME_PACKED MessageEntry {
    uint8_t flags; /* +00 */
    uint8_t text[26]; /* +01 */
    uint8_t sound; /* +1B */
} MessageEntry;
GAME_RECORD_SIZE(MessageEntry, 0x1C);
GAME_FIELD_AT(MessageEntry, flags, flags, 0x00);
GAME_FIELD_AT(MessageEntry, text, text, 0x01);
GAME_FIELD_AT(MessageEntry, sound, sound, 0x1B);
/* A 256-byte descriptor packet, as copy_descriptor_packet (world/template_placements.c) builds it from a model's packet: the
 * placement entry's extra long, the packet header word and a box (two x words, two z words), then the groups it chains: per
 * group a header word, the same box, a link long (the next group, or the end), a point count and 6-byte points (x, y, z). */
typedef struct GAME_PACKED DescriptorPacket {
    uint32_t extra;         /* +00: the placement entry's extra long; the bytes at +2 and +3 are the cell the packet is for */
    uint16_t header;        /* +04 */
    int16_t box_x[2];       /* +06: shifted by the entry's x */
    int16_t box_z[2];       /* +0A: shifted by the entry's z */
    uint8_t groups[242];    /* +0E */
} DescriptorPacket;
GAME_RECORD_SIZE(DescriptorPacket, 0x100);
GAME_FIELD_AT(DescriptorPacket, extra, extra, 0x00);
GAME_FIELD_AT(DescriptorPacket, header, header, 0x04);
GAME_FIELD_AT(DescriptorPacket, box_x, box_x, 0x06);
GAME_FIELD_AT(DescriptorPacket, box_z, box_z, 0x0A);
GAME_FIELD_AT(DescriptorPacket, groups, groups, 0x0E);


/* A signed (x, y) offset in screen pixels. */
typedef struct GAME_PACKED OffsetPair { int16_t x, y; } OffsetPair;
GAME_RECORD_SIZE(OffsetPair, 0x04);
GAME_FIELD_AT(OffsetPair, x, x, 0x00);
GAME_FIELD_AT(OffsetPair, y, y, 0x02);

/* A model descriptor: the placement routine that draws it, a pointer to the model's data (its header word picks
 * the attribute table), its command stream and auxiliary data, and its face list. */
typedef struct GAME_PACKED ModelDescriptor {
    uint32_t routine; /* +00: the placement routine; a negative value disables the entry */
    uint8_t *data; /* +04 */
    uint8_t *control_stream; /* +08: the model's command stream */
    uint8_t *aux; /* +0C: its auxiliary data */
    uint8_t *faces; /* +10 */
} ModelDescriptor;
GAME_RECORD_SIZE(ModelDescriptor, 0x14);
GAME_FIELD_AT(ModelDescriptor, routine, routine, 0x00);
GAME_FIELD_AT(ModelDescriptor, data, data, 0x04);
GAME_FIELD_AT(ModelDescriptor, control_stream, control_stream, 0x08);
GAME_FIELD_AT(ModelDescriptor, aux, aux, 0x0C);
GAME_FIELD_AT(ModelDescriptor, faces, faces, 0x10);


/* The ILBM bitmap header (BMHD) of a cockpit picture, kept with the loaded bitmap; the fields are
 * converted from the file's big-endian bytes when the picture is loaded. */
typedef struct GAME_PACKED IlbmHeader {
    uint16_t width;
    uint16_t height;
    int16_t x;
    int16_t y;
    uint8_t planes;
    uint8_t masking;
    uint8_t compression;
    uint8_t pad;
    uint16_t transparent;
    uint8_t x_aspect;
    uint8_t y_aspect;
    int16_t page_width;
    int16_t page_height;
} IlbmHeader;
GAME_RECORD_SIZE(IlbmHeader, 20);

GAME_PACK_END
#endif
