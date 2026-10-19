#include "math/integer.h"
/* Static template selection and placement refresh, complete $C1D10C.
 * Addresses cite source-owned tables/state, not a physical-world or LOD
 * interpretation. CPU registers and instruction/event timing belong in glue. */
#include "world/template_placements.h"
#include "flight/control_records.h"
#include "game/fault.h"
#include "game/globals.h"
#include "game/memory.h"
#include "render/render_state.h"
#include "game/records.h"
#include "game/shapes.h"
#include "world/placement_records.h"
#include "game/game_vars.h"

enum {
    SELECTOR_MAP = 0xC41170, ROW_HELPERS = 0xC41180,
    CURSOR_MAP = 0xC411A0, GROUP_HELPERS = 0xC411B0,
    CONTROL_TRANSLATE = 0xC411F0, CONTROL_DELTAS = 0xC1D764,
    ROOT_ROUTE = 0xC4124E, ROOT_NORMAL = 0xC414B0, ROOT_DERIVED = 0xC42092,
    SELECTOR_A = 0xC45850, SELECTOR_B = 0xC45851, MAP_SELECTOR = 0xC45854,
    DERIVED_ROOT = 0xC45856, ROUTE_FLAG = 0xC45786, ALTERNATE_PACK = 0xC45865,
    RETAIN_CONTEXT = 0xC45866, SELECTOR_GUARD = 0xC45A66,
    TERMS_A = 0xC45948, TERMS_B = 0xC4594C,
    CACHE_A = 0xC4E9AA, CACHE_B = 0xC4F03A, CACHE_APPEND = 0xC4F6CA,
    CONTEXT_A = 0xC459AC, CONTEXT_B = 0xC459AE, CONTEXT_APPEND = 0xC459B0,
    WORKSPACE = 0xC48390, CACHE_COUNT = 0xC4E988, CONTROL_LIST = 0xC4E98A,
    GROUP_LIST = 0xC459CE, GROUP_COUNT = 0xC4585C, GROUP_COUNT_COPY = 0xC4585D,
    EMITTED_COUNT = 0xC4585E, REVERSE_COUNT = 0xC4585F,
    ITEM_INDEX = 0xC459B4, ITEM_FLAGS = 0xC4585A, CELL_PACKET = 0xC459BC,
    WORK_X = 0xC456EE, WORK_Y = 0xC456F2, WORK_Z = 0xC456F6,
    SHIFT_TABLE = 0xC1DF46, CACHE_THRESHOLDS = 0xC1E11E,
    LAST_PLACEMENT = 0xC459C6, DESCRIPTOR_POINTERS = 0xC4D790,
    DESCRIPTOR_PACKETS = 0xC4D7BC, PLACEMENTS_READY = 0xC457A5,
    CELL_BYTES = 0x60, BAND_BYTES = 0x600, PLACEMENT_BYTES = 24
};

typedef struct {
    gaddr root, templates, gates, cache, context;
    gaddr origin_pairs, translation_pairs, row_helpers, group_helpers, translate;
    int16_t column_term, row_term;
    int8_t selector;
    const TemplatePlacementObserver *observer;
} TemplateContext;

static void publish(const TemplateContext *c, TemplatePlacementEvent event) {
    if (c->observer && c->observer->observe)
        c->observer->observe(c->observer->context, &event);
}

static int16_t word_add(int32_t a, int32_t b) { return (int16_t)((uint32_t)a + (uint32_t)b); }
static int32_t long_add(int32_t a, int32_t b) { return (int32_t)((uint32_t)a + (uint32_t)b); }
static int32_t long_sub(int32_t a, int32_t b) { return (int32_t)((uint32_t)a - (uint32_t)b); }
static int32_t long_negate(int32_t a) { return (int32_t)(0u - (uint32_t)a); }
static int32_t long_asr(int32_t a, unsigned count) {
    count &= 63u;
    return count >= 32 ? (a < 0 ? -1 : 0) : a >> count;
}
static int16_t word_asr(int16_t a, unsigned count) {
    count &= 63u;
    return count >= 16 ? (a < 0 ? -1 : 0) : (int16_t)(a >> count);
}
static int16_t word_lsl(uint16_t a, unsigned count) {
    count &= 63u;
    return count >= 16 ? 0 : (int16_t)(a << count);
}
static gaddr at_word(gaddr base, int32_t offset) { return base + (gaddr)(int32_t)(int16_t)offset; }

