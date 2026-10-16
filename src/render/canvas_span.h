#ifndef FA18_CANVAS_SPAN_H
#define FA18_CANVAS_SPAN_H
#include "game/storage.h"
#include "platform/amiga_memory.h"
#include <stdint.h>
#include <string.h>

static inline uint32_t native_canvas_byte_lanes(unsigned byte) {
    uint32_t word=byte;word|=word<<8;word|=word<<16;return word;
}
static inline uint32_t native_canvas_span_load(const uint8_t *p) {
#if defined(FA18_AMIGA) && ((defined(__VBCC__) && defined(__M68K__)) || (defined(__GNUC__) && defined(__m68k__)))
    return native_storage_load32(p);
#else
    uint32_t word;memcpy(&word,p,4);return word;
#endif
}
static inline void native_canvas_span_store(uint8_t *p,uint32_t word) {
#if defined(FA18_AMIGA) && ((defined(__VBCC__) && defined(__M68K__)) || (defined(__GNUC__) && defined(__m68k__)))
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
#if defined(FA18_AMIGA) && defined(__VBCC__) && defined(__M68K__)
/* Aligned 32-byte blocks; callers retain prefix/tail bytes and require
 * blocks>0. Preserve nonvolatile temporaries explicitly: __regsused lists
 * volatile registers only. These kernels use ordinary 020+ integer ops. */
__regsused("d0/a0") static void native_canvas_map_blocks(__reg("a0") uint8_t *p,__reg("d0") unsigned blocks,__reg("d1") uint32_t keep,__reg("d2") uint32_t flip) =
    "\tinline\n"
    "\tmove.l\td3,-(sp)\n"
    ".loop\n"
    "\tmove.l\t(a0),d3\n"
    "\tand.l\td1,d3\n"
    "\teor.l\td2,d3\n"
    "\tmove.l\td3,(a0)+\n"
    "\tmove.l\t(a0),d3\n"
    "\tand.l\td1,d3\n"
    "\teor.l\td2,d3\n"
    "\tmove.l\td3,(a0)+\n"
    "\tmove.l\t(a0),d3\n"
    "\tand.l\td1,d3\n"
    "\teor.l\td2,d3\n"
    "\tmove.l\td3,(a0)+\n"
    "\tmove.l\t(a0),d3\n"
    "\tand.l\td1,d3\n"
    "\teor.l\td2,d3\n"
    "\tmove.l\td3,(a0)+\n"
    "\tmove.l\t(a0),d3\n"
    "\tand.l\td1,d3\n"
    "\teor.l\td2,d3\n"
    "\tmove.l\td3,(a0)+\n"
    "\tmove.l\t(a0),d3\n"
    "\tand.l\td1,d3\n"
    "\teor.l\td2,d3\n"
    "\tmove.l\td3,(a0)+\n"
    "\tmove.l\t(a0),d3\n"
    "\tand.l\td1,d3\n"
    "\teor.l\td2,d3\n"
    "\tmove.l\td3,(a0)+\n"
    "\tmove.l\t(a0),d3\n"
    "\tand.l\td1,d3\n"
    "\teor.l\td2,d3\n"
    "\tmove.l\td3,(a0)+\n"
    "\tsubq.l\t#1,d0\n"
    "\tbne.s\t.loop\n"
    "\tmove.l\t(sp)+,d3\n"
    "\teinline\n";
__regsused("d0/d1/a0") static void native_canvas_cross_blocks(__reg("a0") uint8_t *p,__reg("d0") unsigned blocks) =
    "\tinline\n"
    "\tmovem.l\td2/d3/d4,-(sp)\n"
    "\tmove.l\t#$0b0b0b0b,d1\n"
    "\tmove.l\t#$08080808,d2\n"
    ".loop\n"
    "\tmove.l\t(a0),d3\n"
    "\tmove.l\td3,d4\n"
    "\tand.l\td1,d3\n"
    "\tand.l\td2,d4\n"
    "\tlsr.l\t#1,d4\n"
    "\tor.l\td4,d3\n"
    "\tmove.l\td3,(a0)+\n"
    "\tmove.l\t(a0),d3\n"
    "\tmove.l\td3,d4\n"
    "\tand.l\td1,d3\n"
    "\tand.l\td2,d4\n"
    "\tlsr.l\t#1,d4\n"
    "\tor.l\td4,d3\n"
    "\tmove.l\td3,(a0)+\n"
    "\tmove.l\t(a0),d3\n"
    "\tmove.l\td3,d4\n"
    "\tand.l\td1,d3\n"
    "\tand.l\td2,d4\n"
    "\tlsr.l\t#1,d4\n"
    "\tor.l\td4,d3\n"
    "\tmove.l\td3,(a0)+\n"
    "\tmove.l\t(a0),d3\n"
    "\tmove.l\td3,d4\n"
    "\tand.l\td1,d3\n"
    "\tand.l\td2,d4\n"
    "\tlsr.l\t#1,d4\n"
    "\tor.l\td4,d3\n"
    "\tmove.l\td3,(a0)+\n"
    "\tmove.l\t(a0),d3\n"
    "\tmove.l\td3,d4\n"
    "\tand.l\td1,d3\n"
    "\tand.l\td2,d4\n"
    "\tlsr.l\t#1,d4\n"
    "\tor.l\td4,d3\n"
    "\tmove.l\td3,(a0)+\n"
    "\tmove.l\t(a0),d3\n"
    "\tmove.l\td3,d4\n"
    "\tand.l\td1,d3\n"
    "\tand.l\td2,d4\n"
    "\tlsr.l\t#1,d4\n"
    "\tor.l\td4,d3\n"
    "\tmove.l\td3,(a0)+\n"
    "\tmove.l\t(a0),d3\n"
    "\tmove.l\td3,d4\n"
    "\tand.l\td1,d3\n"
    "\tand.l\td2,d4\n"
    "\tlsr.l\t#1,d4\n"
    "\tor.l\td4,d3\n"
    "\tmove.l\td3,(a0)+\n"
    "\tmove.l\t(a0),d3\n"
    "\tmove.l\td3,d4\n"
    "\tand.l\td1,d3\n"
    "\tand.l\td2,d4\n"
    "\tlsr.l\t#1,d4\n"
    "\tor.l\td4,d3\n"
    "\tmove.l\td3,(a0)+\n"
    "\tsubq.l\t#1,d0\n"
    "\tbne.s\t.loop\n"
    "\tmovem.l\t(sp)+,d2/d3/d4\n"
    "\teinline\n";
#elif defined(FA18_AMIGA) && defined(__GNUC__) && defined(__m68k__)
/* Each block is ordinary CPU memory. Early-clobber counters stay distinct
 * from the unchanged masks/ink throughout every iteration of the asm loop. */
static inline void native_canvas_fill_blocks(uint8_t *p,unsigned blocks,uint32_t ink) {
    __asm__ volatile("1:\n\t.rept 8\n\tmove.l %2,(%0)+\n\t.endr\n\tsubq.l #1,%1\n\tbne 1b"
        :"+a"(p),"+&d"(blocks):"d"(ink):"cc","memory");
}
static inline void native_canvas_map_blocks(uint8_t *p,unsigned blocks,uint32_t keep,uint32_t flip) {
    uint32_t word;
    __asm__ volatile("1:\n\t.rept 8\n\tmove.l (%0),%2\n\tand.l %3,%2\n\teor.l %4,%2\n\tmove.l %2,(%0)+\n\t.endr\n\tsubq.l #1,%1\n\tbne 1b"
        :"+a"(p),"+&d"(blocks),"=&d"(word):"d"(keep),"d"(flip):"cc","memory");
}
#endif
static void native_canvas_fill_span(uint8_t *p,unsigned count,uint32_t ink) {
#if defined(FA18_AMIGA) && defined(__VBCC__) && defined(__M68K__)
    amiga_fill_span(p,count,ink);
#elif defined(FA18_AMIGA) && defined(__GNUC__) && defined(__m68k__) && !defined(FA18_CANVAS_BULK_FILL)
    ink=native_canvas_byte_lanes(ink&255u);
    while(count && ((uintptr_t)p&3u)) {*p++=(uint8_t)ink;--count;}
    const unsigned blocks=count>>5;
    if(blocks) {native_canvas_fill_blocks(p,blocks,ink);p+=blocks<<5;count&=31u;}
    while(count>=4) {native_canvas_span_store(p,ink);p+=4;count-=4;}
    while(count) {*p++=(uint8_t)ink;--count;}
#else
    memset(p,(uint8_t)ink,count);
#endif
}
static void native_canvas_map_span(uint8_t *p,unsigned count,uint32_t keep,uint32_t flip,int cross) {
    while(count && ((uintptr_t)p&3u)) {
        *p=native_canvas_span_byte(*p,keep,flip,cross);++p;--count;
    }
#if defined(FA18_AMIGA) && defined(__VBCC__) && defined(__M68K__)
    const unsigned blocks=count>>5;
    if(blocks) {
        if(cross) native_canvas_cross_blocks(p,blocks);
        else native_canvas_map_blocks(p,blocks,keep,flip);
        p+=blocks<<5;count&=31u;
    }
#elif defined(FA18_AMIGA) && defined(__GNUC__) && defined(__m68k__)
    if(!cross) {
        const unsigned blocks=count>>5;
        if(blocks) {native_canvas_map_blocks(p,blocks,keep,flip);p+=blocks<<5;count&=31u;}
    }
#endif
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
