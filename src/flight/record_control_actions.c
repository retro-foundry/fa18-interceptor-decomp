/* Complete C153FC/C15688/C159AE/C15AD4/C181A0/C15138 original owners.
 * Direction, collision, rendering and sound consumers retain real child calls. */
#include "flight/record_control_actions.h"
#include "flight/simulation_time.h"
#include "flight/frame_layouts.h"
#include "flight/flight_record_actions.h"
#include "math/fixed_math.h"
#include <string.h>
#include <stdio.h>
#include "game/records.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include <stdlib.h>
#include "game/game_image.h"
#include "game/stream.h"
#define SELECTED_CONTROL 0xc18214u
#define CONTROL_VECTOR 0xc45a52u
static uint32_t consume(const RecordActionHooks *h,enum RecordActionChild c) {
    if(h && h->consume) return h->consume(h->context,c);
    abort();
}
static uint8_t *lookup(const RecordActionHooks *h,gaddr a) { return GAME_PTR(uint8_t,a); }
static uint16_t primary_word(const RecordActionHooks *h,const void *a) { return *(const uint16_t *)a; }
static uint32_t primary_long(const RecordActionHooks *h,const void *a) { return *(const uint32_t *)a; }
static void word(const RecordActionHooks *h,void *a,uint16_t v) { *(uint16_t *)a = v; }
static void longword(const RecordActionHooks *h,void *a,uint32_t v) { *(uint32_t *)a = v; }
static void byte(const RecordActionHooks *h,void *a,uint8_t v) { *(uint8_t *)a = v; }
static int bit(const RecordActionHooks *h,uint32_t v,unsigned index) { return (v&(1u<<index))!=0; }
static uint32_t extend(const RecordActionHooks *h,uint16_t v) { uint32_t x=(uint32_t)(int32_t)(int16_t)v; return x; }
static uint32_t shifted(uint32_t v,unsigned n) { return (uint32_t)((int32_t)v>>n); }
static void add_long(const RecordActionHooks *h,uint32_t *a,uint32_t n) { *a += n; }
static void subtract_long(const RecordActionHooks *h,uint32_t *a,uint32_t n) { *a -= n; }
static void wrap_control_axis(const RecordActionHooks *h, uint8_t *saved, unsigned cell_offset) {
    uint8_t *a=saved;
    uint8_t *record; uint32_t position=(*(uint32_t *)a); uint16_t cell;

    if((int32_t)position<0) {
        record=game_ptr_get(native_game_image.page.c1.vars.selected_control); cell=primary_word(h,record+cell_offset); --cell;
        record=game_ptr_get(native_game_image.page.c1.vars.selected_control); word(h,record+cell_offset,cell);
        if((int16_t)cell<0) word(h,record+cell_offset,127);
        a=saved; add_long(h,(uint32_t *)(a),0x400000);
    } else {
        a=saved;
        if((int32_t)(*(uint32_t *)a)<0x400000) return;
        record=game_ptr_get(native_game_image.page.c1.vars.selected_control); cell=primary_word(h,record+cell_offset); ++cell;
        record=game_ptr_get(native_game_image.page.c1.vars.selected_control); word(h,record+cell_offset,cell);
        if((int16_t)cell>127) word(h,record+cell_offset,0);
        a=saved; subtract_long(h,(uint32_t *)(a),0x400000);
    }
}
/* `index` is the record the caller selected (the word the original read at frame+10). The three pointers it
 * kept in its frame (the record, its height and its position) and the flag word are locals. */
