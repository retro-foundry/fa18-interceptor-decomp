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
#include "game/game_image.h"
#include "game/stream.h"

enum {
    CONTROL_DELTAS = 0xC1D764,   /* also passed on as an address */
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
    CACHE_THRESHOLDS = 0xC1E11E,
    LAST_PLACEMENT = 0xC459C6, DESCRIPTOR_POINTERS = 0xC4D790,
    DESCRIPTOR_PACKETS = 0xC4D7BC, PLACEMENTS_READY = 0xC457A5,
    CELL_BYTES = 0x60, BAND_BYTES = 0x600, PLACEMENT_BYTES = 24
};

/* The fields a control record and a 32-byte workspace record share at the start. */
typedef struct GAME_PACKED {
    uint8_t f00, flags;
    uint8_t unknown_02[10];
    uint16_t x_fraction, z_fraction; /* +0C, +0E */
    int32_t height;                  /* +10 */
} SharedRecordHead;
GAME_RECORD_SIZE(SharedRecordHead, 0x14);

typedef struct {
    const void *root;                              /* word table: offsets of the template streams */
    uint8_t *templates;
    uint8_t *gates;
    gaddr cache;
    uint16_t *context;
    const void *origin_pairs, *translation_pairs;  /* word pairs */
    const void *row_helpers, *group_helpers, *translate;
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
/* Reads from a table at a byte offset that wraps as a 16-bit signed word. */
typedef struct GAME_PACKED { int16_t value; } TableWord;
static const uint8_t *table_at(const void *table, int32_t offset) { return (const uint8_t *)table + (int16_t)offset; }
static int8_t table_byte(const void *table, int32_t offset) { return (int8_t)*table_at(table, offset); }
static int16_t table_word(const void *table, int32_t offset) { return ((const TableWord *)table_at(table, offset))->value; }

/* $C1D10C-$C1D272: three source-owned packs share the helper maps. */
static TemplateContext select_context(const TemplatePlacementObserver *observer) {
    TemplateContext c;
    Shape_w0_w2 *terms;
    int16_t mapped;
    c.observer = observer;
    native_game_image.page.c4.vars.derived_root = 0;
    if (native_game_image.page.c4.vars.cell_checks) {
        c.root = native_game_image.page.c4.vars.attitude_latch ? (const void *)native_game_image.root_route.at : (const void *)native_game_image.root_normal.at;
        c.cache = CACHE_APPEND; c.context = GAME_PTR(uint16_t, CONTEXT_APPEND);
        c.templates = game_image_ptr(TEMPLATE_SELECTOR_Z); c.gates = game_image_ptr(TEMPLATE_GATES_Z);
        c.origin_pairs = native_game_image.origin_pairs_b.at; c.translation_pairs = native_game_image.translation_pairs_b.at;
        terms = ((Shape_w0_w2 *)GAME_IMAGE_AT(TERMS_B)); c.selector = ((int8_t)native_game_image.page.c4.vars.selector_b);
    } else {
        c.root = native_game_image.root_normal.at;
        if (!native_game_image.page.c4.vars.refresh_alternate && ((int32_t)native_game_image.page.c4.vars.u5A66.position_bias) > -0xA000) {
            c.root = native_game_image.root_derived.at; native_game_image.page.c4.vars.derived_root = 1;
        } else if (native_game_image.page.c4.vars.attitude_latch) c.root = native_game_image.root_route.at;
        if (native_game_image.page.c4.vars.refresh_alternate) {
            c.templates = game_image_ptr(TEMPLATE_SELECTOR_Y); c.gates = game_image_ptr(TEMPLATE_GATES_Y);
            c.cache = CACHE_B; c.context = GAME_PTR(uint16_t, CONTEXT_B);
        } else {
            c.templates = game_image_ptr(TEMPLATE_SELECTOR_X); c.gates = game_image_ptr(TEMPLATE_GATES_X);
            c.cache = CACHE_A; c.context = GAME_PTR(uint16_t, CONTEXT_A);
        }
        c.origin_pairs = native_game_image.origin_pairs_a.at; c.translation_pairs = native_game_image.grid_adjust_words.at;
        terms = ((Shape_w0_w2 *)GAME_IMAGE_AT(TERMS_A)); c.selector = native_game_image.page.c4.vars.condition_byte_a;
    }
    c.column_term = terms->w0; c.row_term = terms->w2;
    mapped = table_byte(native_game_image.selector_map.at, c.selector);
    c.row_helpers = table_at(native_game_image.row_helpers.at, mapped * 8);
    c.group_helpers = table_at(native_game_image.group_helpers.at, mapped * 16);
    c.translate = table_at(native_game_image.control_translate.at, mapped * 24);
    publish(&c, (TemplatePlacementEvent){.phase=TEMPLATE_HELPERS,
        .word=mapped, .table=GAME_ADDR_OF(c.translate)});
    return c;
}

static const uint8_t *control_cursor(const TemplateContext *c) {
    int16_t offset, extra = 0;
    const void *helper = 0;
    if (native_game_image.page.c4.vars.derived_root) {
        int8_t selector = native_game_image.page.c4.vars.condition_byte_a;
        int16_t mapped = table_byte(native_game_image.selector_map.at, selector);
        offset = word_lsl(table_byte(native_game_image.cursor_map.at, selector), 5);
        extra = table_byte(table_at(native_game_image.group_helpers.at, mapped * 16), ((int8_t)native_game_image.page.c4.vars.selector_b));
        helper = table_at(native_game_image.group_helpers.at, mapped * 16);
        offset = word_add(offset, word_add(extra, extra));
    } else {
        offset = table_byte(native_game_image.cursor_map.at, c->selector);
        if (native_game_image.page.c4.vars.attitude_latch) {
            /* $C1D302 maps the first result through C411A0 a second time. */
            offset = table_byte(native_game_image.cursor_map.at, offset);
            offset = word_add(offset, offset);
        } else {
            offset = word_lsl(offset, 4);
            extra = table_byte(c->row_helpers, ((int8_t)native_game_image.page.c4.vars.view_octant));
            offset = word_add(offset, word_add(extra, extra));
        }
    }
    offset = table_word(c->root, offset);
    if (offset <= 0) fatal_error(0x42);
    publish(c, (TemplatePlacementEvent){.phase=TEMPLATE_CURSOR,
        .cursor=GAME_ADDR_OF(table_at(c->root, offset)), .word=offset, .extra=extra,
        .table=GAME_ADDR_OF(helper), .flags=native_game_image.page.c4.vars.derived_root || !native_game_image.page.c4.vars.attitude_latch});
    return (const uint8_t *)table_at(c->root, offset);
}

/* ADD.W's signed branch sees the unwrapped sum; CMP sees the saved word. */
static int16_t band_term(int16_t term, int8_t delta, int16_t maximum) {
    int32_t sum = (int32_t)term + delta;
    int16_t value = (int16_t)sum;
    return sum < 0 ? maximum : value > maximum ? 0 : value;
}

static void expand_bands(const TemplateContext *c, const uint8_t *cursor) {
    gaddr band = WORKSPACE;
    int remaining = 14;
    for (;;) {
        int8_t type = (int8_t)*cursor++, skip;
        int16_t mapped, maximum, column, row;
        FilingState filing = {0};
        publish(c, (TemplatePlacementEvent){.phase=TEMPLATE_BAND_TYPE,
            .type=(uint8_t)type, .cursor=GAME_ADDR_OF(cursor)});
        if (type < 0) break;
        if (--remaining < 0) fatal_error(0x0D);
        if (type > 20) fatal_error(0x0C);
        mapped = word_add(table_byte(c->translate, type), table_byte(c->translate, type));
        maximum = native_game_image.page.c4.vars.cell_checks ? 127 : 30;
        column = band_term(c->column_term, table_byte(native_game_image.control_deltas.at, mapped), maximum);
        row = band_term(c->row_term, table_byte(native_game_image.control_deltas.at, word_add(mapped, 1)), maximum);
        publish(c, (TemplatePlacementEvent){.phase=TEMPLATE_EXPAND_BEGIN,
            .x=row, .y=column, .word=maximum, .extra=table_byte(native_game_image.control_deltas.at, word_add(mapped, 1)),
            .cursor=CONTROL_DELTAS, .cell=band, .table=GAME_ADDR_OF(c->templates), .other=GAME_ADDR_OF(c->gates)});
        expand_cell_templates(row, column, c->templates, c->gates, game_image_ptr(band), game_image_ptr(CONTROL_DELTAS), &filing);
        publish(c, (TemplatePlacementEvent){.phase=TEMPLATE_EXPAND_END, .filing=&filing});
        skip = (int8_t)*cursor++; cursor += skip;
        band += BAND_BYTES;
        publish(c, (TemplatePlacementEvent){.phase=TEMPLATE_BAND_NEXT,
            .cursor=GAME_ADDR_OF(cursor), .cell=band, .word=skip});
    }
    native_game_image.page.c4.vars.cell_timer = 0x52;
}

/* $C1DE9C/$C1DECE/$C1DEF6: BGE tests the mathematical signed ADD,
 * while the stored/shifted result still wraps to 32 bits. */
static int32_t magnitude_add(int32_t value, int32_t adjustment, unsigned shift) {
    int32_t sum = long_add(value, adjustment);
    if (native_add_sign32(value,adjustment) < 0) sum = long_negate(sum);
    return long_asr(sum, shift);
}

static unsigned placement_shift(const TemplateContext *c, uint8_t flags, uint16_t index, int32_t x, int32_t z) {
    SharedRecordHead *components = GAME_PTR(SharedRecordHead, GRID_ADJUST_WORDS);
    int32_t y, x_magnitude, z_magnitude;
    int16_t maximum, other;
    uint16_t shift_index;
    if (flags & 0x10u) {
        components = GAME_PTR(SharedRecordHead, (flags & 0x40u) ? at_word(WORKSPACE_RECORDS, index * 32)
                                           : at_word(CONTROL_RECORDS, index * 512));
        if (!(flags & 0x40u) && !native_game_image.page.c4.vars.retain_context)
            components->flags = components->flags & ~4u;
        x = long_add(x, components->x_fraction & 0x0FFFu);
    }
    x_magnitude = magnitude_add(x, native_game_image.projection_words.value.u00.s00.x, 12);
    maximum = (int16_t)x_magnitude;
    if (flags & 0x50u) z = long_add(z, components->z_fraction & 0x0FFFu);
    z_magnitude = magnitude_add(z, native_game_image.projection_words.value.z, 12);
    other = (int16_t)z_magnitude;
    if (other > maximum) maximum = other;
    if (flags & 0x50u) y = magnitude_add(components->height, native_game_image.page.c4.vars.projection_y, 11);
    else y = long_asr(long_negate(native_game_image.page.c4.vars.projection_y), 11);
    if ((int16_t)y > maximum) maximum = (int16_t)y;
    shift_index = (uint16_t)maximum >> 1;
    if ((int16_t)shift_index > 0xEF) {
        native_game_image.page.c4.vars.error_code = 0x0F; fault_hook(); shift_index = 0xEF;
    }
    {
        unsigned shift = (uint16_t)(int16_t)table_byte(native_game_image.shift_table.at, shift_index);
        publish(c, (TemplatePlacementEvent){.phase=TEMPLATE_SHIFT,
            .x=x_magnitude, .y=z_magnitude, .z=y, .word=(int16_t)shift_index, .value=shift});
        return shift;
    }
}

static void advance_context(const TemplateContext *c) {
    int32_t depth;
    int16_t threshold;
    uint32_t before_threshold;
    if (native_game_image.page.c4.vars.retain_context) return;
    depth = long_asr(long_negate(native_game_image.page.c4.vars.projection_y), 11);
    if (depth > 3) { threshold = 70; before_threshold = (uint32_t)depth; }
    else {
        uint32_t offset = (uint32_t)depth << 2;
        if (native_game_image.page.c4.vars.attitude_latch) offset = (offset & 0xFFFF0000u) | (uint16_t)(offset + 2);
        before_threshold = offset;
        threshold = (*(int16_t *)((uint8_t *)&native_game_image.page.c1.vars.cache_thresholds + offset));
    }
    if (threshold < ((int16_t)native_game_image.page.c4.vars.cache_count))
        *c->context = (uint16_t)(*c->context + PLACEMENT_BYTES);
    publish(c, (TemplatePlacementEvent){.phase=TEMPLATE_CONTEXT,
        .value=before_threshold, .word=threshold,
        .table=threshold < ((int16_t)native_game_image.page.c4.vars.cache_count) ? GAME_ADDR_OF(c->context) : CACHE_THRESHOLDS});
}

static void emit_cell(const TemplateContext *c, const uint8_t *cell, int32_t origin[2], int32_t translation[2], uint8_t *cycle, uint8_t **output, uint8_t *ordinal) {
    const uint8_t *end = cell + CELL_BYTES;
    *ordinal = 0;
    native_game_image.page.c4.vars.list_end = GAME_ADDR_OF(end);
    while (cell < end && *cell != 0xFF) {
        uint16_t header = *(const uint16_t *)cell, index = header & 255u, descriptor_index = index;
        uint8_t flags = (uint8_t)(header >> 8);
        ModelDescriptor *descriptor;
        uint16_t payload_x = 0, payload_z = 0;
        int32_t x, z;
        uint32_t tail;
        unsigned shift;
        cell += 2; ++*ordinal;
        native_game_image.page.c4.vars.u59B4.stream_mode = index; native_game_image.page.c4.vars.item_flags = flags;
        if (index & 0x80u) fatal_error(0x26);
        PlacementEntry *output_ref = (PlacementEntry *)*output;
        output_ref->head = (uint16_t)((index << 8) | flags);
        if (flags & 0x40u) descriptor_index = ((uint16_t)stream_word((at_word(WORKSPACE_RECORDS, index * 32)) + 2u));
        descriptor = GAME_PTR(ModelDescriptor, at_word(SCENE_POINTERS, word_lsl(descriptor_index, 4) + word_lsl(descriptor_index, 2)));
        output_ref->u02.descriptor = GAME_ADDR_OF(descriptor);
        if (!(flags & 0x50u)) { payload_x = *(const uint16_t *)cell; cell += 2; }
        if (!native_game_image.page.c4.vars.cell_checks) payload_x = (uint16_t)(payload_x << 2);
        x = long_sub(payload_x, (int32_t)table_word(native_game_image.grid_adjust_words.at, native_game_image.page.c4.vars.condition_byte_a * 4) * 4);
        x = long_add(long_add(x, translation[0]), origin[0]);
        native_game_image.page.c4.vars.work_x = x;
        native_game_image.page.c4.vars.work_y = 0;
        if (!(flags & 0x50u)) { (void)descriptor->data; payload_z = *(const uint16_t *)cell; cell += 2; }
        if (!native_game_image.page.c4.vars.cell_checks) payload_z = (uint16_t)(payload_z << 2);
        z = long_sub(payload_z, (int32_t)table_word(native_game_image.grid_adjust_words.at, word_add(native_game_image.page.c4.vars.condition_byte_a * 4, 2)) * 4);
        z = long_add(long_add(z, translation[1]), origin[1]);
        native_game_image.page.c4.vars.work_z = z;
        shift = placement_shift(c, flags, index, x, z);
        output_ref->flags = output_ref->flags | (uint8_t)shift;
        output_ref->x = (int16_t)long_asr(x, shift);
        output_ref->y = word_asr(((int16_t)native_game_image.page.c4.vars.work_y), shift);
        output_ref->z = (int16_t)long_asr(z, shift);
        native_game_image.page.c4.vars.emitted_count = native_game_image.page.c4.vars.emitted_count + 1;
        tail = flags & 0x50u ? 0x80000000u | ((uint32_t)native_game_image.page.c4.vars.u59B4.s59B4.stream_mode_01 << 24)
                            : ((uint32_t)*ordinal << 20) | native_game_image.page.c4.vars.u59BC.cell_packet;
        output_ref->u0C.extra = tail;
        output_ref->distance = 0; output_ref->f12 = *cycle;
        *cycle = (uint8_t)(*cycle - 1);
        if ((int8_t)*cycle < 0) *cycle = 3;
        output_ref->f13 = 0; output_ref->l14 = 0;
        native_game_image.page.c4.vars.u59BC.cell_packet_word = (uint16_t)(tail >> 16);
        native_game_image.page.c4.vars.cache_count = native_game_image.page.c4.vars.cache_count + 1;
        *output += PLACEMENT_BYTES;
        publish(c, (TemplatePlacementEvent){.phase=TEMPLATE_PLACEMENT,
            .x=z, .value=tail, .word=(int16_t)shift, .cycle=*cycle,
            .ordinal=*ordinal, .cell=GAME_ADDR_OF(cell), .output=GAME_ADDR_OF(*output)});
        advance_context(c);
        if (((int16_t)native_game_image.page.c4.vars.cache_count) >= 70) *output -= PLACEMENT_BYTES;
        publish(c, (TemplatePlacementEvent){.phase=TEMPLATE_CONTEXT,
            .output=GAME_ADDR_OF(*output)});
    }
}

static uint8_t *build_placements(const TemplateContext *c, const uint8_t *cursor) {
    gaddr band = WORKSPACE;
    uint8_t *output = game_image_ptr(c->cache);
    uint8_t *group = GAME_IMAGE_AT(GROUP_LIST);
    uint8_t cycle = 0;
    if (!native_game_image.page.c4.vars.retain_context) *c->context = 0;
    native_game_image.page.c4.vars.cache_count = 0; native_game_image.page.c4.vars.sort_list_count = 0;
    native_game_image.page.c4.vars.emitted_count = 0; native_game_image.page.c4.vars.retain_context_01 = 0;
    publish(c, (TemplatePlacementEvent){.phase=TEMPLATE_BUILD_BEGIN,
        .cursor=GAME_ADDR_OF(cursor), .output=GAME_ADDR_OF(output), .table=GAME_ADDR_OF(c->context)});
    for (;;) {
        int8_t type = (int8_t)*cursor++;
        int16_t mapped;
        int32_t origin[2];
        uint8_t count;
        unsigned k;
        publish(c, (TemplatePlacementEvent){.phase=TEMPLATE_BUILD_TYPE,
            .type=(uint8_t)type, .cursor=GAME_ADDR_OF(cursor)});
        if (type < 0) break;
        if (type > 20) fatal_error(0x11);
        mapped = table_byte(c->translate, type);
        {
            int8_t dx = table_byte(native_game_image.control_deltas.at, mapped * 2);
            int8_t dz = table_byte(native_game_image.control_deltas.at, word_add(mapped * 2, 1));
            int16_t x = word_add(((int16_t)native_game_image.page.c4.vars.grid_origin_x), dx), z = word_add(((int16_t)native_game_image.page.c4.vars.grid_origin_z), dz);
            if ((int32_t)((int16_t)native_game_image.page.c4.vars.grid_origin_x) + dx < 0) x = word_add(x, 128);
            if ((int32_t)((int16_t)native_game_image.page.c4.vars.grid_origin_z) + dz < 0) z = word_add(z, 128);
            native_game_image.page.c4.vars.u59BC.cell_packet = ((uint16_t)x << 8 & 0xFF00u) | ((uint16_t)z & 255u);
        }
        for (k = 0; k < 2; ++k) {
            origin[k] = table_word(c->origin_pairs, word_add(mapped * 4, k * 2));
            if (native_game_image.page.c4.vars.cell_checks) origin[k] = long_add(origin[k], table_word(native_game_image.grid_adjust_words.at, word_add(native_game_image.page.c4.vars.condition_byte_a * 4, k * 2)));
            origin[k] = (int32_t)((uint32_t)origin[k] << 2);
        }
        count = *cursor++;
        publish(c, (TemplatePlacementEvent){.phase=TEMPLATE_ORIGIN,
            .x=origin[0], .y=origin[1], .word=mapped,
            .table=GAME_ADDR_OF(native_game_image.page.c4.vars.cell_checks ? (const void *)native_game_image.grid_adjust_words.at : c->origin_pairs)});
        publish(c, (TemplatePlacementEvent){.phase=TEMPLATE_COUNT,
            .count=count, .cursor=GAME_ADDR_OF(cursor)});
        do {
            int8_t selector = (int8_t)*cursor++, selected;
            int32_t translation[2];
            uint8_t ordinal;
            const uint8_t *cell;
            if (selector > 15) fatal_error(0x12);
            selected = table_byte(c->group_helpers, selector);
            native_game_image.page.c4.vars.u59BC.cell_packet_word = selected;
            for (k = 0; k < 2; ++k)
                translation[k] = (int32_t)table_word(c->translation_pairs, word_add(selected * 4, k * 2)) * 4;
            cell = game_image_ptr(at_word(band, selected * CELL_BYTES));
            ((Shape_w0_l0 *)group)->u00.l0 = GAME_ADDR_OF(output);
            publish(c, (TemplatePlacementEvent){.phase=TEMPLATE_CELL,
                .type=(uint8_t)selector, .word=selected, .x=translation[0], .y=translation[1],
                .cursor=GAME_ADDR_OF(cursor), .cell=GAME_ADDR_OF(cell), .group=GAME_ADDR_OF(group), .table=GAME_ADDR_OF(c->translation_pairs)});
            emit_cell(c, cell, origin, translation, &cycle, &output, &ordinal);
            if (native_game_image.page.c4.vars.cell_checks && !native_game_image.page.c4.vars.retain_context) {
                if ((int8_t)ordinal <= 1) ((Shape_w0_l0 *)group)->u00.l0 = 0xFFFFFFFFu;
                else { group += 4; ((Shape_w0_l0 *)group)->u00.w0 = ordinal; group += 2; ((Shape_w0_l0 *)group)->u00.l0 = 0xFFFFFFFFu; native_game_image.page.c4.vars.sort_list_count = native_game_image.page.c4.vars.sort_list_count + 1; }
            }
            count = (uint8_t)(count - 1);
            publish(c, (TemplatePlacementEvent){.phase=TEMPLATE_CELL_END,
                .count=count, .group=GAME_ADDR_OF(group), .cell=GAME_ADDR_OF(cell)});
        } while ((int8_t)count > 0);
        band += BAND_BYTES;
        publish(c, (TemplatePlacementEvent){.phase=TEMPLATE_BUILD_NEXT, .cell=band});
    }
    *(uint16_t *)output = 0xFFFF; native_game_image.page.c4.vars.sort_lists_on = 1;
    native_game_image.page.c4.vars.sort_list_next = native_game_image.page.c4.vars.sort_list_count;
    publish(c, (TemplatePlacementEvent){.phase=TEMPLATE_BUILD_END, .output=GAME_ADDR_OF(output)});
    return output;
}

/* $C1E230-$C1E2A4: translate bounds/vertices and preserve linked sections.
 * Positive links are replaced with the address of the next output section. */
static void copy_descriptor_packet(const TemplateContext *c, uint8_t *source, uint8_t *destination, uint32_t tail, int16_t x, int16_t z) {
    const uint8_t *src = source;
    uint8_t *dst = destination, *link;
    uint32_t next;
    uint32_t count, i;
#define SRC_WORD(at) (*(const GameWord *)(src + (at)))
#define DST_WORD(at) (*(GameWord *)(dst + (at)))
    *(GameLong *)dst = tail; dst += 4;
    DST_WORD(0) = SRC_WORD(0); src += 2; dst += 2;
    for (i = 0; i < 4; ++i) {
        DST_WORD(0) = word_add(((int16_t)SRC_WORD(0)), i < 2 ? x : z);
        src += 2; dst += 2;
    }
    for (;;) {
        int16_t last_z = 0;
        DST_WORD(0) = SRC_WORD(0); src += 2; dst += 2;
        for (i = 0; i < 4; ++i) {
            DST_WORD(0) = word_add(((int16_t)SRC_WORD(0)), i < 2 ? x : z);
            src += 2; dst += 2;
        }
        next = *(const GameLong *)src; src += 4;
        link = dst;
        if ((int32_t)next <= 0) *(GameLong *)dst = next;
        dst += 4;
        count = (uint16_t)SRC_WORD(0); src += 2;
        if (!count) count = 65536; /* DBRA after count-1 still enters once. */
        for (i = 0; i < count; ++i) {
            DST_WORD(0) = word_add(((int16_t)SRC_WORD(0)), x);
            DST_WORD(2) = SRC_WORD(2);
            last_z = word_add(((int16_t)SRC_WORD(4)), z);
            DST_WORD(4) = last_z;
            src += 12; dst += 6;
        }
        publish(c, (TemplatePlacementEvent){.phase=TEMPLATE_PACKET_SECTION,
            .cursor=GAME_ADDR_OF(src), .output=GAME_ADDR_OF(dst), .value=next, .word=last_z});
        if ((int32_t)next <= 0) break;
        *(GameLong *)link = GAME_ADDR_OF(dst); src = GAME_PTR(uint8_t, next);
        publish(c, (TemplatePlacementEvent){.phase=TEMPLATE_PACKET_LINK,
            .cursor=GAME_ADDR_OF(src), .output=GAME_ADDR_OF(dst), .other=GAME_ADDR_OF(link)});
    }
#undef SRC_WORD
#undef DST_WORD
}

static void publish_descriptor_packets(const TemplateContext *c, gaddr output) {
    const PlacementEntry *entry;
    uint8_t accepted = 0;
    publish(c, (TemplatePlacementEvent){.phase=TEMPLATE_REVERSE_BEGIN, .output=output});
    if ((int32_t)output < CACHE_APPEND) fatal_error(0x10);
    if (output == CACHE_APPEND) return;
    entry = (const PlacementEntry *)game_image_ptr(output - PLACEMENT_BYTES);
    native_game_image.page.c4.vars.last_placement = GAME_ADDR_OF(entry); native_game_image.page.c4.vars.reverse_count = 0;
    for (;;) {
        uint16_t header = entry->head;
        ModelDescriptor *descriptor = GAME_PTR(ModelDescriptor, entry->u02.descriptor);
        publish(c, (TemplatePlacementEvent){.phase=TEMPLATE_REVERSE_RECORD,
            .cell=GAME_ADDR_OF(entry), .word=(int16_t)header, .table=GAME_ADDR_OF(descriptor),
            .x=entry->x, .y=entry->y, .z=entry->z,
            .value=entry->u0C.extra});
        if (!(header & 0x50u)) {
            gaddr flags = descriptor->data;
            uint8_t *packet = NULL;   /* no packet: GAME_ADDR_OF gives 0 */
            publish(c, (TemplatePlacementEvent){.phase=TEMPLATE_DESCRIPTOR_FLAGS, .value=flags});
            if ((int32_t)flags > 0) {
                int16_t index = ((int16_t)GAME_WORD(flags));
                if (index >= 0) index = (*(GameWord *)(GAME_PTR(uint8_t, flags) + (((index & 0x4000u) ? 2u : 4u))));
                publish(c, (TemplatePlacementEvent){.phase=TEMPLATE_DESCRIPTOR_WORD, .word=index});
                if (index != -1) {
                    int16_t offset = ((int16_t)stream_word(at_word(flags, index & 0x0FFFu)));
                    publish(c, (TemplatePlacementEvent){.phase=TEMPLATE_DESCRIPTOR_OFFSET, .word=offset});
                    if (offset >= 0) packet = GAME_PTR(uint8_t, at_word(flags, offset));
                }
            }
            if (GAME_ADDR_OF(packet)) {
                int16_t x = word_lsl(((uint16_t)entry->x), header & 15u) & 0x3FFF;
                int16_t z = word_lsl(((uint16_t)entry->z), header & 15u) & 0x3FFF;
                native_game_image.descriptor_pointers.at[accepted] = GAME_ADDR_OF(packet);
                publish(c, (TemplatePlacementEvent){.phase=TEMPLATE_PACKET_BEGIN,
                    .cursor=GAME_ADDR_OF(packet), .count=accepted, .word=(int16_t)header});
                /* C1E228/C1E22A already multiply the slot by four before
                 * C1E236 shifts it another six bits: packets stride 256. */
                copy_descriptor_packet(c, packet, GAME_PTR(uint8_t, at_word(DESCRIPTOR_PACKETS, accepted * 256)), entry->u0C.extra, x, z);
            } else {
                native_game_image.descriptor_pointers.at[accepted] = 0xFFFFFFFFu;
                publish(c, (TemplatePlacementEvent){.phase=TEMPLATE_PACKET_MISSING, .count=accepted});
            }
            publish(c, (TemplatePlacementEvent){.phase=TEMPLATE_PACKET_ACCEPT, .count=(uint8_t)(accepted + 1)});
            if (++accepted >= 11) break;
        }
        native_game_image.page.c4.vars.reverse_count = native_game_image.page.c4.vars.reverse_count + 1;
        publish(c, (TemplatePlacementEvent){.phase=TEMPLATE_REVERSE_VISIT, .count=native_game_image.page.c4.vars.reverse_count});
        if (((int8_t)native_game_image.page.c4.vars.reverse_count) >= ((int8_t)native_game_image.page.c4.vars.emitted_count)) break;
        entry = (const PlacementEntry *)((const uint8_t *)entry - PLACEMENT_BYTES);
    }
}

static void publish_control_list(const TemplateContext *c) {
    uint16_t *output = GAME_PTR(uint16_t, CONTROL_LIST);
    const ControlRecord *record = player_record();
    uint16_t index;
    *output = 0xFFFF;
    for (index = 0; index < 16; ++index, record = (const ControlRecord *)((const uint8_t *)record + CONTROL_RECORD_BYTES)) {
        if ((record->u00.s00.u00.s00.flags & 0x44u) == 0x44u) {
            *output = index; ++output; *output = 0xFFFF;
        }
    }
    publish(c, (TemplatePlacementEvent){.phase=TEMPLATE_CONTROL_END, .cursor=GAME_ADDR_OF(output)});
}

void refresh_template_placements_observed(const TemplatePlacementObserver *observer) {
    TemplateContext context = select_context(observer);
    gaddr markers = WORKSPACE;
    const uint8_t *cursor;
    uint8_t *output;
    int i;
    for (i = 0; i < 14; ++i) fill_column(&markers, 0xFFFF, CELL_BYTES);
    publish(&context, (TemplatePlacementEvent){.phase=TEMPLATE_MARKERS, .cursor=markers});
    cursor = control_cursor(&context);
    expand_bands(&context, cursor);
    output = build_placements(&context, cursor);
    if (native_game_image.page.c4.vars.cell_checks) publish_descriptor_packets(&context, GAME_ADDR_OF(output));
    if (native_game_image.page.c4.vars.cell_checks && !native_game_image.page.c4.vars.retain_context) publish_control_list(&context);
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
    native_game_image.page.c4.vars.primary_offset = 0;
    native_game_image.page.c4.vars.alternate_offset = 0;
    native_game_image.page.c4.vars.alternate_offset_59B0 = 0;
}
