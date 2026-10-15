/* Compare packed span writes with the original per-pixel colour expression. */
#include "render/canvas_span.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>
static uint8_t original(uint8_t before,unsigned colour,unsigned planes,unsigned complement,int cross) {
    const unsigned value=before&15u;
    if(cross) return (uint8_t)((value&~4u)|((value&8u)>>1));
    return (uint8_t)(((value&(~planes|complement))|(colour&planes&~complement))^(planes&complement));
}
int main(int argc,char **argv) {
    if(argc!=1 && (argc!=2 || strcmp(argv[1],"--quick"))) return 20;
    const unsigned maps=argc==2?64:4096;
    const unsigned lengths[]={0,1,2,3,4,7,15,31,32,33,63,64,65,255,256,319,320,321};
    unsigned cases=0;
    for(unsigned map=0;map<=maps;++map) {
        const unsigned key=argc==2?(map*977u)&4095u:map;
        const unsigned colour=key&15u,planes=(key>>4)&15u,complement=(key>>8)&15u;
        const int cross=map==maps;
        const unsigned first=original(0,colour,planes,complement,cross);
        const unsigned last=original(15,colour,planes,complement,cross);
        const uint32_t keep=native_canvas_byte_lanes(first^last),flip=native_canvas_byte_lanes(first);
        for(unsigned offset=0;offset<4;++offset)
            for(unsigned length=0;length<sizeof lengths/sizeof *lengths;++length) {
                uint8_t actual[356],expected[356];
                for(unsigned i=0;i<sizeof actual;++i) actual[i]=expected[i]=(uint8_t)(i*53u+map);
                const unsigned start=16+offset,count=lengths[length];
                for(unsigned i=0;i<count;++i)
                    expected[start+i]=original(expected[start+i],colour,planes,complement,cross);
                native_canvas_map_span(actual+start,count,keep,flip,cross);
                for(unsigned i=0;i<sizeof actual;++i) if(actual[i]!=expected[i]) {
                    printf("span mismatch map=%u cross=%d offset=%u count=%u byte=%u\n",key,cross,offset,count,i);
                    return 20;
                }
                ++cases;
            }
    }
    for(unsigned colour=0;colour<256;colour+=argc==2?17:1) for(unsigned offset=0;offset<4;++offset)
        for(unsigned length=0;length<sizeof lengths/sizeof *lengths;++length) {
            uint8_t actual[356],expected[356];
            for(unsigned i=0;i<sizeof actual;++i) actual[i]=expected[i]=(uint8_t)(i*53u+colour);
            const unsigned start=16+offset,count=lengths[length];
            memset(expected+start,(int)colour,count);
            native_canvas_fill_span(actual+start,count,native_canvas_byte_lanes(colour));
            if(memcmp(actual,expected,sizeof actual)) {puts("solid span mismatch");return 20;}
            ++cases;
        }
    printf("Canvas spans: %u independent byte comparisons passed\n",cases);return 0;
}
