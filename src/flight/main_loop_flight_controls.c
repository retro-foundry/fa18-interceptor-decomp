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
static void observe(const FlightHooks *h,enum FlightPhase p,uint32_t v,uint32_t other) {
    if(h && h->observe) h->observe(h->context,p,v,other);
}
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
static gaddr lookup(const FlightHooks *h,gaddr a) { observe(h,FC_CURRENT,a,0); return a; }
static uint16_t value_word(const FlightHooks *h,gaddr a) { uint16_t v=GAME_REF(Shape_w0, a)->w0; observe(h,FC_VALUE_WORD,v,0); return v; }
static uint8_t value_byte(const FlightHooks *h,gaddr a) { uint8_t v=GAME_REF(Shape_b0, a)->b0; observe(h,FC_VALUE_BYTE,v,0); return v; }
static uint32_t value_long(const FlightHooks *h,gaddr a) { uint32_t v=GAME_REF(Shape_l0, a)->l0; observe(h,FC_VALUE_LONG,v,0); return v; }
static void byte(const FlightHooks *h,gaddr a,uint8_t v) { GAME_REF(Shape_b0, a)->b0 = v; observe(h,FC_STORE_BYTE,v,0); }
static void word(const FlightHooks *h,gaddr a,uint16_t v) { GAME_REF(Shape_w0, a)->w0 = v; observe(h,FC_STORE_WORD,v,0); }
static void longword(const FlightHooks *h,gaddr a,uint32_t v) { GAME_REF(Shape_l0, a)->l0 = v; observe(h,FC_STORE_LONG,v,0); }
static int test_byte(const FlightHooks *h,gaddr a) { uint8_t v=GAME_REF(Shape_b0, a)->b0; observe(h,FC_TEST_BYTE,v,0); return v!=0; }
static int test_word(const FlightHooks *h,gaddr a) { uint16_t v=GAME_REF(Shape_w0, a)->w0; observe(h,FC_TEST_WORD,v,0); return v!=0; }
static int bit(const FlightHooks *h,uint32_t v,unsigned index) { observe(h,FC_BIT_TEST,v,index); return (v&(1u<<index))!=0; }
static uint8_t memory_bit(const FlightHooks *h,gaddr a,unsigned index,enum FlightPhase phase) {
    uint8_t old=GAME_REF(Shape_b0, a)->b0,v=phase==FC_MEMORY_BIT_SET?(uint8_t)(old|(1u<<index)):phase==FC_MEMORY_BIT_CLEAR?(uint8_t)(old&~(1u<<index)):(uint8_t)(old^(1u<<index));
    GAME_REF(Shape_b0, a)->b0 = v; observe(h,phase,old,index); return old;
}
static void add_word(const FlightHooks *h,gaddr a,uint16_t n) { uint16_t v=GAME_REF(Shape_w0, a)->w0; GAME_REF(Shape_w0, a)->w0 = (uint16_t)(v+n); observe(h,FC_MEMORY_ADD_WORD,v,n); }
static void add_long(const FlightHooks *h,gaddr a,uint32_t n) { uint32_t v=GAME_REF(Shape_l0, a)->l0; GAME_REF(Shape_l0, a)->l0 = v+n; observe(h,FC_MEMORY_ADD_LONG,v,n); }
static void subtract_long(const FlightHooks *h,gaddr a,uint32_t n) { uint32_t v=GAME_REF(Shape_l0, a)->l0; GAME_REF(Shape_l0, a)->l0 = v-n; observe(h,FC_MEMORY_SUB_LONG,v,n); }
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
    observe(h,FC_CONTROL_SETUP,frame,0);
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
        record=lookup(h,native_game_image.page.c1.vars.current_record); n=value_long(h,record+62); observe(h,FC_VALUE_ASR_LONG,2,0); n=shift_right(n,2);
        m=CONTROL_RECORD(record)->f46; observe(h,FC_SPEED_LONG,m,0); observe(h,FC_SPEED_ASR_LONG,2,0); m=shift_right(m,2);
        word(h,frame-8,(uint16_t)n); word(h,frame-12,(uint16_t)m);
        if(test_byte(h,0xc457a0u) && !test_word(h,frame-36)) {
            n=value_long(h,record+62); observe(h,FC_VALUE_ASR_LONG,6,0); n=shift_right(n,6);
            m=CONTROL_RECORD(record)->f46; observe(h,FC_SPEED_LONG,m,0); observe(h,FC_SPEED_ASR_LONG,6,0); m=shift_right(m,6);
            word(h,frame-8,(uint16_t)n); word(h,frame-12,(uint16_t)m);
        }
        v=value_word(h,frame-2); observe(h,FC_VALUE_EXT_LONG,sign_word(v),0); m=GAME_REF(AdvanceMainLoopFlightControlsFrame, (frame) - 52u)->l08; observe(h,FC_SPEED_WORD,m,0); observe(h,FC_SPEED_EXT_LONG,sign_word(m),0);
        w.value=sign_word(v);w.speed=sign_word(m);
        if(quarter_attenuator(w.value,w.speed)) filtered|=1;
        w=consume_input(h,FC_ATTENUATE_X,w);
        m=GAME_REF(AdvanceMainLoopFlightControlsFrame, (frame) - 52u)->l06; observe(h,FC_SPEED_WORD,m,0); observe(h,FC_SPEED_EXT_LONG,sign_word(m),0);
        n=GAME_REF(AdvanceMainLoopFlightControlsFrame, (frame) - 52u)->l0C; observe(h,FC_TURN_WORD,n,0); observe(h,FC_TURN_EXT_LONG,sign_word(n),0);
        word(h,frame-2,(uint16_t)w.value);
        w.value=sign_word((uint16_t)m);w.speed=sign_word((uint16_t)n);
        if(quarter_attenuator(w.value,w.speed)) filtered|=4;
        w=consume_input(h,FC_ATTENUATE_Z,w); word(h,frame-6,(uint16_t)w.value);
    }
    record=lookup(h,native_game_image.page.c1.vars.current_record); n=value_long(h,record+66); observe(h,FC_VALUE_ASR_LONG,2,0); n=shift_right(n,2); word(h,frame-10,(uint16_t)n);
    if(test_byte(h,0xc457a0u) && !test_word(h,frame-36)) { observe(h,FC_VALUE_ASR_WORD,4,0); word(h,frame-10,(uint16_t)((int16_t)n>>4)); }
    v=value_word(h,frame-4); observe(h,FC_VALUE_EXT_LONG,sign_word(v),0); m=GAME_REF(AdvanceMainLoopFlightControlsFrame, (frame) - 52u)->l0A; observe(h,FC_SPEED_WORD,m,0); observe(h,FC_SPEED_EXT_LONG,sign_word(m),0);
    w.value=sign_word(v);w.speed=sign_word(m);
    if(quarter_attenuator(w.value,w.speed)) filtered|=2;
    w=consume_input(h,FC_ATTENUATE_Y,w); code=native_game_image.page.c4.vars.command_status_byte_05; observe(h,FC_SPEED_BYTE,code,0); word(h,frame-4,(uint16_t)w.value);
    if(!bit(h,code,0)) { record=lookup(h,native_game_image.page.c1.vars.current_record); v=CONTROL_RECORD(record)->f76; observe(h,FC_SPEED_WORD,v,0); add_word(h,frame-4,v); }
    scale=2;
