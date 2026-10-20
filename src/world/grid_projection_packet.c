/* Complete $C279D0-$C27D23. Table identity and record kinds retain their
 * source meaning; the original chooses every coordinate, cutoff and helper. */
#include "world/grid_projection_packet.h"
#include "game/globals.h"
#include "game/records.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include <stdlib.h>
#ifdef FA18_NATIVE
#include "render/canvas.h"
#include "game/game_image.h"
#include "game/stream.h"
#endif

static int16_t add_word(int16_t left, int16_t right) {
    return (int16_t)((uint16_t)left + (uint16_t)right);
}
static int16_t negate_word(int16_t value) { return (int16_t)(0u - (uint16_t)value); }
static uint32_t low_word(uint32_t value, int16_t word) {
    return (value & 0xffff0000u) | (uint16_t)word;
}
static uint32_t signed_product(int16_t left, int16_t right) {
    return (uint32_t)((int32_t)left * right);
}
static uint32_t right_eight(uint32_t value) { return (uint32_t)((int32_t)value >> 8); }
static int16_t align_component(int16_t component) {
    return add_word(component, (int16_t)((uint16_t)(0x400u - (uint16_t)component) & 0xf800u));
}
static uint32_t project_component(int16_t value, int16_t scale, int16_t depth,
                                  int16_t maximum) {
    uint32_t product = signed_product(value, scale), divided = product;
    int32_t quotient = (int32_t)product / depth;
    int16_t screen;
    if (quotient >= -32768 && quotient <= 32767)
        divided = ((uint32_t)(uint16_t)((int32_t)product % depth) << 16) | (uint16_t)quotient;
    screen = add_word((int16_t)divided, scale);
    if (screen < 0) screen = 0;
    else if (screen >= maximum + 1) screen = maximum;
    return low_word(divided, add_word(maximum, negate_word(screen)));
}

static GridProjectionPoint transform_point(const GridProjectionSetup *setup,
                                           int16_t x, int16_t y,int triangle) {
    GridProjectionPoint point = {0};
    uint32_t horizontal_first = signed_product(native_game_image.view_angle_matrix.value.m00, x);
    uint32_t horizontal_second = signed_product(native_game_image.view_angle_matrix.value.m02, y);
    uint32_t vertical_second = signed_product(native_game_image.view_angle_matrix.value.m12, y);
    uint32_t depth_second = signed_product(native_game_image.view_angle_matrix.value.m22, y);
    int16_t depth, vertical;
    int32_t depth_sum;
    point.horizontal_component = add_word((int16_t)right_eight(horizontal_first + horizontal_second), setup->base[0]);
    point.vertical_first_product = signed_product(native_game_image.view_angle_matrix.value.m10, x);
    point.vertical = right_eight(point.vertical_first_product + vertical_second);
    point.vertical = low_word(point.vertical, add_word((int16_t)point.vertical, setup->base[1]));
    point.depth_first_product = signed_product(native_game_image.view_angle_matrix.value.m20, x);
    point.depth = right_eight(point.depth_first_product + depth_second);
    depth_sum = (int32_t)(int16_t)point.depth + setup->base[2];
    point.depth = low_word(point.depth, (int16_t)depth_sum);
    depth = (int16_t)point.depth; vertical = (int16_t)point.vertical;
#ifdef FA18_NATIVE
    if(native_canvas_current()) {
        if(triangle) point.accepted=1;
        else {
            int16_t sx=0,sy=0;
            point.accepted=depth_sum>0 && native_canvas_project(point.horizontal_component,vertical,depth,89,&sx,&sy);
            if(point.accepted) {point.screen_x=(uint16_t)sx;point.screen_y=(uint16_t)sy;}
        }
        return point;
    }
#else
    (void)triangle;
#endif
    /* BLE follows ADD.W, so its overflow flag tests the signed sum before
     * word wrapping. Later CMP.W instructions compare the wrapped depth. */
    if (depth_sum <= 0 || depth == 0) return point;
    point.comparisons = 1;
    if (point.horizontal_component > depth) return point;
    point.comparisons = 2;
    if (negate_word(point.horizontal_component) > depth) return point;
    point.comparisons = 3;
    if (vertical > depth) return point;
    point.comparisons = 4;
    if (negate_word(vertical) > depth) return point;
    point.comparisons = 5;
    point.screen_x = project_component(point.horizontal_component, 160, depth, 319);
    point.screen_y = project_component(vertical, 90, depth, 179);
    point.accepted = 1;
    return point;
}

