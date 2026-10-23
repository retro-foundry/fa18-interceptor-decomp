#include "math/integer.h"
/* Complete C1CCBC through C1D0A2; children C1D0A4/C1D0B6. */
#include "world/followup_placements.h"
#include "flight/control_records.h"
#include "math/fixed_math.h"
#include "render/view_transform.h"
#include "game/fault.h"
#include "game/globals.h"
#include "game/records.h"
#include "game/shapes.h"
#include "world/placement_records.h"
#include "game/game_vars.h"
#include "game/game_image.h"
#include "game/stream.h"

enum {
    OFFSET=0xC459AA, SELECTED_LIST=0xC4E98A, ALTERNATE_LIST=0xC4F6CA,
    ALTERNATE_OFFSET=0xC459B0, KIND=0xC459B4, SCALED_KIND=0xC459B6,
    SELECTED_KIND=0xC458DE, MODE=0xC45785, CLOCK=0xC458DA,
    HEADER=0xC4585B, VISIT=0xC458BD, GATE=0xC45ABA,
    EXTRA=0xC45932, POINT=0xC45B30, CONTROL=0xC45A36, AUX=0xC45A3A
};
static int32_t add32(int32_t a, int32_t b) { return (int32_t)((uint32_t)a+(uint32_t)b); }
static int32_t sub32(int32_t a, int32_t b) { return (int32_t)((uint32_t)a-(uint32_t)b); }
static int32_t absolute(int32_t a) { return a < 0 ? (int32_t)(0u-(uint32_t)a) : a; }
static int32_t shifted(int32_t a, unsigned n) {
    n &= 63u; return n >= 32 ? (a < 0 ? -1 : 0) : a >> n;
}
ControlRecord *accumulate_selected_position(int workspace, uint16_t header, int32_t point[3]) {
    int16_t offset = (int16_t)(header & 0xff00u);
    ControlRecord *record = workspace ? (ControlRecord *)(((uint8_t *)&native_game_image.page.c4.vars.u8184.workspace_records) + (int32_t)(offset >> 3))
                            : control_record(header);
    accumulate_record_position(record, header & 15u, &point[0], &point[1], &point[2]);
    return record;
}
static void distance(const FollowupPlacementHooks *h, uint16_t *cached) {
    FollowupPlacementEvent e = {.phase=FOLLOWUP_DISTANCE_BEGIN,.selected=!cached};
    unsigned i;
    for (i=0;i<3;++i) e.point[i]=native_game_image.page.c4.vars.bound_offset_x[i];

    e.value=target_distance((int16_t)e.point[0],(int16_t)e.point[1],(int16_t)e.point[2]);
    e.phase=FOLLOWUP_DISTANCE_END;
    if (cached) *cached = (uint16_t)(int16_t)e.value;
}
static int32_t dispatch(const FollowupPlacementHooks *h, FollowupPlacementEvent e) {
    e.phase=FOLLOWUP_DISPATCH;
    const GameLong *descriptor = (const GameLong *)e.descriptor;
    e.routine=descriptor[0]; e.parameters=((uint8_t *)(uintptr_t)(descriptor[1]));
    native_game_image.page.c4.vars.control_stream = ((uint8_t *)(uintptr_t)(descriptor[2])); native_game_image.page.c4.vars.aux = ((uint8_t *)(uintptr_t)(descriptor[3]));

    return h->consume(h->context,&e);
}
static void selected_records(const FollowupPlacementHooks *h) {
    for (;;) {
        ControlRecord *cursor = (ControlRecord *)(((uint8_t *)&native_game_image.page.c4.vars.selected_list) + (int32_t)((int16_t)native_game_image.page.c4.vars.hud_line_index));
        int16_t index=(int16_t)cursor->u00.s00.u00.head;
        FollowupPlacementEvent e={.phase=FOLLOWUP_SELECTED_SCAN,.record= cursor,.index=(uint16_t)index};
        int32_t raw_x,raw_z,mx,mz,my;
        uint16_t half;
        unsigned i;
if (index <= 0) return;
        native_game_image.page.c4.vars.u59B4.stream_mode = index; native_game_image.page.c4.vars.script_record = (uint16_t)(index*512u);
        e.record= control_record_at((int32_t)(int16_t)(index*512u));
        raw_x=add32((int32_t)((uint32_t)(uint16_t)(e.record->u04.s04.u06.s06.u06.cell_x-native_game_image.page.c4.vars.grid_origin_x)<<22),
                    (int32_t)(e.record->u14.position_x&0x3fffffu));
        raw_z=add32((int32_t)((uint32_t)(uint16_t)(e.record->u04.s04.u06.s06.u08.cell_z-native_game_image.page.c4.vars.grid_origin_z)<<22),
                    (int32_t)(e.record->position_z&0x3fffffu));
        mx=absolute(add32(raw_x>>8,((int16_t)native_game_image.page.c4.vars.projection_words)))>>12;
        mz=absolute(add32(raw_z>>8,((int16_t)native_game_image.page.c4.vars.projection_words_04)))>>12;
        /* ADD/BGE uses the mathematical signed sum through N/V. The depth
         * can overflow even though x/z terms are bounded after their shift. */
        { int32_t a=e.record->height, b=native_game_image.page.c4.vars.projection_y;
          my=add32(a,b); if (native_add_sign32(a,b) < 0) my=(int32_t)(0u-(uint32_t)my); my >>= 11; }
        { int16_t maximum=(int16_t)mx;
          if ((int16_t)mz>maximum) maximum=(int16_t)mz;
          if ((int16_t)my>maximum) maximum=(int16_t)my;
          half=(uint16_t)maximum>>1; }
        e.phase=FOLLOWUP_SELECTED_METRICS;
        e.point[0]=raw_x; e.point[2]=raw_z;
        e.terms[0]=mx; e.terms[1]=mz; e.terms[2]=my; e.value=half;

        if (half>0xefu) { native_game_image.page.c4.vars.error_code = 0x29; fault_hook(); half=0xef; }
        e.header=half;
        e.shift=(uint16_t)(int16_t)native_game_image.page.c1.vars.shift_table[half];
        native_game_image.page.c4.vars.bound_shift = e.shift;
        e.value=shifted(add32(e.record->position_y,((int32_t)native_game_image.page.c4.vars.u5A66.position_bias)),e.shift);
        native_game_image.page.c4.vars.position_level = e.value; native_game_image.page.c4.vars.position_valid = 1;
        e.prior_result=e.value; /* C1CDD0; distance leaves this value intact. */
        e.point[0]=shifted(raw_x,e.shift); e.point[1]=shifted(e.record->position_y,e.shift);
        e.point[2]=shifted(raw_z,e.shift);
        for (i=0;i<3;++i) native_game_image.page.c4.vars.shadow_offset[i] = e.point[i];
        for (i=0;i<3;++i) { e.point[i] >>= 8; native_game_image.page.c4.vars.bound_offset_x[i] = (int16_t)e.point[i]; }
        e.phase=FOLLOWUP_SELECTED_POINT; distance(h,0);
        e.selected=1; e.index=native_game_image.page.c4.vars.u59B4.stream_mode;
        e.descriptor=(((uint8_t *)&native_game_image.page.c2.vars.scene_pointers)+(uint32_t)(int32_t)(int16_t)(e.index*20u));
        dispatch(h,e);
        native_game_image.page.c4.vars.hud_line_index = (uint16_t)(native_game_image.page.c4.vars.hud_line_index+2);
    }
}
static void alternate_records(const FollowupPlacementHooks *h) {
    native_game_image.page.c4.vars.hud_line_index = native_game_image.page.c4.vars.alternate_offset_59B0;
    for (;;) {
        ControlRecord *record = (ControlRecord *)(((uint8_t *)&native_game_image.page.c4.vars.alternate_list) + (int32_t)((int16_t)native_game_image.page.c4.vars.hud_line_index));
        uint16_t header=((PlacementEntry *)record)->head;
        FollowupPlacementEvent e={.phase=FOLLOWUP_ALTERNATE_SCAN,.record= record,
                                 .header=header,.index=native_game_image.page.c4.vars.hud_line_index};
        unsigned i;
if (header==0xffffu) return;
        native_game_image.page.c4.vars.header_byte = (uint8_t)header; native_game_image.page.c4.vars.bound_shift = header&15u;
        e.descriptor=((uint8_t *)(uintptr_t)(((PlacementEntry *)record)->u02.descriptor)); e.phase=FOLLOWUP_ALTERNATE_DESCRIPTOR;
        const GameWord *alternate_ref = (const GameWord *)e.descriptor;
        if (*alternate_ref<0 ||
            (*(const GameLong *)alternate_ref==0xC1ED48u && ((int32_t)native_game_image.page.c4.vars.u5A66.position_bias)<-0x400000)) goto advance;
        for(i=0;i<3;++i) e.point[i]=(*(GameWord *)((uint8_t *)&((PlacementEntry *)record)->x + (2*i)));
        native_game_image.page.c4.vars.extra = ((PlacementEntry *)record)->u0C.extra; native_game_image.page.c4.vars.u59B4.stream_mode = header>>8; native_game_image.page.c4.vars.position_valid = 0;
        e.phase=FOLLOWUP_ALTERNATE_POINT;
        e.transformed=(header&0x50u)!=0;
        e.prior_result=header&15u; /* C1CE62; position/distance preserve it. */
        if (e.transformed) {
            ControlRecord *owner=accumulate_selected_position((header&0x40u)!=0,header,e.point);
            e.value=(int32_t)(uint32_t)(uintptr_t)(owner);
        } else {
            for(i=0;i<3;++i) native_game_image.page.c4.vars.bound_offset_x[i] = (int16_t)e.point[i];
            for(i=0;i<3;++i) e.point[i]=(int32_t)((uint32_t)e.point[i]<<8);
        }
        for(i=0;i<3;++i) native_game_image.page.c4.vars.shadow_offset[i] = e.point[i];
        if (e.transformed) for(i=0;i<3;++i) {
            e.point[i] >>= 8; native_game_image.page.c4.vars.bound_offset_x[i] = (int16_t)e.point[i];
        }
        e.phase=FOLLOWUP_ALTERNATE_PACKED;
        e.value=(int32_t)((uint32_t)(int32_t)((PlacementEntry *)record)->distance<<(header&15u));
        e.phase=FOLLOWUP_CACHE;
        if (e.value<0x100) distance(h,(uint16_t *)((uint8_t *)record+16));
        else if (e.value<0x400) {
            e.value=native_game_image.page.c4.vars.u58DA.stream_skip&3u; e.phase=FOLLOWUP_REFRESH_PHASE;
            e.prior_result=e.value; /* C1CF12/C1CF1A. */
            if ((header&0x100u) ? e.value==2 : e.value==0) distance(h,(uint16_t *)((uint8_t *)record+16));
        }
        if (!e.transformed) {
            native_game_image.page.c4.vars.distance_gate = ((PlacementEntry *)record)->f14;
            if (((int16_t)native_game_image.page.c4.vars.distance_gate)<0) {
                int countdown=((int8_t)((PlacementEntry *)record)->f12)-1;
                ((PlacementEntry *)record)->f12 = (uint8_t)countdown;
                if (countdown>=0) {
                    if(h->visibility==PLACEMENT_VISIBILITY_CACHED) goto advance;
                } else {
                    ((PlacementEntry *)record)->f12 = native_game_image.page.c4.vars.record_rate;
                }
            }
        }
        ((PlacementEntry *)record)->f13 = (uint8_t)(((PlacementEntry *)record)->f13-1); native_game_image.page.c4.vars.visit_clock = ((PlacementEntry *)record)->f13;
        e.value=((PlacementEntry *)record)->distance; native_game_image.page.c4.vars.magnitude = (int16_t)e.value;
        native_game_image.page.c4.vars.script_record = (uint16_t)((header&0xff00u)*2);
        if (native_game_image.page.c4.vars.script_record==((uint16_t)native_game_image.page.c4.vars.view_record)) {
            if (!native_game_image.page.c4.vars.context_select) e.value=0x7fff;
            native_game_image.page.c4.vars.player_limit = (int16_t)e.value;
        }
        e.value=dispatch(h,e);
        if ((int16_t)e.value<=0) e.value=-1;
        e.index=native_game_image.page.c4.vars.hud_line_index; (*(int16_t *)((uint8_t *)&native_game_image.page.c4.vars.alternate_list + (int32_t)(int16_t)e.index + 20)) = (int16_t)e.value;
        e.phase=FOLLOWUP_RESULT;
advance:
        native_game_image.page.c4.vars.hud_line_index = (uint16_t)(native_game_image.page.c4.vars.hud_line_index+24);
    }
}
static void relative_points(const FollowupPlacementHooks *h) {
    FollowupPlacementEvent e={0};
    uint16_t offset;
    native_game_image.page.c4.vars.menu_context_saved_select_01 = 0; native_game_image.page.c4.vars.postflight_prefix_gate = 0;
    if (native_game_image.page.c4.vars.context_select) return;
    if (native_game_image.page.c4.vars.gauge_refresh<=1) {
        e.value=native_game_image.page.c4.vars.u58DA.stream_skip; e.phase=FOLLOWUP_CLOCK;
        if (!(e.value&2u)) native_game_image.page.c4.vars.postflight_prefix_gate = 1;
        if (e.value&3u) return;
    } else native_game_image.page.c4.vars.postflight_prefix_gate = 1;
    native_game_image.page.c4.vars.hud_line_index = 0; e.phase=FOLLOWUP_RELATIVE_BEGIN;
    for(offset=0;offset<0x2000u;offset+=0x200u) {
        int32_t maximum; unsigned shift=0,i;
        ControlRecord *other = control_record_at((int32_t)(offset));
        const ControlRecord *selected=viewed_control_record();
        e.phase=FOLLOWUP_RELATIVE_SCAN; e.index=offset; e.header=((uint16_t)native_game_image.page.c4.vars.view_record);
        if (offset==((uint16_t)native_game_image.page.c4.vars.view_record) || !(other->u00.s00.u00.s00.flags&0x40u)) goto next;
        for(i=0;i<3;++i) { e.point[i]=sub32(other->position[i],selected->position[i]); e.terms[i]=absolute(e.point[i]); }
        maximum=e.terms[0]; if(e.terms[1]>=maximum) maximum=e.terms[1];
        if(e.terms[2]>maximum) maximum=e.terms[2];
        while(maximum>0x7fffff) { shift+=2; maximum >>= 2; }
        for(i=0;i<3;++i) e.point[i]=shifted(e.point[i],shift+8);
        e.value=maximum; e.shift=(uint16_t)shift; e.phase=FOLLOWUP_RELATIVE_POINT;
        append_list_point((int16_t)e.point[0],(int16_t)e.point[1],(int16_t)e.point[2],shift,(offset>>1)|0x10u);
        e.phase=FOLLOWUP_RELATIVE_STORED;
next:
        e.phase=FOLLOWUP_RELATIVE_ADVANCE; e.index=offset+0x200u;
    }
}
void visit_followup_placements(const FollowupPlacementHooks *hooks) {
    native_game_image.page.c4.vars.cell_checks = 1; native_game_image.page.c4.vars.header_byte = 4; native_game_image.page.c4.vars.visit_clock = 0; native_game_image.page.c4.vars.distance_gate = 0;
    native_game_image.page.c4.vars.extra = 0; native_game_image.page.c4.vars.hud_line_index = 0;
    selected_records(hooks); alternate_records(hooks); relative_points(hooks);
}
