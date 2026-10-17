#include "learner.h"
#include <stdio.h>
#include <string.h>
static LrRecorder recorder;
static LrRun runs[LR_NODES];
static uint16_t reference[2][LR_PIXELS];
static unsigned apply(unsigned op,unsigned x){return (x&(op&15u))^((op>>4)&15u)^((op&256u)?((x&8u)>>1):0);}
static int canonical(unsigned op){return op<512 && (!(op&256u)||!(op&4u));}
static uint32_t random_state=0x04025350;
static unsigned random32(void){random_state=random_state*1664525u+1013904223u;return random_state;}
static int invariant(void){
 if(recorder.count>LR_NODES || recorder.peak!=recorder.count)return 0;
 for(unsigned i=0;i<recorder.count;++i){LrRun n=recorder.runs[i];if(n.plane>1 || !n.count || n.at>=LR_PIXELS || n.count>LR_PIXELS-n.at || !canonical(n.operation))return 0;}
 return 1;
}
static int apply_test(void){
 const unsigned lengths[]={1,2,3,4,5,7,8,15,16,31,32,33,63,64,65};
 uint8_t pixels[2][96],wanted[2][96];
 for(unsigned op=0;op<512;++op)if(canonical(op))for(unsigned offset=0;offset<8;++offset)for(unsigned k=0;k<sizeof lengths/sizeof *lengths;++k){
  unsigned n=lengths[k],plane=offset&1u;
  memset(pixels,0xa5,sizeof pixels);for(unsigned i=0;i<n;++i)pixels[plane][offset+i]=(uint8_t)((i*13u+offset)&15u);memcpy(wanted,pixels,sizeof wanted);
  for(unsigned i=0;i<n;++i)wanted[plane][offset+i]=(uint8_t)apply(op,wanted[plane][offset+i]);
  LrRun run={(uint16_t)offset,(uint16_t)n,(uint16_t)op,(uint16_t)plane};lr_apply(&run,1,pixels[0],pixels[1]);if(memcmp(pixels,wanted,sizeof wanted))return 20;
 }
 return 0;
}
int learner_test(unsigned jobs){
 if(apply_test())return 20;

 unsigned compositions=0,max_peak=0,max_runs=0;
 for(unsigned a=0;a<512;++a)if(canonical(a))for(unsigned b=0;b<512;++b)if(canonical(b)){
  unsigned c=lr_compose(a,b);if(!canonical(c))return 20;
  for(unsigned x=0;x<16;++x){if(apply(c,x)!=apply(b,apply(a,x)))return 20;++compositions;}
 }
 for(unsigned at=0;at<64000;++at)if(((at*0xcccdu)>>24)!=at/320u)return 20;
 for(unsigned job=0;job<jobs;++job){
  lr_begin(&recorder);for(unsigned p=0;p<2;++p)for(unsigned at=0;at<LR_PIXELS;++at)reference[p][at]=15;
  for(unsigned k=0;k<128;++k){
   unsigned plane=random32()>>31,at=random32()%LR_PIXELS,n=random32()%1281u,op;
   do op=random32()&511u;while(!canonical(op));if(k%7==0)op=(random32()&15u)<<4;
   if(n>LR_PIXELS-at)n=LR_PIXELS-at;
   if(!lr_span(&recorder,plane,at,n,op) || !invariant())return 20;
   for(unsigned i=0;i<n;++i){unsigned old=reference[plane][at+i],actual=lr_compose(old,op);reference[plane][at+i]=(uint16_t)actual;}
  }
  unsigned nruns;if(!lr_finish(&recorder,runs,LR_NODES,&nruns))return 20;
  static uint16_t expanded[2][LR_PIXELS];
  for(unsigned p=0;p<2;++p)for(unsigned at=0;at<LR_PIXELS;++at)expanded[p][at]=15;
  for(unsigned k=0;k<nruns;++k){LrRun n=runs[k];for(unsigned i=0;i<n.count;++i)expanded[n.plane][n.at+i]=(uint16_t)lr_compose(expanded[n.plane][n.at+i],n.operation);}
  if(memcmp(expanded,reference,sizeof reference))return 20;
  static uint8_t pixels[2][LR_PIXELS];
  for(unsigned p=0;p<2;++p)for(unsigned at=0;at<LR_PIXELS;++at)pixels[p][at]=(uint8_t)((at*13u+(at>>7)+p*3u+job)&15u);
  lr_apply(runs,nruns,pixels[0],pixels[1]);
  for(unsigned p=0;p<2;++p)for(unsigned at=0;at<LR_PIXELS;++at)if(pixels[p][at]!=apply(reference[p][at],(at*13u+(at>>7)+p*3u+job)&15u))return 20;

  if(recorder.peak>max_peak)max_peak=recorder.peak;if(nruns>max_runs)max_runs=nruns;
 }
 for(unsigned n=0;n<65537;++n)lr_begin(&recorder);
 unsigned count;if(!lr_finish(&recorder,runs,LR_NODES,&count) || count)return 20;
 if(lr_span(&recorder,2,0,1,15) || lr_finish(&recorder,runs,LR_NODES,&count))return 20;
 lr_begin(&recorder);if(lr_span(&recorder,0,64000,1,15))return 20;
 lr_begin(&recorder);if(lr_span(&recorder,0,0,1,260))return 20;
 lr_begin(&recorder);if(!lr_span(&recorder,0,0,1,16) || lr_finish(&recorder,runs,0,&count))return 20;
 lr_begin(&recorder);unsigned at=0;for(;at<64000;at+=2)if(!lr_span(&recorder,0,at,1,31))break;
 if(at==64000 || !recorder.failed || lr_finish(&recorder,runs,LR_NODES,&count))return 20;
 lr_begin(&recorder);if(!lr_span(&recorder,1,63999,1,48) || !lr_finish(&recorder,runs,LR_NODES,&count) || count!=1 || runs[0].operation!=48)return 20;
 printf("raster-journal compositions=%u jobs=%u row_offsets=64000 byte_apply=46080 wrap=passed invalid=passed capacity=passed recovery=passed max_peak=%u max_runs=%u bytes=%u\n",compositions,jobs,max_peak,max_runs,(unsigned)sizeof recorder);return 0;
}
#ifdef LR_TEST_HOST
int main(void){return learner_test(1024);}
#endif
