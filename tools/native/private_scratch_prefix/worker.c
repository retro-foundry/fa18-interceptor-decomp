#include "platform/runtime_memory.h"
#include "platform/amiga.h"
#include "render/canvas.h"
#include "game/storage.h"
#include "math/integer.h"
#include <stddef.h>
#include <stdio.h>
#include <string.h>
enum {BYTES=sizeof(NativeCanvasScratch),PARTS=5};
static const unsigned offsets[PARTS]={offsetof(NativeCanvasScratch,input),offsetof(NativeCanvasScratch,clipped),offsetof(NativeCanvasScratch,screen),offsetof(NativeCanvasScratch,intersections),offsetof(NativeCanvasScratch,edges)};
static const unsigned sizes[PARTS]={sizeof ((NativeCanvasScratch *)0)->input,sizeof ((NativeCanvasScratch *)0)->clipped,sizeof ((NativeCanvasScratch *)0)->screen,sizeof ((NativeCanvasScratch *)0)->intersections,sizeof ((NativeCanvasScratch *)0)->edges};
static uint8_t packet[76+3*BYTES],initial[BYTES],final[BYTES],current[BYTES+32],saved_initial[BYTES],saved_final[BYTES],covered[BYTES];
static unsigned prefix[PARTS],total,gaps;
static int equal_words(const uint8_t *a,const uint8_t *b){
 for(unsigned part=0;part<PARTS;++part){const uint8_t *x=a+offsets[part],*y=b+offsets[part];for(unsigned n=0;n<prefix[part];n+=4)if(native_storage_load32(x+n)!=native_storage_load32(y+n))return 0;}return 1;
}
static int equal_runtime(const uint8_t *a,const uint8_t *b){for(unsigned part=0;part<PARTS;++part)if(memcmp(a+offsets[part],b+offsets[part],prefix[part]))return 0;return 1;}
static void copy_prefix(uint8_t *out,const uint8_t *in){for(unsigned part=0;part<PARTS;++part)if(prefix[part])amiga_runtime_copy(out+offsets[part],in+offsets[part],prefix[part]);}
static int load(void){
 FILE *f=fopen("FA18PROF:prefix.bin","rb");if(!f)return 0;size_t n=fread(packet,1,sizeof packet,f);int extra=fgetc(f);fclose(f);
 if(n!=sizeof packet || extra!=EOF || native_storage_load32(packet)!=0x50524631u || native_storage_load32(packet+4)!=1 || native_storage_load32(packet+8)!=BYTES || native_storage_load32(packet+12)!=PARTS)return 0;
 for(unsigned part=0;part<PARTS;++part){const uint8_t *p=packet+16+12*part;prefix[part]=native_storage_load32(p+8);if(native_storage_load32(p)!=offsets[part] || native_storage_load32(p+4)!=sizes[part] || prefix[part]>sizes[part] || (prefix[part]&3u))return 0;total+=prefix[part];for(unsigned x=0;x<prefix[part];++x)covered[offsets[part]+x]=1;}
 memcpy(initial,packet+76,BYTES);memcpy(final,packet+76+BYTES,BYTES);
 for(unsigned at=0;at<BYTES;++at){unsigned written=packet[76+2*BYTES+at];if(written>1 || (written && !covered[at]) || (!covered[at] && initial[at]!=final[at]))return 0;if(covered[at] && !written)++gaps;}
 return total!=0;
}
static int guards(void){for(unsigned i=0;i<16;++i)if(current[i]!=0xa5 || current[16+BYTES+i]!=0xa5)return 0;return 1;}
static int complete(void){
 if(!guards())return 0;
 if(memcmp(current+16,final,BYTES)){unsigned at=0;while(at<BYTES && current[16+at]==final[at])++at;printf("prefix restore complete-state mismatch at=%u\n",at);return 0;}return 1;
}
int prefix_worker(unsigned frequency,int bad){
 if(!load())return 20;memset(current,0xa5,sizeof current);memcpy(current+16,initial,BYTES);
 if(!equal_words(current+16,initial) || !equal_runtime(current+16,initial))return 20;
 unsigned mutations=0;
 for(unsigned at=0;at<BYTES;++at)if(covered[at]){current[16+at]^=1;if(equal_words(current+16,initial) || equal_runtime(current+16,initial))return 20;current[16+at]^=1;++mutations;}
 if(bad){unsigned at=0;while(at<BYTES && covered[at])++at;if(at==BYTES)return 20;final[at]^=1;}
 copy_prefix(current+16,final);if(!complete())return 20;
 unsigned untouched=0;
 for(unsigned part=0;part<PARTS;++part)if(prefix[part]<sizes[part]){
  unsigned positions[2]={offsets[part]+prefix[part],offsets[part]+sizes[part]-1};
  for(unsigned k=0;k<2;++k){unsigned at=positions[k];memcpy(current+16,initial,BYTES);current[16+at]^=1;uint8_t expected=current[16+at];if(!equal_words(current+16,initial) || !equal_runtime(current+16,initial))return 20;copy_prefix(current+16,final);if(current[16+at]!=expected || !guards())return 20;current[16+at]^=1;if(!complete())return 20;++untouched;}
 }
 printf("private-prefix-native bytes=%u key=%u gaps=%u mutations=%u untouched=%u guards=passed complete-reconstruction=passed\n",(unsigned)BYTES,total,gaps,mutations,untouched);fflush(stdout);
 for(unsigned round=0;round<15;++round){unsigned mode=round%5,ticks=0,sum=0;
  for(unsigned k=0;k<32;++k){
   memcpy(current+16,initial,BYTES);memset(saved_final,0xa5,sizeof saved_final);unsigned start=native_amiga_clock_now();
   if(mode==0)sum+=(unsigned)equal_words(current+16,initial);
   if(mode==1)sum+=(unsigned)equal_runtime(current+16,initial);
   if(mode==2){copy_prefix(current+16,final);++sum;}
   if(mode==3){sum+=(unsigned)equal_words(current+16,initial);copy_prefix(current+16,final);}
   if(mode==4){amiga_runtime_copy(saved_initial,initial,BYTES);copy_prefix(saved_final,final);++sum;}
   ticks+=native_amiga_clock_now()-start;
   if(mode==2 || mode==3){if(!complete())return 20;}
   if(mode==4){if(memcmp(saved_initial,initial,BYTES))return 20;for(unsigned at=0;at<BYTES;++at)if(saved_final[at]!=(covered[at]?final[at]:0xa5))return 20;}
  }
  if(sum!=32)return 20;uint32_t remainder;unsigned us=native_muldiv32(ticks,1000000u,frequency,&remainder);
  printf("private-prefix-time round=%u mode=%u count=32 key=%u us=%lu checksum=%u\n",round,mode,total,(unsigned long)us,sum);fflush(stdout);
 }
 puts("private-prefix-completed");return 0;
}