publish_motion:
    n=sign_word(value_word(h,frame-2)); observe(h,FC_VALUE_EXT_LONG,n,0); observe(h,FC_VALUE_ASL_LONG,scale,0); n<<=scale;
    m=sign_word(GAME_REF(AdvanceMainLoopFlightControlsFrame, (frame) - 52u)->l04); observe(h,FC_SPEED_WORD,(uint16_t)m,0); observe(h,FC_SPEED_EXT_LONG,m,0); observe(h,FC_SPEED_ASL_LONG,scale,0); m<<=scale;
    threshold=sign_word(GAME_REF(AdvanceMainLoopFlightControlsFrame, (frame) - 52u)->l06); observe(h,FC_TURN_WORD,(uint16_t)threshold,0); observe(h,FC_TURN_EXT_LONG,threshold,0); observe(h,FC_TURN_ASL_LONG,scale,0); threshold<<=scale;
    longword(h,frame-28,scale==2?0x6000:0x60000); longword(h,frame-16,n); longword(h,frame-20,m); longword(h,frame-24,threshold);
    if(scale==2 && test_byte(h,0xc457a0u) && !test_word(h,frame-36)) { scale=6; goto publish_motion; }
    for(i=0;i<3;++i) {
        n=value_long(h,frame-16-4*i); observe(h,FC_VALUE_NEG_LONG,0,0); n=0u-n;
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
    if(test_byte(h,0xc457aeu)) { observe(h,FC_VALUE_LONG,0,0); longword(h,frame-28,0); longword(h,frame-20,0); }
    if(!test_word(h,frame-36)) {
        code=value_byte(h,0xc4579fu); observe(h,FC_VALUE_SUB_BYTE,3,0);
        if(code==3) { n=value_long(h,frame-28); subtract_long(h,frame-20,n); }
        else { code=value_byte(h,0xc4579fu); observe(h,FC_VALUE_SUB_BYTE,1,0); if(code==1) { n=value_long(h,frame-28); add_long(h,frame-20,n); } }
    }
    pointer=lookup(h,GAME_REF(AdvanceMainLoopFlightControlsFrame, (frame) - 52u)->l30); status=value_byte(h,pointer); observe(h,FC_VALUE_AND_BYTE,0xc0,0); status&=0xc0; observe(h,FC_TEST_BYTE,status,0);
    if(status) {
        record=lookup(h,native_game_image.page.c1.vars.current_record); code=value_byte(h,record+124); observe(h,FC_VALUE_AND_BYTE,0x70,0); code&=0x70; observe(h,FC_TEST_BYTE,code,0);
        if(code) { threshold=750; record=lookup(h,native_game_image.page.c1.vars.current_record); }
        else { code=value_byte(h,record+98); observe(h,FC_COMPARE_BYTE,code,20); threshold=code==20?2700:1800; if(code!=20) record=lookup(h,native_game_image.page.c1.vars.current_record); }
        v=value_word(h,record+78); n=sign_word(v); observe(h,FC_VALUE_EXT_LONG,n,0); observe(h,FC_VALUE_ASL_LONG,8,0); n<<=8;
        observe(h,FC_VALUE_ADD_LONG,threshold,0); n+=threshold; longword(h,frame-32,n); observe(h,FC_COMPARE_LONG,n,threshold);
        if((int32_t)n<(int32_t)threshold) longword(h,frame-32,threshold);
    } else {
        record=lookup(h,native_game_image.page.c1.vars.current_record); code=value_byte(h,record+98); observe(h,FC_VALUE_AND_BYTE,0xf0,0); code&=0xf0; observe(h,FC_TEST_BYTE,code,0);
        if(!code) longword(h,frame-32,0xfffffe00);
        else {
            record=lookup(h,native_game_image.page.c1.vars.current_record); code=value_byte(h,record+124); observe(h,FC_VALUE_AND_BYTE,0x70,0); code&=0x70; observe(h,FC_TEST_BYTE,code,0);
            if(code) longword(h,frame-32,750);
            else { code=value_byte(h,record+98); observe(h,FC_COMPARE_BYTE,code,20); longword(h,frame-32,code==20?2700:1800); }
        }
    }
    record=lookup(h,native_game_image.page.c1.vars.current_record); n=value_long(h,record+24); observe(h,FC_VALUE_SUB_LONG,GAME_REF(AdvanceMainLoopFlightControlsFrame, (frame) - 52u)->l14,0);
    n+=(uint32_t)native_simulation_delta(record+24,(int32_t)(0u-GAME_REF(AdvanceMainLoopFlightControlsFrame, (frame) - 52u)->l14));
    record=lookup(h,native_game_image.page.c1.vars.current_record); longword(h,record+24,n); threshold=GAME_REF(AdvanceMainLoopFlightControlsFrame, (frame) - 52u)->l20; observe(h,FC_SPEED_LONG,threshold,0); observe(h,FC_COMPARE_LONG,n,threshold);
    if((int32_t)n>(int32_t)threshold) goto airborne;
    pointer=lookup(h,GAME_REF(AdvanceMainLoopFlightControlsFrame, (frame) - 52u)->l34); code=value_byte(h,pointer); observe(h,FC_VALUE_AND_BYTE,0xfb,0); byte(h,pointer,code&0xfb);
    record=lookup(h,native_game_image.page.c1.vars.current_record); code=value_byte(h,record+98); observe(h,FC_VALUE_AND_BYTE,0xf0,0); code&=0xf0; observe(h,FC_TEST_BYTE,code,0);
    if(code) { record=lookup(h,native_game_image.page.c1.vars.current_record); longword(h,record+24,threshold); }
    pointer=lookup(h,GAME_REF(AdvanceMainLoopFlightControlsFrame, (frame) - 52u)->l30); code=value_byte(h,pointer); observe(h,FC_VALUE_AND_BYTE,0xc0,0); code&=0xc0; observe(h,FC_TEST_BYTE,code,0);
    if(!code) {
        pointer=lookup(h,GAME_REF(AdvanceMainLoopFlightControlsFrame, (frame) - 52u)->l2C); v=value_word(h,pointer);
        if(bit(h,v,7)) { record=lookup(h,native_game_image.page.c1.vars.current_record); v=value_word(h,record+76); observe(h,FC_VALUE_AND_WORD,7,0); v&=7; observe(h,FC_TEST_WORD,v,0); if(v) goto grounded; }
        consume_input(h,FC_PROBE_CONTROL,w); pointer=lookup(h,GAME_REF(AdvanceMainLoopFlightControlsFrame, (frame) - 52u)->l30); code=value_byte(h,pointer);
        if(bit(h,code,1)) {
            record=lookup(h,native_game_image.page.c1.vars.current_record); code=value_byte(h,record+124); byte(h,frame-54,code); observe(h,FC_VALUE_AND_BYTE,0x70,0); observe(h,FC_TEST_BYTE,code&0x70,0);
            if(!(code&0x70)) {
                code=value_byte(h,frame-54); observe(h,FC_VALUE_OR_BYTE,0x80,0); record=lookup(h,native_game_image.page.c1.vars.current_record); byte(h,record+124,code|0x80);
                if(!test_word(h,frame-36)) { pointer=lookup(h,GAME_REF(AdvanceMainLoopFlightControlsFrame, (frame) - 52u)->l34); code=value_byte(h,pointer); observe(h,FC_VALUE_OR_BYTE,1,0); byte(h,pointer,code|1); }
            }
        }
    }
grounded:
    if(test_word(h,frame-36)) { pointer=lookup(h,GAME_REF(AdvanceMainLoopFlightControlsFrame, (frame) - 52u)->l2C); v=value_word(h,pointer); observe(h,FC_VALUE_OR_WORD,0x80,0); word(h,pointer,v|0x80); goto check_ground_speed; }
    pointer=lookup(h,GAME_REF(AdvanceMainLoopFlightControlsFrame, (frame) - 52u)->l28); v=value_word(h,pointer); if(bit(h,v,9)) goto advance_contact_timer;
    pointer=lookup(h,GAME_REF(AdvanceMainLoopFlightControlsFrame, (frame) - 52u)->l2C); v=value_word(h,pointer); if(bit(h,v,7)) goto continuing_contact;
    observe(h,FC_VALUE_OR_WORD,0x80,0); word(h,pointer,v|0x80); record=lookup(h,native_game_image.page.c1.vars.current_record); word(h,record+38,0);
    consume_input(h,FC_SAMPLE_TOUCHDOWN,w); longword(h,0xc4590cu,native_game_image.page.c4.vars.readout_sample); observe(h,FC_VALUE_LONG,0,0); byte(h,0xc4579fu,0); observe(h,FC_VALUE_LONG,1,0); byte(h,0xc457c0u,1);
    v=GAME_REF(AdvanceMainLoopFlightControlsFrame, (frame) - 52u)->l04; observe(h,FC_COMPARE_WORD,v,0x240);
    if((int16_t)v>=0x240) {
        code=value_byte(h,0xc4589au); observe(h,FC_TEST_BYTE,code,0); if(code) goto clear_inherited_height;
        pointer=lookup(h,GAME_REF(AdvanceMainLoopFlightControlsFrame, (frame) - 52u)->l28); v=value_word(h,pointer); observe(h,FC_VALUE_OR_WORD,0x200,0); word(h,pointer,v|0x200);
        record=lookup(h,native_game_image.page.c1.vars.mode_table); v=value_word(h,record+70); observe(h,FC_VALUE_ADD_WORD,1,0); ++v;
        record=lookup(h,native_game_image.page.c1.vars.mode_table); word(h,record+70,v); byte(h,0xc457c5u,1); byte(h,0xc45798u,4); goto clear_inherited_height;
    }
    if(!test_word(h,0xc461f2u)) goto clear_inherited_height;
    word(h,0xc461f0u,native_game_image.page.c4.vars.player_stick_09); byte(h,0xc458b0u,0xfe); pointer=lookup(h,GAME_REF(AdvanceMainLoopFlightControlsFrame, (frame) - 52u)->l30); code=value_byte(h,pointer);
    if(!bit(h,code,1)) { record=lookup(h,native_game_image.page.c1.vars.current_record); code=value_byte(h,record+124); observe(h,FC_VALUE_AND_BYTE,0x70,0); code&=0x70; observe(h,FC_TEST_BYTE,code,0); if(!code) goto touchdown_tone; }
    record=lookup(h,native_game_image.page.c1.vars.current_record); v=value_word(h,record+110); observe(h,FC_COMPARE_WORD,v,0x3c0);
    if((int16_t)v>=0x3c0) { pointer=lookup(h,GAME_REF(AdvanceMainLoopFlightControlsFrame, (frame) - 52u)->l2C); v=value_word(h,pointer); observe(h,FC_VALUE_OR_WORD,0x1000,0); word(h,pointer,v|0x1000); word(h,0xc4fdd2u,native_game_image.page.c4.vars.script_record); }
touchdown_tone:
    v=GAME_REF(AdvanceMainLoopFlightControlsFrame, (frame) - 52u)->l04; observe(h,FC_COMPARE_WORD,v,0x180); consume_input(h,(int16_t)v>0x180?FC_TOUCHDOWN_FAST_TONE:FC_TOUCHDOWN_SLOW_TONE,w); goto clear_inherited_height;
continuing_contact:
    v=value_word(h,0xc461f2u); observe(h,FC_TEST_WORD,v,0);
    if(v) {
        v=value_word(h,0xc458d2u); if(!bit(h,v,1)) goto clear_inherited_height;
        byte(h,0xc457c0u,3); memory_bit(h,0xc45b56u,1,FC_MEMORY_BIT_SET); observe(h,FC_VALUE_AND_WORD,0xfffd,0); word(h,0xc458d2u,v&0xfffd); goto clear_inherited_height;
    }
    v=value_word(h,0xc458d2u);
    if(!bit(h,v,1)) {
        observe(h,FC_VALUE_LONG,4,0); byte(h,0xc457c0u,4); v=value_word(h,0xc458cau);
        if(bit(h,v,8)) {
            observe(h,FC_VALUE_AND_WORD,0xfeff,0); word(h,0xc458cau,v&0xfeff); pointer=lookup(h,GAME_REF(AdvanceMainLoopFlightControlsFrame, (frame) - 52u)->l30); code=value_byte(h,pointer);
            if(bit(h,code,2)) consume_input(h,FC_RESET_CONTROL,w);
            else { pointer=lookup(h,GAME_REF(AdvanceMainLoopFlightControlsFrame, (frame) - 52u)->l2C); v=value_word(h,pointer); observe(h,FC_VALUE_AND_WORD,0xc000,0); v&=0xc000; observe(h,FC_COMPARE_WORD,v,0xc000); if(v==0xc000) consume_input(h,FC_RESET_CONTROL,w); }
        }
        v=value_word(h,0xc458d2u); observe(h,FC_VALUE_OR_WORD,2,0); word(h,0xc458d2u,v|2);
    }
    n=((uint32_t)native_game_image.page.c4.vars.matrix_side_metric); observe(h,FC_TEST_LONG,n,0); if(n) goto clear_inherited_height;
    v=value_word(h,0xc458ceu); observe(h,FC_VALUE_OR_WORD,0x4000,0); word(h,0xc458ceu,v|0x4000); goto clear_inherited_height;
advance_contact_timer:
    pointer=lookup(h,GAME_REF(AdvanceMainLoopFlightControlsFrame, (frame) - 52u)->l28); v=value_word(h,pointer); if(bit(h,v,9)) goto clear_inherited_height;
    v=value_word(h,0xc458ceu); if(!bit(h,v,14)) goto clear_inherited_height;
    n=value_long(h,0xc461f6u); observe(h,FC_VALUE_ADD_LONG,400,0); n+=400; longword(h,0xc461f6u,n); observe(h,FC_COMPARE_LONG,n,0x61a80000);
    if((int32_t)n<0x61a80000) { v=value_word(h,0xc458d0u); if(!bit(h,v,4)) { observe(h,FC_VALUE_OR_WORD,16,0); word(h,0xc458d0u,v|16); } }
    else {
        v=value_word(h,0xc458ceu); observe(h,FC_VALUE_AND_WORD,0xbfff,0); word(h,0xc458ceu,v&0xbfff);
        v=value_word(h,0xc458d0u); observe(h,FC_VALUE_AND_WORD,0xffef,0); word(h,0xc458d0u,v&0xffef); longword(h,0xc461f6u,0x61a80000);
    }
clear_inherited_height:
    longword(h,0xc461c6u,0);
check_ground_speed:
    record=lookup(h,native_game_image.page.c1.vars.current_record); v=value_word(h,record+110); observe(h,FC_COMPARE_WORD,v,0x3c0); if((int16_t)v>=0x3c0) return;
    pointer=lookup(h,GAME_REF(AdvanceMainLoopFlightControlsFrame, (frame) - 52u)->l2C); v=value_word(h,pointer); observe(h,FC_VALUE_AND_WORD,0xefff,0); word(h,pointer,v&0xefff); return;
airborne:
    pointer=lookup(h,GAME_REF(AdvanceMainLoopFlightControlsFrame, (frame) - 52u)->l2C); v=value_word(h,pointer);
    if(!bit(h,v,7)) {
        n=value_long(h,0xc456fau); record=lookup(h,native_game_image.page.c1.vars.current_record); m=((uint32_t)CONTROL_RECORD(record)->position_y); observe(h,FC_SPEED_LONG,m,0); observe(h,FC_COMPARE_LONG,m,n);
        if((int32_t)m>(int32_t)n) { record=lookup(h,native_game_image.page.c1.vars.current_record); longword(h,record+24,n); } return;
    }
    observe(h,FC_VALUE_AND_WORD,0xff7f,0); word(h,pointer,v&0xff7f); pointer=lookup(h,GAME_REF(AdvanceMainLoopFlightControlsFrame, (frame) - 52u)->l30); code=value_byte(h,pointer);
    if(bit(h,code,3)) { observe(h,FC_VALUE_AND_BYTE,0xf7,0); byte(h,pointer,code&0xf7); byte(h,0xc457c0u,4); }
    if(!test_word(h,frame-36)) {
        consume_input(h,FC_SAMPLE_TAKEOFF,w); n=value_long(h,0xc4590cu); m=native_game_image.page.c4.vars.readout_sample; observe(h,FC_SPEED_LONG,m,0); observe(h,FC_SPEED_SUB_LONG,n,0); m-=n;
        longword(h,0xc4590cu,m); add_long(h,0xc45910u,m); longword(h,0xc4590cu,0);
        record=lookup(h,native_game_image.page.c1.vars.current_record); code=value_byte(h,record+33); observe(h,FC_VALUE_OR_BYTE,1,0); record=lookup(h,native_game_image.page.c1.vars.current_record); byte(h,record+33,code|1);
        pointer=lookup(h,GAME_REF(AdvanceMainLoopFlightControlsFrame, (frame) - 52u)->l2C); v=value_word(h,pointer); observe(h,FC_VALUE_AND_WORD,0xefff,0); word(h,pointer,v&0xefff);
        v=value_word(h,0xc458d2u); observe(h,FC_VALUE_AND_WORD,0xfffd,0); word(h,0xc458d2u,v&0xfffd);
        v=value_word(h,0xc458cau); observe(h,FC_VALUE_OR_WORD,0x100,0); word(h,0xc458cau,v|0x100);
    } else consume_input(h,FC_REQUEST_CONTROL,w);
    pointer=lookup(h,GAME_REF(AdvanceMainLoopFlightControlsFrame, (frame) - 52u)->l30); code=value_byte(h,pointer); observe(h,FC_VALUE_AND_BYTE,0xfd,0); byte(h,pointer,code&0xfd);
}
void begin_main_loop_mission_reset(const FlightHooks *h) {
    FlightWorking w; uint8_t attempts; unsigned slot,i;
    observe(h,FC_VALUE_SWAP,0,0); observe(h,FC_VALUE_WORD,0x4005,0); w=consume(h,FC_RESET_MESSAGE); (void)w; observe(h,FC_VALUE_SWAP,0,0);
    observe(h,FC_COMPARE_BYTE,native_game_image.page.c4.vars.mode_select,6);
    if(native_game_image.page.c4.vars.mode_select==6) {
        attempts=native_game_image.page.c4.vars.player_phase; observe(h,FC_X_BYTE,attempts,0); observe(h,FC_X_SUB_BYTE,1,0); attempts=(uint8_t)(attempts-1);
        if(attempts) { observe(h,FC_X_ADD_BYTE,2,0); attempts=(uint8_t)(attempts+2); if(attempts) byte(h,0xc45798u,0); }
    }
    longword(h,0xc461f6u,0x61a800); byte(h,0xc461e3u,0x24); word(h,0xc461e4u,500);
    byte(h,0xc45843u,3); byte(h,0xc45844u,3); byte(h,0xc4584cu,16); byte(h,0xc4584du,16);
    byte(h,0xc4588bu,0); byte(h,0xc4588du,0); byte(h,0xc4588cu,0); word(h,0xc458c2u,0);
    for(slot=0;slot<3;++slot) for(i=0;i<41;++i) wr_u32(GAME_ADDR(Vars_C4, Vars_C4_base, control_request_183) + 512*slot + 4*i, 0);
    observe(h,FC_RESET_SLOTS,0,0);
}
void normalise_main_loop_control_vector(gaddr frame,const FlightHooks *h) {
    FlightWorking w={0}; uint32_t factor,length,quotient; uint16_t sign; unsigned shift;
    observe(h,FC_NORMALISE_ARGUMENTS,frame,0);
    w.value=GAME_REF(NormaliseMainLoopControlVectorFrame, (frame) - 2u)->u0A.f08l; w.z=GAME_REF(NormaliseMainLoopControlVectorFrame, (frame) - 2u)->f0C; w.rate=GAME_REF(NormaliseMainLoopControlVectorFrame, (frame) - 2u)->f10; w.depth=GAME_REF(NormaliseMainLoopControlVectorFrame, (frame) - 2u)->f14;
    sign=GAME_REF(NormaliseMainLoopControlVectorFrame, (frame) - 2u)->u0A.f08w; word(h,frame-2,sign); observe(h,FC_TEST_WORD,w.value,0);
    if(!(uint16_t)w.value) goto zero_vector;
    if((int16_t)w.value<0) { observe(h,FC_VALUE_NEG_WORD,0,0); w.value=narrow_word(w.value,(uint16_t)(0u-w.value)); }
    observe(h,FC_TURN_WORD,w.z,0); if((int16_t)w.z<0) observe(h,FC_TURN_NEG_WORD,0,0);
    observe(h,FC_X_WORD,w.rate,0); if((int16_t)w.rate<0) observe(h,FC_X_NEG_WORD,0,0);
    observe(h,FC_Y_WORD,w.depth,0); if((int16_t)w.depth<0) observe(h,FC_Y_NEG_WORD,0,0);
    w=consume_input(h,FC_NORMALISE_LENGTH,w); if(w.zero) goto zero_vector;
    observe(h,FC_TURN_LONG,8,0); shift=8; factor=sign_word(w.value); observe(h,FC_VALUE_EXT_LONG,factor,0); length=w.speed;
    for(;;) {
        observe(h,FC_COMPARE_LONG,factor,length); if((int32_t)factor>(int32_t)length) break;
        observe(h,FC_VALUE_ASL_LONG,2,0); factor<<=2; observe(h,FC_TURN_ADD_WORD,2,0); shift=(uint16_t)(shift+2);
    }
    for(;;) {
        observe(h,FC_VALUE_ASR_LONG,2,0); factor=shift_right(factor,2); observe(h,FC_TURN_SUB_WORD,2,0); shift=(uint16_t)(shift-2);
        observe(h,FC_COMPARE_WORD,shift,1); if((int16_t)shift<=1) break;
        observe(h,FC_COMPARE_LONG,factor,length); if((int32_t)factor<=(int32_t)length) break;
    }
    observe(h,FC_VALUE_ASL_LONG,2,0); factor<<=2; observe(h,FC_TURN_ADD_WORD,2,0); shift=(uint16_t)(shift+2);
    observe(h,FC_VALUE_ASL_LONG,8,0); factor<<=8;
    if(!(uint16_t)length) {
        if(!h || !h->divide_exception) abort(); w=h->divide_exception(h->context); quotient=w.value; shift=(uint16_t)w.turn;
    } else {
        quotient=factor/(uint16_t)length; quotient=quotient>0xffff?factor:((factor%(uint16_t)length)<<16)|quotient;
        observe(h,FC_NORMALISE_DIVIDE,(uint16_t)length,0);
    }
    w.z=shift_right((uint32_t)((int32_t)(int16_t)w.z*(int32_t)(int16_t)quotient),shift);
    w.rate=shift_right((uint32_t)((int32_t)(int16_t)w.rate*(int32_t)(int16_t)quotient),shift);
    w.depth=shift_right((uint32_t)((int32_t)(int16_t)w.depth*(int32_t)(int16_t)quotient),shift);
    observe(h,FC_NORMALISE_PRODUCTS,0,0); observe(h,FC_TEST_WORD,GAME_REF(NormaliseMainLoopControlVectorFrame, (frame) - 2u)->l02,0);
    if(((int16_t)GAME_REF(NormaliseMainLoopControlVectorFrame, (frame) - 2u)->l02)<0) { w.z=narrow_word(w.z,(uint16_t)(0u-w.z)); w.rate=narrow_word(w.rate,(uint16_t)(0u-w.rate)); w.depth=narrow_word(w.depth,(uint16_t)(0u-w.depth)); observe(h,FC_Z_NEG_WORD,0,0); observe(h,FC_RATE_NEG_WORD,0,0); observe(h,FC_DEPTH_NEG_WORD,0,0); }
    goto publish;
zero_vector:
    w.z=narrow_word(w.z,0); w.rate=narrow_word(w.rate,0); w.depth=narrow_word(w.depth,0);
    observe(h,FC_Z_WORD,0,0); observe(h,FC_RATE_WORD,0,0); observe(h,FC_DEPTH_WORD,0,0);
publish:
    native_game_image.page.c4.vars.normalized[0] = (uint16_t)w.z; native_game_image.page.c4.vars.normalized[1] = (uint16_t)w.rate; native_game_image.page.c4.vars.normalized[2] = (uint16_t)w.depth; observe(h,FC_NORMALISE_PUBLISH,0,0);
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
    counter=record->f39; record->f39 = (uint8_t)(counter+16); observe(h,FC_MEMORY_ADD_BYTE,counter,16);
    range=((uint16_t)record->f4A); observe(h,FC_COMPARE_WORD,range,0x480);
    if((int16_t)range>=0x480) {
        period=32; observe(h,FC_SPEED_LONG,32,0); observe(h,FC_COMPARE_WORD,((uint16_t)record->f4A),0x900);
        if(record->f4A>=0x900) { period=80; observe(h,FC_SPEED_LONG,80,0); }
        counter=value_byte(h,CONTROL_ADDR(record)+57); observe(h,FC_VALUE_AND_BYTE,0xf0,0); counter&=0xf0; observe(h,FC_COMPARE_BYTE,(uint8_t)period,counter);
        if(period>=(int8_t)counter) return;
    }
    and_byte(h,CONTROL_ADDR(record)+57,15); range=record->u2C.s2C.view_a; observe(h,FC_TURN_WORD,range,0); if((int16_t)range<0) return;
    observe(h,FC_RANGE_COMPONENTS,CONTROL_ADDR(record),0); dx=range_axis(CONTROL_ADDR(record),44,48,6,12); dz=range_axis(CONTROL_ADDR(record),46,50,8,14);
    dy=record->view_e-((uint32_t)record->height); if(native_sub_sign32(((int32_t)record->view_e),record->height)<0) dy=0u-dy;
    observe(h,FC_VALUE_LONG,0x7f00,0); observe(h,FC_COMPARE_LONG,dx,0x7f00); if((int32_t)dx>0x7f00) goto distant;
    observe(h,FC_COMPARE_LONG,dy,0x7f00); if((int32_t)dy>0x7f00) goto distant;
    observe(h,FC_COMPARE_LONG,dz,0x7f00); if((int32_t)dz>0x7f00) goto distant;
    w=consume(h,FC_CLASSIFY_LENGTH); record = w.record; range=(uint16_t)w.speed; word(h,CONTROL_ADDR(record)+74,range); memory_bit(h,CONTROL_ADDR(record)+4,0,FC_MEMORY_BIT_SET);
    observe(h,FC_COMPARE_WORD,range,0x36c0); if((int16_t)range>0x36c0) goto distant_flags;
    observe(h,FC_COMPARE_WORD,range,0x1e00);
    if((int16_t)range<=0x1e00) { observe(h,FC_COMPARE_BYTE,record->f7A,3); if(record->f7A==3) byte(h,CONTROL_ADDR(record)+122,4); }
    else { observe(h,FC_COMPARE_BYTE,record->f7A,4); if(record->f7A==4) byte(h,CONTROL_ADDR(record)+122,3); }
    if(!test_word(h,0xc459b6u)) return;
    observe(h,FC_COMPARE_WORD,range,0x1800); if((int16_t)range>0x1800) goto distant;
    observe(h,FC_COMPARE_WORD,range,0x300);
    if((int16_t)range<=0x300) { and_byte(h,CONTROL_ADDR(record)+99,15); or_byte(h,CONTROL_ADDR(record)+99,16); return; }
    and_byte(h,CONTROL_ADDR(record)+99,15); observe(h,FC_COMPARE_WORD,range,0xc00); or_byte(h,CONTROL_ADDR(record)+99,(int16_t)range>0xc00?48:32); return;
distant:
    word(h,CONTROL_ADDR(record)+74,0x7fff);
distant_flags:
    if(test_word(h,0xc459b6u)) or_byte(h,CONTROL_ADDR(record)+99,0xf0);
}
void update_main_loop_record_sight(FlightWorking w,const FlightHooks *h) {
    uint8_t counter; uint32_t a,b,c,sum; gaddr record=CONTROL_ADDR(w.record),viewer=w.viewer;
    if(!native_simulation_source_due()) return;
    counter=value_byte(h,record+57); observe(h,FC_VALUE_AND_BYTE,0xf0,0); counter&=0xf0; observe(h,FC_COMPARE_BYTE,counter,16); if(counter!=16) return;
    observe(h,FC_COMPARE_WORD,((uint16_t)CONTROL_RECORD(viewer)->f4A),0x3000); if(CONTROL_RECORD(viewer)->f4A>0x3000) goto clear_sight;
    observe(h,FC_SIGHT_DIFFERENCE,record,viewer); w=consume(h,FC_SIGHT_VECTOR); record=CONTROL_ADDR(w.record); viewer=w.viewer;
    a=(uint32_t)((int32_t)(int16_t)w.z*CONTROL_RECORD(viewer)->f96); b=(uint32_t)((int32_t)(int16_t)w.rate*CONTROL_RECORD(viewer)->f9C); c=(uint32_t)((int32_t)(int16_t)w.depth*CONTROL_RECORD(viewer)->fA2);
    sum=c+a; observe(h,FC_SIGHT_FACING,viewer,0); if(native_add_sign32((int32_t)sum,(int32_t)b)>=0) goto clear_sight;
    sum+=b; observe(h,FC_COMPARE_LONG,sum,0xffd40000); if((int32_t)sum>-0x2c0000) goto clear_sight;
    a=(uint32_t)((int32_t)CONTROL_RECORD(viewer)->f96*CONTROL_RECORD(record)->f96); b=(uint32_t)((int32_t)CONTROL_RECORD(viewer)->f9C*CONTROL_RECORD(record)->f9C); c=(uint32_t)((int32_t)CONTROL_RECORD(viewer)->fA2*CONTROL_RECORD(record)->fA2);
    sum=c+a; observe(h,FC_SIGHT_ALIGNMENT,record,viewer); if(native_add_sign32((int32_t)sum,(int32_t)b)<0) goto clear_sight;
    sum+=b; observe(h,FC_COMPARE_LONG,sum,0xd000000); if((int32_t)sum<0xd000000) goto clear_sight;
    memory_bit(h,record+4,5,FC_MEMORY_BIT_SET); return;
clear_sight:
    memory_bit(h,record+4,5,FC_MEMORY_BIT_CLEAR);
}
static void working_byte(uint32_t *field,const FlightHooks *h,enum FlightPhase p,uint8_t v) { *field=narrow_byte(*field,v); observe(h,p,v,0); }
static void working_word(uint32_t *field,const FlightHooks *h,enum FlightPhase p,uint16_t v) { *field=narrow_word(*field,v); observe(h,p,v,0); }
static void working_long(uint32_t *field,const FlightHooks *h,enum FlightPhase p,uint32_t v) { *field=v; observe(h,p,v,0); }
static void working_add_word(uint32_t *field,const FlightHooks *h,enum FlightPhase p,uint16_t v) { *field=narrow_word(*field,(uint16_t)(*field+v)); observe(h,p,v,0); }
static void working_sub_word(uint32_t *field,const FlightHooks *h,enum FlightPhase p,uint16_t v) { *field=narrow_word(*field,(uint16_t)(*field-v)); observe(h,p,v,0); }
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
    B(value,FC_VALUE_BYTE,w.record->f62); w.value=narrow_byte(w.value,w.value&0xf0); observe(h,FC_VALUE_AND_BYTE,0xf0,0); observe(h,FC_COMPARE_BYTE,w.value,0);
    if(!(uint8_t)w.value) goto unclassified_record;
    observe(h,FC_COMPARE_BYTE,w.value,0x30); if((uint8_t)w.value==0x30) goto autonomous_motion;
    observe(h,FC_COMPARE_BYTE,w.value,0x20); if((uint8_t)w.value==0x20) goto keep_record;
    value=w.record->f4C; w.record->f4C = (uint16_t)(value+native_simulation_delta(CONTROL_ADDR(w.record)+76,-1)); observe(h,FC_MEMORY_SUB_WORD,value,1);
    if(!byte_bit(h,CONTROL_ADDR(w.record),4) || !test_byte(h,0xc4578eu)) goto keep_record;
    if(byte_bit(h,CONTROL_ADDR(w.record)+32,1)) {
        longword(h,CONTROL_ADDR(w.record)+52,0); word(h,CONTROL_ADDR(w.record)+44,w.record->u04.s04.u06.s06.u06.cell_x); word(h,CONTROL_ADDR(w.record)+46,w.record->u04.s04.u06.s06.u08.cell_z); word(h,CONTROL_ADDR(w.record)+48,((uint16_t)w.record->u0A.s0A.x_fraction)); word(h,CONTROL_ADDR(w.record)+50,((uint16_t)w.record->z_fraction));
        W(value,FC_VALUE_WORD,w.record->f6C); observe(h,FC_COMPARE_WORD,w.value,0x1200);
        /* C23A7E damaged-aircraft slew: scale the constant rate before its
         * endpoint clamp. Scaling a clamped increment creates a false decay. */
        if((int16_t)w.value<=0x1200) { AW(value,FC_VALUE_ADD_WORD,(uint16_t)native_simulation_delta(CONTROL_ADDR(w.record)+108,0x90)); observe(h,FC_COMPARE_WORD,w.value,0x1200); if((int16_t)w.value>0x1200) W(value,FC_VALUE_WORD,0x1200); }
        else { SW(value,FC_VALUE_SUB_WORD,(uint16_t)-native_simulation_delta(CONTROL_ADDR(w.record)+108,-0x90)); observe(h,FC_COMPARE_WORD,w.value,0x1200); if((int16_t)w.value<0x1200) W(value,FC_VALUE_WORD,0x1200); }
        word(h,CONTROL_ADDR(w.record)+108,(uint16_t)w.value); word(h,CONTROL_ADDR(w.record)+110,(uint16_t)w.value); word(h,CONTROL_ADDR(w.record)+2,w.record->u00.s00.u02.f02w&0xdff7); goto keep_record;
    }
    if(byte_bit(h,CONTROL_ADDR(w.record)+2,0)) goto route_motion;
    value=w.record->u2C.s2C.view_a; observe(h,FC_TEST_WORD,value,0); if((int16_t)value<0) goto route_motion;
    w=consume_input(h,FC_CLASSIFY_RECORD,w); W(turn,FC_TURN_WORD,w.record->f6C); observe(h,FC_COMPARE_BYTE,w.record->view_link,255);
    if(w.record->view_link==255) {
        observe(h,FC_COMPARE_BYTE,w.record->f62,20); if(w.record->f62!=20) goto default_heading;
        W(speed,FC_SPEED_WORD,w.record->u00.s00.u02.f02w); w.speed=narrow_word(w.speed,w.speed&0x80); observe(h,FC_SPEED_AND_WORD,0x80,0);
        if((uint16_t)w.speed) { W(speed,FC_SPEED_WORD,w.record->f6C); observe(h,FC_COMPARE_WORD,w.speed,0x100); if((int16_t)w.speed<0x100) goto no_heading; observe(h,FC_SPEED_ASR_WORD,1,0); w.speed=narrow_word(w.speed,(uint16_t)((int16_t)w.speed>>1)); goto blend_heading; }
        W(speed,FC_SPEED_WORD,0x1680); observe(h,FC_COMPARE_LONG,((uint32_t)w.record->height),0x6c0); if(w.record->height>0x6c0) goto minimum_heading;
        code=w.record->f7C; observe(h,FC_TEST_BYTE,code,0); if((int8_t)code<0) memory_bit(h,CONTROL_ADDR(w.record)+124,7,FC_MEMORY_BIT_CHANGE);
        W(speed,FC_SPEED_WORD,0x600); goto minimum_heading;
    }
    w.auxiliary=0xc46184u; observe(h,FC_AUXILIARY,w.auxiliary,0); B(speed,FC_SPEED_BYTE,w.record->view_link); observe(h,FC_COMPARE_BYTE,w.speed,255);
    if((uint8_t)w.speed!=255) {
        w.speed=narrow_word(w.speed,w.speed&0x7f); observe(h,FC_SPEED_AND_WORD,0x7f,0); w.speed=narrow_word(w.speed,(uint16_t)(w.speed<<8)); observe(h,FC_SPEED_ASL_WORD,8,0);
        AW(speed,FC_SPEED_ADD_WORD,w.speed); w.auxiliary+=(uint32_t)(int32_t)(int16_t)w.speed; observe(h,FC_AUXILIARY,w.auxiliary,0);
        if(!byte_bit(h,CONTROL_ADDR(w.record)+1,6)) { byte(h,CONTROL_ADDR(w.record)+56,0x80); w.auxiliary=0xc46184u; observe(h,FC_AUXILIARY,w.auxiliary,0); }
    }
    W(speed,FC_SPEED_WORD,CONTROL_RECORD(w.auxiliary)->f6C); W(value,FC_VALUE_WORD,w.speed);
    if(byte_bit(h,CONTROL_ADDR(w.record)+4,5)) {
        observe(h,FC_COMPARE_WORD,((uint16_t)w.record->f4A),0x240); if(w.record->f4A<=0x240) goto double_heading;
        observe(h,FC_COMPARE_WORD,((uint16_t)w.record->f4A),0x600); if(w.record->f4A>=0x600) goto reduce_heading; goto minimum_heading;
    }
    if(!byte_bit(h,CONTROL_ADDR(w.record)+2,0)) {
        B(x,FC_X_BYTE,w.record->u04.s04.u04.s04.kind); if((uint8_t)w.x) { observe(h,FC_COMPARE_BYTE,w.x,1); if((uint8_t)w.x!=1) {
            observe(h,FC_COMPARE_WORD,((uint16_t)w.record->f4A),0x360); if(w.record->f4A<=0x360) goto minimum_heading;
            observe(h,FC_COMPARE_BYTE,w.x,6); if((uint8_t)w.x==6) goto double_heading; goto reduce_heading;
        } }
    }
    B(x,FC_X_BYTE,w.record->f64); w.x=narrow_word(w.x,w.x&0x60); observe(h,FC_X_AND_WORD,0x60,0);
    observe(h,FC_COMPARE_WORD,((uint16_t)w.record->f4A),0x180); if(w.record->f4A<0x180) goto reduce_heading;
    observe(h,FC_COMPARE_WORD,w.x,0x60); if((uint16_t)w.x!=0x60) goto check_reduced_heading;
