/* Setting the scene up around the player's record (see scene_setup.h). */
#include "world/scene_setup.h"

#include "flight/control_records.h"
#include "game/fault.h"
#include "game/globals.h"
#include "math/matrix.h"
#include "game/records.h"
#include "game/shapes.h"
#include "game/game_vars.h"

#define ROOT CONTROL_RECORDS

/* MOVEM.W sign-extends into the long, and SWAP then leaves that sign in
 * the low word. */
static int32_t swapped_word(int16_t v) {
    return (int32_t)(((uint32_t)(uint16_t)v << 16) | (uint16_t)(v < 0 ? 0xFFFF : 0));
}

/* One of the two bytes GRID_ADJUST_BYTES holds for a grid square. */
static int16_t grid_adjust(int16_t square, int second) {
    return (int16_t)(int8_t)GAME_VAR_GET_OFF(u8, Vars_C1, grid_adjust_bytes, (gaddr)(int32_t)(int16_t)(2 * square) + (gaddr)second);
}

/* The scene pointers for the chosen input: the first is always the same
 * routine, the rest come from the table. */
static void take_scene_pointers(uint8_t input) {
    gaddr from = SCENE_POINTER_TABLE + (gaddr)(input == 0x10 ? 0x3C : 0x50);
    int k;

    GAME_VAR_SET(Vars_C2, scene_pointers, 0x00C1ED4Cu);
    for (k = 1; k < 5; k++) GAME_VAR_SET_OFF(u32, Vars_C2, scene_pointers, (gaddr)(4 * k), GAME_GET_OFF(u32, Shape_l0, from, l0, (gaddr)(4 * k)));
}

/* The root's kind byte, from the scene's second pointer: its first word,
 * or one of the two after it, indexes a byte list. */
static void take_root_kind(void) {
    gaddr scene = GAME_VAR_GET(Vars_C2, scene_pointers_04);
    int16_t word = GAME_GET(Shape_w0_w2_w4_b6, scene, w0), at;

    if (word >= 0) word = (word & 0x4000) ? GAME_GET(Shape_w0_w2_w4_b6, scene, w2) : GAME_GET(Shape_w0_w2_w4_b6, scene, w4);
    at = (int16_t)(word & 0xFFF);
    GAME_SET(ControlRecord, ROOT, detail_shift, (uint8_t)(GAME_GET_OFF(u8, Shape_w0_w2_w4_b6, scene, b6, (gaddr)(int32_t)at) & 0x0F));
}

/* The flags the root starts a scene with. */
static void clear_root_flags(void) {
    GAME_SET(ControlRecord, ROOT, head, (uint16_t)(GAME_GET(ControlRecord, ROOT, head) & 0xF9FF));
    GAME_SET(ControlRecord, ROOT, f02w, (uint16_t)(GAME_GET(ControlRecord, ROOT, f02w) & 0xDEFF));
    GAME_SET(ControlRecord, ROOT, f02w, (uint16_t)(GAME_GET(ControlRecord, ROOT, f02w) & 0x7FF7));
    GAME_SET(ControlRecord, ROOT, f02b, (uint8_t)(GAME_GET(ControlRecord, ROOT, f02b) & (uint8_t)~0x10u));
    GAME_SET(ControlRecord, ROOT, f02w, (uint16_t)(GAME_GET(ControlRecord, ROOT, f02w) | 0x80));
    GAME_SET(ControlRecord, ROOT, state, (uint8_t)(GAME_GET(ControlRecord, ROOT, state) & 0x3F));
    GAME_SET(ControlRecord, ROOT, state, (uint8_t)(GAME_GET(ControlRecord, ROOT, state) & (uint8_t)~0x02u));
    GAME_SET(ControlRecord, ROOT, state, (uint8_t)(GAME_GET(ControlRecord, ROOT, state) & 0xF7));
    GAME_SET(ControlRecord, ROOT, status, (uint8_t)(GAME_GET(ControlRecord, ROOT, status) & (uint8_t)~0x01u));
    GAME_SET(ControlRecord, ROOT, status, (uint8_t)(GAME_GET(ControlRecord, ROOT, status) & (uint8_t)~0x04u));
    GAME_SET(ControlRecord, ROOT, status, (uint8_t)(GAME_GET(ControlRecord, ROOT, status) & (uint8_t)~0x02u));
    GAME_SET(ControlRecord, ROOT, f7C, 0);
}

/* The pose an entry whose first word is not negative gives: the first two
 * words are the grid square, the rest and the entry's three-word tail the
 * position within it. The orientation comes from the tail's last word.
 * `record` is the root, except after a rejected negative entry: the
 * original does not put the record pointer back, so a retry writes
 * through the record that entry had named. */