/* $C1D10C-$C1D272: three source-owned packs share the helper maps. */
static TemplateContext select_context(const TemplatePlacementObserver *observer) {
    TemplateContext c;
    gaddr terms;
    int16_t mapped;
    c.observer = observer;
    GAME_VAR_SET(Vars_C4, derived_root, 0);
    if (GAME_VAR_GET(Vars_C4, cell_checks)) {
        c.root = GAME_VAR_GET(Vars_C4, attitude_latch) ? ROOT_ROUTE : ROOT_NORMAL;
        c.cache = CACHE_APPEND; c.context = CONTEXT_APPEND;
        c.templates = TEMPLATE_SELECTOR_Z; c.gates = TEMPLATE_GATES_Z;
        c.origin_pairs = 0xC1D822; c.translation_pairs = 0xC1D876;
        terms = TERMS_B; c.selector = GAME_VAR_GET_AS(s8, Vars_C4, selector_b);
    } else {
        c.root = ROOT_NORMAL;
        if (!GAME_VAR_GET(Vars_C4, refresh_alternate) && GAME_VAR_GET_AS(s32, Vars_C4, position_bias) > -0xA000) {
            c.root = ROOT_DERIVED; GAME_VAR_SET(Vars_C4, derived_root, 1);
        } else if (GAME_VAR_GET(Vars_C4, attitude_latch)) c.root = ROOT_ROUTE;
        if (GAME_VAR_GET(Vars_C4, refresh_alternate)) {
            c.templates = TEMPLATE_SELECTOR_Y; c.gates = TEMPLATE_GATES_Y;
            c.cache = CACHE_B; c.context = CONTEXT_B;
        } else {
            c.templates = TEMPLATE_SELECTOR_X; c.gates = TEMPLATE_GATES_X;
            c.cache = CACHE_A; c.context = CONTEXT_A;
        }
        c.origin_pairs = 0xC1D78E; c.translation_pairs = GRID_ADJUST_WORDS;
        terms = TERMS_A; c.selector = GAME_VAR_GET(Vars_C4, condition_byte_a);
    }
    c.column_term = GAME_GET(Shape_w0_w2, terms, w0); c.row_term = GAME_GET(Shape_w0_w2, terms, w2);
    mapped = GAME_GET(Shape_b0_w0_l0_w2, at_word(SELECTOR_MAP, c.selector), b0);
    c.row_helpers = at_word(ROW_HELPERS, mapped * 8);
    c.group_helpers = at_word(GROUP_HELPERS, mapped * 16);
    c.translate = at_word(CONTROL_TRANSLATE, mapped * 24);
    publish(&c, (TemplatePlacementEvent){.phase=TEMPLATE_HELPERS,
        .word=mapped, .table=c.translate});
    return c;
}

static gaddr control_cursor(const TemplateContext *c) {
    int16_t offset, extra = 0;
    gaddr helper = 0;
    if (GAME_VAR_GET(Vars_C4, derived_root)) {
        int8_t selector = GAME_VAR_GET(Vars_C4, condition_byte_a);
        int16_t mapped = GAME_GET(Shape_b0_w0_l0_w2, at_word(SELECTOR_MAP, selector), b0);
        offset = word_lsl(GAME_GET(Shape_b0_w0_l0_w2, at_word(CURSOR_MAP, selector), b0), 5);
        extra = GAME_GET(Shape_b0_w0_l0_w2, at_word(at_word(GROUP_HELPERS, mapped * 16), GAME_VAR_GET_AS(s8, Vars_C4, selector_b)), b0);
        helper = at_word(GROUP_HELPERS, mapped * 16);
        offset = word_add(offset, word_add(extra, extra));
    } else {
        offset = GAME_GET(Shape_b0_w0_l0_w2, at_word(CURSOR_MAP, c->selector), b0);
        if (GAME_VAR_GET(Vars_C4, attitude_latch)) {
            /* $C1D302 maps the first result through C411A0 a second time. */
            offset = GAME_GET(Shape_b0_w0_l0_w2, at_word(CURSOR_MAP, offset), b0);
            offset = word_add(offset, offset);
        } else {
            offset = word_lsl(offset, 4);
            extra = GAME_GET(Shape_b0_w0_l0_w2, at_word(c->row_helpers, GAME_VAR_GET_AS(s8, Vars_C4, view_octant)), b0);
            offset = word_add(offset, word_add(extra, extra));
        }
    }
    offset = GAME_GET(Shape_b0_w0_l0_w2, at_word(c->root, offset), w0);
    if (offset <= 0) fatal_error(0x42);
    publish(c, (TemplatePlacementEvent){.phase=TEMPLATE_CURSOR,
        .cursor=at_word(c->root, offset), .word=offset, .extra=extra,
        .table=helper, .flags=GAME_VAR_GET(Vars_C4, derived_root) || !GAME_VAR_GET(Vars_C4, attitude_latch)});
    return at_word(c->root, offset);
}

