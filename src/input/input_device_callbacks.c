/* Complete game-side mouse-counter, viewport and input-device setup owners. */
#include "input/input_device_callbacks.h"
#include "game/globals.h"
#include "game/shapes.h"
#include "input/frame_layouts.h"
#include "game/game_vars.h"
#include <stdlib.h>
#include "game/game_image.h"
#include "game/stream.h"
#define COUNTER_X 0xc1ac06u
#define COUNTER_Y 0xc1ac08u
#define INPUT_X 0xc45776u
#define INPUT_Y 0xc45778u
#define INPUT_TICKS 0xc45774u
#define MIN_X ((uint8_t *)&native_game_image.page.c0.vars.at_C081AC)
#define MIN_Y ((uint8_t *)&native_game_image.page.c0.vars.at_C081AE)
#define MAX_X ((uint8_t *)&native_game_image.page.c0.vars.at_C081B0)
#define MAX_Y ((uint8_t *)&native_game_image.page.c0.vars.at_C081B2)
#define VIEWPORT_COUNTDOWN 0xc458a3u
#define SAVED_VIEW ((uint8_t *)&native_game_image.page.c1.vars.at_C1821C)
#define SAVED_PALETTE ((uint8_t *)&native_game_image.page.c1.vars.at_C18232)
static uint32_t consume(const InputDeviceHooks *h,enum InputDeviceChild child) {
    if(h && h->consume) return (uint32_t)h->consume(h->context,child);
    abort();
}
static void byte(const InputDeviceHooks *h,uint8_t *a,uint8_t v) { *a = v; }
static void word(const InputDeviceHooks *h,uint16_t *a,uint16_t v) { *a = v; }
static void longword(const InputDeviceHooks *h,uint32_t *a,uint32_t v) { *a = v; }
static uint8_t read_byte(const InputDeviceHooks *h,const uint8_t *a,unsigned reg) { return *a; }
static uint16_t read_word(const InputDeviceHooks *h,const uint16_t *a,unsigned reg) { return *a; }
static void compare_word(const InputDeviceHooks *h,uint16_t dst,uint16_t src) { }
static void compare_byte(const InputDeviceHooks *h,uint8_t dst,uint8_t src) { }
/* The sampled counters: the two bytes of `raw` become the X and Y counts; with deltas (the PAL
 * callback) their changes since the last call are wrapped to -128..127 into state->dx/dy. */
