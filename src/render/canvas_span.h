#ifndef FA18_CANVAS_SPAN_H
#define FA18_CANVAS_SPAN_H
#include "game/storage.h"
#include <stdint.h>
#include <string.h>

static inline uint32_t native_canvas_byte_lanes(unsigned byte) {
    uint32_t word=byte;word|=word<<8;word|=word<<16;return word;
}
static inline uint32_t native_canvas_span_load(const uint8_t *p) {
#if defined(FA18_AMIGA) && defined(__VBCC__) && defined(__M68K__)
    return native_storage_load32(p);
#else
    uint32_t word;memcpy(&word,p,4);return word;
#endif
}
static inline void native_canvas_span_store(uint8_t *p,uint32_t word) {
#if defined(FA18_AMIGA) && defined(__VBCC__) && defined(__M68K__)
    native_storage_store32(p,word);
#else
    memcpy(p,&word,4);
#endif
}
/* The source's ordinary colour/complement map is (pixel & keep) ^ flip.
 * POLY_MASK_BLIT instead retains bits 0/1/3 and copies bit 3 into bit 2.
 * Repeated masks keep both operations independent of host byte order. */
static inline uint8_t native_canvas_span_byte(uint8_t byte,uint32_t keep,uint32_t flip,int cross) {
    return cross?(uint8_t)((byte&11u)|((byte&8u)>>1)):(uint8_t)((byte&keep)^flip);
}
static void native_canvas_map_span(uint8_t *p,unsigned count,uint32_t keep,uint32_t flip,int cross) {
    while(count && ((uintptr_t)p&3u)) {
        *p=native_canvas_span_byte(*p,keep,flip,cross);++p;--count;
    }
    if(cross) while(count>=4) {
        const uint32_t word=native_canvas_span_load(p);
        native_canvas_span_store(p,(word&0x0b0b0b0bu)|((word&0x08080808u)>>1));
        p+=4;count-=4;
    }
    else while(count>=4) {
        native_canvas_span_store(p,(native_canvas_span_load(p)&keep)^flip);
        p+=4;count-=4;
    }
    while(count) {*p=native_canvas_span_byte(*p,keep,flip,cross);++p;--count;}
}
#endif
