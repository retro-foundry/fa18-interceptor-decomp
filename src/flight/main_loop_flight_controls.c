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
static uint16_t value_word(const FlightHooks *h,gaddr a) { uint16_t v=(*GAME_REF(GameWord, a)); return v; }
static uint8_t value_byte(const FlightHooks *h,gaddr a) { uint8_t v=GAME_REF(Shape_b0, a)->b0; return v; }
static uint32_t value_long(const FlightHooks *h,gaddr a) { uint32_t v=GAME_REF(Shape_l0, a)->l0; return v; }
static void byte(const FlightHooks *h,gaddr a,uint8_t v) { GAME_REF(Shape_b0, a)->b0 = v; }
static void word(const FlightHooks *h,gaddr a,uint16_t v) { (*GAME_REF(GameWord, a)) = v; }
static void longword(const FlightHooks *h,gaddr a,uint32_t v) { GAME_REF(Shape_l0, a)->l0 = v; }
static int test_byte(const FlightHooks *h,gaddr a) { uint8_t v=GAME_REF(Shape_b0, a)->b0; return v!=0; }
static int test_word(const FlightHooks *h,gaddr a) { uint16_t v=(*GAME_REF(GameWord, a)); return v!=0; }
static int bit(const FlightHooks *h,uint32_t v,unsigned index) { return (v&(1u<<index))!=0; }
static uint8_t memory_bit(const FlightHooks *h,gaddr a,unsigned index,enum FlightPhase phase) {
    Shape_b0 *a_ref = GAME_REF(Shape_b0, a);
    uint8_t old=a_ref->b0,v=phase==FC_MEMORY_BIT_SET?(uint8_t)(old|(1u<<index)):phase==FC_MEMORY_BIT_CLEAR?(uint8_t)(old&~(1u<<index)):(uint8_t)(old^(1u<<index));
    a_ref->b0 = v; return old;
}
static void add_word(const FlightHooks *h,gaddr a,uint16_t n) { uint16_t v=(*GAME_REF(GameWord, a)); (*GAME_REF(GameWord, a)) = (uint16_t)(v+n); }
static void add_long(const FlightHooks *h,gaddr a,uint32_t n) { uint32_t v=GAME_REF(Shape_l0, a)->l0; GAME_REF(Shape_l0, a)->l0 = v+n; }
static void subtract_long(const FlightHooks *h,gaddr a,uint32_t n) { uint32_t v=GAME_REF(Shape_l0, a)->l0; GAME_REF(Shape_l0, a)->l0 = v-n; }
static void and_byte(const FlightHooks *h,gaddr a,uint8_t mask) { byte(h,a,GAME_REF(Shape_b0, a)->b0&mask); }
static void or_byte(const FlightHooks *h,gaddr a,uint8_t mask) { byte(h,a,GAME_REF(Shape_b0, a)->b0|mask); }
static int quarter_attenuator(uint32_t value,uint32_t speed) {
    const int16_t sum=(int16_t)((uint16_t)value+(uint16_t)speed);
    const int16_t size=sum<0?(int16_t)-sum:sum;
    return size>4; /* C149BE/attenuate_offset's source-width branch. */
}
void advance_main_loop_flight_controls(gaddr frame,const FlightHooks *h) {
    FlightWorking w={0}; gaddr record,pointer; uint16_t index,v; uint8_t code,status; uint32_t n,m,threshold,base; unsigned i,scale,filtered=0;
    index=native_game_image.page.c4.vars.u59B4.stream_mode; base=0xc46184u+((uint32_t)(int32_t)(int16_t)index<<9);

    GAME_REF(AdvanceMainLoopFlightControlsFrame, (frame) - 52u)->l24 = index; native_game_image.page.c1.vars.current_record = base; GAME_REF(AdvanceMainLoopFlightControlsFrame, (frame) - 52u)->l28 = base;
    native_game_image.page.c4.vars.view_rotate_0a = ((uint16_t)CONTROL_RECORD(base)->f96); native_game_image.page.c4.vars.view_rotate_0a = ((uint16_t)CONTROL_RECORD(base)->f96); native_game_image.page.c4.vars.view_rotate_0c = ((uint16_t)CONTROL_RECORD(base)->f9C); native_game_image.page.c4.vars.view_rotate_0e = ((uint16_t)CONTROL_RECORD(base)->fA2);
    GAME_REF(AdvanceMainLoopFlightControlsFrame, (frame) - 52u)->l22 = (uint16_t)(0u-CONTROL_RECORD(base)->f6E); GAME_REF(AdvanceMainLoopFlightControlsFrame, (frame) - 52u)->l2C = base+2; GAME_REF(AdvanceMainLoopFlightControlsFrame, (frame) - 52u)->l30 = base+4; GAME_REF(AdvanceMainLoopFlightControlsFrame, (frame) - 52u)->l34 = base+32;
    w.record= CONTROL_RECORD(base);
    w.value=(uint32_t)(int32_t)(int16_t)(0u-CONTROL_RECORD(base)->f6E);
    w.z=(uint32_t)(int32_t)CONTROL_RECORD(base)->f96;
    w.rate=(uint32_t)(int32_t)CONTROL_RECORD(base)->f9C;
    w.depth=(uint32_t)(int32_t)CONTROL_RECORD(base)->fA2;
    consume_input(h,FC_NORMALISE_CONTROL,w);
    word(h,frame-2,native_game_image.page.c4.vars.normalized[0]); word(h,frame-4,native_game_image.page.c4.vars.normalized[1]); word(h,frame-6,native_game_image.page.c4.vars.normalized[2]);
    pointer=lookup(h,GAME_REF(AdvanceMainLoopFlightControlsFrame, (frame) - 52u)->l2C); v=value_word(h,pointer);
    if(!bit(h,v,7)) {
        record=lookup(h,native_game_image.page.c1.vars.current_record); n=value_long(h,record+62); n=shift_right(n,2);
        m=CONTROL_RECORD(record)->f46; m=shift_right(m,2);
        word(h,frame-8,(uint16_t)n); word(h,frame-12,(uint16_t)m);
        if(test_byte(h,0xc457a0u) && !test_word(h,frame-36)) {
            n=value_long(h,record+62); n=shift_right(n,6);
            m=CONTROL_RECORD(record)->f46; m=shift_right(m,6);
            word(h,frame-8,(uint16_t)n); word(h,frame-12,(uint16_t)m);
        }
        v=value_word(h,frame-2); m=GAME_REF(AdvanceMainLoopFlightControlsFrame, (frame) - 52u)->l08; 
        w.value=sign_word(v);w.speed=sign_word(m);
        if(quarter_attenuator(w.value,w.speed)) filtered|=1;
        w=consume_input(h,FC_ATTENUATE_X,w);
        m=GAME_REF(AdvanceMainLoopFlightControlsFrame, (frame) - 52u)->l06; 
        n=GAME_REF(AdvanceMainLoopFlightControlsFrame, (frame) - 52u)->l0C; 
        word(h,frame-2,(uint16_t)w.value);
        w.value=sign_word((uint16_t)m);w.speed=sign_word((uint16_t)n);
        if(quarter_attenuator(w.value,w.speed)) filtered|=4;
        w=consume_input(h,FC_ATTENUATE_Z,w); word(h,frame-6,(uint16_t)w.value);
    }
    record=lookup(h,native_game_image.page.c1.vars.current_record); n=value_long(h,record+66); n=shift_right(n,2); word(h,frame-10,(uint16_t)n);
    if(test_byte(h,0xc457a0u) && !test_word(h,frame-36)) { word(h,frame-10,(uint16_t)((int16_t)n>>4)); }
    v=value_word(h,frame-4); m=GAME_REF(AdvanceMainLoopFlightControlsFrame, (frame) - 52u)->l0A; 
    w.value=sign_word(v);w.speed=sign_word(m);
    if(quarter_attenuator(w.value,w.speed)) filtered|=2;
    w=consume_input(h,FC_ATTENUATE_Y,w); code=native_game_image.page.c4.vars.command_status_byte_05; word(h,frame-4,(uint16_t)w.value);
    if(!bit(h,code,0)) { record=lookup(h,native_game_image.page.c1.vars.current_record); v=CONTROL_RECORD(record)->f76; add_word(h,frame-4,v); }
    scale=2;
publish_motion:
    n=sign_word(value_word(h,frame-2)); n<<=scale;
    m=sign_word(GAME_REF(AdvanceMainLoopFlightControlsFrame, (frame) - 52u)->l04); m<<=scale;
    threshold=sign_word(GAME_REF(AdvanceMainLoopFlightControlsFrame, (frame) - 52u)->l06); threshold<<=scale;
    longword(h,frame-28,scale==2?0x6000:0x60000); longword(h,frame-16,n); longword(h,frame-20,m); longword(h,frame-24,threshold);
    if(scale==2 && test_byte(h,0xc457a0u) && !test_word(h,frame-36)) { scale=6; goto publish_motion; }
    for(i=0;i<3;++i) {
        n=value_long(h,frame-16-4*i); n=0u-n;
        record=lookup(h,native_game_image.page.c1.vars.current_record);
        /* C149BE/attenuate_offset: retime the missile's quarter-filter lanes.
         * Grounded X/Z and the small-value source branches bypass it. */
        if((CONTROL_RECORD(record)->f62&0xf0)==0 && (filtered&(1u<<i)) && native_simulation_time_active()) {
            int32_t motion;
            n=(uint32_t)native_simulation_velocity_response(record+62+4*i,rd_s32(GAME_ADDR(ControlRecord, record, f3E) + 4*i),(int32_t)n,&motion);
            wr_u32(GAME_ADDR(AdvanceMainLoopFlightControlsFrame, (frame) - 52u, l10) + -(4*i), 0u-(uint32_t)motion);
        }
        longword(h,record+62+4*i,n);
    }
    if(test_byte(h,0xc457aeu)) { longword(h,frame-28,0); longword(h,frame-20,0); }
    if(!test_word(h,frame-36)) {
        code=value_byte(h,0xc4579fu);
        if(code==3) { n=value_long(h,frame-28); subtract_long(h,frame-20,n); }
        else { code=value_byte(h,0xc4579fu); if(code==1) { n=value_long(h,frame-28); add_long(h,frame-20,n); } }
    }
    pointer=lookup(h,GAME_REF(AdvanceMainLoopFlightControlsFrame, (frame) - 52u)->l30); status=value_byte(h,pointer); status&=0xc0;
    if(status) {
        record=lookup(h,native_game_image.page.c1.vars.current_record); code=value_byte(h,record+124); code&=0x70;
        if(code) { threshold=750; record=lookup(h,native_game_image.page.c1.vars.current_record); }
        else { code=value_byte(h,record+98); threshold=code==20?2700:1800; if(code!=20) record=lookup(h,native_game_image.page.c1.vars.current_record); }
        v=value_word(h,record+78); n=sign_word(v); n<<=8;
n+=threshold; longword(h,frame-32,n);
        if((int32_t)n<(int32_t)threshold) longword(h,frame-32,threshold);
    } else {
        record=lookup(h,native_game_image.page.c1.vars.current_record); code=value_byte(h,record+98); code&=0xf0;
        if(!code) longword(h,frame-32,0xfffffe00);
        else {
            record=lookup(h,native_game_image.page.c1.vars.current_record); code=value_byte(h,record+124); code&=0x70;
            if(code) longword(h,frame-32,750);
            else { code=value_byte(h,record+98); longword(h,frame-32,code==20?2700:1800); }
        }
    }
    record=lookup(h,native_game_image.page.c1.vars.current_record); n=value_long(h,record+24);
    n+=(uint32_t)native_simulation_delta(record+24,(int32_t)(0u-GAME_REF(AdvanceMainLoopFlightControlsFrame, (frame) - 52u)->l14));
    record=lookup(h,native_game_image.page.c1.vars.current_record); longword(h,record+24,n); threshold=GAME_REF(AdvanceMainLoopFlightControlsFrame, (frame) - 52u)->l20; 
    if((int32_t)n>(int32_t)threshold) goto airborne;
    pointer=lookup(h,GAME_REF(AdvanceMainLoopFlightControlsFrame, (frame) - 52u)->l34); code=value_byte(h,pointer); byte(h,pointer,code&0xfb);
    record=lookup(h,native_game_image.page.c1.vars.current_record); code=value_byte(h,record+98); code&=0xf0;
    if(code) { record=lookup(h,native_game_image.page.c1.vars.current_record); longword(h,record+24,threshold); }
    pointer=lookup(h,GAME_REF(AdvanceMainLoopFlightControlsFrame, (frame) - 52u)->l30); code=value_byte(h,pointer); code&=0xc0;
    if(!code) {
        pointer=lookup(h,GAME_REF(AdvanceMainLoopFlightControlsFrame, (frame) - 52u)->l2C); v=value_word(h,pointer);
        if(bit(h,v,7)) { record=lookup(h,native_game_image.page.c1.vars.current_record); v=value_word(h,record+76); v&=7; if(v) goto grounded; }
        consume_input(h,FC_PROBE_CONTROL,w); pointer=lookup(h,GAME_REF(AdvanceMainLoopFlightControlsFrame, (frame) - 52u)->l30); code=value_byte(h,pointer);
        if(bit(h,code,1)) {
            record=lookup(h,native_game_image.page.c1.vars.current_record); code=value_byte(h,record+124); byte(h,frame-54,code); 
            if(!(code&0x70)) {
                code=value_byte(h,frame-54); record=lookup(h,native_game_image.page.c1.vars.current_record); byte(h,record+124,code|0x80);
                if(!test_word(h,frame-36)) { pointer=lookup(h,GAME_REF(AdvanceMainLoopFlightControlsFrame, (frame) - 52u)->l34); code=value_byte(h,pointer); byte(h,pointer,code|1); }
            }
        }
    }
grounded:
    if(test_word(h,frame-36)) { pointer=lookup(h,GAME_REF(AdvanceMainLoopFlightControlsFrame, (frame) - 52u)->l2C); v=value_word(h,pointer); word(h,pointer,v|0x80); goto check_ground_speed; }
    pointer=lookup(h,GAME_REF(AdvanceMainLoopFlightControlsFrame, (frame) - 52u)->l28); v=value_word(h,pointer); if(bit(h,v,9)) goto advance_contact_timer;
    pointer=lookup(h,GAME_REF(AdvanceMainLoopFlightControlsFrame, (frame) - 52u)->l2C); v=value_word(h,pointer); if(bit(h,v,7)) goto continuing_contact;
word(h,pointer,v|0x80); record=lookup(h,native_game_image.page.c1.vars.current_record); word(h,record+38,0);
    consume_input(h,FC_SAMPLE_TOUCHDOWN,w); longword(h,0xc4590cu,native_game_image.page.c4.vars.readout_sample); byte(h,0xc4579fu,0); byte(h,0xc457c0u,1);
    v=GAME_REF(AdvanceMainLoopFlightControlsFrame, (frame) - 52u)->l04;
    if((int16_t)v>=0x240) {
        code=value_byte(h,0xc4589au); if(code) goto clear_inherited_height;
        pointer=lookup(h,GAME_REF(AdvanceMainLoopFlightControlsFrame, (frame) - 52u)->l28); v=value_word(h,pointer); word(h,pointer,v|0x200);
        record=lookup(h,native_game_image.page.c1.vars.mode_table); v=value_word(h,record+70); ++v;
        record=lookup(h,native_game_image.page.c1.vars.mode_table); word(h,record+70,v); byte(h,0xc457c5u,1); byte(h,0xc45798u,4); goto clear_inherited_height;
    }
    if(!test_word(h,0xc461f2u)) goto clear_inherited_height;
    word(h,0xc461f0u,native_game_image.page.c4.vars.player_stick_09); byte(h,0xc458b0u,0xfe); pointer=lookup(h,GAME_REF(AdvanceMainLoopFlightControlsFrame, (frame) - 52u)->l30); code=value_byte(h,pointer);
    if(!bit(h,code,1)) { record=lookup(h,native_game_image.page.c1.vars.current_record); code=value_byte(h,record+124); code&=0x70; if(!code) goto touchdown_tone; }
    record=lookup(h,native_game_image.page.c1.vars.current_record); v=value_word(h,record+110);
    if((int16_t)v>=0x3c0) { pointer=lookup(h,GAME_REF(AdvanceMainLoopFlightControlsFrame, (frame) - 52u)->l2C); v=value_word(h,pointer); word(h,pointer,v|0x1000); word(h,0xc4fdd2u,native_game_image.page.c4.vars.script_record); }
touchdown_tone:
    v=GAME_REF(AdvanceMainLoopFlightControlsFrame, (frame) - 52u)->l04; consume_input(h,(int16_t)v>0x180?FC_TOUCHDOWN_FAST_TONE:FC_TOUCHDOWN_SLOW_TONE,w); goto clear_inherited_height;
continuing_contact:
    v=value_word(h,0xc461f2u);
    if(v) {
        v=value_word(h,0xc458d2u); if(!bit(h,v,1)) goto clear_inherited_height;
        byte(h,0xc457c0u,3); memory_bit(h,0xc45b56u,1,FC_MEMORY_BIT_SET); word(h,0xc458d2u,v&0xfffd); goto clear_inherited_height;
    }
    v=value_word(h,0xc458d2u);
    if(!bit(h,v,1)) {
byte(h,0xc457c0u,4); v=value_word(h,0xc458cau);
        if(bit(h,v,8)) {
word(h,0xc458cau,v&0xfeff); pointer=lookup(h,GAME_REF(AdvanceMainLoopFlightControlsFrame, (frame) - 52u)->l30); code=value_byte(h,pointer);
            if(bit(h,code,2)) consume_input(h,FC_RESET_CONTROL,w);
            else { pointer=lookup(h,GAME_REF(AdvanceMainLoopFlightControlsFrame, (frame) - 52u)->l2C); v=value_word(h,pointer); v&=0xc000; if(v==0xc000) consume_input(h,FC_RESET_CONTROL,w); }
        }
        v=value_word(h,0xc458d2u); word(h,0xc458d2u,v|2);
    }
    n=((uint32_t)native_game_image.page.c4.vars.matrix_side_metric); if(n) goto clear_inherited_height;
    v=value_word(h,0xc458ceu); word(h,0xc458ceu,v|0x4000); goto clear_inherited_height;
advance_contact_timer:
    pointer=lookup(h,GAME_REF(AdvanceMainLoopFlightControlsFrame, (frame) - 52u)->l28); v=value_word(h,pointer); if(bit(h,v,9)) goto clear_inherited_height;
    v=value_word(h,0xc458ceu); if(!bit(h,v,14)) goto clear_inherited_height;
    n=value_long(h,0xc461f6u); n+=400; longword(h,0xc461f6u,n);
    if((int32_t)n<0x61a80000) { v=value_word(h,0xc458d0u); if(!bit(h,v,4)) { word(h,0xc458d0u,v|16); } }
    else {
        v=value_word(h,0xc458ceu); word(h,0xc458ceu,v&0xbfff);
        v=value_word(h,0xc458d0u); word(h,0xc458d0u,v&0xffef); longword(h,0xc461f6u,0x61a80000);
    }
clear_inherited_height:
    longword(h,0xc461c6u,0);
check_ground_speed:
    record=lookup(h,native_game_image.page.c1.vars.current_record); v=value_word(h,record+110); if((int16_t)v>=0x3c0) return;
    pointer=lookup(h,GAME_REF(AdvanceMainLoopFlightControlsFrame, (frame) - 52u)->l2C); v=value_word(h,pointer); word(h,pointer,v&0xefff); return;
airborne:
    pointer=lookup(h,GAME_REF(AdvanceMainLoopFlightControlsFrame, (frame) - 52u)->l2C); v=value_word(h,pointer);
    if(!bit(h,v,7)) {
        n=value_long(h,0xc456fau); record=lookup(h,native_game_image.page.c1.vars.current_record); m=((uint32_t)CONTROL_RECORD(record)->position_y); 
        if((int32_t)m>(int32_t)n) { record=lookup(h,native_game_image.page.c1.vars.current_record); longword(h,record+24,n); } return;
    }
word(h,pointer,v&0xff7f); pointer=lookup(h,GAME_REF(AdvanceMainLoopFlightControlsFrame, (frame) - 52u)->l30); code=value_byte(h,pointer);
    if(bit(h,code,3)) { byte(h,pointer,code&0xf7); byte(h,0xc457c0u,4); }
    if(!test_word(h,frame-36)) {
        consume_input(h,FC_SAMPLE_TAKEOFF,w); n=value_long(h,0xc4590cu); m=native_game_image.page.c4.vars.readout_sample; m-=n;
        longword(h,0xc4590cu,m); add_long(h,0xc45910u,m); longword(h,0xc4590cu,0);
        record=lookup(h,native_game_image.page.c1.vars.current_record); code=value_byte(h,record+33); record=lookup(h,native_game_image.page.c1.vars.current_record); byte(h,record+33,code|1);
        pointer=lookup(h,GAME_REF(AdvanceMainLoopFlightControlsFrame, (frame) - 52u)->l2C); v=value_word(h,pointer); word(h,pointer,v&0xefff);
        v=value_word(h,0xc458d2u); word(h,0xc458d2u,v&0xfffd);
        v=value_word(h,0xc458cau); word(h,0xc458cau,v|0x100);
    } else consume_input(h,FC_REQUEST_CONTROL,w);
    pointer=lookup(h,GAME_REF(AdvanceMainLoopFlightControlsFrame, (frame) - 52u)->l30); code=value_byte(h,pointer); byte(h,pointer,code&0xfd);
}
void begin_main_loop_mission_reset(const FlightHooks *h) {
    FlightWorking w; uint8_t attempts; unsigned slot,i;
w=consume(h,FC_RESET_MESSAGE); (void)w;

    if(native_game_image.page.c4.vars.mode_select==6) {
        attempts=native_game_image.page.c4.vars.player_phase; attempts=(uint8_t)(attempts-1);
        if(attempts) { attempts=(uint8_t)(attempts+2); if(attempts) byte(h,0xc45798u,0); }
    }
    longword(h,0xc461f6u,0x61a800); byte(h,0xc461e3u,0x24); word(h,0xc461e4u,500);
    byte(h,0xc45843u,3); byte(h,0xc45844u,3); byte(h,0xc4584cu,16); byte(h,0xc4584du,16);
    byte(h,0xc4588bu,0); byte(h,0xc4588du,0); byte(h,0xc4588cu,0); word(h,0xc458c2u,0);
    for(slot=0;slot<3;++slot) for(i=0;i<41;++i) wr_u32(GAME_ADDR(Vars_C4, Vars_C4_base, control_request_183) + 512*slot + 4*i, 0);

}
void normalise_main_loop_control_vector(gaddr frame,const FlightHooks *h) {
    FlightWorking w={0}; uint32_t factor,length,quotient; uint16_t sign; unsigned shift;

    w.value=GAME_REF(NormaliseMainLoopControlVectorFrame, (frame) - 2u)->u0A.f08l; w.z=GAME_REF(NormaliseMainLoopControlVectorFrame, (frame) - 2u)->f0C; w.rate=GAME_REF(NormaliseMainLoopControlVectorFrame, (frame) - 2u)->f10; w.depth=GAME_REF(NormaliseMainLoopControlVectorFrame, (frame) - 2u)->f14;
    sign=GAME_REF(NormaliseMainLoopControlVectorFrame, (frame) - 2u)->u0A.f08w; word(h,frame-2,sign);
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

    if(((int16_t)GAME_REF(NormaliseMainLoopControlVectorFrame, (frame) - 2u)->l02)<0) { w.z=narrow_word(w.z,(uint16_t)(0u-w.z)); w.rate=narrow_word(w.rate,(uint16_t)(0u-w.rate)); w.depth=narrow_word(w.depth,(uint16_t)(0u-w.depth)); }
    goto publish;
zero_vector:
    w.z=narrow_word(w.z,0); w.rate=narrow_word(w.rate,0); w.depth=narrow_word(w.depth,0);

publish:
    native_game_image.page.c4.vars.normalized[0] = (uint16_t)w.z; native_game_image.page.c4.vars.normalized[1] = (uint16_t)w.rate; native_game_image.page.c4.vars.normalized[2] = (uint16_t)w.depth;
}
static uint32_t range_axis(gaddr record,unsigned band,unsigned fine,unsigned origin_band,unsigned origin_fine) {
    uint32_t cell=sign_word(rd_u16(GAME_ADDR(ControlRecord, record, u00.s00.u00.head) + band)); uint16_t delta=(uint16_t)(cell-rd_u16(GAME_ADDR(ControlRecord, record, u00.s00.u00.head) + origin_band));
    cell=narrow_word(cell,delta); cell=shift_right(swap_words(cell),2);
    uint32_t fraction=sign_word((uint16_t)(rd_u16(GAME_ADDR(ControlRecord, record, u00.s00.u00.head) + fine)-rd_u16(GAME_ADDR(ControlRecord, record, u00.s00.u00.head) + origin_fine))),sum=cell+fraction;
    return native_add_sign32((int32_t)cell,(int32_t)fraction)<0?0u-sum:sum;
}
void classify_main_loop_record_range(FlightWorking w,const FlightHooks *h) {
    ControlRecord *record = w.record; uint8_t counter; uint16_t range; uint32_t dx,dy,dz; int8_t period;
    if(!native_simulation_source_due()) return;
    counter=record->f39; record->f39 = (uint8_t)(counter+16);
    range=((uint16_t)record->f4A);
    if((int16_t)range>=0x480) {
        period=32; 
        if(record->f4A>=0x900) { period=80; }
        counter=value_byte(h,CONTROL_ADDR(record)+57); counter&=0xf0;
        if(period>=(int8_t)counter) return;
    }
    and_byte(h,CONTROL_ADDR(record)+57,15); range=record->u2C.s2C.view_a; if((int16_t)range<0) return;
dx=range_axis(CONTROL_ADDR(record),44,48,6,12); dz=range_axis(CONTROL_ADDR(record),46,50,8,14);
    dy=record->view_e-((uint32_t)record->height); if(native_sub_sign32(((int32_t)record->view_e),record->height)<0) dy=0u-dy;
if((int32_t)dx>0x7f00) goto distant;
if((int32_t)dy>0x7f00) goto distant;
if((int32_t)dz>0x7f00) goto distant;
    w=consume(h,FC_CLASSIFY_LENGTH); record = w.record; range=(uint16_t)w.speed; word(h,CONTROL_ADDR(record)+74,range); memory_bit(h,CONTROL_ADDR(record)+4,0,FC_MEMORY_BIT_SET);
if((int16_t)range>0x36c0) goto distant_flags;

    if((int16_t)range<=0x1e00) { if(record->f7A==3) byte(h,CONTROL_ADDR(record)+122,4); }
    else { if(record->f7A==4) byte(h,CONTROL_ADDR(record)+122,3); }
    if(!test_word(h,0xc459b6u)) return;
if((int16_t)range>0x1800) goto distant;

    if((int16_t)range<=0x300) { and_byte(h,CONTROL_ADDR(record)+99,15); or_byte(h,CONTROL_ADDR(record)+99,16); return; }
    and_byte(h,CONTROL_ADDR(record)+99,15); or_byte(h,CONTROL_ADDR(record)+99,(int16_t)range>0xc00?48:32); return;
distant:
    word(h,CONTROL_ADDR(record)+74,0x7fff);
distant_flags:
    if(test_word(h,0xc459b6u)) or_byte(h,CONTROL_ADDR(record)+99,0xf0);
}
void update_main_loop_record_sight(FlightWorking w,const FlightHooks *h) {
    uint8_t counter; uint32_t a,b,c,sum; gaddr record=CONTROL_ADDR(w.record),viewer=w.viewer;
    if(!native_simulation_source_due()) return;
    counter=value_byte(h,record+57); counter&=0xf0; if(counter!=16) return;
if(CONTROL_RECORD(viewer)->f4A>0x3000) goto clear_sight;
w=consume(h,FC_SIGHT_VECTOR); record=CONTROL_ADDR(w.record); viewer=w.viewer;
    a=(uint32_t)((int32_t)(int16_t)w.z*CONTROL_RECORD(viewer)->f96); b=(uint32_t)((int32_t)(int16_t)w.rate*CONTROL_RECORD(viewer)->f9C); c=(uint32_t)((int32_t)(int16_t)w.depth*CONTROL_RECORD(viewer)->fA2);
    sum=c+a; if(native_add_sign32((int32_t)sum,(int32_t)b)>=0) goto clear_sight;
    sum+=b; if((int32_t)sum>-0x2c0000) goto clear_sight;
    a=(uint32_t)((int32_t)CONTROL_RECORD(viewer)->f96*CONTROL_RECORD(record)->f96); b=(uint32_t)((int32_t)CONTROL_RECORD(viewer)->f9C*CONTROL_RECORD(record)->f9C); c=(uint32_t)((int32_t)CONTROL_RECORD(viewer)->fA2*CONTROL_RECORD(record)->fA2);
    sum=c+a; if(native_add_sign32((int32_t)sum,(int32_t)b)<0) goto clear_sight;
    sum+=b; if((int32_t)sum<0xd000000) goto clear_sight;
    memory_bit(h,record+4,5,FC_MEMORY_BIT_SET); return;
clear_sight:
    memory_bit(h,record+4,5,FC_MEMORY_BIT_CLEAR);
}
static void working_byte(uint32_t *field,const FlightHooks *h,enum FlightPhase p,uint8_t v) { *field=narrow_byte(*field,v); }
static void working_word(uint32_t *field,const FlightHooks *h,enum FlightPhase p,uint16_t v) { *field=narrow_word(*field,v); }
static void working_long(uint32_t *field,const FlightHooks *h,enum FlightPhase p,uint32_t v) { *field=v; }
static void working_add_word(uint32_t *field,const FlightHooks *h,enum FlightPhase p,uint16_t v) { *field=narrow_word(*field,(uint16_t)(*field+v)); }
static void working_sub_word(uint32_t *field,const FlightHooks *h,enum FlightPhase p,uint16_t v) { *field=narrow_word(*field,(uint16_t)(*field-v)); }
static int byte_bit(const FlightHooks *h,gaddr a,unsigned n) { return bit(h,GAME_REF(Shape_b0, a)->b0,n&7u); }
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
    if(test_byte(h,0xc457aeu)) goto keep_record;
    B(value,FC_VALUE_BYTE,w.record->f62); w.value=narrow_byte(w.value,w.value&0xf0); 
    if(!(uint8_t)w.value) goto unclassified_record;
