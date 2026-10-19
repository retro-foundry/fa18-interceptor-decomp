/* Live-game adapter for the source-backed map packet selector and walker.
 * Both original entries join at $C2AB7C. Static tables are read from the
 * loaded Slow RAM image; mutable frame fields and polygon input stay in the
 * game memory image shared with the remaining translated callers. */
#include "world/map_packet.h"

#include "game/globals.h"
#ifndef FA18_NATIVE
#include "machine.h"
#endif

#include "world/map_packet_original_pass.h"
#include "game/records.h"
#include "game/shapes.h"
#include "world/frame_layouts.h"
#include "game/game_vars.h"
#include <stdlib.h>
#include "game/game_image.h"

FA18MapPacketDepthStageResult prepare_map_packet_depth(gaddr frame) {
    FA18ProjectionPacket packet = {0, 0, 0, native_game_image.page.c4.vars.projection_y};
    FA18MapPacketDepthStageInput input = {
        &packet, native_game_image.page.c4.vars.update_map_override, native_game_image.page.c4.vars.zoom_flags, native_game_image.page.c4.vars.zoom_scale
    };
    FA18MapPacketDepthStageResult result;
    unsigned i;
    native_game_image.page.c4.vars.condition_met_b_01 = 0; native_game_image.clip_input.value.u00.s00.shift = 0;
    if (fa18_prepare_map_packet_depth_stage(&input, &result) != 0) abort();
    for (i = 0; i < 4; ++i)
        wr_s16(GAME_ADDR(Vars_C4, Vars_C4_base, u56E6.s56E6.u56E6.line_style_word) + 2u * i, result.renderer_words[i]);
    GAME_REF(PrepareMapPacketDepthFrame, (frame) - 40u)->l28 = result.metric;
    return result;
}

typedef struct {
    gaddr frame;
    gaddr component;
    FA18MapPacketStaticData data;
    FA18MapPacketOriginalPassInput original;
    FA18MapPacketPassSelectorResult pass;
    const MapPacketHooks *hooks;
    uint32_t control_cursor;
    int16_t origin_x;
} MapPacketRuntime;

static void source_data(FA18MapPacketStaticData *data) {
#ifdef FA18_NATIVE
    data->control_size=0xc80000u-FA18_MAP_PACKET_CONTROL_RUNTIME_BASE;
    data->packet_size=0xc80000u-FA18_MAP_PACKET_PACKET_RUNTIME_BASE;
    data->control_bytes=native_storage_range(FA18_MAP_PACKET_CONTROL_RUNTIME_BASE,data->control_size);
    data->packet_bytes=native_storage_range(FA18_MAP_PACKET_PACKET_RUNTIME_BASE,data->packet_size);
#else
    const uint32_t control = FA18_MAP_PACKET_CONTROL_RUNTIME_BASE - FA18_SLOW_BASE;
    const uint32_t packet = FA18_MAP_PACKET_PACKET_RUNTIME_BASE - FA18_SLOW_BASE;
    data->control_bytes = fa18_machine->slow + control;
    data->control_size = FA18_SLOW_SIZE - control;
    data->packet_bytes = fa18_machine->slow + packet;
    data->packet_size = FA18_SLOW_SIZE - packet;
#endif
}

static int display_packet(void *context,
                          const FA18MapPacketProjectionRecord *records,
                          uint16_t count, uint16_t shift) {
    unsigned i, k;
    MapPacketRuntime *runtime = context;
    native_game_image.clip_input.value.u00.s00.shift = shift;
    native_game_image.clip_input.value.u00.s00.count = count;
    for (i = 0; i < count; ++i)
        for (k = 0; k < 3; ++k)
            wr_s16(GAME_ADDR(ClipInput, CLIP_INPUT, u00.s00.shift) + 4 + (gaddr)(6 * i + 2 * k), records[i].value[k]);
    return runtime->hooks->draw_polygon(runtime->hooks->context,
        CLIP_INPUT + 4 + 6u * count, runtime->origin_x);
}

static void publish_origin(void *context, const int16_t origin[3]) {
    MapPacketRuntime *runtime = context;
    unsigned i;
    for (i = 0; i < 3; ++i)
        wr_s16(GAME_ADDR(PublishOriginFrame, (runtime->frame) - 8u, l08) + (gaddr)(2 * i), origin[i]);
    runtime->origin_x = origin[0];
}

static void publish_cursor(void *context, const uint8_t *next_word,
                           int16_t last_word, uint8_t detail_cutoff) {
    MapPacketRuntime *runtime = context;
    if (runtime->hooks->cursor)
        runtime->hooks->cursor(runtime->hooks->context,
            FA18_MAP_PACKET_PACKET_RUNTIME_BASE +
                (gaddr)(next_word - runtime->data.packet_bytes),
            last_word, detail_cutoff);
}

static void publish_packet(void *context, uint32_t packet_address) {
    MapPacketRuntime *runtime = context;
    if (runtime->hooks->packet)
        runtime->hooks->packet(runtime->hooks->context, packet_address);
}

