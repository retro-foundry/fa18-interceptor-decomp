#include "learner.h"
#include "platform/amiga.h"
#include "game/storage.h"
#include "math/integer.h"
#include <stdio.h>
#include <string.h>
typedef struct {unsigned plane,at,n,operation;} Trace;
static Trace spans[16384];static LrRun expected[LR_NODES],actual[LR_NODES],canonical[LR_NODES];
static LrRecorder recorder;static uint16_t operations[2][LR_PIXELS];static uint8_t pixels[2][LR_PIXELS],packet[393248];
static unsigned nspans,nruns,ncanonical,parameters,frame;
int learner_test(unsigned);
static unsigned apply(unsigned op,unsigned value){return (value&(op&15u))^((op>>4)&15u)^((op&256u)?((value&8u)>>1):0);}
static int capture(unsigned *count){
 lr_begin(&recorder);for(unsigned i=0;i<nspans;++i){Trace s=spans[i];if(!lr_span(&recorder,s.plane,s.at,s.n,s.operation))return 0;}
 return lr_finish(&recorder,actual,LR_NODES,count);
}
static unsigned read_packet(unsigned which,int oracle){
 char path[80];snprintf(path,sizeof path,"FA18PROF:cases/%s-%u.bin",oracle?"oracle":"case",which);FILE *f=fopen(path,"rb");if(!f)return 0;
 unsigned bytes=(unsigned)fread(packet,1,sizeof packet,f);int extra=fgetc(f);fclose(f);
 if(bytes<32 || extra!=EOF || native_storage_load32(packet)!=0x4c525031u || native_storage_load32(packet+4)!=1)return 0;return bytes;
}
static int load_case(unsigned which){
 unsigned bytes=read_packet(which,0);if(!bytes)return 0;
 parameters=native_storage_load32(packet+8);frame=native_storage_load32(packet+12);nspans=native_storage_load32(packet+16);nruns=native_storage_load32(packet+20);
 if(nspans>16384 || nruns>LR_NODES || bytes!=32+16*(nspans+nruns))return 0;
 const uint8_t *p=packet+32;
 for(unsigned i=0;i<nspans;++i,p+=16){spans[i]=(Trace){native_storage_load32(p),native_storage_load32(p+4),native_storage_load32(p+8),native_storage_load32(p+12)};Trace s=spans[i];if(s.plane>1 || s.at>LR_PIXELS || s.n>LR_PIXELS-s.at || s.operation>=512 || ((s.operation&256u)&&(s.operation&4u)))return 0;}
 for(unsigned i=0;i<nruns;++i,p+=16){unsigned plane=native_storage_load32(p),at=native_storage_load32(p+4),n=native_storage_load32(p+8),op=native_storage_load32(p+12);if(plane>1 || at>=LR_PIXELS || !n || n>LR_PIXELS-at || op>=512)return 0;expected[i]=(LrRun){(uint16_t)at,(uint16_t)n,(uint16_t)op,(uint16_t)plane};}
 bytes=read_packet(which,1);if(!bytes || native_storage_load32(packet+8)!=parameters || native_storage_load32(packet+12)!=frame || native_storage_load32(packet+16)!=nspans)return 0;
 ncanonical=native_storage_load32(packet+20);if(ncanonical>LR_NODES || bytes!=32+16*(nspans+ncanonical))return 0;
 p=packet+32;
 for(unsigned i=0;i<nspans;++i,p+=16){Trace s=spans[i];if(s.plane!=native_storage_load32(p) || s.at!=native_storage_load32(p+4) || s.n!=native_storage_load32(p+8) || s.operation!=native_storage_load32(p+12))return 0;}
 for(unsigned q=0;q<2;++q)for(unsigned at=0;at<LR_PIXELS;++at)operations[q][at]=15;
 for(unsigned i=0;i<ncanonical;++i,p+=16){unsigned plane=native_storage_load32(p),at=native_storage_load32(p+4),n=native_storage_load32(p+8),op=native_storage_load32(p+12);if(plane>1 || at>=LR_PIXELS || !n || n>LR_PIXELS-at || op>=512)return 0;canonical[i]=(LrRun){(uint16_t)at,(uint16_t)n,(uint16_t)op,(uint16_t)plane};for(unsigned x=0;x<n;++x)operations[plane][at+x]=(uint16_t)op;}
 return 1;
}
static unsigned initial(unsigned p,unsigned at,unsigned seed){return (at*13u+(at>>7)+p*3u+seed)&15u;}
static void reset_pixels(unsigned seed){for(unsigned p=0;p<2;++p)for(unsigned at=0;at<LR_PIXELS;++at)pixels[p][at]=(uint8_t)initial(p,at,seed);}
static int match_pixels(unsigned seed){for(unsigned p=0;p<2;++p)for(unsigned at=0;at<LR_PIXELS;++at)if(pixels[p][at]!=apply(operations[p][at],initial(p,at,seed)))return 0;return 1;}
int learner_worker(unsigned frequency,int bad){
 if(!bad && learner_test(32))return 20;
 for(unsigned which=0;which<4;++which){
  if(!load_case(which)){printf("journal load failed case=%u\n",which);return 20;}
  unsigned count;if(!capture(&count))return 20;if(bad && count)actual[0].operation^=16;
  if(count!=nruns || memcmp(expected,actual,count*sizeof *actual)){printf("journal native run mismatch case=%u\n",which);return 20;}
  reset_pixels(0);lr_apply(expected,nruns,pixels[0],pixels[1]);if(!match_pixels(0))return 20;
  printf("raster-journal-native case=%u parameters=%lx frame=%lx spans=%u runs=%u canonical=%u complete-runs-pixels-match\n",which,(unsigned long)parameters,(unsigned long)frame,nspans,nruns,ncanonical);fflush(stdout);
  for(unsigned round=0;round<9;++round){unsigned ticks=0,sum=0,mode=round%3;
   for(unsigned n=0;n<8;++n){
    if(mode)reset_pixels(n);unsigned start=native_amiga_clock_now();
    int good=1;if(mode==0)good=capture(&count);else if(mode==1)lr_apply(canonical,ncanonical,pixels[0],pixels[1]);else lr_apply(expected,nruns,pixels[0],pixels[1]);
    ticks+=native_amiga_clock_now()-start;
    if(!good)return 20;if(!mode){if(count!=nruns || memcmp(expected,actual,count*sizeof *actual))return 20;}else if(!match_pixels(n))return 20;
    sum+=mode==1?ncanonical:nruns;
   }
   uint32_t remainder;unsigned us=native_muldiv32(ticks,1000000u,frequency,&remainder);
   printf("raster-journal-time case=%u round=%u mode=%u count=8 us=%lu runs=%u checksum=%u\n",which,round,mode,(unsigned long)us,mode==1?ncanonical:nruns,sum);fflush(stdout);
  }
 }
 puts("raster-journal-completed");return 0;
}