double_heading:
    observe(h,FC_COMPARE_WORD,((uint16_t)w.record->f4A),0x300); if(w.record->f4A>=0x300) goto default_heading;
    AW(speed,FC_SPEED_ADD_WORD,w.speed); observe(h,FC_COMPARE_WORD,w.speed,0x1bc0); if((int16_t)w.speed<=0x1bc0) goto minimum_heading;
default_heading:
    observe(h,FC_COMPARE_BYTE,w.record->f62,21); if(w.record->f62==21) { W(speed,FC_SPEED_WORD,0x1ec0); goto minimum_heading; }
    if(byte_bit(h,CONTROL_ADDR(w.record)+1,3)) W(speed,FC_SPEED_WORD,0x15c0); else W(speed,FC_SPEED_WORD,0x1d40); goto minimum_heading;
check_reduced_heading:
    observe(h,FC_COMPARE_WORD,((uint16_t)w.record->f4A),0x300); if(w.record->f4A>0x300) goto minimum_heading;
reduce_heading:
    W(value,FC_VALUE_WORD,w.speed); observe(h,FC_VALUE_ASR_WORD,3,0); w.value=narrow_word(w.value,(uint16_t)((int16_t)w.value>>3)); observe(h,FC_COMPARE_WORD,w.value,0x420);
    if((int16_t)w.value>=0x420) W(value,FC_VALUE_WORD,0x420); SW(speed,FC_SPEED_SUB_WORD,w.value);
