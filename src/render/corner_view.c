#include "math/integer.h"
/* Complete corner and view-record construction; original owners in corner_view_source_scope.json. */
#include "render/corner_view.h"
#include "render/projection.h"
#include "render/plot.h"
#include "game/globals.h"
#include "render/render_line.h"
#include "game/records.h"
#include "game/shapes.h"
#include "render/frame_layouts.h"
#include "game/game_vars.h"
#ifdef FA18_NATIVE
#include "render/canvas.h"
#include "render/chunky.h"
#endif
#include <stdlib.h>
#include "game/game_image.h"
static CornerViewState restored(const CornerViewHooks *h) {if(h&&h->restored)return h->restored(h->context);abort();}
static CornerViewState consume(const CornerViewHooks *h,enum CornerViewChild c) {if(h&&h->consume)return h->consume(h->context,c);abort();}
static uint32_t low_word(uint32_t old,uint16_t n) {return (old&0xffff0000u)|n;}
#define S(v) ((int16_t)(v))
#define W(f,id,v) do {w.f=low_word(w.f,(uint16_t)(v));}while(0)
#define L(f,id,v) do {w.f=(uint32_t)(v);}while(0)
#define P(f,id,v) do {w.f=(gaddr)(v);}while(0)
#define AW(f,id,v) do {uint16_t n_=(uint16_t)(v);w.f=low_word(w.f,(uint16_t)(w.f+n_));}while(0)
#define SW(f,id,v) do {uint16_t n_=(uint16_t)(v);w.f=low_word(w.f,(uint16_t)(w.f-n_));}while(0)
#define NEG(f,id) do {w.f=low_word(w.f,(uint16_t)(0u-w.f));}while(0)
#define MUL(f,id,v) do {uint16_t n_=(uint16_t)(v);w.f=(uint32_t)((int32_t)S(w.f)*(int16_t)n_);}while(0)
#define CW(src,dst) ((void)0)
#define TW(v) ((void)0)
static void word(const CornerViewHooks *h,gaddr a,uint16_t v) {GAME_WORD(a) = v;}
static void longword(const CornerViewHooks *h,gaddr a,uint32_t v) {GAME_LONG(a) = v;}
static CornerViewState save(CornerViewState w,const CornerViewHooks *h,uint16_t mask) {return restored(h);}
static CornerViewState restore(CornerViewState w,const CornerViewHooks *h,uint16_t mask) {(void)w;return restored(h);}
static CornerViewState load_words(CornerViewState w,const CornerViewHooks *h,gaddr at,uint16_t mask) {(void)w;return restored(h);}
static void store_words(const CornerViewHooks *h,gaddr at,uint16_t mask) {}
static void divide(uint32_t *v,enum CornerViewField f,const CornerViewHooks *h,int16_t divisor) {
 if(divisor) *v=native_divs_word((int32_t)*v,divisor);

}
static void set_word(uint32_t *v,enum CornerViewField f,const CornerViewHooks *h,uint16_t n) {*v=low_word(*v,n);}
static void subtract(uint32_t *v,enum CornerViewField f,const CornerViewHooks *h,uint16_t n) {*v=low_word(*v,(uint16_t)(*v-n));}
static void swap(uint32_t *v,enum CornerViewField f,const CornerViewHooks *h) {*v=(*v<<16)|(*v>>16);}
static void multiply(uint32_t *v,enum CornerViewField f,const CornerViewHooks *h,uint16_t n) {*v=(uint32_t)((int32_t)S(*v)*(int16_t)n);}

