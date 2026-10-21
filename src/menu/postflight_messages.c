/* Complete postflight text, outcome and return owners. Source guards and
 * saved-frame reloads preserve the original callback and child boundaries. */
#include "menu/postflight_messages.h"
#include "game/globals.h"
#include "game/shapes.h"
#include "menu/frame_layouts.h"
#include "game/game_vars.h"
#include <stdlib.h>
#include "game/game_image.h"
#include "game/stream.h"
static int32_t consume(const PostflightMessageHooks *h,enum PostflightMessageChild child) {
    if(h && h->consume) return h->consume(h->context,child);
    abort(); /* These children require the platform's actual service boundary. */
}
static uint8_t read_byte(const PostflightMessageHooks *h,gaddr a) {
    uint8_t v=GAME_BYTE(a); return v;
}
static uint16_t read_word(const PostflightMessageHooks *h,gaddr a) {
    uint16_t v=GAME_WORD(a); return v;
}
static void byte(const PostflightMessageHooks *h,gaddr a,uint8_t v) { GAME_BYTE(a) = v; }
static void word(const PostflightMessageHooks *h,gaddr a,uint16_t v) { GAME_WORD(a) = v; }
static void longword(const PostflightMessageHooks *h,gaddr a,uint32_t v) { GAME_LONG(a) = v; }
static gaddr address(const PostflightMessageHooks *h,unsigned reg,gaddr a) { return a; }
static void callback(const PostflightMessageHooks *h,gaddr a,int lea) {
    if(lea) address(h,0,a);
    native_game_image.page.c1.vars.stage_callback = (uint32_t)(a);
}
static void add_local(const PostflightMessageHooks *h, Shape_w0_l0 *a, uint32_t amount, unsigned width) {
    uint32_t v=width==2?a->u00.w0:a->u00.l0;

    if(width==2) a->u00.w0 = (uint16_t)(v+amount); else a->u00.l0 = v+amount;
}
static int expired(const PostflightMessageHooks *h) {
    uint16_t v=((uint16_t)native_game_image.page.c4.vars.post_input_countdown); return (int16_t)v<0;
}
static int message_finished(const PostflightMessageHooks *h) {
    uint8_t v=((uint8_t)native_game_image.page.c4.vars.message_state_c); return (int8_t)v<0;
}
static int32_t signed_mode(const PostflightMessageHooks *h,int full) {
    int16_t v=(int8_t)((uint8_t)native_game_image.page.c4.vars.mode_select);
    if(full) ((void)0);
    return full?v:(uint16_t)v;
}
static void compare(const PostflightMessageHooks *h,uint32_t v,uint32_t limit,unsigned width) {

}
static void append(const PostflightMessageHooks *h, Shape_w0_l0 *local, uint16_t code) {
    gaddr cursor=address(h,0,GAME_LONG(GAME_ADDR_OF(local))); word(h,cursor,code); add_local(h, local, 2, 4);
}
void raise_postflight_message_event(const PostflightMessageHooks *h) {
    if(!expired(h)) return;
native_game_image.page.c4.vars.post_input_event = (uint8_t)(1); native_game_image.page.c4.vars.post_input_countdown = (uint16_t)(2);
    callback(h,0xc110a4,1); native_game_image.page.c4.vars.context_gate = (uint8_t)(1);
}
/* The queue cursor and the mode: plain locals (the original kept them in the caller's frame,
 * which no entry point passes any more). */
