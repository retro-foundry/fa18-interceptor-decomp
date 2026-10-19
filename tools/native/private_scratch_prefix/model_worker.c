#include "platform/runtime_memory.h"
#include "game/game_image.h"
#include "platform/amiga.h"
#include "render/canvas.h"
#include "render/widescreen.h"
#include "render/chunky.h"
#include "render/model.h"
#include "render/render_page.h"
#include "game/globals.h"
#include "assets/sha256.h"
#include "math/integer.h"
#include "frame_layouts.h"
#include "game/game_vars.h"
#include <stdio.h>
#include <string.h>
enum {BYTES=0x100000,WORDS=4096};
typedef struct {unsigned at,initial,final;} CaptureWord;
extern unsigned model_capture_active;
extern uint8_t *model_capture_base,model_capture_seen[262144];
extern CaptureWord words[WORDS];extern unsigned nwords,omit_at;
static NativeStorage before_storage,expected_storage,reconstructed;
static NativeChunky before_chunky,expected_chunky;
static NativeWidescreen before_canvas,expected_canvas;
int probe_control(unsigned,unsigned);
void model_capture_range_report(void);
void model_capture_begin(void);void model_capture_end(void);
static unsigned word(const uint8_t *p){return native_storage_load32(p);}
static int capture_check(void){
 reconstructed=before_storage;
 for(unsigned k=0;k<nwords;++k){CaptureWord *e=&words[k];if(e->initial!=native_storage_load32((uint8_t *)&before_storage+e->at)){printf("native capture late first touch at=%lx\n",(unsigned long)e->at);return 20;}native_storage_store32((uint8_t *)&reconstructed+e->at,e->final);}
 if(memcmp(&reconstructed,&expected_storage,BYTES)){unsigned at=0;while(at<BYTES && ((uint8_t *)&reconstructed)[at]==((uint8_t *)&expected_storage)[at])++at;printf("native capture missing changed source byte at=%lx\n",(unsigned long)at);return 20;}
 return 0;
}
static void setup(NativeFrontend *g,NativeChunky *o,NativeWidescreen *w,const uint8_t *ram,unsigned frame,unsigned page,unsigned retained,unsigned variant,unsigned which){
 memcpy(&g->storage,ram,BYTES);*o=before_chunky;*w=before_canvas;
 if(variant&4u)for(unsigned p=0;p<2;++p)for(unsigned at=0;at<64000;++at){o->pages[p][at]=(uint8_t)((at*13u+(at>>7)+p*7u+which*3u)&15u);o->materials[p][at]=(uint8_t)((at*5u+(at>>5)+p*3u+which)&15u);}
 if(variant&8u){uint8_t *s=(uint8_t *)&w->scratch;for(unsigned at=0;at<sizeof w->scratch;++at)s[at]=(uint8_t)(at*29u+which*17u+11u);}
 if(variant&2u)w->polygons=w->segments=w->points=0xffffffffu;
 if(variant&1u){native_game_image.page.c4.vars.draw_page = (uint16_t)(page^1u);select_draw_page();w->target_indices=o->pages[page^1u];w->target_materials=o->materials[page^1u];}
 if(variant&2u){GAME_REF(SetupFrame, (frame) - 52u)->l34 = 0xffffu;GAME_REF(SetupFrame, (frame) - 52u)->l32 = 0xffffu;native_game_image.page.c4.vars.list_count = 0xffffu;}
 native_model_retain_result((uint16_t)retained);
}

#include <stddef.h>
extern unsigned model_private_prefix[5];
static NativeCanvasScratch incoming_scratch,reconstructed_scratch;
static const unsigned private_offsets[5]={offsetof(NativeCanvasScratch,input),offsetof(NativeCanvasScratch,clipped),offsetof(NativeCanvasScratch,screen),offsetof(NativeCanvasScratch,intersections),offsetof(NativeCanvasScratch,edges)};
static const unsigned private_sizes[5]={sizeof ((NativeCanvasScratch *)0)->input,sizeof ((NativeCanvasScratch *)0)->clipped,sizeof ((NativeCanvasScratch *)0)->screen,sizeof ((NativeCanvasScratch *)0)->intersections,sizeof ((NativeCanvasScratch *)0)->edges};
static int private_prefix_check(NativeWidescreen *w,unsigned which,unsigned variant,int bad){
 reconstructed_scratch=incoming_scratch;unsigned total=0,omitted=5;
 if(bad)for(unsigned part=0;part<5;++part)if(model_private_prefix[part] && memcmp((uint8_t *)&incoming_scratch+private_offsets[part],(uint8_t *)&w->scratch+private_offsets[part],model_private_prefix[part])){omitted=part;break;}
 if(bad && omitted==5){puts("native private prefix negative has no changed array");return 20;}
 for(unsigned part=0;part<5;++part){unsigned bytes=model_private_prefix[part];if(bytes>private_sizes[part] || (bytes&3u))return 20;total+=bytes;if(part!=omitted)memcpy((uint8_t *)&reconstructed_scratch+private_offsets[part],(uint8_t *)&w->scratch+private_offsets[part],bytes);}
 if(memcmp(&reconstructed_scratch,&expected_canvas.scratch,sizeof reconstructed_scratch)){
  unsigned at=0;while(at<sizeof reconstructed_scratch && ((uint8_t *)&reconstructed_scratch)[at]==((uint8_t *)&expected_canvas.scratch)[at])++at;
  printf("native private prefix missing changed scratch byte case=%u variant=%u at=%u omitted=%u\n",which,variant,at,omitted);return 20;
 }
 printf("native-private-prefix case=%u variant=%u bytes=%u parts=%u,%u,%u,%u,%u complete-scratch-match\n",which,variant,total,model_private_prefix[0],model_private_prefix[1],model_private_prefix[2],model_private_prefix[3],model_private_prefix[4]);return 0;
}