/* ADD.W's signed branch sees the unwrapped sum; CMP sees the saved word. */
static int16_t band_term(int16_t term, int8_t delta, int16_t maximum) {
    int32_t sum = (int32_t)term + delta;
    int16_t value = (int16_t)sum;
    return sum < 0 ? maximum : value > maximum ? 0 : value;
}

static void expand_bands(const TemplateContext *c, gaddr cursor) {
    gaddr band = WORKSPACE;
    int remaining = 14;
    for (;;) {
        int8_t type = GAME_GET_AS(s8, Shape_b0, cursor++, b0), skip;
        int16_t mapped, maximum, column, row;
        FilingState filing = {0};
        publish(c, (TemplatePlacementEvent){.phase=TEMPLATE_BAND_TYPE,
            .type=(uint8_t)type, .cursor=cursor});
        if (type < 0) break;
        if (--remaining < 0) fatal_error(0x0D);
        if (type > 20) fatal_error(0x0C);
        mapped = word_add(GAME_GET(Shape_b0_w0_l0_w2, at_word(c->translate, type), b0), GAME_GET(Shape_b0_w0_l0_w2, at_word(c->translate, type), b0));
        maximum = GAME_VAR_GET(Vars_C4, cell_checks) ? 127 : 30;
        column = band_term(c->column_term, GAME_GET(Shape_b0_w0_l0_w2, at_word(CONTROL_DELTAS, mapped), b0), maximum);
        row = band_term(c->row_term, GAME_GET(Shape_b0_w0_l0_w2, at_word(CONTROL_DELTAS, word_add(mapped, 1)), b0), maximum);
        publish(c, (TemplatePlacementEvent){.phase=TEMPLATE_EXPAND_BEGIN,
            .x=row, .y=column, .word=maximum, .extra=GAME_GET(Shape_b0_w0_l0_w2, at_word(CONTROL_DELTAS, word_add(mapped, 1)), b0),
            .cursor=CONTROL_DELTAS, .cell=band, .table=c->templates, .other=c->gates});
        expand_cell_templates(row, column, c->templates, c->gates, band, CONTROL_DELTAS, &filing);
        publish(c, (TemplatePlacementEvent){.phase=TEMPLATE_EXPAND_END, .filing=&filing});
        skip = GAME_GET_AS(s8, Shape_b0, cursor++, b0); cursor = at_word(cursor, skip);
        band += BAND_BYTES;
        publish(c, (TemplatePlacementEvent){.phase=TEMPLATE_BAND_NEXT,
            .cursor=cursor, .cell=band, .word=skip});
    }
    GAME_VAR_SET(Vars_C4, cell_timer, 0x52);
}

/* $C1DE9C/$C1DECE/$C1DEF6: BGE tests the mathematical signed ADD,
 * while the stored/shifted result still wraps to 32 bits. */
static int32_t magnitude_add(int32_t value, int32_t adjustment, unsigned shift) {
    int32_t sum = long_add(value, adjustment);
    if (native_add_sign32(value,adjustment) < 0) sum = long_negate(sum);
    return long_asr(sum, shift);
}

static unsigned placement_shift(const TemplateContext *c, uint8_t flags, uint16_t index, int32_t x, int32_t z) {
    gaddr components = GRID_ADJUST_WORDS;
    int32_t y, x_magnitude, z_magnitude;
    int16_t maximum, other;
    uint16_t shift_index;
    if (flags & 0x10u) {
        components = (flags & 0x40u) ? at_word(WORKSPACE_RECORDS, index * 32)
                                           : at_word(CONTROL_RECORDS, index * 512);
        if (!(flags & 0x40u) && !GAME_VAR_GET(Vars_C4, retain_context))
            GAME_SET(Shape_b1_wC_wE_l10, components, b1, GAME_GET(Shape_b1_wC_wE_l10, components, b1) & ~4u);
        x = long_add(x, GAME_GET(Shape_b1_wC_wE_l10, components, wC) & 0x0FFFu);
    }
    x_magnitude = magnitude_add(x, GAME_GET(Point3, PROJECTION_WORDS, x), 12);
    maximum = (int16_t)x_magnitude;
    if (flags & 0x50u) z = long_add(z, GAME_GET(Shape_b1_wC_wE_l10, components, wE) & 0x0FFFu);
    z_magnitude = magnitude_add(z, GAME_GET(Point3, PROJECTION_WORDS, z), 12);
    other = (int16_t)z_magnitude;
    if (other > maximum) maximum = other;
    if (flags & 0x50u) y = magnitude_add(GAME_GET(Shape_b1_wC_wE_l10, components, l10), GAME_VAR_GET(Vars_C4, projection_y), 11);
    else y = long_asr(long_negate(GAME_VAR_GET(Vars_C4, projection_y)), 11);
    if ((int16_t)y > maximum) maximum = (int16_t)y;
    shift_index = (uint16_t)maximum >> 1;
    if ((int16_t)shift_index > 0xEF) {
        GAME_VAR_SET(Vars_C4, error_code, 0x0F); fault_hook(); shift_index = 0xEF;
    }
    {
        unsigned shift = (uint16_t)(int16_t)GAME_GET(Shape_b0_w0_l0_w2, at_word(SHIFT_TABLE, shift_index), b0);
        publish(c, (TemplatePlacementEvent){.phase=TEMPLATE_SHIFT,
            .x=x_magnitude, .y=z_magnitude, .z=y, .word=(int16_t)shift_index, .value=shift});
        return shift;
    }
}

