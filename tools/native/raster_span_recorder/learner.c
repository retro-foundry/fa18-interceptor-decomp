#include "learner.h"
#include <string.h>
unsigned lr_compose(unsigned a,unsigned b) {
 unsigned ak=a&15u,af=(a>>4)&15u,bk=b&15u,bf=(b>>4)&15u;
 unsigned keep=ak&bk,flip=(af&bk)^bf,cross=(a&256u) && (bk&4u);
 if(b&256u){keep&=~4u;flip=(flip&~4u)|((((af>>1)&4u)^bf)&4u);cross=(ak&8u)!=0;}
 return keep|(flip<<4)|(cross?256u:0u);
}

void lr_begin(LrRecorder *r){r->count=r->peak=r->failed=r->calls=0;}
int lr_span(LrRecorder *r,unsigned plane,unsigned at,unsigned count,unsigned op){
 if(r->failed)return 0;
 if(plane>1 || at>LR_PIXELS || count>LR_PIXELS-at || op>=512 || ((op&256u)&&(op&4u))){r->failed=1;return 0;}
 ++r->calls;if(!count || op==15)return 1;
 if(r->count){LrRun *last=&r->runs[r->count-1];if(last->plane==plane && last->operation==op && last->at+last->count==at){last->count=(uint16_t)(last->count+count);return 1;}}
 if(r->count==LR_NODES){r->failed=1;return 0;}
 r->runs[r->count++]=(LrRun){(uint16_t)at,(uint16_t)count,(uint16_t)op,(uint16_t)plane};r->peak=r->count;return 1;
}
int lr_finish(LrRecorder *r,LrRun *out,unsigned capacity,unsigned *count){
 *count=0;if(r->failed || r->count>capacity)return 0;
 memcpy(out,r->runs,r->count*sizeof *out);*count=r->count;return 1;
}
#if defined(FA18_AMIGA) && defined(__m68k__)
#include "render/canvas_span.h"
#endif
void lr_apply(const LrRun *runs,unsigned count,uint8_t *pixels,uint8_t *materials){
 for(unsigned k=0;k<count;++k){LrRun run=runs[k];uint8_t *p=(run.plane?materials:pixels)+run.at;unsigned op=run.operation,n=run.count;
#if defined(FA18_AMIGA) && defined(__m68k__)
  const uint32_t keep=native_canvas_byte_lanes(op&15u),flip=native_canvas_byte_lanes((op>>4)&15u);
  if(!(op&271u)){native_canvas_fill_span(p,n,flip);continue;}
  if(!(op&256u)){native_canvas_map_span(p,n,keep,flip,0);continue;}
  while(n && ((uintptr_t)p&3u)){*p=(uint8_t)((*p&keep)^flip^((*p&8u)>>1));++p;--n;}
  while(n>=4){uint32_t old=native_canvas_span_load(p);native_canvas_span_store(p,(old&keep)^flip^((old&0x08080808u)>>1));p+=4;n-=4;}
  while(n--){*p=(uint8_t)((*p&keep)^flip^((*p&8u)>>1));++p;}
#else
  if(!(op&271u)){memset(p,(op>>4)&15u,n);continue;}
  while(n--){*p=(uint8_t)((*p&(op&15u))^((op>>4)&15u)^((op&256u)?((*p&8u)>>1):0));++p;}
#endif
 }
}
