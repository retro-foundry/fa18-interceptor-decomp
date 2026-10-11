#include "platform/aga_video.h"
#include <string.h>
static int fits(size_t bytes,size_t stride,unsigned height,size_t row_bytes) {
    return height && stride>=row_bytes && stride && (height-1)<=(SIZE_MAX-row_bytes)/stride &&
        (size_t)(height-1)*stride+row_bytes<=bytes;
}
int native_aga_c2p(const uint8_t *src,size_t bytes,unsigned width,unsigned height,
    size_t stride,const NativeAgaPlane planes[8]) {
    if(!src || !planes || !width || !fits(bytes,stride,height,width)) return 0;
    const size_t row_bytes=(size_t)(width/8)+(width%8!=0);
    for(unsigned p=0;p<8;++p)
        if(!planes[p].data || planes[p].row_stride<row_bytes || (planes[p].row_stride&1) ||
           !fits(planes[p].bytes,planes[p].row_stride,height,planes[p].row_stride)) return 0;
    for(unsigned y=0;y<height;++y) {
        const uint8_t *s=src+y*stride;
        unsigned x=0;
        for(;width-x>=8;x+=8) {
            const uint32_t a=((uint32_t)s[x]<<24)|((uint32_t)s[x+1]<<16)|((uint32_t)s[x+2]<<8)|s[x+3];
            const uint32_t b=((uint32_t)s[x+4]<<24)|((uint32_t)s[x+5]<<16)|((uint32_t)s[x+6]<<8)|s[x+7];
            for(unsigned p=0;p<8;++p) {
                const uint32_t hi=((((a>>p)&0x01010101u)*0x01020408u)>>24)&15u;
                const uint32_t lo=((((b>>p)&0x01010101u)*0x01020408u)>>24)&15u;
                planes[p].data[y*planes[p].row_stride+x/8]=(uint8_t)((hi<<4)|lo);
            }
        }
        for(unsigned p=0;p<8;++p) {
            if(x<width) {
                uint8_t last=0;
                for(unsigned i=0;i<width-x;++i) last|=(uint8_t)(((s[x+i]>>p)&1u)<<(7-i));
                planes[p].data[y*planes[p].row_stride+x/8]=last;
            }
            memset(planes[p].data+y*planes[p].row_stride+row_bytes,0,planes[p].row_stride-row_bytes);
        }
    }
    return 1;
}
size_t native_aga_palette_packet(const uint32_t rgb[256],unsigned first,unsigned count,
    uint32_t *out,size_t capacity) {
    if(!rgb || !out || !count || first>=256 || count>256-first || capacity<2+3*count) return 0;
    out[0]=(count<<16)|first;
    for(unsigned i=0;i<count;++i) for(unsigned c=0;c<3;++c)
        out[1+3*i+c]=((rgb[first+i]>>(16-8*c))&255u)*0x01010101u;
    out[1+3*count]=0;return 2+3*count;
}
