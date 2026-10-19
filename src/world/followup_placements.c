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
static void emit(const FollowupPlacementHooks *h, FollowupPlacementEvent e) {
    if (h->observe) h->observe(h->context, &e);
}
gaddr accumulate_selected_position(int workspace, uint16_t header, int32_t point[3]) {
    int16_t offset = (int16_t)(header & 0xff00u);
    gaddr record = workspace ? WORKSPACE_RECORDS+(gaddr)(int32_t)(offset >> 3)
                            : control_record(header);
    accumulate_record_position(record, header & 15u, &point[0], &point[1], &point[2]);
    return record;
}
static void distance(const FollowupPlacementHooks *h, gaddr cached) {
    FollowupPlacementEvent e = {.phase=FOLLOWUP_DISTANCE_BEGIN,.selected=!cached};
    unsigned i;
    for (i=0;i<3;++i) e.point[i]=GAME_VAR_GET_OFF(s16, Vars_C4, bound_offset_x, 2*i);
    emit(h,e);
    e.value=target_distance((int16_t)e.point[0],(int16_t)e.point[1],(int16_t)e.point[2]);
    e.phase=FOLLOWUP_DISTANCE_END; emit(h,e);
    if (cached) GAME_SET(Shape_w0, cached, w0, (int16_t)e.value);
}
static int32_t dispatch(const FollowupPlacementHooks *h, FollowupPlacementEvent e) {
    e.phase=FOLLOWUP_DISPATCH;
    e.routine=GAME_GET(Shape_w0_l0_l4_l8_lC, e.descriptor, l0); e.parameters=GAME_GET(Shape_w0_l0_l4_l8_lC, e.descriptor, l4);
    GAME_VAR_SET(Vars_C4, control_stream, GAME_GET(Shape_w0_l0_l4_l8_lC, e.descriptor, l8)); GAME_VAR_SET(Vars_C4, aux, GAME_GET(Shape_w0_l0_l4_l8_lC, e.descriptor, lC));
    emit(h,e);
    return h->consume(h->context,&e);
}
static void selected_records(const FollowupPlacementHooks *h) {
    for (;;) {
        gaddr cursor=SELECTED_LIST+(gaddr)(int32_t)GAME_VAR_GET_AS(s16, Vars_C4, hud_line_index);
        int16_t index=GAME_GET_AS(s16, Shape_w0, cursor, w0);
        FollowupPlacementEvent e={.phase=FOLLOWUP_SELECTED_SCAN,.record=cursor,.index=(uint16_t)index};
        int32_t raw_x,raw_z,mx,mz,my;
        uint16_t half;
        unsigned i;
        emit(h,e); if (index <= 0) return;
        GAME_VAR_SET(Vars_C4, stream_mode, index); GAME_VAR_SET(Vars_C4, script_record, (uint16_t)(index*512u));
        e.record=CONTROL_RECORDS+(gaddr)(int32_t)(int16_t)(index*512u);
        raw_x=add32((int32_t)((uint32_t)(uint16_t)(GAME_GET(ControlRecord, e.record, cell_x)-GAME_VAR_GET(Vars_C4, grid_origin_x))<<22),
                    (int32_t)(GAME_GET(ControlRecord, e.record, position_x)&0x3fffffu));
        raw_z=add32((int32_t)((uint32_t)(uint16_t)(GAME_GET(ControlRecord, e.record, cell_z)-GAME_VAR_GET(Vars_C4, grid_origin_z))<<22),
                    (int32_t)(GAME_GET(ControlRecord, e.record, position_z)&0x3fffffu));
        mx=absolute(add32(raw_x>>8,GAME_VAR_GET_AS(s16, Vars_C4, projection_words)))>>12;
        mz=absolute(add32(raw_z>>8,GAME_VAR_GET_AS(s16, Vars_C4, projection_words_04)))>>12;
        /* ADD/BGE uses the mathematical signed sum through N/V. The depth
         * can overflow even though x/z terms are bounded after their shift. */
        { int32_t a=GAME_GET(ControlRecord, e.record, height), b=GAME_VAR_GET(Vars_C4, projection_y);
          my=add32(a,b); if (native_add_sign32(a,b) < 0) my=(int32_t)(0u-(uint32_t)my); my >>= 11; }
        { int16_t maximum=(int16_t)mx;
          if ((int16_t)mz>maximum) maximum=(int16_t)mz;
          if ((int16_t)my>maximum) maximum=(int16_t)my;
          half=(uint16_t)maximum>>1; }
        e.phase=FOLLOWUP_SELECTED_METRICS;
        e.point[0]=raw_x; e.point[2]=raw_z;
        e.terms[0]=mx; e.terms[1]=mz; e.terms[2]=my; e.value=half;
        emit(h,e);
        if (half>0xefu) { GAME_VAR_SET(Vars_C4, error_code, 0x29); fault_hook(); half=0xef; }
        e.header=half;
        e.shift=(uint16_t)(int16_t)GAME_VAR_GET_OFF(s8, Vars_C1, shift_table, (gaddr)(int32_t)(int16_t)half);
        GAME_VAR_SET(Vars_C4, bound_shift, e.shift);
        e.value=shifted(add32(GAME_GET(ControlRecord, e.record, position_y),GAME_VAR_GET_AS(s32, Vars_C4, position_bias)),e.shift);
        GAME_VAR_SET(Vars_C4, position_level, e.value); GAME_VAR_SET(Vars_C4, position_valid, 1);
        e.prior_result=e.value; /* C1CDD0; distance leaves this value intact. */
        e.point[0]=shifted(raw_x,e.shift); e.point[1]=shifted(GAME_GET(ControlRecord, e.record, position_y),e.shift);
        e.point[2]=shifted(raw_z,e.shift);
        for (i=0;i<3;++i) GAME_VAR_SET_OFF(s32, Vars_C4, shadow_offset_x, 4*i, e.point[i]);
        for (i=0;i<3;++i) { e.point[i] >>= 8; GAME_VAR_SET_OFF(s16, Vars_C4, bound_offset_x, 2*i, (int16_t)e.point[i]); }
        e.phase=FOLLOWUP_SELECTED_POINT; emit(h,e); distance(h,0);
        e.selected=1; e.index=GAME_VAR_GET(Vars_C4, stream_mode);
        e.descriptor=0xC22188+(gaddr)(int32_t)(int16_t)(e.index*20u);
        dispatch(h,e);
        GAME_VAR_SET(Vars_C4, hud_line_index, (uint16_t)(GAME_VAR_GET(Vars_C4, hud_line_index)+2));
    }
}
static void alternate_records(const FollowupPlacementHooks *h) {
    GAME_VAR_SET(Vars_C4, hud_line_index, GAME_VAR_GET(Vars_C4, alternate_offset_59B0));
    for (;;) {
        gaddr record=ALTERNATE_LIST+(gaddr)(int32_t)GAME_VAR_GET_AS(s16, Vars_C4, hud_line_index);
        uint16_t header=GAME_GET(PlacementEntry, record, head);
        FollowupPlacementEvent e={.phase=FOLLOWUP_ALTERNATE_SCAN,.record=record,
                                 .header=header,.index=GAME_VAR_GET(Vars_C4, hud_line_index)};
        unsigned i;
        emit(h,e); if (header==0xffffu) return;
        GAME_VAR_SET(Vars_C4, header_byte, (uint8_t)header); GAME_VAR_SET(Vars_C4, bound_shift, header&15u);
        e.descriptor=GAME_GET(PlacementEntry, record, descriptor); e.phase=FOLLOWUP_ALTERNATE_DESCRIPTOR; emit(h,e);
        if (GAME_GET(Shape_w0_l0_l4_l8_lC, e.descriptor, w0)<0 ||
            (GAME_GET(Shape_w0_l0_l4_l8_lC, e.descriptor, l0)==0xC1ED48u && GAME_VAR_GET_AS(s32, Vars_C4, position_bias)<-0x400000)) goto advance;
        for(i=0;i<3;++i) e.point[i]=GAME_GET_OFF(s16, PlacementEntry, record, x, 2*i);
        GAME_VAR_SET(Vars_C4, extra, GAME_GET(PlacementEntry, record, extra)); GAME_VAR_SET(Vars_C4, stream_mode, header>>8); GAME_VAR_SET(Vars_C4, position_valid, 0);
        e.phase=FOLLOWUP_ALTERNATE_POINT; emit(h,e);
        e.transformed=(header&0x50u)!=0;
        e.prior_result=header&15u; /* C1CE62; position/distance preserve it. */
        if (e.transformed) {
            gaddr owner=accumulate_selected_position((header&0x40u)!=0,header,e.point);
            e.value=(int32_t)owner;
        } else {
            for(i=0;i<3;++i) GAME_VAR_SET_OFF(s16, Vars_C4, bound_offset_x, 2*i, (int16_t)e.point[i]);
            for(i=0;i<3;++i) e.point[i]=(int32_t)((uint32_t)e.point[i]<<8);
        }
        for(i=0;i<3;++i) GAME_VAR_SET_OFF(s32, Vars_C4, shadow_offset_x, 4*i, e.point[i]);
        if (e.transformed) for(i=0;i<3;++i) {
            e.point[i] >>= 8; GAME_VAR_SET_OFF(s16, Vars_C4, bound_offset_x, 2*i, (int16_t)e.point[i]);
        }
        e.phase=FOLLOWUP_ALTERNATE_PACKED; emit(h,e);
        e.value=(int32_t)((uint32_t)(int32_t)GAME_GET(PlacementEntry, record, distance)<<(header&15u));
        e.phase=FOLLOWUP_CACHE; emit(h,e);
        if (e.value<0x100) distance(h,record+16);
        else if (e.value<0x400) {
            e.value=GAME_VAR_GET(Vars_C4, stream_skip)&3u; e.phase=FOLLOWUP_REFRESH_PHASE; emit(h,e);
            e.prior_result=e.value; /* C1CF12/C1CF1A. */
            if ((header&0x100u) ? e.value==2 : e.value==0) distance(h,record+16);
        }
        if (!e.transformed) {
            GAME_VAR_SET(Vars_C4, distance_gate, GAME_GET(PlacementEntry, record, f14));
            if (GAME_VAR_GET_AS(s16, Vars_C4, distance_gate)<0) {
                int countdown=GAME_GET_AS(s8, PlacementEntry, record, f12)-1;
                GAME_SET(PlacementEntry, record, f12, (uint8_t)countdown);
                if (countdown>=0) {
                    if(h->visibility==PLACEMENT_VISIBILITY_CACHED) goto advance;
                } else {
                    GAME_SET(PlacementEntry, record, f12, GAME_VAR_GET(Vars_C4, record_rate));
                }
            }
        }
        GAME_SET(PlacementEntry, record, f13, (uint8_t)(GAME_GET(PlacementEntry, record, f13)-1)); GAME_VAR_SET(Vars_C4, visit_clock, GAME_GET(PlacementEntry, record, f13));
        e.value=GAME_GET(PlacementEntry, record, distance); GAME_VAR_SET(Vars_C4, magnitude, (int16_t)e.value);
        GAME_VAR_SET(Vars_C4, script_record, (uint16_t)((header&0xff00u)*2));
        if (GAME_VAR_GET(Vars_C4, script_record)==GAME_VAR_GET_AS(u16, Vars_C4, view_record)) {
            if (!GAME_VAR_GET(Vars_C4, context_select)) e.value=0x7fff;
            GAME_VAR_SET(Vars_C4, player_limit, (int16_t)e.value);
        }
        e.value=dispatch(h,e);
        if ((int16_t)e.value<=0) e.value=-1;
        e.index=GAME_VAR_GET(Vars_C4, hud_line_index); GAME_VAR_SET_OFF(s16, Vars_C4, alternate_list, (gaddr)(int32_t)(int16_t)e.index + 20, (int16_t)e.value);
        e.phase=FOLLOWUP_RESULT; emit(h,e);
advance:
        GAME_VAR_SET(Vars_C4, hud_line_index, (uint16_t)(GAME_VAR_GET(Vars_C4, hud_line_index)+24));
    }
}
static void relative_points(const FollowupPlacementHooks *h) {
    FollowupPlacementEvent e={0};
    uint16_t offset;
    GAME_VAR_SET(Vars_C4, menu_context_saved_select_01, 0); GAME_VAR_SET(Vars_C4, postflight_prefix_gate, 0);
    if (GAME_VAR_GET(Vars_C4, context_select)) return;
    if (GAME_VAR_GET(Vars_C4, gauge_refresh)<=1) {
        e.value=GAME_VAR_GET(Vars_C4, stream_skip); e.phase=FOLLOWUP_CLOCK; emit(h,e);
        if (!(e.value&2u)) GAME_VAR_SET(Vars_C4, postflight_prefix_gate, 1);
        if (e.value&3u) return;
    } else GAME_VAR_SET(Vars_C4, postflight_prefix_gate, 1);
    GAME_VAR_SET(Vars_C4, hud_line_index, 0); e.phase=FOLLOWUP_RELATIVE_BEGIN; emit(h,e);
    for(offset=0;offset<0x2000u;offset+=0x200u) {
        int32_t maximum; unsigned shift=0,i;
        gaddr other=CONTROL_RECORDS+offset;
        gaddr selected=CONTROL_RECORDS+(gaddr)(int32_t)GAME_VAR_GET(Vars_C4, view_record);
        e.phase=FOLLOWUP_RELATIVE_SCAN; e.index=offset; e.header=GAME_VAR_GET_AS(u16, Vars_C4, view_record); emit(h,e);
        if (offset==GAME_VAR_GET_AS(u16, Vars_C4, view_record) || !(GAME_GET(ControlRecord, other, flags)&0x40u)) goto next;
        for(i=0;i<3;++i) { e.point[i]=sub32(GAME_GET_OFF(s32, ControlRecord, other, position_x, 4*i),GAME_GET_OFF(s32, Shape_l14, selected, l14, 4*i)); e.terms[i]=absolute(e.point[i]); }
        maximum=e.terms[0]; if(e.terms[1]>=maximum) maximum=e.terms[1];
        if(e.terms[2]>maximum) maximum=e.terms[2];
        while(maximum>0x7fffff) { shift+=2; maximum >>= 2; }
        for(i=0;i<3;++i) e.point[i]=shifted(e.point[i],shift+8);
        e.value=maximum; e.shift=(uint16_t)shift; e.phase=FOLLOWUP_RELATIVE_POINT; emit(h,e);
        append_list_point((int16_t)e.point[0],(int16_t)e.point[1],(int16_t)e.point[2],shift,(offset>>1)|0x10u);
        e.phase=FOLLOWUP_RELATIVE_STORED; emit(h,e);
next:
        e.phase=FOLLOWUP_RELATIVE_ADVANCE; e.index=offset+0x200u; emit(h,e);
    }
}
void visit_followup_placements(const FollowupPlacementHooks *hooks) {
    GAME_VAR_SET(Vars_C4, cell_checks, 1); GAME_VAR_SET(Vars_C4, header_byte, 4); GAME_VAR_SET(Vars_C4, visit_clock, 0); GAME_VAR_SET(Vars_C4, distance_gate, 0);
    GAME_VAR_SET(Vars_C4, extra, 0); GAME_VAR_SET(Vars_C4, hud_line_index, 0);
    selected_records(hooks); alternate_records(hooks); relative_points(hooks);
}
