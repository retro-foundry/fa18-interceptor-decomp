#include "game/update_sequence.h"
#include "game/globals.h"
#include "game/records.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include <stdlib.h>
#include "game/game_image.h"

static void marker(const UpdateSequenceHooks *h,uint16_t value) {
    native_game_image.page.c4.vars.cell_timer = value;

}
static uint8_t byte(const UpdateSequenceHooks *h,const uint8_t *address,int load) {
    uint8_t value=*address;

    return value;
}
static int32_t signed_value(const UpdateSequenceHooks *h,int32_t limit) {
    uint32_t value=native_game_image.page.c4.vars.u5A66.position_bias;

    return (int32_t)value;
}
static uint16_t tick_key(const UpdateSequenceHooks *h,uint16_t tick,
                         uint16_t mask,uint16_t limit,int subtract) {

    return tick&mask;
}
static int activity(const UpdateSequenceHooks *h,uint16_t tick,uint16_t mask,
                    uint16_t limit,int greater) {
    uint16_t key;
    if((int8_t)byte(h,((uint8_t *)&native_game_image.page.c4.vars.gauge_refresh),1)>0) return 1;
    key=tick_key(h,tick,mask,limit,0);
    return greater?key>limit:key<limit;
}
static void context_readouts(const UpdateSequenceHooks *h) {
    uint8_t mode;
    if(!byte(h,((uint8_t *)&native_game_image.page.c4.vars.context_select),0)) return;
    native_game_image.page.c4.vars.context_readouts = 1;
    h->consume(h->context,UPDATE_CONTEXT_SPEED); h->consume(h->context,UPDATE_CONTEXT_ALTITUDE);
    h->consume(h->context,UPDATE_CONTEXT_HEADING);
    mode=native_game_image.page.c4.vars.mode_select;

    if((uint8_t)(mode-2u)==0) h->consume(h->context,UPDATE_CONTEXT_MESSAGE);
}
int run_game_scene_sequence(const UpdateSequenceHooks *h) {
    if(!h || !h->consume) abort();
    marker(h,0x60); h->consume(h->context,UPDATE_COCKPIT_SLIDE);
    h->consume(h->context,UPDATE_LIST_RESET);
    /* C0DA38's alternate buffer path unlinks this owner's frame. */
    if(h->consume(h->context,UPDATE_BUFFERS).owner_finished) return 0;
    marker(h,0x68);
    if(!byte(h,((uint8_t *)&native_game_image.page.c4.vars.condition_met_a),1) || byte(h,((uint8_t *)&native_game_image.page.c4.vars.update_map_override),0)) h->consume(h->context,UPDATE_MAP);
    marker(h,0x70); h->consume(h->context,UPDATE_MATRIX_MARK);
    if(signed_value(h,-0x8000000)>-0x8000000) {
        uint32_t decision;
        marker(h,0x78); h->consume(h->context,UPDATE_PRIMARY_SCENE);
        marker(h,0x80); h->consume(h->context,UPDATE_ALTERNATE_SCENE);
        marker(h,0x90); h->consume(h->context,UPDATE_GRID);
        marker(h,0xa0);
        if(byte(h,((uint8_t *)&native_game_image.page.c4.vars.pause_a),0)) h->consume(h->context,UPDATE_FLAGGED_SCENE);
        else {
            decision=h->consume(h->context,UPDATE_RANGE_DECISION).value;

            if(decision) {
                marker(h,0xa4); h->consume(h->context,UPDATE_TRUE_SCENE);
                marker(h,0xa8); h->consume(h->context,UPDATE_TRUE_FOLLOWUP);
            } else {
                marker(h,0xac); h->consume(h->context,UPDATE_FALSE_FOLLOWUP);
                marker(h,0xb0); h->consume(h->context,UPDATE_FALSE_SCENE);
            }
        }
    }
    return 1;
}
UpdateSequenceResult submit_update_display_buffers(const UpdateSequenceHooks *h) {
    uint16_t flags=native_game_image.page.c4.vars.update_display_flags;

    return h->consume(h->context,(flags&0x2000u)?UPDATE_DISPLAY_END:UPDATE_DISPLAY_PLANES);
}
