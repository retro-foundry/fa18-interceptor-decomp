/* Complete primary/alternate placement traversal, C1CB14-C1CCBA. */
#include "world/scene_placements.h"
#include "game/globals.h"
#include "math/fixed_math.h"
#include "game/shapes.h"
#include "world/placement_records.h"
#include "game/game_vars.h"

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
    return GAME_VAR_GET(Vars_C4, refresh_alternate) ? ALTERNATE_LIST : PRIMARY_LIST;
}
static int32_t scaled_distance(int16_t distance, uint16_t shift) {
    return shift >= 32 ? 0 : (int32_t)((uint32_t)(int32_t)distance << shift);
}

static void visit_placement(gaddr record, uint16_t header,
                            const ScenePlacementHooks *hooks) {
    gaddr descriptor = GAME_GET(PlacementEntry, record, descriptor);
    gaddr routine;
    int16_t point[3];
    unsigned i;
    int32_t cached;
    uint16_t prior_result=header&15u;
    ScenePlacementCall call;
    GAME_VAR_SET(Vars_C4, header_byte, (uint8_t)header);
    GAME_VAR_SET(Vars_C4, bound_shift, header & 15u);
    observe(hooks, (ScenePlacementEvent){.phase=SCENE_PLACEMENT_DESCRIPTOR,
        .placement=record, .descriptor=descriptor, .header=header});
    if (GAME_GET(ModelDescriptor, descriptor, f00w) < 0) return;
    routine = GAME_GET(ModelDescriptor, descriptor, f00l);
    if (routine == 0xC1ED48u && GAME_VAR_GET_AS(s32, Vars_C4, position_bias) < -0x380000) return;
    for (i = 0; i < 3; ++i) {
        point[i] = GAME_GET_OFF(s16, PlacementEntry, record, x, 2 * i);
        GAME_VAR_SET_OFF(s16, Vars_C4, bound_offset_x, 2 * i, point[i]);
    }
    for (i = 0; i < 3; ++i)
        GAME_VAR_SET_OFF(u32, Vars_C4, shadow_offset_x, 4 * i, (uint32_t)(int32_t)point[i] << 8);
    observe(hooks, (ScenePlacementEvent){.phase=SCENE_PLACEMENT_POSITION,
        .placement=record, .x=point[0], .y=point[1], .z=point[2]});
    /* C1ED3C goes straight to descriptor dispatch, bypassing both the cached
     * distance refresh and negative distance/countdown skip gate. */
    if (routine != 0xC1ED3Cu) {
        int refresh;
        cached = scaled_distance(GAME_GET(PlacementEntry, record, distance), header & 15u);
        observe(hooks, (ScenePlacementEvent){.phase=SCENE_PLACEMENT_CACHE,
            .value=(uint32_t)cached});
        refresh = cached < 0x100;
        if (cached >= 0x100 && cached < 0x400) {
            uint16_t clock = GAME_VAR_GET(Vars_C4, stream_skip) & 3u;
            prior_result=clock;
            observe(hooks, (ScenePlacementEvent){.phase=SCENE_PLACEMENT_REFRESH_GATE,
                .header=header, .value=clock});
            refresh = (header & 0x100u) ? clock == 2 : clock == 0;
        }
        if (refresh) {
            int32_t distance;
            /* Reload after the observation: this is the source's MOVEM.W
             * of the shared point, not a cached copy of the list fields. */
            for (i = 0; i < 3; ++i) point[i] = GAME_VAR_GET_OFF(s16, Vars_C4, bound_offset_x, 2 * i);
            observe(hooks, (ScenePlacementEvent){.phase=SCENE_PLACEMENT_DISTANCE_BEGIN,
                .x=point[0], .y=point[1], .z=point[2]});
            distance = target_distance(point[0], point[1], point[2]);
            observe(hooks, (ScenePlacementEvent){.phase=SCENE_PLACEMENT_DISTANCE_END,
                .value=(uint32_t)distance});
            GAME_SET(PlacementEntry, record, distance, (int16_t)distance);
        }
        GAME_VAR_SET(Vars_C4, distance_gate, GAME_GET(PlacementEntry, record, f14));
        if (GAME_VAR_GET_AS(s16, Vars_C4, distance_gate) < 0) {
            int countdown = GAME_GET_AS(s8, PlacementEntry, record, f12) - 1;
            GAME_SET(PlacementEntry, record, f12, (uint8_t)countdown);
            /* SUBQ/BGE tests the unwrapped signed subtraction: -128 - 1
             * takes the negative path even though its stored byte is +127. */
            if (countdown >= 0) {
                if(hooks->visibility==PLACEMENT_VISIBILITY_CACHED) return;
            } else {
                GAME_SET(PlacementEntry, record, f12, GAME_VAR_GET(Vars_C4, record_rate));
            }
        }
    }
    GAME_SET(PlacementEntry, record, f13, (uint8_t)(GAME_GET(PlacementEntry, record, f13) - 1));
    GAME_VAR_SET(Vars_C4, visit_clock, GAME_GET(PlacementEntry, record, f13));
    call = (ScenePlacementCall){record, descriptor, routine, GAME_GET(ModelDescriptor, descriptor, data),
        header, GAME_GET(PlacementEntry, record, distance), (int16_t)(int8_t)(header >> 8), prior_result};
    GAME_VAR_SET(Vars_C4, magnitude, call.distance);
    GAME_VAR_SET(Vars_C4, control_stream, GAME_GET(ModelDescriptor, descriptor, f08));
    GAME_VAR_SET(Vars_C4, aux, GAME_GET(ModelDescriptor, descriptor, f0C));
    GAME_VAR_SET(Vars_C4, stream_mode, call.kind);
    observe(hooks, (ScenePlacementEvent){.phase=SCENE_PLACEMENT_CALL, .call=&call});
    {
        int32_t result = hooks->consume(hooks->context, &call);
        gaddr base = selected_list();
        int16_t offset = GAME_VAR_GET_AS(s16, Vars_C4, hud_line_index);
        if ((int16_t)result <= 0) result = -1;
        GAME_SET_OFF(s16, Shape_w0, base, w0, (gaddr)(int32_t)offset + 20, (int16_t)result);
        observe(hooks, (ScenePlacementEvent){.phase=SCENE_PLACEMENT_RESULT,
            .placement=base, .value=(uint32_t)result, .x=offset});
    }
}