int native_capture_case(NativeFrontend *g,NativeChunky *o,NativeWidescreen *w,const uint8_t *ram,const uint8_t *packet,unsigned bytes,unsigned frequency,unsigned which,int bad){
 if(bytes<128 || word(packet)!=0x4d525031u || word(packet+4)!=1)return 20;
 unsigned parameters=word(packet+8),frame=word(packet+12),retained=word(packet+44);int wanted=(int)word(packet+40);
 memcpy(&g->storage,ram,BYTES);native_storage_bind(&g->storage);model_capture_base=(uint8_t *)&g->storage;
 for(unsigned p=0;p<2;++p)for(unsigned c=0;c<4;++c)if(o->components[p][c]!=word(packet+64+4*(4*p+c)))return 20;
 memset(o->pages,4,sizeof o->pages);memset(o->materials,4,sizeof o->materials);memset(&w->scratch,0,sizeof w->scratch);
 o->presented=(int)word(packet+28);o->live=(int)word(packet+32);o->semantic_only=0;w->width=word(packet+20);w->raster_height=word(packet+24);w->raster_suppressed=w->atmosphere.active=0;
 unsigned page=native_game_image.page.c4.vars.draw_page;if(page>1)return 20;w->target_indices=o->pages[page];w->target_materials=o->materials[page];native_canvas_bind(w);before_chunky=*o;before_canvas=*w;
 for(unsigned variant=0;variant<16;++variant){
  setup(g,o,w,ram,frame,page,retained,variant,which);int ordinary=probe_control(parameters,frame);expected_storage=g->storage;expected_chunky=*o;expected_canvas=*w;unsigned expected_retained=native_model_retained_result();
  setup(g,o,w,ram,frame,page,retained,variant,which);before_storage=g->storage;incoming_scratch=w->scratch;model_capture_begin();int recorded=probe_control(parameters,frame);model_capture_end();
  if(recorded!=ordinary || ordinary!=wanted || native_model_retained_result()!=expected_retained || memcmp(&g->storage,&expected_storage,BYTES) || memcmp(o,&expected_chunky,sizeof *o) || memcmp(w,&expected_canvas,sizeof *w)){printf("native capture changed rendering case=%u variant=%u\n",which,variant);return 20;}
  if(private_prefix_check(w,which,variant,bad==1) || capture_check())return 20;
  printf("native-capture case=%u variant=%u words=%u complete-source-canvas-indexed-return-match\n",which,variant,nwords);
  if(bad==2){
   unsigned at=0;while(at<BYTES && ((uint8_t *)&before_storage)[at]==((uint8_t *)&expected_storage)[at])++at;if(at==BYTES)return 20;omit_at=at&~3u;
   setup(g,o,w,ram,frame,page,retained,variant,which);before_storage=g->storage;model_capture_begin();probe_control(parameters,frame);model_capture_end();return capture_check();
  }
 }
 for(unsigned round=0;round<4;++round){unsigned ticks=0,sum=0;
  for(unsigned n=0;n<16;++n){setup(g,o,w,ram,frame,page,retained,0,which);unsigned start=native_amiga_clock_now();if(round&1u)model_capture_begin();int got=probe_control(parameters,frame);if(round&1u)model_capture_end();ticks+=native_amiga_clock_now()-start;if(got!=wanted)return 20;sum+=(unsigned)got;}
  uint32_t rem;unsigned us=native_muldiv32(ticks,1000000u,frequency,&rem);char source[65],pixels[65];amiga_sha256_hex(&g->storage,BYTES,source);amiga_sha256_hex(o->pages,sizeof o->pages,pixels);
  printf("native-capture-time case=%u round=%u capture=%u count=16 us=%lu checksum=%u words=%u source=%s pixels=%s\n",which,round,round&1u,(unsigned long)us,sum,nwords,source,pixels);
 }
 model_capture_range_report();return 0;
}
