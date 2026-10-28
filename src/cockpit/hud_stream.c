/* Original stream-fed Custom stores, three numeric fields and marker siblings. */
#include "cockpit/hud_stream.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include <stdlib.h>
#include "game/game_image.h"
static HudStreamState consume(const HudStreamHooks *h,enum StreamChild c,HudStreamState w) {
    if(h && h->consume_values) return h->consume_values(h->context,c,w);
    if(h && h->consume) return h->consume(h->context,c); abort();
}
static uint32_t low_word(uint32_t old,uint16_t v) { return (old&0xffff0000u)|v; }
static HudStreamState numeric_field(HudStreamState w,unsigned field,const HudStreamHooks *h) {
    w.primary=(uint32_t)(int32_t)(int16_t)w.primary; native_game_image.display_value = (uint32_t)(w.primary);
    w=consume(h,(enum StreamChild)(HS_BCD_FIRST+2*field),w);
    w.primary=3; w.pointers=((GameWord *)((uint8_t *)native_game_image.digit_pointers)); w.stream=native_game_image.numeric_field_stream;
    w.registers=w.stream+4; w.screen=(uint32_t)(120+4*field); w.planes=(uint32_t)(4*field);
    return consume(h,(enum StreamChild)(HS_DIGITS_FIRST+2*field),w);
}
void draw_stream_numeric_fields(HudStreamState w,const HudStreamHooks *h) {
    unsigned field;
    native_game_image.current_colour = 9; w.primary=low_word(w.primary,(uint16_t)(native_game_image.readout_value)); w=numeric_field(w,0,h);
if(!native_game_image.update_tail_condition_01) return;
    for(field=1;field<3;++field) {
        w.primary=low_word(w.primary,(uint16_t)(native_game_image.input_ticks[field]));
        if((int16_t)w.primary<0) {
            w.primary=low_word(w.primary,(uint16_t)(0u-w.primary));
        }
        w=numeric_field(w,field,h);
    }
}
