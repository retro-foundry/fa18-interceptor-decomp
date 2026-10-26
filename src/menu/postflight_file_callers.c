/* Game-side file decisions; actual platform children are supplied by hooks.
 * The formatter retains the original rewritten caller arguments and locals. */
#include "menu/postflight_file_callers.h"
#include "game/globals.h"
#include "game/storage.h"
#include "game/shapes.h"
#include "menu/frame_layouts.h"
#include "game/game_vars.h"
#include <stdlib.h>
#include "game/game_image.h"
#include "game/stream.h"
#define MODE_FILE_READ_RESULT ((uint8_t *)&native_game_image.mode_file_read_result)
/* AmigaDOS InfoData, the buffer Info() fills for the volume check. */
typedef struct {
    GameLong soft_errors, unit, disk_state, blocks, blocks_used, bytes_per_block, disk_type, volume_node, in_use;
} VolumeInfo;
enum { DISK_NO_DISK_PRESENT = 0x42414400, DISK_WRITE_PROTECTED = 0x50 }; /* 'BAD\0'; ID_WRITE_PROTECTED */
static uint32_t consume(const PostflightFileHooks *h,enum PostflightFileChild child) {
    if(h && h->consume) return (uint32_t)h->consume(h->context,child);
    abort();
}
static void word(const PostflightFileHooks *h,uint8_t *a,uint16_t v) { *(GameWord *)a = v; }
static uint32_t read_long(const PostflightFileHooks *h,const uint8_t *a) { uint32_t v=*(const GameLong *)a; return v; }
static void compare_long(const PostflightFileHooks *h,uint32_t v,uint32_t limit) { }
static void compare_byte(const PostflightFileHooks *h,uint8_t v,uint8_t limit) { }
static void add_local(const PostflightFileHooks *h, Shape_b0_l0 *a, uint32_t amount, unsigned width, int subtract) {
    uint32_t old=width==1?(*(uint8_t *)((uint8_t *)&a->l0)):a->l0,v=subtract?old-amount:old+amount;

    if(width==1) (*(uint8_t *)((uint8_t *)&a->l0)) = (uint8_t)v; else a->l0 = v;
}
/* The routines below kept their locals in the caller's frame; no caller supplied one, so they are plain locals. */
uint32_t check_postflight_volume(const PostflightFileHooks *h) {
    uint32_t buffer,status;
    buffer=consume(h,PFF_ALLOCATE_CHECK); native_game_image.mode_file_info_pointer = (uint8_t *)(uintptr_t)(buffer);
buffer+=3; buffer&=0xfffffffcu;
    native_game_image.mode_file_info_pointer = (uint8_t *)(uintptr_t)(buffer); consume(h,PFF_LOCK_CHECK); consume(h,PFF_INFO_CHECK); consume(h,PFF_UNLOCK_CHECK);
    buffer=(uint32_t)(uintptr_t)native_game_image.mode_file_info_pointer;
    const VolumeInfo *const info=(const VolumeInfo *)native_storage_range(buffer,sizeof(VolumeInfo));   /* the buffer's guest address */
    const uint32_t tag=read_long(h,(const uint8_t *)&info->disk_type);
    if((int32_t)tag<0) { status=1; }
    else {
        compare_long(h,tag,DISK_NO_DISK_PRESENT);
        if(tag==DISK_NO_DISK_PRESENT) { status=2; }
        else {
            const uint32_t state=info->disk_state; compare_long(h,state,DISK_WRITE_PROTECTED);
            if(state==DISK_WRITE_PROTECTED) { status=3; }
            else { status=0; }
        }
    }
    buffer=(uint32_t)(uintptr_t)native_game_image.mode_file_info_pointer; if(buffer) consume(h,PFF_FREE_CHECK);
    return status;
}
void refresh_postflight_mode_file(const PostflightFileHooks *h) {
    uint32_t status,result;
    consume(h,PFF_RELEASE_TABLE); status=consume(h,PFF_CHECK_TABLE);
    native_game_image.menu_table_status = (uint16_t)((uint16_t)status);
    if(!(uint16_t)status) {
        result=consume(h,PFF_LOAD_TABLE); word(h,MODE_FILE_READ_RESULT,(uint16_t)result);
        if((uint16_t)result==1) native_game_image.menu_file_ready = (uint16_t)(1);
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
    native_game_image.menu_file_ready = (uint16_t)(1); return consume(h,PFF_CLOSE_SAVE);
}
uint32_t load_postflight_mode_file(const PostflightFileHooks *h) {
    uint32_t handle,result;
    handle=consume(h,PFF_OPEN_LOAD);
    if((int32_t)handle<=0) { native_game_image.menu_file_ready = (uint16_t)(0); return 0; }
    native_game_image.menu_file_ready = (uint16_t)(1); result=consume(h,PFF_READ_LOAD);
consume(h,PFF_CLOSE_LOAD);
    compare_long(h,result,0xffffffffu);
    if(result==0xffffffffu) { return 0; }
    native_game_image.menu_file_ready = (uint16_t)(1); return 1;
}