minimum_heading:
    observe(h,FC_COMPARE_WORD,w.speed,0x900); if((int16_t)w.speed<=0x900) W(speed,FC_SPEED_WORD,0x900);
blend_heading:
    AW(speed,FC_SPEED_ADD_WORD,w.turn); observe(h,FC_SPEED_ASR_WORD,1,0); w.speed=narrow_word(w.speed,(uint16_t)((int16_t)w.speed>>1)); W(value,FC_VALUE_WORD,w.speed); W(x,FC_X_WORD,0x90); W(y,FC_Y_WORD,w.x);
    negative=(int32_t)(int16_t)w.value-(int16_t)w.turn<0; SW(value,FC_VALUE_SUB_WORD,w.turn);
    if(negative) { w.value=narrow_word(w.value,(uint16_t)(0u-w.value)); observe(h,FC_VALUE_NEG_WORD,0,0); w.y=narrow_word(w.y,(uint16_t)(0u-w.y)); observe(h,FC_Y_NEG_WORD,0,0); }
    observe(h,FC_COMPARE_WORD,w.value,w.x); if((int16_t)w.value>=(int16_t)w.x) { AW(turn,FC_TURN_ADD_WORD,w.y); W(speed,FC_SPEED_WORD,w.turn); }
    observe(h,FC_COMPARE_WORD,w.speed,w.record->f6C); if((int16_t)w.speed==(int16_t)w.record->f6C) goto unchanged_heading;
    L(turn,FC_TURN_LONG,(int16_t)w.speed<(int16_t)w.record->f6C?2:1); goto publish_heading;