typedef struct {
    gaddr cursor;
    uint16_t mode;
} ResultMessageLocals;
static gaddr result_cursor(const ResultMessageLocals *locals) { return locals->cursor; }
static uint16_t result_mode(const ResultMessageLocals *locals) { return locals->mode; }
static void result_store_cursor(ResultMessageLocals *locals,gaddr cursor,const PostflightMessageHooks *h) {
    locals->cursor=cursor;
}
static void result_advance(ResultMessageLocals *locals,const PostflightMessageHooks *h) {
    locals->cursor=locals->cursor+2;
}
static void result_append(ResultMessageLocals *locals,const PostflightMessageHooks *h,uint16_t code) {
    gaddr cursor=address(h,0,result_cursor(locals)); word(h,cursor,code); result_advance(locals,h);
}
static void prepare_result_messages(ResultMessageLocals *locals,const PostflightMessageHooks *h) {
    uint16_t mode,phase_word; uint8_t phase; int32_t selected; gaddr cursor;
    if(!expired(h)) return;
    mode=(uint16_t)signed_mode(h,0); result_store_cursor(locals,MESSAGE_QUEUE,h); native_game_image.page.c4.vars.post_input_aux = (uint8_t)(0);
    callback(h,0xc10dae,1); locals->mode=mode;
consume(h,PM_RESET_SEQUENCE);
    phase=((uint8_t)native_game_image.page.c4.vars.player_phase); compare(h,phase,0xff,1);
    if(phase==0xff) {
        mode=result_mode(locals); compare(h,mode,3,2);
        if(mode>=3) { compare(h,mode,8,2); }
        if(mode>=3 && mode<=8) {
            consume(h,PM_INDEXED_MESSAGE);
            cursor=address(h,0,result_cursor(locals)); cursor=address(h,0,cursor+2); result_store_cursor(locals,cursor,h);
            mode=result_mode(locals); compare(h,mode,3,2);
            if(mode==3) { word(h,cursor,0x8055); result_advance(locals,h); }
            else result_append(locals,h,0x8056);
        } else {
            selected=signed_mode(h,1); compare(h,(uint32_t)selected,9,4);
            if(selected==9) {
                cursor=address(h,0,native_game_image.page.c1.vars.mode_table); word(h,cursor,1); consume(h,PM_LOAD_MODE);
                cursor=address(h,0,result_cursor(locals)); word(h,cursor,0x4a); cursor=address(h,0,cursor+2);
                word(h,cursor,0x8053); cursor=address(h,0,cursor+2);
                native_game_image.page.c4.vars.sequence_flag = (uint8_t)(1); native_game_image.page.c4.vars.player_phase = (uint8_t)(0xef); result_store_cursor(locals,cursor,h);
            } else {
                compare(h,(uint32_t)selected,125,4);
                if(selected==125) { result_append(locals,h,0x48); native_game_image.page.c4.vars.player_phase = (uint8_t)(0xf0); }
                else result_append(locals,h,0x41);
            }
        }
    } else {
        phase=((uint8_t)native_game_image.page.c4.vars.player_phase); compare(h,phase,0xfe,1);
        if(phase==0xfe) {
            selected=signed_mode(h,1); selected=(int32_t)((uint32_t)selected-4u);
            if(selected>=0) compare(h,(uint32_t)selected,4,4);
            if(selected>=0 && selected<4) {

                switch(selected) {
                case 0:
                    phase_word=read_word(h,0xc458da);
                    result_append(locals,h,(phase_word&1)?0x24:0x25); break;
                case 1: result_append(locals,h,0x2c); native_game_image.page.c4.vars.player_phase = (uint8_t)(0xf0); break;
                case 2: result_append(locals,h,0x33); break;
                case 3:
                    cursor=address(h,0,result_cursor(locals)); word(h,cursor,0x39); cursor=address(h,0,cursor+2);
                    phase_word=read_word(h,0xc458da); result_store_cursor(locals,cursor,h);
                    if(phase_word&1) { word(h,cursor,0x803a); result_advance(locals,h); native_game_image.page.c4.vars.player_phase = (uint8_t)(0xf0); }
                    else result_append(locals,h,0x805c);
                    break;
                }
            } else result_append(locals,h,0x42);
            phase=((uint8_t)native_game_image.page.c4.vars.player_phase); compare(h,phase,0xf0,1);
            if(phase!=0xf0) {
                cursor=address(h,0,result_cursor(locals)); cursor=address(h,0,cursor+2);
                word(h,cursor,0x8056); cursor=address(h,0,cursor+2);
                word(h,cursor,0x8053); cursor=address(h,0,cursor+2); result_store_cursor(locals,cursor,h);
            }
        } else {
            phase=((uint8_t)native_game_image.page.c4.vars.player_phase); compare(h,phase,0xfd,1);
            if(phase==0xfd) {
                selected=signed_mode(h,1); compare(h,(uint32_t)selected,4,4);
                if(selected==4) { result_append(locals,h,0x4c); native_game_image.page.c4.vars.player_phase = (uint8_t)(0xf0); }
            }
        }
    }
    phase=((uint8_t)native_game_image.page.c4.vars.player_phase); compare(h,phase,0xfc,1);
    if(phase==0xfc) {
        cursor=address(h,0,result_cursor(locals)); word(h,cursor,0x54); cursor=address(h,0,cursor+2);
        word(h,cursor,0x8053); cursor=address(h,0,cursor+2); result_store_cursor(locals,cursor,h);
        consume(h,PM_RECORD_OUTCOME); consume(h,PM_LOAD_OUTCOME);
    }
    cursor=address(h,0,result_cursor(locals)); word(h,cursor,0);
}
void prepare_postflight_result(const PostflightMessageHooks *h) {
    ResultMessageLocals locals={0,0}; prepare_result_messages(&locals,h);
}
static void record_result(const PostflightMessageHooks *h) {
    int32_t mode=signed_mode(h,1); gaddr a;
 gaddr b;
 gaddr entry; uint16_t count; uint8_t attempts;
    a=address(h,0,native_game_image.page.c1.vars.mode_table); a=address(h,0,a+18); a=address(h,0,a+(uint32_t)mode);
    entry=a;
    consume(h,PM_REFRESH_OUTCOME);
    a=address(h,0,native_game_image.page.c1.vars.mode_table); byte(h,a+6,native_game_image.page.c4.vars.mode_select);
    a=address(h,0,entry); b=address(h,1,native_game_image.page.c1.vars.mode_table); byte(h,b+7,GAME_BYTE(a));
    a=address(h,0,native_game_image.page.c1.vars.mode_table); count=read_word(h,a+0x38); count++;
    a=address(h,0,native_game_image.page.c1.vars.mode_table); word(h,a+0x38,count);
    attempts=((uint8_t)native_game_image.page.c4.vars.scene_dispatch_limit); attempts++;
    native_game_image.page.c4.vars.scene_dispatch_limit = (uint8_t)(attempts); compare(h,attempts,3,1); if((int8_t)attempts>3) native_game_image.page.c4.vars.scene_dispatch_limit = (uint8_t)(3);
    a=address(h,0,entry); attempts=read_byte(h,a); attempts++;
    byte(h,a,attempts); compare(h,attempts,3,1); if(attempts>3) byte(h,a,3);
    native_game_image.page.c4.vars.scene_dispatch_limit_previous = (uint8_t)(native_game_image.page.c4.vars.scene_dispatch_limit);
}
void record_postflight_result(const PostflightMessageHooks *h) { record_result(h); }
void refresh_postflight_grade(void) {
    stream_store_word((native_game_image.page.c1.vars.mode_table) + 2u, (uint16_t)((int16_t)(int8_t)native_game_image.page.c4.vars.scene_dispatch_limit));
}