static void place_root_from_entry(gaddr record, gaddr entry, const int16_t v[5]) {
    int16_t tail[3], square = v[2], k;
    gaddr pair = GRID_ADJUST_WORDS + (gaddr)(int32_t)(int16_t)(square * 4);
    int32_t x, z, dx, dz;

    GAME_VAR_SET(Vars_C4, condition_key_a, v[0]);
    GAME_VAR_SET(Vars_C4, condition_key_b, v[1]);
    GAME_SET(ControlRecord, record, f0B, (uint8_t)square);
    for (k = 0; k < 3; k++) tail[k] = GAME_GET_OFF(s16, Shape_wA, entry, wA, (gaddr)(2 * k));

    GAME_SET(ControlRecord, record, cell_x, (int16_t)((int16_t)(v[0] << 2) + grid_adjust(square, 0)));
    GAME_VAR_SET(Vars_C4, grid_origin_x, GAME_GET_AS(s16, ControlRecord, record, cell_x));
    GAME_VAR_SET(Vars_C4, grid_origin_z, (int16_t)((int16_t)(v[1] << 2) + grid_adjust(square, 1)));
    GAME_SET(ControlRecord, record, cell_z, GAME_VAR_GET_AS(s16, Vars_C4, grid_origin_z));

    x = (int32_t)((uint32_t)swapped_word(v[0]) << 8);
    z = (int32_t)((uint32_t)swapped_word(v[1]) << 8);
    x += (int32_t)((uint32_t)(int32_t)GAME_GET(Shape_w0_w2, pair, w0) << 10);
    z += (int32_t)((uint32_t)(int32_t)GAME_GET(Shape_w0_w2, pair, w2) << 10);
    dx = (int32_t)((uint32_t)(int32_t)v[3] << 10) + (int32_t)((uint32_t)(int32_t)tail[0] << 4);
    dz = (int32_t)((uint32_t)(int32_t)v[4] << 10) + (int32_t)((uint32_t)(int32_t)tail[1] << 4);
    GAME_SET(ControlRecord, record, position_y, 0x708);
    x += dx;
    z += dz;
    GAME_SET(ControlRecord, record, position_x, (uint32_t)x);
    GAME_SET(ControlRecord, record, position_z, (uint32_t)z);
    GAME_SET(Point3L, TARGET_POINT, x, (uint32_t)-dx);
    GAME_SET(Point3L, TARGET_POINT, z, (uint32_t)-dz);
    GAME_VAR_SET(Vars_C4, position_bias, 0xFFFFF8F8u);
    GAME_SET(ControlRecord, record, x_fraction, (int16_t)(dx >> 8));
    GAME_SET(ControlRecord, record, z_fraction, (int16_t)(dz >> 8));
    GAME_SET(ControlRecord, record, height, 0xFFFFFFF9u);
    set_record_orientation(record, 0, (uint16_t)((uint16_t)((uint16_t)tail[2] * 10) << 3), 0);
}

/* Two bits of a coordinate as a quadrant byte, the way the root keeps it. */
static uint8_t quadrant(int16_t across, int16_t along) {
    uint8_t a = (uint8_t)-(uint8_t)((uint8_t)(across & 3) - 3);
    uint8_t b = (uint8_t)-(uint8_t)((uint8_t)(along & 3) - 3);
    return (uint8_t)((uint8_t)(b * 4) + a);
}

/* The pose a negative entry gives: the record it names carries the root's
 * angles, and the root stands at a point through that record's inverse
 * orientation. */
