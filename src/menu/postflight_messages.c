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
    longword(h,STAGE_CALLBACK,a);
}
static void add_local(const PostflightMessageHooks *h, Shape_w0_l0 *a, uint32_t amount, unsigned width) {
    uint32_t v=width==2?a->u00.w0:a->u00.l0;

    if(width==2) a->u00.w0 = (uint16_t)(v+amount); else a->u00.l0 = v+amount;
}
static int expired(const PostflightMessageHooks *h) {
    uint16_t v=read_word(h,POST_INPUT_COUNTDOWN); return (int16_t)v<0;
}
static int message_finished(const PostflightMessageHooks *h) {
    uint8_t v=read_byte(h,MESSAGE_STATE_C); return (int8_t)v<0;
}
static int32_t signed_mode(const PostflightMessageHooks *h,int full) {
    int16_t v=(int8_t)read_byte(h,MODE_SELECT);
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
byte(h,POST_INPUT_EVENT,1); word(h,POST_INPUT_COUNTDOWN,2);
    callback(h,0xc110a4,1); byte(h,CONTEXT_GATE,1);
}
typedef struct {
    gaddr frame;
    gaddr cursor;
    uint16_t mode;
} ResultMessageLocals;
static gaddr result_cursor(const ResultMessageLocals *locals) {
    return locals->frame?GAME_REF(ResultCursorFrame, (locals->frame) - 6u)->l06:locals->cursor;
}
static uint16_t result_mode(const ResultMessageLocals *locals) {
    return locals->frame?GAME_REF(ResultModeFrame, (locals->frame) - 2u)->l02:locals->mode;
}
static void result_store_cursor(ResultMessageLocals *locals,gaddr cursor,const PostflightMessageHooks *h) {
    locals->cursor=cursor;
    if(locals->frame) GAME_REF(ResultStoreCursorFrame, (locals->frame) - 6u)->l06 = cursor;

}
static void result_advance(ResultMessageLocals *locals,const PostflightMessageHooks *h) {
    gaddr cursor=result_cursor(locals);

    locals->cursor=cursor+2;
    if(locals->frame) GAME_REF(ResultAdvanceFrame, (locals->frame) - 6u)->l06 = locals->cursor;
}
static void result_append(ResultMessageLocals *locals,const PostflightMessageHooks *h,uint16_t code) {
    gaddr cursor=address(h,0,result_cursor(locals)); word(h,cursor,code); result_advance(locals,h);
}
static void prepare_result_messages(ResultMessageLocals *locals,const PostflightMessageHooks *h) {
    uint16_t mode,phase_word; uint8_t phase; int32_t selected; gaddr cursor;
    if(!expired(h)) return;
    mode=(uint16_t)signed_mode(h,0); result_store_cursor(locals,MESSAGE_QUEUE,h); byte(h,POST_INPUT_AUX,0);
    callback(h,0xc10dae,1); locals->mode=mode;
    if(locals->frame) GAME_REF(PrepareResultMessagesFrame, (locals->frame) - 2u)->l02 = mode;
consume(h,PM_RESET_SEQUENCE);
    phase=read_byte(h,PLAYER_PHASE); compare(h,phase,0xff,1);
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
                byte(h,SEQUENCE_FLAG,1); byte(h,PLAYER_PHASE,0xef); result_store_cursor(locals,cursor,h);
            } else {
                compare(h,(uint32_t)selected,125,4);
                if(selected==125) { result_append(locals,h,0x48); byte(h,PLAYER_PHASE,0xf0); }
                else result_append(locals,h,0x41);
            }
        }
    } else {
        phase=read_byte(h,PLAYER_PHASE); compare(h,phase,0xfe,1);
        if(phase==0xfe) {
            selected=signed_mode(h,1); selected=(int32_t)((uint32_t)selected-4u);
            if(selected>=0) compare(h,(uint32_t)selected,4,4);
            if(selected>=0 && selected<4) {

                switch(selected) {
                case 0:
                    phase_word=read_word(h,0xc458da);
                    result_append(locals,h,(phase_word&1)?0x24:0x25); break;
                case 1: result_append(locals,h,0x2c); byte(h,PLAYER_PHASE,0xf0); break;
                case 2: result_append(locals,h,0x33); break;
                case 3:
                    cursor=address(h,0,result_cursor(locals)); word(h,cursor,0x39); cursor=address(h,0,cursor+2);
                    phase_word=read_word(h,0xc458da); result_store_cursor(locals,cursor,h);
                    if(phase_word&1) { word(h,cursor,0x803a); result_advance(locals,h); byte(h,PLAYER_PHASE,0xf0); }
                    else result_append(locals,h,0x805c);
                    break;
                }
            } else result_append(locals,h,0x42);
            phase=read_byte(h,PLAYER_PHASE); compare(h,phase,0xf0,1);
            if(phase!=0xf0) {
                cursor=address(h,0,result_cursor(locals)); cursor=address(h,0,cursor+2);
                word(h,cursor,0x8056); cursor=address(h,0,cursor+2);
                word(h,cursor,0x8053); cursor=address(h,0,cursor+2); result_store_cursor(locals,cursor,h);
            }
        } else {
            phase=read_byte(h,PLAYER_PHASE); compare(h,phase,0xfd,1);
            if(phase==0xfd) {
                selected=signed_mode(h,1); compare(h,(uint32_t)selected,4,4);
                if(selected==4) { result_append(locals,h,0x4c); byte(h,PLAYER_PHASE,0xf0); }
            }
        }
    }
    phase=read_byte(h,PLAYER_PHASE); compare(h,phase,0xfc,1);
    if(phase==0xfc) {
        cursor=address(h,0,result_cursor(locals)); word(h,cursor,0x54); cursor=address(h,0,cursor+2);
        word(h,cursor,0x8053); cursor=address(h,0,cursor+2); result_store_cursor(locals,cursor,h);
        consume(h,PM_RECORD_OUTCOME); consume(h,PM_LOAD_OUTCOME);
    }
    cursor=address(h,0,result_cursor(locals)); word(h,cursor,0);
}
void prepare_postflight_result(const PostflightMessageHooks *h) {
    ResultMessageLocals locals={0}; prepare_result_messages(&locals,h);
}
static void record_result(gaddr frame,const PostflightMessageHooks *h) {
    RecordResultFrame *frame_ref = frame ? GAME_REF(RecordResultFrame, (frame) - 4u) : NULL;   /* no frame in the stand-alone call */
    int32_t mode=signed_mode(h,1); gaddr a;
 gaddr b;
 gaddr entry; uint16_t count; uint8_t attempts;
    a=address(h,0,native_game_image.page.c1.vars.mode_table); a=address(h,0,a+18); a=address(h,0,a+(uint32_t)mode);
    entry=a;
    if(frame) longword(h,frame-4,a); else ((void)0);
    consume(h,PM_REFRESH_OUTCOME);
    a=address(h,0,native_game_image.page.c1.vars.mode_table); byte(h,a+6,native_game_image.page.c4.vars.mode_select);
    a=address(h,0,frame?frame_ref->l04:entry); b=address(h,1,native_game_image.page.c1.vars.mode_table); byte(h,b+7,GAME_BYTE(a));
    a=address(h,0,native_game_image.page.c1.vars.mode_table); count=read_word(h,a+0x38); count++;
    a=address(h,0,native_game_image.page.c1.vars.mode_table); word(h,a+0x38,count);
    attempts=read_byte(h,SCENE_DISPATCH_LIMIT); attempts++;
    byte(h,SCENE_DISPATCH_LIMIT,attempts); compare(h,attempts,3,1); if((int8_t)attempts>3) byte(h,SCENE_DISPATCH_LIMIT,3);
    a=address(h,0,frame?frame_ref->l04:entry); attempts=read_byte(h,a); attempts++;
    byte(h,a,attempts); compare(h,attempts,3,1); if(attempts>3) byte(h,a,3);
    byte(h,SCENE_DISPATCH_LIMIT_PREVIOUS,native_game_image.page.c4.vars.scene_dispatch_limit);
}
void record_postflight_result(const PostflightMessageHooks *h) { record_result(0,h); }
void refresh_postflight_grade(void) {
    stream_store_word((native_game_image.page.c1.vars.mode_table) + 2u, (uint16_t)((int16_t)(int8_t)native_game_image.page.c4.vars.scene_dispatch_limit));
}