static void publish_seed(void *context, uint32_t packed_seed) {
    MapPacketRuntime *runtime = context;
    if (runtime->hooks->seed)
        runtime->hooks->seed(runtime->hooks->context, packed_seed);
}

static void publish_transform(void *context, uint32_t last_y) {
    MapPacketRuntime *runtime = context;
    if (runtime->hooks->transform)
        runtime->hooks->transform(runtime->hooks->context, last_y);
}

static void publish_visibility_limit(void *context, uint32_t limit) {
    MapPacketRuntime *runtime = context;
    if (runtime->hooks->visibility_limit)
        runtime->hooks->visibility_limit(runtime->hooks->context, limit);
}

static int runtime_record(void *context, uint8_t encoded,
                          FA18MapPacketRecordStageInput *record) {
    MapPacketRuntime *runtime = context;
    FA18MapDetailGateResult gate;
    FA18MapDetailGateRoute route;
    int8_t pair[2];
    uint8_t mode = encoded & 0x7f;
    uint32_t mask = runtime->pass.directory.layout ==
        FA18_MAP_PACKET_DIRECTORY_WIDE ? 0x00ffffffu : 0x0fffffffu;
    unsigned i;

    if (fa18_prepare_original_map_packet_record(&runtime->original,
            &runtime->pass, mode, record) != 0 ||
        fa18_resolve_map_packet_control_pair(&runtime->data, mode, pair) != 0)
        return -1;

    ++runtime->control_cursor;
    if (runtime->hooks->control)
        runtime->hooks->control(runtime->hooks->context, mode, pair);

    record->gate = (FA18MapDetailGateInput){
        0, runtime->pass.directory.layout == FA18_MAP_PACKET_DIRECTORY_WIDE,
        native_game_image.page.c4.vars.pause_a, native_game_image.page.c4.vars.condition_met_b, GAME_REF(RuntimeRecordFrame, (runtime->frame) - 68u)->l28
    };
    if (fa18_select_map_detail_gate((int8_t)encoded, &record->gate,
                                    &gate, &route) != 0 ||
        route != FA18_MAP_DETAIL_GATE_READY)
        return -1;
    GAME_REF(RuntimeRecordFrame, (runtime->frame) - 68u)->l44 = gate.frame_flag;
    GAME_REF(RuntimeRecordFrame, (runtime->frame) - 68u)->l22 = gate.visibility_flag;
    GAME_REF(RuntimeRecordFrame, (runtime->frame) - 68u)->l20 = gate.coordinate_shift;
    GAME_REF(RuntimeRecordFrame, (runtime->frame) - 68u)->l24 = gate.detail_byte;
    if (runtime->hooks->detail)
        runtime->hooks->detail(runtime->hooks->context,
                              gate.detail_byte, gate.visibility_flag);

    record->fields = (FA18MapDetailFieldsInput){0};
    record->fields.resolve_visibility_limit=fa18_resolve_map_packet_visibility_limit;
    record->fields.visibility_context=&runtime->data;
    record->fields.zoom_endpoint = native_game_image.page.c4.vars.zoom_flags;
    record->fields.zoom_scale = ((int16_t)native_game_image.page.c4.vars.zoom_scale);
    record->fields.coordinate_x = (int32_t)(0u - (GAME_REF(Shape_l0_l4_l8, runtime->component)->l0 & mask));
    record->fields.coordinate_y = (int32_t)(0u - (GAME_REF(Shape_l0_l4_l8, runtime->component)->l8 & mask));
    record->fields.offset_x = (int32_t)((uint32_t)(uint8_t)pair[0] << 24);
    record->fields.offset_y = (int32_t)((uint32_t)(uint8_t)pair[1] << 24);

    record->packet_stage.selector.packet_origin = ((int32_t)GAME_REF(Shape_l0_l4_l8, runtime->component)->l4);
    record->packet_stage.selector.origin_adjusted =
        runtime->pass.directory.layout == FA18_MAP_PACKET_DIRECTORY_WIDE;
    record->packet_stage.selector.detail_metric = GAME_REF(RuntimeRecordFrame, (runtime->frame) - 68u)->l28;
    for (i = 0; i < 3; ++i) {
        record->packet_stage.selector.origin_matrix[i] =
            rd_s16(GAME_ADDR(Matrix3, VIEW_ANGLE_MATRIX, m01) + (gaddr)(6 * i));
        record->packet_stage.transform.matrix.value[3 * i] =
            rd_s16(GAME_ADDR(Matrix3, VIEW_ANGLE_MATRIX, m00) + (gaddr)(6 * i));
        record->packet_stage.transform.matrix.value[3 * i + 1] =
            rd_s16(GAME_ADDR(Matrix3, VIEW_ANGLE_MATRIX, m01) + (gaddr)(6 * i));
        record->packet_stage.transform.matrix.value[3 * i + 2] =
            rd_s16(GAME_ADDR(Matrix3, VIEW_ANGLE_MATRIX, m02) + (gaddr)(6 * i));
    }
    record->packet_stage.selector.resolve_stream =
        fa18_resolve_map_packet_static_packet;
    record->packet_stage.selector.context = &runtime->data;
    record->packet_stage.workspace_shift = native_game_image.clip_input.value.u00.s00.shift;
    record->packet_stage.display_stage = display_packet;
    record->packet_stage.display_context = runtime;
    record->packet_stage.publish_origin = publish_origin;
    record->packet_stage.publish_cursor = publish_cursor;
    record->publish_packet = publish_packet;
    record->publish_seed = publish_seed;
    record->publish_visibility_limit = publish_visibility_limit;
    record->packet_stage.publish_transform = publish_transform;
    return 0;
}

