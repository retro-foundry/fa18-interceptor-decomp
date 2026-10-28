/* Complete primary/alternate placement traversal, C1CB14-C1CCBA. */
#include "world/scene_placements.h"
#include <string.h>
#include "diagnostics/model_viewer.h"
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

static uint8_t *selected_list(void) {
    return ((native_game_image.refresh_alternate) ? (uint8_t *)((uint8_t *)&native_game_image.alternate_list_at) : (uint8_t *)((uint8_t *)&native_game_image.primary_list));
}
static int32_t scaled_distance(int16_t distance, uint16_t shift) {
    return shift >= 32 ? 0 : (int32_t)((uint32_t)(int32_t)distance << shift);
}

static int viewer_drawn;
static void visit_placement(PlacementEntry *record, uint16_t header, const ScenePlacementHooks *hooks, int viewer) {
    NativeModelViewerSaved saved;
    if(viewer && !native_model_viewer_begin(record,&header,&saved)) return;
    ModelDescriptor *descriptor = placement_model_descriptor(record->descriptor);
    enum PlacementRoutine routine;
    int16_t point[3];
    unsigned i;
    int32_t cached;
    uint16_t prior_result=header&15u;
    ScenePlacementCall call;
    native_game_image.header_byte = (uint8_t)header;
    native_game_image.bound_shift = header & 15u;

    if ((int32_t)descriptor->routine < 0) return;
    routine = descriptor->routine;
    if (routine == PLACEMENT_MODEL_NEAR && ((int32_t)native_game_image.target_point.l[1]) < -0x380000) return;
    for (i = 0; i < 3; ++i) {
        point[i] = (*(GameWord *)((uint8_t *)&((PlacementEntry *)(record))->x + (2 * i)));
        native_game_image.bound_offset_x[i] = point[i];
    }
    for (i = 0; i < 3; ++i)
        native_game_image.shadow_offset[i] = (int32_t)((uint32_t)(int32_t)point[i] << 8);

    /* C1ED3C goes straight to descriptor dispatch, bypassing both the cached
     * distance refresh and negative distance/countdown skip gate. */
    if (routine != PLACEMENT_MODEL_BELOW_CEILING) {
        int refresh;
        cached = scaled_distance(record->distance, header & 15u);

        refresh = cached < 0x100;
        if (cached >= 0x100 && cached < 0x400) {
            uint16_t clock = native_game_image.stream_skip & 3u;
            prior_result=clock;

            refresh = (header & 0x100u) ? clock == 2 : clock == 0;
        }
        if (refresh) {
            int32_t distance;
            /* Reload after the observation: this is the source's MOVEM.W
             * of the shared point, not a cached copy of the list fields. */
            for (i = 0; i < 3; ++i) point[i] = native_game_image.bound_offset_x[i];

            distance = target_distance(point[0], point[1], point[2]);

            record->distance = (int16_t)distance;
        }
        native_game_image.distance_gate = record->previous_gate;
        if (((int16_t)native_game_image.distance_gate) < 0) {
            int countdown = ((int8_t)record->rate_countdown) - 1;
            record->rate_countdown = (uint8_t)countdown;
            /* SUBQ/BGE tests the unwrapped signed subtraction: -128 - 1
             * takes the negative path even though its stored byte is +127. */
            if (countdown >= 0) {
                if(hooks->visibility==PLACEMENT_VISIBILITY_CACHED) return;
            } else {
                record->rate_countdown = native_game_image.record_rate;
            }
        }
    }
    record->visit_counter = (uint8_t)(record->visit_counter - 1);
    native_game_image.visit_clock = record->visit_counter;
    call = (ScenePlacementCall){.routine=routine, .parameters=descriptor->data, .header=header,
        .distance=record->distance, .kind=(int16_t)(int8_t)(header >> 8), .prior_result=prior_result};
    native_game_image.magnitude = call.distance;
    native_game_image.control_stream = descriptor->control_stream;
    native_game_image.aux = descriptor->aux;
    native_game_image.stream_mode = call.kind;

    {
        int32_t result = hooks->consume(hooks->context, &call);
        uint8_t *base = selected_list();
        int16_t offset = ((int16_t)native_game_image.hud_line_index);
        if(viewer) {native_model_viewer_end(&saved);return;}
        if ((int16_t)result <= 0) result = -1;
        *(GameWord *)(base + (int32_t)offset + 20) = (int16_t)result;

    }
}

void visit_scene_placements(int alternate, const ScenePlacementHooks *hooks) {
    int32_t negated;
    viewer_drawn=0;
    int16_t comparison;
    native_game_image.refresh_alternate = alternate ? 1 : 0;
    native_game_image.hud_line_index = ((alternate) ? native_game_image.alternate_offset : native_game_image.primary_offset);
    native_game_image.cell_checks = 0; native_game_image.position_valid = 0;
    negated = (int32_t)(0u - ((uint32_t)native_game_image.projection_y));
    if (negated > 0x7fff) comparison = 0x7ffe;
    else comparison = (int16_t)((uint16_t)(int16_t)
        native_game_image.depth_table[(int32_t)((int16_t)negated >> 7)] << 8);
    native_game_image.comparison = comparison;

    for (;;) {
        PlacementEntry *record = (PlacementEntry *)(selected_list() + (int32_t)((int16_t)native_game_image.hud_line_index));
        uint16_t header = record->head;

        if (header == 0xffffu) return;
        visit_placement(record, header, hooks, 0);
        native_game_image.hud_line_index = (uint16_t)(native_game_image.hud_line_index + RECORD_BYTES);
    }
}

/* The model viewer's placement (diagnostics/model_viewer.c): drawn after the scene's own models and followups, from an entry of its own. */
void visit_viewer_placement(const ScenePlacementHooks *hooks) {
    PlacementEntry entry;
    if(!native_model_viewer_active() || viewer_drawn) return;
    viewer_drawn=1; /* once for each scene frame: the primary placements reset it */
    native_model_viewer_clear();
    memset(&entry,0,sizeof entry);
    entry.visit_counter=2;
    visit_placement(&entry,0,hooks,1);
}