#define AL(f,id,v) do {uint32_t n_=(uint32_t)(v);int sum_=native_add_sign32((int32_t)w.f,(int32_t)n_);w.f+=n_;w.less=sum_<0;}while(0)
#define ASL(f,id,n) do {w.f=low_word(w.f,(uint16_t)(w.f<<(n)));}while(0)
#define ASR(f,id,n) do {unsigned n_=(n)&63u;w.f=n_<32?(uint32_t)((int32_t)w.f>>n_):((int32_t)w.f<0?0xffffffffu:0);}while(0)
#define EXT(f,id) do {w.f=(uint32_t)(int32_t)S(w.f);}while(0)
#define NL(f,id) do {w.f=0u-w.f;}while(0)
static void byte(const CornerViewHooks *h,gaddr at,uint8_t v) {GAME_BYTE(at) = v;}
static CornerViewState load_post(CornerViewState w,const CornerViewHooks *h,uint16_t mask) {
 if(h && h->restored){return restored(h);}
 uint32_t *values[]={&w.first_x,&w.first_y,&w.depth,&w.x,&w.y,&w.z,&w.scratch,&w.selector};
 for(unsigned i=0;i<8;++i) if(mask&(1u<<i)){*values[i]=(uint32_t)(int32_t)((int16_t)GAME_WORD(w.cursor));w.cursor+=2;}
 return w;
}
static CornerViewState stack_words(CornerViewState w,const CornerViewHooks *h,uint16_t mask,int restore_words) {(void)w;return restored(h);}
static void bit_zero(const CornerViewHooks *h,uint32_t v) {}
static void memory_add(const CornerViewHooks *h,gaddr at) {uint16_t old=GAME_WORD(at);GAME_WORD(at) = (uint16_t)(old+1);}

static void screen_coordinate(uint32_t *v,enum CornerViewField f,const CornerViewHooks *h,int16_t depth,unsigned span) {
 int sum;unsigned carry;multiply(v,f,h,(uint16_t)span);divide(v,f,h,depth);carry=*v&1u;
 *v=low_word(*v,(uint16_t)(S(*v)>>1));
 if(carry){*v=low_word(*v,(uint16_t)(*v+1));}
 sum=S(*v)+(int)(span/2);*v=low_word(*v,(uint16_t)(*v+span/2));
 if(sum<0)set_word(v,f,h,0);
 else {CW(span,*v);if(S(*v)>=(int)span)set_word(v,f,h,(uint16_t)(span-1));}
}

/* C2CE82: retain all three exact row-product/sum orders and depth write. */
CornerViewState corner_rotate_view(CornerViewState w,const CornerViewHooks *h) {
 P(cursor,CV_CURSOR,0xc45bd8);w=load_post(w,h,7);
 MUL(first_x,CV_FIRST_X,w.x);MUL(first_y,CV_FIRST_Y,w.y);MUL(depth,CV_DEPTH,w.z);
 AL(first_x,CV_FIRST_X,w.first_y);AL(first_x,CV_FIRST_X,w.depth);ASR(first_x,CV_FIRST_X,8);W(scratch,CV_SCRATCH,w.first_x);
 w=load_post(w,h,7);MUL(first_x,CV_FIRST_X,w.x);MUL(first_y,CV_FIRST_Y,w.y);MUL(depth,CV_DEPTH,w.z);
 AL(depth,CV_DEPTH,w.first_x);AL(depth,CV_DEPTH,w.first_y);ASR(depth,CV_DEPTH,8);
 MUL(x,CV_X,GAME_WORD(w.cursor));P(cursor,CV_CURSOR,w.cursor+2);
 MUL(y,CV_Y,GAME_WORD(w.cursor));P(cursor,CV_CURSOR,w.cursor+2);
 MUL(z,CV_Z,GAME_WORD(w.cursor));P(cursor,CV_CURSOR,w.cursor+2);
 AL(z,CV_Z,w.x);AL(z,CV_Z,w.y);ASR(z,CV_Z,8);word(h,0xc45ab6,(uint16_t)w.z);
 return w;
}

/* Shared record-position construction at C2CCBA and C2CDA6. */
/* $C2CCD0: a record's position as the three words the corner view rotates. Each of x and z is the cell
 * offset from the grid origin as a 2.14 fraction (the low word only, sign-extended) plus the record's
 * fraction and the projection origin; y is the height with the position bias. */
