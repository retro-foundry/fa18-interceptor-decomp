/* Compare the normal mutable-service scanner with geometry-stable replay.
 * Complete owner/storage bytes and every service checkpoint must agree. */
#include "render/widescreen.h"
#include "platform/cooperative.h"
#include "game/globals.h"
#include "assets/sha256.h"
#include "game/records.h"
#include "game/game_vars.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game/game_image.h"
#include "tool_memory.h"
static NativeWidescreen a,b;
static NativeStorage storage,before;
static char snapshots[32][65];static unsigned polls,checking,mutate,mutate_geometry;
static void observe(void *context) {
 NativeWidescreen *w=context;char hash[65];
 if(mutate)w->indices[(polls*811u)%64000u]^=0x92;
 if(mutate_geometry)w->scratch.edges[0].quotient^=0x184u;
 amiga_sha256_hex(w,sizeof *w,hash);
 if(polls>=32 || (checking && strcmp(hash,snapshots[polls]))) {puts("poll snapshot mismatch");abort();}
 if(!checking)memcpy(snapshots[polls],hash,65);
 ++polls;
}
static unsigned random_value=0x04002550;
static unsigned random32(void){random_value^=random_value<<13;random_value^=random_value>>17;return random_value^=random_value<<5;}
static void seed(void *p,size_t n){unsigned char *out=p;for(size_t i=0;i<n;++i)out[i]=(unsigned char)random32();}
static void prepare(unsigned mode,unsigned variant) {
 GAME_REF(ClipInput, CLIP_INPUT)->u00.s00.shift = variant%3;GAME_REF(ClipInput, CLIP_INPUT)->u00.s00.count = 4;
 const int16_t points[4][3]={{-100,-100,200},{100,-100,200},{100,100,200},{-100,100,200}};
 for(unsigned i=0;i<4;++i)for(unsigned k=0;k<3;++k)
  wr_s16(GAME_ADDR(ClipInput, CLIP_INPUT, u00.s00.shift) + 4 + 6*i + 2*k, points[i][k]+(k==2?(int)(variant/3):0));
 if(variant>=12) {
  static const int16_t shapes[][18]={
   {-300,-200,-100,300,-200,256,0,200,256},
   {-32768,-32768,1,32767,32767,1,16384,0,1},
   {-1,-1,-32768,32767,1,1,1,-32768,32767},
   {-100,-100,200,100,-100,200,0,0,200,100,100,200,-100,100,200,0,0,200},
   {-100,-100,-200,100,-100,-200,100,100,-200,-100,100,-200},
   {-100,-100,200,100,100,200,100,-100,200,-100,100,200},
   {0,0,200,1,0,200,0,1,200}
  };
  const unsigned counts[]={3,3,3,6,4,4,3};
  const unsigned shape=(variant-12)%7,count=counts[shape];
  GAME_REF(ClipInput, CLIP_INPUT)->u00.s00.shift = 0;GAME_REF(ClipInput, CLIP_INPUT)->u00.s00.count = count;
  for(unsigned k=0;k<3*count;++k)wr_s16(GAME_ADDR(ClipInput, CLIP_INPUT, u00.s00.shift) + 4 + 2*k, shapes[shape][k]);
 }
 native_game_image.page.c4.vars.u56E6.s56E6.u56E8.line_colour = mode%2?0xffff:mode;native_game_image.page.c4.vars.u5954.current_colour = mode*3;
 native_game_image.page.c4.vars.u56EA.s56EA.poly_mask_blit = mode==6;native_game_image.page.c4.vars.u56EA.s56EA.u56EA.poly_complement_word = mode==4?7:0;native_game_image.page.c4.vars.u56E6.s56E6.u56E6.s56E6.line_planes = mode==2?11:15;
}
int main(void){setvbuf(stdout,NULL,_IONBF,0);
 native_storage_bind(&storage);seed(&storage,sizeof storage);
 unsigned cases=0,total_polls=0;
 for(unsigned variant=0;variant<26;++variant)for(unsigned mode=0;mode<8;++mode) {
  seed(&a,sizeof a);a.width=320;a.raster_height=variant==9?160:200;a.raster_suppressed=0;
  memset(&a.atmosphere,0,sizeof a.atmosphere);a.target_indices=NULL;a.target_materials=NULL;
  b=a;prepare(mode,variant);before=storage;
  for(unsigned stable=0;stable<3;++stable) {
   /* Repeat the stable call to force a warm hit. Different old scratch makes
    * omitted prefix restores and overwritten suffixes observable even when
    * the previous reference already drew this same geometric key. */
   seed(&a.scratch,sizeof a.scratch);
   b=a;storage=before;checking=0;polls=0;mutate=mode&1;mutate_geometry=!stable && mode==2;
   native_cooperative_set(observe,&a);
   uint8_t *output=variant==25?storage.source+0x70000:a.indices;
   const int expected=mode<4?native_canvas_input(&a,output):mode<7?
    native_canvas_terrain_input(&a,output):native_canvas_terrain_input_prepared(&a,output);
   const unsigned reference_polls=polls;static NativeStorage after;after=storage;
   storage=before;checking=1;polls=0;
   if(stable)native_cooperative_set_geometry_stable(observe,&b);else native_cooperative_set(observe,&b);
   output=variant==25?storage.source+0x70000:b.indices;
   const int actual=mode<4?native_canvas_input(&b,output):mode<7?
    native_canvas_terrain_input(&b,output):native_canvas_terrain_input_prepared(&b,output);
   if(expected!=actual || polls!=reference_polls || memcmp(&a,&b,sizeof a) || memcmp(&storage,&after,sizeof storage)){
    printf("geometry mismatch variant=%u mode=%u stable=%u polls=%u/%u result=%d/%d\n",variant,mode,stable,polls,reference_polls,actual,expected);return 20;
   }
   total_polls+=polls;++cases;
  }
 }
 native_cooperative_set(NULL,NULL);printf("geometry exact cases=%u poll_snapshots=%u\n",cases,total_polls);return 0;
}