static void read_counters(InputDeviceState *state,const InputDeviceHooks *h,int deltas,uint16_t raw) {
    uint16_t x,y,old;
    x=raw&255;
    y=(uint16_t)((int16_t)raw>>8);
y&=255;
    if(!deltas) { native_game_image.page.c1.vars.counter_x = (uint16_t)(x); native_game_image.page.c1.vars.counter_y = (uint16_t)(y); return; }
    state->x=x; old=native_game_image.page.c1.vars.counter_x; x=(uint16_t)(x-old);
    state->y=y; old=native_game_image.page.c1.vars.counter_y; y=(uint16_t)(y-old);
    state->dx=(int16_t)x; state->dy=(int16_t)y;
    compare_word(h,x,0xff80);
    if((int16_t)x<-128) state->dx=(int16_t)(state->dx+256);
    else {
        x=(uint16_t)state->dx; compare_word(h,x,127); if((int16_t)x>127) state->dx=(int16_t)(state->dx-256);
    }
    y=(uint16_t)state->dy; compare_word(h,y,0xff80);
    if((int16_t)y<-128) state->dy=(int16_t)(state->dy+256);
    else {
        y=(uint16_t)state->dy; compare_word(h,y,127); if((int16_t)y>127) state->dy=(int16_t)(state->dy-256);
    }
}
static void clamp_axis(const InputDeviceHooks *h,uint16_t *a,const uint16_t *minimum,const uint16_t *maximum) {
    uint16_t current=read_word(h,a,0),upper=read_word(h,maximum,1),lower,selected;
    compare_word(h,upper,current); selected=upper;
    if((int16_t)upper>=(int16_t)current) selected=read_word(h,a,1);
    lower=read_word(h,minimum,0); compare_word(h,lower,selected);
    if((int16_t)lower>(int16_t)selected) { word(h,a,lower); return; }
    current=read_word(h,a,0); upper=read_word(h,maximum,1); compare_word(h,upper,current); selected=upper;
    if((int16_t)upper>=(int16_t)current) selected=read_word(h,a,1);
word(h,a,selected);
}
static void restore_view_pair(InputDeviceState *state,const InputDeviceHooks *h,int first) {
    uint16_t index,page; uint32_t offset;
    if(first) {
        page=read_word(h,&native_game_image.page.c4.vars.draw_page,0); 
        index=(uint16_t)(1-page); state->view_index=index;
offset=(uint32_t)(int32_t)(int16_t)index<<2;
    } else {
        index=state->view_index;
offset=(uint32_t)(int32_t)(int16_t)index<<2;
    }
    longword(h,((uint32_t *)SAVED_VIEW),native_game_image.page.c1.vars.at_C182BA[offset / 4]);
    index=state->view_index;
offset=(uint32_t)(int32_t)(int16_t)index<<2;
    longword(h,((uint32_t *)SAVED_PALETTE),native_game_image.page.c1.vars.at_C182C2[offset / 4]);
}
static void advance_sampled_callback(InputDeviceState *state,const InputDeviceHooks *h,uint16_t raw) {
    uint8_t ready; uint16_t v,delta;
    read_counters(state,h,1,raw);
    ready=read_byte(h,&native_game_image.page.c4.vars.player_ready,0);
    if(!ready) {
        v=(uint16_t)state->dy;
        if((int16_t)v<0) { v=(uint16_t)state->dy; state->dy=(int16_t)((int16_t)v>>1); }
    }
    v=read_word(h,&native_game_image.page.c4.vars.input_ticks[1],0); delta=(uint16_t)state->dx; native_game_image.page.c4.vars.input_ticks[1] = (uint16_t)((uint16_t)(v+delta));
    v=read_word(h,&native_game_image.page.c4.vars.input_ticks[2],1); delta=(uint16_t)state->dy; native_game_image.page.c4.vars.input_ticks[2] = (uint16_t)((uint16_t)(v-delta));
    clamp_axis(h,&native_game_image.page.c4.vars.input_ticks[1],((uint16_t *)MIN_X),((uint16_t *)MAX_X)); clamp_axis(h,&native_game_image.page.c4.vars.input_ticks[2],((uint16_t *)MIN_Y),((uint16_t *)MAX_Y));
    native_game_image.page.c1.vars.counter_x = (uint16_t)(state->x); native_game_image.page.c1.vars.counter_y = (uint16_t)(state->y);
    v=read_word(h,&native_game_image.page.c4.vars.input_ticks[0],0); native_game_image.page.c4.vars.input_ticks[0] = (uint16_t)((uint16_t)(v+1));
    advance_viewport_palette(state,h);
}
void advance_input_device_callback_sample(InputDeviceState *state,const InputDeviceHooks *h,uint16_t raw) {
    /* The host supplies the two byte counters. All delta/wrap/clamp and PAL
     * bookkeeping remains the same C1718E owner as the hardware caller. */
    advance_sampled_callback(state,h,raw);
}
void advance_viewport_palette(InputDeviceState *state,const InputDeviceHooks *h) {
    uint8_t mode,target,count; uint16_t v; int32_t signed_mode; const uint8_t *src;
 uint32_t offset;
    mode=read_byte(h,&native_game_image.page.c4.vars.viewport_mode,0); target=read_byte(h,&native_game_image.page.c4.vars.viewport_target,1); compare_byte(h,mode,target);
    if(mode!=target) {
        count=read_byte(h,&native_game_image.page.c4.vars.viewport_countdown,2); count=(uint8_t)(count-1);
        byte(h,&native_game_image.page.c4.vars.viewport_countdown,count); if((int8_t)count>=0) goto fade;
        compare_byte(h,mode,target);
        if((int8_t)mode>(int8_t)target) { native_game_image.page.c4.vars.viewport_mode = (uint8_t)((uint8_t)(mode-1)); byte(h,&native_game_image.page.c4.vars.viewport_countdown,1); }
        else { mode=read_byte(h,&native_game_image.page.c4.vars.viewport_mode,0); native_game_image.page.c4.vars.viewport_mode = (uint8_t)((uint8_t)(mode+1)); byte(h,&native_game_image.page.c4.vars.viewport_countdown,2); }
        src=((uint8_t *)((uint8_t *)&native_game_image.at_C08510.at[0])); signed_mode=(int8_t)read_byte(h,&native_game_image.page.c4.vars.viewport_mode,0);

        offset=(15u-(uint32_t)signed_mode)<<5; src=src+offset;
state->palette_source=(const GameWord *)src;
        consume(h,IDC_PALETTE_FIRST); restore_view_pair(state,h,1);
        consume(h,IDC_PALETTE_SECOND); restore_view_pair(state,h,0);
        mode=read_byte(h,&native_game_image.page.c4.vars.viewport_mode,0); target=read_byte(h,&native_game_image.page.c4.vars.viewport_target,1); compare_byte(h,mode,target);
        if(mode!=target) goto fade;
        state->palette_dest=(GameWord *)native_game_image.page.c4.vars.long_table; state->colour=0;
        for(;;) {
        v=state->colour; compare_word(h,v,16); if((int16_t)v>=16) break;
            word(h,(uint16_t *)state->palette_dest,*(const uint16_t *)state->palette_source);
            ++state->palette_source; ++state->palette_dest; state->colour=(uint16_t)(state->colour+1);
        }
        native_game_image.page.c4.vars.table_clear_mode = (uint8_t)(3);
    } else {
        count=native_game_image.page.c4.vars.table_clear_mode; if(count) consume(h,IDC_PALETTE_STABLE);
    }
fade:
    consume(h,IDC_FADE);
}
void install_input_device_callback(const InputDeviceHooks *h) {
    byte(h,((uint8_t *)&native_game_image.page.c1.vars.at_C1ABF8),2); byte(h,((uint8_t *)&native_game_image.page.c1.vars.at_C1ABF9),0); longword(h,((uint32_t *)&native_game_image.page.c1.vars.at_C1ABFA),0xc081b4);
    longword(h,((uint32_t *)&native_game_image.page.c1.vars.at_C1AC02),0xc1718e); consume(h,IDC_ADD_SERVER);
}
void remove_input_device_callback(const InputDeviceHooks *h) { consume(h,IDC_REMOVE_SERVER); }
void set_input_device_bounds(const InputDeviceBounds *bounds, const InputDeviceHooks *h) {
    word(h,((uint16_t *)MIN_X),(uint16_t)bounds->min_x); word(h,((uint16_t *)MIN_Y),(uint16_t)bounds->min_y);
    word(h,((uint16_t *)MAX_X),(uint16_t)bounds->max_x); word(h,((uint16_t *)MAX_Y),(uint16_t)bounds->max_y);
}
void initialise_input_device_counters_sample(InputDeviceState *state,const InputDeviceHooks *h,uint16_t raw) {
    read_counters(state,h,0,raw); consume(h,IDC_START_SERVER);
}
