/* Complete primary/alternate placement traversal, C1CB14-C1CCBA. */
#include "world/scene_placements.h"
#include "game/globals.h"
#include "math/fixed_math.h"
#include "game/shapes.h"
#include "world/placement_records.h"
#include "game/game_vars.h"
#include "game/game_image.h"

enum {
    ALTERNATE = 0xC45865, OFFSET = 0xC459AA,
    PRIMARY_OFFSET = 0xC459AC, ALTERNATE_OFFSET = 0xC459AE,
    PRIMARY_LIST = 0xC4E9AA, ALTERNATE_LIST = 0xC4F03A,
    DEPTH_TABLE = 0xC41130, COMPARISON = 0xC459B2,
    HEADER_BYTE = 0xC4585B, REFRESH_CLOCK = 0xC458DA,
    SKIP_RELOAD = 0xC458BC, VISIT_CLOCK = 0xC458BD,
    PACKED_POINT = 0xC45B30, DISTANCE_GATE = 0xC45ABA,
    CONTROL_STREAM = 0xC45A36, AUX_STREAM = 0xC45A3A,
    RECORD_BYTES = 24
};

static void observe(const ScenePlacementHooks *hooks, ScenePlacementEvent event) {
    if (hooks->observe) hooks->observe(hooks->context, &event);
}
static gaddr selected_list(void) {
    return native_game_image.page.c4.vars.refresh_alternate ? ALTERNATE_LIST : PRIMARY_LIST;
}
static int32_t scaled_distance(int16_t distance, uint16_t shift) {
    return shift >= 32 ? 0 : (int32_t)((uint32_t)(int32_t)distance << shift);
}

static void visit_placement(gaddr record, uint16_t header,
                            const ScenePlacementHooks *hooks) {
    gaddr descriptor = GAME_REF(PlacementEntry, record)->u02.descriptor;
    gaddr routine;
    int16_t point[3];
    unsigned i;
    int32_t cached;
    uint16_t prior_result=header&15u;
    ScenePlacementCall call;
    native_game_image.page.c4.vars.header_byte = (uint8_t)header;
    native_game_image.page.c4.vars.bound_shift = header & 15u;
    observe(hooks, (ScenePlacementEvent){.phase=SCENE_PLACEMENT_DESCRIPTOR,
        .placement=record, .descriptor=descriptor, .header=header});
    if (GAME_REF(ModelDescriptor, descriptor)->u00.f00w < 0) return;
    routine = GAME_REF(ModelDescriptor, descriptor)->u00.f00l;
    if (routine == 0xC1ED48u && ((int32_t)native_game_image.page.c4.vars.u5A66.position_bias) < -0x380000) return;
    for (i = 0; i < 3; ++i) {
        point[i] = rd_s16(GAME_ADDR(PlacementEntry, record, x) + 2 * i);
        wr_s16(GAME_ADDR(Vars_C4, Vars_C4_base, bound_offset_x) + 2 * i, point[i]);
    }
    for (i = 0; i < 3; ++i)
        wr_u32(GAME_ADDR(Vars_C4, Vars_C4_base, shadow_offset_x) + 4 * i, (uint32_t)(int32_t)point[i] << 8);
    observe(hooks, (ScenePlacementEvent){.phase=SCENE_PLACEMENT_POSITION,
        .placement=record, .x=point[0], .y=point[1], .z=point[2]});
    /* C1ED3C goes straight to descriptor dispatch, bypassing both the cached
     * distance refresh and negative distance/countdown skip gate. */
    if (routine != 0xC1ED3Cu) {
        int refresh;
        cached = scaled_distance(GAME_REF(PlacementEntry, record)->distance, header & 15u);
        observe(hooks, (ScenePlacementEvent){.phase=SCENE_PLACEMENT_CACHE,
            .value=(uint32_t)cached});
        refresh = cached < 0x100;
        if (cached >= 0x100 && cached < 0x400) {
            uint16_t clock = native_game_image.page.c4.vars.u58DA.stream_skip & 3u;
            prior_result=clock;
            observe(hooks, (ScenePlacementEvent){.phase=SCENE_PLACEMENT_REFRESH_GATE,
                .header=header, .value=clock});
            refresh = (header & 0x100u) ? clock == 2 : clock == 0;
        }
        if (refresh) {
            int32_t distance;
            /* Reload after the observation: this is the source's MOVEM.W
             * of the shared point, not a cached copy of the list fields. */
            for (i = 0; i < 3; ++i) point[i] = rd_s16(GAME_ADDR(Vars_C4, Vars_C4_base, bound_offset_x) + 2 * i);
            observe(hooks, (ScenePlacementEvent){.phase=SCENE_PLACEMENT_DISTANCE_BEGIN,
                .x=point[0], .y=point[1], .z=point[2]});
            distance = target_distance(point[0], point[1], point[2]);
            observe(hooks, (ScenePlacementEvent){.phase=SCENE_PLACEMENT_DISTANCE_END,
                .value=(uint32_t)distance});
            GAME_REF(PlacementEntry, record)->distance = (int16_t)distance;
        }
        native_game_image.page.c4.vars.distance_gate = GAME_REF(PlacementEntry, record)->f14;
        if (((int16_t)native_game_image.page.c4.vars.distance_gate) < 0) {
            int countdown = ((int8_t)GAME_REF(PlacementEntry, record)->f12) - 1;
            GAME_REF(PlacementEntry, record)->f12 = (uint8_t)countdown;
            /* SUBQ/BGE tests the unwrapped signed subtraction: -128 - 1
             * takes the negative path even though its stored byte is +127. */
            if (countdown >= 0) {
                if(hooks->visibility==PLACEMENT_VISIBILITY_CACHED) return;
            } else {
                GAME_REF(PlacementEntry, record)->f12 = native_game_image.page.c4.vars.record_rate;
            }
        }
    }
    GAME_REF(PlacementEntry, record)->f13 = (uint8_t)(GAME_REF(PlacementEntry, record)->f13 - 1);
    native_game_image.page.c4.vars.visit_clock = GAME_REF(PlacementEntry, record)->f13;
    call = (ScenePlacementCall){record, descriptor, routine, GAME_REF(ModelDescriptor, descriptor)->data,
        header, GAME_REF(PlacementEntry, record)->distance, (int16_t)(int8_t)(header >> 8), prior_result};
    native_game_image.page.c4.vars.magnitude = call.distance;
    native_game_image.page.c4.vars.control_stream = GAME_REF(ModelDescriptor, descriptor)->f08;
    native_game_image.page.c4.vars.aux = GAME_REF(ModelDescriptor, descriptor)->f0C;
    native_game_image.page.c4.vars.u59B4.stream_mode = call.kind;
    observe(hooks, (ScenePlacementEvent){.phase=SCENE_PLACEMENT_CALL, .call=&call});
    {
        int32_t result = hooks->consume(hooks->context, &call);
        gaddr base = selected_list();
        int16_t offset = ((int16_t)native_game_image.page.c4.vars.hud_line_index);
        if ((int16_t)result <= 0) result = -1;
        wr_s16(GAME_ADDR(Shape_w0, base, w0) + (gaddr)(int32_t)offset + 20, (int16_t)result);
        observe(hooks, (ScenePlacementEvent){.phase=SCENE_PLACEMENT_RESULT,
            .placement=base, .value=(uint32_t)result, .x=offset});
    }
}

