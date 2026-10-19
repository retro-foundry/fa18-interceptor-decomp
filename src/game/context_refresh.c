/* C1C860-C1CA2C: request consumption and the ordered context-refresh stages. */
#include "game/context_refresh.h"
#include "flight/control_records.h"
#include "game/fault.h"
#include "game/globals.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include <stdlib.h>
#include "game/game_image.h"

#define REFRESH_PREPARED 0xc45859u
#define REFRESH_ALTERNATE 0xc45865u
#define REFRESH_ORIGIN_X 0xc45c3eu
#define REFRESH_ORIGIN_Z 0xc45c46u

static void refresh_templates(const ContextRefreshHooks *hooks,unsigned bit) {
    uint8_t requests=native_game_image.page.c4.vars.update_mask;
    native_game_image.page.c4.vars.update_mask = (uint8_t)(requests&~(1u<<bit));
    if(bit==1) native_game_image.page.c4.vars.refresh_alternate = 1;

    hooks->consume(hooks->context,CONTEXT_REFRESH_TEMPLATES);
}
void refresh_context_packet(const ContextRefreshHooks *hooks) {
    uint32_t guard=native_game_image.page.c4.vars.u5A66.position_bias;
    uint8_t requests;
    if(!hooks || !hooks->consume) abort();

    if((int32_t)guard<(int32_t)0xf8000000u) return;


    requests=native_game_image.page.c4.vars.update_mask;

    if(requests) {
        uint32_t x,z;
        const ControlRecord *record;
        unsigned shift;
        uint8_t kind=requests&15u;
        native_game_image.page.c4.vars.cell_timer = 0x49;
        /* C1CA82 flags all records; it leaves the request byte in D0. */
        flag_all_records();

        if(kind!=0xc && kind!=0xb && kind!=0xf) {
            native_game_image.page.c4.vars.error_code = 0x27; fault_hook();
        }
        if(native_game_image.page.c4.vars.context_select) {
            x=native_game_image.page.c4.vars.selector_origin[0]&0x1fffffffu;
            z=native_game_image.page.c4.vars.selector_origin[2]&0x1fffffffu;
            x=(x<<16)|(x>>16); z=(z<<16)|(z>>16); shift=8;
        } else {
            record=CONTROL_RECORD(CONTROL_RECORDS+(gaddr)(int32_t)native_game_image.page.c4.vars.view_record);
            x=record->u04.s04.u06.s06.u06.cell_x; z=record->u04.s04.u06.s06.u08.cell_z; shift=2;
        }

        native_game_image.page.c4.vars.condition_key_a = (int16_t)((int16_t)x>>shift);
        native_game_image.page.c4.vars.condition_key_b = (int16_t)((int16_t)z>>shift);
        native_game_image.page.c4.vars.refresh_prepared = 1; native_game_image.page.c4.vars.cell_checks = 0; native_game_image.page.c4.vars.refresh_alternate = 0;
        if(requests&1u) refresh_templates(hooks,0);
        /* Each child owns changes to the remaining requests. Only bit zero
         * uses the originally loaded D0 byte; all later tests reread RAM. */
        if(native_game_image.page.c4.vars.update_mask&2u) refresh_templates(hooks,1);
        native_game_image.page.c4.vars.cell_checks = 1;
        if(native_game_image.page.c4.vars.update_mask&4u) native_game_image.page.c4.vars.update_mask = (uint8_t)(native_game_image.page.c4.vars.update_mask&~4u);
        if(native_game_image.page.c4.vars.update_mask&8u) {
            refresh_templates(hooks,3); native_game_image.page.c4.vars.cell_timer = 0x4a;
        }

        native_game_image.page.c4.vars.update_mask = 0;
    }

    hooks->consume(hooks->context,CONTEXT_REFRESH_SORT);
    native_game_image.page.c4.vars.cell_timer = 0x4b;


    hooks->consume(hooks->context,CONTEXT_REFRESH_CACHE);
    native_game_image.page.c4.vars.cell_timer = 0x4c;
    {
        uint16_t selector=native_game_image.page.c4.vars.u58DA.stream_skip;

        hooks->consume(hooks->context,selector&1u ? CONTEXT_REFRESH_CONDITION_B : CONTEXT_REFRESH_CONDITION_A);
        native_game_image.page.c4.vars.cell_timer = selector&1u?0x4e:0x4d;
    }

    if(!native_game_image.page.c4.vars.view_mode && native_game_image.page.c4.vars.fixed_readouts) {
        uint16_t colour=native_game_image.page.c4.vars.refresh_prepared?15:6;
        if(colour==15) native_game_image.page.c4.vars.u56E6.line_style = 0x000fffffu;
        native_game_image.page.c4.vars.u5954.current_colour = colour;

        hooks->consume(hooks->context,CONTEXT_REFRESH_RENDER);
    }
    native_game_image.page.c4.vars.refresh_prepared = 0;

}
