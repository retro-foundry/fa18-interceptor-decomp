#include "math/integer.h"
/* Complete original main-loop control/flight owners and their real consumers.
 * Source-width arithmetic and actual child outputs remain part of behavior. */
#include "flight/main_loop_flight_controls.h"
#include "flight/simulation_time.h"
#include "flight/frame_layouts.h"
#include "game/records.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include "game/game_image.h"
#include "game/stream.h"

/* A route row (10 bytes): the view pair the rows are matched on, then a spare word; the row after the match holds the heading words. */
typedef struct GAME_PACKED {
    union GAME_PACKED { uint32_t pair_ab; struct GAME_PACKED { int16_t head; int16_t speed; } s0; } u0;   /* +00 */
    union GAME_PACKED { uint32_t pair_cd; struct GAME_PACKED { int16_t turn; int16_t x; } s4; } u4;      /* +04 */
    int16_t y;   /* +08 */
} RouteRow;
GAME_RECORD_SIZE(RouteRow, 10);
static FlightWorking consume(const FlightHooks *h,enum FlightChild child) {
    if(h && h->consume) return h->consume(h->context,child);
    abort();
}
static FlightWorking consume_input(const FlightHooks *h,enum FlightChild child,FlightWorking w) {
    if(h && h->consume_values) return h->consume_values(h->context,child,w);
    return consume(h,child);
}
static uint32_t narrow_word(uint32_t old,uint16_t v) { return (old&0xffff0000u)|v; }
static uint32_t narrow_byte(uint32_t old,uint8_t v) { return (old&0xffffff00u)|v; }
static uint32_t sign_word(uint32_t v) { return (uint32_t)(int32_t)(int16_t)v; }
static uint32_t shift_right(uint32_t v,unsigned count) { count&=63u; return (uint32_t)((int32_t)v>>(count<32?count:31)); }
static uint32_t swap_words(uint32_t v) { return (v<<16)|(v>>16); }
static uint16_t value_word(const FlightHooks *h,const void *a) { return *(const uint16_t *)a; }
static uint8_t value_byte(const FlightHooks *h,const void *a) { return *(const uint8_t *)a; }
static uint32_t value_long(const FlightHooks *h,const void *a) { return *(const uint32_t *)a; }
static void byte(const FlightHooks *h,void *a,uint8_t v) { *(uint8_t *)a = v; }
static void word(const FlightHooks *h,void *a,uint16_t v) { *(uint16_t *)a = v; }
static void longword(const FlightHooks *h,void *a,uint32_t v) { *(uint32_t *)a = v; }
static int bit(const FlightHooks *h,uint32_t v,unsigned index) { return (v&(1u<<index))!=0; }
static uint8_t memory_bit(const FlightHooks *h, uint8_t *a, unsigned index, enum FlightPhase phase) {
    uint8_t old=*a,v=phase==FC_MEMORY_BIT_SET?(uint8_t)(old|(1u<<index)):phase==FC_MEMORY_BIT_CLEAR?(uint8_t)(old&~(1u<<index)):(uint8_t)(old^(1u<<index));
    *a = v; return old;
}
static void add_long(const FlightHooks *h,uint32_t *a,uint32_t n) { *a += n; }
static int quarter_attenuator(uint32_t value,uint32_t speed) {
    const int16_t sum=(int16_t)((uint16_t)value+(uint16_t)speed);
    const int16_t size=sum<0?(int16_t)-sum:sum;
    return size>4; /* C149BE/attenuate_offset's source-width branch. */
}
/* The locals and arguments of the original's frame (fixed host region at 0x4800), named by their offset
 * below the frame base. Nothing outside the routine reads them. */