no_heading:
    byte(h,CONTROL_ADDR(w.record)+43,0);
unchanged_heading:
    L(turn,FC_TURN_LONG,0);
publish_heading:
    B(value,FC_VALUE_BYTE,w.record->controls); w.value=narrow_byte(w.value,w.value&0xfc); observe(h,FC_VALUE_AND_BYTE,0xfc,0); w.value=narrow_byte(w.value,w.value|w.turn); observe(h,FC_VALUE_OR_BYTE,w.turn,0); byte(h,CONTROL_ADDR(w.record)+101,(uint8_t)w.value);
route_motion:
    if(test_byte(h,0xc457aeu)) goto keep_record;
    observe(h,FC_COMPARE_BYTE,w.record->u04.s04.u04.s04.kind,8); if(w.record->u04.s04.u04.s04.kind!=8) goto select_record_reference;
    if(byte_bit(h,CONTROL_ADDR(w.record)+2,0)) goto select_record_reference;
    observe(h,FC_COMPARE_WORD,((uint16_t)w.record->f4A),0x480); if(w.record->f4A>0x480) goto select_record_reference;
    L(value,FC_VALUE_LONG,0); B(value,FC_VALUE_BYTE,w.record->f3A); AW(value,FC_VALUE_ADD_WORD,w.value);
    w.route=0xc295e0u; observe(h,FC_ROUTE,w.route,0); w.route+=(uint32_t)(int32_t)rd_s16(GAME_ADDR(Shape_w0_l0_w2_and_9_more_f09e51, w.route, u00.s00.w0) + (uint32_t)(int32_t)(int16_t)w.value); observe(h,FC_ROUTE,w.route,0);
    for(;;) {
        L(value,FC_VALUE_LONG,GAME_REF(Shape_w0_l0_w2_and_9_more_f09e51, w.route)->u00.l0); observe(h,FC_COMPARE_LONG,w.value,w.record->u2C.view_pair_ab);
        if(w.value==w.record->u2C.view_pair_ab) { L(value,FC_VALUE_LONG,GAME_REF(Shape_w0_l0_w2_and_9_more_f09e51, w.route)->u04.l4); observe(h,FC_COMPARE_LONG,w.value,w.record->u30.view_pair_cd); if(w.value==w.record->u30.view_pair_cd) break; }
        w.route+=10; observe(h,FC_ROUTE,w.route,0); value=GAME_REF(Shape_w0_l0_w2_and_9_more_f09e51, w.route)->u00.s00.w0; observe(h,FC_TEST_WORD,value,0);
        if((int16_t)value<0) { word(h,0xc4599eu,0x35); w=consume_input(h,FC_ROUTE_FAULT,w); goto select_record_reference; }
    }
    value=GAME_REF(Shape_w0_l0_w2_and_9_more_f09e51, w.route)->wA; observe(h,FC_TEST_WORD,value,0);
    if((int16_t)value<0) { if(!(memory_bit(h,CONTROL_ADDR(w.record)+1,7,FC_MEMORY_BIT_CLEAR)&0x80)) goto select_record_reference;
        observe(h,FC_COMPARE_BYTE,w.record->f62,21); if(w.record->f62==21) word(h,CONTROL_ADDR(w.record),w.record->u00.s00.u00.head|0x200); }
    else {
        observe(h,FC_ROUTE_LOAD,w.route+10,0); w.value=sign_word(GAME_REF(Shape_w0_l0_w2_and_9_more_f09e51, w.route)->wA); w.speed=sign_word(GAME_REF(Shape_w0_l0_w2_and_9_more_f09e51, w.route)->wC); w.turn=sign_word(GAME_REF(Shape_w0_l0_w2_and_9_more_f09e51, w.route)->wE); w.x=sign_word(GAME_REF(Shape_w0_l0_w2_and_9_more_f09e51, w.route)->w10); w.y=sign_word(GAME_REF(Shape_w0_l0_w2_and_9_more_f09e51, w.route)->w12);
        w.record->u2C.s2C.view_a = (uint16_t)w.value; w.record->u2C.s2C.view_b = (uint16_t)w.speed; w.record->u30.s30.view_c = (uint16_t)w.turn; w.record->u30.s30.view_d = (uint16_t)w.x; observe(h,FC_ROUTE_STORE,0,0);
        w.y=sign_word(w.y); observe(h,FC_Y_EXT_LONG,w.y,0); longword(h,CONTROL_ADDR(w.record)+52,w.y); word(h,CONTROL_ADDR(w.record)+74,0x7fff);
    }
select_record_reference:
    observe(h,FC_COMPARE_BYTE,w.record->u04.s04.u04.s04.kind,8); if(w.record->u04.s04.u04.s04.kind==8) goto finish_view_status;
    W(value,FC_VALUE_WORD,w.record->u00.s00.u00.head); W(speed,FC_SPEED_WORD,w.value); w.value=narrow_word(w.value,w.value&8); observe(h,FC_VALUE_AND_WORD,8,0);
    if((uint16_t)w.value) { w.speed=narrow_word(w.speed,w.speed&2); observe(h,FC_SPEED_AND_WORD,2,0); if((uint16_t)w.speed) goto clear_reference_flag; goto keep_record; }
    w.viewer=0xc46184u; observe(h,FC_VIEWER,w.viewer,0); B(value,FC_VALUE_BYTE,w.record->view_link); observe(h,FC_COMPARE_BYTE,w.value,255);
    if((uint8_t)w.value==255) goto select_nearest_reference;
    w.value=narrow_word(w.value,w.value&0x7f); observe(h,FC_VALUE_AND_WORD,0x7f,0); w.value=narrow_word(w.value,(uint16_t)(w.value<<8)); observe(h,FC_VALUE_ASL_WORD,8,0); AW(value,FC_VALUE_ADD_WORD,w.value);
    w.viewer+=(uint32_t)(int32_t)(int16_t)w.value; observe(h,FC_VIEWER,w.viewer,0); goto check_reference;
autonomous_motion:
    B(speed,FC_SPEED_BYTE,native_game_image.page.c4.vars.context_aux); w.speed=narrow_byte(w.speed,w.speed|native_game_image.page.c4.vars.post_input_event); observe(h,FC_SPEED_OR_BYTE,native_game_image.page.c4.vars.post_input_event,0); if((uint8_t)w.speed) goto keep_record;
    W(speed,FC_SPEED_WORD,w.record->u00.s00.u00.head); w.speed=narrow_word(w.speed,w.speed&0x400); observe(h,FC_SPEED_AND_WORD,0x400,0);
    if((uint16_t)w.speed) { word(h,w.auxiliary+2,CONTROL_RECORD(w.auxiliary)->u00.s00.u02.f02w|32); goto clear_record; }
    w.value=((uint32_t)w.record->f3E); w.speed=w.record->f42; w.turn=w.record->f46; observe(h,FC_MOTION_LOAD,CONTROL_ADDR(w.record),0);
    if(byte_bit(h,CONTROL_ADDR(w.record),7)) {
        W(x,FC_X_WORD,w.record->f4C);
        if((int16_t)w.x>0) { observe(h,FC_COMPARE_WORD,w.x,5); if((int16_t)w.x<5) { value=w.record->f4C; w.record->f4C = (uint16_t)(value+native_simulation_delta(CONTROL_ADDR(w.record)+76,-1)); observe(h,FC_MEMORY_SUB_WORD,value,1); } else word(h,CONTROL_ADDR(w.record)+76,4); }
        value=w.record->f4C; observe(h,FC_TEST_WORD,value,0);
        if((int16_t)value<=0) {
            observe(h,FC_COMPARE_BYTE,w.record->f62,48);
            if(w.record->f62==48 && !test_byte(h,0xc4582au)) { observe(h,FC_COMPARE_BYTE,w.record->f62,48); if(w.record->f62==48) { byte(h,0xc4582au,2); byte(h,0xc4582cu,4); } }
        }
        observe(h,FC_COMPARE_LONG,w.value,0xc0); if((int32_t)w.value<0xc0) { w.value+=12; observe(h,FC_VALUE_ADD_LONG,12,0); }
        L(speed,FC_SPEED_LONG,0); observe(h,FC_TEST_LONG,w.turn,0);
        if((int32_t)w.turn<=0) { ++w.turn; observe(h,FC_TURN_ADD_LONG,1,0); }
        else { --w.turn; observe(h,FC_TURN_SUB_LONG,1,0); } goto publish_autonomous_motion;
    }
    W(x,FC_X_WORD,w.record->f4C);
    if((int16_t)w.x<0) { add_word(h,CONTROL_ADDR(w.record)+76,(uint16_t)native_simulation_delta(CONTROL_ADDR(w.record)+76,1)); L(rate,FC_RATE_LONG,6); goto check_motion_reset; }
    add_word(h,CONTROL_ADDR(w.record)+76,(uint16_t)native_simulation_delta(CONTROL_ADDR(w.record)+76,1)); L(rate,FC_RATE_LONG,2); observe(h,FC_COMPARE_WORD,w.record->f4C,3); if(((int16_t)w.record->f4C)<3) goto decelerate_motion;
    L(rate,FC_RATE_LONG,3); observe(h,FC_COMPARE_BYTE,w.record->f62,48); if(w.record->f62!=48) goto decelerate_motion;
    W(y,FC_Y_WORD,native_game_image.page.c4.vars.control_records);
    if(!bit(h,w.y,6)) goto reset_motion;
    if(!bit(h,w.y,2)) goto check_motion_reset;
    observe(h,FC_COMPARE_WORD,w.record->f4C,5); if(((int16_t)w.record->f4C)<5) goto reset_motion; goto decelerate_motion;