void visit_scene_placements(int alternate, const ScenePlacementHooks *hooks) {
    int32_t negated;
    int16_t comparison;
    GAME_VAR_SET(Vars_C4, refresh_alternate, alternate ? 1 : 0);
    GAME_VAR_SET(Vars_C4, hud_line_index, ((alternate) ? GAME_VAR_GET(Vars_C4, alternate_offset) : GAME_VAR_GET(Vars_C4, primary_offset)));
    GAME_VAR_SET(Vars_C4, cell_checks, 0); GAME_VAR_SET(Vars_C4, position_valid, 0);
    negated = (int32_t)(0u - GAME_VAR_GET_AS(u32, Vars_C4, projection_y));
    if (negated > 0x7fff) comparison = 0x7ffe;
    else comparison = (int16_t)((uint16_t)(int16_t)
        GAME_VAR_GET_OFF(s8, Vars_C4, depth_table, (gaddr)(int32_t)((int16_t)negated >> 7)) << 8);
    GAME_VAR_SET(Vars_C4, comparison, comparison);
    observe(hooks, (ScenePlacementEvent){.phase=SCENE_PLACEMENT_SELECT,
        .value=(uint32_t)negated, .x=comparison});
    for (;;) {
        gaddr record = selected_list() + (gaddr)(int32_t)GAME_VAR_GET_AS(s16, Vars_C4, hud_line_index);
        uint16_t header = GAME_GET(Shape_w0, record, w0);
        observe(hooks, (ScenePlacementEvent){.phase=SCENE_PLACEMENT_SCAN,
            .placement=record, .header=header, .x=GAME_VAR_GET_AS(s16, Vars_C4, hud_line_index)});
        if (header == 0xffffu) return;
        visit_placement(record, header, hooks);
        GAME_VAR_SET(Vars_C4, hud_line_index, (uint16_t)(GAME_VAR_GET(Vars_C4, hud_line_index) + RECORD_BYTES));
    }
}