static void place_root_from_record(gaddr selected, int16_t index) {
    gaddr descriptor = GAME_VAR_GET_OFF(u32, Vars_C2, scene_pointers_10, (gaddr)(int32_t)(int16_t)(index * 20));
    int32_t height = GAME_GET(Shape_l2, descriptor, l2), out[3], x, z;
    int16_t across, along;

    if (height >= 0) {
        fatal_error(0x28);
        height = 0;
    }
    height &= 0x7FFFFFFF;
    GAME_SET(ControlRecord, ROOT, height, (uint32_t)(height + 7));
    GAME_SET(ControlRecord, ROOT, position_y, (uint32_t)((int32_t)((uint32_t)height << 8) + 0x708));
    GAME_SET(ControlRecord, ROOT, state, (uint8_t)(GAME_GET(ControlRecord, ROOT, state) | 0xC0));
    GAME_SET(ControlRecord, ROOT, state, (uint8_t)(GAME_GET(ControlRecord, ROOT, state) | 0x08));
    GAME_SET(ControlRecord, ROOT, fB8, 0);
    GAME_SET(ControlRecord, ROOT, f66l, GAME_GET(ControlRecord, selected, f66l));
    GAME_SET(ControlRecord, ROOT, f6A, GAME_GET(ControlRecord, selected, f6A));

    local_to_world(selected, selected + RECORD_INVERSE, 0x0B, 0, 0x68, out);
    GAME_SET(ControlRecord, ROOT, position_x, (uint32_t)out[0]);
    GAME_SET(ControlRecord, ROOT, position_z, (uint32_t)out[2]);
    GAME_SET(ControlRecord, ROOT, x_fraction, (int16_t)((out[0] & 0x3FFFFF) >> 8));
    GAME_SET(ControlRecord, ROOT, z_fraction, (int16_t)((out[2] & 0x3FFFFF) >> 8));

    x = out[0] & 0x1FFFFFFF;
    z = out[2] & 0x1FFFFFFF;
    across = (int16_t)((int16_t)(x >> 16) >> 4);
    along = (int16_t)((int16_t)(z >> 16) >> 4);
    GAME_SET(ControlRecord, ROOT, f0Ab, quadrant(across, along));
    across = (int16_t)(across >> 2);
    along = (int16_t)(along >> 2);
    GAME_SET(ControlRecord, ROOT, cell_x, across);
    GAME_SET(ControlRecord, ROOT, cell_z, along);
    GAME_SET(ControlRecord, ROOT, f0B, quadrant(across, along));

    set_record_orientation(ROOT, GAME_GET(ControlRecord, ROOT, f66w), GAME_GET(ControlRecord, ROOT, f68), GAME_GET(ControlRecord, ROOT, f6A));
}

void place_scene_root(void) {
    gaddr record;
    uint8_t input;

    GAME_VAR_SET(Vars_C4, update_mask, 0xFF);
    prepare_player_record();
    reset_player_record();
    GAME_VAR_SET(Vars_C4, context_record, 0);
    GAME_SET(ControlRecord, ROOT, f2B, 9);
    GAME_VAR_SET(Vars_C4, control_accumulator_y, 9 << 3);
    GAME_VAR_SET(Vars_C4, control_accumulator_companion, 9 << 3);
    GAME_VAR_SET(Vars_C4, fire_state, 0xFE);
    input = GAME_VAR_GET(Vars_C4, postflight_failure_input);
    GAME_SET(ControlRecord, ROOT, f62, input);
    take_scene_pointers(input);
    take_root_kind();
    GAME_VAR_SET(Vars_C4, scene_root_ready, 0);
    clear_root_flags();
    GAME_VAR_SET(Vars_C4, script_count, 0);
    GAME_VAR_SET(Vars_C4, function_key_level, 0);
    GAME_VAR_SET(Vars_C4, bar_e_flag, 0);
    GAME_VAR_SET(Vars_C4, bar_redraws_e, 0);

    record = ROOT;
    for (;;) {
        gaddr entry = SCENE_POSE_TABLE
                    + (gaddr)(int32_t)(int16_t)((int16_t)(int8_t)GAME_VAR_GET(Vars_C4, scene_pose_entry) << 4);
        int16_t v[5], index;
        int k;

        for (k = 0; k < 5; k++) v[k] = GAME_GET_OFF(s16, Shape_w0, entry, w0, (gaddr)(2 * k));
        if (v[0] >= 0) {
            place_root_from_entry(record, entry, v);
            return;
        }
        index = (int16_t)(v[0] & 0x7FFF);
        record += (gaddr)(int32_t)(int16_t)((int16_t)(index << 8) * 2);
        if (!(GAME_GET(Shape_b1, record, b1) & 0x40)) {
            GAME_VAR_SET(Vars_C4, scene_pose_entry, 0);
            continue;
        }
        place_root_from_record(record, index);
        return;
    }
}

void reset_scene_recorder(void) {
    GAME_VAR_SET(Vars_C4, recorder_cursor, GAME_VAR_GET(Vars_C4, recorder_start));
    GAME_VAR_SET(Vars_C4, recorder_word_cursor, GAME_VAR_GET(Vars_C4, recorder_words));
    GAME_VAR_SET(Vars_C4, playback_bytes, GAME_VAR_GET(Vars_C4, recorder_start));
    GAME_VAR_SET(Vars_C4, playback_words, GAME_VAR_GET(Vars_C4, recorder_words));
    GAME_VAR_SET(Vars_C4, playback_words, GAME_VAR_GET(Vars_C4, playback_words) + 4);
    GAME_VAR_SET(Vars_C4, recorder_count, 0);
    GAME_VAR_SET(Vars_C4, playback_count, 0);
    place_scene_root();
}

void reset_scene_context(void) {
    GAME_VAR_SET(Vars_C4, context_select, 0);
    GAME_VAR_SET(Vars_C4, track_started, 0);
    GAME_VAR_SET(Vars_C4, context_smooth, 1);
    GAME_VAR_SET(Vars_C4, context_started, 1);
    reset_scene_recorder();
}
