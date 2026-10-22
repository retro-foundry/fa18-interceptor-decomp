/* Compare actual checked frame views with the ordinary scalar owner.
 * Every callback can rebind storage; preserve both owners and checkpoints. */
#include "world/grid_projection_packet.h"
#include "game/globals.h"
#include "game/storage.h"
#include "render/canvas.h"
#include "game/records.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "game/game_image.h"
#include "tool_memory.h"
void native_grid_frame_reference(gaddr,const GridProjectionHooks *);void native_grid_frame_current(gaddr,const GridProjectionHooks *);
#ifndef GRID_CASES
#define GRID_CASES 96
#endif
static NativeStorage storage[2],base[2],expected[2];
static uint8_t trace[64][768],expected_trace[64][768];
static unsigned events,expected_events,owner,variant;
static gaddr current_frame;
static int frame_valid(void){return current_frame>=0x80u && current_frame<=0x80000u || current_frame>=0xc00080u && current_frame<=0xc80000u;}
static void callback(unsigned kind) {
 if(events>=64)abort();
 uint8_t *row=trace[events++];memset(row,0,768);row[0]=(uint8_t)kind;row[1]=(uint8_t)owner;
 for(unsigned s=0;s<2;++s) {
  if(frame_valid())memcpy(row+2+384*s,native_storage_span(&storage[s],current_frame-0x80,128),128);
  memcpy(row+130+384*s,native_storage_span(&storage[s],CLIP_INPUT,128),128);
  memcpy(row+258+384*s,native_storage_span(&storage[s],POLY_VERTICES,126),126);
 }
 if(variant%7==kind || variant%7==6)owner^=1u;
 native_storage_bind(&storage[owner]);
 if(frame_valid())GAME_REF(Shape_ln28_wn22_ln14_ln10_lnC, (current_frame) - 40u)->wn22 = (uint16_t)(kind+variant*37u+events);
 native_game_image.page.c4.vars.u5954.current_colour = (uint16_t)(variant&15u);
}
static void gate(void *c,uint8_t m,int32_t t,int32_t d){(void)c;(void)m;(void)t;(void)d;callback(0);}
static void setup(void *c,const GridProjectionSetup *s){(void)c;(void)s;callback(1);}
static void record(void *c,const GridProjectionSetup *s,const GridProjectionRecord *r){(void)c;(void)s;(void)r;callback(2);}
static void point(void *c,const GridProjectionSetup *s,const GridProjectionRecord *r,const GridProjectionPoint *p){(void)c;(void)s;(void)r;(void)p;callback(3);}
static void triangle(void *c){(void)c;callback(4);}
static void pixel(void *c,int16_t x,int16_t y,int a){(void)c;(void)x;(void)y;(void)a;callback(5);}
static void prepare_grid(unsigned v) {
 static const gaddr frames[]={0x4200,0x4201,0x80000,0xc32000,0x3200,0x4f20,0x4400,0x1234};
 current_frame=frames[v%8];if(v%13==0)current_frame=0;
 for(unsigned s=0;s<2;++s) {
  native_storage_bind(&base[s]);memset(base[s].buffers,(int)(v*19u+s*37u),sizeof base[s].buffers);memset(base[s].source,0,sizeof base[s].source);
  native_game_image.page.c4.vars.attitude_band = 0;native_game_image.page.c4.vars.projection_y = v%13==0?-10000:-80;native_game_image.page.c4.vars.line_last_row = 179;
  GAME_REF(Point3, PROJECTION_WORDS)->u00.s00.x = 0;GAME_REF(Point3, PROJECTION_WORDS)->z = 0;
  for(unsigned i=0;i<9;++i)wr_s16(GAME_ADDR(Matrix3, VIEW_ANGLE_MATRIX, m00) + 2*i, (int16_t)(i==0||i==5?256:i==7?-256:0));
  const gaddr tables[]={0xc28124,0xc28368,0xc2854c};
  for(unsigned t=0;t<3;++t) {
   GAME_REF(Shape_w0_w2_w4_w6_w8, tables[t])->w0 = (uint16_t)(v%11==0?0:3);GAME_REF(Shape_w0_w2_w4_w6_w8, tables[t])->w2 = 127;
   for(unsigned i=0;i<3;++i) {wr_s16(GAME_ADDR(Shape_w0_w2_w4_w6_w8, tables[t], w4) + 6*i, (int16_t)(16*(int)i+s));wr_s16(GAME_ADDR(Shape_w0_w2_w4_w6_w8, tables[t], w6) + 6*i, (int16_t)(16*(int)i));wr_s16(GAME_ADDR(Shape_w0_w2_w4_w6_w8, tables[t], w8) + 6*i, (int16_t)(i==1?1:i==0?-12:v%9==0?-40:-16));}
  }
  for(unsigned i=0;i<54;++i)wr_s16(GAME_ADDR(Vars_C2, Vars_C2_base, var_C286D0) + 2*i, (int16_t)((int)(i%6)*24-60));
  if(frame_valid()){GAME_REF(Shape_ln28_wn22_ln14_ln10_lnC, (current_frame) - 40u)->ln28 = 0xc286dc;GAME_REF(Shape_ln28_wn22_ln14_ln10_lnC, (current_frame) - 40u)->lnC = 0xc286dc;GAME_REF(Shape_ln28_wn22_ln14_ln10_lnC, (current_frame) - 40u)->ln10 = 0xc286dc+24;GAME_REF(Shape_ln28_wn22_ln14_ln10_lnC, (current_frame) - 40u)->ln14 = 0xc286dc+48;}
 }
}
static int compare_grid(unsigned v) {
 variant=v;prepare_grid(v);memcpy(storage,base,sizeof base);owner=events=0;native_storage_bind(&storage[0]);
 const GridProjectionHooks hooks={NULL,gate,setup,record,point,triangle,pixel};native_grid_frame_reference(current_frame,&hooks);
 memcpy(expected,storage,sizeof storage);expected_events=events;memcpy(expected_trace,trace,sizeof trace);const unsigned want_owner=owner;
 memcpy(storage,base,sizeof base);owner=events=0;memset(trace,0,sizeof trace);native_storage_bind(&storage[0]);native_grid_frame_current(current_frame,&hooks);
 if(owner!=want_owner || events!=expected_events || memcmp(trace,expected_trace,events*sizeof trace[0]) || memcmp(storage,expected,sizeof storage)){
  printf("grid frame mismatch variant=%u events=%u/%u owner=%u/%u\n",v,events,expected_events,owner,want_owner);return 20;
 }
 return 0;
}
int main(void) {
 setvbuf(stdout,NULL,_IONBF,0);native_canvas_bind(NULL);
 for(unsigned v=0;v<GRID_CASES;++v)if(compare_grid(v))return 20;
 printf("grid frame views cases=%u; complete dual storage, callback snapshots and rebinding passed\n",GRID_CASES);return 0;
}