if((uint8_t)w.value==0x30) goto autonomous_motion;
if((uint8_t)w.value==0x20) goto keep_record;
    value=w.record->f4C; w.record->f4C = (uint16_t)(value+native_simulation_delta(CONTROL_ADDR(w.record)+76,-1));
    if(!byte_bit(h,CONTROL_ADDR(w.record),4) || !test_byte(h,0xc4578eu)) goto keep_record;
    if(byte_bit(h,CONTROL_ADDR(w.record)+32,1)) {
        longword(h,CONTROL_ADDR(w.record)+52,0); word(h,CONTROL_ADDR(w.record)+44,w.record->u04.s04.u06.s06.u06.cell_x); word(h,CONTROL_ADDR(w.record)+46,w.record->u04.s04.u06.s06.u08.cell_z); word(h,CONTROL_ADDR(w.record)+48,((uint16_t)w.record->u0A.s0A.x_fraction)); word(h,CONTROL_ADDR(w.record)+50,((uint16_t)w.record->z_fraction));
        W(value,FC_VALUE_WORD,w.record->f6C);
        /* C23A7E damaged-aircraft slew: scale the constant rate before its
         * endpoint clamp. Scaling a clamped increment creates a false decay. */
        if((int16_t)w.value<=0x1200) { AW(value,FC_VALUE_ADD_WORD,(uint16_t)native_simulation_delta(CONTROL_ADDR(w.record)+108,0x90)); if((int16_t)w.value>0x1200) W(value,FC_VALUE_WORD,0x1200); }
        else { SW(value,FC_VALUE_SUB_WORD,(uint16_t)-native_simulation_delta(CONTROL_ADDR(w.record)+108,-0x90)); if((int16_t)w.value<0x1200) W(value,FC_VALUE_WORD,0x1200); }
        word(h,CONTROL_ADDR(w.record)+108,(uint16_t)w.value); word(h,CONTROL_ADDR(w.record)+110,(uint16_t)w.value); word(h,CONTROL_ADDR(w.record)+2,w.record->u00.s00.u02.f02w&0xdff7); goto keep_record;
    }
    if(byte_bit(h,CONTROL_ADDR(w.record)+2,0)) goto route_motion;
    value=w.record->u2C.s2C.view_a; if((int16_t)value<0) goto route_motion;
    w=consume_input(h,FC_CLASSIFY_RECORD,w); W(turn,FC_TURN_WORD,w.record->f6C);
    if(w.record->view_link==255) {
if(w.record->f62!=20) goto default_heading;
        W(speed,FC_SPEED_WORD,w.record->u00.s00.u02.f02w); w.speed=narrow_word(w.speed,w.speed&0x80);
        if((uint16_t)w.speed) { W(speed,FC_SPEED_WORD,w.record->f6C); if((int16_t)w.speed<0x100) goto no_heading; w.speed=narrow_word(w.speed,(uint16_t)((int16_t)w.speed>>1)); goto blend_heading; }
        W(speed,FC_SPEED_WORD,0x1680); if(w.record->height>0x6c0) goto minimum_heading;
        code=w.record->f7C; if((int8_t)code<0) memory_bit(h,CONTROL_ADDR(w.record)+124,7,FC_MEMORY_BIT_CHANGE);
        W(speed,FC_SPEED_WORD,0x600); goto minimum_heading;
    }
    w.auxiliary=0xc46184u; B(speed,FC_SPEED_BYTE,w.record->view_link);
    if((uint8_t)w.speed!=255) {
        w.speed=narrow_word(w.speed,w.speed&0x7f); w.speed=narrow_word(w.speed,(uint16_t)(w.speed<<8));
        AW(speed,FC_SPEED_ADD_WORD,w.speed); w.auxiliary+=(uint32_t)(int32_t)(int16_t)w.speed;
        if(!byte_bit(h,CONTROL_ADDR(w.record)+1,6)) { byte(h,CONTROL_ADDR(w.record)+56,0x80); w.auxiliary=0xc46184u; }
    }
    W(speed,FC_SPEED_WORD,CONTROL_RECORD(w.auxiliary)->f6C); W(value,FC_VALUE_WORD,w.speed);
    if(byte_bit(h,CONTROL_ADDR(w.record)+4,5)) {
if(w.record->f4A<=0x240) goto double_heading;
if(w.record->f4A>=0x600) goto reduce_heading; goto minimum_heading;
    }
    if(!byte_bit(h,CONTROL_ADDR(w.record)+2,0)) {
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
    if(byte_bit(h,CONTROL_ADDR(w.record)+1,3)) W(speed,FC_SPEED_WORD,0x15c0); else W(speed,FC_SPEED_WORD,0x1d40); goto minimum_heading;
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
    byte(h,CONTROL_ADDR(w.record)+43,0);
unchanged_heading:
    L(turn,FC_TURN_LONG,0);
publish_heading:
    B(value,FC_VALUE_BYTE,w.record->controls); w.value=narrow_byte(w.value,w.value&0xfc); w.value=narrow_byte(w.value,w.value|w.turn); byte(h,CONTROL_ADDR(w.record)+101,(uint8_t)w.value);
route_motion:
    if(test_byte(h,0xc457aeu)) goto keep_record;
if(w.record->u04.s04.u04.s04.kind!=8) goto select_record_reference;
    if(byte_bit(h,CONTROL_ADDR(w.record)+2,0)) goto select_record_reference;
if(w.record->f4A>0x480) goto select_record_reference;
    L(value,FC_VALUE_LONG,0); B(value,FC_VALUE_BYTE,w.record->f3A); AW(value,FC_VALUE_ADD_WORD,w.value);
    w.route=0xc295e0u; w.route+=(uint32_t)(int32_t)rd_s16(GAME_ADDR(Shape_w0_l0_w2_and_9_more_f09e51, w.route, u00.s00.w0) + (uint32_t)(int32_t)(int16_t)w.value);
    for(;;) {
        L(value,FC_VALUE_LONG,GAME_REF(Shape_w0_l0_w2_and_9_more_f09e51, w.route)->u00.l0);
        if(w.value==w.record->u2C.view_pair_ab) { L(value,FC_VALUE_LONG,GAME_REF(Shape_w0_l0_w2_and_9_more_f09e51, w.route)->u04.l4); if(w.value==w.record->u30.view_pair_cd) break; }
        w.route+=10; value=GAME_REF(Shape_w0_l0_w2_and_9_more_f09e51, w.route)->u00.s00.w0;
        if((int16_t)value<0) { word(h,0xc4599eu,0x35); w=consume_input(h,FC_ROUTE_FAULT,w); goto select_record_reference; }
    }
    value=GAME_REF(Shape_w0_l0_w2_and_9_more_f09e51, w.route)->wA;
    if((int16_t)value<0) { if(!(memory_bit(h,CONTROL_ADDR(w.record)+1,7,FC_MEMORY_BIT_CLEAR)&0x80)) goto select_record_reference;
if(w.record->f62==21) word(h,CONTROL_ADDR(w.record),w.record->u00.s00.u00.head|0x200); }
    else {
w.value=sign_word(GAME_REF(Shape_w0_l0_w2_and_9_more_f09e51, w.route)->wA); w.speed=sign_word(GAME_REF(Shape_w0_l0_w2_and_9_more_f09e51, w.route)->wC); w.turn=sign_word(GAME_REF(Shape_w0_l0_w2_and_9_more_f09e51, w.route)->wE); w.x=sign_word(GAME_REF(Shape_w0_l0_w2_and_9_more_f09e51, w.route)->w10); w.y=sign_word(GAME_REF(Shape_w0_l0_w2_and_9_more_f09e51, w.route)->w12);
        w.record->u2C.s2C.view_a = (uint16_t)w.value; w.record->u2C.s2C.view_b = (uint16_t)w.speed; w.record->u30.s30.view_c = (uint16_t)w.turn; w.record->u30.s30.view_d = (uint16_t)w.x;
        w.y=sign_word(w.y); longword(h,CONTROL_ADDR(w.record)+52,w.y); word(h,CONTROL_ADDR(w.record)+74,0x7fff);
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
        if((int16_t)w.x>0) { if((int16_t)w.x<5) { value=w.record->f4C; w.record->f4C = (uint16_t)(value+native_simulation_delta(CONTROL_ADDR(w.record)+76,-1)); } else word(h,CONTROL_ADDR(w.record)+76,4); }
        value=w.record->f4C;
        if((int16_t)value<=0) {

            if(w.record->f62==48 && !test_byte(h,0xc4582au)) { if(w.record->f62==48) { byte(h,0xc4582au,2); byte(h,0xc4582cu,4); } }
        }
if((int32_t)w.value<0xc0) { w.value+=12; }
        L(speed,FC_SPEED_LONG,0);
        if((int32_t)w.turn<=0) { ++w.turn; }
        else { --w.turn; } goto publish_autonomous_motion;
    }
    W(x,FC_X_WORD,w.record->f4C);
    if((int16_t)w.x<0) { add_word(h,CONTROL_ADDR(w.record)+76,(uint16_t)native_simulation_delta(CONTROL_ADDR(w.record)+76,1)); L(rate,FC_RATE_LONG,6); goto check_motion_reset; }
    add_word(h,CONTROL_ADDR(w.record)+76,(uint16_t)native_simulation_delta(CONTROL_ADDR(w.record)+76,1)); L(rate,FC_RATE_LONG,2); if(((int16_t)w.record->f4C)<3) goto decelerate_motion;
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
    if(test_byte(h,0xc457b5u)) {
        W(speed,FC_SPEED_WORD,native_game_image.page.c4.vars.u59B4.stream_mode);
        if((int16_t)w.speed!=(int16_t)native_game_image.page.c4.vars.target_record) { w=consume_input(h,FC_REFRESH_VIEW,w); byte(h,0xc457d9u,0); w=consume_input(h,FC_REFRESH_SCENE,w); }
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
    w.value=shift_right(w.value,2); word(h,CONTROL_ADDR(w.record)+110,(uint16_t)w.value); goto keep_record;
unclassified_record:
    if(!byte_bit(h,CONTROL_ADDR(w.record)+1,6)) return w;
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
    longword(h,CONTROL_ADDR(w.record)+52,0); W(value,FC_VALUE_WORD,w.record->f6C);
    /* C23A7E's unclassified-record missile slew: per-source-update rates,
     * not assignments. Scale before the target clamps, as for aircraft. */
    if((int16_t)w.value<=(int16_t)w.speed) { AW(value,FC_VALUE_ADD_WORD,(uint16_t)native_simulation_delta(CONTROL_ADDR(w.record)+108,0x240)); if((int16_t)w.value>(int16_t)w.speed) W(value,FC_VALUE_WORD,w.speed); }
    else { SW(value,FC_VALUE_SUB_WORD,(uint16_t)-native_simulation_delta(CONTROL_ADDR(w.record)+108,-0x240)); if((int16_t)w.value<(int16_t)w.speed) W(value,FC_VALUE_WORD,w.speed); }
    word(h,CONTROL_ADDR(w.record)+108,(uint16_t)w.value); word(h,CONTROL_ADDR(w.record)+110,(uint16_t)w.value); goto keep_record;
accelerate_heading:
    W(value,FC_VALUE_WORD,w.record->f6C); AW(value,FC_VALUE_ADD_WORD,(uint16_t)native_simulation_delta(CONTROL_ADDR(w.record)+108,0x1e0)); if((int16_t)w.value>0x4200) W(value,FC_VALUE_WORD,0x4200);
    word(h,CONTROL_ADDR(w.record)+108,(uint16_t)w.value); word(h,CONTROL_ADDR(w.record)+110,(uint16_t)w.value);
    if(!byte_bit(h,CONTROL_ADDR(w.record)+1,1)) goto track_target;
    word(h,CONTROL_ADDR(w.record),w.record->u00.s00.u00.head&0xfffe); if(!byte_bit(h,CONTROL_ADDR(w.record)+1,3)) goto track_target; goto select_reference_target;
clear_reference_flag:
    word(h,CONTROL_ADDR(w.record),w.record->u00.s00.u00.head&0xfffe); if(!byte_bit(h,CONTROL_ADDR(w.record)+1,3)) goto keep_record;
select_reference_target:
    W(value,FC_VALUE_WORD,((uint16_t)native_game_image.page.c4.vars.selected_record)); if((uint16_t)w.value==0xffff) goto selected_reference_heading;
if((uint16_t)w.value==native_game_image.page.c4.vars.script_record) goto selected_reference_heading;
    w.auxiliary=0xc46184u; w.auxiliary+=(uint32_t)(int32_t)(int16_t)w.value;
    word(h,CONTROL_ADDR(w.record)+44,CONTROL_RECORD(w.auxiliary)->u04.s04.u06.s06.u06.cell_x); word(h,CONTROL_ADDR(w.record)+46,CONTROL_RECORD(w.auxiliary)->u04.s04.u06.s06.u08.cell_z);
    w.turn=sign_word(((uint16_t)CONTROL_RECORD(w.auxiliary)->u0A.s0A.x_fraction)); w.x=sign_word(((uint16_t)CONTROL_RECORD(w.auxiliary)->z_fraction)); L(y,FC_Y_LONG,((uint32_t)CONTROL_RECORD(w.auxiliary)->height));
    w.record->u30.s30.view_c = (uint16_t)w.turn; w.record->u30.s30.view_d = (uint16_t)w.x; longword(h,CONTROL_ADDR(w.record)+52,w.y);
    w.value=narrow_word(w.value,(uint16_t)w.value>>8); w.value=narrow_word(w.value,(uint16_t)w.value>>1);
    w.value=narrow_byte(w.value,w.value|0x80); byte(h,CONTROL_ADDR(w.record)+56,(uint8_t)w.value); goto keep_record;
check_reference:
    ((void)0); if(w.record->f7A==5) byte(h,CONTROL_ADDR(w.record)+122,3);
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
if((int32_t)w.z>(int32_t)w.rate) goto prepare_view_projection; byte(h,CONTROL_ADDR(w.record)+56,0x80);
prepare_view_projection:
    W(value,FC_VALUE_WORD,w.record->u00.s00.u02.f02w); w.value=narrow_word(w.value,w.value&1);
    if((uint16_t)w.value) {
        if(byte_bit(h,CONTROL_ADDR(w.record)+100,8)) { W(y,FC_Y_WORD,byte_bit(h,CONTROL_ADDR(w.record)+100,1)?0x60:0xffa0); L(x,FC_X_LONG,0); W(z,FC_Z_WORD,0xffd0); }
        else { W(x,FC_X_WORD,byte_bit(h,CONTROL_ADDR(w.record)+100,1)?0xa8:0xffa0); L(y,FC_Y_LONG,0); W(z,FC_Z_WORD,0xffd0); }
    } else {
        W(x,FC_X_WORD,native_game_image.page.c4.vars.u58DA.stream_skip); w.x=narrow_word(w.x,w.x&255);
        if(!(uint16_t)w.x) {
            B(x,FC_X_BYTE,20); B(y,FC_Y_BYTE,GAME_REF(Shape_w0_l0_w4_and_14_more_c88487, w.viewer)->b28); if((int8_t)w.y<0) { w.y=narrow_byte(w.y,(uint8_t)(0u-w.y)); }

            if((int16_t)w.y<=(int16_t)w.x) { B(y,FC_Y_BYTE,GAME_REF(Shape_w0_l0_w4_and_14_more_c88487, w.viewer)->b2A); if((int8_t)w.y<0) { w.y=narrow_byte(w.y,(uint8_t)(0u-w.y)); }
if((int8_t)w.y<=(int8_t)w.x) goto default_projection; }
            W(y,FC_Y_WORD,GAME_REF(Shape_w0_l0_w4_and_14_more_c88487, w.viewer)->w16); w.y=narrow_word(w.y,w.y&4); byte(h,0xc4578au,(uint8_t)w.y);
        }
default_projection:
        test_byte(h,0xc4578au); L(x,FC_X_LONG,0); L(y,FC_Y_LONG,0); W(z,FC_Z_WORD,0xffdc);
    }
    w=consume_input(h,FC_PROJECT_VIEW,w); L(x,FC_X_LONG,w.value); L(y,FC_Y_LONG,w.turn);
    w.x=shift_right(w.x,8); w.y=shift_right(w.y,8);
    w.x=narrow_word(w.x,w.x&0x3fff); w.y=narrow_word(w.y,w.y&0x3fff);
    w.value=swap_words(w.value); w.turn=swap_words(w.turn);
    w.value=narrow_word(w.value,(uint16_t)((int16_t)w.value>>6)); w.turn=narrow_word(w.turn,(uint16_t)((int16_t)w.turn>>6));
    w.record->u2C.s2C.view_a = (uint16_t)w.value; w.record->u2C.s2C.view_b = (uint16_t)w.turn; w.record->u30.s30.view_c = (uint16_t)w.x; w.record->u30.s30.view_d = (uint16_t)w.y;
    w.speed=shift_right(w.speed,8); longword(h,CONTROL_ADDR(w.record)+52,w.speed);
finish_view_status:
    if(byte_bit(h,CONTROL_ADDR(w.record)+32,1)) goto finish_pending;
    w=consume_input(h,FC_SIGHT_RECORD,w); B(value,FC_VALUE_BYTE,w.record->u04.s04.u04.s04.kind);
    if(!(uint8_t)w.value) goto select_status_row;
if((uint8_t)w.value==1) goto select_status_row;
if((uint8_t)w.value==6) goto finish_pending;

    if((uint8_t)w.value==8) { if(native_game_image.page.c4.vars.mode_select!=5 || !test_byte(h,0xc457b7u)) goto finish_pending; }
select_status_row:
    if(!byte_bit(h,CONTROL_ADDR(w.record)+4,5)) goto finish_pending;
    w.route=0xc2bb98u; W(value,FC_VALUE_WORD,native_game_image.page.c4.vars.command_word); L(turn,FC_TURN_LONG,0);

    if(((int16_t)GAME_REF(Shape_w0_l0_w4_and_14_more_c88487, w.viewer)->w4A)>0x300) { w.route+=96; 
        if(((int16_t)GAME_REF(Shape_w0_l0_w4_and_14_more_c88487, w.viewer)->w4A)>0xc00) { w.route+=96; if(((int16_t)GAME_REF(Shape_w0_l0_w4_and_14_more_c88487, w.viewer)->w4A)>0x1e00) { w.route+=96; goto publish_status_row; } }
        code=1;
    } else code=0;
    W(speed,FC_SPEED_WORD,w.record->f6C); negative=(int32_t)(int16_t)w.speed-((int16_t)GAME_REF(Shape_w0_l0_w4_and_14_more_c88487, w.viewer)->w6C)<0; SW(speed,FC_SPEED_SUB_WORD,GAME_REF(Shape_w0_l0_w4_and_14_more_c88487, w.viewer)->w6C);
    if(negative) { w.speed=narrow_word(w.speed,(uint16_t)(0u-w.speed)); L(turn,FC_TURN_LONG,1); }

    if((int16_t)w.speed>=0xc0) { w.route+=32; if(!(uint8_t)w.turn) { w.route+=32; } }
    if(!code) { w.value=narrow_word(w.value,w.value&8); goto publish_status_row; }
    W(value,FC_VALUE_WORD,((uint16_t)native_game_image.page.c4.vars.selected_record)); if((int16_t)w.value<0) goto publish_status_row;
if((uint16_t)w.value!=native_game_image.page.c4.vars.script_record || !test_byte(h,0xc457b7u)) goto publish_status_row;
    byte(h,0xc457b7u,0); w.route+=16;
publish_status_row:
    B(speed,FC_SPEED_BYTE,native_game_image.page.c4.vars.scene_dispatch_limit); w.speed=narrow_word(w.speed,(uint16_t)(int16_t)(int8_t)w.speed); 
    if((int16_t)w.speed>3) L(speed,FC_SPEED_LONG,3); AW(speed,FC_SPEED_ADD_WORD,w.speed); AW(speed,FC_SPEED_ADD_WORD,w.speed);
    p=w.route+(uint32_t)(int32_t)(int16_t)w.speed; word(h,CONTROL_ADDR(w.record)+76,((uint16_t)GAME_REF(Shape_w0_w2, p)->w0)); W(value,FC_VALUE_WORD,((uint16_t)GAME_REF(Shape_w0_w2, p)->w2));

    if(w.record->u04.s04.u04.s04.kind==8 && byte_bit(h,CONTROL_ADDR(w.record)+1,3)) { memory_bit(h,CONTROL_ADDR(w.record)+1,3,FC_MEMORY_BIT_CLEAR); code=native_game_image.page.c4.vars.scene_dispatch_created; native_game_image.page.c4.vars.scene_dispatch_created = (uint8_t)(code+1); code=native_game_image.page.c4.vars.scene_dispatch_admitted; native_game_image.page.c4.vars.scene_dispatch_admitted = (uint8_t)(code+1); }
    byte(h,CONTROL_ADDR(w.record)+5,(uint8_t)w.value); goto finish_pending;
resolve_zone:
    if(!byte_bit(h,CONTROL_ADDR(w.record),4)) goto keep_record;
    w.viewer=native_game_image.page.c4.vars.post_input_record_list;
    for(;;) {
        for(;;) {
            value=GAME_REF(Shape_w0_l0_w4_and_14_more_c88487, w.viewer)->u00.w0; if((int16_t)value<0) break;
            W(value,FC_VALUE_WORD,GAME_REF(Shape_w0_l0_w4_and_14_more_c88487, w.viewer)->u04.s04.w4); w.value=narrow_word(w.value,w.value&255); if((uint16_t)w.value==native_game_image.page.c4.vars.u59B4.stream_mode) goto publish_zone;
            w.viewer+=10;
        }
        B(value,FC_VALUE_BYTE,w.record->zone); if((int8_t)w.value<=0) { word(h,0xc4599eu,0x34); w=consume_input(h,FC_ZONE_FAULT,w); goto finish_pending; }
        w.viewer=0xc29720u; w.value=narrow_byte(w.value,(uint8_t)(w.value-1));
        w.value=narrow_word(w.value,(uint16_t)(int16_t)(int8_t)w.value); w.value=narrow_word(w.value,(uint16_t)(w.value<<2));
        w.viewer=rd_u32(GAME_ADDR(Shape_w0_l0_w4_and_14_more_c88487, w.viewer, u00.l0) + (uint32_t)(int32_t)(int16_t)w.value); w.viewer+=10;
    }
publish_zone:
    W(turn,FC_TURN_WORD,GAME_REF(Shape_w0_l0_w4_and_14_more_c88487, w.viewer)->u04.s04.w6); w.route=0xc295e0u; w.route+=(uint32_t)(int32_t)rd_s16(GAME_ADDR(Shape_w0_l0_w2_and_9_more_f09e51, w.route, u00.s00.w0) + (uint32_t)(int32_t)(int16_t)w.turn);
    w.turn=sign_word(GAME_REF(Shape_w0_l0_w2_and_9_more_f09e51, w.route)->u00.s00.w0); w.x=sign_word(GAME_REF(Shape_w0_l0_w2_and_9_more_f09e51, w.route)->u00.s00.w2); w.y=sign_word(GAME_REF(Shape_w0_l0_w2_and_9_more_f09e51, w.route)->u04.s04.w4); w.z=sign_word(GAME_REF(Shape_w0_l0_w2_and_9_more_f09e51, w.route)->u04.s04.w6); w.rate=sign_word(GAME_REF(Shape_w0_l0_w2_and_9_more_f09e51, w.route)->w8); w.route+=10;
    word(h,CONTROL_ADDR(w.record)+44,(uint16_t)w.turn); word(h,CONTROL_ADDR(w.record)+46,(uint16_t)w.x); word(h,CONTROL_ADDR(w.record)+48,(uint16_t)w.y); word(h,CONTROL_ADDR(w.record)+50,(uint16_t)w.z); longword(h,CONTROL_ADDR(w.record)+52,w.rate); byte(h,CONTROL_ADDR(w.record)+56,255); memory_bit(h,CONTROL_ADDR(w.record)+1,0,FC_MEMORY_BIT_CLEAR); goto finish_pending;
track_target:
    word(h,CONTROL_ADDR(w.record),w.record->u00.s00.u00.head|1); B(value,FC_VALUE_BYTE,w.record->view_link); w.value=narrow_word(w.value,w.value&0x7f);
    w.value=narrow_word(w.value,(uint16_t)(w.value<<8)); AW(value,FC_VALUE_ADD_WORD,w.value);
    if(!(uint16_t)w.value) {
B(speed,FC_SPEED_BYTE,((w.record->f62==0) ? native_game_image.page.c4.vars.mission_flags_b[0] : native_game_image.page.c4.vars.mission_flags_b[1])); if((uint8_t)w.speed) goto selected_control_target;
    }
    w.viewer=0xc46184u; w.viewer+=(uint32_t)(int32_t)(int16_t)w.value;
    if(!byte_bit(h,CONTROL_ADDR(w.record)+1,6)) memory_bit(h,CONTROL_ADDR(w.record)+1,7,FC_MEMORY_BIT_CLEAR);
    word(h,CONTROL_ADDR(w.record)+44,GAME_REF(Shape_w0_l0_w4_and_14_more_c88487, w.viewer)->u04.s04.w6); word(h,CONTROL_ADDR(w.record)+46,GAME_REF(Shape_w0_l0_w4_and_14_more_c88487, w.viewer)->u08.w8); word(h,CONTROL_ADDR(w.record)+48,GAME_REF(Shape_w0_l0_w4_and_14_more_c88487, w.viewer)->wC); word(h,CONTROL_ADDR(w.record)+50,GAME_REF(Shape_w0_l0_w4_and_14_more_c88487, w.viewer)->wE); longword(h,CONTROL_ADDR(w.record)+52,GAME_REF(Shape_w0_l0_w4_and_14_more_c88487, w.viewer)->l10); goto keep_record;
selected_control_target:
    w.viewer=0xc45c72u; w.speed=narrow_byte(w.speed,(uint8_t)(w.speed-1));
    w.speed=narrow_word(w.speed,(uint16_t)(int16_t)(int8_t)w.speed); w.speed=narrow_word(w.speed,(uint16_t)(w.speed<<6)); w.viewer+=(uint32_t)(int32_t)(int16_t)w.speed;
    L(x,FC_X_LONG,0); L(z,FC_Z_LONG,0); W(x,FC_X_WORD,GAME_REF(Shape_w0_l0_w4_and_14_more_c88487, w.viewer)->w30); W(z,FC_Z_WORD,GAME_REF(Shape_w0_l0_w4_and_14_more_c88487, w.viewer)->w32); word(h,CONTROL_ADDR(w.record)+44,(uint16_t)w.x); word(h,CONTROL_ADDR(w.record)+46,(uint16_t)w.z);
    w.x=narrow_word(w.x,(uint16_t)(w.x<<6)); w.z=narrow_word(w.z,(uint16_t)(w.z<<6));
    w.x=swap_words(w.x); w.z=swap_words(w.z);
    w.value=GAME_REF(Shape_w0_l0_w4_and_14_more_c88487, w.viewer)->u00.l0; w.speed=GAME_REF(Shape_w0_l0_w4_and_14_more_c88487, w.viewer)->u04.l4; w.turn=GAME_REF(Shape_w0_l0_w4_and_14_more_c88487, w.viewer)->u08.l8;
    w.x+=w.value; w.z+=w.turn; L(y,FC_Y_LONG,w.speed);
    w.value=shift_right(w.value,8); w.speed=shift_right(w.speed,8); w.turn=shift_right(w.turn,8);
    word(h,CONTROL_ADDR(w.record)+48,(uint16_t)w.value); word(h,CONTROL_ADDR(w.record)+50,(uint16_t)w.turn); longword(h,CONTROL_ADDR(w.record)+52,w.speed); W(value,FC_VALUE_WORD,0x4800);
    negative=native_sub_sign32((int32_t)w.x,((int32_t)w.record->u14.position_x))<0; operand=w.record->u14.position_x; w.x-=operand; if(negative) { w.x=0u-w.x; }
if((int32_t)w.x>(int32_t)w.value) goto distant_control_target;
    negative=native_sub_sign32((int32_t)w.y,w.record->position_y)<0; operand=((uint32_t)w.record->position_y); w.y-=operand; if(negative) { w.y=0u-w.y; }
if((int32_t)w.y>(int32_t)w.value) goto distant_control_target;
    negative=native_sub_sign32((int32_t)w.z,((int32_t)w.record->position_z))<0; operand=w.record->position_z; w.z-=operand; if(negative) { w.z=0u-w.z; }
if((int32_t)w.z>(int32_t)w.value) goto distant_control_target;
    memory_bit(h,CONTROL_ADDR(w.record)+3,0,FC_MEMORY_BIT_SET); goto keep_record;
distant_control_target:
    if(byte_bit(h,CONTROL_ADDR(w.record)+3,0)) memory_bit(h,CONTROL_ADDR(w.record)+32,5,FC_MEMORY_BIT_SET); goto keep_record;
clear_record:
    word(h,CONTROL_ADDR(w.record),0); byte(h,0xc45858u,12); L(value,FC_VALUE_LONG,0); goto done;
finish_pending:
    byte(h,0xc457b7u,0);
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
