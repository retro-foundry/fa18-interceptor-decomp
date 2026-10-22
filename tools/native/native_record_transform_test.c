/* Complete source-storage comparison through the actual record owner,
 * including live cache/input and frame/output aliases. */
#include "render/model.h"
#include "render/canvas.h"
#include "game/storage.h"
#include "game/globals.h"
#include "frame_layouts.h"
#include "game/records.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game/game_image.h"
#include "tool_memory.h"
int native_record_current_vertices(gaddr,gaddr);
int native_record_reference_vertices(gaddr,gaddr);
unsigned native_record_test_cached_records(void);
int native_record_test_poison(unsigned);
static NativeStorage storage,base,before,expected;
static unsigned random_value=0x40025060u;
static unsigned next(void){random_value^=random_value<<13;random_value^=random_value>>17;return random_value^=random_value<<5;}
static void configure(unsigned variant,unsigned repeat,gaddr *bound_out,gaddr *frame_out) {
 const unsigned lengths[]={4,12,20,42,58,64,127};const unsigned n=lengths[variant%7];
 const unsigned record_index=variant%16;const gaddr record=CONTROL_RECORDS+512*record_index;
 const gaddr bound=variant%29==0?record+0xa4-16:variant%13==0?WORKSPACES-10:0xc30000u;
 const gaddr frame=variant%17==0?WORKSPACES+0x90:NATIVE_SCENE_MODEL_FRAME;
 const int shifts[]={0,1,7,15,16,31,32,63,-1};const int shift=shifts[variant%9];
 native_game_image.page.c4.vars.script_record = (uint16_t)(512*record_index);GAME_REF(Shape_w0_w92_bA4, record)->w0 = variant%19==0?0:0x40;
 for(unsigned i=0;i<58*6;++i)wr_u8(GAME_ADDR(Shape_w0_w92_bA4, record, bA4) + i, (uint8_t)(repeat*71u+i));
 for(unsigned i=0;i<128*6;++i)wr_u8(GAME_ADDR(Vars_C4, Vars_C4_base, u8390.display_vertex_base_byte) + i, (uint8_t)(repeat*37u+i));
 for(unsigned i=0;i<9;++i) {
  const int value=i%4==0?256:((int)(variant+i)%17-8);
  wr_s16(GAME_ADDR(Shape_w0_w92_bA4, record, w92) + 2*i, (int16_t)((i%4==0?180:value)*64));
  wr_s16(GAME_ADDR(Matrix3, VIEW_ANGLE_MATRIX, m00) + 2*i, (int16_t)value);wr_s16(GAME_ADDR(Matrix3, CAMERA_MATRIX, m00) + 2*i, (int16_t)(value+(i%4==0?0:13)));
 }
 GAME_REF(Shape_b8_b9_wA, bound)->b8 = (uint8_t)n;GAME_REF(Shape_b8_b9_wA, bound)->b9 = (uint8_t)(variant%3?n-2:n);
 for(unsigned i=0;i<=n;++i)for(unsigned k=0;k<3;++k)
  wr_s16(GAME_ADDR(Shape_b8_b9_wA, bound, wA) + 6*i + 2*k, (int16_t)((int)(i*101u+k*137u+variant*43u)%6001-3000));
 GAME_REF(ConfigureFrame, (frame) - 136u)->l88 = (uint8_t)variant;GAME_REF(ConfigureFrame, (frame) - 136u)->l7F = (uint8_t)(variant&1);
 GAME_REF(ConfigureFrame, (frame) - 136u)->l62 = 0;GAME_REF(ConfigureFrame, (frame) - 136u)->l06 = 8;GAME_REF(ConfigureFrame, (frame) - 136u)->l08 = (int16_t)shift;
 for(unsigned k=0;k<3;++k)wr_s32(GAME_ADDR(ConfigureFrame, (frame) - 136u, l20) + 4*k, k==2?600:0);
 native_game_image.page.c4.vars.position_level = 123;native_game_image.page.c4.vars.shadow_offset_x = 17;native_game_image.page.c4.vars.shadow_offset_y = 23;native_game_image.page.c4.vars.shadow_offset_z = 31;
 native_game_image.page.c4.vars.selected_record = 0xffff;
 if(variant%17==0 && repeat==1)GAME_REF(Matrix3, VIEW_ANGLE_MATRIX)->m00 = (int16_t)(GAME_REF(Matrix3, VIEW_ANGLE_MATRIX)->m00+31);
 if(repeat==2)wr_s16(GAME_ADDR(Shape_b8_b9_wA, bound, wA) + 6*2, (int16_t)(rd_s16(GAME_ADDR(Shape_b8_b9_wA, bound, wA) + 6*2)+7));
 if(repeat==3)GAME_REF(ConfigureFrame, (frame) - 136u)->l20 = 91;
 if(variant%23==0){GAME_REF(ConfigureFrame, (frame) - 136u)->l62 = 3;GAME_REF(ConfigureFrame, (frame) - 136u)->l18 = -20000;}
 *bound_out=bound;*frame_out=frame;
}
int main(void) {
 setvbuf(stdout,NULL,_IONBF,0);native_storage_bind(&storage);native_canvas_bind(NULL);
 for(size_t i=0;i<sizeof base;++i)((uint8_t *)&base)[i]=(uint8_t)next();
 unsigned cases=0;
 for(unsigned variant=0;variant<128;++variant)for(unsigned repeat=0;repeat<4;++repeat) {
  storage=base;gaddr bound,frame;configure(variant,repeat,&bound,&frame);before=storage;
  const int want=native_record_reference_vertices(bound,frame);expected=storage;storage=before;
  const int got=native_record_current_vertices(bound,frame);
  if(got!=want || memcmp(&storage,&expected,sizeof storage)) {
   size_t at=0;while(at<sizeof storage&&((uint8_t *)&storage)[at]==((uint8_t *)&expected)[at])++at;
   printf("record mismatch variant=%u repeat=%u result=%d/%d byte=%lu\n",variant,repeat,got,want,(unsigned long)at);return 20;
  }
  ++cases;
 }
 if(!native_record_test_cached_records()){puts("no record cache admission");return 20;}
 /* A corrupted warm entry must be observable: this proves that the repeated
  * exact key really takes the cache path, instead of just recalculating. */
 storage=base;gaddr bound,frame;configure(1,1,&bound,&frame);before=storage;
 const int want=native_record_reference_vertices(bound,frame);expected=storage;storage=before;
 if(native_record_current_vertices(bound,frame)!=want || memcmp(&storage,&expected,sizeof storage))return 20;
 if(!native_record_test_poison(1))return 20;
 storage=before;
 if(native_record_current_vertices(bound,frame)!=want || !memcmp(&storage,&expected,sizeof storage)){
  puts("poisoned warm entry did not reject the reference");return 20;
 }
 (void)native_record_test_poison(1);
 printf("record exact cases=%u; cache admission and poisoned warm hit checked\n",cases);return 0;
}