typedef struct {
    uint16_t w2,w4,w6,w8,w10,w12;   /* the normalised and attenuated components, the contact scalars */
    uint32_t lane[3];               /* -16,-20,-24: the three motion lanes */
    uint32_t d28,d32;               /* the lane limit, the ground threshold */
    uint16_t w34,w36;               /* the record index at -36 (the "airborne" gate word), a scratch word */
    uint8_t *p40,*p44,*p48,*p52;         /* pointers to the record's flag words and gates */
    uint8_t b54;
} FlightControlLocals;
void advance_main_loop_flight_controls(const FlightHooks *h) {
    FlightWorking w={0}; uint8_t *record;
 uint8_t *pointer; uint16_t index,v; uint8_t code,status; uint32_t n,m,threshold; ControlRecord *base; unsigned i,scale,filtered=0;
    index=native_game_image.u59B4.stream_mode; base=control_record_at((int32_t)(int16_t)index<<9);

    FlightControlLocals f={0};
    f.w36 = index; native_game_image.current_record = (uint8_t *)base; f.p40 = (uint8_t *)&base->u00.s00.u00.head;
    native_game_image.view_rotate_0a = ((uint16_t)base->f96); native_game_image.view_rotate_0a = ((uint16_t)base->f96); native_game_image.view_rotate_0c = ((uint16_t)base->f9C); native_game_image.view_rotate_0e = ((uint16_t)base->fA2);
    f.w34 = (uint16_t)(0u-base->speed); f.p44 = (uint8_t *)&base->u00.s00.u02.f02w; f.p48 = &base->u04.s04.u04.s04.state; f.p52 = (uint8_t *)&base->status;
    w.record= base;
    w.value=(uint32_t)(int32_t)(int16_t)(0u-base->speed);
    w.z=(uint32_t)(int32_t)base->f96;
    w.rate=(uint32_t)(int32_t)base->f9C;
    w.depth=(uint32_t)(int32_t)base->fA2;
    consume_input(h,FC_NORMALISE_CONTROL,w);
    f.w2=(uint16_t)native_game_image.normalized.w[0]; f.w4=(uint16_t)native_game_image.normalized.w[1]; f.w6=(uint16_t)native_game_image.normalized.w[2];
    pointer=f.p44; v=value_word(h,pointer);
    if(!bit(h,v,7)) {
        record=native_game_image.current_record; n=value_long(h,record+62); n=shift_right(n,2);
        m=((ControlRecord *)record)->f46; m=shift_right(m,2);
        f.w8=(uint16_t)n; f.w12=(uint16_t)m;
        if((native_game_image.scene_root_ready != 0) && !f.w36) {
            n=value_long(h,record+62); n=shift_right(n,6);
            m=((ControlRecord *)record)->f46; m=shift_right(m,6);
            f.w8=(uint16_t)n; f.w12=(uint16_t)m;
        }
        v=f.w2; m=f.w8; 
        w.value=sign_word(v);w.speed=sign_word(m);
        if(quarter_attenuator(w.value,w.speed)) filtered|=1;
        w=consume_input(h,FC_ATTENUATE_X,w);
        m=f.w6; 
        n=f.w12; 
        f.w2=(uint16_t)w.value;
        w.value=sign_word((uint16_t)m);w.speed=sign_word((uint16_t)n);
        if(quarter_attenuator(w.value,w.speed)) filtered|=4;
        w=consume_input(h,FC_ATTENUATE_Z,w); f.w6=(uint16_t)w.value;
    }
    record=native_game_image.current_record; n=value_long(h,record+66); n=shift_right(n,2); f.w10=(uint16_t)n;
    if((native_game_image.scene_root_ready != 0) && !f.w36) { f.w10=(uint16_t)((int16_t)n>>4); }
    v=f.w4; m=f.w10; 
    w.value=sign_word(v);w.speed=sign_word(m);
    if(quarter_attenuator(w.value,w.speed)) filtered|=2;
    w=consume_input(h,FC_ATTENUATE_Y,w); code=native_game_image.command_status_byte_05; f.w4=(uint16_t)w.value;
    if(!bit(h,code,0)) { record=native_game_image.current_record; v=((ControlRecord *)record)->f76; f.w4=(uint16_t)(f.w4+v); }
    scale=2;
publish_motion:
    n=sign_word(f.w2); n<<=scale;
    m=sign_word(f.w4); m<<=scale;
    threshold=sign_word(f.w6); threshold<<=scale;
    f.d28=scale==2?0x6000:0x60000; f.lane[0]=n; f.lane[1]=m; f.lane[2]=threshold;
    if(scale==2 && (native_game_image.scene_root_ready != 0) && !f.w36) { scale=6; goto publish_motion; }
    for(i=0;i<3;++i) {
        n=f.lane[i]; n=0u-n;
        record=native_game_image.current_record;
        /* C149BE/attenuate_offset: retime the missile's quarter-filter lanes.
         * Grounded X/Z and the small-value source branches bypass it. */
        if((((ControlRecord *)record)->object_type&0xf0)==0 && (filtered&(1u<<i)) && native_simulation_time_active()) {
            int32_t motion;
            n=(uint32_t)native_simulation_velocity_response(record+62+4*i,((ControlRecord *)record)->velocity[i],(int32_t)n,&motion);
            f.lane[i]=0u-(uint32_t)motion;
        }
        longword(h,record+62+4*i,n);
    }
    if(native_game_image.post_input_event) { f.d28=0; f.lane[1]=0; }
    if(!f.w36) {
        code=((uint8_t)native_game_image.command_status_byte_05);
        if(code==3) { n=f.d28; f.lane[1]-=n; }
        else { code=((uint8_t)native_game_image.command_status_byte_05); if(code==1) { n=f.d28; f.lane[1]+=n; } }
    }
    pointer=f.p48; status=value_byte(h,pointer); status&=0xc0;
    if(status) {
        record=native_game_image.current_record; code=value_byte(h,record+124); code&=0x70;
        if(code) { threshold=750; record=native_game_image.current_record; }
        else { code=value_byte(h,record+98); threshold=code==20?2700:1800; if(code!=20) record=native_game_image.current_record; }
        v=value_word(h,record+78); n=sign_word(v); n<<=8;
n+=threshold; f.d32=n;
        if((int32_t)n<(int32_t)threshold) f.d32=threshold;
    } else {
        record=native_game_image.current_record; code=value_byte(h,record+98); code&=0xf0;
        if(!code) f.d32=0xfffffe00;
        else {
            record=native_game_image.current_record; code=value_byte(h,record+124); code&=0x70;
            if(code) f.d32=750;
            else { code=value_byte(h,record+98); f.d32=code==20?2700:1800; }
        }
    }
    record=native_game_image.current_record; n=value_long(h,record+24);
    n+=(uint32_t)native_simulation_delta(record+24,(int32_t)(0u-f.lane[1]));
    record=native_game_image.current_record; longword(h,record+24,n); threshold=f.d32; 
    if((int32_t)n>(int32_t)threshold) goto airborne;
    pointer=f.p52; code=value_byte(h,pointer); byte(h,pointer,code&0xfb);
    record=native_game_image.current_record; code=value_byte(h,record+98); code&=0xf0;
    if(code) { record=native_game_image.current_record; longword(h,record+24,threshold); }
    pointer=f.p48; code=value_byte(h,pointer); code&=0xc0;
    if(!code) {
        pointer=f.p44; v=value_word(h,pointer);
        if(bit(h,v,7)) { record=native_game_image.current_record; v=value_word(h,record+76); v&=7; if(v) goto grounded; }
        consume_input(h,FC_PROBE_CONTROL,w); pointer=f.p48; code=value_byte(h,pointer);
        if(bit(h,code,1)) {
            record=native_game_image.current_record; code=value_byte(h,record+124); f.b54=code; 
            if(!(code&0x70)) {
                code=f.b54; record=native_game_image.current_record; byte(h,record+124,code|0x80);
                if(!f.w36) { pointer=f.p52; code=value_byte(h,pointer); byte(h,pointer,code|1); }
            }
        }
    }
grounded:
    if(f.w36) { pointer=f.p44; v=value_word(h,pointer); word(h,pointer,v|0x80); goto check_ground_speed; }
    pointer=f.p40; v=value_word(h,pointer); if(bit(h,v,9)) goto advance_contact_timer;
    pointer=f.p44; v=value_word(h,pointer); if(bit(h,v,7)) goto continuing_contact;
word(h,pointer,v|0x80); record=native_game_image.current_record; word(h,record+38,0);
    consume_input(h,FC_SAMPLE_TOUCHDOWN,w); native_game_image.menu_time_optional = (uint32_t)(native_game_image.readout_sample); native_game_image.command_status_byte_05 = 0; native_game_image.redraw_keep_state = 1;
    v=f.w4;
    if((int16_t)v>=0x240) {
        code=((uint8_t)native_game_image.player_flags_b); if(code) goto clear_inherited_height;
        pointer=f.p40; v=value_word(h,pointer); word(h,pointer,v|0x200);
        record=native_game_image.mode_table; v=value_word(h,record+70); ++v;
        record=native_game_image.mode_table; word(h,record+70,v); native_game_image.mode_table_changed = 1; native_game_image.player_phase = 4; goto clear_inherited_height;
    }
    if(!(native_game_image.control[0].speed != 0)) goto clear_inherited_height;
    player_record()->f6C = (uint16_t)(native_game_image.control[0].speed); native_game_image.fire_state = (uint8_t)(0xfe); pointer=f.p48; code=value_byte(h,pointer);
    if(!bit(h,code,1)) { record=native_game_image.current_record; code=value_byte(h,record+124); code&=0x70; if(!code) goto touchdown_tone; }
    record=native_game_image.current_record; v=value_word(h,record+110);
    if((int16_t)v>=0x3c0) { pointer=f.p44; v=value_word(h,pointer); word(h,pointer,v|0x1000); native_game_image.history_record = (uint16_t)(native_game_image.script_record); }
touchdown_tone:
    v=f.w4; consume_input(h,(int16_t)v>0x180?FC_TOUCHDOWN_FAST_TONE:FC_TOUCHDOWN_SLOW_TONE,w); goto clear_inherited_height;
continuing_contact:
    v=((uint16_t)native_game_image.control[0].speed);
    if(v) {
        v=((uint16_t)native_game_image.update_display_flags); if(!bit(h,v,1)) goto clear_inherited_height;
        native_game_image.redraw_keep_state = 3; memory_bit(h, ((uint8_t *)&native_game_image.u5B54.s5B54.event_bits_02), 1, FC_MEMORY_BIT_SET); native_game_image.update_display_flags = (uint16_t)(v&0xfffd); goto clear_inherited_height;
    }
    v=((uint16_t)native_game_image.update_display_flags);
    if(!bit(h,v,1)) {
native_game_image.redraw_keep_state = 4; v=((uint16_t)native_game_image.status_ca);
        if(bit(h,v,8)) {
native_game_image.status_ca = (uint16_t)(v&0xfeff); pointer=f.p48; code=value_byte(h,pointer);
            if(bit(h,code,2)) consume_input(h,FC_RESET_CONTROL,w);
            else { pointer=f.p44; v=value_word(h,pointer); v&=0xc000; if(v==0xc000) consume_input(h,FC_RESET_CONTROL,w); }
        }
        v=((uint16_t)native_game_image.update_display_flags); native_game_image.update_display_flags = (uint16_t)(v|2);
    }
    n=((uint32_t)(*(int32_t *)&native_game_image.control[0].fuel)); if(n) goto clear_inherited_height;
    v=((uint16_t)native_game_image.message_state); native_game_image.message_state = (uint16_t)(v|0x4000); goto clear_inherited_height;
advance_contact_timer:
    pointer=f.p40; v=value_word(h,pointer); if(bit(h,v,9)) goto clear_inherited_height;
    v=((uint16_t)native_game_image.message_state); if(!bit(h,v,14)) goto clear_inherited_height;
    n=((uint32_t)(*(int32_t *)&native_game_image.control[0].fuel)); n+=400; (*(int32_t *)&native_game_image.control[0].fuel) = (int32_t)(n);
    if((int32_t)n<0x61a80000) { v=value_word(h,&native_game_image.render_flags_58D0); if(!bit(h,v,4)) { word(h,&native_game_image.render_flags_58D0,v|16); } }
    else {
        v=((uint16_t)native_game_image.message_state); native_game_image.message_state = (uint16_t)(v&0xbfff);
        v=value_word(h,&native_game_image.render_flags_58D0); word(h,&native_game_image.render_flags_58D0,v&0xffef); (*(int32_t *)&native_game_image.control[0].fuel) = 0x61a80000;
    }
clear_inherited_height:
    player_record()->f42 = 0;
check_ground_speed:
    record=native_game_image.current_record; v=value_word(h,record+110); if((int16_t)v>=0x3c0) return;
    pointer=f.p44; v=value_word(h,pointer); word(h,pointer,v&0xefff); return;
airborne:
    pointer=f.p44; v=value_word(h,pointer);
    if(!bit(h,v,7)) {
        n=((uint32_t)native_game_image.reference_18); record=native_game_image.current_record; m=((uint32_t)((ControlRecord *)record)->position_y); 
        if((int32_t)m>(int32_t)n) { record=native_game_image.current_record; longword(h,record+24,n); } return;
    }
word(h,pointer,v&0xff7f); pointer=f.p48; code=value_byte(h,pointer);
    if(bit(h,code,3)) { byte(h,pointer,code&0xf7); native_game_image.redraw_keep_state = 4; }
    if(!f.w36) {
        consume_input(h,FC_SAMPLE_TAKEOFF,w); n=((uint32_t)native_game_image.menu_time_optional); m=native_game_image.readout_sample; m-=n;
        native_game_image.menu_time_optional = (uint32_t)(m); add_long(h,&native_game_image.tick_fixed_offset,m); native_game_image.menu_time_optional = 0;
        record=native_game_image.current_record; code=value_byte(h,record+33); record=native_game_image.current_record; byte(h,record+33,code|1);
        pointer=f.p44; v=value_word(h,pointer); word(h,pointer,v&0xefff);
        v=((uint16_t)native_game_image.update_display_flags); native_game_image.update_display_flags = (uint16_t)(v&0xfffd);
        v=((uint16_t)native_game_image.status_ca); native_game_image.status_ca = (uint16_t)(v|0x100);
    } else consume_input(h,FC_REQUEST_CONTROL,w);
    pointer=f.p48; code=value_byte(h,pointer); byte(h,pointer,code&0xfd);
}
void normalise_main_loop_control_vector(const NormaliseVectorArgs *args,const FlightHooks *h) {
    FlightWorking w={0}; uint32_t factor,length,quotient; uint16_t sign; unsigned shift;

    w.value=args->value; w.z=args->z; w.rate=args->rate; w.depth=args->depth;
    sign=(uint16_t)(args->value>>16);   /* the first word of the long (big-endian) */
    if(!(uint16_t)w.value) goto zero_vector;
    if((int16_t)w.value<0) { w.value=narrow_word(w.value,(uint16_t)(0u-w.value)); }
if((int16_t)w.z<0) ((void)0);
if((int16_t)w.rate<0) ((void)0);
if((int16_t)w.depth<0) ((void)0);
    w=consume_input(h,FC_NORMALISE_LENGTH,w); if(w.zero) goto zero_vector;
shift=8; factor=sign_word(w.value); length=w.speed;
    for(;;) {
if((int32_t)factor>(int32_t)length) break;
factor<<=2; shift=(uint16_t)(shift+2);
    }
    for(;;) {
factor=shift_right(factor,2); shift=(uint16_t)(shift-2);
if((int16_t)shift<=1) break;
if((int32_t)factor<=(int32_t)length) break;
    }
factor<<=2; shift=(uint16_t)(shift+2);
factor<<=8;
    if(!(uint16_t)length) {
        if(!h || !h->divide_exception) abort(); w=h->divide_exception(h->context); quotient=w.value; shift=(uint16_t)w.turn;
    } else {
        quotient=factor/(uint16_t)length; quotient=quotient>0xffff?factor:((factor%(uint16_t)length)<<16)|quotient;

    }
    w.z=shift_right((uint32_t)((int32_t)(int16_t)w.z*(int32_t)(int16_t)quotient),shift);
    w.rate=shift_right((uint32_t)((int32_t)(int16_t)w.rate*(int32_t)(int16_t)quotient),shift);
    w.depth=shift_right((uint32_t)((int32_t)(int16_t)w.depth*(int32_t)(int16_t)quotient),shift);

    if(((int16_t)sign)<0) { w.z=narrow_word(w.z,(uint16_t)(0u-w.z)); w.rate=narrow_word(w.rate,(uint16_t)(0u-w.rate)); w.depth=narrow_word(w.depth,(uint16_t)(0u-w.depth)); }
    goto publish;
zero_vector:
    w.z=narrow_word(w.z,0); w.rate=narrow_word(w.rate,0); w.depth=narrow_word(w.depth,0);

publish:
    native_game_image.normalized.w[0] = (uint16_t)w.z; native_game_image.normalized.w[1] = (uint16_t)w.rate; native_game_image.normalized.w[2] = (uint16_t)w.depth;
}
static void working_byte(uint32_t *field,const FlightHooks *h,enum FlightPhase p,uint8_t v) { *field=narrow_byte(*field,v); }
static void working_word(uint32_t *field,const FlightHooks *h,enum FlightPhase p,uint16_t v) { *field=narrow_word(*field,v); }
static void working_long(uint32_t *field,const FlightHooks *h,enum FlightPhase p,uint32_t v) { *field=v; }
static void working_add_word(uint32_t *field,const FlightHooks *h,enum FlightPhase p,uint16_t v) { *field=narrow_word(*field,(uint16_t)(*field+v)); }
static void working_sub_word(uint32_t *field,const FlightHooks *h,enum FlightPhase p,uint16_t v) { *field=narrow_word(*field,(uint16_t)(*field-v)); }
static int byte_bit(const FlightHooks *h,const uint8_t *a,unsigned n) { return bit(h,*a,n&7u); }
/* C23A7E includes its earlier return arms and the complete C243F2 target tail.
 * Working values have named roles; arithmetic remains source-width and every
 * actual child reloads the values and record cursors it really returns. */