static void advance_context(const TemplateContext *c) {
    int32_t depth;
    int16_t threshold;
    uint32_t before_threshold;
    if (GAME_VAR_GET(Vars_C4, retain_context)) return;
    depth = long_asr(long_negate(GAME_VAR_GET(Vars_C4, projection_y)), 11);
    if (depth > 3) { threshold = 70; before_threshold = (uint32_t)depth; }
    else {
        uint32_t offset = (uint32_t)depth << 2;
        if (GAME_VAR_GET(Vars_C4, attitude_latch)) offset = (offset & 0xFFFF0000u) | (uint16_t)(offset + 2);
        before_threshold = offset;
        threshold = GAME_VAR_GET_OFF(s16, Vars_C1, cache_thresholds, offset);
    }
    if (threshold < GAME_VAR_GET_AS(s16, Vars_C4, cache_count))
        GAME_SET(Shape_w0, c->context, w0, GAME_GET(Shape_w0, c->context, w0) + PLACEMENT_BYTES);
    publish(c, (TemplatePlacementEvent){.phase=TEMPLATE_CONTEXT,
        .value=before_threshold, .word=threshold,
        .table=threshold < GAME_VAR_GET_AS(s16, Vars_C4, cache_count) ? c->context : CACHE_THRESHOLDS});
}

