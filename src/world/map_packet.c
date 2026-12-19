/* Live-game adapter for the source-backed map packet selector and walker.
 * Both original entries join at $C2AB7C. Static tables are read from the
 * loaded Slow RAM image; mutable frame fields and polygon input stay in the
 * game memory image shared with the remaining translated callers. */
#include "world/map_packet.h"

#include "game/globals.h"

#include "world/map_packet_original_pass.h"
#include "game/records.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include <stdlib.h>
#include <string.h>
#include "game/game_image.h"
#include "platform/cooperative.h"

FA18MapPacketDepthStageResult prepare_map_packet_depth(void) {
    FA18ProjectionPacket packet = {0, 0, 0, native_game_image.projection_y};
    FA18MapPacketDepthStageInput input = {
        &packet, native_game_image.update_map_override, native_game_image.zoom_flags, native_game_image.zoom_scale
    };
    FA18MapPacketDepthStageResult result;
    unsigned i;
    native_game_image.condition_met_b_01 = 0; native_game_image.clip_input.shift = 0;
    if (fa18_prepare_map_packet_depth_stage(&input, &result) != 0) abort();
    native_game_image.line_style = (native_game_image.line_style & 0xFFFFu) | ((uint32_t)(uint16_t)(result.renderer_words[0]) << 16);
    native_game_image.line_style = (native_game_image.line_style & 0xFFFF0000u) | (uint16_t)(result.renderer_words[1]);
    native_game_image.poly_complement = (native_game_image.poly_complement & 0xFFFFu) | ((uint32_t)(uint16_t)(result.renderer_words[2]) << 16);
    native_game_image.poly_complement = (native_game_image.poly_complement & 0xFFFF0000u) | (uint16_t)(result.renderer_words[3]);
    return result;
}

typedef struct {
    int32_t metric;   /* the projection-depth metric the parent frame carried at -$28 */
    const uint8_t *component;
    FA18MapPacketStaticData data;
    FA18MapPacketOriginalPassInput original;
    FA18MapPacketPassSelectorResult pass;
    const MapPacketHooks *hooks;
    uint32_t control_cursor;
    int16_t origin_x;
} MapPacketRuntime;

static void source_data(FA18MapPacketStaticData *data) {
    data->control_size=0xc80000u-FA18_MAP_PACKET_CONTROL_RUNTIME_BASE;
    data->packet_size=0xc80000u-FA18_MAP_PACKET_PACKET_RUNTIME_BASE;
    data->control_bytes=native_storage_range(FA18_MAP_PACKET_CONTROL_RUNTIME_BASE,data->control_size);
    data->packet_bytes=native_storage_range(FA18_MAP_PACKET_PACKET_RUNTIME_BASE,data->packet_size);
}

static int display_packet(void *context,
                          const FA18MapPacketProjectionRecord *records,
                          uint16_t count, uint16_t shift) {
    unsigned i, k;
    MapPacketRuntime *runtime = context;
    native_game_image.clip_input.shift = shift;
    native_game_image.clip_input.count = count;
#if defined(FA18_AMIGA_RTG060) && defined(__GNUC__)
    if((const void *)records==(const void *)native_game_image.clip_input.vertex)
        return runtime->hooks->draw_polygon(runtime->hooks->context,runtime->origin_x);
#endif
    for (i = 0; i < count; ++i)
        for (k = 0; k < 3; ++k)
            ((int16_t *)&native_game_image.clip_input.vertex[i])[k] = records[i].value[k];
    return runtime->hooks->draw_polygon(runtime->hooks->context, runtime->origin_x);
}

static void publish_origin(void *context, const int16_t origin[3]) {
    MapPacketRuntime *runtime = context;
    unsigned i;
    runtime->origin_x = origin[0];
}

