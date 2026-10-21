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
#define W(f,id,v) do { w.f=low_word(w.f,(uint16_t)(v)); } while(0)
#define L(f,id,v) do { w.f=(uint32_t)(v); } while(0)
#define P(f,id,v) do { w.f=(gaddr)(v); } while(0)
#define PR(id,v) do { w.record=CONTROL_RECORD(v); } while(0)
#define AW(f,id,v) do { uint16_t n_=(uint16_t)(v); w.f=low_word(w.f,(uint16_t)(w.f+n_)); } while(0)
#define AL(f,id,v) do { uint32_t n_=(uint32_t)(v); w.f+=n_; } while(0)
#define EL(f,id) do { w.f=(uint32_t)(int32_t)(int16_t)w.f; } while(0)
static void word(const HudStreamHooks *h,gaddr address,uint16_t v) { GAME_WORD(address) = v; }
static void longword(const HudStreamHooks *h,gaddr address,uint32_t v) { GAME_LONG(address) = v; }

static HudStreamState numeric_field(HudStreamState w,unsigned field,const HudStreamHooks *h) {
    EL(primary,HS_PRIMARY); native_game_image.page.c4.vars.display_value = (uint32_t)(w.primary);
    w=consume(h,(enum StreamChild)(HS_BCD_FIRST+2*field),w);
    L(primary,HS_PRIMARY,3); P(pointers,HS_POINTERS,0xc31a4cu); P(stream,HS_STREAM,0xc457fbu);
    P(registers,HS_REGISTERS,w.stream+4); P(screen,HS_SCREEN,120+4*field); P(planes,HS_PLANES,4*field);
    return consume(h,(enum StreamChild)(HS_DIGITS_FIRST+2*field),w);
}
void draw_stream_numeric_fields(HudStreamState w,const HudStreamHooks *h) {
    unsigned field;
    word(h,0xc45954u,9); W(primary,HS_PRIMARY,native_game_image.page.c4.vars.readout_value); w=numeric_field(w,0,h);
if(!native_game_image.page.c4.vars.update_tail_condition_01) return;
    for(field=1;field<3;++field) {
        W(primary,HS_PRIMARY,native_game_image.page.c4.vars.input_ticks[field]);
        if((int16_t)w.primary<0) {
            w.primary=low_word(w.primary,(uint16_t)(0u-w.primary));
        }
        w=numeric_field(w,field,h);
    }
}
