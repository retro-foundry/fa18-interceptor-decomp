/* Complete-storage preparation comparisons, including source aliases,
 * rebinding, count/shift changes and untouched scratch/projected suffixes. */
#include "render/polygon_clip.h"
#include "render/canvas.h"
#include "game/storage.h"
#include "game/globals.h"
#include "game/records.h"
#include "game/game_vars.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "game/game_image.h"
#include "tool_memory.h"
int native_clip_reference_draw_retained(uint16_t *);
int native_clip_current_draw_retained(uint16_t *);
unsigned native_clip_test_cached_entries(void);
int native_clip_test_poison(uint16_t *);
static NativeStorage storage,other,base,before,expected;
static unsigned random_value=0x04025060u,draw_calls;
static unsigned next(void){random_value^=random_value<<13;random_value^=random_value>>17;return random_value^=random_value<<5;}
void native_clip_fixture_draw_polygon(void){++draw_calls;}
static void configure(unsigned variant,unsigned repeat) {
 const unsigned n=variant%19;
 const unsigned shifts[]={0,1,2,16,31,32,63,65535};
 const int shift=variant<180?variant%3:(int)shifts[(variant/19)%8];
 GAME_REF(ClipInput, CLIP_INPUT)->u00.s00.shift = (uint16_t)shift;GAME_REF(ClipInput, CLIP_INPUT)->u00.s00.count = (uint16_t)n;
 for(unsigned i=0;i<n;++i) {
  int x=(i&1)?180:-180,y=(i&2)?170:-170,z=200;
  if(variant%7==0)x+=300;
  if(variant%7==1)x-=300;
  if(variant%7==2)y+=300;
  if(variant%7==3)y-=300;
  if(variant%7==4)z=-200;
  if(variant>=180){x=(variant&1)?-32768:32767;y=(variant&2)?-32768:0;z=(variant&4)?32767:0;}
  if(repeat==2 && i==0)x+=variant<180?13:0;
  wr_s16(GAME_ADDR(ClipInput, CLIP_INPUT, u00.s00.shift) + 4 + 6*i, (int16_t)x);wr_s16(GAME_ADDR(ClipInput, CLIP_INPUT, u00.s00.count) + 4 + 6*i, (int16_t)y);wr_s16(GAME_ADDR(ClipInput, CLIP_INPUT, u00.s00.shift) + 8 + 6*i, (int16_t)z);
 }
 native_game_image.page.c4.vars.list_count = (uint16_t)(repeat*437u);
}
int main(void) {
 setvbuf(stdout,NULL,_IONBF,0);native_storage_bind(&storage);native_canvas_bind(NULL);
 for(size_t i=0;i<sizeof base;++i)((uint8_t *)&base)[i]=(uint8_t)next();
 unsigned cases=0,aliases=0;
 for(unsigned variant=0;variant<360;++variant)for(unsigned repeat=0;repeat<4;++repeat) {
  storage=base;for(unsigned i=0;i<0x4000;++i)storage.source[0x4b000+i]=(uint8_t)(repeat*67u+i*29u);
  configure(variant,repeat);before=storage;
  uint16_t want_carry=(uint16_t)(repeat*1237u),got_carry=want_carry;
  uint16_t *wc=variant%5?&want_carry:NULL,*gc=variant%5?&got_carry:NULL;
  /* Aligned words alias input/output, projected vertices and stage/scratch
   * bytes. Use equal-valued host words for retained-word access. */
  const gaddr addresses[]={CLIP_INPUT,CLIP_INPUT+4,CLIP_OUTPUT,POLY_VERTICES,CLIP_FLAGS,CLIP_SCRATCH,CLIP_STATES+6};
  const int alias=variant<180 && variant%11==0;
  if(alias){wc=(uint16_t *)native_storage_span(&storage,addresses[(variant/11)%7],2);gc=wc;++aliases;}
  draw_calls=0;const int want=native_clip_reference_draw_retained(wc);const unsigned want_draws=draw_calls;expected=storage;storage=before;
  draw_calls=0;const int got=native_clip_current_draw_retained(gc);
  if(want!=got || want_draws!=draw_calls || (!alias&&want_carry!=got_carry) || memcmp(&storage,&expected,sizeof storage)) {
   size_t at=0;while(at<sizeof storage&&((uint8_t *)&storage)[at]==((uint8_t *)&expected)[at])++at;
   printf("clip mismatch variant=%u repeat=%u result=%d/%d byte=%lu carry=%u/%u\n",variant,repeat,got,want,(unsigned long)at,got_carry,want_carry);return 20;
  }
  /* Rebinding equal source bytes must preserve private-cache correctness. */
  other=before;native_storage_bind(&other);draw_calls=0;got_carry=(uint16_t)(repeat*1237u);
  if(alias)gc=(uint16_t *)native_storage_span(&other,addresses[(variant/11)%7],2);
  const int rebound=native_clip_current_draw_retained(gc);
  if(rebound!=want || draw_calls!=want_draws || memcmp(&other,&expected,sizeof other)){printf("clip rebind mismatch variant=%u repeat=%u\n",variant,repeat);return 20;}
  native_storage_bind(&storage);cases+=2;
 }
 if(!native_clip_test_cached_entries()){puts("no clip cache admission");return 20;}
 /* Prove actual warm reuse: a changed cached scratch word must disagree
  * with the uncached owner, while all input geometry stays unchanged. */
 storage=base;configure(3,0);before=storage;uint16_t want_carry=0x2940,got_carry=want_carry;
 const int want=native_clip_reference_draw_retained(&want_carry);expected=storage;storage=before;
 if(native_clip_current_draw_retained(&got_carry)!=want || memcmp(&storage,&expected,sizeof storage))return 20;
 if(!native_clip_test_poison(&got_carry))return 20;
 storage=before;got_carry=0x2940;
 if(native_clip_current_draw_retained(&got_carry)!=want || !memcmp(&storage,&expected,sizeof storage)){
  puts("poisoned warm clip entry did not reject the reference");return 20;
 }
 (void)native_clip_test_poison(&got_carry);
 printf("clip-prep exact pairs=%u aliases=%u; admission and poisoned warm hit checked\n",cases,aliases);return 0;
}