static void publish_cursor(void *context, const uint8_t *next_word,
                           int16_t last_word, uint8_t detail_cutoff) {
    MapPacketRuntime *runtime = context;
    if (runtime->hooks->cursor)
        runtime->hooks->cursor(runtime->hooks->context, next_word, last_word, detail_cutoff);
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

static inline void runtime_fields(MapPacketRuntime *runtime,const int8_t pair[2],
    uint32_t mask,FA18MapDetailFieldsInput *fields,FA18MapPacketStageInput *stage) {
    unsigned i;
    *fields = (FA18MapDetailFieldsInput){0};
    fields->resolve_visibility_limit=fa18_resolve_map_packet_visibility_limit;
    fields->visibility_context=&runtime->data;
    fields->zoom_endpoint = native_game_image.zoom_flags;
    fields->zoom_scale = ((int16_t)native_game_image.zoom_scale);
    const Point3L *component = (const Point3L *)runtime->component;
    fields->coordinate_x = (int32_t)(0u - ((uint32_t)component->l[0] & mask));
    fields->coordinate_y = (int32_t)(0u - (component->l[2] & mask));
    fields->offset_x = (int32_t)((uint32_t)(uint8_t)pair[0] << 24);
    fields->offset_y = (int32_t)((uint32_t)(uint8_t)pair[1] << 24);

    stage->selector.packet_origin = ((int32_t)component->l[1]);
    stage->selector.origin_adjusted =
        runtime->pass.directory.layout == FA18_MAP_PACKET_DIRECTORY_WIDE;
    stage->selector.detail_metric = runtime->metric;
    for (i = 0; i < 3; ++i) {
        stage->selector.origin_matrix[i] =
            native_game_image.view_angle_matrix.m[i][1];
        stage->transform.matrix.value[3 * i] =
            native_game_image.view_angle_matrix.m[i][0];
        stage->transform.matrix.value[3 * i + 1] =
            native_game_image.view_angle_matrix.m[i][1];
        stage->transform.matrix.value[3 * i + 2] =
            native_game_image.view_angle_matrix.m[i][2];
    }
    stage->selector.resolve_stream =
        fa18_resolve_map_packet_static_packet;
    stage->selector.context = &runtime->data;
    stage->workspace_shift = native_game_image.clip_input.shift;
    stage->display_stage = display_packet;
    stage->display_context = runtime;
    stage->publish_origin = publish_origin;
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

    if (fa18_prepare_original_map_packet_record(&runtime->original,
            &runtime->pass, mode, record) != 0 ||
        fa18_resolve_map_packet_control_pair(&runtime->data, mode, pair) != 0)
        return -1;

    ++runtime->control_cursor;
    if (runtime->hooks->control)
        runtime->hooks->control(runtime->hooks->context, mode, pair);

    record->gate = (FA18MapDetailGateInput){
        0, runtime->pass.directory.layout == FA18_MAP_PACKET_DIRECTORY_WIDE,
        native_game_image.pause_a, native_game_image.condition_met_b, runtime->metric
    };
    if (fa18_select_map_detail_gate((int8_t)encoded, &record->gate,
                                    &gate, &route) != 0 ||
        route != FA18_MAP_DETAIL_GATE_READY)
        return -1;
    if (runtime->hooks->detail)
        runtime->hooks->detail(runtime->hooks->context,
                              gate.detail_byte, gate.visibility_flag);

    runtime_fields(runtime,pair,mask,&record->fields,&record->packet_stage);
    record->packet_stage.publish_cursor = publish_cursor;
    record->publish_packet = publish_packet;
    record->publish_seed = publish_seed;
    record->publish_visibility_limit = publish_visibility_limit;
    record->packet_stage.publish_transform = publish_transform;
    return 0;
}

#if defined(FA18_AMIGA_RTG060) && defined(__GNUC__)
/* With no packet observers, keep the stage and directory owners live
 * across control bytes. The same source selectors and transform/display
 * stage still process each admitted packet in its original order. */
static int walk_live_packets(MapPacketRuntime *runtime,const uint8_t *stream,size_t stream_size) {
    FA18MapPacketRecordStageInput initial;
    if(fa18_prepare_original_map_packet_record(&runtime->original,&runtime->pass,0,&initial))return -1;
    FA18MapPacketRelativeOffsetInput relative=initial.relative_offset;
    FA18MapPacketStageInput stage=initial.packet_stage;
    const int wide=runtime->pass.directory.layout==FA18_MAP_PACKET_DIRECTORY_WIDE;
    const uint32_t mask=wide?0x00ffffffu:0x0fffffffu;
    _Static_assert(sizeof(FA18MapPacketProjectionRecord)==sizeof(Point3),"Map projection tuple size");
    FA18MapPacketProjectionRecord *records=(FA18MapPacketProjectionRecord *)native_game_image.clip_input.vertex;
    const int stable=runtime->hooks->stable_view && native_cooperative_nonrendering();
    FA18MapDetailFieldsInput fields;
    int16_t origin[3];
    int32_t limit;
    if(stable) {
        const int8_t zero[2]={0,0};
        runtime_fields(runtime,zero,mask,&fields,&stage);
        fields.alternate_layout=(uint8_t)wide;fields.detail_metric=runtime->metric;
        fa18_map_packet_origin_components(&stage.selector,origin);
        stage.selector.prepared_origin=origin;
    }
    uint8_t frame_flag=0;
    for(size_t cursor=0;cursor<stream_size;++cursor) {
        const int8_t encoded=(int8_t)stream[cursor];
        if(frame_flag || encoded==-1)return 0;
        int8_t pair[2];
        if(fa18_resolve_map_packet_control_pair(&runtime->data,(uint8_t)encoded&0x7fu,pair))return -1;
        const FA18MapDetailGateInput input={0,wide,native_game_image.pause_a,
            native_game_image.condition_met_b,runtime->metric};
        FA18MapDetailGateResult gate;
        FA18MapDetailGateRoute gate_route;
        if(fa18_select_map_detail_gate(encoded,&input,&gate,&gate_route) ||
           gate_route!=FA18_MAP_DETAIL_GATE_READY)return -1;
        frame_flag=gate.frame_flag;
        relative.mode=gate.mode;
        FA18MapPacketRelativeOffsetResult selected={0};
        FA18MapPacketRelativeOffsetRoute route;
        if(fa18_select_map_packet_relative_pair(&relative,pair,&selected,&route))return -1;
        if(route!=FA18_MAP_PACKET_RELATIVE_OFFSET_READY)continue;
        if(stable) {
            fields.offset_x=(int32_t)((uint32_t)(uint8_t)pair[0]<<24);
            fields.offset_y=(int32_t)((uint32_t)(uint8_t)pair[1]<<24);
            stage.workspace_shift=native_game_image.clip_input.shift;
        } else runtime_fields(runtime,pair,mask,&fields,&stage);
        fields.alternate_layout=(uint8_t)wide;
        fields.force_visible=gate.detail_byte;
        fields.visibility_gate=gate.visibility_flag;
        fields.detail_metric=runtime->metric;
        if(stable && !fields.prepared_limit && !fields.force_visible && fields.visibility_gate) {
            if(fa18_map_detail_visibility_limit(&fields,&limit))return -1;
            fields.prepared_limit=&limit;
        }
        FA18MapDetailFieldsResult detail;
        if(fa18_apply_map_detail_fields(&fields,&detail))return -1;
        stage.selector.packet=selected.packet;
        stage.selector.packet_size=selected.packet_size;
        stage.selector.alternate_stream=detail.visible!=0;
        stage.transform.detail_shift=gate.coordinate_shift;
        stage.transform.packed_seed=fa18_complete_map_detail_component_route(detail.coordinate_x,detail.coordinate_y);
        uint16_t count;
        FA18MapPacketStageRoute packet_route;
        if(fa18_run_map_packet_stage(&stage,records,0x12,&count,&packet_route))return -1;
    }
    return -1;
}
#endif

int run_map_packet_pass(int32_t metric, int wide, const MapPacketHooks *hooks) {
    MapPacketRuntime runtime = {0};
    FA18MapPacketControlWalkerInput walker;
    FA18MapPacketControlWalkerRoute route;
    FA18MapPacketProjectionRecord records[0x12];
    const uint8_t *stream;
    size_t stream_size;
    uint16_t count;
    unsigned i;

    if (!hooks || !hooks->draw_polygon) return -1;
    runtime.metric = metric;
    runtime.hooks = hooks;
    runtime.component = native_game_image.context_select ? ((uint8_t *)&native_game_image.observer.position) :
        ((uint8_t *)&native_game_image.control[0]) + (int32_t)native_game_image.view_record + 0x14u;
    source_data(&runtime.data);
    runtime.original.static_data = &runtime.data;
    runtime.original.allow_negative_packet = native_game_image.update_map_override;
    runtime.original.selector.layout = wide ? FA18_MAP_PACKET_DIRECTORY_WIDE :
                                              FA18_MAP_PACKET_DIRECTORY_NORMAL;
    runtime.original.selector.coordinate.directory_selector_gate = native_game_image.context_select;
    for (i = 0; i < 3; ++i) {
        runtime.original.selector.coordinate.control_component[i] =
            ((int32_t)*(const GameLong *)(runtime.component + 4 * i));
        runtime.original.selector.coordinate.selector_component[i] =
            ((int32_t)native_game_image.observer.position[i]);
    }
    runtime.original.selector.metric = metric;
    runtime.original.selector.metric_selector = ((int8_t)native_game_image.view_octant);
    runtime.original.selector.table_selector = native_game_image.condition_byte_a;
    runtime.original.selector.resolve_low_filter_row =
        fa18_resolve_map_packet_low_filter_row;
    runtime.original.selector.context = &runtime.data;

    if (fa18_select_map_packet_pass(&runtime.original.selector,
                                     &runtime.pass) != 0)
        return -1;
    if (hooks->begin) hooks->begin(hooks->context, runtime.component, &runtime.pass);
    if (wide && runtime.pass.control_stream_address == 0xC2ACA8u)
        native_game_image.condition_met_b_01 = 1;
    if (fa18_resolve_map_packet_control_stream(&runtime.data,
            runtime.pass.control_stream_address, &stream, &stream_size) != 0)
        return -1;
#if defined(FA18_AMIGA_RTG060) && defined(__GNUC__)
    if(!hooks->begin && !hooks->control && !hooks->cursor && !hooks->packet &&
       !hooks->seed && !hooks->transform && !hooks->visibility_limit && !hooks->detail && !hooks->end)
        return walk_live_packets(&runtime,stream,stream_size);
#endif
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

#if defined(FA18_AMIGA_RTG060) && defined(__GNUC__)
typedef struct {
    uint16_t *words;
    unsigned used,polygons;
} MapWalkCheck;

static int check_map_polygon(void *context,int16_t origin) {
    MapWalkCheck *check=context;
    const unsigned count=native_game_image.clip_input.count;
    if(count>0x12u || check->used>262144u-(3+3*count))return -1;
    uint16_t *out=check->words+check->used;
    *out++=(uint16_t)origin;*out++=native_game_image.clip_input.shift;*out++=(uint16_t)count;
    for(unsigned i=0;i<count;++i) {
        *out++=(uint16_t)native_game_image.clip_input.vertex[i].x;
        *out++=(uint16_t)native_game_image.clip_input.vertex[i].y;
        *out++=(uint16_t)native_game_image.clip_input.vertex[i].z;
    }
    check->used+=3+3*count;++check->polygons;
    native_game_image.clip_input.shift^=1u;
    return 0;
}
static void check_map_end(void *context,uint32_t next,int terminated) {
    (void)context;(void)next;(void)terminated;
}
int native_map_live_check(void) {
    uint8_t *before=malloc(0x100000u),*reference=malloc(0x100000u);
    MapWalkCheck normal={.words=malloc(262144u*sizeof(uint16_t))};
    MapWalkCheck live={.words=malloc(262144u*sizeof(uint16_t))};
    const int32_t positions[3][3]={
        {0x11183e1c,0x7708,0x11199dac},
        {0x111c5e6b,0x93d64,0x114ba01e},
        {0x1123ca74,0x1441d2,0x11a7680a}
    };
    const int32_t metrics[]={0x100,0x400,0xc80,0x3000,0x10000};
    int good=before && reference && normal.words && live.words;
    unsigned polygons=0,completed=0;
    const MapPacketHooks observed={.context=&normal,.draw_polygon=check_map_polygon,.end=check_map_end};
    const MapPacketHooks direct={.context=&live,.draw_polygon=check_map_polygon,.stable_view=1};
    for(unsigned trial=0;trial<60 && good;++trial) {
        const unsigned wide=trial&1u;
        native_game_image.context_select=0;native_game_image.view_record=0;
        native_game_image.view_octant=(uint8_t)(trial%8u);native_game_image.condition_byte_a=0;
        native_game_image.zoom_scale=trial<30?0x80:0x40+(trial%5u)*32;
        native_game_image.zoom_flags=trial>=30 && (trial&2u)?1:0;
        native_game_image.pause_a=0;native_game_image.condition_met_b=trial&1u;
        native_game_image.update_map_override=0;native_game_image.clip_input.shift=0;
        for(unsigned k=0;k<3;++k)player_record()->position[k]=positions[(trial/2u)%3u][k];
        memset(&native_game_image.view_angle_matrix,0,sizeof native_game_image.view_angle_matrix);
        for(unsigned k=0;k<3;++k)native_game_image.view_angle_matrix.m[k][k]=0x4000;
        if(trial>=30)native_game_image.view_angle_matrix.m[0][1]=0x1234;
        memcpy(before,native_storage_buffers,0x80000u);
        memcpy(before+0x80000u,native_storage_source,0x80000u);
        normal.used=normal.polygons=live.used=live.polygons=0;
        const int32_t metric=metrics[(trial/6u)%5u];
        const int expected=run_map_packet_pass(metric,wide,&observed);
        memcpy(reference,native_storage_buffers,0x80000u);
        memcpy(reference+0x80000u,native_storage_source,0x80000u);
        memcpy(native_storage_buffers,before,0x80000u);
        memcpy(native_storage_source,before+0x80000u,0x80000u);
        const int actual=run_map_packet_pass(metric,wide,&direct);
        good=actual==expected && live.used==normal.used && live.polygons==normal.polygons &&
            !memcmp(normal.words,live.words,live.used*sizeof(uint16_t)) &&
            !memcmp(reference,native_storage_buffers,0x80000u) &&
            !memcmp(reference+0x80000u,native_storage_source,0x80000u);
        if(!actual)++completed;
        polygons+=live.polygons;
    }
    free(live.words);free(normal.words);free(reference);free(before);
    return good && completed && polygons;
}
#endif