#if defined(FA18_NATIVE) && defined(FA18_AMIGA_RTG040) && defined(__GNUC__)
/* C279D0's -$22..-1 workspace is ordinary CPU memory on the native scene.
 * Resolve that complete low-bank span without faulting; source, indexed or
 * partial frames retain the scalar owner and its original access order.
 * Hooks can replace the storage binding, so refresh after every callback. */
static inline __attribute__((always_inline)) uint8_t *grid_frame_bytes(gaddr frame) {
    return native_storage_cpu_buffer(frame-0x22u,0x22u);
}
static inline __attribute__((always_inline)) void grid_frame_store16(gaddr frame,uint8_t *bytes,int offset,uint16_t value) {
    if(bytes)native_storage_store16(bytes+0x22+offset,value);
    else wr_u16(GAME_ADDR(Shape_w0_l0, frame, u00.w0) + (gaddr)(int32_t)offset, value);
}
static inline __attribute__((always_inline)) void grid_frame_store32(gaddr frame,uint8_t *bytes,int offset,uint32_t value) {
    if(bytes)native_storage_store32(bytes+0x22+offset,value);
    else wr_u32(GAME_ADDR(Shape_w0_l0, frame, u00.l0) + (gaddr)(int32_t)offset, value);
}
static inline __attribute__((always_inline)) uint32_t grid_frame_read32(gaddr frame,const uint8_t *bytes,int offset) {
    /* A malformed kind can address outside the normal three pair pointers. */
    if(bytes && offset>=-0x22 && offset<=-4)return native_storage_load32(bytes+0x22+offset);
    return rd_u32(GAME_ADDR(Shape_w0_l0, frame, u00.l0) + (gaddr)(int32_t)offset);
}
#define GRID_FRAME_BEGIN() uint8_t *frame_bytes=grid_frame_bytes(frame)
#define GRID_FRAME_REFRESH() (frame_bytes=grid_frame_bytes(frame))
#define GRID_FRAME_W16(off,value) grid_frame_store16(frame,frame_bytes,(off),(uint16_t)(value))
#define GRID_FRAME_W32(off,value) grid_frame_store32(frame,frame_bytes,(off),(uint32_t)(value))
#define GRID_FRAME_R32(off) grid_frame_read32(frame,frame_bytes,(off))
#else
#define GRID_FRAME_BEGIN() ((void)0)
#define GRID_FRAME_REFRESH() ((void)0)
#define GRID_FRAME_W16(off,value) wr_u16(GAME_ADDR(Shape_w0_l0, frame, u00.w0) + (gaddr)(int32_t)(off), (uint16_t)(value))
#define GRID_FRAME_W32(off,value) wr_u32(GAME_ADDR(Shape_w0_l0, frame, u00.l0) + (gaddr)(int32_t)(off), (uint32_t)(value))
#define GRID_FRAME_R32(off) rd_u32(GAME_ADDR(Shape_w0_l0, frame, u00.l0) + (gaddr)(int32_t)(off))
#endif

