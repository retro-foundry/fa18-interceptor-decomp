/* Complete flight-record actions: C230E8..C23A24 and C257EC..C25862.
 * Shared exits are named state operations; all consumers remain original. */
#include "flight/flight_record_actions.h"
#include "game/globals.h"
#include "flight/frame_layouts.h"
#include "game/records.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include <stdlib.h>
#include "game/game_image.h"
#include "game/stream.h"
static void initialized(const FlightActionHooks *h,ControlRecord *record) {
    if(h && h->initialized) h->initialized(h->context,record);
}
static FlightActionState consume(const FlightActionHooks *h,enum FlightActionChild child) {
    if(h && h->consume) return h->consume(h->context,child);
    abort();
}
static FlightActionState consume_input(const FlightActionHooks *h,enum FlightActionChild child,FlightActionState w) {
    if(h && h->consume_values) return h->consume_values(h->context,child,w);
    return consume(h,child);
}
static uint32_t word_half(uint32_t old,uint16_t v) { return (old&0xffff0000u)|v; }
static uint32_t byte_half(uint32_t old,uint8_t v) { return (old&0xffffff00u)|v; }
static uint32_t extended_word(uint32_t v) { return (uint32_t)(int32_t)(int16_t)v; }
static uint32_t asr(uint32_t v,unsigned count) { count&=63u; return (uint32_t)((int32_t)v>>(count<32?count:31)); }
static uint32_t swapped(uint32_t v) { return (v<<16)|(v>>16); }
static void byte(const FlightActionHooks *h,uint8_t *a,uint8_t v) { *a = v; }
static int test_byte(const FlightActionHooks *h,const uint8_t *a) { return *a!=0; }
static uint8_t bit_change(const FlightActionHooks *h,uint8_t *a,unsigned bit,int set) {
    uint8_t old=*a; *a=(uint8_t)(set?(uint8_t)(old|(1u<<bit)):(uint8_t)(old&~(1u<<bit)));
return old;
}
static void increment_word(const FlightActionHooks *h,uint16_t *a) { *a = (uint16_t)(*a+1); }
static void copy_record(FlightActionState *w,const FlightActionHooks *h) {
    uint32_t last=0; unsigned i;
    for(i=0;i<41;++i) { last=((LongTable *)w->source)->l[i]; (*(GameLong *)(((uint8_t *)w->record) + (4*i)) = (last)); }
    w->coefficients=(uint8_t *)w->source+164; w->copy=(uint8_t *)w->record+164; w->primary=0xffff;

}
int select_flight_record_action(FlightActionState w,int allow_release,const FlightActionHooks *h) {
    uint8_t code;
    if(native_game_image.context_record) goto no_action;
    w.source=player_record(); w.primary=byte_half(w.primary,(uint8_t)(w.source->command_flags));
    if(allow_release) w.selector=byte_half(w.selector,(uint8_t)(w.primary));
    w.primary=byte_half(w.primary,w.primary&15); code=(uint8_t)w.primary;
    if(allow_release) {
        
        if((int8_t)code>=14) { w.selector=byte_half(w.selector,w.selector&0xf0); byte(h,((uint8_t *)w.source+124),(uint8_t)w.selector); consume_input(h,FA_RELEASE_ACTION,w); goto action_done; }
    }
    
    if(code==9 && !native_game_image.context_select) { consume_input(h,FA_ACTION_SOUND,w); goto no_action; }
    
    if(code==1) { native_game_image.selection_active_02 = 0x3f; native_game_image.selection_active_01 = 0x78; native_game_image.fire_record_pending_01 = (uint8_t)(255); goto no_action; }
    if(code!=3) goto no_action;
    consume_input(h,FA_MANOEUVRE_ACTION,w);
action_done:
    w.primary=1; return 1;
no_action:
    w.primary=0; return 0;
}
void queue_flight_record_action_sound(const FlightActionHooks *h) {
consume(h,FA_SOUND_MESSAGE);
}
static void play_flight_record_stream(FlightActionState w,const FlightActionHooks *h) {
    ControlRecord *saved_record; uint8_t old;
    if((native_game_image.post_input_event != 0) || !((((uint8_t)(w.record->f02w >> 8)) & (1u << 0)) != 0)) return;
    if(native_game_image.mode_select!=2) goto choose_stream;
    if(!native_game_image.text_always) return;
    old=(uint8_t)(player_record()->f02w >> 8); player_record()->f02w &= (uint16_t)~(1u<<11); if(!(old&8)) goto choose_stream;
    saved_record = w.record; w.record->head = 0; w=consume_input(h,FA_RESET_STREAM_RECORD,w);
w.record= saved_record; w.record->f02w |= (uint16_t)((uint16_t)(uint8_t)((uint8_t)(1u << 0)) << 8); w.record->throttle_level = 0x60; w=consume_input(h,FA_BEGIN_STREAM,w);
    w.stream=((uint8_t *)(uintptr_t)(native_game_image.maneuver_streams)); w.primary=byte_half(w.primary,(uint8_t)(native_game_image.player_phase_01)); w.primary=word_half(w.primary,(uint16_t)(int16_t)(int8_t)w.primary); w.primary=word_half(w.primary,(uint16_t)(w.primary<<(3))); goto read_stream;
choose_stream:
    w.stream=((uint8_t *)(uintptr_t)(native_game_image.maneuver_streams)); w.primary=byte_half(w.primary,(uint8_t)(native_game_image.player_phase_01)); w.primary=word_half(w.primary,(uint16_t)(int16_t)(int8_t)w.primary); w.primary=word_half(w.primary,(uint16_t)(w.primary<<(3)));
    if((int16_t)w.primary>0) goto read_stream;
    if(native_game_image.mode_select!=2) goto read_stream;
    w.record->throttle_level = 0x60; native_game_image.fire_state = (uint8_t)(0xfe); w.primary=(uint32_t)((*(GameLong *)((uint8_t *)&((Shape_b0_l0_l4 *)w.stream)->l4 + ((uint32_t)(int32_t)(int16_t)w.primary))));
    if(!w.primary) return; if((int32_t)w.primary<0) goto stream_end;
    if(((int16_t)native_game_image.menu_return_word)>20) goto stream_end; goto read_command;
read_stream:
    w.primary=(uint32_t)((*(GameLong *)((uint8_t *)&((Shape_b0_l0_l4 *)w.stream)->l4 + ((uint32_t)(int32_t)(int16_t)w.primary)))); if(!w.primary) return; if((int32_t)w.primary<0) goto negative_stream;
read_command:
    w.stream=((uint8_t *)(uintptr_t)(w.primary)); w.stream=(*(GamePointer *)w.stream); w.stream+=2; w.coefficients=((uint8_t *)(uintptr_t)(((uint8_t *)&native_game_image.menu_return_word)));
    w.stream+=(int32_t)(*(GameWord *)w.coefficients); w.primary=byte_half(w.primary,(uint8_t)(*w.stream)); if((int8_t)w.primary<0) goto stream_end;
    w.record->f02w &= (uint16_t)(0x00FFu | ((uint16_t)(uint8_t)((uint8_t)~(1u << 3)) << 8)); w.record->controls = (uint8_t)w.primary; increment_word(h,((uint16_t *)w.coefficients)); 
    if((*(GameWord *)w.coefficients)<0x1fd) return; w.primary=word_half(w.primary,29); consume_input(h,FA_STREAM_LIMIT_MESSAGE,w); w.record->f02w &= (uint16_t)(0x00FFu | ((uint16_t)(uint8_t)((uint8_t)~(1u << 0)) << 8)); return;
negative_stream:
    if(!native_game_image.menu_return_word) { w.record->f02w &= (uint16_t)(0x00FFu | ((uint16_t)(uint8_t)((uint8_t)~(1u << 3)) << 8)); w.record->kind = (uint8_t)w.primary; native_game_image.menu_return_word = 1; return; }
    if((w.record->kind != 0)) return; w.record->controls = w.record->controls&0xc3;
stream_end:
    if(native_game_image.mode_select==2) goto begin_next;
    old=(uint8_t)(w.record->f02w>>8); w.record->f02w &= (uint16_t)~(1u<<11); if(old&8) goto begin_next;
    { uint8_t pending=native_game_image.command_status_byte; if((int8_t)pending<0) return; }
    native_game_image.command_status_byte = (uint8_t)(255); w.primary=byte_half(w.primary,(uint8_t)(native_game_image.player_phase_01)); w.primary=byte_half(w.primary,(uint8_t)(w.primary+1)); 
    if((int8_t)w.primary>7) w.primary=byte_half(w.primary,1); w.primary=word_half(w.primary,(uint16_t)(int16_t)(int8_t)w.primary); w.primary=word_half(w.primary,(uint16_t)(w.primary<<(3)));
    w.copy=((uint8_t *)(uintptr_t)(((uint8_t *)native_game_image.maneuver_messages))); w.primary=word_half(w.primary,(uint16_t)(((uint16_t)*(GameWord *)(((uint8_t *)w.copy) + ((uint32_t)(int32_t)(int16_t)w.primary))))); consume_input(h,FA_STREAM_END_MESSAGE,w); return;
begin_next:
    native_game_image.command_status_byte = 0; 
    if(((int8_t)native_game_image.player_phase_01)>=7) {
        saved_record = w.record; w.record->head = 0; w=consume_input(h,FA_RESET_NEXT_RECORD,w);
w.record= saved_record; w.record->f02w |= (uint16_t)((uint16_t)(uint8_t)((uint8_t)(1u << 0)) << 8); w.record->throttle_level = 0x60;
    }
    w=consume_input(h,FA_NEXT_STREAM,w); goto choose_stream;
}
void advance_flight_record_stream(FlightActionState w,const FlightActionHooks *h) {
    
    if(native_game_image.mode_select==125 && !((((uint8_t)(w.record->f02w >> 8)) & (1u << 0)) != 0)) {
        w.record->kind = 0; if(!(native_game_image.control[0].speed != 0)) return; w.record->f02w |= (uint16_t)((uint16_t)(uint8_t)((uint8_t)(1u << 0)) << 8); native_game_image.menu_return_word = 0;
    }
    play_flight_record_stream(w,h);
}
void advance_flight_record_control(FlightActionState w,const FlightActionHooks *h) {
    uint8_t saved_class,code,old;
    w.primary=word_half(w.primary,(uint16_t)(w.record->pitch_rate)); w.selector=word_half(w.selector,(uint16_t)(w.primary)); w.selector=word_half(w.selector,(uint16_t)((int16_t)w.selector>>(3))); w.primary=word_half(w.primary,(uint16_t)(w.primary+(uint16_t)(w.selector))); w.primary=word_half(w.primary,(uint16_t)(w.primary+(uint16_t)(native_game_image.load_trim))); w.primary=word_half(w.primary,(uint16_t)((int16_t)w.primary>>(3)));
    if((int16_t)w.primary<0) { w.primary=word_half(w.primary,(uint16_t)(0u-w.primary)); }
    
    if((int16_t)w.primary>=78) { if(!test_byte(h,&native_game_image.magnitude_alert_latch)) { byte(h,&native_game_image.magnitude_alert_latch,1); w.primary=8; w=consume_input(h,FA_MAGNITUDE_ALERT,w); } }
    else byte(h,&native_game_image.magnitude_alert_latch,0);
    
    if(native_game_image.mode_select==125) {
        old=(uint8_t)(w.record->f02w>>8); w.record->f02w &= (uint16_t)~(1u<<11);
        if(old&8) {
            w.primary=byte_half(w.primary,(uint8_t)(native_game_image.player_phase_01)); 
            if(native_game_image.command_status_byte!=255) { w.primary=byte_half(w.primary,(uint8_t)(w.primary+1)); if((int8_t)w.primary>7) w.primary=byte_half(w.primary,1); }
            native_game_image.player_phase_01 = (uint8_t)((uint8_t)w.primary); w.primary=byte_half(w.primary,(uint8_t)(w.primary+1)); if((int8_t)w.primary>7) w.primary=byte_half(w.primary,1);
            w.primary=word_half(w.primary,(uint16_t)(int16_t)(int8_t)w.primary); w.primary=word_half(w.primary,(uint16_t)(w.primary<<(3))); w.copy=((uint8_t *)(uintptr_t)(((uint8_t *)native_game_image.maneuver_messages))); w.primary=word_half(w.primary,(uint16_t)(((uint16_t)*(GameWord *)(((uint8_t *)w.copy) + ((uint32_t)(int32_t)(int16_t)w.primary))))); w=consume_input(h,FA_CLONE_MESSAGE,w);
            native_game_image.command_status_byte = (uint8_t)(0xfe); saved_class=w.record->weapon_state; w.selector=byte_half(w.selector,(uint8_t)(saved_class)); copy_record(&w,h); w.record->weapon_state = saved_class;
            w.record->record_index = 0; w.record->object_type = 17; w.record->f02w &= (uint16_t)(0x00FFu | ((uint16_t)(uint8_t)((uint8_t)~(1u << 0)) << 8)); w.record->kind = 0; w.record->controls = 0;
            w.x=9; w.y=1; w.z=word_half(w.z,(uint16_t)(0xff9f)); w=consume_input(h,FA_CLONE_PROJECTION,w);
            w.record->position[0] = w.primary; w.record->position[1] = w.selector; w.record->position[2] = w.detail;
            w.x=(uint32_t)(w.primary); w.y=(uint32_t)(w.detail); w.x=asr(w.x,8); w.y=asr(w.y,8);
            w.x=word_half(w.x,w.x&0x3fff); w.y=word_half(w.y,w.y&0x3fff);
            w.primary=swapped(w.primary); w.detail=swapped(w.detail); w.primary=word_half(w.primary,(uint16_t)((int16_t)w.primary>>(6))); w.detail=word_half(w.detail,(uint16_t)((int16_t)w.detail>>(6)));
            w.record->cell_x = (uint16_t)w.primary; w.record->cell_z = (uint16_t)w.detail; w.record->x_fraction = (uint16_t)w.x; w.record->z_fraction = (uint16_t)w.y;
            w.selector=asr(w.selector,8); w.record->height = w.selector; native_game_image.update_mask = (uint8_t)(255);
            initialized(h,w.record);
        }
    }
    code=native_game_image.command_status_byte_02; if((int8_t)code<0) return;
    if(native_game_image.post_input_event) return;
    /* C2334E BNE and C23350 BEQ consume the same TST result. The sealed
     * entry always takes the latter here. The append arm is separately kept
     * above and proved as an internal segment, without fabricating an entry. */
    play_flight_record_stream(w,h);
}
void select_next_flight_record_stream(FlightActionState w,const FlightActionHooks *h) {
    w.primary=byte_half(w.primary,(uint8_t)(native_game_image.player_phase_01)); w.primary=byte_half(w.primary,(uint8_t)(w.primary+1)); if((int8_t)w.primary>7) w.primary=byte_half(w.primary,1);
    native_game_image.player_phase_01 = (uint8_t)((uint8_t)w.primary); native_game_image.track_started = 0; native_game_image.menu_return_word = 0; w.record->controls = 0;
    w.primary=byte_half(w.primary,(uint8_t)(native_game_image.player_phase_01)); if((int8_t)w.primary<=0) w.primary=1; w.primary=word_half(w.primary,(uint16_t)(int16_t)(int8_t)w.primary); w.selector=word_half(w.selector,(uint16_t)(w.primary));
    w.primary=word_half(w.primary,(uint16_t)(native_game_image.stream_mode)); 
    if((uint16_t)w.primary==native_game_image.target_record) { w.primary=word_half(w.primary,(uint16_t)(w.primary<<(3))); w.copy=((uint8_t *)(uintptr_t)(native_game_image.maneuver_streams)); w.copy+=(int32_t)(int16_t)w.primary; w.primary=(uint32_t)(((uint32_t)((ControlRecord *)w.copy)->head << 16) | ((ControlRecord *)w.copy)->f02w); native_game_image.view_side = (uint8_t)((uint8_t)w.primary); }
    
    if(native_game_image.mode_select==2 && (native_game_image.context_select != 0)) {
        w.primary=word_half(w.primary,(uint16_t)w.primary>>8); w.primary=byte_half(w.primary,w.primary&255);
        if((int8_t)w.primary<=0) w.primary=(uint32_t)(0xffffffffu); native_game_image.context_select = (uint8_t)((uint8_t)w.primary);
    }
    native_game_image.update_mask = (uint8_t)(255); 
    if((uint8_t)w.selector==4) { if(w.record->position[1]<=0x100000) { w.primary=word_half(w.primary,53); goto message; } }
    w.copy=((uint8_t *)(uintptr_t)(((uint8_t *)native_game_image.maneuver_messages))); w.selector=word_half(w.selector,(uint16_t)(w.selector<<(3))); w.primary=word_half(w.primary,(uint16_t)(((uint16_t)*(GameWord *)((uint8_t *)&(*(uint16_t *)((uint8_t *)&((Shape_w0_l0_w2_and_4_more_1cff93 *)w.copy)->l0 + 2)) + ((uint32_t)(int32_t)(int16_t)w.selector)))));
message:
    consume_input(h,FA_NEXT_MESSAGE,w);
}
void apply_flight_record_action_motion(FlightActionState w,const FlightActionHooks *h) {
    uint32_t last;
    w.coefficients=((uint8_t *)(uintptr_t)(((uint8_t *)native_game_image.model_descriptors))); w.coefficients+=(int32_t)(int16_t)w.primary; w.copy=((uint8_t *)(uintptr_t)(((uint8_t *)&native_game_image.model_descriptors[16])));
    w.x=word_half(w.x,(uint16_t)(native_game_image.stream_mode)); w.x=word_half(w.x,(uint16_t)(w.x+(uint16_t)(w.x))); w.x=word_half(w.x,(uint16_t)(w.x+(uint16_t)(w.x))); w.y=word_half(w.y,(uint16_t)(w.x)); w.x=word_half(w.x,(uint16_t)(w.x+(uint16_t)(w.x))); w.x=word_half(w.x,(uint16_t)(w.x+(uint16_t)(w.x))); w.x=word_half(w.x,(uint16_t)(w.x+(uint16_t)(w.y)));
    w.copy+=(int32_t)(int16_t)w.x;
    w.detail=*(GameLong *)w.coefficients; w.x=*(GameLong *)(w.coefficients + 4); w.y=*(GameLong *)(w.coefficients + 8); w.z=*(GameLong *)(w.coefficients + 12); w.product_a=*(GameLong *)(w.coefficients + 16);

    *(GameLong *)w.copy = w.detail; *(GameLong *)(w.copy + 4) = w.x; *(GameLong *)(w.copy + 8) = w.y; *(GameLong *)(w.copy + 12) = w.z; *(GameLong *)(w.copy + 16) = w.product_a;
    w.record->pitch_rate = 0; w.record->yaw_rate = 0; w.record->roll_rate = 0; w.record->control_flags = 0; w.record->f02w &= (uint16_t)(0xFF00u | (uint8_t)((uint8_t)~(1u << 2)));
    w.selector=byte_half(w.selector,(uint8_t)(w.record->object_type)); w.selector=byte_half(w.selector,w.selector&0xf0); 
    if((uint8_t)w.selector==48) { w.coefficients=((uint8_t *)(uintptr_t)(((uint8_t *)native_game_image.spawn_points_type_3x))); w.primary=0; if(w.record->object_type!=48) w.primary=1; }
    else {
        w.selector=byte_half(w.selector,(uint8_t)(w.source->stores)); w.detail=byte_half(w.detail,(uint8_t)(w.selector)); w.primary=byte_half(w.primary,(uint8_t)(w.source->weapon_state)); w.primary=byte_half(w.primary,w.primary&0xf0); 
        if((uint8_t)w.primary!=48) {
            w.selector=byte_half(w.selector,w.selector&0xf0); w.detail=byte_half(w.detail,w.detail&15);
            w.selector=byte_half(w.selector,(uint8_t)(w.selector-16)); w.primary=byte_half(w.primary,(uint8_t)(w.selector)); w.primary=byte_half(w.primary,(uint8_t)w.primary>>4);
        } else {
            w.selector=byte_half(w.selector,w.selector&15); w.detail=byte_half(w.detail,w.detail&0xf0);
            w.selector=byte_half(w.selector,(uint8_t)(w.selector-1)); w.primary=byte_half(w.primary,(uint8_t)(w.selector)); w.primary=byte_half(w.primary,(uint8_t)(w.primary+2));
        }
        w.selector=byte_half(w.selector,w.selector|w.detail); byte(h,((uint8_t *)w.source+95),(uint8_t)w.selector); native_game_image.stores_redraws = 3; native_game_image.weapon_redraws = 3;
        w.coefficients=(w.source->object_type==16)?(uint8_t *)&native_game_image.station_points_type_10[0]:(uint8_t *)&native_game_image.station_points_player[0];
    }
    w.primary=word_half(w.primary,(uint16_t)(int16_t)(int8_t)w.primary); w.primary=word_half(w.primary,(uint16_t)(w.primary+(uint16_t)(w.primary))); w.selector=word_half(w.selector,(uint16_t)(w.primary)); w.selector=word_half(w.selector,(uint16_t)(w.selector+(uint16_t)(w.selector))); w.primary=word_half(w.primary,(uint16_t)(w.primary+(uint16_t)(w.selector)));
    Point3 *last_ref = (Point3 *)(w.coefficients+(int32_t)(int16_t)w.primary);
    w.x=extended_word((uint16_t)last_ref->x); w.y=extended_word((uint16_t)last_ref->y); w.z=extended_word((uint16_t)last_ref->z);
    /* MOVEM.W sign-extends all coefficients and leaves CCR unchanged. */
    ((void)0);
    w.product_a=word_half(w.product_a,(uint16_t)(w.x)); w.primary=word_half(w.primary,(uint16_t)(w.y)); w.product_b=word_half(w.product_b,(uint16_t)(w.z)); { uint16_t operand=((uint16_t)*(GameWord *)((uint8_t *)w.source + ((146)))); w.product_a=(uint32_t)((int32_t)(int16_t)w.product_a*(int32_t)(int16_t)operand); } { uint16_t operand=((uint16_t)*(GameWord *)((uint8_t *)w.source + ((148)))); w.primary=(uint32_t)((int32_t)(int16_t)w.primary*(int32_t)(int16_t)operand); } { uint16_t operand=((uint16_t)*(GameWord *)((uint8_t *)w.source + ((150)))); w.product_b=(uint32_t)((int32_t)(int16_t)w.product_b*(int32_t)(int16_t)operand); } w.primary+=(uint32_t)(w.product_a); w.primary+=(uint32_t)(w.product_b);
    w.product_a=word_half(w.product_a,(uint16_t)(w.x)); w.selector=word_half(w.selector,(uint16_t)(w.y)); w.product_b=word_half(w.product_b,(uint16_t)(w.z)); { uint16_t operand=((uint16_t)*(GameWord *)((uint8_t *)w.source + ((152)))); w.product_a=(uint32_t)((int32_t)(int16_t)w.product_a*(int32_t)(int16_t)operand); } { uint16_t operand=((uint16_t)*(GameWord *)((uint8_t *)w.source + ((154)))); w.selector=(uint32_t)((int32_t)(int16_t)w.selector*(int32_t)(int16_t)operand); } { uint16_t operand=((uint16_t)*(GameWord *)((uint8_t *)w.source + ((156)))); w.product_b=(uint32_t)((int32_t)(int16_t)w.product_b*(int32_t)(int16_t)operand); } w.selector+=(uint32_t)(w.product_a); w.selector+=(uint32_t)(w.product_b);
    w.detail=word_half(w.detail,(uint16_t)(w.y)); { uint16_t operand=((uint16_t)*(GameWord *)((uint8_t *)w.source + ((158)))); w.x=(uint32_t)((int32_t)(int16_t)w.x*(int32_t)(int16_t)operand); } { uint16_t operand=((uint16_t)*(GameWord *)((uint8_t *)w.source + ((160)))); w.detail=(uint32_t)((int32_t)(int16_t)w.detail*(int32_t)(int16_t)operand); } { uint16_t operand=((uint16_t)*(GameWord *)((uint8_t *)w.source + ((162)))); w.z=(uint32_t)((int32_t)(int16_t)w.z*(int32_t)(int16_t)operand); } w.detail+=(uint32_t)(w.x); w.detail+=(uint32_t)(w.z);
    w.primary=asr(w.primary,6); w.selector=asr(w.selector,6); w.detail=asr(w.detail,6);
    last=w.record->position[0]; w.record->position[0] = last+w.primary;
    last=((uint32_t)w.record->position[1]); w.record->position[1] = last+w.selector;
    last=w.record->position[2]; w.record->position[2] = last+w.detail;
    w.primary=word_half(w.primary,150); if(w.record->object_type!=0) w.primary=word_half(w.primary,200); w.record->maneuver_timer = (uint16_t)w.primary; w.record->pitch_advance = 20;
    w.record->head = (uint16_t)(w.record->head|0x10c0); w.record->head = (uint16_t)(w.record->head|0x100); w.record->head = (uint16_t)(w.record->head|2); w.record->speed_offset_target = 0;
    w.primary=word_half(w.primary,(uint16_t)(w.record->f02w)); w.primary=word_half(w.primary,w.primary&0x80); if((uint16_t)w.primary) w.record->velocity[1] = 0;
    w.record->f02w = w.record->f02w&0xff7f; w.record->view_a = 0xffff; native_game_image.update_mask = (uint8_t)(0x8c); w.record->view_link = w.source->view_link;
    w.primary=byte_half(w.primary,(uint8_t)(w.record->object_type)); w.primary=byte_half(w.primary,w.primary&0xf0); 
    if((uint8_t)w.primary!=48) {
        initialized(h,w.record);return;
    }
    w.z=word_half(w.z,(uint16_t)(w.source->inverse.m[0][1])); w.product_a=word_half(w.product_a,(uint16_t)(w.source->inverse.m[1][1])); w.product_b=word_half(w.product_b,(uint16_t)(w.source->inverse.m[2][1])); w.z=word_half(w.z,(uint16_t)((int16_t)w.z>>(2))); w.product_a=word_half(w.product_a,(uint16_t)((int16_t)w.product_a>>(2))); w.product_b=word_half(w.product_b,(uint16_t)((int16_t)w.product_b>>(2)));
    
    if(w.record->object_type!=48) { w.z=word_half(w.z,(uint16_t)(0u-w.z)); w.product_a=word_half(w.product_a,(uint16_t)(0u-w.product_a)); w.product_b=word_half(w.product_b,(uint16_t)(0u-w.product_b)); }
    w.primary=word_half(w.primary,960); w=consume_input(h,FA_ACTION_NORMALISE,w);
    w.primary=((uint32_t)w.record->velocity[0]); w.selector=w.record->velocity[1]; w.detail=w.record->velocity[2];
    w.z+=(uint32_t)(w.primary); w.product_a+=(uint32_t)(w.selector); w.product_b+=(uint32_t)(w.detail);
    w.record->velocity[0] = w.z; w.record->velocity[1] = w.product_a; w.record->velocity[2] = w.product_b; w.record->maneuver_timer = 0xffec;
    initialized(h,w.record);
}
void initialise_flight_record_manoeuvre(FlightActionState w,const FlightActionHooks *h) {
    ControlRecord *saved_record;
    ControlRecord *saved_source;
    w.selector=(uint32_t)(CONTROL_ADDR(w.record)); w.selector-=0xc46184u; native_game_image.context_record = (uint16_t)((uint16_t)w.selector);
    if(!native_game_image.context_select) { w.selector=word_half(w.selector,(uint16_t)(native_game_image.stream_mode)); w=consume_input(h,FA_REFRESH_ACTION_VIEW,w); }
    copy_record(&w,h); w.record->head &= (uint16_t)(0x00FFu | ((uint16_t)(uint8_t)((uint8_t)~(1u << 7)) << 8)); w.record->object_type = 48; w.primary=word_half(w.primary,0xe10); w.detail=word_half(w.detail,0x3840); w.y=word_half(w.y,0x3840); w.coefficients=(uint8_t *)w.record+128;
    saved_record=w.record; saved_source=w.source; w=consume_input(h,FA_ACTION_ROTATION,w);
    w.record->pitch = (uint16_t)w.y; w.record->heading = (uint16_t)w.z; w.record->roll = (uint16_t)w.product_a;
    w=consume_input(h,FA_ACTION_MATRIX,w); w.record=saved_record; w.source=saved_source;
    w.primary=word_half(w.primary,40); apply_flight_record_action_motion(w,h);
}
void initialise_flight_record_release(FlightActionState w,const FlightActionHooks *h) {
    w.selector=(uint32_t)(CONTROL_ADDR(w.record)); w.selector-=0xc46184u; native_game_image.mission_counter = (uint16_t)((uint16_t)w.selector);
    copy_record(&w,h); w.record->head &= (uint16_t)(0x00FFu | ((uint16_t)(uint8_t)((uint8_t)~(1u << 7)) << 8)); w.record->object_type = 49; w.primary=word_half(w.primary,220); apply_flight_record_action_motion(w,h);
}
static void try_record_action(FlightActionState w,const FlightActionHooks *h,int primary) {
    uint32_t mask; uint8_t kind;
    if(primary) {
        /* C2374C's selected-fire prefix jumps over the C2377E gates. */
        byte(h,((uint8_t *)&native_game_image.space_command_latch),0);native_game_image.fire_record_pending = 1;
        if(native_game_image.warning_causes&0x4000u) {
            native_game_image.warning_causes = (uint32_t)(native_game_image.warning_causes&0xffffbfffu);
            native_game_image.event_bits = (uint32_t)(native_game_image.event_bits|8u);
        }
        goto source_stores;
    }
    if(!test_byte(h,&native_game_image.record_action_inactive)) goto inactive;
    
    if(((int8_t)native_game_image.scene_dispatch_limit)>=3) w.selector=3;
    else { w.selector=(uint32_t)(((int8_t)native_game_image.scene_dispatch_limit)>=2?5:7); }
    if(native_game_image.player_flags_g) { w.selector=word_half(w.selector,(uint16_t)w.selector>>1); }
    w.primary=word_half(w.primary,(uint16_t)(native_game_image.stream_skip)); w.primary=word_half(w.primary,w.primary&w.selector); if((uint16_t)w.primary) goto inactive;
source_stores:
    w.selector=byte_half(w.selector,(uint8_t)(w.source->stores)); w.primary=byte_half(w.primary,(uint8_t)(w.source->weapon_state)); w.primary=byte_half(w.primary,w.primary&0xf0); 
    mask=(uint8_t)w.primary==48?15:0xf0; w.selector=byte_half(w.selector,w.selector&mask); if(!(uint8_t)w.selector) goto inactive;
    w.primary=(uint32_t)((uint32_t)(uintptr_t)(w.source)); w.primary-=0xc46184u; 
    if((uint16_t)w.primary==((uint16_t)native_game_image.view_record)) { native_game_image.fire_alert_countdown = 8; native_game_image.fire_state = (uint8_t)(0xfb); }
    copy_record(&w,h); w.record->kind = 0; w.stats=(uint8_t *)native_game_image.player_log; w.primary=byte_half(w.primary,(uint8_t)(w.record->weapon_state)); w.primary=byte_half(w.primary,w.primary&0xf0); kind=(uint8_t)w.primary; 
    w.record->object_type = kind==48?1:0; w.primary=word_half(w.primary,(uint16_t)(kind==48?20:0));
    if(w.source==player_record()) { increment_word(h,(uint16_t *)(w.stats+(kind==48?62:66))); native_game_image.mode_table_changed = 1; }
    apply_flight_record_action_motion(w,h); return;
inactive:
    w.record->head &= (uint16_t)(0xFF00u | (uint8_t)((uint8_t)~(1u << 6)));
}
void try_primary_flight_record_action(FlightActionState w,const FlightActionHooks *h) { try_record_action(w,h,1); }
void try_flight_record_action(FlightActionState w,const FlightActionHooks *h) { try_record_action(w,h,0); }
void normalise_flight_record_direction(NormaliseFlightRecordDirectionFrame *frame, const FlightActionHooks *h) {
    FlightActionState w={0}; uint32_t factor,length,quotient; unsigned shift; uint16_t divisor;
w.primary=frame->length_word; w.z=frame->vector_x; w.product_a=frame->vector_y; w.product_b=frame->vector_z;

    if(!(uint16_t)w.primary) { for(;;) { native_game_image.error_code = 21; consume_input(h,FA_DIRECTION_FAULT,w); } }
    if((int16_t)w.primary<0) { w.primary=word_half(w.primary,(uint16_t)(0u-w.primary)); }
    w.detail=word_half(w.detail,(uint16_t)(w.z)); if((int16_t)w.detail<0) { w.detail=word_half(w.detail,(uint16_t)(0u-w.detail)); }
    w.x=word_half(w.x,(uint16_t)(w.product_a)); if((int16_t)w.x<0) { w.x=word_half(w.x,(uint16_t)(0u-w.x)); }
    w.y=word_half(w.y,(uint16_t)(w.product_b)); if((int16_t)w.y<0) { w.y=word_half(w.y,(uint16_t)(0u-w.y)); }
    w=consume_input(h,FA_DIRECTION_LENGTH,w); w.detail=3; w.primary=extended_word(w.primary); factor=w.primary; length=w.selector; shift=3;
    for(;;) { if((int32_t)factor>(int32_t)length) break; factor<<=2; shift=(uint16_t)(shift+2); }
    for(;;) {
        factor=asr(factor,2); shift=(uint16_t)(shift-2); if((int16_t)shift<=1) break;
        if((int32_t)factor<=(int32_t)length) break;
    }
    factor<<=2; shift=(uint16_t)(shift+2); factor<<=8; divisor=(uint16_t)length;
    if(!divisor) { if(!h || !h->divide_exception) abort(); w=h->divide_exception(h->context); quotient=w.primary; shift=(uint16_t)w.detail; }
    else { quotient=factor/divisor; quotient=quotient>0xffff?factor:((factor%divisor)<<16)|quotient; }
    w.z=(uint32_t)((int32_t)(int16_t)w.z*(int32_t)(int16_t)quotient); w.product_a=(uint32_t)((int32_t)(int16_t)w.product_a*(int32_t)(int16_t)quotient); w.product_b=(uint32_t)((int32_t)(int16_t)w.product_b*(int32_t)(int16_t)quotient); w.z=asr(w.z,shift); w.product_a=asr(w.product_a,shift); w.product_b=asr(w.product_b,shift);

    if(((int16_t)(uint16_t)frame->length_word)<0) { w.z=word_half(w.z,(uint16_t)(0u-w.z)); w.product_a=word_half(w.product_a,(uint16_t)(0u-w.product_a)); w.product_b=word_half(w.product_b,(uint16_t)(0u-w.product_b)); }
    native_game_image.normalized[0] = (uint16_t)w.z; native_game_image.normalized[1] = (uint16_t)w.product_a; native_game_image.normalized[2] = (uint16_t)w.product_b;
}