check_motion_reset:
    W(y,FC_Y_WORD,native_game_image.page.c4.vars.control_records); w.y=narrow_word(w.y,w.y&0x600); observe(h,FC_Y_AND_WORD,0x600,0); if((uint16_t)w.y) goto reset_motion;
    observe(h,FC_COMPARE_LONG,((uint32_t)w.record->position_y),0x2000); if(w.record->position_y<0x2000) goto reset_motion;
    observe(h,FC_COMPARE_WORD,w.record->f4C,20); if(((int16_t)w.record->f4C)<20) goto decelerate_motion;
reset_motion:
    saved_value=w.value; saved_speed=w.speed; saved_turn=w.turn; observe(h,FC_SAVE_MOTION,0,0);
    if(test_byte(h,0xc457b5u)) {
        W(speed,FC_SPEED_WORD,native_game_image.page.c4.vars.u59B4.stream_mode); observe(h,FC_COMPARE_WORD,w.speed,native_game_image.page.c4.vars.target_record);
        if((int16_t)w.speed!=(int16_t)native_game_image.page.c4.vars.target_record) { w=consume_input(h,FC_REFRESH_VIEW,w); byte(h,0xc457d9u,0); w=consume_input(h,FC_REFRESH_SCENE,w); }
    }
    w.value=saved_value; w.speed=saved_speed; w.turn=saved_turn; observe(h,FC_RESTORE_MOTION,0,0);
decelerate_motion:
    L(y,FC_Y_LONG,w.value); if((int32_t)w.y<0) { w.y=0u-w.y; observe(h,FC_Y_NEG_LONG,0,0); }
    L(z,FC_Z_LONG,w.turn); if((int32_t)w.z<0) { w.z=0u-w.z; observe(h,FC_Z_NEG_LONG,0,0); }
    observe(h,FC_COMPARE_LONG,w.z,w.y); if((int32_t)w.z<(int32_t)w.y) { old=w.y; w.y=w.z; w.z=old; observe(h,FC_EXCHANGE_Y_Z,0,0); }
    W(y,FC_Y_WORD,w.record->f4C); w.y=narrow_word(w.y,(uint16_t)(0u-w.y)); observe(h,FC_Y_NEG_WORD,0,0);
    negative=(int32_t)(int16_t)w.y+240<=0; w.y=narrow_word(w.y,(uint16_t)(w.y+240)); observe(h,FC_Y_ADD_WORD,240,0); if(negative) W(y,FC_Y_WORD,0);
    w.y=sign_word(w.y); observe(h,FC_Y_EXT_LONG,w.y,0); observe(h,FC_COMPARE_LONG,w.z,w.y);
    if((int32_t)w.z>=(int32_t)w.y) {
        L(y,FC_Y_LONG,w.value); L(z,FC_Z_LONG,w.turn); w.y=shift_right(w.y,w.rate); observe(h,FC_Y_ASR_LONG,w.rate,0); w.value-=w.y; observe(h,FC_VALUE_SUB_LONG,w.y,0);
        w.z=shift_right(w.z,w.rate); observe(h,FC_Z_ASR_LONG,w.rate,0); w.turn-=w.z; observe(h,FC_TURN_SUB_LONG,w.z,0);
    }
    observe(h,FC_COMPARE_WORD,w.record->f4C,3);
    if(((int16_t)w.record->f4C)>=3) { observe(h,FC_TEST_LONG,w.speed,0); if((int32_t)w.speed>0) { w.speed-=960; observe(h,FC_SPEED_SUB_LONG,960,0); goto publish_autonomous_motion; } }
    observe(h,FC_COMPARE_LONG,w.speed,0xfffffd00);
    if((int32_t)w.speed>-768) { w.speed-=60; observe(h,FC_SPEED_SUB_LONG,60,0); }
    else { w.speed+=0xfffffd00; observe(h,FC_SPEED_ADD_LONG,0xfffffd00,0); w.speed=shift_right(w.speed,1); observe(h,FC_SPEED_ASR_LONG,1,0); }
publish_autonomous_motion:
    w.value=native_simulation_long(CONTROL_ADDR(w.record)+62,((uint32_t)w.record->f3E),w.value);
    w.speed=native_simulation_long(CONTROL_ADDR(w.record)+66,w.record->f42,w.speed);
    w.turn=native_simulation_long(CONTROL_ADDR(w.record)+70,w.record->f46,w.turn);
    w.record->f3E = w.value; w.record->f42 = w.speed; w.record->f46 = w.turn; observe(h,FC_MOTION_STORE,0,0);
    observe(h,FC_TEST_LONG,w.value,0); if((int32_t)w.value<0) { w.value=0u-w.value; observe(h,FC_VALUE_NEG_LONG,0,0); }
    observe(h,FC_TEST_LONG,w.speed,0); if((int32_t)w.speed<0) { w.speed=0u-w.speed; observe(h,FC_SPEED_NEG_LONG,0,0); }
    observe(h,FC_TEST_LONG,w.turn,0); if((int32_t)w.turn<0) { w.turn=0u-w.turn; observe(h,FC_TURN_NEG_LONG,0,0); }
    observe(h,FC_COMPARE_LONG,w.speed,w.value);
    if((int32_t)w.speed>(int32_t)w.value) { observe(h,FC_COMPARE_LONG,w.turn,w.speed); L(value,FC_VALUE_LONG,(int32_t)w.turn>(int32_t)w.speed?w.turn:w.speed); }
    else { observe(h,FC_COMPARE_LONG,w.turn,w.value); if((int32_t)w.turn>(int32_t)w.value) L(value,FC_VALUE_LONG,w.turn); }
    w.value=shift_right(w.value,2); observe(h,FC_VALUE_ASR_LONG,2,0); word(h,CONTROL_ADDR(w.record)+110,(uint16_t)w.value); goto keep_record;
unclassified_record:
    if(!byte_bit(h,CONTROL_ADDR(w.record)+1,6)) return w;
    B(speed,FC_SPEED_BYTE,native_game_image.page.c4.vars.context_aux); w.speed=narrow_byte(w.speed,w.speed|native_game_image.page.c4.vars.post_input_event); observe(h,FC_SPEED_OR_BYTE,native_game_image.page.c4.vars.post_input_event,0);
    if(!(uint8_t)w.speed) {
        value=w.record->f4C;const int32_t delta=native_simulation_delta(CONTROL_ADDR(w.record)+76,-1);
        w.record->f4C = (uint16_t)(value+delta);observe(h,FC_MEMORY_SUB_WORD,value,1);
        if((int32_t)(int16_t)value+delta<=0) goto clear_record;
    }
    W(speed,FC_SPEED_WORD,w.record->u00.s00.u00.head); w.speed=narrow_word(w.speed,w.speed&0x400); observe(h,FC_SPEED_AND_WORD,0x400,0);
    if(!(uint16_t)w.speed) { W(speed,FC_SPEED_WORD,w.record->f4C); observe(h,FC_COMPARE_WORD,w.speed,50); if((int16_t)w.speed>=50) goto accelerate_heading;
        observe(h,FC_COMPARE_WORD,w.speed,12); if((int16_t)w.speed<12) word(h,CONTROL_ADDR(w.record),w.record->u00.s00.u00.head|0x400); }
    W(speed,FC_SPEED_WORD,0x3000); goto approach_heading;
selected_reference_heading:
    W(speed,FC_SPEED_WORD,0x4200);
approach_heading:
    longword(h,CONTROL_ADDR(w.record)+52,0); W(value,FC_VALUE_WORD,w.record->f6C); observe(h,FC_COMPARE_WORD,w.value,w.speed);
    /* C23A7E's unclassified-record missile slew: per-source-update rates,
     * not assignments. Scale before the target clamps, as for aircraft. */
    if((int16_t)w.value<=(int16_t)w.speed) { AW(value,FC_VALUE_ADD_WORD,(uint16_t)native_simulation_delta(CONTROL_ADDR(w.record)+108,0x240)); observe(h,FC_COMPARE_WORD,w.value,w.speed); if((int16_t)w.value>(int16_t)w.speed) W(value,FC_VALUE_WORD,w.speed); }
    else { SW(value,FC_VALUE_SUB_WORD,(uint16_t)-native_simulation_delta(CONTROL_ADDR(w.record)+108,-0x240)); observe(h,FC_COMPARE_WORD,w.value,w.speed); if((int16_t)w.value<(int16_t)w.speed) W(value,FC_VALUE_WORD,w.speed); }
    word(h,CONTROL_ADDR(w.record)+108,(uint16_t)w.value); word(h,CONTROL_ADDR(w.record)+110,(uint16_t)w.value); goto keep_record;
accelerate_heading:
    W(value,FC_VALUE_WORD,w.record->f6C); AW(value,FC_VALUE_ADD_WORD,(uint16_t)native_simulation_delta(CONTROL_ADDR(w.record)+108,0x1e0)); observe(h,FC_COMPARE_WORD,w.value,0x4200); if((int16_t)w.value>0x4200) W(value,FC_VALUE_WORD,0x4200);
    word(h,CONTROL_ADDR(w.record)+108,(uint16_t)w.value); word(h,CONTROL_ADDR(w.record)+110,(uint16_t)w.value);
    if(!byte_bit(h,CONTROL_ADDR(w.record)+1,1)) goto track_target;
    word(h,CONTROL_ADDR(w.record),w.record->u00.s00.u00.head&0xfffe); if(!byte_bit(h,CONTROL_ADDR(w.record)+1,3)) goto track_target; goto select_reference_target;
clear_reference_flag:
    word(h,CONTROL_ADDR(w.record),w.record->u00.s00.u00.head&0xfffe); if(!byte_bit(h,CONTROL_ADDR(w.record)+1,3)) goto keep_record;
select_reference_target:
    W(value,FC_VALUE_WORD,((uint16_t)native_game_image.page.c4.vars.selected_record)); observe(h,FC_COMPARE_WORD,w.value,0xffff); if((uint16_t)w.value==0xffff) goto selected_reference_heading;
    observe(h,FC_COMPARE_WORD,w.value,native_game_image.page.c4.vars.script_record); if((uint16_t)w.value==native_game_image.page.c4.vars.script_record) goto selected_reference_heading;
    w.auxiliary=0xc46184u; observe(h,FC_AUXILIARY,w.auxiliary,0); w.auxiliary+=(uint32_t)(int32_t)(int16_t)w.value; observe(h,FC_AUXILIARY,w.auxiliary,0);
    word(h,CONTROL_ADDR(w.record)+44,CONTROL_RECORD(w.auxiliary)->u04.s04.u06.s06.u06.cell_x); word(h,CONTROL_ADDR(w.record)+46,CONTROL_RECORD(w.auxiliary)->u04.s04.u06.s06.u08.cell_z);
    w.turn=sign_word(((uint16_t)CONTROL_RECORD(w.auxiliary)->u0A.s0A.x_fraction)); w.x=sign_word(((uint16_t)CONTROL_RECORD(w.auxiliary)->z_fraction)); observe(h,FC_REFERENCE_PAIR_LOAD,w.auxiliary+12,0); L(y,FC_Y_LONG,((uint32_t)CONTROL_RECORD(w.auxiliary)->height));
    w.record->u30.s30.view_c = (uint16_t)w.turn; w.record->u30.s30.view_d = (uint16_t)w.x; observe(h,FC_REFERENCE_PAIR_STORE,0,0); longword(h,CONTROL_ADDR(w.record)+52,w.y);
    w.value=narrow_word(w.value,(uint16_t)w.value>>8); observe(h,FC_VALUE_LSR_WORD,8,0); w.value=narrow_word(w.value,(uint16_t)w.value>>1); observe(h,FC_VALUE_LSR_WORD,1,0);
    w.value=narrow_byte(w.value,w.value|0x80); observe(h,FC_VALUE_OR_BYTE,0x80,0); byte(h,CONTROL_ADDR(w.record)+56,(uint8_t)w.value); goto keep_record;
