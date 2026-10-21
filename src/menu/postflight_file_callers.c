/* Game-side file decisions; actual platform children are supplied by hooks.
 * The formatter retains the original rewritten caller arguments and locals. */
#include "menu/postflight_file_callers.h"
#include "game/globals.h"
#include "game/shapes.h"
#include "menu/frame_layouts.h"
#include "game/game_vars.h"
#include <stdlib.h>
#include "game/game_image.h"
#include "game/stream.h"
#define MODE_FILE_READ_RESULT 0xc1ab78u
static uint32_t consume(const PostflightFileHooks *h,enum PostflightFileChild child) {
    if(h && h->consume) return (uint32_t)h->consume(h->context,child);
    abort();
}
static void byte(const PostflightFileHooks *h,gaddr a,uint8_t v) { GAME_BYTE(a) = v; }
static void word(const PostflightFileHooks *h,gaddr a,uint16_t v) { GAME_WORD(a) = v; }
static void longword(const PostflightFileHooks *h,gaddr a,uint32_t v) { GAME_LONG(a) = v; }
static uint8_t read_byte(const PostflightFileHooks *h,gaddr a) { uint8_t v=GAME_BYTE(a); return v; }
static uint32_t read_long(const PostflightFileHooks *h,gaddr a) { uint32_t v=GAME_LONG(a); return v; }
static gaddr address(const PostflightFileHooks *h,gaddr a) { return a; }
static void compare_long(const PostflightFileHooks *h,uint32_t v,uint32_t limit) { }
static void compare_byte(const PostflightFileHooks *h,uint8_t v,uint8_t limit) { }
static void add_local(const PostflightFileHooks *h, Shape_b0_l0 *a, uint32_t amount, unsigned width, int subtract) {
    uint32_t old=width==1?a->u00.b0:a->u00.l0,v=subtract?old-amount:old+amount;

    if(width==1) a->u00.b0 = (uint8_t)v; else a->u00.l0 = v;
}
/* The routines below kept their locals in the caller's frame; no caller supplied one, so they are plain locals. */
uint32_t check_postflight_volume(const PostflightFileHooks *h) {
    uint32_t buffer,tag,result,status;
    buffer=consume(h,PFF_ALLOCATE_CHECK); native_game_image.page.c4.vars.mode_file_info_pointer = (uint32_t)(buffer);
buffer+=3; buffer&=0xfffffffcu;
    native_game_image.page.c4.vars.mode_file_info_pointer = (uint32_t)(buffer); consume(h,PFF_LOCK_CHECK); consume(h,PFF_INFO_CHECK); consume(h,PFF_UNLOCK_CHECK);
    buffer=address(h,native_game_image.page.c4.vars.mode_file_info_pointer); tag=read_long(h,buffer+24);
    if((int32_t)tag<0) { status=1; }
    else {
        compare_long(h,tag,0x42414400u);
        if(tag==0x42414400u) { status=2; }
        else {
            buffer=address(h,native_game_image.page.c4.vars.mode_file_info_pointer); result=((uint32_t)stream_long((buffer) + 8u)); compare_long(h,result,0x50);
            if(result==0x50) { status=3; }
            else { status=0; }
        }
    }
    buffer=native_game_image.page.c4.vars.mode_file_info_pointer; if(buffer) consume(h,PFF_FREE_CHECK);
    return status;
}
void refresh_postflight_mode_file(const PostflightFileHooks *h) {
    uint32_t status,result;
    consume(h,PFF_RELEASE_TABLE); status=consume(h,PFF_CHECK_TABLE);
    native_game_image.page.c4.vars.menu_table_status = (uint16_t)((uint16_t)status);
    if(!(uint16_t)status) {
        result=consume(h,PFF_LOAD_TABLE); word(h,MODE_FILE_READ_RESULT,(uint16_t)result);
        if((uint16_t)result==1) native_game_image.page.c0.vars.menu_file_ready = (uint16_t)(1);
        else consume(h,PFF_SAVE_TABLE);
    }
    consume(h,PFF_OWN_TABLE);
}
uint32_t create_postflight_mode_file(const PostflightFileHooks *h) {
    uint32_t handle,result;
    handle=consume(h,PFF_OPEN_SAVE);
    if((int32_t)handle<=0) { return 0; }
    result=consume(h,PFF_WRITE_SAVE);
    if(result==0xffffffffu) { return 0; }
    native_game_image.page.c0.vars.menu_file_ready = (uint16_t)(1); return consume(h,PFF_CLOSE_SAVE);
}
uint32_t load_postflight_mode_file(const PostflightFileHooks *h) {
    uint32_t handle,result;
    handle=consume(h,PFF_OPEN_LOAD);
    if((int32_t)handle<=0) { native_game_image.page.c0.vars.menu_file_ready = (uint16_t)(0); return 0; }
    native_game_image.page.c0.vars.menu_file_ready = (uint16_t)(1); result=consume(h,PFF_READ_LOAD);
consume(h,PFF_CLOSE_LOAD);
    compare_long(h,result,0xffffffffu);
    if(result==0xffffffffu) { return 0; }
    native_game_image.page.c0.vars.menu_file_ready = (uint16_t)(1); return 1;
}