void visit_scene_placements(int alternate, const ScenePlacementHooks *hooks) {
    int32_t negated;
    int16_t comparison;
    native_game_image.page.c4.vars.refresh_alternate = alternate ? 1 : 0;
    native_game_image.page.c4.vars.hud_line_index = ((alternate) ? native_game_image.page.c4.vars.alternate_offset : native_game_image.page.c4.vars.primary_offset);
    native_game_image.page.c4.vars.cell_checks = 0; native_game_image.page.c4.vars.position_valid = 0;
    negated = (int32_t)(0u - ((uint32_t)native_game_image.page.c4.vars.projection_y));
    if (negated > 0x7fff) comparison = 0x7ffe;
    else comparison = (int16_t)((uint16_t)(int16_t)
        rd_s8(GAME_ADDR(Vars_C4, Vars_C4_base, depth_table) + (gaddr)(int32_t)((int16_t)negated >> 7)) << 8);
    native_game_image.page.c4.vars.comparison = comparison;
    observe(hooks, (ScenePlacementEvent){.phase=SCENE_PLACEMENT_SELECT,
        .value=(uint32_t)negated, .x=comparison});
    for (;;) {
        gaddr record = selected_list() + (gaddr)(int32_t)((int16_t)native_game_image.page.c4.vars.hud_line_index);
        uint16_t header = GAME_REF(Shape_w0, record)->w0;
        observe(hooks, (ScenePlacementEvent){.phase=SCENE_PLACEMENT_SCAN,
            .placement=record, .header=header, .x=((int16_t)native_game_image.page.c4.vars.hud_line_index)});
        if (header == 0xffffu) return;
        visit_placement(record, header, hooks);
        native_game_image.page.c4.vars.hud_line_index = (uint16_t)(native_game_image.page.c4.vars.hud_line_index + RECORD_BYTES);
    }
}