static CornerViewState record_position(CornerViewState w,const CornerViewHooks *h) {
 const ControlRecord *r=GAME_REF(ControlRecord,w.workspaces);
 const uint16_t projection_x=native_game_image.page.c4.vars.projection_words,projection_z=native_game_image.page.c4.vars.projection_words_04;
 const int32_t bias=(int32_t)native_game_image.page.c4.vars.u5A66.position_bias,height=(int32_t)r->u04.f04l;
 int32_t fraction_x=(int32_t)r->u00.f00l>>8,fraction_z=(int32_t)GAME_LONG(w.workspaces+8)>>8;
 uint32_t x=(uint32_t)(int32_t)(int16_t)(uint16_t)((uint16_t)(r->u30.s30.view_c-native_game_image.page.c4.vars.grid_origin_x)<<14);
 uint32_t z=(uint32_t)(int32_t)(int16_t)(uint16_t)((uint16_t)(r->u30.s30.view_d-native_game_image.page.c4.vars.grid_origin_z)<<14);
 (void)h;
 w.x=(x&0xffff0000u)|(uint16_t)(x+(uint16_t)fraction_x+projection_x);
 w.z=(z&0xffff0000u)|(uint16_t)(z+(uint16_t)fraction_z+projection_z);
 w.less=native_add_sign32(height,bias)<0;
 w.y=(uint32_t)((int32_t)((uint32_t)height+(uint32_t)bias)>>8);
 return w;
}
void draw_control_record(int16_t index,enum ControlRecordDrawing drawing) {
 CornerViewState w={0};w.workspaces=0xc45c72u+(gaddr)(int32_t)(int16_t)((uint16_t)index<<6);
 native_game_image.page.c4.vars.u5954.current_colour = drawing==CONTROL_RECORD_LAYERS?13:9;
 if(drawing==CONTROL_RECORD_LAYERS && GAME_REF(Shape_l0_l4_l8_and_4_more_af48e0, w.workspaces)->w28<=58) {
  /* C2CD4C -> C2D082: one kind-0 layer; the original caller sets no shift. */
  int16_t cx=(int16_t)((uint16_t)(GAME_REF(ControlRecord, w.workspaces)->u30.s30.view_c-native_game_image.page.c4.vars.grid_origin_x)<<14);
  int16_t cz=(int16_t)((uint16_t)(GAME_REF(ControlRecord, w.workspaces)->u30.s30.view_d-native_game_image.page.c4.vars.grid_origin_z)<<14);
  uint32_t x=(uint32_t)(((int32_t)GAME_REF(ControlRecord, w.workspaces)->u00.f00l)>>8)+(uint32_t)(int32_t)cx;
  uint32_t y=(uint32_t)(((int32_t)GAME_REF(ControlRecord, w.workspaces)->u04.f04l)>>8)+((uint32_t)native_game_image.page.c4.vars.projection_y);
  uint32_t z=(uint32_t)(((int32_t)GAME_REF(Shape_l0_l4_l8_and_4_more_af48e0, w.workspaces)->l8)>>8)+(uint32_t)(int32_t)cz;
  native_game_image.page.c4.vars.u56E6.s56E6.u56E6.line_style_word = 15;native_game_image.page.c4.vars.u56E6.s56E6.u56E8.line_colour = 0xffff;native_game_image.page.c4.vars.u56EA.poly_complement = 0;
  int32_t height=(int32_t)y;if(height<0) height=(int32_t)(0u-y);
  if(height>0x8000) return;
  int16_t scale=(int16_t)(58-GAME_REF(Shape_l0_l4_l8_and_4_more_af48e0, w.workspaces)->w28);if(scale>12) scale=12;
  draw_shape((int16_t)(x+(uint32_t)(int32_t)((int16_t)native_game_image.page.c4.vars.projection_words)),(int16_t)y,
             (int16_t)(z+(uint32_t)(int32_t)((int16_t)native_game_image.page.c4.vars.projection_words_04)),(uint16_t)scale,0,0,0);
  return;
 }
 w=record_position(w,NULL);
 if(drawing==CONTROL_RECORD_PAIRS) {
  /* C2CD94: three original template pairs, transformed with C2CE82. */
  const int16_t origin[3]={(int16_t)w.x,(int16_t)w.y,(int16_t)w.z};
  uint8_t *stream = GAME_IMAGE_AT(0xc2ce5eu);
  native_game_image.page.c4.vars.u56E6.s56E6.u56E6.line_style_word = 15;native_game_image.page.c4.vars.u56E6.s56E6.u56E8.line_colour = 0xffff;native_game_image.page.c4.vars.u56EA.poly_complement = 0;
  for(unsigned pair=0;pair<3;++pair) {
   for(unsigned point=0;point<2;++point) {
    w.x=(uint16_t)(((uint16_t)((Shape_w0_w2_w4 *)stream)->w0)+origin[0]);w.y=(uint16_t)(((uint16_t)((Shape_w0_w2_w4 *)stream)->w2)+origin[1]);
    w.z=(uint16_t)(((uint16_t)((Shape_w0_w2_w4 *)stream)->w4)+origin[2]);stream+=6;
    w=corner_rotate_view(w,NULL);
    wr_u16(GAME_ADDR(Vars_C4, Vars_C4_base, segment_points) + 6*point, (uint16_t)w.scratch);
    wr_u16(GAME_ADDR(Vars_C4, Vars_C4_base, segment_points_02) + 6*point, (uint16_t)w.depth);wr_u16(GAME_ADDR(Vars_C4, Vars_C4_base, segment_points_04) + 6*point, (uint16_t)w.z);
   }
   draw_projected_segment();
  }
  return;
 }
 w=corner_rotate_view(w,NULL);
#ifdef FA18_NATIVE
 struct NativeWidescreen *canvas=native_canvas_current();
 if(canvas) {
  if(project_view_point((int16_t)w.scratch,(int16_t)w.depth,(int16_t)w.z))
   native_canvas_plot(native_game_image.projected_pair.value.u00.s00.x,native_game_image.projected_pair.value.u00.s00.y,0,1);
  /* C2CD14/C2CD1E consume original visibility and the original plane-word
   * address. Extra host visibility must not change that control-record tail. */
  native_canvas_bind(NULL);
 }
#endif
 const int visible=project_view_point((int16_t)w.scratch,(int16_t)w.depth,(int16_t)w.z);
 gaddr destination=w.workspaces;
 if(visible) destination=plot_pixel(native_game_image.projected_pair.value.u00.s00.x,native_game_image.projected_pair.value.u00.s00.y);
 /* C2ECA8's point child returns its final plane word in the address used
  * by C2CD14/C2CD1E. On rejection it retains the control record instead. */
 const gaddr tail=destination+38;
#ifdef FA18_NATIVE
 uint32_t bits;
 /* A visible point leaves A0 in the screen, so this original tail can
  * read and clear a plane bit. Indexed pages own that access too. */
 const uint16_t value=native_chunky_read(tail,2,&bits)?(uint16_t)bits:GAME_WORD(tail);
 if(!visible || (value&0x202u)) {
  if(!native_chunky_span(tail,0x200u,0,2)) GAME_WORD(tail) = value&0xfdffu;
 }
#else
 if(!visible || (GAME_WORD(tail)&0x202u)) GAME_WORD(tail) = GAME_WORD(tail)&0xfdffu;
#endif
#ifdef FA18_NATIVE
 native_canvas_bind(canvas);
#endif
}

static void unsigned_divide(uint32_t *v,enum CornerViewField f,const CornerViewHooks *h,uint16_t divisor) {
 if(divisor)*v=native_divu_word(*v,divisor);
}
static void or_frame_word(const CornerViewHooks *h,gaddr at,uint16_t value) {word(h,at,GAME_WORD(at)|value);}
