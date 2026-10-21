#include "math/integer.h"
/* Complete original main-loop control/flight owners and their real consumers.
 * Source-width arithmetic and actual child outputs remain part of behavior. */
#include "flight/main_loop_flight_controls.h"
#include "flight/simulation_time.h"
#include "flight/frame_layouts.h"
#include "game/records.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include <stdlib.h>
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
static gaddr lookup(const FlightHooks *h,gaddr a) { return a; }
static uint16_t value_word(const FlightHooks *h,gaddr a) { uint16_t v=GAME_WORD(a); return v; }
static uint8_t value_byte(const FlightHooks *h,gaddr a) { uint8_t v=GAME_BYTE(a); return v; }
static uint32_t value_long(const FlightHooks *h,gaddr a) { uint32_t v=GAME_LONG(a); return v; }
static void byte(const FlightHooks *h,gaddr a,uint8_t v) { GAME_BYTE(a) = v; }
static void word(const FlightHooks *h,gaddr a,uint16_t v) { GAME_WORD(a) = v; }
static void longword(const FlightHooks *h,gaddr a,uint32_t v) { GAME_LONG(a) = v; }
static int test_byte(const FlightHooks *h,gaddr a) { uint8_t v=GAME_BYTE(a); return v!=0; }
static int test_word(const FlightHooks *h,gaddr a) { uint16_t v=GAME_WORD(a); return v!=0; }
static int bit(const FlightHooks *h,uint32_t v,unsigned index) { return (v&(1u<<index))!=0; }
static uint8_t memory_bit(const FlightHooks *h, uint8_t *a, unsigned index, enum FlightPhase phase) {
    uint8_t old=*a,v=phase==FC_MEMORY_BIT_SET?(uint8_t)(old|(1u<<index)):phase==FC_MEMORY_BIT_CLEAR?(uint8_t)(old&~(1u<<index)):(uint8_t)(old^(1u<<index));
    *a = v; return old;
}
static void add_word(const FlightHooks *h,gaddr a,uint16_t n) { uint16_t v=GAME_WORD(a); GAME_WORD(a) = (uint16_t)(v+n); }
static void add_long(const FlightHooks *h,gaddr a,uint32_t n) { uint32_t v=GAME_LONG(a); GAME_LONG(a) = v+n; }
static void subtract_long(const FlightHooks *h,gaddr a,uint32_t n) { uint32_t v=GAME_LONG(a); GAME_LONG(a) = v-n; }
static void and_byte(const FlightHooks *h,gaddr a,uint8_t mask) { byte(h,a,GAME_BYTE(a)&mask); }
static void or_byte(const FlightHooks *h,gaddr a,uint8_t mask) { byte(h,a,GAME_BYTE(a)|mask); }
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
    gaddr p40,p44,p48,p52;          /* pointers to the record's flag words and gates */
    uint8_t b54;
} FlightControlLocals;
void advance_main_loop_flight_controls(const FlightHooks *h) {
    FlightWorking w={0}; gaddr record;
 gaddr pointer; uint16_t index,v; uint8_t code,status; uint32_t n,m,threshold,base; unsigned i,scale,filtered=0;
    index=native_game_image.page.c4.vars.u59B4.stream_mode; base=0xc46184u+((uint32_t)(int32_t)(int16_t)index<<9);

    FlightControlLocals f={0};
    f.w36 = index; native_game_image.page.c1.vars.current_record = base; f.p40 = base;
    native_game_image.page.c4.vars.view_rotate_0a = ((uint16_t)CONTROL_RECORD(base)->f96); native_game_image.page.c4.vars.view_rotate_0a = ((uint16_t)CONTROL_RECORD(base)->f96); native_game_image.page.c4.vars.view_rotate_0c = ((uint16_t)CONTROL_RECORD(base)->f9C); native_game_image.page.c4.vars.view_rotate_0e = ((uint16_t)CONTROL_RECORD(base)->fA2);
    f.w34 = (uint16_t)(0u-CONTROL_RECORD(base)->f6E); f.p44 = base+2; f.p48 = base+4; f.p52 = base+32;
    w.record= CONTROL_RECORD(base);
    w.value=(uint32_t)(int32_t)(int16_t)(0u-CONTROL_RECORD(base)->f6E);
    w.z=(uint32_t)(int32_t)CONTROL_RECORD(base)->f96;
    w.rate=(uint32_t)(int32_t)CONTROL_RECORD(base)->f9C;
    w.depth=(uint32_t)(int32_t)CONTROL_RECORD(base)->fA2;
    consume_input(h,FC_NORMALISE_CONTROL,w);
    f.w2=native_game_image.page.c4.vars.normalized[0]; f.w4=native_game_image.page.c4.vars.normalized[1]; f.w6=native_game_image.page.c4.vars.normalized[2];
    pointer=lookup(h,f.p44); v=value_word(h,pointer);
    if(!bit(h,v,7)) {
        record=lookup(h,native_game_image.page.c1.vars.current_record); n=value_long(h,record+62); n=shift_right(n,2);
        m=CONTROL_RECORD(record)->f46; m=shift_right(m,2);
        f.w8=(uint16_t)n; f.w12=(uint16_t)m;
        if((native_game_image.page.c4.vars.scene_root_ready != 0) && !f.w36) {
            n=value_long(h,record+62); n=shift_right(n,6);
            m=CONTROL_RECORD(record)->f46; m=shift_right(m,6);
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
    record=lookup(h,native_game_image.page.c1.vars.current_record); n=value_long(h,record+66); n=shift_right(n,2); f.w10=(uint16_t)n;
    if((native_game_image.page.c4.vars.scene_root_ready != 0) && !f.w36) { f.w10=(uint16_t)((int16_t)n>>4); }
    v=f.w4; m=f.w10; 
    w.value=sign_word(v);w.speed=sign_word(m);
    if(quarter_attenuator(w.value,w.speed)) filtered|=2;
    w=consume_input(h,FC_ATTENUATE_Y,w); code=native_game_image.page.c4.vars.command_status_byte_05; f.w4=(uint16_t)w.value;
    if(!bit(h,code,0)) { record=lookup(h,native_game_image.page.c1.vars.current_record); v=CONTROL_RECORD(record)->f76; f.w4=(uint16_t)(f.w4+v); }
    scale=2;
publish_motion:
    n=sign_word(f.w2); n<<=scale;
    m=sign_word(f.w4); m<<=scale;
    threshold=sign_word(f.w6); threshold<<=scale;
    f.d28=scale==2?0x6000:0x60000; f.lane[0]=n; f.lane[1]=m; f.lane[2]=threshold;
    if(scale==2 && (native_game_image.page.c4.vars.scene_root_ready != 0) && !f.w36) { scale=6; goto publish_motion; }
    for(i=0;i<3;++i) {
        n=f.lane[i]; n=0u-n;
        record=lookup(h,native_game_image.page.c1.vars.current_record);
        /* C149BE/attenuate_offset: retime the missile's quarter-filter lanes.
         * Grounded X/Z and the small-value source branches bypass it. */
        if((CONTROL_RECORD(record)->f62&0xf0)==0 && (filtered&(1u<<i)) && native_simulation_time_active()) {
            int32_t motion;
            n=(uint32_t)native_simulation_velocity_response(record+62+4*i,CONTROL_RECORD(record)->velocity[i],(int32_t)n,&motion);
            f.lane[i]=0u-(uint32_t)motion;
        }
        longword(h,record+62+4*i,n);
    }
    if((native_game_image.page.c4.vars.post_input_event != 0)) { f.d28=0; f.lane[1]=0; }
    if(!f.w36) {
        code=((uint8_t)native_game_image.page.c4.vars.command_status_byte_05);
        if(code==3) { n=f.d28; f.lane[1]-=n; }
        else { code=((uint8_t)native_game_image.page.c4.vars.command_status_byte_05); if(code==1) { n=f.d28; f.lane[1]+=n; } }
    }
    pointer=lookup(h,f.p48); status=value_byte(h,pointer); status&=0xc0;
    if(status) {
        record=lookup(h,native_game_image.page.c1.vars.current_record); code=value_byte(h,record+124); code&=0x70;
        if(code) { threshold=750; record=lookup(h,native_game_image.page.c1.vars.current_record); }
        else { code=value_byte(h,record+98); threshold=code==20?2700:1800; if(code!=20) record=lookup(h,native_game_image.page.c1.vars.current_record); }
        v=value_word(h,record+78); n=sign_word(v); n<<=8;
n+=threshold; f.d32=n;
        if((int32_t)n<(int32_t)threshold) f.d32=threshold;
    } else {
        record=lookup(h,native_game_image.page.c1.vars.current_record); code=value_byte(h,record+98); code&=0xf0;
        if(!code) f.d32=0xfffffe00;
        else {
            record=lookup(h,native_game_image.page.c1.vars.current_record); code=value_byte(h,record+124); code&=0x70;
            if(code) f.d32=750;
            else { code=value_byte(h,record+98); f.d32=code==20?2700:1800; }
        }
    }
    record=lookup(h,native_game_image.page.c1.vars.current_record); n=value_long(h,record+24);
    n+=(uint32_t)native_simulation_delta(record+24,(int32_t)(0u-f.lane[1]));
    record=lookup(h,native_game_image.page.c1.vars.current_record); longword(h,record+24,n); threshold=f.d32; 
    if((int32_t)n>(int32_t)threshold) goto airborne;
    pointer=lookup(h,f.p52); code=value_byte(h,pointer); byte(h,pointer,code&0xfb);
    record=lookup(h,native_game_image.page.c1.vars.current_record); code=value_byte(h,record+98); code&=0xf0;
    if(code) { record=lookup(h,native_game_image.page.c1.vars.current_record); longword(h,record+24,threshold); }
    pointer=lookup(h,f.p48); code=value_byte(h,pointer); code&=0xc0;
    if(!code) {
        pointer=lookup(h,f.p44); v=value_word(h,pointer);
        if(bit(h,v,7)) { record=lookup(h,native_game_image.page.c1.vars.current_record); v=value_word(h,record+76); v&=7; if(v) goto grounded; }
        consume_input(h,FC_PROBE_CONTROL,w); pointer=lookup(h,f.p48); code=value_byte(h,pointer);
        if(bit(h,code,1)) {
            record=lookup(h,native_game_image.page.c1.vars.current_record); code=value_byte(h,record+124); f.b54=code; 
            if(!(code&0x70)) {
                code=f.b54; record=lookup(h,native_game_image.page.c1.vars.current_record); byte(h,record+124,code|0x80);
                if(!f.w36) { pointer=lookup(h,f.p52); code=value_byte(h,pointer); byte(h,pointer,code|1); }
            }
        }
    }
grounded:
    if(f.w36) { pointer=lookup(h,f.p44); v=value_word(h,pointer); word(h,pointer,v|0x80); goto check_ground_speed; }
    pointer=lookup(h,f.p40); v=value_word(h,pointer); if(bit(h,v,9)) goto advance_contact_timer;
    pointer=lookup(h,f.p44); v=value_word(h,pointer); if(bit(h,v,7)) goto continuing_contact;
word(h,pointer,v|0x80); record=lookup(h,native_game_image.page.c1.vars.current_record); word(h,record+38,0);
    consume_input(h,FC_SAMPLE_TOUCHDOWN,w); native_game_image.page.c4.vars.menu_time_optional = (uint32_t)(native_game_image.page.c4.vars.readout_sample); native_game_image.page.c4.vars.command_status_byte_05 = (uint8_t)(0); native_game_image.page.c4.vars.redraw_keep_state = (uint8_t)(1);
    v=f.w4;
    if((int16_t)v>=0x240) {
        code=((uint8_t)native_game_image.page.c4.vars.player_flags_b); if(code) goto clear_inherited_height;
        pointer=lookup(h,f.p40); v=value_word(h,pointer); word(h,pointer,v|0x200);
        record=lookup(h,native_game_image.page.c1.vars.mode_table); v=value_word(h,record+70); ++v;
        record=lookup(h,native_game_image.page.c1.vars.mode_table); word(h,record+70,v); native_game_image.page.c4.vars.mode_table_changed = (uint8_t)(1); native_game_image.page.c4.vars.player_phase = (uint8_t)(4); goto clear_inherited_height;
    }
    if(!(native_game_image.page.c4.vars.player_stick_09 != 0)) goto clear_inherited_height;
    word(h,0xc461f0u,native_game_image.page.c4.vars.player_stick_09); native_game_image.page.c4.vars.fire_state = (uint8_t)(0xfe); pointer=lookup(h,f.p48); code=value_byte(h,pointer);
    if(!bit(h,code,1)) { record=lookup(h,native_game_image.page.c1.vars.current_record); code=value_byte(h,record+124); code&=0x70; if(!code) goto touchdown_tone; }
    record=lookup(h,native_game_image.page.c1.vars.current_record); v=value_word(h,record+110);
    if((int16_t)v>=0x3c0) { pointer=lookup(h,f.p44); v=value_word(h,pointer); word(h,pointer,v|0x1000); native_game_image.page.c4.vars.history_record = (uint16_t)(native_game_image.page.c4.vars.script_record); }
touchdown_tone:
    v=f.w4; consume_input(h,(int16_t)v>0x180?FC_TOUCHDOWN_FAST_TONE:FC_TOUCHDOWN_SLOW_TONE,w); goto clear_inherited_height;
continuing_contact:
    v=((uint16_t)native_game_image.page.c4.vars.player_stick_09);
    if(v) {
        v=((uint16_t)native_game_image.page.c4.vars.update_display_flags); if(!bit(h,v,1)) goto clear_inherited_height;
        native_game_image.page.c4.vars.redraw_keep_state = (uint8_t)(3); memory_bit(h, GAME_IMAGE_AT(0xc45b56u), 1, FC_MEMORY_BIT_SET); native_game_image.page.c4.vars.update_display_flags = (uint16_t)(v&0xfffd); goto clear_inherited_height;
    }
    v=((uint16_t)native_game_image.page.c4.vars.update_display_flags);
    if(!bit(h,v,1)) {
native_game_image.page.c4.vars.redraw_keep_state = (uint8_t)(4); v=((uint16_t)native_game_image.page.c4.vars.status_ca);
        if(bit(h,v,8)) {
native_game_image.page.c4.vars.status_ca = (uint16_t)(v&0xfeff); pointer=lookup(h,f.p48); code=value_byte(h,pointer);
            if(bit(h,code,2)) consume_input(h,FC_RESET_CONTROL,w);
            else { pointer=lookup(h,f.p44); v=value_word(h,pointer); v&=0xc000; if(v==0xc000) consume_input(h,FC_RESET_CONTROL,w); }
        }
        v=((uint16_t)native_game_image.page.c4.vars.update_display_flags); native_game_image.page.c4.vars.update_display_flags = (uint16_t)(v|2);
    }
    n=((uint32_t)native_game_image.page.c4.vars.matrix_side_metric); if(n) goto clear_inherited_height;
    v=((uint16_t)native_game_image.page.c4.vars.message_state); native_game_image.page.c4.vars.message_state = (uint16_t)(v|0x4000); goto clear_inherited_height;
advance_contact_timer:
    pointer=lookup(h,f.p40); v=value_word(h,pointer); if(bit(h,v,9)) goto clear_inherited_height;
    v=((uint16_t)native_game_image.page.c4.vars.message_state); if(!bit(h,v,14)) goto clear_inherited_height;
    n=((uint32_t)native_game_image.page.c4.vars.matrix_side_metric); n+=400; native_game_image.page.c4.vars.matrix_side_metric = (int32_t)(n);
    if((int32_t)n<0x61a80000) { v=value_word(h,0xc458d0u); if(!bit(h,v,4)) { word(h,0xc458d0u,v|16); } }
    else {
        v=((uint16_t)native_game_image.page.c4.vars.message_state); native_game_image.page.c4.vars.message_state = (uint16_t)(v&0xbfff);
        v=value_word(h,0xc458d0u); word(h,0xc458d0u,v&0xffef); native_game_image.page.c4.vars.matrix_side_metric = (int32_t)(0x61a80000);
    }
clear_inherited_height:
    longword(h,0xc461c6u,0);
check_ground_speed:
    record=lookup(h,native_game_image.page.c1.vars.current_record); v=value_word(h,record+110); if((int16_t)v>=0x3c0) return;
    pointer=lookup(h,f.p44); v=value_word(h,pointer); word(h,pointer,v&0xefff); return;
airborne:
    pointer=lookup(h,f.p44); v=value_word(h,pointer);
    if(!bit(h,v,7)) {
        n=((uint32_t)native_game_image.page.c4.vars.reference_18); record=lookup(h,native_game_image.page.c1.vars.current_record); m=((uint32_t)CONTROL_RECORD(record)->position_y); 
        if((int32_t)m>(int32_t)n) { record=lookup(h,native_game_image.page.c1.vars.current_record); longword(h,record+24,n); } return;
    }
word(h,pointer,v&0xff7f); pointer=lookup(h,f.p48); code=value_byte(h,pointer);
    if(bit(h,code,3)) { byte(h,pointer,code&0xf7); native_game_image.page.c4.vars.redraw_keep_state = (uint8_t)(4); }
    if(!f.w36) {
        consume_input(h,FC_SAMPLE_TAKEOFF,w); n=((uint32_t)native_game_image.page.c4.vars.menu_time_optional); m=native_game_image.page.c4.vars.readout_sample; m-=n;
        native_game_image.page.c4.vars.menu_time_optional = (uint32_t)(m); add_long(h,0xc45910u,m); native_game_image.page.c4.vars.menu_time_optional = (uint32_t)(0);
        record=lookup(h,native_game_image.page.c1.vars.current_record); code=value_byte(h,record+33); record=lookup(h,native_game_image.page.c1.vars.current_record); byte(h,record+33,code|1);
        pointer=lookup(h,f.p44); v=value_word(h,pointer); word(h,pointer,v&0xefff);
        v=((uint16_t)native_game_image.page.c4.vars.update_display_flags); native_game_image.page.c4.vars.update_display_flags = (uint16_t)(v&0xfffd);
        v=((uint16_t)native_game_image.page.c4.vars.status_ca); native_game_image.page.c4.vars.status_ca = (uint16_t)(v|0x100);
    } else consume_input(h,FC_REQUEST_CONTROL,w);
    pointer=lookup(h,f.p48); code=value_byte(h,pointer); byte(h,pointer,code&0xfd);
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
    native_game_image.page.c4.vars.normalized[0] = (uint16_t)w.z; native_game_image.page.c4.vars.normalized[1] = (uint16_t)w.rate; native_game_image.page.c4.vars.normalized[2] = (uint16_t)w.depth;
}
static void working_byte(uint32_t *field,const FlightHooks *h,enum FlightPhase p,uint8_t v) { *field=narrow_byte(*field,v); }
static void working_word(uint32_t *field,const FlightHooks *h,enum FlightPhase p,uint16_t v) { *field=narrow_word(*field,v); }
static void working_long(uint32_t *field,const FlightHooks *h,enum FlightPhase p,uint32_t v) { *field=v; }
static void working_add_word(uint32_t *field,const FlightHooks *h,enum FlightPhase p,uint16_t v) { *field=narrow_word(*field,(uint16_t)(*field+v)); }
static void working_sub_word(uint32_t *field,const FlightHooks *h,enum FlightPhase p,uint16_t v) { *field=narrow_word(*field,(uint16_t)(*field-v)); }
static int byte_bit(const FlightHooks *h,gaddr a,unsigned n) { return bit(h,GAME_BYTE(a),n&7u); }
/* C23A7E includes its earlier return arms and the complete C243F2 target tail.
 * Working values have named roles; arithmetic remains source-width and every
 * actual child reloads the values and record cursors it really returns. */
FlightWorking advance_main_loop_flight_record(FlightWorking w,const FlightHooks *h) {
    uint32_t saved_value,saved_speed,saved_turn,old,operand; uint16_t value; uint8_t code; int negative; gaddr p;
#define B(field,phase,v) working_byte(&w.field,h,phase,(uint8_t)(v))
#define W(field,phase,v) working_word(&w.field,h,phase,(uint16_t)(v))
#define L(field,phase,v) working_long(&w.field,h,phase,(uint32_t)(v))
#define AW(field,phase,v) working_add_word(&w.field,h,phase,(uint16_t)(v))
#define SW(field,phase,v) working_sub_word(&w.field,h,phase,(uint16_t)(v))
    if((native_game_image.page.c4.vars.post_input_event != 0)) goto keep_record;
    B(value,FC_VALUE_BYTE,w.record->f62); w.value=narrow_byte(w.value,w.value&0xf0); 
    if(!(uint8_t)w.value) goto unclassified_record;
if((uint8_t)w.value==0x30) goto autonomous_motion;
if((uint8_t)w.value==0x20) goto keep_record;
    value=w.record->f4C; w.record->f4C = (uint16_t)(value+native_simulation_delta(CONTROL_ADDR(w.record)+76,-1));
    if(!byte_bit(h,CONTROL_ADDR(w.record),4) || !(native_game_image.page.c4.vars.menu_context_flag_02 != 0)) goto keep_record;
    if(((w.record->status & (1u << 1)) != 0)) {
        (w.record->view_e = 0); (w.record->u2C.s2C.view_a = w.record->u04.s04.u06.s06.u06.cell_x); (w.record->u2C.s2C.view_b = w.record->u04.s04.u06.s06.u08.cell_z); (w.record->u30.s30.view_c = ((uint16_t)w.record->u0A.s0A.x_fraction)); (w.record->u30.s30.view_d = ((uint16_t)w.record->z_fraction));
        W(value,FC_VALUE_WORD,w.record->f6C);
        /* C23A7E damaged-aircraft slew: scale the constant rate before its
         * endpoint clamp. Scaling a clamped increment creates a false decay. */
        if((int16_t)w.value<=0x1200) { AW(value,FC_VALUE_ADD_WORD,(uint16_t)native_simulation_delta(CONTROL_ADDR(w.record)+108,0x90)); if((int16_t)w.value>0x1200) W(value,FC_VALUE_WORD,0x1200); }
        else { SW(value,FC_VALUE_SUB_WORD,(uint16_t)-native_simulation_delta(CONTROL_ADDR(w.record)+108,-0x90)); if((int16_t)w.value<0x1200) W(value,FC_VALUE_WORD,0x1200); }
        (w.record->f6C = (uint16_t)w.value); (w.record->f6E = (uint16_t)w.value); (w.record->u00.s00.u02.f02w = w.record->u00.s00.u02.f02w&0xdff7); goto keep_record;
    }
    if(((w.record->u00.s00.u02.s02.f02b & (1u << 0)) != 0)) goto route_motion;
    value=w.record->u2C.s2C.view_a; if((int16_t)value<0) goto route_motion;
    w=consume_input(h,FC_CLASSIFY_RECORD,w); W(turn,FC_TURN_WORD,w.record->f6C);
    if(w.record->view_link==255) {
if(w.record->f62!=20) goto default_heading;
        W(speed,FC_SPEED_WORD,w.record->u00.s00.u02.f02w); w.speed=narrow_word(w.speed,w.speed&0x80);
        if((uint16_t)w.speed) { W(speed,FC_SPEED_WORD,w.record->f6C); if((int16_t)w.speed<0x100) goto no_heading; w.speed=narrow_word(w.speed,(uint16_t)((int16_t)w.speed>>1)); goto blend_heading; }
        W(speed,FC_SPEED_WORD,0x1680); if(w.record->height>0x6c0) goto minimum_heading;
        code=w.record->f7C; if((int8_t)code<0) memory_bit(h, &w.record->f7C, 7, FC_MEMORY_BIT_CHANGE);
        W(speed,FC_SPEED_WORD,0x600); goto minimum_heading;
    }
    w.auxiliary=0xc46184u; B(speed,FC_SPEED_BYTE,w.record->view_link);
    if((uint8_t)w.speed!=255) {
        w.speed=narrow_word(w.speed,w.speed&0x7f); w.speed=narrow_word(w.speed,(uint16_t)(w.speed<<8));
        AW(speed,FC_SPEED_ADD_WORD,w.speed); w.auxiliary+=(uint32_t)(int32_t)(int16_t)w.speed;
        if(!((w.record->u00.s00.u00.s00.flags & (1u << 6)) != 0)) { (w.record->view_link = 0x80); w.auxiliary=0xc46184u; }
    }
    W(speed,FC_SPEED_WORD,CONTROL_RECORD(w.auxiliary)->f6C); W(value,FC_VALUE_WORD,w.speed);
    if(((w.record->u04.s04.u04.s04.state & (1u << 5)) != 0)) {
if(w.record->f4A<=0x240) goto double_heading;
if(w.record->f4A>=0x600) goto reduce_heading; goto minimum_heading;
    }
    if(!((w.record->u00.s00.u02.s02.f02b & (1u << 0)) != 0)) {
        B(x,FC_X_BYTE,w.record->u04.s04.u04.s04.kind); if((uint8_t)w.x) { if((uint8_t)w.x!=1) {
if(w.record->f4A<=0x360) goto minimum_heading;
if((uint8_t)w.x==6) goto double_heading; goto reduce_heading;
        } }
    }
    B(x,FC_X_BYTE,w.record->f64); w.x=narrow_word(w.x,w.x&0x60);
if(w.record->f4A<0x180) goto reduce_heading;
if((uint16_t)w.x!=0x60) goto check_reduced_heading;
double_heading:
    ((void)0); if(w.record->f4A>=0x300) goto default_heading;
    AW(speed,FC_SPEED_ADD_WORD,w.speed); if((int16_t)w.speed<=0x1bc0) goto minimum_heading;
default_heading:
    ((void)0); if(w.record->f62==21) { W(speed,FC_SPEED_WORD,0x1ec0); goto minimum_heading; }
    if(((w.record->u00.s00.u00.s00.flags & (1u << 3)) != 0)) W(speed,FC_SPEED_WORD,0x15c0); else W(speed,FC_SPEED_WORD,0x1d40); goto minimum_heading;
check_reduced_heading:
    ((void)0); if(w.record->f4A>0x300) goto minimum_heading;
reduce_heading:
    W(value,FC_VALUE_WORD,w.speed); w.value=narrow_word(w.value,(uint16_t)((int16_t)w.value>>3));
    if((int16_t)w.value>=0x420) W(value,FC_VALUE_WORD,0x420); SW(speed,FC_SPEED_SUB_WORD,w.value);
minimum_heading:
    ((void)0); if((int16_t)w.speed<=0x900) W(speed,FC_SPEED_WORD,0x900);
blend_heading:
    AW(speed,FC_SPEED_ADD_WORD,w.turn); w.speed=narrow_word(w.speed,(uint16_t)((int16_t)w.speed>>1)); W(value,FC_VALUE_WORD,w.speed); W(x,FC_X_WORD,0x90); W(y,FC_Y_WORD,w.x);
    negative=(int32_t)(int16_t)w.value-(int16_t)w.turn<0; SW(value,FC_VALUE_SUB_WORD,w.turn);
    if(negative) { w.value=narrow_word(w.value,(uint16_t)(0u-w.value)); w.y=narrow_word(w.y,(uint16_t)(0u-w.y)); }
if((int16_t)w.value>=(int16_t)w.x) { AW(turn,FC_TURN_ADD_WORD,w.y); W(speed,FC_SPEED_WORD,w.turn); }
if((int16_t)w.speed==(int16_t)w.record->f6C) goto unchanged_heading;
    L(turn,FC_TURN_LONG,(int16_t)w.speed<(int16_t)w.record->f6C?2:1); goto publish_heading;
no_heading:
    (w.record->f2B = 0);
unchanged_heading:
    L(turn,FC_TURN_LONG,0);
publish_heading:
    B(value,FC_VALUE_BYTE,w.record->controls); w.value=narrow_byte(w.value,w.value&0xfc); w.value=narrow_byte(w.value,w.value|w.turn); (w.record->controls = (uint8_t)w.value);
route_motion:
    if((native_game_image.page.c4.vars.post_input_event != 0)) goto keep_record;
if(w.record->u04.s04.u04.s04.kind!=8) goto select_record_reference;
    if(((w.record->u00.s00.u02.s02.f02b & (1u << 0)) != 0)) goto select_record_reference;
if(w.record->f4A>0x480) goto select_record_reference;
    L(value,FC_VALUE_LONG,0); B(value,FC_VALUE_BYTE,w.record->f3A); AW(value,FC_VALUE_ADD_WORD,w.value);
    w.route=0xc295e0u; w.route+=(uint32_t)(int32_t)rd_s16(GAME_ADDR(Shape_w0_l0_w2_and_9_more_f09e51, w.route, u00.s00.w0) + (uint32_t)(int32_t)(int16_t)w.value);
    for(;;) {
        const RouteRow *row=GAME_REF(RouteRow, w.route);
        L(value,FC_VALUE_LONG,row->u0.pair_ab);
        if(w.value==w.record->u2C.view_pair_ab) { L(value,FC_VALUE_LONG,row->u4.pair_cd); if(w.value==w.record->u30.view_pair_cd) break; }
        w.route+=10; value=row[1].u0.s0.head;
        if((int16_t)value<0) { native_game_image.page.c4.vars.error_code = (uint16_t)(0x35); w=consume_input(h,FC_ROUTE_FAULT,w); goto select_record_reference; }
    }
    const RouteRow *found=GAME_REF(RouteRow, w.route);   /* the row after it holds the heading words */
    value=found[1].u0.s0.head;
    if((int16_t)value<0) { if(!(memory_bit(h, &w.record->u00.s00.u00.s00.flags, 7, FC_MEMORY_BIT_CLEAR)&0x80)) goto select_record_reference;
if(w.record->f62==21) word(h,CONTROL_ADDR(w.record),w.record->u00.s00.u00.head|0x200); }
    else {
w.value=sign_word(found[1].u0.s0.head); w.speed=sign_word(((uint16_t)found[1].u0.s0.speed)); w.turn=sign_word(((uint16_t)found[1].u4.s4.turn)); w.x=sign_word(found[1].u4.s4.x); w.y=sign_word(found[1].y);
        w.record->u2C.s2C.view_a = (uint16_t)w.value; w.record->u2C.s2C.view_b = (uint16_t)w.speed; w.record->u30.s30.view_c = (uint16_t)w.turn; w.record->u30.s30.view_d = (uint16_t)w.x;
        w.y=sign_word(w.y); (w.record->view_e = w.y); (w.record->f4A = 0x7fff);
    }
select_record_reference:
    ((void)0); if(w.record->u04.s04.u04.s04.kind==8) goto finish_view_status;
    W(value,FC_VALUE_WORD,w.record->u00.s00.u00.head); W(speed,FC_SPEED_WORD,w.value); w.value=narrow_word(w.value,w.value&8);
    if((uint16_t)w.value) { w.speed=narrow_word(w.speed,w.speed&2); if((uint16_t)w.speed) goto clear_reference_flag; goto keep_record; }
    w.viewer=0xc46184u; B(value,FC_VALUE_BYTE,w.record->view_link);
    if((uint8_t)w.value==255) goto select_nearest_reference;
    w.value=narrow_word(w.value,w.value&0x7f); w.value=narrow_word(w.value,(uint16_t)(w.value<<8)); AW(value,FC_VALUE_ADD_WORD,w.value);
    w.viewer+=(uint32_t)(int32_t)(int16_t)w.value; goto check_reference;
autonomous_motion:
    B(speed,FC_SPEED_BYTE,native_game_image.page.c4.vars.context_aux); w.speed=narrow_byte(w.speed,w.speed|native_game_image.page.c4.vars.post_input_event); if((uint8_t)w.speed) goto keep_record;
    W(speed,FC_SPEED_WORD,w.record->u00.s00.u00.head); w.speed=narrow_word(w.speed,w.speed&0x400);
    if((uint16_t)w.speed) { word(h,w.auxiliary+2,CONTROL_RECORD(w.auxiliary)->u00.s00.u02.f02w|32); goto clear_record; }
    w.value=((uint32_t)w.record->f3E); w.speed=w.record->f42; w.turn=w.record->f46;
    if(byte_bit(h,CONTROL_ADDR(w.record),7)) {
        W(x,FC_X_WORD,w.record->f4C);
        if((int16_t)w.x>0) { if((int16_t)w.x<5) { value=w.record->f4C; w.record->f4C = (uint16_t)(value+native_simulation_delta(CONTROL_ADDR(w.record)+76,-1)); } else (w.record->f4C = 4); }
        value=w.record->f4C;
        if((int16_t)value<=0) {

            if(w.record->f62==48 && !(native_game_image.page.c4.vars.sequence_phase != 0)) { if(w.record->f62==48) { native_game_image.page.c4.vars.sequence_phase = (uint8_t)(2); native_game_image.page.c4.vars.sequence_step = (int8_t)(4); } }
        }
if((int32_t)w.value<0xc0) { w.value+=12; }
        L(speed,FC_SPEED_LONG,0);
        if((int32_t)w.turn<=0) { ++w.turn; }
        else { --w.turn; } goto publish_autonomous_motion;
    }
    W(x,FC_X_WORD,w.record->f4C);
    if((int16_t)w.x<0) { (w.record->f4C += (uint16_t)native_simulation_delta(CONTROL_ADDR(w.record)+76,1)); L(rate,FC_RATE_LONG,6); goto check_motion_reset; }
    (w.record->f4C += (uint16_t)native_simulation_delta(CONTROL_ADDR(w.record)+76,1)); L(rate,FC_RATE_LONG,2); if(((int16_t)w.record->f4C)<3) goto decelerate_motion;
    L(rate,FC_RATE_LONG,3); if(w.record->f62!=48) goto decelerate_motion;
    W(y,FC_Y_WORD,native_game_image.page.c4.vars.control_records);
    if(!bit(h,w.y,6)) goto reset_motion;
    if(!bit(h,w.y,2)) goto check_motion_reset;
if(((int16_t)w.record->f4C)<5) goto reset_motion; goto decelerate_motion;
check_motion_reset:
    W(y,FC_Y_WORD,native_game_image.page.c4.vars.control_records); w.y=narrow_word(w.y,w.y&0x600); if((uint16_t)w.y) goto reset_motion;
if(w.record->position_y<0x2000) goto reset_motion;
if(((int16_t)w.record->f4C)<20) goto decelerate_motion;
reset_motion:
    saved_value=w.value; saved_speed=w.speed; saved_turn=w.turn;
    if((native_game_image.page.c4.vars.context_smooth != 0)) {
        W(speed,FC_SPEED_WORD,native_game_image.page.c4.vars.u59B4.stream_mode);
        if((int16_t)w.speed!=(int16_t)native_game_image.page.c4.vars.target_record) { w=consume_input(h,FC_REFRESH_VIEW,w); native_game_image.page.c4.vars.context_readouts = (uint8_t)(0); w=consume_input(h,FC_REFRESH_SCENE,w); }
    }
    w.value=saved_value; w.speed=saved_speed; w.turn=saved_turn;
decelerate_motion:
    L(y,FC_Y_LONG,w.value); if((int32_t)w.y<0) { w.y=0u-w.y; }
    L(z,FC_Z_LONG,w.turn); if((int32_t)w.z<0) { w.z=0u-w.z; }
if((int32_t)w.z<(int32_t)w.y) { old=w.y; w.y=w.z; w.z=old; }
    W(y,FC_Y_WORD,w.record->f4C); w.y=narrow_word(w.y,(uint16_t)(0u-w.y));
    negative=(int32_t)(int16_t)w.y+240<=0; w.y=narrow_word(w.y,(uint16_t)(w.y+240)); if(negative) W(y,FC_Y_WORD,0);
    w.y=sign_word(w.y); 
    if((int32_t)w.z>=(int32_t)w.y) {
        L(y,FC_Y_LONG,w.value); L(z,FC_Z_LONG,w.turn); w.y=shift_right(w.y,w.rate); w.value-=w.y;
        w.z=shift_right(w.z,w.rate); w.turn-=w.z;
    }

    if(((int16_t)w.record->f4C)>=3) { if((int32_t)w.speed>0) { w.speed-=960; goto publish_autonomous_motion; } }

    if((int32_t)w.speed>-768) { w.speed-=60; }
    else { w.speed+=0xfffffd00; w.speed=shift_right(w.speed,1); }
publish_autonomous_motion:
    w.value=native_simulation_long(CONTROL_ADDR(w.record)+62,((uint32_t)w.record->f3E),w.value);
    w.speed=native_simulation_long(CONTROL_ADDR(w.record)+66,w.record->f42,w.speed);
    w.turn=native_simulation_long(CONTROL_ADDR(w.record)+70,w.record->f46,w.turn);
    w.record->f3E = w.value; w.record->f42 = w.speed; w.record->f46 = w.turn;
if((int32_t)w.value<0) { w.value=0u-w.value; }
if((int32_t)w.speed<0) { w.speed=0u-w.speed; }
if((int32_t)w.turn<0) { w.turn=0u-w.turn; }

    if((int32_t)w.speed>(int32_t)w.value) { L(value,FC_VALUE_LONG,(int32_t)w.turn>(int32_t)w.speed?w.turn:w.speed); }
    else { if((int32_t)w.turn>(int32_t)w.value) L(value,FC_VALUE_LONG,w.turn); }
    w.value=shift_right(w.value,2); (w.record->f6E = (uint16_t)w.value); goto keep_record;
unclassified_record:
    if(!((w.record->u00.s00.u00.s00.flags & (1u << 6)) != 0)) return w;
    B(speed,FC_SPEED_BYTE,native_game_image.page.c4.vars.context_aux); w.speed=narrow_byte(w.speed,w.speed|native_game_image.page.c4.vars.post_input_event);
    if(!(uint8_t)w.speed) {
        value=w.record->f4C;const int32_t delta=native_simulation_delta(CONTROL_ADDR(w.record)+76,-1);
        w.record->f4C = (uint16_t)(value+delta);
        if((int32_t)(int16_t)value+delta<=0) goto clear_record;
    }
    W(speed,FC_SPEED_WORD,w.record->u00.s00.u00.head); w.speed=narrow_word(w.speed,w.speed&0x400);
    if(!(uint16_t)w.speed) { W(speed,FC_SPEED_WORD,w.record->f4C); if((int16_t)w.speed>=50) goto accelerate_heading;
if((int16_t)w.speed<12) word(h,CONTROL_ADDR(w.record),w.record->u00.s00.u00.head|0x400); }
    W(speed,FC_SPEED_WORD,0x3000); goto approach_heading;
selected_reference_heading:
    W(speed,FC_SPEED_WORD,0x4200);
approach_heading:
    (w.record->view_e = 0); W(value,FC_VALUE_WORD,w.record->f6C);
    /* C23A7E's unclassified-record missile slew: per-source-update rates,
     * not assignments. Scale before the target clamps, as for aircraft. */
    if((int16_t)w.value<=(int16_t)w.speed) { AW(value,FC_VALUE_ADD_WORD,(uint16_t)native_simulation_delta(CONTROL_ADDR(w.record)+108,0x240)); if((int16_t)w.value>(int16_t)w.speed) W(value,FC_VALUE_WORD,w.speed); }
    else { SW(value,FC_VALUE_SUB_WORD,(uint16_t)-native_simulation_delta(CONTROL_ADDR(w.record)+108,-0x240)); if((int16_t)w.value<(int16_t)w.speed) W(value,FC_VALUE_WORD,w.speed); }
    (w.record->f6C = (uint16_t)w.value); (w.record->f6E = (uint16_t)w.value); goto keep_record;
accelerate_heading:
    W(value,FC_VALUE_WORD,w.record->f6C); AW(value,FC_VALUE_ADD_WORD,(uint16_t)native_simulation_delta(CONTROL_ADDR(w.record)+108,0x1e0)); if((int16_t)w.value>0x4200) W(value,FC_VALUE_WORD,0x4200);
    (w.record->f6C = (uint16_t)w.value); (w.record->f6E = (uint16_t)w.value);
    if(!((w.record->u00.s00.u00.s00.flags & (1u << 1)) != 0)) goto track_target;
    word(h,CONTROL_ADDR(w.record),w.record->u00.s00.u00.head&0xfffe); if(!((w.record->u00.s00.u00.s00.flags & (1u << 3)) != 0)) goto track_target; goto select_reference_target;
clear_reference_flag:
    word(h,CONTROL_ADDR(w.record),w.record->u00.s00.u00.head&0xfffe); if(!((w.record->u00.s00.u00.s00.flags & (1u << 3)) != 0)) goto keep_record;
select_reference_target:
    W(value,FC_VALUE_WORD,((uint16_t)native_game_image.page.c4.vars.selected_record)); if((uint16_t)w.value==0xffff) goto selected_reference_heading;
if((uint16_t)w.value==native_game_image.page.c4.vars.script_record) goto selected_reference_heading;
    w.auxiliary=0xc46184u; w.auxiliary+=(uint32_t)(int32_t)(int16_t)w.value;
    (w.record->u2C.s2C.view_a = CONTROL_RECORD(w.auxiliary)->u04.s04.u06.s06.u06.cell_x); (w.record->u2C.s2C.view_b = CONTROL_RECORD(w.auxiliary)->u04.s04.u06.s06.u08.cell_z);
    w.turn=sign_word(((uint16_t)CONTROL_RECORD(w.auxiliary)->u0A.s0A.x_fraction)); w.x=sign_word(((uint16_t)CONTROL_RECORD(w.auxiliary)->z_fraction)); L(y,FC_Y_LONG,((uint32_t)CONTROL_RECORD(w.auxiliary)->height));
    w.record->u30.s30.view_c = (uint16_t)w.turn; w.record->u30.s30.view_d = (uint16_t)w.x; (w.record->view_e = w.y);
    w.value=narrow_word(w.value,(uint16_t)w.value>>8); w.value=narrow_word(w.value,(uint16_t)w.value>>1);
    w.value=narrow_byte(w.value,w.value|0x80); (w.record->view_link = (uint8_t)w.value); goto keep_record;
check_reference:
    ((void)0); if(w.record->f7A==5) (w.record->f7A = 3);
    if(!byte_bit(h,w.viewer+1,6)) goto resolve_zone;
    word(h,CONTROL_ADDR(w.record),w.record->u00.s00.u00.head|1); L(value,FC_VALUE_LONG,0xc46184u); if(w.value==w.viewer) goto prepare_view_projection;
select_nearest_reference:
    ((void)0); if(w.record->u04.s04.u04.s04.kind==8) goto prepare_view_projection;
    w.value=w.record->u14.position_x; w.speed=((uint32_t)w.record->position_y); w.turn=w.record->position_z;
    w.x=native_game_image.page.c4.vars.u6198.origin_root_preset; w.y=native_game_image.page.c4.vars.origin_root_preset_04; w.z=native_game_image.page.c4.vars.origin_root_preset_08;

    if(((int8_t)native_game_image.page.c4.vars.scene_dispatch_limit)>=3) L(rate,FC_RATE_LONG,0x300000);
    else { L(rate,FC_RATE_LONG,((int8_t)native_game_image.page.c4.vars.scene_dispatch_limit)>=2?0x240000:0x180000); }
    negative=native_sub_sign32((int32_t)w.x,(int32_t)w.value)<0; w.x-=w.value; if(negative) { w.x=0u-w.x; }
if((int32_t)w.x>(int32_t)w.rate) goto prepare_view_projection;
    negative=native_sub_sign32((int32_t)w.y,(int32_t)w.speed)<0; w.y-=w.speed; if(negative) { w.y=0u-w.y; }
if((int32_t)w.y>(int32_t)w.rate) goto prepare_view_projection;
    negative=native_sub_sign32((int32_t)w.z,(int32_t)w.turn)<0; w.z-=w.turn; if(negative) { w.z=0u-w.z; }
if((int32_t)w.z>(int32_t)w.rate) goto prepare_view_projection; (w.record->view_link = 0x80);
prepare_view_projection:
    W(value,FC_VALUE_WORD,w.record->u00.s00.u02.f02w); w.value=narrow_word(w.value,w.value&1);
    if((uint16_t)w.value) {
        if(byte_bit(h,CONTROL_ADDR(w.record)+100,8)) { W(y,FC_Y_WORD,((w.record->f64 & (1u << 1)) != 0)?0x60:0xffa0); L(x,FC_X_LONG,0); W(z,FC_Z_WORD,0xffd0); }
        else { W(x,FC_X_WORD,((w.record->f64 & (1u << 1)) != 0)?0xa8:0xffa0); L(y,FC_Y_LONG,0); W(z,FC_Z_WORD,0xffd0); }
    } else {
        W(x,FC_X_WORD,native_game_image.page.c4.vars.u58DA.stream_skip); w.x=narrow_word(w.x,w.x&255);
        if(!(uint16_t)w.x) {
            const ControlRecord *viewer_record=CONTROL_RECORD(w.viewer);   /* w.viewer holds still through this arm */
            B(x,FC_X_BYTE,20); B(y,FC_Y_BYTE,viewer_record->f28); if((int8_t)w.y<0) { w.y=narrow_byte(w.y,(uint8_t)(0u-w.y)); }

            if((int16_t)w.y<=(int16_t)w.x) { B(y,FC_Y_BYTE,viewer_record->f2A); if((int8_t)w.y<0) { w.y=narrow_byte(w.y,(uint8_t)(0u-w.y)); }
if((int8_t)w.y<=(int8_t)w.x) goto default_projection; }
            W(y,FC_Y_WORD,viewer_record->u14.s14.f16); w.y=narrow_word(w.y,w.y&4); native_game_image.page.c4.vars.record_view_flag = (uint8_t)((uint8_t)w.y);
        }
default_projection:
        (native_game_image.page.c4.vars.record_view_flag != 0); L(x,FC_X_LONG,0); L(y,FC_Y_LONG,0); W(z,FC_Z_WORD,0xffdc);
    }
    w=consume_input(h,FC_PROJECT_VIEW,w); L(x,FC_X_LONG,w.value); L(y,FC_Y_LONG,w.turn);
    w.x=shift_right(w.x,8); w.y=shift_right(w.y,8);
    w.x=narrow_word(w.x,w.x&0x3fff); w.y=narrow_word(w.y,w.y&0x3fff);
    w.value=swap_words(w.value); w.turn=swap_words(w.turn);
    w.value=narrow_word(w.value,(uint16_t)((int16_t)w.value>>6)); w.turn=narrow_word(w.turn,(uint16_t)((int16_t)w.turn>>6));
    w.record->u2C.s2C.view_a = (uint16_t)w.value; w.record->u2C.s2C.view_b = (uint16_t)w.turn; w.record->u30.s30.view_c = (uint16_t)w.x; w.record->u30.s30.view_d = (uint16_t)w.y;
    w.speed=shift_right(w.speed,8); (w.record->view_e = w.speed);
finish_view_status:
    if(((w.record->status & (1u << 1)) != 0)) goto finish_pending;
    w=consume_input(h,FC_SIGHT_RECORD,w); B(value,FC_VALUE_BYTE,w.record->u04.s04.u04.s04.kind);
    if(!(uint8_t)w.value) goto select_status_row;
if((uint8_t)w.value==1) goto select_status_row;
if((uint8_t)w.value==6) goto finish_pending;

    if((uint8_t)w.value==8) { if(native_game_image.page.c4.vars.mode_select!=5 || !(native_game_image.page.c4.vars.fire_record_pending != 0)) goto finish_pending; }
select_status_row:
    if(!((w.record->u04.s04.u04.s04.state & (1u << 5)) != 0)) goto finish_pending;
    w.route=0xc2bb98u; W(value,FC_VALUE_WORD,native_game_image.page.c4.vars.command_word); L(turn,FC_TURN_LONG,0);

    ControlRecord *status_viewer_ref = CONTROL_RECORD(w.viewer);
    if(((int16_t)((uint16_t)status_viewer_ref->f4A))>0x300) { w.route+=96; 
        if(((int16_t)((uint16_t)status_viewer_ref->f4A))>0xc00) { w.route+=96; if(((int16_t)((uint16_t)status_viewer_ref->f4A))>0x1e00) { w.route+=96; goto publish_status_row; } }
        code=1;
    } else code=0;
    W(speed,FC_SPEED_WORD,w.record->f6C); negative=(int32_t)(int16_t)w.speed-((int16_t)status_viewer_ref->f6C)<0; SW(speed,FC_SPEED_SUB_WORD,status_viewer_ref->f6C);
    if(negative) { w.speed=narrow_word(w.speed,(uint16_t)(0u-w.speed)); L(turn,FC_TURN_LONG,1); }

    if((int16_t)w.speed>=0xc0) { w.route+=32; if(!(uint8_t)w.turn) { w.route+=32; } }
    if(!code) { w.value=narrow_word(w.value,w.value&8); goto publish_status_row; }
    W(value,FC_VALUE_WORD,((uint16_t)native_game_image.page.c4.vars.selected_record)); if((int16_t)w.value<0) goto publish_status_row;
if((uint16_t)w.value!=native_game_image.page.c4.vars.script_record || !(native_game_image.page.c4.vars.fire_record_pending != 0)) goto publish_status_row;
    native_game_image.page.c4.vars.fire_record_pending = (uint8_t)(0); w.route+=16;
publish_status_row:
    B(speed,FC_SPEED_BYTE,native_game_image.page.c4.vars.scene_dispatch_limit); w.speed=narrow_word(w.speed,(uint16_t)(int16_t)(int8_t)w.speed); 
    if((int16_t)w.speed>3) L(speed,FC_SPEED_LONG,3); AW(speed,FC_SPEED_ADD_WORD,w.speed); AW(speed,FC_SPEED_ADD_WORD,w.speed);
    p=w.route+(uint32_t)(int32_t)(int16_t)w.speed;
    (w.record->f4C = ((uint16_t)((int16_t)stream_word(p)))); W(value,FC_VALUE_WORD,((uint16_t)((int16_t)stream_word((p) + 2u))));

    if(w.record->u04.s04.u04.s04.kind==8 && ((w.record->u00.s00.u00.s00.flags & (1u << 3)) != 0)) { memory_bit(h, &w.record->u00.s00.u00.s00.flags, 3, FC_MEMORY_BIT_CLEAR); code=native_game_image.page.c4.vars.scene_dispatch_created; native_game_image.page.c4.vars.scene_dispatch_created = (uint8_t)(code+1); code=native_game_image.page.c4.vars.scene_dispatch_admitted; native_game_image.page.c4.vars.scene_dispatch_admitted = (uint8_t)(code+1); }
    (w.record->u04.s04.u04.s04.kind = (uint8_t)w.value); goto finish_pending;
resolve_zone:
    if(!byte_bit(h,CONTROL_ADDR(w.record),4)) goto keep_record;
    w.viewer=native_game_image.page.c4.vars.post_input_record_list;
    for(;;) {
        for(;;) {
            ControlRecord *zone_ref = CONTROL_RECORD(w.viewer);
            value=zone_ref->u00.s00.u00.head; if((int16_t)value<0) break;
            W(value,FC_VALUE_WORD,zone_ref->u04.s04.u04.f04w); w.value=narrow_word(w.value,w.value&255); if((uint16_t)w.value==native_game_image.page.c4.vars.u59B4.stream_mode) goto publish_zone;
            w.viewer+=10;
        }
        B(value,FC_VALUE_BYTE,w.record->zone); if((int8_t)w.value<=0) { native_game_image.page.c4.vars.error_code = (uint16_t)(0x34); w=consume_input(h,FC_ZONE_FAULT,w); goto finish_pending; }
        w.viewer=0xc29720u; w.value=narrow_byte(w.value,(uint8_t)(w.value-1));
        w.value=narrow_word(w.value,(uint16_t)(int16_t)(int8_t)w.value); w.value=narrow_word(w.value,(uint16_t)(w.value<<2));
        w.viewer=rd_u32(GAME_ADDR(Shape_w0_l0_w4_and_14_more_c88487, w.viewer, u00.l0) + (uint32_t)(int32_t)(int16_t)w.value); w.viewer+=10;
    }
publish_zone:
    W(turn,FC_TURN_WORD,CONTROL_RECORD(w.viewer)->u04.s04.u06.s06.u06.cell_x); w.route=0xc295e0u; w.route+=(uint32_t)(int32_t)rd_s16(GAME_ADDR(Shape_w0_l0_w2_and_9_more_f09e51, w.route, u00.s00.w0) + (uint32_t)(int32_t)(int16_t)w.turn);
    const ControlRecord *route_row=CONTROL_RECORD(w.route);
    w.turn=sign_word(route_row->u00.s00.u00.head); w.x=sign_word(route_row->u00.s00.u02.f02w); w.y=sign_word(route_row->u04.s04.u04.f04w); w.z=sign_word(route_row->u04.s04.u06.s06.u06.cell_x); w.rate=sign_word(route_row->u04.s04.u06.s06.u08.cell_z); w.route+=10;
    (w.record->u2C.s2C.view_a = (uint16_t)w.turn); (w.record->u2C.s2C.view_b = (uint16_t)w.x); (w.record->u30.s30.view_c = (uint16_t)w.y); (w.record->u30.s30.view_d = (uint16_t)w.z); (w.record->view_e = w.rate); (w.record->view_link = 255); memory_bit(h, &w.record->u00.s00.u00.s00.flags, 0, FC_MEMORY_BIT_CLEAR); goto finish_pending;
track_target:
    word(h,CONTROL_ADDR(w.record),w.record->u00.s00.u00.head|1); B(value,FC_VALUE_BYTE,w.record->view_link); w.value=narrow_word(w.value,w.value&0x7f);
    w.value=narrow_word(w.value,(uint16_t)(w.value<<8)); AW(value,FC_VALUE_ADD_WORD,w.value);
    if(!(uint16_t)w.value) {
B(speed,FC_SPEED_BYTE,((w.record->f62==0) ? native_game_image.page.c4.vars.mission_flags_b[0] : native_game_image.page.c4.vars.mission_flags_b[1])); if((uint8_t)w.speed) goto selected_control_target;
    }
    w.viewer=0xc46184u; w.viewer+=(uint32_t)(int32_t)(int16_t)w.value;
    if(!((w.record->u00.s00.u00.s00.flags & (1u << 6)) != 0)) memory_bit(h, &w.record->u00.s00.u00.s00.flags, 7, FC_MEMORY_BIT_CLEAR);
    const ControlRecord *viewer_now=CONTROL_RECORD(w.viewer);
    (w.record->u2C.s2C.view_a = viewer_now->u04.s04.u06.s06.u06.cell_x); (w.record->u2C.s2C.view_b = viewer_now->u04.s04.u06.s06.u08.cell_z); (w.record->u30.s30.view_c = ((uint16_t)viewer_now->u0A.s0A.x_fraction)); (w.record->u30.s30.view_d = ((uint16_t)viewer_now->z_fraction)); (w.record->view_e = ((uint32_t)viewer_now->height)); goto keep_record;
selected_control_target:
    w.viewer=0xc45c72u; w.speed=narrow_byte(w.speed,(uint8_t)(w.speed-1));
    w.speed=narrow_word(w.speed,(uint16_t)(int16_t)(int8_t)w.speed); w.speed=narrow_word(w.speed,(uint16_t)(w.speed<<6)); w.viewer+=(uint32_t)(int32_t)(int16_t)w.speed;
    ControlRecord *target_viewer_ref = CONTROL_RECORD(w.viewer);
    L(x,FC_X_LONG,0); L(z,FC_Z_LONG,0); W(x,FC_X_WORD,target_viewer_ref->u30.s30.view_c); W(z,FC_Z_WORD,target_viewer_ref->u30.s30.view_d); (w.record->u2C.s2C.view_a = (uint16_t)w.x); (w.record->u2C.s2C.view_b = (uint16_t)w.z);
    w.x=narrow_word(w.x,(uint16_t)(w.x<<6)); w.z=narrow_word(w.z,(uint16_t)(w.z<<6));
    w.x=swap_words(w.x); w.z=swap_words(w.z);
    w.value=target_viewer_ref->u00.f00l; w.speed=target_viewer_ref->u04.f04l; w.turn=((uint32_t)stream_long((w.viewer) + 8u));
    w.x+=w.value; w.z+=w.turn; L(y,FC_Y_LONG,w.speed);
    w.value=shift_right(w.value,8); w.speed=shift_right(w.speed,8); w.turn=shift_right(w.turn,8);
    (w.record->u30.s30.view_c = (uint16_t)w.value); (w.record->u30.s30.view_d = (uint16_t)w.turn); (w.record->view_e = w.speed); W(value,FC_VALUE_WORD,0x4800);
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
    word(h,CONTROL_ADDR(w.record),0); native_game_image.page.c4.vars.update_mask = (uint8_t)(12); L(value,FC_VALUE_LONG,0); goto done;
finish_pending:
    native_game_image.page.c4.vars.fire_record_pending = (uint8_t)(0);
keep_record:
    L(value,FC_VALUE_LONG,1);
done:
    return w;
#undef B
#undef W
#undef L
#undef AW
#undef SW
}