static void emit_cell(const TemplateContext *c, gaddr cell, int32_t origin[2],
                      int32_t translation[2], uint8_t *cycle, gaddr *output,
                      uint8_t *ordinal) {
    gaddr end = cell + CELL_BYTES;
    *ordinal = 0;
    GAME_VAR_SET(Vars_C4, list_end, end);
    while ((int32_t)cell < (int32_t)end && GAME_GET(Shape_b0_w0, cell, b0) != 0xFF) {
        uint16_t header = GAME_GET(Shape_b0_w0, cell, w0), index = header & 255u, descriptor_index = index;
        uint8_t flags = (uint8_t)(header >> 8);
        gaddr descriptor;
        uint16_t payload_x = 0, payload_z = 0;
        int32_t x, z;
        uint32_t tail;
        unsigned shift;
        cell += 2; ++*ordinal;
        GAME_VAR_SET(Vars_C4, stream_mode, index); GAME_VAR_SET(Vars_C4, item_flags, flags);
        if (index & 0x80u) fatal_error(0x26);
        GAME_SET(Shape_w0_b1_l2_and_8_more_770eb5, *output, w0, (uint16_t)((index << 8) | flags));
        if (flags & 0x40u) descriptor_index = GAME_GET(Shape_b0_w0_l0_w2, at_word(WORKSPACE_RECORDS, index * 32), w2);
        descriptor = at_word(SCENE_POINTERS, word_lsl(descriptor_index, 4) + word_lsl(descriptor_index, 2));
        GAME_SET(Shape_w0_b1_l2_and_8_more_770eb5, *output, l2, descriptor);
        if (!(flags & 0x50u)) { payload_x = GAME_GET(Shape_b0_w0, cell, w0); cell += 2; }
        if (!GAME_VAR_GET(Vars_C4, cell_checks)) payload_x = (uint16_t)(payload_x << 2);
        x = long_sub(payload_x, (int32_t)GAME_GET(Shape_b0_w0_l0_w2, at_word(GRID_ADJUST_WORDS, GAME_VAR_GET(Vars_C4, condition_byte_a) * 4), w0) * 4);
        x = long_add(long_add(x, translation[0]), origin[0]);
        GAME_VAR_SET(Vars_C4, work_x, x);
        GAME_VAR_SET(Vars_C4, work_y, 0);
        if (!(flags & 0x50u)) { (void)GAME_GET(ModelDescriptor, descriptor, data); payload_z = GAME_GET(Shape_b0_w0, cell, w0); cell += 2; }
        if (!GAME_VAR_GET(Vars_C4, cell_checks)) payload_z = (uint16_t)(payload_z << 2);
        z = long_sub(payload_z, (int32_t)GAME_GET(Shape_b0_w0_l0_w2, at_word(GRID_ADJUST_WORDS, word_add(GAME_VAR_GET(Vars_C4, condition_byte_a) * 4, 2)), w0) * 4);
        z = long_add(long_add(z, translation[1]), origin[1]);
        GAME_VAR_SET(Vars_C4, work_z, z);
        shift = placement_shift(c, flags, index, x, z);
        GAME_SET(Shape_w0_b1_l2_and_8_more_770eb5, *output, b1, GAME_GET(Shape_w0_b1_l2_and_8_more_770eb5, *output, b1) | (uint8_t)shift);
        GAME_SET(Shape_w0_b1_l2_and_8_more_770eb5, *output, w6, (int16_t)long_asr(x, shift));
        GAME_SET(Shape_w0_b1_l2_and_8_more_770eb5, *output, w8, word_asr(GAME_VAR_GET_AS(s16, Vars_C4, work_y), shift));
        GAME_SET(Shape_w0_b1_l2_and_8_more_770eb5, *output, wA, (int16_t)long_asr(z, shift));
        GAME_VAR_SET(Vars_C4, emitted_count, GAME_VAR_GET(Vars_C4, emitted_count) + 1);
        tail = flags & 0x50u ? 0x80000000u | ((uint32_t)GAME_VAR_GET(Vars_C4, stream_mode_01) << 24)
                            : ((uint32_t)*ordinal << 20) | GAME_VAR_GET(Vars_C4, cell_packet);
        GAME_SET(Shape_w0_b1_l2_and_8_more_770eb5, *output, lC, tail);
        GAME_SET(Shape_w0_b1_l2_and_8_more_770eb5, *output, w10, 0); GAME_SET(Shape_w0_b1_l2_and_8_more_770eb5, *output, b12, *cycle);
        *cycle = (uint8_t)(*cycle - 1);
        if ((int8_t)*cycle < 0) *cycle = 3;
        GAME_SET(Shape_w0_b1_l2_and_8_more_770eb5, *output, b13, 0); GAME_SET(Shape_w0_b1_l2_and_8_more_770eb5, *output, l14, 0);
        GAME_VAR_SET(Vars_C4, cell_packet_word, (uint16_t)(tail >> 16));
        GAME_VAR_SET(Vars_C4, cache_count, GAME_VAR_GET(Vars_C4, cache_count) + 1);
        *output += PLACEMENT_BYTES;
        publish(c, (TemplatePlacementEvent){.phase=TEMPLATE_PLACEMENT,
            .x=z, .value=tail, .word=(int16_t)shift, .cycle=*cycle,
            .ordinal=*ordinal, .cell=cell, .output=*output});
        advance_context(c);
        if (GAME_VAR_GET_AS(s16, Vars_C4, cache_count) >= 70) *output -= PLACEMENT_BYTES;
        publish(c, (TemplatePlacementEvent){.phase=TEMPLATE_CONTEXT,
            .output=*output});
    }
}

