/* Source stage tables, counters and display-list ordering. */
#include "game/stages.h"
#include "game/globals.h"
#include "math/fixed_math.h"
#include "game/fault.h"
#include "game/records.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include "game/game_image.h"

void tick_timer(gaddr timer) {
    if (((int8_t)GAME_REF(Shape_b0, timer)->b0) >= 0) GAME_REF(Shape_b0, timer)->b0 = (uint8_t)(GAME_REF(Shape_b0, timer)->b0 - 1);
}

int zero_result(void) { return 0; }

void clear_long_table(void) {
    gaddr p = native_game_image.page.c4.vars.long_table;
    int i;
    native_game_image.page.c4.vars.table_clear_mode = 2;
    for (i = 0; i < 16; i++, p += 4) GAME_REF(Shape_l0, p)->l0 = 0;
}

void sort_by_depth(int16_t count) {
    gaddr out = DEPTH_ORDER;
    int i;

    for (i = 0; i < 0x2C; i += 4) wr_u32(GAME_ADDR(Vars_C4, Vars_C4_base, depth_keys) + (gaddr)i, rd_u32(GAME_ADDR(Vars_C4, Vars_C4_base, uE778.depth_keys_source) + (gaddr)i));
    for (;;) {
        int16_t left = (int16_t)(count - 1), best;
        gaddr key = DEPTH_KEYS, best_key;
        /* First unused key. */
        while ((best = ((int16_t)GAME_REF(Shape_w0, key)->w0)) < 0) {
            key += 2;
            if (--left < 0) return;
        }
        best_key = key;
        key += 2;
        if (--left < 0) {
            /* It was the last key: output it, without advancing the list. */
            GAME_REF(Shape_w0, out)->w0 = GAME_REF(Shape_w0_w2C, best_key)->w2C;
            return;
        }
        for (; left >= 0; left--, key += 2) {
            if (best < ((int16_t)GAME_REF(Shape_w0, key)->w0)) {
                best_key = key;
                best = ((int16_t)GAME_REF(Shape_w0, key)->w0);
            }
        }
        GAME_REF(Shape_w0_w2C, best_key)->w0 = 0xFFFF;
        GAME_REF(Shape_w0, out)->w0 = GAME_REF(Shape_w0_w2C, best_key)->w2C;
        out += 2;
    }
}

int16_t mode_offset(void) {
    int8_t mode = (int8_t)native_game_image.page.c4.vars.mode_select;
    if (mode == 0x7E || mode == 0x7F) return 0;
    return (int16_t)(rd_s8(GAME_ADDR(Shape_b12, native_game_image.page.c1.vars.mode_table, b12) + (gaddr)(int32_t)mode) * 2);
}

gaddr skip_stream_records(gaddr stream) {
    int n = native_game_image.page.c4.vars.u58DA.stream_skip & 15;
    return stream + (gaddr)(n * 0x34);
}

int16_t display_value_to_draw(gaddr cache, int16_t value) {
    int16_t cached;
    if ((int8_t)((uint8_t)native_game_image.page.c4.vars.gauge_refresh) > 0) {
        GAME_REF(Shape_w0, cache)->w0 = (uint16_t)(value | 0x8000);
        return value;
    }
    cached = ((int16_t)GAME_REF(Shape_w0, cache)->w0);
    if (cached >= 0) {
        if (cached == value || (native_game_image.page.c4.vars.u58DA.s58DA.display_force & 1)) return -1;
        if (!native_game_image.page.c4.vars.post_input_event) {
            GAME_REF(Shape_w0, cache)->w0 = (uint16_t)(value | 0x8000);
            return value;
        }
    }
    GAME_REF(Shape_w0, cache)->w0 = (uint16_t)(GAME_REF(Shape_w0, cache)->w0 & 0x7FFF);
    return (int16_t)(cached & 0x7FFF);
}

int16_t find_sorted_word(gaddr table, int16_t key) {
    gaddr entries = table + 2;
    int16_t low = 0, high = (int16_t)(((int16_t)GAME_REF(Shape_w0, table)->w0) >> 1);
    for (;;) {
        int16_t mid, entry;
        if ((int32_t)high - low < 0) {
            native_game_image.page.c4.vars.error_code = 0x1C;
            return -1;
        }
        mid = (int16_t)((int16_t)((int16_t)(high - low) >> 1) + low);
        entry = rd_s16(GAME_ADDR(Shape_w0, entries, w0) + (gaddr)(int32_t)(int16_t)(mid * 2));
        if (key == entry) return mid;
        if (key < entry) high = (int16_t)(mid - 1);
        else low = (int16_t)(mid + 1);
    }
}

gaddr skip_if_shown_record_flag(gaddr stream) {
    int16_t skip = ((int16_t)GAME_REF(Shape_w0, stream)->w0);
    ControlRecord *record = CONTROL_RECORD(CONTROL_RECORDS + (gaddr)(int32_t)((int16_t)native_game_image.page.c4.vars.script_record));
    stream += 2;
    if (record->u00.s00.u02.f02w & 0x08) stream += (gaddr)(int32_t)skip;
    return stream;
}

gaddr skip_word_for_mode_57(gaddr stream) {
    return native_game_image.page.c4.vars.u59B4.stream_mode == 0x57 ? stream + 2 : stream;
}

void load_long_table(gaddr src) {
    gaddr p = native_game_image.page.c4.vars.long_table;
    int i;
    for (i = 0; i < 16; i++, src += 4, p += 4) GAME_REF(Shape_l0, p)->l0 = GAME_REF(Shape_l0, src)->l0;
    native_game_image.page.c4.vars.table_clear_mode = 2;
}

