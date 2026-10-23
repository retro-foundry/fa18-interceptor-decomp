/* Complete C16D4C/C16FF4/C17066/C1787A/C1612C game owners. Actual services
 * remain child boundaries; frame locals and globals are reloaded as in source. */
#include "input/input_display_setup.h"
#include "game/globals.h"
#include "game/shapes.h"
#include "input/frame_layouts.h"
#include "game/game_vars.h"
#include <stdlib.h>
#include "game/game_image.h"
#include "game/stream.h"
#define GAMEPORT_REQUEST 0xc1abceu
#define GAMEPORT_PORT 0xc1abecu
#define GAMEPORT_BUFFER 0xc1abe8u
#define ACTIVITY_COUNT 0xc45899u
static uint32_t consume(const InputDisplayHooks *h,enum InputDisplayChild child) {
    if(h && h->consume) return (uint32_t)h->consume(h->context,child);
    abort();
}
static void longword(const InputDisplayHooks *h,uint8_t *a,uint32_t v) { *(GameLong *)a = v; }
static void full(const InputDisplayHooks *h,unsigned reg,uint32_t v) { }
static uint8_t *address(const InputDisplayHooks *h,unsigned reg,uint8_t *a) { return a; }
#define test_long(h,v) ((v)!=0)
static void set_bit(const InputDisplayHooks *h,uint8_t *a,unsigned bit) {
    *a=(uint8_t)(*a|(1u<<bit));
}
static void add_descriptor_offset(const InputDisplayHooks *h,uint8_t *descriptor,uint32_t amount) {
    *(GameLong *)descriptor += amount;
}
static void remap_text_offset(const InputDisplayHooks *h,const uint8_t *source,uint8_t *destination,uint32_t amount) {
    uint32_t offset=*(const GameLong *)(source + 4); full(h,0,offset);
    offset&=0x7fffffffu;
    offset-=amount;
    offset|=0x80000000u; longword(h,destination+4,offset);
}
void load_setup_text_resources(const InputDisplayHooks *h) {
    uint8_t *a;
    uint8_t *b; uint32_t result;
    uint16_t loaded=0;   /* the original's two-byte local (C1787A) */
    result=consume(h,IDS_LOAD_TEXT_2);
    if(test_long(h,result)) loaded=1;
    else { result=consume(h,IDS_LOAD_TEXT_2_ALTERNATE); if(test_long(h,result)) loaded=1; }

    if(loaded) {
        result=consume(h,IDS_DUPLICATE_TEXT_2);
        if(test_long(h,result)) {
            full(h,0,0xffffffffu); a=address(h,0,native_game_image.page.c0.vars.sound_voices[2]); longword(h,a+16,0xffffffffu);
            a=address(h,0,native_game_image.page.c0.vars.sound_voices[3]); longword(h,a+16,0xffffffffu);
            add_descriptor_offset(h,a,0x370); remap_text_offset(h,a,a,0x370); set_bit(h,((uint8_t *)&native_game_image.page.c4.vars.u5B58.s5B58.sound_flags),1);
        }
    }
    result=consume(h,IDS_ALLOCATE_TEXT_4);
    if(test_long(h,result)) {
        address(h,0,native_game_image.page.c0.vars.sound_voices[4]); consume(h,IDS_CLEAR_TEXT_4);
        a=address(h,0,native_game_image.page.c0.vars.sound_voices[4]); longword(h,a+48,(uint32_t)(uintptr_t)((uint8_t *)&native_game_image.page.c5.vars.at_C50B78)); full(h,0,0xffffffffu); longword(h,a+16,0xffffffffu);
    }
    result=consume(h,IDS_ALLOCATE_TEXT_6);
    if(test_long(h,result)) {
        address(h,0,native_game_image.page.c0.vars.sound_voices[6]); consume(h,IDS_CLEAR_TEXT_6);
        a=address(h,0,native_game_image.page.c0.vars.sound_voices[6]); full(h,0,0xffffffffu); longword(h,a+16,0xffffffffu);
        longword(h,a+48,(uint32_t)(uintptr_t)((uint8_t *)&native_game_image.page.c5.vars.at_C50BD8)); set_bit(h,((uint8_t *)&native_game_image.page.c4.vars.u5B58.s5B58.command_gear_gate_02),0);
    }
    result=consume(h,IDS_LOAD_TEXT_5); if(test_long(h,result)) set_bit(h,((uint8_t *)&native_game_image.page.c4.vars.u5B58.s5B58.sound_flags),2);
    if(test_long(h,native_game_image.page.c0.vars.sound_voices[6])) {
        result=consume(h,IDS_DUPLICATE_TEXT_6);
        if(test_long(h,result)) { a=address(h,0,native_game_image.page.c0.vars.sound_voices[10]); longword(h,a+48,(uint32_t)(uintptr_t)((uint8_t *)((uint8_t *)&native_game_image.at_C50C70.at[0]))); longword(h,a+8,0x960000); set_bit(h,((uint8_t *)&native_game_image.page.c4.vars.u5B58.s5B58.sound_flags),5); }
    }
    result=consume(h,IDS_LOAD_TEXT_11);
    if(test_long(h,result)) { full(h,0,0xffffffffu); a=address(h,0,native_game_image.page.c0.vars.sound_voices[11]); longword(h,a+16,0xffffffffu); set_bit(h,((uint8_t *)&native_game_image.page.c4.vars.u5B58.s5B58.sound_flags),6); }
    if(test_long(h,native_game_image.page.c0.vars.sound_voices[2])) {
        result=consume(h,IDS_DUPLICATE_TEXT_2_TO_12);
        if(test_long(h,result)) { a=address(h,0,native_game_image.page.c0.vars.sound_voices[12]); longword(h,a+48,(uint32_t)(uintptr_t)((uint8_t *)&native_game_image.page.c5.vars.at_C50C30)); set_bit(h,((uint8_t *)&native_game_image.page.c4.vars.u5B58.s5B58.command_gear_gate_02),1); }
    }
    result=consume(h,IDS_LOAD_TEXT_0);
    if(test_long(h,result)) {
        result=consume(h,IDS_DUPLICATE_TEXT_0);
        if(test_long(h,result)) {
            full(h,0,0xffffffffu); a=address(h,0,native_game_image.page.c0.vars.sound_voices[0]); longword(h,a+16,0xffffffffu);
            a=address(h,0,native_game_image.page.c0.vars.sound_voices[1]); longword(h,a+16,0xffffffffu); longword(h,a+4,0x800015cc); set_bit(h,((uint8_t *)&native_game_image.page.c4.vars.u5B58.s5B58.sound_flags),0);
        }
    }
    result=consume(h,IDS_LOAD_TEXT_8);
    if(test_long(h,result)) {
        result=consume(h,IDS_DUPLICATE_TEXT_8);
        if(test_long(h,result)) {
            a=address(h,0,native_game_image.page.c0.vars.sound_voices[9]); full(h,0,0xffffffffu); longword(h,a+16,0xffffffffu);
            b=address(h,1,native_game_image.page.c0.vars.sound_voices[8]); longword(h,b+16,0xffffffffu); add_descriptor_offset(h,a,0x792);
            b=address(h,1,native_game_image.page.c0.vars.sound_voices[3]); remap_text_offset(h,b,a,0x792); set_bit(h,((uint8_t *)&native_game_image.page.c4.vars.u5B58.s5B58.sound_flags),4);
        }
    }
}
static void publish_outer_pair(OuterDisplayState *state,const InputDisplayHooks *h) {
    uint16_t index=((uint16_t)native_game_image.page.c4.vars.draw_page); uint32_t offset; uint8_t *a;
    state->page=index;   /* the page the display child publishes (the original kept it in a frame word) */
    offset=(uint32_t)(int32_t)(int16_t)index<<2; a=((uint8_t *)&native_game_image.page.c1.vars.at_C182BA)+offset; longword(h,((uint8_t *)&native_game_image.page.c1.vars.at_C1821C),*(GameLong *)a);
    index=state->page;
    offset=(uint32_t)(int32_t)(int16_t)index<<2; a=((uint8_t *)&native_game_image.page.c1.vars.at_C182C2)+offset; longword(h,((uint8_t *)&native_game_image.page.c1.vars.at_C18232),*(GameLong *)a);
}
int advance_outer_display(const InputDisplayHooks *h,
    OuterDisplayState *state,int (*await_child)(void *,enum InputDisplayChild)) {
    uint8_t count; uint16_t page,status;
    /* Each continuation boundary follows a complete source child. Nothing
     * before a pending wait, including palette loads, is executed twice. */
#define SERVICE(child,next) do { \
    if(await_child && !await_child(h->context,child)) return 0; \
    consume(h,child); state->phase=next; \
} while(0)
    for(;;) switch(state->phase) {
    case OUTER_WAIT_PUBLICATION: SERVICE(IDS_WAIT_PUBLICATION,OUTER_PUBLISH); break;
    case OUTER_PUBLISH:
        publish_outer_pair(state,h); consume(h,IDS_LOAD_VIEW);
        state->phase=OUTER_TEST_ACTIVITY; break;
    case OUTER_TEST_ACTIVITY:
        state->phase=(native_game_image.page.c4.vars.player_flags_a != 0)?OUTER_WAIT_ACTIVITY:OUTER_TEST_CLEAR; break;
    case OUTER_WAIT_ACTIVITY: SERVICE(IDS_WAIT_ACTIVITY,OUTER_WAIT_BLIT); break;
    case OUTER_WAIT_BLIT: SERVICE(IDS_WAIT_BLIT,OUTER_TEST_COUNT); break;
    case OUTER_TEST_COUNT:
        count=((uint8_t)native_game_image.page.c4.vars.player_flags_a);
        state->phase=(int8_t)count>0?OUTER_STATIC_PALETTE:OUTER_SWAP_PAGE; break;
    case OUTER_STATIC_PALETTE: SERVICE(IDS_LOAD_STATIC_PALETTE,OUTER_STATIC_FIRST); break;
    case OUTER_STATIC_FIRST: SERVICE(IDS_WAIT_STATIC_FIRST,OUTER_STATIC_SECOND); break;
    case OUTER_STATIC_SECOND: SERVICE(IDS_WAIT_STATIC_SECOND,OUTER_DYNAMIC_PALETTE); break;
    case OUTER_DYNAMIC_PALETTE: SERVICE(IDS_LOAD_DYNAMIC_PALETTE,OUTER_DYNAMIC_FIRST); break;
    case OUTER_DYNAMIC_FIRST: SERVICE(IDS_WAIT_DYNAMIC_FIRST,OUTER_DYNAMIC_SECOND); break;
    case OUTER_DYNAMIC_SECOND: SERVICE(IDS_WAIT_DYNAMIC_SECOND,OUTER_DECREMENT_ACTIVITY); break;
    case OUTER_DECREMENT_ACTIVITY:
            count=((uint8_t)native_game_image.page.c4.vars.player_flags_a); native_game_image.page.c4.vars.player_flags_a = (uint8_t)((uint8_t)(count-1));
        state->phase=OUTER_TEST_COUNT; break;
    case OUTER_TEST_CLEAR:
        state->phase=OUTER_SWAP_PAGE;
        if(!(native_game_image.page.c4.vars.table_clear_mode != 0)) break;
        count=((uint8_t)native_game_image.page.c4.vars.table_clear_mode); native_game_image.page.c4.vars.table_clear_mode = (uint8_t)((uint8_t)(count-1));
        status=((uint16_t)native_game_image.page.c4.vars.update_display_flags);
        if(!(status&0x100)) state->phase=OUTER_CLEAR_WAIT;
        break;
    case OUTER_CLEAR_WAIT: SERVICE(IDS_WAIT_CLEAR_PALETTE,OUTER_CLEAR_PALETTE); break;
    case OUTER_CLEAR_PALETTE: SERVICE(IDS_LOAD_CLEAR_PALETTE,OUTER_SWAP_PAGE); break;
    case OUTER_SWAP_PAGE:
        page=((uint16_t)native_game_image.page.c4.vars.draw_page); full(h,1,1); native_game_image.page.c4.vars.draw_page = (uint16_t)((uint16_t)(1-page));
        state->phase=OUTER_COMPLETE; break;
    case OUTER_COMPLETE: return 1;
    default: abort();
    }
#undef SERVICE
}
