/* Complete shared point projection, packed readouts and bounded HUD sweeps.
 * Original projection modes, layouts, glyph tables and child calls are retained. */
#include "render/projection_readouts.h"
#include "math/integer.h"
#include "game/shapes.h"
#include "render/frame_layouts.h"
#include "game/game_vars.h"
#include <stdlib.h>
#include "game/game_image.h"
static ReadoutState consume(const ReadoutHooks *h,enum ReadoutChild child) {
    if(h && h->consume) return h->consume(h->context,child); abort();
}
static uint32_t low_word(uint32_t old,uint16_t v) { return (old&0xffff0000u)|v; }
static uint32_t low_byte(uint32_t old,uint8_t v) { return (old&0xffffff00u)|v; }
static uint32_t sign_word(uint32_t v) { return (uint32_t)(int32_t)(int16_t)v; }
static uint32_t swapped(uint32_t v) { return (v<<16)|(v>>16); }
static uint16_t asr_word(uint32_t v,unsigned n) { n&=63; return (uint16_t)((int16_t)v>>(n<16?n:15)); }
static void longword(const ReadoutHooks *h,uint8_t *a,uint32_t v) { *(GameLong *)a = v; }
static int decrement(uint32_t *v,enum ReadoutValue field,const ReadoutHooks *h) {
    *v=low_word(*v,(uint16_t)(*v-1)); return (uint16_t)*v!=0xffff;
}
static void divide(uint32_t *v,int16_t divisor,enum ReadoutValue field,const ReadoutHooks *h) {
    /* Original callers test positive depth before either division. */
    if(!divisor) abort();
    *v=native_divs_word((int32_t)*v,divisor);

}

/* C2ECEA: reflection, last-row acceptance and original plot-mode dispatch. */
static ReadoutState finish_point_projection(ReadoutState w,const ReadoutHooks *h) {
    int32_t sum;
    { uint16_t n_=319; w.x=low_word(w.x,(uint16_t)(w.x-n_)); } w.x=low_word(w.x,(uint16_t)(0u-w.x)); { uint16_t n_=179; w.y=low_word(w.y,(uint16_t)(w.y-n_)); } w.y=low_word(w.y,(uint16_t)(0u-w.y)); { uint16_t n_=1; w.y=low_word(w.y,(uint16_t)(w.y+n_)); }
    if((int16_t)w.y>((int16_t)native_game_image.line_last_row)) goto rejected;
    native_game_image.projected_pair.u00.s00.x = (uint16_t)w.x; native_game_image.projected_pair.u00.s00.y = (uint16_t)w.y; /* MOVEM leaves flags. */
    ((void)0);
    /* The size-dependent plot modes (nonnegative) have no native caller; model.c selects -5. */
    sum=(int16_t)w.mode+1; { uint16_t n_=1; w.mode=low_word(w.mode,(uint16_t)(w.mode+n_)); } if(sum>=0) { w=consume(h,PR_PIXEL); goto drawn; }
    sum=(int16_t)w.mode+1; { uint16_t n_=1; w.mode=low_word(w.mode,(uint16_t)(w.mode+n_)); } if(sum>=0) { w=consume(h,PR_PAIR); goto drawn; }
    sum=(int16_t)w.mode+1; { uint16_t n_=1; w.mode=low_word(w.mode,(uint16_t)(w.mode+n_)); } if(sum>=0) { w=consume(h,PR_BLOCK); goto drawn; }
    sum=(int16_t)w.mode+1; { uint16_t n_=1; w.mode=low_word(w.mode,(uint16_t)(w.mode+n_)); } if(sum>=0) { w=consume(h,PR_CIRCLE); goto drawn; }
    w.x=low_word(w.x,(uint16_t)(w.x)); return w;
drawn:
    w.x=1; return w;
rejected:
    w.x=0; longword(h,((uint8_t *)&native_game_image.projected_pair),0xffffffffu);
    return w;
}

/* C2ECE4: the upper Y clamp is shared with the complete projector. */
static ReadoutState finish_projected_y_result(ReadoutState w,const ReadoutHooks *h) {
    if((int16_t)w.y>=180) w.y=low_word(w.y,179);
    return finish_point_projection(w,h);
}
static ReadoutState scale_projected_y(ReadoutState w,const ReadoutHooks *h) {
    int32_t sum;
    { uint16_t n_=90; w.y=(uint32_t)((int32_t)(int16_t)w.y*(int16_t)n_); } divide(&w.y,(int16_t)w.value,PR_Y,h); sum=(int16_t)w.y+90; { uint16_t n_=90; w.y=low_word(w.y,(uint16_t)(w.y+n_)); }
    if(sum<0) { w.y=low_word(w.y,0); return finish_point_projection(w,h); }
    return finish_projected_y_result(w,h);
}
/* C2ECD2: the upper X clamp precedes Y scaling. */
static ReadoutState finish_projected_x_result(ReadoutState w,const ReadoutHooks *h) {
    if((int16_t)w.x>=320) w.x=low_word(w.x,319);
    return scale_projected_y(w,h);
}
/* C2EC90/94/9C/A4/A8 share C2ECAA. One actual child performs the drawing. */
ReadoutState project_and_plot_point_result(ReadoutState w,int selected_mode,const ReadoutHooks *h) {
    int32_t sum;
    if(selected_mode>=0) abort();   /* the size-dependent plot modes are not used */
    w.mode=(uint32_t)(selected_mode);
    if((int16_t)w.x>=(int16_t)w.value) goto rejected;
    if((int16_t)w.y>=(int16_t)w.value) goto rejected;
    w.shift=low_word(w.shift,(uint16_t)(w.x)); w.shift=low_word(w.shift,(uint16_t)(0u-w.shift)); if((int16_t)w.shift>=(int16_t)w.value) goto rejected;
    w.shift=low_word(w.shift,(uint16_t)(w.y)); w.shift=low_word(w.shift,(uint16_t)(0u-w.shift)); if((int16_t)w.shift>=(int16_t)w.value) goto rejected;

    if((int16_t)w.value<=0) { native_game_image.error_code = 27; w=consume(h,PR_FAULT); w.x=0; return w; }
    { uint16_t n_=160; w.x=(uint32_t)((int32_t)(int16_t)w.x*(int16_t)n_); } divide(&w.x,(int16_t)w.value,PR_X,h); sum=(int16_t)w.x+160; { uint16_t n_=160; w.x=low_word(w.x,(uint16_t)(w.x+n_)); }
    if(sum<0) { w.x=low_word(w.x,0); return scale_projected_y(w,h); }
    return finish_projected_x_result(w,h);
rejected:
    w.x=0; longword(h,((uint8_t *)&native_game_image.projected_pair),0xffffffffu);
    return w;
}