int run_map_packet_pass(gaddr frame, int wide, const MapPacketHooks *hooks) {
    MapPacketRuntime runtime = {0};
    FA18MapPacketControlWalkerInput walker;
    FA18MapPacketControlWalkerRoute route;
    FA18MapPacketProjectionRecord records[0x12];
    const uint8_t *stream;
    size_t stream_size;
    uint16_t count;
    unsigned i;

    if (!hooks || !hooks->draw_polygon) return -1;
    runtime.frame = frame;
    runtime.hooks = hooks;
    runtime.component = native_game_image.page.c4.vars.context_select ? 0xC45C3Eu :
        0xC46184u + (gaddr)(int32_t)native_game_image.page.c4.vars.view_record + 0x14u;
    source_data(&runtime.data);
    runtime.original.static_data = &runtime.data;
    runtime.original.allow_negative_packet = native_game_image.page.c4.vars.update_map_override;
    runtime.original.selector.layout = wide ? FA18_MAP_PACKET_DIRECTORY_WIDE :
                                              FA18_MAP_PACKET_DIRECTORY_NORMAL;
    runtime.original.selector.coordinate.directory_selector_gate = native_game_image.page.c4.vars.context_select;
    for (i = 0; i < 3; ++i) {
        runtime.original.selector.coordinate.control_component[i] =
            rd_s32(GAME_ADDR(Shape_l0_l4_l8, runtime.component, l0) + (gaddr)(4 * i));
        runtime.original.selector.coordinate.selector_component[i] =
            rd_s32(GAME_ADDR(Vars_C4, Vars_C4_base, selector_origin) + (gaddr)(4 * i));
    }
    runtime.original.selector.metric = GAME_REF(RunMapPacketPassFrame, (frame) - 68u)->l28;
    runtime.original.selector.metric_selector = ((int8_t)native_game_image.page.c4.vars.view_octant);
    runtime.original.selector.table_selector = native_game_image.page.c4.vars.condition_byte_a;
    runtime.original.selector.resolve_low_filter_row =
        fa18_resolve_map_packet_low_filter_row;
    runtime.original.selector.context = &runtime.data;

    GAME_REF(RunMapPacketPassFrame, (frame) - 68u)->l3E = wide ? 1 : 0;
    GAME_REF(RunMapPacketPassFrame, (frame) - 68u)->l44 = 0;
    GAME_REF(RunMapPacketPassFrame, (frame) - 68u)->l34 = wide ? 0xC42E6Cu : 0xC42CA8u;
    GAME_REF(RunMapPacketPassFrame, (frame) - 68u)->l40 = wide ? 8 : 12;
    GAME_REF(RunMapPacketPassFrame, (frame) - 68u)->l30 = wide ? 31 : 7;
    GAME_REF(RunMapPacketPassFrame, (frame) - 68u)->l2E = wide ? 31 : 7;
    if (fa18_select_map_packet_pass(&runtime.original.selector,
                                     &runtime.pass) != 0)
        return -1;
    if (hooks->begin) hooks->begin(hooks->context, runtime.component, &runtime.pass);
    GAME_REF(RunMapPacketPassFrame, (frame) - 68u)->l02 = runtime.pass.coordinate.origin_component;
    GAME_REF(RunMapPacketPassFrame, (frame) - 68u)->l2C = runtime.pass.coordinate.row_min;
    GAME_REF(RunMapPacketPassFrame, (frame) - 68u)->l2A = runtime.pass.coordinate.column_min;
    if (wide && runtime.pass.control_stream_address == 0xC2ACA8u)
        native_game_image.page.c4.vars.condition_met_b_01 = 1;
    if (fa18_resolve_map_packet_control_stream(&runtime.data,
            runtime.pass.control_stream_address, &stream, &stream_size) != 0)
        return -1;
    walker = (FA18MapPacketControlWalkerInput){
        stream, stream_size, runtime_record, &runtime
    };
    if (fa18_walk_map_packet_controls(&walker, records, 0x12,
                                      &count, &route) != 0)
        return -1;
    if (hooks->end)
        hooks->end(hooks->context,
            runtime.pass.control_stream_address + runtime.control_cursor +
                (route == FA18_MAP_PACKET_CONTROL_TERMINATOR),
            route == FA18_MAP_PACKET_CONTROL_TERMINATOR);
    return 0;
}