FlightWorking advance_main_loop_flight_record(FlightWorking w,const FlightHooks *h) {
    uint32_t saved_value,saved_speed,saved_turn,old,operand; uint16_t value; uint8_t code; int negative; uint8_t *p;
    if(native_game_image.post_input_event) goto keep_record;
    working_byte(&w.value,h,FC_VALUE_BYTE,(uint8_t)(w.record->object_type)); w.value=narrow_byte(w.value,w.value&0xf0); 
    if(!(uint8_t)w.value) goto unclassified_record;
if((uint8_t)w.value==0x30) goto autonomous_motion;
if((uint8_t)w.value==0x20) goto keep_record;
    value=w.record->maneuver_timer; w.record->maneuver_timer = (uint16_t)(value+native_simulation_delta((uint8_t *)(w.record)+76,-1));
    if(!(w.record->u00.s00.u00.s00.f00b & (1u << 4)) || !native_game_image.menu_context_flag_02) goto keep_record;
    if(((w.record->status & (1u << 1)) != 0)) {
        w.record->view_e = 0; w.record->u2C.s2C.view_a = w.record->u04.s04.u06.s06.u06.cell_x; w.record->u2C.s2C.view_b = w.record->u04.s04.u06.s06.u08.cell_z; w.record->u30.s30.view_c = ((uint16_t)w.record->u0A.s0A.x_fraction); w.record->u30.s30.view_d = ((uint16_t)w.record->z_fraction);
        working_word(&w.value,h,FC_VALUE_WORD,(uint16_t)(w.record->f6C));
        /* C23A7E damaged-aircraft slew: scale the constant rate before its
         * endpoint clamp. Scaling a clamped increment creates a false decay. */
        if((int16_t)w.value<=0x1200) { working_add_word(&w.value,h,FC_VALUE_ADD_WORD,(uint16_t)((uint16_t)native_simulation_delta((uint8_t *)(w.record)+108,0x90))); if((int16_t)w.value>0x1200) working_word(&w.value,h,FC_VALUE_WORD,0x1200); }
        else { working_sub_word(&w.value,h,FC_VALUE_SUB_WORD,(uint16_t)((uint16_t)-native_simulation_delta((uint8_t *)(w.record)+108,-0x90))); if((int16_t)w.value<0x1200) working_word(&w.value,h,FC_VALUE_WORD,0x1200); }
        w.record->f6C = (uint16_t)w.value; w.record->speed = (uint16_t)w.value; w.record->u00.s00.u02.f02w = w.record->u00.s00.u02.f02w&0xdff7; goto keep_record;
    }
    if(((w.record->u00.s00.u02.s02.f02b & (1u << 0)) != 0)) goto route_motion;
    value=w.record->u2C.s2C.view_a; if((int16_t)value<0) goto route_motion;
    w=consume_input(h,FC_CLASSIFY_RECORD,w); working_word(&w.turn,h,FC_TURN_WORD,(uint16_t)(w.record->f6C));
    if(w.record->view_link==255) {
if(w.record->object_type!=20) goto default_heading;
        working_word(&w.speed,h,FC_SPEED_WORD,(uint16_t)(w.record->u00.s00.u02.f02w)); w.speed=narrow_word(w.speed,w.speed&0x80);
        if((uint16_t)w.speed) { working_word(&w.speed,h,FC_SPEED_WORD,(uint16_t)(w.record->f6C)); if((int16_t)w.speed<0x100) goto no_heading; w.speed=narrow_word(w.speed,(uint16_t)((int16_t)w.speed>>1)); goto blend_heading; }
        working_word(&w.speed,h,FC_SPEED_WORD,0x1680); if(w.record->height>0x6c0) goto minimum_heading;
        code=w.record->f7C; if((int8_t)code<0) memory_bit(h, &w.record->f7C, 7, FC_MEMORY_BIT_CHANGE);
        working_word(&w.speed,h,FC_SPEED_WORD,0x600); goto minimum_heading;
    }
    w.auxiliary=((uint8_t *)&native_game_image.control[0]); working_byte(&w.speed,h,FC_SPEED_BYTE,(uint8_t)(w.record->view_link));
    if((uint8_t)w.speed!=255) {
        w.speed=narrow_word(w.speed,w.speed&0x7f); w.speed=narrow_word(w.speed,(uint16_t)(w.speed<<8));
        working_add_word(&w.speed,h,FC_SPEED_ADD_WORD,(uint16_t)(w.speed)); w.auxiliary+=(int32_t)(int16_t)w.speed;
        if(!((w.record->u00.s00.u00.s00.flags & (1u << 6)) != 0)) { w.record->view_link = 0x80; w.auxiliary=((uint8_t *)&native_game_image.control[0]); }
    }
    working_word(&w.speed,h,FC_SPEED_WORD,(uint16_t)(((ControlRecord *)w.auxiliary)->f6C)); working_word(&w.value,h,FC_VALUE_WORD,(uint16_t)(w.speed));
    if(((w.record->u04.s04.u04.s04.state & (1u << 5)) != 0)) {
if(w.record->range<=0x240) goto double_heading;
if(w.record->range>=0x600) goto reduce_heading; goto minimum_heading;
    }
    if(!((w.record->u00.s00.u02.s02.f02b & (1u << 0)) != 0)) {
        working_byte(&w.x,h,FC_X_BYTE,(uint8_t)(w.record->u04.s04.u04.s04.kind)); if((uint8_t)w.x) { if((uint8_t)w.x!=1) {
if(w.record->range<=0x360) goto minimum_heading;
if((uint8_t)w.x==6) goto double_heading; goto reduce_heading;
        } }
    }
    working_byte(&w.x,h,FC_X_BYTE,(uint8_t)(w.record->control_flags)); w.x=narrow_word(w.x,w.x&0x60);
if(w.record->range<0x180) goto reduce_heading;
if((uint16_t)w.x!=0x60) goto check_reduced_heading;
double_heading:
    ((void)0); if(w.record->range>=0x300) goto default_heading;
    working_add_word(&w.speed,h,FC_SPEED_ADD_WORD,(uint16_t)(w.speed)); if((int16_t)w.speed<=0x1bc0) goto minimum_heading;
default_heading:
    ((void)0); if(w.record->object_type==21) { working_word(&w.speed,h,FC_SPEED_WORD,0x1ec0); goto minimum_heading; }
    if(((w.record->u00.s00.u00.s00.flags & (1u << 3)) != 0)) working_word(&w.speed,h,FC_SPEED_WORD,0x15c0); else working_word(&w.speed,h,FC_SPEED_WORD,0x1d40); goto minimum_heading;
check_reduced_heading:
    ((void)0); if(w.record->range>0x300) goto minimum_heading;
reduce_heading:
    working_word(&w.value,h,FC_VALUE_WORD,(uint16_t)(w.speed)); w.value=narrow_word(w.value,(uint16_t)((int16_t)w.value>>3));
    if((int16_t)w.value>=0x420) working_word(&w.value,h,FC_VALUE_WORD,0x420); working_sub_word(&w.speed,h,FC_SPEED_SUB_WORD,(uint16_t)(w.value));
minimum_heading:
    ((void)0); if((int16_t)w.speed<=0x900) working_word(&w.speed,h,FC_SPEED_WORD,0x900);
blend_heading:
    working_add_word(&w.speed,h,FC_SPEED_ADD_WORD,(uint16_t)(w.turn)); w.speed=narrow_word(w.speed,(uint16_t)((int16_t)w.speed>>1)); working_word(&w.value,h,FC_VALUE_WORD,(uint16_t)(w.speed)); working_word(&w.x,h,FC_X_WORD,0x90); working_word(&w.y,h,FC_Y_WORD,(uint16_t)(w.x));
    negative=(int32_t)(int16_t)w.value-(int16_t)w.turn<0; working_sub_word(&w.value,h,FC_VALUE_SUB_WORD,(uint16_t)(w.turn));
    if(negative) { w.value=narrow_word(w.value,(uint16_t)(0u-w.value)); w.y=narrow_word(w.y,(uint16_t)(0u-w.y)); }
if((int16_t)w.value>=(int16_t)w.x) { working_add_word(&w.turn,h,FC_TURN_ADD_WORD,(uint16_t)(w.y)); working_word(&w.speed,h,FC_SPEED_WORD,(uint16_t)(w.turn)); }
if((int16_t)w.speed==(int16_t)w.record->f6C) goto unchanged_heading;
    working_long(&w.turn,h,FC_TURN_LONG,(uint32_t)((int16_t)w.speed<(int16_t)w.record->f6C?2:1)); goto publish_heading;
no_heading:
    w.record->phase_byte = 0;
unchanged_heading:
    working_long(&w.turn,h,FC_TURN_LONG,0);
publish_heading:
    working_byte(&w.value,h,FC_VALUE_BYTE,(uint8_t)(w.record->controls)); w.value=narrow_byte(w.value,w.value&0xfc); w.value=narrow_byte(w.value,w.value|w.turn); w.record->controls = (uint8_t)w.value;
route_motion:
    if(native_game_image.post_input_event) goto keep_record;
if(w.record->u04.s04.u04.s04.kind!=8) goto select_record_reference;
    if(((w.record->u00.s00.u02.s02.f02b & (1u << 0)) != 0)) goto select_record_reference;
if(w.record->range>0x480) goto select_record_reference;
    working_long(&w.value,h,FC_VALUE_LONG,0); working_byte(&w.value,h,FC_VALUE_BYTE,(uint8_t)(w.record->f3A)); working_add_word(&w.value,h,FC_VALUE_ADD_WORD,(uint16_t)(w.value));
    w.route=((uint8_t *)&native_game_image.view_parameter_table); w.route+=(uint32_t)(int32_t)(*(GameWord *)(((uint8_t *)w.route) + ((uint32_t)(int32_t)(int16_t)w.value)));
    for(;;) {
        const RouteRow *row=((RouteRow *)w.route);
        working_long(&w.value,h,FC_VALUE_LONG,(uint32_t)(row->u0.pair_ab));
        if(w.value==w.record->u2C.view_pair_ab) { working_long(&w.value,h,FC_VALUE_LONG,(uint32_t)(row->u4.pair_cd)); if(w.value==w.record->u30.view_pair_cd) break; }
        w.route+=10; value=row[1].u0.s0.head;
        if((int16_t)value<0) { native_game_image.error_code = 0x35; w=consume_input(h,FC_ROUTE_FAULT,w); goto select_record_reference; }
    }
    const RouteRow *found=((RouteRow *)w.route);   /* the row after it holds the heading words */
    value=found[1].u0.s0.head;
    if((int16_t)value<0) { if(!(memory_bit(h, &w.record->u00.s00.u00.s00.flags, 7, FC_MEMORY_BIT_CLEAR)&0x80)) goto select_record_reference;
if(w.record->object_type==21) w.record->u00.s00.u00.head = (uint16_t)(w.record->u00.s00.u00.head|0x200); }
    else {
w.value=sign_word(found[1].u0.s0.head); w.speed=sign_word((uint16_t)found[1].u0.s0.speed); w.turn=sign_word((uint16_t)found[1].u4.s4.turn); w.x=sign_word(found[1].u4.s4.x); w.y=sign_word(found[1].y);
        w.record->u2C.s2C.view_a = (uint16_t)w.value; w.record->u2C.s2C.view_b = (uint16_t)w.speed; w.record->u30.s30.view_c = (uint16_t)w.turn; w.record->u30.s30.view_d = (uint16_t)w.x;
        w.y=sign_word(w.y); w.record->view_e = w.y; w.record->range = 0x7fff;
    }
select_record_reference:
    ((void)0); if(w.record->u04.s04.u04.s04.kind==8) goto finish_view_status;
    working_word(&w.value,h,FC_VALUE_WORD,(uint16_t)(w.record->u00.s00.u00.head)); working_word(&w.speed,h,FC_SPEED_WORD,(uint16_t)(w.value)); w.value=narrow_word(w.value,w.value&8);
    if((uint16_t)w.value) { w.speed=narrow_word(w.speed,w.speed&2); if((uint16_t)w.speed) goto clear_reference_flag; goto keep_record; }
    w.viewer=((uint8_t *)&native_game_image.control[0]); working_byte(&w.value,h,FC_VALUE_BYTE,(uint8_t)(w.record->view_link));
    if((uint8_t)w.value==255) goto select_nearest_reference;
    w.value=narrow_word(w.value,w.value&0x7f); w.value=narrow_word(w.value,(uint16_t)(w.value<<8)); working_add_word(&w.value,h,FC_VALUE_ADD_WORD,(uint16_t)(w.value));
    w.viewer+=(int32_t)(int16_t)w.value; goto check_reference;
autonomous_motion:
    working_byte(&w.speed,h,FC_SPEED_BYTE,(uint8_t)(native_game_image.context_aux)); w.speed=narrow_byte(w.speed,w.speed|native_game_image.post_input_event); if((uint8_t)w.speed) goto keep_record;
    working_word(&w.speed,h,FC_SPEED_WORD,(uint16_t)(w.record->u00.s00.u00.head)); w.speed=narrow_word(w.speed,w.speed&0x400);
    if((uint16_t)w.speed) { word(h,(uint8_t *)&((ControlRecord *)w.auxiliary)->u00.s00.u02.f02w,((ControlRecord *)w.auxiliary)->u00.s00.u02.f02w|32); goto clear_record; }
    w.value=((uint32_t)w.record->f3E); w.speed=w.record->f42; w.turn=w.record->f46;
    if((w.record->u00.s00.u00.s00.f00b & (1u << 7))) {
        working_word(&w.x,h,FC_X_WORD,(uint16_t)(w.record->maneuver_timer));
        if((int16_t)w.x>0) { if((int16_t)w.x<5) { value=w.record->maneuver_timer; w.record->maneuver_timer = (uint16_t)(value+native_simulation_delta((uint8_t *)(w.record)+76,-1)); } else w.record->maneuver_timer = 4; }
        value=w.record->maneuver_timer;
        if((int16_t)value<=0) {

            if(w.record->object_type==48 && !native_game_image.sequence_phase) { if(w.record->object_type==48) { native_game_image.sequence_phase = 2; native_game_image.sequence_step = 4; } }
        }
if((int32_t)w.value<0xc0) { w.value+=12; }
        working_long(&w.speed,h,FC_SPEED_LONG,0);
        if((int32_t)w.turn<=0) { ++w.turn; }
        else { --w.turn; } goto publish_autonomous_motion;
    }
    working_word(&w.x,h,FC_X_WORD,(uint16_t)(w.record->maneuver_timer));
    if((int16_t)w.x<0) { (w.record->maneuver_timer += (uint16_t)native_simulation_delta((uint8_t *)(w.record)+76,1)); working_long(&w.rate,h,FC_RATE_LONG,6); goto check_motion_reset; }
    (w.record->maneuver_timer += (uint16_t)native_simulation_delta((uint8_t *)(w.record)+76,1)); working_long(&w.rate,h,FC_RATE_LONG,2); if(((int16_t)w.record->maneuver_timer)<3) goto decelerate_motion;
    working_long(&w.rate,h,FC_RATE_LONG,3); if(w.record->object_type!=48) goto decelerate_motion;
    working_word(&w.y,h,FC_Y_WORD,(uint16_t)(native_game_image.control[0].u00.s00.u00.head));
    if(!bit(h,w.y,6)) goto reset_motion;
    if(!bit(h,w.y,2)) goto check_motion_reset;
if(((int16_t)w.record->maneuver_timer)<5) goto reset_motion; goto decelerate_motion;
check_motion_reset:
    working_word(&w.y,h,FC_Y_WORD,(uint16_t)(native_game_image.control[0].u00.s00.u00.head)); w.y=narrow_word(w.y,w.y&0x600); if((uint16_t)w.y) goto reset_motion;
if(w.record->position_y<0x2000) goto reset_motion;
if(((int16_t)w.record->maneuver_timer)<20) goto decelerate_motion;
reset_motion:
    saved_value=w.value; saved_speed=w.speed; saved_turn=w.turn;
    if(native_game_image.context_smooth) {
        working_word(&w.speed,h,FC_SPEED_WORD,(uint16_t)(native_game_image.u59B4.stream_mode));
        if((int16_t)w.speed!=(int16_t)native_game_image.target_record) { w=consume_input(h,FC_REFRESH_VIEW,w); native_game_image.context_readouts = 0; w=consume_input(h,FC_REFRESH_SCENE,w); }
    }
    w.value=saved_value; w.speed=saved_speed; w.turn=saved_turn;
decelerate_motion:
    working_long(&w.y,h,FC_Y_LONG,(uint32_t)(w.value)); if((int32_t)w.y<0) { w.y=0u-w.y; }
    working_long(&w.z,h,FC_Z_LONG,(uint32_t)(w.turn)); if((int32_t)w.z<0) { w.z=0u-w.z; }
if((int32_t)w.z<(int32_t)w.y) { old=w.y; w.y=w.z; w.z=old; }
    working_word(&w.y,h,FC_Y_WORD,(uint16_t)(w.record->maneuver_timer)); w.y=narrow_word(w.y,(uint16_t)(0u-w.y));
    negative=(int32_t)(int16_t)w.y+240<=0; w.y=narrow_word(w.y,(uint16_t)(w.y+240)); if(negative) working_word(&w.y,h,FC_Y_WORD,0);
    w.y=sign_word(w.y); 
    if((int32_t)w.z>=(int32_t)w.y) {
        working_long(&w.y,h,FC_Y_LONG,(uint32_t)(w.value)); working_long(&w.z,h,FC_Z_LONG,(uint32_t)(w.turn)); w.y=shift_right(w.y,w.rate); w.value-=w.y;
        w.z=shift_right(w.z,w.rate); w.turn-=w.z;
    }

    if(((int16_t)w.record->maneuver_timer)>=3) { if((int32_t)w.speed>0) { w.speed-=960; goto publish_autonomous_motion; } }

    if((int32_t)w.speed>-768) { w.speed-=60; }
    else { w.speed+=0xfffffd00; w.speed=shift_right(w.speed,1); }
publish_autonomous_motion:
    w.value=native_simulation_long((uint8_t *)(w.record)+62,((uint32_t)w.record->f3E),w.value);
    w.speed=native_simulation_long((uint8_t *)(w.record)+66,w.record->f42,w.speed);
    w.turn=native_simulation_long((uint8_t *)(w.record)+70,w.record->f46,w.turn);
    w.record->f3E = w.value; w.record->f42 = w.speed; w.record->f46 = w.turn;
if((int32_t)w.value<0) { w.value=0u-w.value; }
if((int32_t)w.speed<0) { w.speed=0u-w.speed; }
if((int32_t)w.turn<0) { w.turn=0u-w.turn; }

    if((int32_t)w.speed>(int32_t)w.value) { working_long(&w.value,h,FC_VALUE_LONG,(uint32_t)((int32_t)w.turn>(int32_t)w.speed?w.turn:w.speed)); }
    else { if((int32_t)w.turn>(int32_t)w.value) working_long(&w.value,h,FC_VALUE_LONG,(uint32_t)(w.turn)); }
    w.value=shift_right(w.value,2); w.record->speed = (uint16_t)w.value; goto keep_record;
unclassified_record:
    if(!((w.record->u00.s00.u00.s00.flags & (1u << 6)) != 0)) return w;
    working_byte(&w.speed,h,FC_SPEED_BYTE,(uint8_t)(native_game_image.context_aux)); w.speed=narrow_byte(w.speed,w.speed|native_game_image.post_input_event);
    if(!(uint8_t)w.speed) {
        value=w.record->maneuver_timer;const int32_t delta=native_simulation_delta((uint8_t *)(w.record)+76,-1);
        w.record->maneuver_timer = (uint16_t)(value+delta);
        if((int32_t)(int16_t)value+delta<=0) goto clear_record;
    }
    working_word(&w.speed,h,FC_SPEED_WORD,(uint16_t)(w.record->u00.s00.u00.head)); w.speed=narrow_word(w.speed,w.speed&0x400);
    if(!(uint16_t)w.speed) { working_word(&w.speed,h,FC_SPEED_WORD,(uint16_t)(w.record->maneuver_timer)); if((int16_t)w.speed>=50) goto accelerate_heading;
if((int16_t)w.speed<12) w.record->u00.s00.u00.head = (uint16_t)(w.record->u00.s00.u00.head|0x400); }
    working_word(&w.speed,h,FC_SPEED_WORD,0x3000); goto approach_heading;
selected_reference_heading:
    working_word(&w.speed,h,FC_SPEED_WORD,0x4200);
approach_heading:
    w.record->view_e = 0; working_word(&w.value,h,FC_VALUE_WORD,(uint16_t)(w.record->f6C));
    /* C23A7E's unclassified-record missile slew: per-source-update rates,
     * not assignments. Scale before the target clamps, as for aircraft. */
    if((int16_t)w.value<=(int16_t)w.speed) { working_add_word(&w.value,h,FC_VALUE_ADD_WORD,(uint16_t)((uint16_t)native_simulation_delta((uint8_t *)(w.record)+108,0x240))); if((int16_t)w.value>(int16_t)w.speed) working_word(&w.value,h,FC_VALUE_WORD,(uint16_t)(w.speed)); }
    else { working_sub_word(&w.value,h,FC_VALUE_SUB_WORD,(uint16_t)((uint16_t)-native_simulation_delta((uint8_t *)(w.record)+108,-0x240))); if((int16_t)w.value<(int16_t)w.speed) working_word(&w.value,h,FC_VALUE_WORD,(uint16_t)(w.speed)); }
    w.record->f6C = (uint16_t)w.value; w.record->speed = (uint16_t)w.value; goto keep_record;
accelerate_heading:
    working_word(&w.value,h,FC_VALUE_WORD,(uint16_t)(w.record->f6C)); working_add_word(&w.value,h,FC_VALUE_ADD_WORD,(uint16_t)((uint16_t)native_simulation_delta((uint8_t *)(w.record)+108,0x1e0))); if((int16_t)w.value>0x4200) working_word(&w.value,h,FC_VALUE_WORD,0x4200);
    w.record->f6C = (uint16_t)w.value; w.record->speed = (uint16_t)w.value;
    if(!((w.record->u00.s00.u00.s00.flags & (1u << 1)) != 0)) goto track_target;
    w.record->u00.s00.u00.head = (uint16_t)(w.record->u00.s00.u00.head&0xfffe); if(!((w.record->u00.s00.u00.s00.flags & (1u << 3)) != 0)) goto track_target; goto select_reference_target;
clear_reference_flag:
    w.record->u00.s00.u00.head = (uint16_t)(w.record->u00.s00.u00.head&0xfffe); if(!((w.record->u00.s00.u00.s00.flags & (1u << 3)) != 0)) goto keep_record;
select_reference_target:
    working_word(&w.value,h,FC_VALUE_WORD,(uint16_t)((uint16_t)native_game_image.selected_record)); if((uint16_t)w.value==0xffff) goto selected_reference_heading;
if((uint16_t)w.value==native_game_image.script_record) goto selected_reference_heading;
    w.auxiliary=((uint8_t *)&native_game_image.control[0]); w.auxiliary+=(int32_t)(int16_t)w.value;
    w.record->u2C.s2C.view_a = ((ControlRecord *)w.auxiliary)->u04.s04.u06.s06.u06.cell_x; w.record->u2C.s2C.view_b = ((ControlRecord *)w.auxiliary)->u04.s04.u06.s06.u08.cell_z;
    w.turn=sign_word(((uint16_t)((ControlRecord *)w.auxiliary)->u0A.s0A.x_fraction)); w.x=sign_word(((uint16_t)((ControlRecord *)w.auxiliary)->z_fraction)); working_long(&w.y,h,FC_Y_LONG,(uint32_t)(((uint32_t)((ControlRecord *)w.auxiliary)->height)));
    w.record->u30.s30.view_c = (uint16_t)w.turn; w.record->u30.s30.view_d = (uint16_t)w.x; w.record->view_e = w.y;
    w.value=narrow_word(w.value,(uint16_t)w.value>>8); w.value=narrow_word(w.value,(uint16_t)w.value>>1);
    w.value=narrow_byte(w.value,w.value|0x80); w.record->view_link = (uint8_t)w.value; goto keep_record;
check_reference:
    ((void)0); if(w.record->region_state==5) w.record->region_state = 3;
    if(!byte_bit(h,&((ControlRecord *)w.viewer)->u00.s00.u00.s00.flags,6)) goto resolve_zone;
    w.record->u00.s00.u00.head = (uint16_t)(w.record->u00.s00.u00.head|1); working_long(&w.value,h,FC_VALUE_LONG,(uint32_t)(0xc46184u)); if(w.value==native_address((uint32_t)(uintptr_t)(w.viewer))) goto prepare_view_projection;
select_nearest_reference:
    ((void)0); if(w.record->u04.s04.u04.s04.kind==8) goto prepare_view_projection;
    w.value=w.record->u14.position_x; w.speed=((uint32_t)w.record->position_y); w.turn=w.record->position_z;
    w.x=native_game_image.control[0].u14.position_x; w.y=((uint32_t *)native_game_image.control[0].position)[1]; w.z=((uint32_t *)native_game_image.control[0].position)[2];

    if(((int8_t)native_game_image.scene_dispatch_limit)>=3) working_long(&w.rate,h,FC_RATE_LONG,0x300000);
    else { working_long(&w.rate,h,FC_RATE_LONG,(uint32_t)(((int8_t)native_game_image.scene_dispatch_limit)>=2?0x240000:0x180000)); }
    negative=native_sub_sign32((int32_t)w.x,(int32_t)w.value)<0; w.x-=w.value; if(negative) { w.x=0u-w.x; }
if((int32_t)w.x>(int32_t)w.rate) goto prepare_view_projection;
    negative=native_sub_sign32((int32_t)w.y,(int32_t)w.speed)<0; w.y-=w.speed; if(negative) { w.y=0u-w.y; }
if((int32_t)w.y>(int32_t)w.rate) goto prepare_view_projection;
    negative=native_sub_sign32((int32_t)w.z,(int32_t)w.turn)<0; w.z-=w.turn; if(negative) { w.z=0u-w.z; }
if((int32_t)w.z>(int32_t)w.rate) goto prepare_view_projection; w.record->view_link = 0x80;
prepare_view_projection:
    working_word(&w.value,h,FC_VALUE_WORD,(uint16_t)(w.record->u00.s00.u02.f02w)); w.value=narrow_word(w.value,w.value&1);
    if((uint16_t)w.value) {
        if((w.record->control_flags & (1u << 8))) { working_word(&w.y,h,FC_Y_WORD,(uint16_t)(((w.record->control_flags & (1u << 1)) != 0)?0x60:0xffa0)); working_long(&w.x,h,FC_X_LONG,0); working_word(&w.z,h,FC_Z_WORD,(uint16_t)(0xffd0)); }
        else { working_word(&w.x,h,FC_X_WORD,(uint16_t)(((w.record->control_flags & (1u << 1)) != 0)?0xa8:0xffa0)); working_long(&w.y,h,FC_Y_LONG,0); working_word(&w.z,h,FC_Z_WORD,(uint16_t)(0xffd0)); }
    } else {
        working_word(&w.x,h,FC_X_WORD,(uint16_t)(native_game_image.u58DA.stream_skip)); w.x=narrow_word(w.x,w.x&255);
        if(!(uint16_t)w.x) {
            const ControlRecord *viewer_record=((ControlRecord *)w.viewer);   /* w.viewer holds still through this arm */
            working_byte(&w.x,h,FC_X_BYTE,20); working_byte(&w.y,h,FC_Y_BYTE,(uint8_t)(viewer_record->f28)); if((int8_t)w.y<0) { w.y=narrow_byte(w.y,(uint8_t)(0u-w.y)); }

            if((int16_t)w.y<=(int16_t)w.x) { working_byte(&w.y,h,FC_Y_BYTE,(uint8_t)(viewer_record->f2A)); if((int8_t)w.y<0) { w.y=narrow_byte(w.y,(uint8_t)(0u-w.y)); }
if((int8_t)w.y<=(int8_t)w.x) goto default_projection; }
            working_word(&w.y,h,FC_Y_WORD,(uint16_t)(viewer_record->u14.s14.f16)); w.y=narrow_word(w.y,w.y&4); native_game_image.record_view_flag = (uint8_t)((uint8_t)w.y);
        }
default_projection:
        (native_game_image.record_view_flag != 0); working_long(&w.x,h,FC_X_LONG,0); working_long(&w.y,h,FC_Y_LONG,0); working_word(&w.z,h,FC_Z_WORD,(uint16_t)(0xffdc));
    }
    w=consume_input(h,FC_PROJECT_VIEW,w); working_long(&w.x,h,FC_X_LONG,(uint32_t)(w.value)); working_long(&w.y,h,FC_Y_LONG,(uint32_t)(w.turn));
    w.x=shift_right(w.x,8); w.y=shift_right(w.y,8);
    w.x=narrow_word(w.x,w.x&0x3fff); w.y=narrow_word(w.y,w.y&0x3fff);
    w.value=swap_words(w.value); w.turn=swap_words(w.turn);
    w.value=narrow_word(w.value,(uint16_t)((int16_t)w.value>>6)); w.turn=narrow_word(w.turn,(uint16_t)((int16_t)w.turn>>6));
    w.record->u2C.s2C.view_a = (uint16_t)w.value; w.record->u2C.s2C.view_b = (uint16_t)w.turn; w.record->u30.s30.view_c = (uint16_t)w.x; w.record->u30.s30.view_d = (uint16_t)w.y;
    w.speed=shift_right(w.speed,8); w.record->view_e = w.speed;
finish_view_status:
    if(((w.record->status & (1u << 1)) != 0)) goto finish_pending;
    w=consume_input(h,FC_SIGHT_RECORD,w); working_byte(&w.value,h,FC_VALUE_BYTE,(uint8_t)(w.record->u04.s04.u04.s04.kind));
    if(!(uint8_t)w.value) goto select_status_row;
if((uint8_t)w.value==1) goto select_status_row;
if((uint8_t)w.value==6) goto finish_pending;

    if((uint8_t)w.value==8) { if(native_game_image.mode_select!=5 || !native_game_image.fire_record_pending) goto finish_pending; }
select_status_row:
    if(!((w.record->u04.s04.u04.s04.state & (1u << 5)) != 0)) goto finish_pending;
    w.route=((uint8_t *)&native_game_image.route_table); working_word(&w.value,h,FC_VALUE_WORD,(uint16_t)(native_game_image.command_word)); working_long(&w.turn,h,FC_TURN_LONG,0);

    ControlRecord *status_viewer_ref = ((ControlRecord *)w.viewer);
    if(((int16_t)((uint16_t)status_viewer_ref->range))>0x300) { w.route+=96; 
        if(((int16_t)((uint16_t)status_viewer_ref->range))>0xc00) { w.route+=96; if(((int16_t)((uint16_t)status_viewer_ref->range))>0x1e00) { w.route+=96; goto publish_status_row; } }
        code=1;
    } else code=0;
    working_word(&w.speed,h,FC_SPEED_WORD,(uint16_t)(w.record->f6C)); negative=(int32_t)(int16_t)w.speed-((int16_t)status_viewer_ref->f6C)<0; working_sub_word(&w.speed,h,FC_SPEED_SUB_WORD,(uint16_t)(status_viewer_ref->f6C));
    if(negative) { w.speed=narrow_word(w.speed,(uint16_t)(0u-w.speed)); working_long(&w.turn,h,FC_TURN_LONG,1); }

    if((int16_t)w.speed>=0xc0) { w.route+=32; if(!(uint8_t)w.turn) { w.route+=32; } }
    if(!code) { w.value=narrow_word(w.value,w.value&8); goto publish_status_row; }
    working_word(&w.value,h,FC_VALUE_WORD,(uint16_t)((uint16_t)native_game_image.selected_record)); if((int16_t)w.value<0) goto publish_status_row;
if((uint16_t)w.value!=native_game_image.script_record || !native_game_image.fire_record_pending) goto publish_status_row;
    native_game_image.fire_record_pending = 0; w.route+=16;
publish_status_row:
    working_byte(&w.speed,h,FC_SPEED_BYTE,(uint8_t)(native_game_image.scene_dispatch_limit)); w.speed=narrow_word(w.speed,(uint16_t)(int16_t)(int8_t)w.speed); 
    if((int16_t)w.speed>3) working_long(&w.speed,h,FC_SPEED_LONG,3); working_add_word(&w.speed,h,FC_SPEED_ADD_WORD,(uint16_t)(w.speed)); working_add_word(&w.speed,h,FC_SPEED_ADD_WORD,(uint16_t)(w.speed));
    p=w.route+(int32_t)(int16_t)w.speed;
    (w.record->maneuver_timer = ((uint16_t)((int16_t)(*(int16_t *)p)))); working_word(&w.value,h,FC_VALUE_WORD,(uint16_t)(((uint16_t)((int16_t)(*(int16_t *)(p + 2))))));

    if(w.record->u04.s04.u04.s04.kind==8 && ((w.record->u00.s00.u00.s00.flags & (1u << 3)) != 0)) { memory_bit(h, &w.record->u00.s00.u00.s00.flags, 3, FC_MEMORY_BIT_CLEAR); code=native_game_image.scene_dispatch_created; native_game_image.scene_dispatch_created = (uint8_t)(code+1); code=native_game_image.scene_dispatch_admitted; native_game_image.scene_dispatch_admitted = (uint8_t)(code+1); }
    w.record->u04.s04.u04.s04.kind = (uint8_t)w.value; goto finish_pending;
resolve_zone:
    if(!(w.record->u00.s00.u00.s00.f00b & (1u << 4))) goto keep_record;
    w.viewer=native_game_image.post_input_record_list;
    for(;;) {
        for(;;) {
            ControlRecord *zone_ref = ((ControlRecord *)w.viewer);
            value=zone_ref->u00.s00.u00.head; if((int16_t)value<0) break;
            working_word(&w.value,h,FC_VALUE_WORD,(uint16_t)(zone_ref->u04.s04.u04.f04w)); w.value=narrow_word(w.value,w.value&255); if((uint16_t)w.value==native_game_image.u59B4.stream_mode) goto publish_zone;
            w.viewer+=10;
        }
        working_byte(&w.value,h,FC_VALUE_BYTE,(uint8_t)(w.record->zone)); if((int8_t)w.value<=0) { native_game_image.error_code = 0x34; w=consume_input(h,FC_ZONE_FAULT,w); goto finish_pending; }
        w.viewer=((uint8_t *)&native_game_image.u9720.zone_areas); w.value=narrow_byte(w.value,(uint8_t)(w.value-1));
        w.value=narrow_word(w.value,(uint16_t)(int16_t)(int8_t)w.value); w.value=narrow_word(w.value,(uint16_t)(w.value<<2));
        w.viewer=(*(GamePointer *)(w.viewer + (int32_t)(int16_t)w.value)); w.viewer+=10;
    }
publish_zone:
    working_word(&w.turn,h,FC_TURN_WORD,(uint16_t)(((ControlRecord *)w.viewer)->u04.s04.u06.s06.u06.cell_x)); w.route=((uint8_t *)&native_game_image.view_parameter_table); w.route+=(uint32_t)(int32_t)(*(GameWord *)(((uint8_t *)w.route) + ((uint32_t)(int32_t)(int16_t)w.turn)));
    const ControlRecord *route_row=((ControlRecord *)w.route);
    w.turn=sign_word(route_row->u00.s00.u00.head); w.x=sign_word(route_row->u00.s00.u02.f02w); w.y=sign_word(route_row->u04.s04.u04.f04w); w.z=sign_word(route_row->u04.s04.u06.s06.u06.cell_x); w.rate=sign_word(route_row->u04.s04.u06.s06.u08.cell_z); w.route+=10;
    w.record->u2C.s2C.view_a = (uint16_t)w.turn; w.record->u2C.s2C.view_b = (uint16_t)w.x; w.record->u30.s30.view_c = (uint16_t)w.y; w.record->u30.s30.view_d = (uint16_t)w.z; w.record->view_e = w.rate; w.record->view_link = 255; memory_bit(h, &w.record->u00.s00.u00.s00.flags, 0, FC_MEMORY_BIT_CLEAR); goto finish_pending;
track_target:
    w.record->u00.s00.u00.head = (uint16_t)(w.record->u00.s00.u00.head|1); working_byte(&w.value,h,FC_VALUE_BYTE,(uint8_t)(w.record->view_link)); w.value=narrow_word(w.value,w.value&0x7f);
    w.value=narrow_word(w.value,(uint16_t)(w.value<<8)); working_add_word(&w.value,h,FC_VALUE_ADD_WORD,(uint16_t)(w.value));
    if(!(uint16_t)w.value) {
working_byte(&w.speed,h,FC_SPEED_BYTE,(uint8_t)(((w.record->object_type==0) ? native_game_image.mission_flags_b[0] : native_game_image.mission_flags_b[1]))); if((uint8_t)w.speed) goto selected_control_target;
    }
    w.viewer=((uint8_t *)&native_game_image.control[0]); w.viewer+=(int32_t)(int16_t)w.value;
    if(!((w.record->u00.s00.u00.s00.flags & (1u << 6)) != 0)) memory_bit(h, &w.record->u00.s00.u00.s00.flags, 7, FC_MEMORY_BIT_CLEAR);
    const ControlRecord *viewer_now=((ControlRecord *)w.viewer);
    w.record->u2C.s2C.view_a = viewer_now->u04.s04.u06.s06.u06.cell_x; w.record->u2C.s2C.view_b = viewer_now->u04.s04.u06.s06.u08.cell_z; w.record->u30.s30.view_c = ((uint16_t)viewer_now->u0A.s0A.x_fraction); w.record->u30.s30.view_d = ((uint16_t)viewer_now->z_fraction); w.record->view_e = ((uint32_t)viewer_now->height); goto keep_record;
selected_control_target:
    w.viewer=((uint8_t *)&native_game_image.slot_table); w.speed=narrow_byte(w.speed,(uint8_t)(w.speed-1));
    w.speed=narrow_word(w.speed,(uint16_t)(int16_t)(int8_t)w.speed); w.speed=narrow_word(w.speed,(uint16_t)(w.speed<<6)); w.viewer+=(int32_t)(int16_t)w.speed;
    ControlRecord *target_viewer_ref = ((ControlRecord *)w.viewer);
    working_long(&w.x,h,FC_X_LONG,0); working_long(&w.z,h,FC_Z_LONG,0); working_word(&w.x,h,FC_X_WORD,(uint16_t)(target_viewer_ref->u30.s30.view_c)); working_word(&w.z,h,FC_Z_WORD,(uint16_t)(target_viewer_ref->u30.s30.view_d)); w.record->u2C.s2C.view_a = (uint16_t)w.x; w.record->u2C.s2C.view_b = (uint16_t)w.z;
    w.x=narrow_word(w.x,(uint16_t)(w.x<<6)); w.z=narrow_word(w.z,(uint16_t)(w.z<<6));
    w.x=swap_words(w.x); w.z=swap_words(w.z);
    w.value=target_viewer_ref->u00.f00l; w.speed=target_viewer_ref->u04.f04l; w.turn=((uint32_t)target_viewer_ref->u04.s04.u06.s06.u08.cell_z<<16)|(target_viewer_ref->u0A.f0Al>>16);
    w.x+=w.value; w.z+=w.turn; working_long(&w.y,h,FC_Y_LONG,(uint32_t)(w.speed));
    w.value=shift_right(w.value,8); w.speed=shift_right(w.speed,8); w.turn=shift_right(w.turn,8);
    w.record->u30.s30.view_c = (uint16_t)w.value; w.record->u30.s30.view_d = (uint16_t)w.turn; w.record->view_e = w.speed; working_word(&w.value,h,FC_VALUE_WORD,0x4800);
    negative=native_sub_sign32((int32_t)w.x,((int32_t)w.record->u14.position_x))<0; operand=w.record->u14.position_x; w.x-=operand; if(negative) { w.x=0u-w.x; }
if((int32_t)w.x>(int32_t)w.value) goto distant_control_target;
    negative=native_sub_sign32((int32_t)w.y,w.record->position_y)<0; operand=((uint32_t)w.record->position_y); w.y-=operand; if(negative) { w.y=0u-w.y; }
if((int32_t)w.y>(int32_t)w.value) goto distant_control_target;
    negative=native_sub_sign32((int32_t)w.z,((int32_t)w.record->position_z))<0; operand=w.record->position_z; w.z-=operand; if(negative) { w.z=0u-w.z; }
if((int32_t)w.z>(int32_t)w.value) goto distant_control_target;
    memory_bit(h, &w.record->u00.s00.u02.s02.f03, 0, FC_MEMORY_BIT_SET); goto keep_record;
distant_control_target:
    if(((w.record->u00.s00.u02.s02.f03 & (1u << 0)) != 0)) memory_bit(h, &w.record->status, 5, FC_MEMORY_BIT_SET); goto keep_record;
clear_record:
    w.record->u00.s00.u00.head = 0; native_game_image.update_mask = 12; working_long(&w.value,h,FC_VALUE_LONG,0); goto done;
finish_pending:
    native_game_image.fire_record_pending = 0;
keep_record:
    working_long(&w.value,h,FC_VALUE_LONG,1);
done:
    return w;
}
