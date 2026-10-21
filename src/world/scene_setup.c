/* Setting the scene up around the player's record (see scene_setup.h). */
#include "world/scene_setup.h"

#include "flight/control_records.h"
#include "game/fault.h"
#include "game/globals.h"
#include "math/matrix.h"
#include "game/records.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include "game/game_image.h"
#include "game/stream.h"

#define ROOT CONTROL_RECORDS

/* MOVEM.W sign-extends into the long, and SWAP then leaves that sign in
 * the low word. */
static int32_t swapped_word(int16_t v) {
    return (int32_t)(((uint32_t)(uint16_t)v << 16) | (uint16_t)(v < 0 ? 0xFFFF : 0));
}

/* One of the two bytes GRID_ADJUST_BYTES holds for a grid square. */
static int16_t grid_adjust(int16_t square, int second) {
    return (int16_t)(int8_t)(*(uint8_t *)((uint8_t *)&native_game_image.page.c1.vars.grid_adjust_bytes + (int32_t)(int32_t)(int16_t)(2 * square) + (int32_t)second));
}

/* The scene pointers for the chosen input: the first is always the same
 * routine, the rest come from the table. */
static void take_scene_pointers(uint8_t input) {
    gaddr from = SCENE_POINTER_TABLE + (gaddr)(input == 0x10 ? 0x3C : 0x50);
    int k;

    native_game_image.page.c2.vars.scene_pointers[0] = 0x00C1ED4Cu;
    for (k = 1; k < 5; k++) native_game_image.page.c2.vars.scene_pointers[k] = GAME_PTR(LongTable, from)->l[k];
}

/* The root's kind byte, from the scene's second pointer: its first word,
 * or one of the two after it, indexes a byte list. */
static void take_root_kind(void) {
    uint8_t *scene = GAME_PTR(uint8_t, native_game_image.page.c2.vars.scene_pointers[1]);
    Shape_w0_w2_w4_b6 *scene_ref = ((Shape_w0_w2_w4_b6 *)scene);
    int16_t word = scene_ref->w0, at;

    if (word >= 0) word = (word & 0x4000) ? scene_ref->w2 : scene_ref->w4;
    at = (int16_t)(word & 0xFFF);
    CONTROL_RECORD(ROOT)->detail_shift = (uint8_t)((*(uint8_t *)((uint8_t *)&GAME_PTR(Shape_w0_w2_w4_b6, GAME_ADDR_OF(scene))->b6 + ((int32_t)(int32_t)at))) & 0x0F);
}

/* The flags the root starts a scene with. */
static void clear_root_flags(void) {
    CONTROL_RECORD(ROOT)->u00.s00.u00.head = (uint16_t)(CONTROL_RECORD(ROOT)->u00.s00.u00.head & 0xF9FF);
    CONTROL_RECORD(ROOT)->u00.s00.u02.f02w = (uint16_t)(CONTROL_RECORD(ROOT)->u00.s00.u02.f02w & 0xDEFF);
    CONTROL_RECORD(ROOT)->u00.s00.u02.f02w = (uint16_t)(CONTROL_RECORD(ROOT)->u00.s00.u02.f02w & 0x7FF7);
    CONTROL_RECORD(ROOT)->u00.s00.u02.s02.f02b = (uint8_t)(CONTROL_RECORD(ROOT)->u00.s00.u02.s02.f02b & (uint8_t)~0x10u);
    CONTROL_RECORD(ROOT)->u00.s00.u02.f02w = (uint16_t)(CONTROL_RECORD(ROOT)->u00.s00.u02.f02w | 0x80);
    CONTROL_RECORD(ROOT)->u04.s04.u04.s04.state = (uint8_t)(CONTROL_RECORD(ROOT)->u04.s04.u04.s04.state & 0x3F);
    CONTROL_RECORD(ROOT)->u04.s04.u04.s04.state = (uint8_t)(CONTROL_RECORD(ROOT)->u04.s04.u04.s04.state & (uint8_t)~0x02u);
    CONTROL_RECORD(ROOT)->u04.s04.u04.s04.state = (uint8_t)(CONTROL_RECORD(ROOT)->u04.s04.u04.s04.state & 0xF7);
    CONTROL_RECORD(ROOT)->status = (uint8_t)(CONTROL_RECORD(ROOT)->status & (uint8_t)~0x01u);
    CONTROL_RECORD(ROOT)->status = (uint8_t)(CONTROL_RECORD(ROOT)->status & (uint8_t)~0x04u);
    CONTROL_RECORD(ROOT)->status = (uint8_t)(CONTROL_RECORD(ROOT)->status & (uint8_t)~0x02u);
    CONTROL_RECORD(ROOT)->f7C = 0;
}

