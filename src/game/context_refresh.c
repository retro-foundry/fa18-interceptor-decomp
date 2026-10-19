/* C1C860-C1CA2C: request consumption and the ordered context-refresh stages. */
#include "game/context_refresh.h"
#include "flight/control_records.h"
#include "game/fault.h"
#include "game/globals.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include <stdlib.h>

#define REFRESH_PREPARED 0xc45859u
#define REFRESH_ALTERNATE 0xc45865u
#define REFRESH_ORIGIN_X 0xc45c3eu
#define REFRESH_ORIGIN_Z 0xc45c46u

static void observe(const ContextRefreshHooks *hooks,enum ContextRefreshPhase phase,
                    uint32_t value,uint32_t x,uint32_t z,gaddr record,unsigned bit,unsigned shift) {
    ContextRefreshEvent event={phase,value,x,z,record,bit,shift};
    if(hooks->observe) hooks->observe(hooks->context,&event);
}
static void refresh_templates(const ContextRefreshHooks *hooks,unsigned bit) {
    uint8_t requests=GAME_VAR_GET(Vars_C4, update_mask);
    GAME_VAR_SET(Vars_C4, update_mask, (uint8_t)(requests&~(1u<<bit)));
    if(bit==1) GAME_VAR_SET(Vars_C4, refresh_alternate, 1);
    observe(hooks,CONTEXT_REFRESH_TEMPLATE_CALL,requests,0,0,0,bit,0);
    hooks->consume(hooks->context,CONTEXT_REFRESH_TEMPLATES);
}
void refresh_context_packet(const ContextRefreshHooks *hooks) {
    uint32_t guard=GAME_VAR_GET(Vars_C4, position_bias);
    uint8_t requests;
    if(!hooks || !hooks->consume) abort();
    observe(hooks,CONTEXT_REFRESH_GUARD,guard,0,0,0,0,0);
    if((int32_t)guard<(int32_t)0xf8000000u) return;
    observe(hooks,CONTEXT_REFRESH_SAVE,0,0,0,0,0,0);
    observe(hooks,CONTEXT_REFRESH_FRAME_GATE,0,0,0,0,0,0);
    requests=GAME_VAR_GET(Vars_C4, update_mask);
    observe(hooks,CONTEXT_REFRESH_REQUESTS,requests,0,0,0,0,0);
    if(requests) {
        uint32_t x,z;
        gaddr record=0;
        unsigned shift;
        uint8_t kind=requests&15u;
        GAME_VAR_SET(Vars_C4, cell_timer, 0x49);
        /* C1CA82 flags all records; it leaves the request byte in D0. */
        flag_all_records();
        observe(hooks,CONTEXT_REFRESH_FLAGGED,requests,0,0,0,0,0);
        if(kind!=0xc && kind!=0xb && kind!=0xf) {
            GAME_VAR_SET(Vars_C4, error_code, 0x27); fault_hook();
        }
        if(GAME_VAR_GET(Vars_C4, context_select)) {
            x=GAME_VAR_GET(Vars_C4, selector_origin)&0x1fffffffu;
            z=GAME_VAR_GET(Vars_C4, selector_origin_third)&0x1fffffffu;
            x=(x<<16)|(x>>16); z=(z<<16)|(z>>16); shift=8;
        } else {
            record=CONTROL_RECORDS+(gaddr)(int32_t)GAME_VAR_GET(Vars_C4, view_record);
            x=GAME_GET(Shape_w6_w8, record, w6); z=GAME_GET(Shape_w6_w8, record, w8); shift=2;
        }
        observe(hooks,CONTEXT_REFRESH_SELECTOR,requests,x,z,record,0,shift);
        GAME_VAR_SET(Vars_C4, condition_key_a, (int16_t)((int16_t)x>>shift));
        GAME_VAR_SET(Vars_C4, condition_key_b, (int16_t)((int16_t)z>>shift));
        GAME_VAR_SET(Vars_C4, refresh_prepared, 1); GAME_VAR_SET(Vars_C4, cell_checks, 0); GAME_VAR_SET(Vars_C4, refresh_alternate, 0);
        if(requests&1u) refresh_templates(hooks,0);
        /* Each child owns changes to the remaining requests. Only bit zero
         * uses the originally loaded D0 byte; all later tests reread RAM. */
        if(GAME_VAR_GET(Vars_C4, update_mask)&2u) refresh_templates(hooks,1);
        GAME_VAR_SET(Vars_C4, cell_checks, 1);
        if(GAME_VAR_GET(Vars_C4, update_mask)&4u) GAME_VAR_SET(Vars_C4, update_mask, (uint8_t)(GAME_VAR_GET(Vars_C4, update_mask)&~4u));
        if(GAME_VAR_GET(Vars_C4, update_mask)&8u) {
            refresh_templates(hooks,3); GAME_VAR_SET(Vars_C4, cell_timer, 0x4a);
        }
        observe(hooks,CONTEXT_REFRESH_FRAME_GATE,1,0,0,0,0,0);
        GAME_VAR_SET(Vars_C4, update_mask, 0);
    }
    observe(hooks,CONTEXT_REFRESH_SORT_CALL,0,0,0,0,0,0);
    hooks->consume(hooks->context,CONTEXT_REFRESH_SORT);
    GAME_VAR_SET(Vars_C4, cell_timer, 0x4b);
    observe(hooks,CONTEXT_REFRESH_FRAME_GATE,0,0,0,0,0,0);
    observe(hooks,CONTEXT_REFRESH_CACHE_CALL,0,0,0,0,0,0);
    hooks->consume(hooks->context,CONTEXT_REFRESH_CACHE);
    GAME_VAR_SET(Vars_C4, cell_timer, 0x4c);
    {
        uint16_t selector=GAME_VAR_GET(Vars_C4, stream_skip);
        observe(hooks,CONTEXT_REFRESH_CONDITION_CALL,selector,0,0,0,0,0);
        hooks->consume(hooks->context,selector&1u ? CONTEXT_REFRESH_CONDITION_B : CONTEXT_REFRESH_CONDITION_A);
        GAME_VAR_SET(Vars_C4, cell_timer, selector&1u?0x4e:0x4d);
    }
    observe(hooks,CONTEXT_REFRESH_RESTORE,0,0,0,0,0,0);
    if(!GAME_VAR_GET(Vars_C4, view_mode) && GAME_VAR_GET(Vars_C4, fixed_readouts)) {
        uint16_t colour=GAME_VAR_GET(Vars_C4, refresh_prepared)?15:6;
        if(colour==15) GAME_VAR_SET(Vars_C4, line_style, 0x000fffffu);
        GAME_VAR_SET(Vars_C4, current_colour, colour);
        observe(hooks,CONTEXT_REFRESH_RENDER_CALL,colour,0,0,0,0,0);
        hooks->consume(hooks->context,CONTEXT_REFRESH_RENDER);
    }
    GAME_VAR_SET(Vars_C4, refresh_prepared, 0);
    observe(hooks,CONTEXT_REFRESH_DONE,0,0,0,0,0,0);
}