static gaddr build_placements(const TemplateContext *c, gaddr cursor) {
    gaddr band = WORKSPACE, output = c->cache, group = GROUP_LIST;
    uint8_t cycle = 0;
    if (!GAME_VAR_GET(Vars_C4, retain_context)) GAME_SET(Shape_w0, c->context, w0, 0);
    GAME_VAR_SET(Vars_C4, cache_count, 0); GAME_VAR_SET(Vars_C4, sort_list_count, 0);
    GAME_VAR_SET(Vars_C4, emitted_count, 0); GAME_VAR_SET(Vars_C4, retain_context_01, 0);
    publish(c, (TemplatePlacementEvent){.phase=TEMPLATE_BUILD_BEGIN,
        .cursor=cursor, .output=output, .table=c->context});
    for (;;) {
        int8_t type = GAME_GET_AS(s8, Shape_b0, cursor++, b0);
        int16_t mapped;
        int32_t origin[2];
        uint8_t count;
        unsigned k;
        publish(c, (TemplatePlacementEvent){.phase=TEMPLATE_BUILD_TYPE,
            .type=(uint8_t)type, .cursor=cursor});
        if (type < 0) break;
        if (type > 20) fatal_error(0x11);
        mapped = GAME_GET(Shape_b0_w0_l0_w2, at_word(c->translate, type), b0);
        {
            int8_t dx = GAME_GET(Shape_b0_w0_l0_w2, at_word(CONTROL_DELTAS, mapped * 2), b0);
            int8_t dz = GAME_GET(Shape_b0_w0_l0_w2, at_word(CONTROL_DELTAS, word_add(mapped * 2, 1)), b0);
            int16_t x = word_add(GAME_VAR_GET_AS(s16, Vars_C4, grid_origin_x), dx), z = word_add(GAME_VAR_GET_AS(s16, Vars_C4, grid_origin_z), dz);
            if ((int32_t)GAME_VAR_GET_AS(s16, Vars_C4, grid_origin_x) + dx < 0) x = word_add(x, 128);
            if ((int32_t)GAME_VAR_GET_AS(s16, Vars_C4, grid_origin_z) + dz < 0) z = word_add(z, 128);
            GAME_VAR_SET(Vars_C4, cell_packet, ((uint16_t)x << 8 & 0xFF00u) | ((uint16_t)z & 255u));
        }
        for (k = 0; k < 2; ++k) {
            origin[k] = GAME_GET(Shape_b0_w0_l0_w2, at_word(c->origin_pairs, word_add(mapped * 4, k * 2)), w0);
            if (GAME_VAR_GET(Vars_C4, cell_checks)) origin[k] = long_add(origin[k], GAME_GET(Shape_b0_w0_l0_w2, at_word(GRID_ADJUST_WORDS, word_add(GAME_VAR_GET(Vars_C4, condition_byte_a) * 4, k * 2)), w0));
            origin[k] = (int32_t)((uint32_t)origin[k] << 2);
        }
        count = GAME_GET(Shape_b0, cursor++, b0);
        publish(c, (TemplatePlacementEvent){.phase=TEMPLATE_ORIGIN,
            .x=origin[0], .y=origin[1], .word=mapped,
            .table=GAME_VAR_GET(Vars_C4, cell_checks) ? GRID_ADJUST_WORDS : c->origin_pairs});
        publish(c, (TemplatePlacementEvent){.phase=TEMPLATE_COUNT,
            .count=count, .cursor=cursor});
        do {
            int8_t selector = GAME_GET_AS(s8, Shape_b0, cursor++, b0), selected;
            int32_t translation[2];
            uint8_t ordinal;
            gaddr cell;
            if (selector > 15) fatal_error(0x12);
            selected = GAME_GET(Shape_b0_w0_l0_w2, at_word(c->group_helpers, selector), b0);
            GAME_VAR_SET(Vars_C4, cell_packet_word, selected);
            for (k = 0; k < 2; ++k)
                translation[k] = (int32_t)GAME_GET(Shape_b0_w0_l0_w2, at_word(c->translation_pairs, word_add(selected * 4, k * 2)), w0) * 4;
            cell = at_word(band, selected * CELL_BYTES);
            GAME_SET(Shape_w0_l0, group, l0, output);
            publish(c, (TemplatePlacementEvent){.phase=TEMPLATE_CELL,
                .type=(uint8_t)selector, .word=selected, .x=translation[0], .y=translation[1],
                .cursor=cursor, .cell=cell, .group=group, .table=c->translation_pairs});
            emit_cell(c, cell, origin, translation, &cycle, &output, &ordinal);
            if (GAME_VAR_GET(Vars_C4, cell_checks) && !GAME_VAR_GET(Vars_C4, retain_context)) {
                if ((int8_t)ordinal <= 1) GAME_SET(Shape_w0_l0, group, l0, 0xFFFFFFFFu);
                else { group += 4; GAME_SET(Shape_w0_l0, group, w0, ordinal); group += 2; GAME_SET(Shape_w0_l0, group, l0, 0xFFFFFFFFu); GAME_VAR_SET(Vars_C4, sort_list_count, GAME_VAR_GET(Vars_C4, sort_list_count) + 1); }
            }
            count = (uint8_t)(count - 1);
            publish(c, (TemplatePlacementEvent){.phase=TEMPLATE_CELL_END,
                .count=count, .group=group, .cell=cell});
        } while ((int8_t)count > 0);
        band += BAND_BYTES;
        publish(c, (TemplatePlacementEvent){.phase=TEMPLATE_BUILD_NEXT, .cell=band});
    }
    GAME_SET(Shape_w0, output, w0, 0xFFFF); GAME_VAR_SET(Vars_C4, sort_lists_on, 1);
    GAME_VAR_SET(Vars_C4, sort_list_next, GAME_VAR_GET(Vars_C4, sort_list_count));
    publish(c, (TemplatePlacementEvent){.phase=TEMPLATE_BUILD_END, .output=output});
    return output;
}

/* $C1E230-$C1E2A4: translate bounds/vertices and preserve linked sections.
 * Positive links are replaced with the address of the next output section. */