#define ENTRY_BYTES 24
#define MOST_SORTED 22

/* One entry's key. */
static int16_t entry_key(gaddr entry, DisplaySortResult *result) {
    uint16_t flags = GAME_REF(Shape_w0_w6_w8_wA_w10, entry)->w0;
    int16_t shift = (int16_t)(flags & 15), x, y, z, depth;

    native_game_image.page.c4.vars.bound_shift = (uint16_t)shift;
    if (flags & 0x40) return 0x7FFF;
    depth = GAME_REF(Shape_w0_w6_w8_wA_w10, entry)->w10;
    if (depth) return (int16_t)((uint16_t)depth << shift);
    x = GAME_REF(Shape_w0_w6_w8_wA_w10, entry)->w6;
    y = GAME_REF(Shape_w0_w6_w8_wA_w10, entry)->w8;
    z = GAME_REF(Shape_w0_w6_w8_wA_w10, entry)->wA;
    native_game_image.page.c4.vars.position_valid = 0;
    if (flags & 0x10) {
        ControlRecord *record = CONTROL_RECORD(CONTROL_RECORDS + (gaddr)(int32_t)(int16_t)((flags & 0xFF00) * 2));
        int s = flags & 15;
        x = (int16_t)(x + ((record->u0A.s0A.x_fraction & 0xFFF) >> s));
        z = (int16_t)(z + ((record->z_fraction & 0xFFF) >> s));
        y = (int16_t)(record->height >> s);
        native_game_image.page.c4.vars.position_level = (uint32_t)((int32_t)(((uint32_t)record->height) + ((uint32_t)native_game_image.page.c4.vars.projection_y)) >> s);
        native_game_image.page.c4.vars.position_valid = 1;
    }
    {
        DistanceResult distance = target_distance_result(x, y, z);
        result->planar_factor = distance.planar_factor;
        result->has_factor = 1;
        return (int16_t)((uint16_t)distance.length << (native_game_image.page.c4.vars.bound_shift & 63));
    }
}

static void sort_list(gaddr list, int16_t count, DisplaySortResult *result) {
    gaddr copy = WORKSPACES;
    int16_t n = count > MOST_SORTED ? MOST_SORTED : count, i;

    for (i = 0; i < n; i++) wr_u16(GAME_ADDR(Vars_C4, Vars_C4_base, uE778.depth_keys_source_word) + (gaddr)(2 * i), (uint16_t)entry_key(list + (gaddr)(ENTRY_BYTES * i), result));
    /* C1E4A6 saves the current planar value before sorting the keys. */
    result->retained_word = (uint16_t)(result->planar_factor >> 16);
    result->has_output = result->has_factor;
    sort_by_depth(n);
    for (i = 0; i < n * ENTRY_BYTES; i++) wr_u8(GAME_ADDR(Shape_b0, copy, b0) + (gaddr)i, rd_u8(GAME_ADDR(Shape_b0, list, b0) + (gaddr)i));
    for (i = 0; i < n; i++) {
        gaddr from = copy + (gaddr)(int32_t)(int16_t)(rd_s16(GAME_ADDR(Vars_C4, Vars_C4_base, depth_order) + (gaddr)(2 * i)) * ENTRY_BYTES);
        int k;
        for (k = 0; k < ENTRY_BYTES; k++) wr_u8(GAME_ADDR(Shape_b0, list, b0) + (gaddr)(ENTRY_BYTES * i + k), rd_u8(GAME_ADDR(Shape_b0_lC, from, b0) + (gaddr)k));
        /* C1E472's six-long copy leaves the entry's fourth long for the
         * following list's cached-depth paths. */
        result->planar_factor = GAME_REF(Shape_b0_lC, from)->lC;
        result->has_factor = 1;
    }
}

void sort_display_list_retained(int all, DisplaySortResult *result) {
    if (!native_game_image.page.c4.vars.sort_lists_on) return;
    for (;;) {
        int8_t index = (int8_t)(native_game_image.page.c4.vars.sort_list_next - 1);
        if (index >= 0) {
            gaddr slot = SORT_LISTS + (gaddr)(6 * index);
            int16_t count;
            if (((int16_t)GAME_REF(Shape_w0_l0_w4, slot)->u00.w0) < 0) return;
            count = ((int16_t)GAME_REF(Shape_w0_l0_w4, slot)->w4);
            if (count <= 0) fatal_error(0x37);
            sort_list(GAME_REF(Shape_w0_l0_w4, slot)->u00.l0, count, result);
        }
        native_game_image.page.c4.vars.sort_list_next = (uint8_t)(native_game_image.page.c4.vars.sort_list_next - 1);
        if ((int8_t)native_game_image.page.c4.vars.sort_list_next < 0) {
            native_game_image.page.c4.vars.sort_list_next = native_game_image.page.c4.vars.sort_list_count;
            return;
        }
        if (!all) return;
    }
}

void sort_display_list(int all) {
    DisplaySortResult result = {0};
    sort_display_list_retained(all, &result);
}


void clear_scene_startup_state(void) {
    gaddr p;
    /* $C090C2: CLR.B across 53 bytes, then CLR.W across 52 words. */
    for (p = 0xC45790u; p < 0xC457C5u; ++p) GAME_REF(Shape_b0_w0, p)->u00.b0 = 0;
    for (p = 0xC458C0u; p < 0xC45928u; p += 2) GAME_REF(Shape_b0_w0, p)->u00.w0 = 0;
}

void enable_scene_record_updates(void) {
    gaddr p;
    /* $C090F2: twelve consecutive byte stores. */
    for (p = RECORD_UPDATES_ON; p < 0xC45790u; ++p) GAME_REF(Shape_b0, p)->b0 = 1;
}