/* The pose an entry whose first word is not negative gives: the first two
 * words are the grid square, the rest and the entry's three-word tail the
 * position within it. The orientation comes from the tail's last word.
 * `record` is the root, except after a rejected negative entry: the
 * original does not put the record pointer back, so a retry writes
 * through the record that entry had named. */
static void place_root_from_entry(ControlRecord *record, gaddr entry, const int16_t v[5]) {
    int16_t tail[3], square = v[2], k;
    uint8_t *pair = (GAME_IMAGE_AT(GRID_ADJUST_WORDS) + (int32_t)(int16_t)(square * 4));
    int32_t x, z, dx, dz;

    native_game_image.page.c4.vars.condition_key_a = v[0];
    native_game_image.page.c4.vars.condition_key_b = v[1];
    record->u0A.s0A.f0B = (uint8_t)square;
    for (k = 0; k < 3; k++) tail[k] = (*(GameWord *)((uint8_t *)&GAME_PTR(Shape_wA, entry)->wA + ((int32_t)(2 * k))));

    record->u04.s04.u06.s06.u06.cell_x = (int16_t)((int16_t)(v[0] << 2) + grid_adjust(square, 0));
    native_game_image.page.c4.vars.grid_origin_x = ((int16_t)record->u04.s04.u06.s06.u06.cell_x);
    native_game_image.page.c4.vars.grid_origin_z = (int16_t)((int16_t)(v[1] << 2) + grid_adjust(square, 1));
    record->u04.s04.u06.s06.u08.cell_z = ((int16_t)native_game_image.page.c4.vars.grid_origin_z);

    x = (int32_t)((uint32_t)swapped_word(v[0]) << 8);
    z = (int32_t)((uint32_t)swapped_word(v[1]) << 8);
    x += (int32_t)((uint32_t)(int32_t)((Shape_w0_w2 *)pair)->w0 << 10);
    z += (int32_t)((uint32_t)(int32_t)((Shape_w0_w2 *)pair)->w2 << 10);
    dx = (int32_t)((uint32_t)(int32_t)v[3] << 10) + (int32_t)((uint32_t)(int32_t)tail[0] << 4);
    dz = (int32_t)((uint32_t)(int32_t)v[4] << 10) + (int32_t)((uint32_t)(int32_t)tail[1] << 4);
    record->position_y = 0x708;
    x += dx;
    z += dz;
    record->u14.position_x = (uint32_t)x;
    record->position_z = (uint32_t)z;
    native_game_image.target_point.value.x = (uint32_t)-dx;
    native_game_image.target_point.value.z = (uint32_t)-dz;
    native_game_image.page.c4.vars.u5A66.position_bias = 0xFFFFF8F8u;
    record->u0A.s0A.x_fraction = (int16_t)(dx >> 8);
    record->z_fraction = (int16_t)(dz >> 8);
    record->height = 0xFFFFFFF9u;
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
static void place_root_from_record(ControlRecord *selected, int16_t index) {
    int32_t height = ((int32_t)stream_long(((*(GameLong *)((uint8_t *)&GAME_PTR(Vars_C2, Vars_C2_base)->scene_pointers[4] + ((int32_t)(int32_t)(int16_t)(index * 20))))) + 2u)), out[3], x, z;
    int16_t across, along;

    if (height >= 0) {
        fatal_error(0x28);
        height = 0;
    }
    height &= 0x7FFFFFFF;
    CONTROL_RECORD(ROOT)->height = (uint32_t)(height + 7);
    CONTROL_RECORD(ROOT)->position_y = (uint32_t)((int32_t)((uint32_t)height << 8) + 0x708);
    CONTROL_RECORD(ROOT)->u04.s04.u04.s04.state = (uint8_t)(CONTROL_RECORD(ROOT)->u04.s04.u04.s04.state | 0xC0);
    CONTROL_RECORD(ROOT)->u04.s04.u04.s04.state = (uint8_t)(CONTROL_RECORD(ROOT)->u04.s04.u04.s04.state | 0x08);
    CONTROL_RECORD(ROOT)->fB8 = 0;
    CONTROL_RECORD(ROOT)->u66.f66l = selected->u66.f66l;
    CONTROL_RECORD(ROOT)->f6A = selected->f6A;

    local_to_world(CONTROL_ADDR(selected), CONTROL_ADDR(selected) + RECORD_INVERSE, 0x0B, 0, 0x68, out);
    CONTROL_RECORD(ROOT)->u14.position_x = (uint32_t)out[0];
    CONTROL_RECORD(ROOT)->position_z = (uint32_t)out[2];
    CONTROL_RECORD(ROOT)->u0A.s0A.x_fraction = (int16_t)((out[0] & 0x3FFFFF) >> 8);
    CONTROL_RECORD(ROOT)->z_fraction = (int16_t)((out[2] & 0x3FFFFF) >> 8);

    x = out[0] & 0x1FFFFFFF;
    z = out[2] & 0x1FFFFFFF;
    across = (int16_t)((int16_t)(x >> 16) >> 4);
    along = (int16_t)((int16_t)(z >> 16) >> 4);
    CONTROL_RECORD(ROOT)->u0A.s0A.f0Ab = quadrant(across, along);
    across = (int16_t)(across >> 2);
    along = (int16_t)(along >> 2);
    CONTROL_RECORD(ROOT)->u04.s04.u06.s06.u06.cell_x = across;
    CONTROL_RECORD(ROOT)->u04.s04.u06.s06.u08.cell_z = along;
    CONTROL_RECORD(ROOT)->u0A.s0A.f0B = quadrant(across, along);

    set_record_orientation(CONTROL_RECORD(ROOT), CONTROL_RECORD(ROOT)->u66.s66.f66w, CONTROL_RECORD(ROOT)->u66.s66.f68, CONTROL_RECORD(ROOT)->f6A);
}

void place_scene_root(void) {
    gaddr record;
    uint8_t input;

    native_game_image.page.c4.vars.update_mask = 0xFF;
    prepare_player_record();
    reset_player_record();
    native_game_image.page.c4.vars.context_record = 0;
    CONTROL_RECORD(ROOT)->f2B = 9;
    native_game_image.page.c4.vars.input_ticks[2] = 9 << 3;
    native_game_image.page.c4.vars.control_accumulator_companion = 9 << 3;
    native_game_image.page.c4.vars.fire_state = 0xFE;
    input = native_game_image.page.c4.vars.postflight_failure_input;
    CONTROL_RECORD(ROOT)->f62 = input;
    take_scene_pointers(input);
    take_root_kind();
    native_game_image.page.c4.vars.scene_root_ready = 0;
    clear_root_flags();
    native_game_image.page.c4.vars.script_count = 0;
    native_game_image.page.c4.vars.function_key_level = 0;
    native_game_image.page.c4.vars.bar_e_flag = 0;
    native_game_image.page.c4.vars.bar_redraws_e = 0;

    record = ROOT;
    for (;;) {
        gaddr entry = SCENE_POSE_TABLE
                    + (gaddr)(int32_t)(int16_t)((int16_t)(int8_t)native_game_image.page.c4.vars.scene_pose_entry << 4);
        int16_t v[5], index;
        int k;

        for (k = 0; k < 5; k++) v[k] = GAME_PTR(WordTable, entry)->w[k];
        if (v[0] >= 0) {
            place_root_from_entry(CONTROL_RECORD(record), entry, v);
            return;
        }
        index = (int16_t)(v[0] & 0x7FFF);
        record += (gaddr)(int32_t)(int16_t)((int16_t)(index << 8) * 2);
        if (!(CONTROL_RECORD(record)->u00.s00.u00.s00.flags & 0x40)) {
            native_game_image.page.c4.vars.scene_pose_entry = 0;
            continue;
        }
        place_root_from_record(CONTROL_RECORD(record), index);
        return;
    }
}

void reset_scene_recorder(void) {
    native_game_image.page.c4.vars.recorder_cursor = native_game_image.page.c4.vars.recorder_start;
    native_game_image.page.c4.vars.recorder_word_cursor = native_game_image.page.c4.vars.recorder_words;
    native_game_image.page.c4.vars.playback_bytes = native_game_image.page.c4.vars.recorder_start;
    native_game_image.page.c4.vars.playback_words = native_game_image.page.c4.vars.recorder_words;
    native_game_image.page.c4.vars.playback_words = native_game_image.page.c4.vars.playback_words + 4;
    native_game_image.page.c4.vars.recorder_count = 0;
    native_game_image.page.c4.vars.playback_count = 0;
    place_scene_root();
}

void reset_scene_context(void) {
    native_game_image.page.c4.vars.context_select = 0;
    native_game_image.page.c4.vars.track_started = 0;
    native_game_image.page.c4.vars.context_smooth = 1;
    native_game_image.page.c4.vars.context_started = 1;
    reset_scene_recorder();
}
