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
static gaddr indexed(gaddr base,uint32_t offset) { return base+sign_word(offset); }
static void word(const ReadoutHooks *h,gaddr a,uint16_t v) { GAME_WORD(a) = v; }
static void byte(const ReadoutHooks *h,gaddr a,uint8_t v) { GAME_BYTE(a) = v; }
static void longword(const ReadoutHooks *h,gaddr a,uint32_t v) { GAME_LONG(a) = v; }
static void add_word(const ReadoutHooks *h,gaddr a,uint16_t v) { uint16_t old=GAME_WORD(a); GAME_WORD(a) = (uint16_t)(old+v); }
#define W(f,id,v) do { w.f=low_word(w.f,(uint16_t)(v)); } while(0)
#define B(f,id,v) do { w.f=low_byte(w.f,(uint8_t)(v)); } while(0)
#define L(f,id,v) do { w.f=(uint32_t)(v); } while(0)
#define P(f,id,v) do { w.f=(gaddr)(v); } while(0)
#define AW(f,id,v) do { uint16_t n_=(uint16_t)(v); w.f=low_word(w.f,(uint16_t)(w.f+n_)); } while(0)
#define AL(f,id,v) do { uint32_t n_=(uint32_t)(v); w.f+=n_; } while(0)
#define SW(f,id,v) do { uint16_t n_=(uint16_t)(v); w.f=low_word(w.f,(uint16_t)(w.f-n_)); } while(0)
#define AND_W(f,id,v) do { w.f=low_word(w.f,(uint16_t)(w.f&(v))); } while(0)
#define OR_W(f,id,v) do { w.f=low_word(w.f,(uint16_t)(w.f|(v))); } while(0)
#define SWAP(f,id) do { w.f=swapped(w.f); } while(0)
#define EL(f,id) do { w.f=sign_word(w.f); } while(0)
#define ASW(f,id,n) do { unsigned n_=(unsigned)(n); w.f=low_word(w.f,asr_word(w.f,n_)); } while(0)
#define ALW(f,id,n) do { w.f=low_word(w.f,(uint16_t)(w.f<<(n))); } while(0)
#define LSL(f,id,n) do { w.f>>=(n); } while(0)
#define NEGW(f,id) do { w.f=low_word(w.f,(uint16_t)(0u-w.f)); } while(0)
#define MUL(f,id,v) do { uint16_t n_=(uint16_t)(v); w.f=(uint32_t)((int32_t)(int16_t)w.f*(int16_t)n_); } while(0)
#define CW(a,b) ((void)0)
#define CB(a,b) ((void)0)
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
    SW(x,PR_X,319); NEGW(x,PR_X); SW(y,PR_Y,179); NEGW(y,PR_Y); AW(y,PR_Y,1);
    CW(w.y,native_game_image.page.c4.vars.line_last_row); if((int16_t)w.y>((int16_t)native_game_image.page.c4.vars.line_last_row)) goto rejected;
    native_game_image.page.c4.vars.projected_pair = (uint16_t)w.x; native_game_image.page.c4.vars.projected_pair_02 = (uint16_t)w.y; /* MOVEM leaves flags. */
    ((void)0);
    if((int16_t)w.mode>=0) {
        W(value,PR_VALUE,48); ASW(value,PR_VALUE,w.mode);
    }
    /* Nonnegative modes select the original size-dependent block/pair/pixel. */
    if((int16_t)w.mode>=0) {
        gaddr frame; if(!h || !h->frame) abort(); frame=h->frame(h->context);
        FinishPointProjectionFrame *frame_ref = GAME_REF(FinishPointProjectionFrame, (frame) - 40u);
        CW(w.value,frame_ref->l28); if((int16_t)w.value>=((int16_t)frame_ref->l28)) { w=consume(h,PR_BLOCK); goto drawn; }
        W(value,PR_VALUE,80); ASW(value,PR_VALUE,w.mode); CW(w.value,frame_ref->l28);
        if((int16_t)w.value>=((int16_t)frame_ref->l28)) w=consume(h,PR_PAIR); else w=consume(h,PR_PIXEL);
        goto drawn;
    }
    sum=(int16_t)w.mode+1; AW(mode,PR_MODE,1); if(sum>=0) { w=consume(h,PR_PIXEL); goto drawn; }
    sum=(int16_t)w.mode+1; AW(mode,PR_MODE,1); if(sum>=0) { w=consume(h,PR_PAIR); goto drawn; }
    sum=(int16_t)w.mode+1; AW(mode,PR_MODE,1); if(sum>=0) { w=consume(h,PR_BLOCK); goto drawn; }
    sum=(int16_t)w.mode+1; AW(mode,PR_MODE,1); if(sum>=0) { w=consume(h,PR_CIRCLE); goto drawn; }
    W(x,PR_X,w.x); return w;
drawn:
    L(x,PR_X,1); return w;
rejected:
    L(x,PR_X,0); longword(h,0xc45958u,0xffffffffu);
    return w;
}

/* C2ECE4: the upper Y clamp is shared with the complete projector. */
static ReadoutState finish_projected_y_result(ReadoutState w,const ReadoutHooks *h) {
    CW(w.y,180); if((int16_t)w.y>=180) W(y,PR_Y,179);
    return finish_point_projection(w,h);
}
static ReadoutState scale_projected_y(ReadoutState w,const ReadoutHooks *h) {
    int32_t sum;
    MUL(y,PR_Y,90); divide(&w.y,(int16_t)w.value,PR_Y,h); sum=(int16_t)w.y+90; AW(y,PR_Y,90);
    if(sum<0) { W(y,PR_Y,0); return finish_point_projection(w,h); }
    return finish_projected_y_result(w,h);
}
/* C2ECD2: the upper X clamp precedes Y scaling. */
static ReadoutState finish_projected_x_result(ReadoutState w,const ReadoutHooks *h) {
    CW(w.x,320); if((int16_t)w.x>=320) W(x,PR_X,319);
    return scale_projected_y(w,h);
}
/* C2EC90/94/9C/A4/A8 share C2ECAA. One actual child performs the drawing. */
ReadoutState project_and_plot_point_result(ReadoutState w,int selected_mode,const ReadoutHooks *h) {
    int32_t sum;
    if(selected_mode==1) W(mode,PR_MODE,((uint16_t)native_game_image.page.c4.vars.bound_shift));
    else L(mode,PR_MODE,selected_mode);
    CW(w.x,w.value); if((int16_t)w.x>=(int16_t)w.value) goto rejected;
    CW(w.y,w.value); if((int16_t)w.y>=(int16_t)w.value) goto rejected;
    W(shift,PR_SHIFT,w.x); NEGW(shift,PR_SHIFT); CW(w.shift,w.value); if((int16_t)w.shift>=(int16_t)w.value) goto rejected;
    W(shift,PR_SHIFT,w.y); NEGW(shift,PR_SHIFT); CW(w.shift,w.value); if((int16_t)w.shift>=(int16_t)w.value) goto rejected;

    if((int16_t)w.value<=0) { word(h,0xc4599eu,27); w=consume(h,PR_FAULT); L(x,PR_X,0); return w; }
    MUL(x,PR_X,160); divide(&w.x,(int16_t)w.value,PR_X,h); sum=(int16_t)w.x+160; AW(x,PR_X,160);
    if(sum<0) { W(x,PR_X,0); return scale_projected_y(w,h); }
    return finish_projected_x_result(w,h);
rejected:
    L(x,PR_X,0); longword(h,0xc45958u,0xffffffffu);
    return w;
}