check_reference:
    observe(h,FC_COMPARE_BYTE,w.record->f7A,5); if(w.record->f7A==5) byte(h,CONTROL_ADDR(w.record)+122,3);
    if(!byte_bit(h,w.viewer+1,6)) goto resolve_zone;
    word(h,CONTROL_ADDR(w.record),w.record->u00.s00.u00.head|1); L(value,FC_VALUE_LONG,0xc46184u); observe(h,FC_COMPARE_LONG,w.value,w.viewer); if(w.value==w.viewer) goto prepare_view_projection;
select_nearest_reference:
    observe(h,FC_COMPARE_BYTE,w.record->u04.s04.u04.s04.kind,8); if(w.record->u04.s04.u04.s04.kind==8) goto prepare_view_projection;
    w.value=w.record->u14.position_x; w.speed=((uint32_t)w.record->position_y); w.turn=w.record->position_z; observe(h,FC_POSITION_LOAD,CONTROL_ADDR(w.record),0);
    w.x=native_game_image.page.c4.vars.u6198.origin_root_preset; w.y=native_game_image.page.c4.vars.origin_root_preset_04; w.z=native_game_image.page.c4.vars.origin_root_preset_08; observe(h,FC_REFERENCE_LOAD,0,0);
    observe(h,FC_COMPARE_BYTE,native_game_image.page.c4.vars.scene_dispatch_limit,3);
    if(((int8_t)native_game_image.page.c4.vars.scene_dispatch_limit)>=3) L(rate,FC_RATE_LONG,0x300000);
    else { observe(h,FC_COMPARE_BYTE,native_game_image.page.c4.vars.scene_dispatch_limit,2); L(rate,FC_RATE_LONG,((int8_t)native_game_image.page.c4.vars.scene_dispatch_limit)>=2?0x240000:0x180000); }
    negative=native_sub_sign32((int32_t)w.x,(int32_t)w.value)<0; w.x-=w.value; observe(h,FC_X_SUB_LONG,w.value,0); if(negative) { w.x=0u-w.x; observe(h,FC_X_NEG_LONG,0,0); }
    observe(h,FC_COMPARE_LONG,w.x,w.rate); if((int32_t)w.x>(int32_t)w.rate) goto prepare_view_projection;
    negative=native_sub_sign32((int32_t)w.y,(int32_t)w.speed)<0; w.y-=w.speed; observe(h,FC_Y_SUB_LONG,w.speed,0); if(negative) { w.y=0u-w.y; observe(h,FC_Y_NEG_LONG,0,0); }
    observe(h,FC_COMPARE_LONG,w.y,w.rate); if((int32_t)w.y>(int32_t)w.rate) goto prepare_view_projection;
    negative=native_sub_sign32((int32_t)w.z,(int32_t)w.turn)<0; w.z-=w.turn; observe(h,FC_Z_SUB_LONG,w.turn,0); if(negative) { w.z=0u-w.z; observe(h,FC_Z_NEG_LONG,0,0); }
    observe(h,FC_COMPARE_LONG,w.z,w.rate); if((int32_t)w.z>(int32_t)w.rate) goto prepare_view_projection; byte(h,CONTROL_ADDR(w.record)+56,0x80);
prepare_view_projection:
    W(value,FC_VALUE_WORD,w.record->u00.s00.u02.f02w); w.value=narrow_word(w.value,w.value&1); observe(h,FC_VALUE_AND_WORD,1,0);
    if((uint16_t)w.value) {
        if(byte_bit(h,CONTROL_ADDR(w.record)+100,8)) { W(y,FC_Y_WORD,byte_bit(h,CONTROL_ADDR(w.record)+100,1)?0x60:0xffa0); L(x,FC_X_LONG,0); W(z,FC_Z_WORD,0xffd0); }
        else { W(x,FC_X_WORD,byte_bit(h,CONTROL_ADDR(w.record)+100,1)?0xa8:0xffa0); L(y,FC_Y_LONG,0); W(z,FC_Z_WORD,0xffd0); }
    } else {
        W(x,FC_X_WORD,native_game_image.page.c4.vars.u58DA.stream_skip); w.x=narrow_word(w.x,w.x&255); observe(h,FC_X_AND_WORD,255,0);
        if(!(uint16_t)w.x) {
            B(x,FC_X_BYTE,20); B(y,FC_Y_BYTE,GAME_REF(Shape_w0_l0_w4_and_14_more_c88487, w.viewer)->b28); if((int8_t)w.y<0) { w.y=narrow_byte(w.y,(uint8_t)(0u-w.y)); observe(h,FC_Y_NEG_BYTE,0,0); }
            observe(h,FC_COMPARE_WORD,w.y,w.x);
            if((int16_t)w.y<=(int16_t)w.x) { B(y,FC_Y_BYTE,GAME_REF(Shape_w0_l0_w4_and_14_more_c88487, w.viewer)->b2A); if((int8_t)w.y<0) { w.y=narrow_byte(w.y,(uint8_t)(0u-w.y)); observe(h,FC_Y_NEG_BYTE,0,0); }
                observe(h,FC_COMPARE_BYTE,w.y,w.x); if((int8_t)w.y<=(int8_t)w.x) goto default_projection; }
            W(y,FC_Y_WORD,GAME_REF(Shape_w0_l0_w4_and_14_more_c88487, w.viewer)->w16); w.y=narrow_word(w.y,w.y&4); observe(h,FC_Y_AND_WORD,4,0); byte(h,0xc4578au,(uint8_t)w.y);
        }
default_projection:
        test_byte(h,0xc4578au); L(x,FC_X_LONG,0); L(y,FC_Y_LONG,0); W(z,FC_Z_WORD,0xffdc);
    }
    w=consume_input(h,FC_PROJECT_VIEW,w); L(x,FC_X_LONG,w.value); L(y,FC_Y_LONG,w.turn);
    w.x=shift_right(w.x,8); observe(h,FC_X_ASR_LONG,8,0); w.y=shift_right(w.y,8); observe(h,FC_Y_ASR_LONG,8,0);
    w.x=narrow_word(w.x,w.x&0x3fff); observe(h,FC_X_AND_WORD,0x3fff,0); w.y=narrow_word(w.y,w.y&0x3fff); observe(h,FC_Y_AND_WORD,0x3fff,0);
    w.value=swap_words(w.value); observe(h,FC_VALUE_SWAP,0,0); w.turn=swap_words(w.turn); observe(h,FC_TURN_SWAP,0,0);
    w.value=narrow_word(w.value,(uint16_t)((int16_t)w.value>>6)); observe(h,FC_VALUE_ASR_WORD,6,0); w.turn=narrow_word(w.turn,(uint16_t)((int16_t)w.turn>>6)); observe(h,FC_TURN_ASR_WORD,6,0);
    w.record->u2C.s2C.view_a = (uint16_t)w.value; w.record->u2C.s2C.view_b = (uint16_t)w.turn; w.record->u30.s30.view_c = (uint16_t)w.x; w.record->u30.s30.view_d = (uint16_t)w.y; observe(h,FC_PROJECTED_VIEW_STORE,0,0);
    w.speed=shift_right(w.speed,8); observe(h,FC_SPEED_ASR_LONG,8,0); longword(h,CONTROL_ADDR(w.record)+52,w.speed);
finish_view_status:
    if(byte_bit(h,CONTROL_ADDR(w.record)+32,1)) goto finish_pending;
    w=consume_input(h,FC_SIGHT_RECORD,w); B(value,FC_VALUE_BYTE,w.record->u04.s04.u04.s04.kind);
    if(!(uint8_t)w.value) goto select_status_row;
    observe(h,FC_COMPARE_BYTE,w.value,1); if((uint8_t)w.value==1) goto select_status_row;
    observe(h,FC_COMPARE_BYTE,w.value,6); if((uint8_t)w.value==6) goto finish_pending;
    observe(h,FC_COMPARE_BYTE,w.value,8);
    if((uint8_t)w.value==8) { observe(h,FC_COMPARE_BYTE,native_game_image.page.c4.vars.mode_select,5); if(native_game_image.page.c4.vars.mode_select!=5 || !test_byte(h,0xc457b7u)) goto finish_pending; }
select_status_row:
    if(!byte_bit(h,CONTROL_ADDR(w.record)+4,5)) goto finish_pending;
    w.route=0xc2bb98u; observe(h,FC_ROUTE,w.route,0); W(value,FC_VALUE_WORD,native_game_image.page.c4.vars.command_word); L(turn,FC_TURN_LONG,0);
    observe(h,FC_COMPARE_WORD,GAME_REF(Shape_w0_l0_w4_and_14_more_c88487, w.viewer)->w4A,0x300);
    if(((int16_t)GAME_REF(Shape_w0_l0_w4_and_14_more_c88487, w.viewer)->w4A)>0x300) { w.route+=96; observe(h,FC_ROUTE,w.route,0); observe(h,FC_COMPARE_WORD,GAME_REF(Shape_w0_l0_w4_and_14_more_c88487, w.viewer)->w4A,0xc00);
        if(((int16_t)GAME_REF(Shape_w0_l0_w4_and_14_more_c88487, w.viewer)->w4A)>0xc00) { w.route+=96; observe(h,FC_ROUTE,w.route,0); observe(h,FC_COMPARE_WORD,GAME_REF(Shape_w0_l0_w4_and_14_more_c88487, w.viewer)->w4A,0x1e00); if(((int16_t)GAME_REF(Shape_w0_l0_w4_and_14_more_c88487, w.viewer)->w4A)>0x1e00) { w.route+=96; observe(h,FC_ROUTE,w.route,0); goto publish_status_row; } }
        code=1;
    } else code=0;
    W(speed,FC_SPEED_WORD,w.record->f6C); negative=(int32_t)(int16_t)w.speed-((int16_t)GAME_REF(Shape_w0_l0_w4_and_14_more_c88487, w.viewer)->w6C)<0; SW(speed,FC_SPEED_SUB_WORD,GAME_REF(Shape_w0_l0_w4_and_14_more_c88487, w.viewer)->w6C);
    if(negative) { w.speed=narrow_word(w.speed,(uint16_t)(0u-w.speed)); observe(h,FC_SPEED_NEG_WORD,0,0); L(turn,FC_TURN_LONG,1); }
    observe(h,FC_COMPARE_WORD,w.speed,0xc0);
    if((int16_t)w.speed>=0xc0) { w.route+=32; observe(h,FC_ROUTE,w.route,0); observe(h,FC_TEST_BYTE,w.turn,0); if(!(uint8_t)w.turn) { w.route+=32; observe(h,FC_ROUTE,w.route,0); } }
    if(!code) { w.value=narrow_word(w.value,w.value&8); observe(h,FC_VALUE_AND_WORD,8,0); goto publish_status_row; }
    W(value,FC_VALUE_WORD,((uint16_t)native_game_image.page.c4.vars.selected_record)); if((int16_t)w.value<0) goto publish_status_row;
    observe(h,FC_COMPARE_WORD,w.value,native_game_image.page.c4.vars.script_record); if((uint16_t)w.value!=native_game_image.page.c4.vars.script_record || !test_byte(h,0xc457b7u)) goto publish_status_row;
    byte(h,0xc457b7u,0); w.route+=16; observe(h,FC_ROUTE,w.route,0);