void advance_control_record_action(int16_t index,const RecordActionHooks *h) {
    uint8_t *frame_pointer[3];   /* record, height, position */
    uint8_t *flag_word;
    uint8_t *flags;
    uint8_t *record;
    uint8_t *height;
    uint8_t *x;
    uint8_t *z; uint16_t value; uint32_t result; unsigned i;
    flags=game_ptr_get(native_game_image.page.c1.vars.selected_control); flags=flags+38;
    record=game_ptr_get(native_game_image.page.c1.vars.selected_control); value=primary_word(h,record+40); flag_word=flags;
    if((int16_t)value<=0) goto expire_record;
    frame_pointer[0]=record; height=record+4;
    z=game_ptr_get(native_game_image.page.c1.vars.selected_control); z+=8;
    value=primary_word(h,flags); frame_pointer[1]=height; frame_pointer[2]=z;
    if(!bit(h,value,1)) {
        result=consume(h,RA_CHECK_RECORD);
        if(result) {
            flags=flag_word; value=primary_word(h,flags); value&=0xfff7;
word(h,flags,value|0x12); record=game_ptr_get(native_game_image.page.c1.vars.selected_control); word(h,record+40,2); goto draw_record;
        }
        height=frame_pointer[1]; result=(*(uint32_t *)height);
        if((int32_t)result<0) {
            flags=flag_word; value=primary_word(h,flags); value&=0xffe7;
word(h,flags,value|2); record=game_ptr_get(native_game_image.page.c1.vars.selected_control); word(h,record+40,2);
            record=game_ptr_get(native_game_image.page.c1.vars.selected_control); result=primary_long(h,record+16); result=shifted(result,8);
            native_game_image.page.c4.vars.divide_denominator = (int16_t)((uint16_t)result); if(!(uint16_t)result) goto draw_record;
            result=consume(h,RA_CHECK_GROUND); if(!result) goto draw_record;
            flags=flag_word; value=primary_word(h,flags); word(h,flags,value|0x80); goto draw_record;
        }
        wrap_control_axis(h, frame_pointer[0], 48); wrap_control_axis(h, frame_pointer[2], 50);
    } else {
        flags=flag_word; value=primary_word(h,flags);
        if(bit(h,value,8)) for(i=0;i<3;++i) {
            result=primary_long(h,GAME_PTR(uint8_t,0xc461c2u+4*i)); result=shifted(result,2);
            x=frame_pointer[i];
            add_long(h,(uint32_t *)(x),(uint32_t)native_simulation_delta(x,(int32_t)result));
        }
    }
draw_record:
    flags=flag_word; value=primary_word(h,flags); value&=0x1002;
    if(value) { consume(h,RA_DRAW_SPECIAL); return; }
    flags=flag_word; value=primary_word(h,flags);
    if(bit(h,value,13)) { consume(h,RA_DRAW_TRACKED); return; }
    consume(h,RA_DRAW_STANDARD); return;
expire_record:
    flags=flag_word; value=primary_word(h,flags); word(h,flags,value&0xfffe);
    for(i=0;i<2;++i) {
        result=extend(h,(uint16_t)index); ++result;
        value=native_game_image.page.c4.vars.mission_flags_b[i]; 

        if((uint32_t)(int32_t)(int8_t)value==result) byte(h,GAME_PTR(uint8_t,0xc4588cu+i),0);
    }
}
static uint32_t position_component(Point3 *coefficients, int16_t x, int16_t y, int16_t z, unsigned shift) {
    uint32_t v=(uint32_t)((int32_t)coefficients->u00.s00.x*x);
    v+=(uint32_t)((int32_t)coefficients->u00.s00.y*y); v+=(uint32_t)((int32_t)coefficients->z*z); return shifted(v,shift);
}
/* The direction components (w2, w4, w6) and the flag-word pointer lived in the original's frame (-2, -4, -6, -10). */
void initialise_control_record_action(const RecordActionHooks *h) {
    uint16_t w2=0,w4=0,w6=0; uint8_t *flag_pointer;
    uint8_t *flags;
    uint8_t *record; uint16_t value; uint32_t v,mode; unsigned i;
    native_simulation_time_reset(game_ptr_get(native_game_image.page.c1.vars.selected_control),64);
    flags=game_ptr_get(native_game_image.page.c1.vars.selected_control); flags=flags+38; value=primary_word(h,flags); flag_pointer=flags;
    if(bit(h,value,12)) {
w4=0xfff8; record=game_ptr_get(native_game_image.page.c1.vars.selected_control); word(h,record+40,30); w6=0; w2=0;
    } else {
        flags=flag_pointer; value=primary_word(h,flags);
        if(bit(h,value,13)) {
            w2=0; w4=0xfff8; w6=0xffc8; record=game_ptr_get(native_game_image.page.c1.vars.selected_control); word(h,record+40,60);
        } else {
            value=native_game_image.page.c4.vars.control_budget_02; 
            if(value==17) { w6=56; w4=0; w2=0; }
            else { w2=6; w4=1; w6=24; }
            record=game_ptr_get(native_game_image.page.c1.vars.selected_control); word(h,record+40,20);
        }
    }

    for(i=0;i<3;++i) native_game_image.page.c4.vars.control_vector[i] = position_component(&native_game_image.page.c4.vars.control_matrix[i], w2, ((int16_t)w4), w6, 6);
    record=game_ptr_get(native_game_image.page.c1.vars.selected_control); word(h,record+48,native_game_image.page.c4.vars.button_command_flags_04); record=game_ptr_get(native_game_image.page.c1.vars.selected_control); word(h,record+50,native_game_image.page.c4.vars.button_command_flags_06);
    v=((uint32_t)native_game_image.page.c4.vars.u6198.origin_root_preset); v&=0x3fffff;
    mode=native_game_image.page.c4.vars.control_vector[0]; 
    record=game_ptr_get(native_game_image.page.c1.vars.selected_control); longword(h,record,mode+v);
    v=primary_long(h,GAME_PTR(uint8_t,CONTROL_VECTOR+4)); v+=native_game_image.page.c4.vars.origin_root_preset_04;
    record=game_ptr_get(native_game_image.page.c1.vars.selected_control); longword(h,record+4,v);
    v=((uint32_t)native_game_image.page.c4.vars.origin_root_preset_08); v&=0x3fffff;
    mode=native_game_image.page.c4.vars.control_vector[2]; 
    record=game_ptr_get(native_game_image.page.c1.vars.selected_control); longword(h,record+8,mode+v);
    flags=flag_pointer; value=primary_word(h,flags); value&=0x3000;
    if(value) { w4=0xffc0; w6=0; }
    else {
        w4=64; w6=1024; mode=extend(h,((uint16_t)native_game_image.page.c4.vars.u58DA.stream_skip)); mode&=3;
if(mode==2) w4=(uint16_t)(w4+5);
        else { if(mode==1) { w4=(uint16_t)(w4-3); }
            else { if(!mode) w4=(uint16_t)(w4+3); } }
    }

    for(i=0;i<3;++i) native_game_image.page.c4.vars.control_vector[i] = position_component(&native_game_image.page.c4.vars.control_matrix[i], 0, ((int16_t)w4), w6, 4);
    native_game_image.page.c4.vars.script_record_02 = (uint16_t)(0); consume(h,RA_INITIALISE_DIRECTION);
}
/* The direction handed from the aim step to the publish step (the original's frame words, sign-extended). */
typedef struct {
    int32_t w2;
    int32_t vector[3];
} AimDirection;
static FlightActionState direction_length(void *context,enum FlightActionChild child,FlightActionState w) {
    (void)context;
    if(child==FA_DIRECTION_LENGTH) { w.selector=(uint32_t)magnitude3((int16_t)w.detail,(int16_t)w.x,(int16_t)w.y);return w; }
    fprintf(stderr,"native control direction child unavailable: %u\n",(unsigned)child);abort();
}
static void publish_control_record_direction(const AimDirection *aim,const RecordActionHooks *h) {
    uint8_t *record; uint16_t value; uint32_t v; unsigned i; int32_t direction[3];
    NormaliseFlightRecordDirectionFrame frame;
    memset(&frame,0,sizeof frame);
    frame.u08.f08l=(uint32_t)aim->w2; frame.f0C=(uint32_t)aim->vector[0]; frame.f10=(uint32_t)aim->vector[1]; frame.f14=(uint32_t)aim->vector[2];
    { const FlightActionHooks hooks={.consume_values=direction_length}; normalise_flight_record_direction(&frame,&hooks); }
    for(i=0;i<3;++i) {
        value=native_game_image.page.c4.vars.normalized[i];
        v=(uint32_t)(int32_t)(int16_t)value; direction[i]=(int32_t)v;
record=game_ptr_get(native_game_image.page.c1.vars.selected_control); longword(h,record+12+4*i,v<<3);
    }
    for(i=0;i<3;++i) {
        v=(uint32_t)direction[i];
        record=game_ptr_get(native_game_image.page.c1.vars.selected_control); longword(h,record+24+4*i,v);
    }
    word(h,record+36,0); record=game_ptr_get(native_game_image.page.c1.vars.selected_control); value=primary_word(h,record+38); value&=0x3000;
    if(!value) return;
    for(i=0;i<3;++i) { v=primary_long(h,GAME_PTR(uint8_t,0xc461c2u+4*i)); if(i) record=game_ptr_get(native_game_image.page.c1.vars.selected_control); add_long(h,(uint32_t *)(record+12+4*i),v); }
    for(i=0;i<3;++i) { v=primary_long(h,GAME_PTR(uint8_t,0xc461c2u+4*i)); record=game_ptr_get(native_game_image.page.c1.vars.selected_control); add_long(h,(uint32_t *)(record+24+4*i),shifted(v,3)); }
}
void aim_control_record_action(const RecordActionHooks *h) {
    uint32_t mode,v; uint16_t heading,value,w2,w4; uint8_t *a;
 uint8_t *flags; unsigned i; AimDirection aim;
    mode=extend(h,((uint16_t)native_game_image.page.c4.vars.u58DA.stream_skip)); mode&=3;

    if(mode==2) w4=0;
    else { if(mode==1) w4=16;
        else { w4=mode?0xfff0:0; } }
    value=((uint16_t)native_game_image.page.c4.vars.script_record_02); a=lookup(h,0xc46184u+((uint32_t)(int32_t)(int16_t)value<<9));
    heading=primary_word(h,a+108); heading=(uint16_t)(((int16_t)((ControlRecord *)a)->f6C)>>6);
    flags=game_ptr_get(native_game_image.page.c1.vars.selected_control); value=((ControlRecord *)flags)->f26;
    if(bit(h,value,12)) w2=13;
    else { flags=game_ptr_get(native_game_image.page.c1.vars.selected_control); value=primary_word(h,flags+38);
        if(bit(h,value,13)) w2=5;
        else { value=w4; value+=198; w2=(uint16_t)(value+heading); } }
a=game_ptr_get(native_game_image.page.c1.vars.selected_control);
    for(i=0;i<3;++i) {
        v=(*(uint32_t *)((uint8_t *)&native_game_image.page.c4.vars.u6198.origin_root_preset + 4*i)); if(i!=1) v&=0x3fffff; v+=native_game_image.page.c4.vars.control_vector[i]; v-=(*(GameLong *)((uint8_t *)&((ControlRecord *)a)->u00.f00l + (4*i)));
        aim.vector[i]=(int32_t)(int16_t)(uint16_t)shifted(v,8);
    }
    aim.w2=(int32_t)(int16_t)w2;
    publish_control_record_direction(&aim,h);
}
void start_control_record_alert(StartControlRecordAlertFrame *frame, const RecordActionHooks *h) {
    uint8_t *alert; uint32_t value;
    value=native_game_image.page.c0.vars.sound_voices[10].address; if(!value) return;
    consume(h,RA_RESERVE_ALERT); alert=game_ptr_get(native_game_image.page.c0.vars.sound_voices[10]); longword(h,alert+44,0);
    longword(h,GAME_PTR(uint8_t,0xc50c74u),frame->f08); value=frame->f0C; 
    longword(h,GAME_PTR(uint8_t,0xc50c7cu),value<<16); longword(h,alert+52,0); longword(h,alert+44,1); consume(h,RA_START_ALERT);
}