static void copy_descriptor_packet(const TemplateContext *c, gaddr source, gaddr destination, uint32_t tail,
                                   int16_t x, int16_t z) {
    uint32_t next;
    uint32_t count, i;
    gaddr link;
    GAME_SET(Shape_w0_l0_w2_w4, destination, l0, tail); destination += 4;
    GAME_SET(Shape_w0_l0_w2_w4, destination, w0, GAME_GET(Shape_w0_l0_w2_w4, source, w0)); source += 2; destination += 2;
    for (i = 0; i < 4; ++i) {
        GAME_SET(Shape_w0_l0_w2_w4, destination, w0, word_add(GAME_GET_AS(s16, Shape_w0_l0_w2_w4, source, w0), i < 2 ? x : z));
        source += 2; destination += 2;
    }
    for (;;) {
        int16_t last_z = 0;
        GAME_SET(Shape_w0_l0_w2_w4, destination, w0, GAME_GET(Shape_w0_l0_w2_w4, source, w0)); source += 2; destination += 2;
        for (i = 0; i < 4; ++i) {
            GAME_SET(Shape_w0_l0_w2_w4, destination, w0, word_add(GAME_GET_AS(s16, Shape_w0_l0_w2_w4, source, w0), i < 2 ? x : z));
            source += 2; destination += 2;
        }
        next = GAME_GET(Shape_w0_l0_w2_w4, source, l0); source += 4;
        link = destination;
        if ((int32_t)next <= 0) GAME_SET(Shape_w0_l0_w2_w4, destination, l0, next);
        destination += 4;
        count = GAME_GET(Shape_w0_l0_w2_w4, source, w0); source += 2;
        if (!count) count = 65536; /* DBRA after count-1 still enters once. */
        for (i = 0; i < count; ++i) {
            GAME_SET(Shape_w0_l0_w2_w4, destination, w0, word_add(GAME_GET_AS(s16, Shape_w0_l0_w2_w4, source, w0), x));
            GAME_SET(Shape_w0_l0_w2_w4, destination, w2, GAME_GET(Shape_w0_l0_w2_w4, source, w2));
            last_z = word_add(GAME_GET_AS(s16, Shape_w0_l0_w2_w4, source, w4), z);
            GAME_SET(Shape_w0_l0_w2_w4, destination, w4, last_z);
            source += 12; destination += 6;
        }
        publish(c, (TemplatePlacementEvent){.phase=TEMPLATE_PACKET_SECTION,
            .cursor=source, .output=destination, .value=next, .word=last_z});
        if ((int32_t)next <= 0) break;
        GAME_SET(Shape_l0, link, l0, destination); source = next;
        publish(c, (TemplatePlacementEvent){.phase=TEMPLATE_PACKET_LINK,
            .cursor=source, .output=destination, .other=link});
    }
}