void draw_grid_projection_packet(gaddr frame, const GridProjectionHooks *hooks) {
    GridProjectionSetup setup = {0};
    uint8_t mode = native_game_image.page.c4.vars.attitude_band;
    int32_t threshold = mode == 0 ? -2048 : mode == 1 ? -3456 : -4608;
    int32_t depth = native_game_image.page.c4.vars.projection_y;
    int16_t input = (int16_t)depth;
    gaddr table;
    gaddr pair_table;
    int16_t negative_kind_flag = depth < -512;
    unsigned i;
    int more_records;
    if (!hooks || !hooks->triangle || !hooks->pixel) abort();
    native_game_image.page.c4.vars.u56E6.s56E6.u56E6.line_style_word = 4; native_game_image.page.c4.vars.u56E6.s56E6.u56E8.line_colour = 0;
    native_game_image.page.c4.vars.u56EA.s56EA.u56EA.poly_complement_word = 0; native_game_image.page.c4.vars.u56EA.s56EA.poly_mask_blit = 0xffff;
    native_game_image.page.c4.vars.u5954.current_colour = 3;
    if (hooks->gate) hooks->gate(hooks->context, mode, threshold, depth);
    if (depth < threshold) goto complete;
    native_game_image.page.c4.vars.keep_line_style = 1;
    GRID_FRAME_BEGIN();
    GRID_FRAME_W16(-0x22, negative_kind_flag);
    GRID_FRAME_W16(-6, native_game_image.projection_words.value.u00.s00.x); GRID_FRAME_W16(-4, input);
    GRID_FRAME_W16(-2, native_game_image.projection_words.value.z);
    setup.shift = input >= -128 ? 3 : 0;
    table = input >= -128 ? 0xc28124u : input >= -224 ? 0xc28368u : 0xc2854cu;
    setup.count = ((int16_t)stream_word(table)); setup.bounds_limit = ((int16_t)stream_word((table) + 2u));
    setup.records = table + 4;
    GRID_FRAME_W16(-0x16, setup.shift);
    GRID_FRAME_W16(-8, setup.count); GRID_FRAME_W16(-0x1a, setup.bounds_limit);
    setup.component_x = align_component(native_game_image.projection_words.value.u00.s00.x);
    setup.component_y = align_component(native_game_image.projection_words.value.z);
    setup.scaled_input = (int16_t)((uint16_t)input << setup.shift);
    pair_table = setup.shift ? 0xc286dcu : 0xc286d0u;
    GRID_FRAME_W16(-6, setup.component_x); GRID_FRAME_W16(-2, setup.component_y);
    if (setup.shift) GRID_FRAME_W16(-4, setup.scaled_input);
    GRID_FRAME_W32(-0xc, pair_table); GRID_FRAME_W32(-0x10, pair_table + 24);
    GRID_FRAME_W32(-0x14, pair_table + 48);
    for (i = 0; i < 3; ++i) {
        setup.base_products[i] = right_eight(signed_product(rd_s16(GAME_ADDR(Matrix3, VIEW_ANGLE_MATRIX, m01) + 6u * i), setup.scaled_input));
        setup.base[i] = (int16_t)setup.base_products[i];
        GRID_FRAME_W16(-0x20 + 2u * i, setup.base[i]);
    }
    native_game_image.page.c4.vars.uB390.sB390.poly_vertices_word = 3;
    if (hooks->setup) {hooks->setup(hooks->context, &setup);GRID_FRAME_REFRESH();}
    /* The source visits a record before testing the decremented count. */
    do {
        GridProjectionRecord record = {0};
        int16_t absolute_x, absolute_y;
        gaddr cursor = setup.records;
        record.next_record = cursor + 6;
        record.source_x = ((int16_t)stream_word(cursor)); record.source_y = ((int16_t)stream_word((cursor) + 2u));
        record.source_kind = ((int16_t)stream_word((cursor) + 4u)); record.kind = record.source_kind;
        GRID_FRAME_W16(-0x18, record.kind);
        record.x = add_word(record.source_x, setup.component_x);
        record.y = add_word(record.source_y, setup.component_y);
        absolute_x = record.x < 0 ? negate_word(record.x) : record.x;
        absolute_y = record.y < 0 ? negate_word(record.y) : record.y;
        record.bounds_index = add_word((int16_t)((uint16_t)(absolute_y >> 8) << 5), (int16_t)(absolute_x >> 8));
        record.bound = native_game_image.page.c2.vars.var_C27D24[record.bounds_index];
        record.admitted = record.bound <= setup.bounds_limit;
        if (record.admitted && record.kind < 0 && (negative_kind_flag || record.bound > 1))
            record.kind = record.kind == -12 ? 1 : 2;
        if (record.kind != record.source_kind) GRID_FRAME_W16(-0x18, record.kind);
        record.shifted_x = (int16_t)((uint16_t)record.x << setup.shift);
        record.shifted_y = (int16_t)((uint16_t)record.y << setup.shift);
        if (hooks->record) {hooks->record(hooks->context, &setup, &record);GRID_FRAME_REFRESH();}
        if (record.admitted) {
            if (record.kind < 0) {
                gaddr pairs = GRID_FRAME_R32(record.kind);
                gaddr output = POLY_VERTICES + 2;
                for (i = 0; i < 3; ++i) {
                    const gaddr pairs_ref_addr = pairs;
                GridProjectionPoint point = transform_point(&setup,
                        add_word(((int16_t)stream_word(pairs_ref_addr)), record.shifted_x),
                        add_word(((int16_t)stream_word((pairs_ref_addr) + 2u)), record.shifted_y),1);
                    pairs += 4; point.next_pair = pairs; point.output = output;
                    point.triangle = 1;
#ifdef FA18_NATIVE
                    if(native_canvas_current()) {
                        native_game_image.clip_input.value.u00.s00.shift = 0;native_game_image.clip_input.value.u00.s00.count = 3;
                        wr_s16(GAME_ADDR(ClipInput, CLIP_INPUT, u00.s00.shift) + 4 + 6*i, point.horizontal_component);
                        wr_s16(GAME_ADDR(ClipInput, CLIP_INPUT, u00.s00.count) + 4 + 6*i, (int16_t)point.vertical);
                        wr_s16(GAME_ADDR(ClipInput, CLIP_INPUT, u00.s00.shift) + 8 + 6*i, (int16_t)point.depth);
                    }
#endif
                    if (point.accepted) {
                        const gaddr output_ref_addr = output;
                    stream_store_word(output_ref_addr, (uint16_t)((uint16_t)point.screen_x));
                        stream_store_word((output_ref_addr) + 2u, (uint16_t)((uint16_t)point.screen_y));
                    }
                    if (hooks->point) {hooks->point(hooks->context, &setup, &record, &point);GRID_FRAME_REFRESH();}
                    if (!point.accepted) break;
                    output += 4;
                }
                if (i == 3) {hooks->triangle(hooks->context);GRID_FRAME_REFRESH();}
            } else {
                GridProjectionPoint point = transform_point(&setup, record.shifted_x, record.shifted_y,0);
                if (hooks->point) {hooks->point(hooks->context, &setup, &record, &point);GRID_FRAME_REFRESH();}
                if (point.accepted && (
#ifdef FA18_NATIVE
                    native_canvas_current() ||
#endif
                    (int16_t)point.screen_y <= ((int16_t)native_game_image.page.c4.vars.line_last_row)))
                    {hooks->pixel(hooks->context, (int16_t)point.screen_x, (int16_t)point.screen_y, record.kind == 2);GRID_FRAME_REFRESH();}
            }
        }
        setup.records = record.next_record;
        /* BGT follows SUBQ.W: a negative count that wraps positive still
         * exits because of overflow, after retaining the wrapped count. */
        more_records = setup.count > 1;
        setup.count = add_word(setup.count, -1);
        GRID_FRAME_W16(-8, setup.count);
    } while (more_records);
complete:
    native_game_image.page.c4.vars.keep_line_style = 0;
}