publish_status_row:
    B(speed,FC_SPEED_BYTE,native_game_image.page.c4.vars.scene_dispatch_limit); w.speed=narrow_word(w.speed,(uint16_t)(int16_t)(int8_t)w.speed); observe(h,FC_SPEED_EXT_WORD,0,0); observe(h,FC_COMPARE_WORD,w.speed,3);
    if((int16_t)w.speed>3) L(speed,FC_SPEED_LONG,3); AW(speed,FC_SPEED_ADD_WORD,w.speed); AW(speed,FC_SPEED_ADD_WORD,w.speed);
    p=w.route+(uint32_t)(int32_t)(int16_t)w.speed; word(h,CONTROL_ADDR(w.record)+76,((uint16_t)GAME_REF(Shape_w0_w2, p)->w0)); W(value,FC_VALUE_WORD,((uint16_t)GAME_REF(Shape_w0_w2, p)->w2));
    observe(h,FC_COMPARE_BYTE,w.record->u04.s04.u04.s04.kind,8);
    if(w.record->u04.s04.u04.s04.kind==8 && byte_bit(h,CONTROL_ADDR(w.record)+1,3)) { memory_bit(h,CONTROL_ADDR(w.record)+1,3,FC_MEMORY_BIT_CLEAR); code=native_game_image.page.c4.vars.scene_dispatch_created; native_game_image.page.c4.vars.scene_dispatch_created = (uint8_t)(code+1); observe(h,FC_MEMORY_ADD_BYTE,code,1); code=native_game_image.page.c4.vars.scene_dispatch_admitted; native_game_image.page.c4.vars.scene_dispatch_admitted = (uint8_t)(code+1); observe(h,FC_MEMORY_ADD_BYTE,code,1); }
    byte(h,CONTROL_ADDR(w.record)+5,(uint8_t)w.value); goto finish_pending;
resolve_zone:
    if(!byte_bit(h,CONTROL_ADDR(w.record),4)) goto keep_record;
    w.viewer=native_game_image.page.c4.vars.post_input_record_list; observe(h,FC_VIEWER,w.viewer,0);
    for(;;) {
        for(;;) {
            value=GAME_REF(Shape_w0_l0_w4_and_14_more_c88487, w.viewer)->u00.w0; observe(h,FC_TEST_WORD,value,0); if((int16_t)value<0) break;
            W(value,FC_VALUE_WORD,GAME_REF(Shape_w0_l0_w4_and_14_more_c88487, w.viewer)->u04.s04.w4); w.value=narrow_word(w.value,w.value&255); observe(h,FC_VALUE_AND_WORD,255,0); observe(h,FC_COMPARE_WORD,w.value,native_game_image.page.c4.vars.u59B4.stream_mode); if((uint16_t)w.value==native_game_image.page.c4.vars.u59B4.stream_mode) goto publish_zone;
            w.viewer+=10; observe(h,FC_VIEWER,w.viewer,0);
        }
        B(value,FC_VALUE_BYTE,w.record->zone); if((int8_t)w.value<=0) { word(h,0xc4599eu,0x34); w=consume_input(h,FC_ZONE_FAULT,w); goto finish_pending; }
        w.viewer=0xc29720u; observe(h,FC_VIEWER,w.viewer,0); w.value=narrow_byte(w.value,(uint8_t)(w.value-1)); observe(h,FC_VALUE_SUB_BYTE,1,0);
        w.value=narrow_word(w.value,(uint16_t)(int16_t)(int8_t)w.value); observe(h,FC_VALUE_EXT_WORD,0,0); w.value=narrow_word(w.value,(uint16_t)(w.value<<2)); observe(h,FC_VALUE_ASL_WORD,2,0);
        w.viewer=rd_u32(GAME_ADDR(Shape_w0_l0_w4_and_14_more_c88487, w.viewer, u00.l0) + (uint32_t)(int32_t)(int16_t)w.value); observe(h,FC_VIEWER,w.viewer,0); w.viewer+=10; observe(h,FC_VIEWER,w.viewer,0);
    }
publish_zone:
    W(turn,FC_TURN_WORD,GAME_REF(Shape_w0_l0_w4_and_14_more_c88487, w.viewer)->u04.s04.w6); w.route=0xc295e0u; observe(h,FC_ROUTE,w.route,0); w.route+=(uint32_t)(int32_t)rd_s16(GAME_ADDR(Shape_w0_l0_w2_and_9_more_f09e51, w.route, u00.s00.w0) + (uint32_t)(int32_t)(int16_t)w.turn); observe(h,FC_ROUTE,w.route,0);
    w.turn=sign_word(GAME_REF(Shape_w0_l0_w2_and_9_more_f09e51, w.route)->u00.s00.w0); w.x=sign_word(GAME_REF(Shape_w0_l0_w2_and_9_more_f09e51, w.route)->u00.s00.w2); w.y=sign_word(GAME_REF(Shape_w0_l0_w2_and_9_more_f09e51, w.route)->u04.s04.w4); w.z=sign_word(GAME_REF(Shape_w0_l0_w2_and_9_more_f09e51, w.route)->u04.s04.w6); w.rate=sign_word(GAME_REF(Shape_w0_l0_w2_and_9_more_f09e51, w.route)->w8); observe(h,FC_ZONE_VIEW_LOAD,0,0); w.route+=10;
    word(h,CONTROL_ADDR(w.record)+44,(uint16_t)w.turn); word(h,CONTROL_ADDR(w.record)+46,(uint16_t)w.x); word(h,CONTROL_ADDR(w.record)+48,(uint16_t)w.y); word(h,CONTROL_ADDR(w.record)+50,(uint16_t)w.z); longword(h,CONTROL_ADDR(w.record)+52,w.rate); byte(h,CONTROL_ADDR(w.record)+56,255); memory_bit(h,CONTROL_ADDR(w.record)+1,0,FC_MEMORY_BIT_CLEAR); goto finish_pending;
track_target:
    word(h,CONTROL_ADDR(w.record),w.record->u00.s00.u00.head|1); B(value,FC_VALUE_BYTE,w.record->view_link); w.value=narrow_word(w.value,w.value&0x7f); observe(h,FC_VALUE_AND_WORD,0x7f,0);
    w.value=narrow_word(w.value,(uint16_t)(w.value<<8)); observe(h,FC_VALUE_ASL_WORD,8,0); AW(value,FC_VALUE_ADD_WORD,w.value);
    if(!(uint16_t)w.value) {
        observe(h,FC_COMPARE_BYTE,w.record->f62,0); B(speed,FC_SPEED_BYTE,((w.record->f62==0) ? native_game_image.page.c4.vars.mission_flags_b[0] : native_game_image.page.c4.vars.mission_flags_b[1])); if((uint8_t)w.speed) goto selected_control_target;
    }
    w.viewer=0xc46184u; observe(h,FC_VIEWER,w.viewer,0); w.viewer+=(uint32_t)(int32_t)(int16_t)w.value; observe(h,FC_VIEWER,w.viewer,0);
    if(!byte_bit(h,CONTROL_ADDR(w.record)+1,6)) memory_bit(h,CONTROL_ADDR(w.record)+1,7,FC_MEMORY_BIT_CLEAR);
    word(h,CONTROL_ADDR(w.record)+44,GAME_REF(Shape_w0_l0_w4_and_14_more_c88487, w.viewer)->u04.s04.w6); word(h,CONTROL_ADDR(w.record)+46,GAME_REF(Shape_w0_l0_w4_and_14_more_c88487, w.viewer)->u08.w8); word(h,CONTROL_ADDR(w.record)+48,GAME_REF(Shape_w0_l0_w4_and_14_more_c88487, w.viewer)->wC); word(h,CONTROL_ADDR(w.record)+50,GAME_REF(Shape_w0_l0_w4_and_14_more_c88487, w.viewer)->wE); longword(h,CONTROL_ADDR(w.record)+52,GAME_REF(Shape_w0_l0_w4_and_14_more_c88487, w.viewer)->l10); goto keep_record;
selected_control_target:
    w.viewer=0xc45c72u; observe(h,FC_VIEWER,w.viewer,0); w.speed=narrow_byte(w.speed,(uint8_t)(w.speed-1)); observe(h,FC_SPEED_SUB_BYTE,1,0);
    w.speed=narrow_word(w.speed,(uint16_t)(int16_t)(int8_t)w.speed); observe(h,FC_SPEED_EXT_WORD,0,0); w.speed=narrow_word(w.speed,(uint16_t)(w.speed<<6)); observe(h,FC_SPEED_ASL_WORD,6,0); w.viewer+=(uint32_t)(int32_t)(int16_t)w.speed; observe(h,FC_VIEWER,w.viewer,0);
    L(x,FC_X_LONG,0); L(z,FC_Z_LONG,0); W(x,FC_X_WORD,GAME_REF(Shape_w0_l0_w4_and_14_more_c88487, w.viewer)->w30); W(z,FC_Z_WORD,GAME_REF(Shape_w0_l0_w4_and_14_more_c88487, w.viewer)->w32); word(h,CONTROL_ADDR(w.record)+44,(uint16_t)w.x); word(h,CONTROL_ADDR(w.record)+46,(uint16_t)w.z);
    w.x=narrow_word(w.x,(uint16_t)(w.x<<6)); observe(h,FC_X_ASL_WORD,6,0); w.z=narrow_word(w.z,(uint16_t)(w.z<<6)); observe(h,FC_Z_ASL_WORD,6,0);
    w.x=swap_words(w.x); observe(h,FC_X_SWAP,0,0); w.z=swap_words(w.z); observe(h,FC_Z_SWAP,0,0);
    w.value=GAME_REF(Shape_w0_l0_w4_and_14_more_c88487, w.viewer)->u00.l0; w.speed=GAME_REF(Shape_w0_l0_w4_and_14_more_c88487, w.viewer)->u04.l4; w.turn=GAME_REF(Shape_w0_l0_w4_and_14_more_c88487, w.viewer)->u08.l8; observe(h,FC_SELECTED_CONTROL_LOAD,w.viewer,0);
    w.x+=w.value; observe(h,FC_X_ADD_LONG,w.value,0); w.z+=w.turn; observe(h,FC_Z_ADD_LONG,w.turn,0); L(y,FC_Y_LONG,w.speed);
    w.value=shift_right(w.value,8); observe(h,FC_VALUE_ASR_LONG,8,0); w.speed=shift_right(w.speed,8); observe(h,FC_SPEED_ASR_LONG,8,0); w.turn=shift_right(w.turn,8); observe(h,FC_TURN_ASR_LONG,8,0);
    word(h,CONTROL_ADDR(w.record)+48,(uint16_t)w.value); word(h,CONTROL_ADDR(w.record)+50,(uint16_t)w.turn); longword(h,CONTROL_ADDR(w.record)+52,w.speed); W(value,FC_VALUE_WORD,0x4800);
    negative=native_sub_sign32((int32_t)w.x,((int32_t)w.record->u14.position_x))<0; operand=w.record->u14.position_x; w.x-=operand; observe(h,FC_X_SUB_LONG,operand,0); if(negative) { w.x=0u-w.x; observe(h,FC_X_NEG_LONG,0,0); }
    observe(h,FC_COMPARE_LONG,w.x,w.value); if((int32_t)w.x>(int32_t)w.value) goto distant_control_target;
    negative=native_sub_sign32((int32_t)w.y,w.record->position_y)<0; operand=((uint32_t)w.record->position_y); w.y-=operand; observe(h,FC_Y_SUB_LONG,operand,0); if(negative) { w.y=0u-w.y; observe(h,FC_Y_NEG_LONG,0,0); }
    observe(h,FC_COMPARE_LONG,w.y,w.value); if((int32_t)w.y>(int32_t)w.value) goto distant_control_target;
    negative=native_sub_sign32((int32_t)w.z,((int32_t)w.record->position_z))<0; operand=w.record->position_z; w.z-=operand; observe(h,FC_Z_SUB_LONG,operand,0); if(negative) { w.z=0u-w.z; observe(h,FC_Z_NEG_LONG,0,0); }
    observe(h,FC_COMPARE_LONG,w.z,w.value); if((int32_t)w.z>(int32_t)w.value) goto distant_control_target;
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