static void publish_descriptor_packets(const TemplateContext *c, gaddr output) {
    gaddr placement;
    uint8_t accepted = 0;
    publish(c, (TemplatePlacementEvent){.phase=TEMPLATE_REVERSE_BEGIN, .output=output});
    if ((int32_t)output < CACHE_APPEND) fatal_error(0x10);
    if (output == CACHE_APPEND) return;
    placement = output - PLACEMENT_BYTES;
    GAME_VAR_SET(Vars_C4, last_placement, placement); GAME_VAR_SET(Vars_C4, reverse_count, 0);
    for (;;) {
        uint16_t header = GAME_GET(PlacementEntry, placement, head);
        gaddr descriptor = GAME_GET(PlacementEntry, placement, descriptor);
        publish(c, (TemplatePlacementEvent){.phase=TEMPLATE_REVERSE_RECORD,
            .cell=placement, .word=(int16_t)header, .table=descriptor,
            .x=GAME_GET(PlacementEntry, placement, x), .y=GAME_GET(PlacementEntry, placement, y), .z=GAME_GET(PlacementEntry, placement, z),
            .value=GAME_GET(PlacementEntry, placement, extra)});
        if (!(header & 0x50u)) {
            gaddr flags = GAME_GET(ModelDescriptor, descriptor, data), packet = 0;
            publish(c, (TemplatePlacementEvent){.phase=TEMPLATE_DESCRIPTOR_FLAGS, .value=flags});
            if ((int32_t)flags > 0) {
                int16_t index = GAME_GET_AS(s16, Shape_w0, flags, w0);
                if (index >= 0) index = GAME_GET_OFF(s16, Shape_w0, flags, w0, ((index & 0x4000u) ? 2u : 4u));
                publish(c, (TemplatePlacementEvent){.phase=TEMPLATE_DESCRIPTOR_WORD, .word=index});
                if (index != -1) {
                    int16_t offset = GAME_GET(Shape_b0_w0_l0_w2, at_word(flags, index & 0x0FFFu), w0);
                    publish(c, (TemplatePlacementEvent){.phase=TEMPLATE_DESCRIPTOR_OFFSET, .word=offset});
                    if (offset >= 0) packet = at_word(flags, offset);
                }
            }
            if (packet) {
                int16_t x = word_lsl(GAME_GET_AS(u16, PlacementEntry, placement, x), header & 15u) & 0x3FFF;
                int16_t z = word_lsl(GAME_GET_AS(u16, PlacementEntry, placement, z), header & 15u) & 0x3FFF;
                GAME_SET(Shape_b0_w0_l0_w2, at_word(DESCRIPTOR_POINTERS, accepted * 4), l0, packet);
                publish(c, (TemplatePlacementEvent){.phase=TEMPLATE_PACKET_BEGIN,
                    .cursor=packet, .count=accepted, .word=(int16_t)header});
                /* C1E228/C1E22A already multiply the slot by four before
                 * C1E236 shifts it another six bits: packets stride 256. */
                copy_descriptor_packet(c, packet, at_word(DESCRIPTOR_PACKETS, accepted * 256), GAME_GET(PlacementEntry, placement, extra), x, z);
            } else {
                GAME_SET(Shape_b0_w0_l0_w2, at_word(DESCRIPTOR_POINTERS, accepted * 4), l0, 0xFFFFFFFFu);
                publish(c, (TemplatePlacementEvent){.phase=TEMPLATE_PACKET_MISSING, .count=accepted});
            }
            publish(c, (TemplatePlacementEvent){.phase=TEMPLATE_PACKET_ACCEPT, .count=(uint8_t)(accepted + 1)});
            if (++accepted >= 11) break;
        }
        GAME_VAR_SET(Vars_C4, reverse_count, GAME_VAR_GET(Vars_C4, reverse_count) + 1);
        publish(c, (TemplatePlacementEvent){.phase=TEMPLATE_REVERSE_VISIT, .count=GAME_VAR_GET(Vars_C4, reverse_count)});
        if (GAME_VAR_GET_AS(s8, Vars_C4, reverse_count) >= GAME_VAR_GET_AS(s8, Vars_C4, emitted_count)) break;
        placement -= PLACEMENT_BYTES;
    }
}

static void publish_control_list(const TemplateContext *c) {
    gaddr output = CONTROL_LIST, record = CONTROL_RECORDS;
    uint16_t index;
    GAME_SET(Shape_w0, output, w0, 0xFFFF);
    for (index = 0; index < 16; ++index, record += CONTROL_RECORD_BYTES) {
        if ((GAME_GET(ControlRecord, record, flags) & 0x44u) == 0x44u) {
            GAME_SET(Shape_w0, output, w0, index); output += 2; GAME_SET(Shape_w0, output, w0, 0xFFFF);
        }
    }
    publish(c, (TemplatePlacementEvent){.phase=TEMPLATE_CONTROL_END, .cursor=output});
}

void refresh_template_placements_observed(const TemplatePlacementObserver *observer) {
    TemplateContext context = select_context(observer);
    gaddr markers = WORKSPACE, cursor, output;
    int i;
    for (i = 0; i < 14; ++i) fill_column(&markers, 0xFFFF, CELL_BYTES);
    publish(&context, (TemplatePlacementEvent){.phase=TEMPLATE_MARKERS, .cursor=markers});
    cursor = control_cursor(&context);
    expand_bands(&context, cursor);
    output = build_placements(&context, cursor);
    if (GAME_VAR_GET(Vars_C4, cell_checks)) publish_descriptor_packets(&context, output);
    if (GAME_VAR_GET(Vars_C4, cell_checks) && !GAME_VAR_GET(Vars_C4, retain_context)) publish_control_list(&context);
    publish(&context, (TemplatePlacementEvent){.phase=TEMPLATE_FINISH});
}

void refresh_template_placements(void) {
    refresh_template_placements_observed(NULL);
}

/* Extended presentation only, after rebuilding and before sorting/cache order.
 * C1D10C advances these 24-byte offsets using C1E11E's height-dependent
 * thresholds. That prefix can contain visible off-axis scenery. Keep every
 * already retained entry for the canvas; its clipping selects visible pixels.
 * Group lists still address the same entries and retain their source ordering.
 * This neither expands the 70-entry packs nor changes the live game policy. */
void retain_complete_placement_packs(void) {
    GAME_VAR_SET(Vars_C4, primary_offset, 0);
    GAME_VAR_SET(Vars_C4, alternate_offset, 0);
    GAME_VAR_SET(Vars_C4, alternate_offset_59B0, 0);
}
