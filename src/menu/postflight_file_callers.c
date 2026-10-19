/* Game-side file decisions; actual platform children are supplied by hooks.
 * The formatter retains the original rewritten caller arguments and locals. */
#include "menu/postflight_file_callers.h"
#include "game/globals.h"
#include "game/shapes.h"
#include "menu/frame_layouts.h"
#include "game/game_vars.h"
#include <stdlib.h>
#include "game/game_image.h"
#define MODE_FILE_READ_RESULT 0xc1ab78u
static void observe(const PostflightFileHooks *h,enum PostflightFilePhase p,uint32_t v,uint32_t other) {
    if(h && h->observe) h->observe(h->context,p,v,other);
}
static uint32_t consume(const PostflightFileHooks *h,enum PostflightFileChild child) {
    if(h && h->consume) return (uint32_t)h->consume(h->context,child);
    abort();
}
static void byte(const PostflightFileHooks *h,gaddr a,uint8_t v) { GAME_REF(Shape_b0, a)->b0 = v; observe(h,PFF_STORE_BYTE,v,0); }
static void word(const PostflightFileHooks *h,gaddr a,uint16_t v) { GAME_REF(Shape_w0, a)->w0 = v; observe(h,PFF_STORE_WORD,v,0); }
static void longword(const PostflightFileHooks *h,gaddr a,uint32_t v) { GAME_REF(Shape_l0, a)->l0 = v; observe(h,PFF_STORE_LONG,v,0); }
static uint8_t read_byte(const PostflightFileHooks *h,gaddr a) { uint8_t v=GAME_REF(Shape_b0, a)->b0; observe(h,PFF_D0_BYTE,v,0); return v; }
static uint32_t read_long(const PostflightFileHooks *h,gaddr a) { uint32_t v=GAME_REF(Shape_l0, a)->l0; observe(h,PFF_D0_LONG,v,0); return v; }
static gaddr address(const PostflightFileHooks *h,gaddr a) { observe(h,PFF_A0,a,0); return a; }
static void compare_long(const PostflightFileHooks *h,uint32_t v,uint32_t limit) { observe(h,PFF_CMP_LONG,v,limit); }
static void compare_byte(const PostflightFileHooks *h,uint8_t v,uint8_t limit) { observe(h,PFF_CMP_BYTE,v,limit); }
static void add_local(const PostflightFileHooks *h,gaddr a,uint32_t amount,unsigned width,int subtract) {
    uint32_t old=width==1?GAME_REF(Shape_b0_l0, a)->u00.b0:GAME_REF(Shape_b0_l0, a)->u00.l0,v=subtract?old-amount:old+amount;
    observe(h,width==1?(subtract?PFF_SUB_MEMORY_BYTE:PFF_ADD_MEMORY_BYTE):(subtract?PFF_SUB_MEMORY_LONG:PFF_ADD_MEMORY_LONG),old,amount);
    if(width==1) GAME_REF(Shape_b0_l0, a)->u00.b0 = (uint8_t)v; else GAME_REF(Shape_b0_l0, a)->u00.l0 = v;
}
void format_postflight_hex_frame(gaddr frame,const PostflightFileHooks *h) {
    uint8_t width,count,digit; uint32_t value; gaddr cursor;
    width=read_byte(h,frame+19); observe(h,PFF_EXT_WORD,(uint16_t)(int16_t)(int8_t)width,0);
    value=(uint32_t)(int32_t)(int8_t)width; observe(h,PFF_EXT_LONG,value,0);
    add_local(h,frame+8,value,4,0); byte(h,frame-1,0);
    for(;;) {
        count=read_byte(h,frame-1); width=GAME_REF(FormatPostflightHexFrameFrame, (frame) - 2u)->f13; compare_byte(h,count,width);
        if((int8_t)count>=(int8_t)width) break;
        value=read_long(h,frame+12); observe(h,PFF_AND_LONG,15,0); value&=15;
        observe(h,PFF_ADD_LONG,0x30,0); digit=(uint8_t)(value+0x30); byte(h,frame-2,digit);
        compare_byte(h,digit,0x39); if((int8_t)digit>0x39) add_local(h,frame-2,7,1,0);
        cursor=address(h,GAME_REF(FormatPostflightHexFrameFrame, (frame) - 2u)->f08); byte(h,cursor,GAME_REF(FormatPostflightHexFrameFrame, (frame) - 2u)->l02);
        add_local(h,frame+8,1,4,1); add_local(h,frame-1,1,1,0);
        value=read_long(h,frame+12); observe(h,PFF_LSR_LONG,4,0); longword(h,frame+12,value>>4);
    }
    add_local(h,frame+19,1,1,1); add_local(h,frame+8,1,4,0); byte(h,frame-1,0);
    for(;;) {
        count=read_byte(h,frame-1); width=GAME_REF(FormatPostflightHexFrameFrame, (frame) - 2u)->f13; compare_byte(h,count,width);
        if((int8_t)count>=(int8_t)width) break;
        cursor=address(h,GAME_REF(FormatPostflightHexFrameFrame, (frame) - 2u)->f08); digit=read_byte(h,cursor); compare_byte(h,digit,0x30);
        if(digit!=0x30) break;
        byte(h,cursor,0x20); add_local(h,frame+8,1,4,0); add_local(h,frame-1,1,1,0);
    }
}
static void local_long(gaddr frame,int offset,uint32_t value,const PostflightFileHooks *h) {
    if(frame) longword(h,frame+offset,value); else observe(h,PFF_STORE_LONG,value,0);
}
static uint32_t check_volume(gaddr frame,const PostflightFileHooks *h) {
    uint32_t buffer,tag,result,status;
    buffer=consume(h,PFF_ALLOCATE_CHECK); longword(h,MODE_FILE_INFO_POINTER,buffer);
    observe(h,PFF_ADD_LONG,3,0); buffer+=3; observe(h,PFF_AND_LONG,0xfffffffcu,0); buffer&=0xfffffffcu;
    longword(h,MODE_FILE_INFO_POINTER,buffer); consume(h,PFF_LOCK_CHECK); consume(h,PFF_INFO_CHECK); consume(h,PFF_UNLOCK_CHECK);
    buffer=address(h,native_game_image.page.c4.vars.mode_file_info_pointer); tag=read_long(h,buffer+24);
    local_long(frame,-4,tag,h); observe(h,PFF_TEST_LONG,tag,0);
    if((int32_t)tag<0) { observe(h,PFF_D0_LONG,1,0); status=1;local_long(frame,-8,1,h); }
    else {
        if(frame) tag=GAME_REF(CheckVolumeFrame, (frame) - 4u)->l04;
        compare_long(h,tag,0x42414400u);
        if(tag==0x42414400u) { observe(h,PFF_D0_LONG,2,0); status=2;local_long(frame,-8,2,h); }
        else {
            buffer=address(h,native_game_image.page.c4.vars.mode_file_info_pointer); result=GAME_REF(Shape_l8, buffer)->l8; compare_long(h,result,0x50);
            if(result==0x50) { observe(h,PFF_D0_LONG,3,0); status=3;local_long(frame,-8,3,h); }
            else {status=0;local_long(frame,-8,0,h);}
        }
    }
    buffer=native_game_image.page.c4.vars.mode_file_info_pointer; observe(h,PFF_TEST_LONG,buffer,0); if(buffer) consume(h,PFF_FREE_CHECK);
    if(frame) return read_long(h,frame-8);
    observe(h,PFF_D0_LONG,status,0);return status;
}
uint32_t check_postflight_mode_file(gaddr frame,const PostflightFileHooks *h) {return check_volume(frame,h);}
uint32_t check_postflight_volume(const PostflightFileHooks *h) {return check_volume(0,h);}
void refresh_postflight_mode_file(const PostflightFileHooks *h) {
    uint32_t status,result;
    consume(h,PFF_RELEASE_TABLE); status=consume(h,PFF_CHECK_TABLE);
    word(h,MENU_TABLE_STATUS,(uint16_t)status); observe(h,PFF_TEST_WORD,status,0);
    if(!(uint16_t)status) {
        result=consume(h,PFF_LOAD_TABLE); word(h,MODE_FILE_READ_RESULT,(uint16_t)result); observe(h,PFF_SUB_WORD,1,0);
        if((uint16_t)result==1) word(h,MENU_FILE_READY,1);
        else consume(h,PFF_SAVE_TABLE);
    }
    consume(h,PFF_OWN_TABLE);
}
uint32_t save_postflight_mode_file(gaddr frame,const PostflightFileHooks *h) {
    uint32_t handle,result;
    handle=consume(h,PFF_OPEN_SAVE); local_long(frame,-12,handle,h); observe(h,PFF_TEST_LONG,handle,0);
    if((int32_t)handle<=0) { observe(h,PFF_D0_LONG,0,0); return 0; }
    result=consume(h,PFF_WRITE_SAVE); local_long(frame,-8,result,h); observe(h,PFF_ADD_LONG,1,0);
    if(result==0xffffffffu) { observe(h,PFF_D0_LONG,0,0); return 0; }
    word(h,MENU_FILE_READY,1); return consume(h,PFF_CLOSE_SAVE);
}
uint32_t read_postflight_mode_file(gaddr frame,const PostflightFileHooks *h) {
    uint32_t handle,result;
    handle=consume(h,PFF_OPEN_LOAD); local_long(frame,-12,handle,h); observe(h,PFF_TEST_LONG,handle,0);
    if((int32_t)handle<=0) { word(h,MENU_FILE_READY,0); observe(h,PFF_D0_LONG,0,0); return 0; }
    word(h,MENU_FILE_READY,1); result=consume(h,PFF_READ_LOAD);
    observe(h,PFF_PUSH_LOAD_HANDLE,0,0); local_long(frame,-8,result,h); consume(h,PFF_CLOSE_LOAD);
    if(frame) result=GAME_REF(ReadPostflightModeFileFrame, (frame) - 8u)->l08;
    compare_long(h,result,0xffffffffu);
    if(result==0xffffffffu) { observe(h,PFF_D0_LONG,0,0); return 0; }
    word(h,MENU_FILE_READY,1); observe(h,PFF_D0_LONG,1,0); return 1;
}
uint32_t create_postflight_mode_file(const PostflightFileHooks *h) {return save_postflight_mode_file(0,h);}
uint32_t load_postflight_mode_file(const PostflightFileHooks *h) {return read_postflight_mode_file(0,h);}
