#include "render/raster.h"
#include "render/plane_bits.h"
#include "render/chunky.h"
#include "game/shapes.h"
#include "game/game_image.h"
static uint16_t source_word(const uint8_t *address) {
    uint32_t bits;
    return native_chunky_read(address,2,&bits)?(uint16_t)bits:plane_load(address);
}
static void pixel_word(uint8_t *address,uint16_t coverage,uint16_t ink) {
    if(!native_chunky_span(address,coverage,ink,2)) {
        plane_store(address,coverage==0xffff?ink:(uint16_t)((plane_load(address)&~coverage)|(ink&coverage)));
    }
}
static int semantic_only(void) {
    NativeChunky *target=native_chunky_current();return target && target->semantic_only;
}

/* Ordinary CPU bitmaps retain the same word walk. A view is accepted
 * only for a complete non-indexed range; aliases/spills keep the scalar owner. */
static uint8_t *cpu_bytes(uint8_t *first,unsigned bytes) {
    uint8_t *const buffers=native_storage_buffers,*const image=((uint8_t *)&native_game_image.image_start);
    if(!buffers || !bytes || bytes>0x80000u) return NULL;
    if(first>=buffers && first<buffers+0x80000u)
        return native_storage_cpu_buffer((uint32_t)(first-buffers),bytes)?first:NULL;
    if(first>=image && first<=image+0x80000u-bytes) return first;
    return NULL;
}
static uint8_t *cpu_words(uint8_t *first,int row_step,int word_step,unsigned words,unsigned rows) {
    const int32_t row=(int32_t)(rows-1)*row_step,word=(int32_t)(words-1)*word_step;
    const int32_t low=(row<0?row:0)+(word<0?word:0);
    const int32_t high=(row>0?row:0)+(word>0?word:0)+2;
    uint8_t *p=cpu_bytes(first+low,(unsigned)(high-low));
    return p?p-low:NULL;
}
static uint8_t *cpu_line(uint8_t *start,int x,int direction,unsigned dots) {
    const int last=x+direction*(int)(dots-1),first_word=x>>4;
    const int low=2*(((last<x?last:x)>>4)-first_word);
    const int high=40*(int)(dots-1)+2*(((last>x?last:x)>>4)-first_word)+2;
    uint8_t *p=cpu_bytes(start+low,(unsigned)(high-low));
    return p?p-low:NULL;
}

#if defined(FA18_AMIGA) && defined(__GNUC__) && defined(__m68k__)
/* One-dot mask edges toggle only the first dot of each raster row. Keep
 * the original wrapped word Bresenham error and walk the addressed byte
 * directly; BCHG leaves the other seven mask pixels intact. */
static void cpu_mask_edge(uint8_t *p,const LineSetup *line,int direction,unsigned dots) {
    p+=((unsigned)line->x&15u)>>3;
    int bit=7-(line->x&7),error=line->error;
    unsigned remaining=dots-1;
#define MASK_STEP_X \
    "sub.l %[direction],%[bit]\n\tbpl.s 4f\n\t" \
    "moveq #7,%[bit]\n\taddq.l #1,%[p]\n\tbra.s 5f\n" \
    "4: cmpi.l #8,%[bit]\n\tbne.s 5f\n\tmoveq #0,%[bit]\n\tsubq.l #1,%[p]\n5:\n\t"
#define MASK_EDGE_OPERANDS \
    : [p] "+&a"(p),[remaining] "+&d"(remaining),[bit] "+&d"(bit),[error] "+&d"(error) \
    : [direction] "d"(direction),[minor] "d"((int)line->step_minor),[both] "d"((int)line->step_both) \
    : "cc","memory"
    if(line->x_major) {
        __asm__ volatile(
            "1: bchg %[bit],(%[p])\n"
            "2: tst.w %[error]\n\tbmi.s 3f\n\t"
            "add.w %[both],%[error]\n\tlea 40(%[p]),%[p]\n\t"
            MASK_STEP_X
            "dbra %[remaining],1b\n\tbra.s 9f\n"
            "3: add.w %[minor],%[error]\n\t"
            MASK_STEP_X
            "dbra %[remaining],2b\n9:"
            MASK_EDGE_OPERANDS);
    } else {
        __asm__ volatile(
            "1: bchg %[bit],(%[p])\n\ttst.w %[error]\n\tbmi.s 3f\n\t"
            "add.w %[both],%[error]\n\t"
            MASK_STEP_X
            "bra.s 6f\n3: add.w %[minor],%[error]\n"
            "6: lea 40(%[p]),%[p]\n\tdbra %[remaining],1b"
            MASK_EDGE_OPERANDS);
    }
#undef MASK_EDGE_OPERANDS
#undef MASK_STEP_X
}
#endif

void native_raster_line(uint8_t *plane,const LineSetup *line,PlaneOp op,int one_dot) {
    if(semantic_only()) return;
    int x=line->x,y=line->row,marked=0;
    int16_t error=line->error;
    /* C2FAB2/C2FAD8 shift X logically before the signed word offset is
     * extended. Preserve that starting address, including negative-X spill,
     * rather than rebuilding it from signed screen coordinates. BLT pointers
     * address words; an odd setup byte offset selects the same aligned word. */
    uint8_t *const start=(uint8_t *)((uintptr_t)(plane+line->offset)&~(uintptr_t)1);
    const int first_word=line->x>>4;
    int negative=(line->con1 & 0x40u)!=0;
    int direction=(line->con1 & (line->x_major?0x04u:0x08u))?-1:1;
    unsigned dots=line->size>>6;
    if(!dots) dots=1024;
    uint8_t *cpu=cpu_line(start,x,direction,dots);
#if defined(FA18_AMIGA) && defined(__GNUC__) && defined(__m68k__)
    if(cpu && one_dot && op==PLANE_COMPLEMENT && negative==(error<0)) {
        cpu_mask_edge(cpu,line,direction,dots);return;
    }
#endif
    for(unsigned i=0;i<dots;++i) {
        if(!one_dot || !marked) {
            uint8_t *at=start+((y-line->row)*40+2*((x>>4)-first_word));
            uint16_t bit=(uint16_t)(0x8000u>>(x&15));
            if(cpu) {
                uint8_t *p=cpu+(y-line->row)*40+2*((x>>4)-first_word);
                const uint16_t before=plane_load(p);
                plane_store(p,op==PLANE_SET?(uint16_t)(before|bit):
                    op==PLANE_CLEAR?(uint16_t)(before&~bit):(uint16_t)(before^bit));
            } else pixel_word(at,bit,op==PLANE_SET?bit:op==PLANE_CLEAR?0:(uint16_t)(source_word(at)^bit));
        }
        marked=1;
        error=(int16_t)(error+(negative?line->step_minor:line->step_both));
        if(line->x_major) {
            x+=direction;
            if(!negative) { ++y; marked=0; }
        } else {
            if(!negative) x+=direction;
            ++y; marked=0;
        }
        negative=error<0;
    }
}

static unsigned width(uint16_t size) { return (size&63u)?size&63u:64u; }
static unsigned height(uint16_t size) { return (size>>6)?size>>6:1024u; }

void native_raster_panel_copy(uint8_t *image,uint8_t *dest,uint16_t size,int16_t modulo) {
    if(native_chunky_skip_raster(dest)) return;
    unsigned words=width(size);
    int stride=2*(int)words+(int16_t)((uint16_t)modulo&0xfffeu);
    const uint8_t *source=cpu_words(image,stride,2,words,height(size));
    uint8_t *target=cpu_words(dest,stride,2,words,height(size));
    if(source && target) {
        /* Complete CPU bitmaps have no indexed-screen component to resolve.
         * Keep the original forward word order, including overlapping copies
         * and negative row strides. Bounds were checked for both owners. */
        for(unsigned y=0;y<height(size);++y) {
            const ptrdiff_t row=(ptrdiff_t)y*stride;
            for(unsigned x=0;x<words;++x)
                plane_store(target+row+2*x,plane_load(source+row+2*x));
        }
        return;
    }
    if(!native_chunky_current()) {
        fprintf(stderr,"Panel copy outside CPU storage: image=%p dest=%p size=%04x modulo=%d stride=%d buffers=%p source=%p panel=%p lift=%d rows=%08x\n",
                (void *)image,(void *)dest,size,modulo,stride,(void *)native_storage_buffers,(void *)NATIVE_GAME_IMAGE_BYTES,
                (void *)native_game_image.instrument_planes[3],native_game_image.redraw_state_word,(unsigned)native_game_image.redraw_state_long);
        abort();
    }
    for(unsigned y=0;y<height(size);++y)
        for(unsigned x=0;x<words;++x)
            pixel_word(dest+y*stride+2*x,0xffff,source_word(image+y*stride+2*x));
}
void native_raster_panel_image(uint8_t *mask,uint8_t *image,uint8_t *dest,uint16_t size,int16_t source_modulo,int16_t dest_modulo) {
    if(native_chunky_skip_raster(dest)) return;
    unsigned words=width(size);
    int source_stride=2*(int)words+(int16_t)((uint16_t)source_modulo&0xfffeu);
    int dest_stride=2*(int)words+(int16_t)((uint16_t)dest_modulo&0xfffeu);
    for(unsigned y=0;y<height(size);++y)
        for(unsigned x=0;x<words;++x) {
            unsigned from=y*source_stride+2*x,to=y*dest_stride+2*x;
            uint16_t a=source_word(mask+from),b=source_word(image+from);
            pixel_word(dest+to,(uint16_t)(a|b),b);
        }
}
void native_raster_bar(uint8_t *dest,uint16_t size,int16_t modulo,uint16_t first,uint16_t last,int set) {
    if(native_chunky_skip_raster(dest)) return;
    unsigned words=width(size);
    int stride=2*(int)words+(int16_t)((uint16_t)modulo&0xfffeu);
    if(native_chunky_bar(dest,words,height(size),stride,first,last,set))return;
    for(unsigned y=0;y<height(size);++y)
        for(unsigned x=0;x<words;++x) {
            uint16_t mask=0xffff;
            if(!x) mask&=first;if(x==words-1) mask&=last;
            pixel_word(dest+y*stride+2*x,mask,set?mask:0);
        }
}
void native_raster_panel_inverted(uint8_t *mask,uint8_t *pattern,uint8_t *dest,uint16_t size,int16_t source_modulo,int16_t dest_modulo) {
    if(native_chunky_skip_raster(dest)) return;
    unsigned words=width(size);
    int source_stride=2*(int)words+(int16_t)((uint16_t)source_modulo&0xfffeu);
    int dest_stride=2*(int)words+(int16_t)((uint16_t)dest_modulo&0xfffeu);
    for(unsigned y=0;y<height(size);++y)
        for(unsigned x=0;x<words;++x) {
            unsigned from=y*source_stride+2*x,to=y*dest_stride+2*x;
            uint16_t a=source_word(mask+from),b=source_word(pattern+from);
            pixel_word(dest+to,a,(uint16_t)~b);
        }
}
void native_raster_compass(uint8_t *image,uint8_t *dest,uint16_t size,int16_t source_modulo,int16_t dest_modulo,uint16_t first,uint16_t last,unsigned shift) {
    if(native_chunky_skip_raster(dest)) return;
    unsigned words=width(size);uint16_t previous=0;
    int source_stride=2*(int)words+(int16_t)((uint16_t)source_modulo&0xfffeu);
    int dest_stride=2*(int)words+(int16_t)((uint16_t)dest_modulo&0xfffeu);
    for(unsigned y=0;y<height(size);++y)
        for(unsigned x=0;x<words;++x) {
            uint16_t a=0xffff,b=source_word(image+y*source_stride+2*x);
            uint16_t shifted=(uint16_t)(((uint32_t)previous<<16|b)>>shift);previous=b;
            if(!x) a&=first;if(x==words-1) a&=last;
            pixel_word(dest+y*dest_stride+2*x,a,(uint16_t)~shifted);
        }
}
void native_raster_mark_clear(uint8_t *image,uint8_t *dest,uint16_t size,int16_t dest_modulo) {
    if(native_chunky_skip_raster(dest)) return;
    unsigned words=width(size);int dest_stride=2*(int)words+(int16_t)((uint16_t)dest_modulo&0xfffeu);
    uint8_t *image_cpu=cpu_words(image,2*(int)words,2,words,height(size));
    if(image_cpu && native_chunky_mask_rows(dest,image_cpu,NULL,words,height(size),dest_stride,
        2*(int)words,0,2,0)) return;
    for(unsigned y=0;y<height(size);++y)
        for(unsigned x=0;x<words;++x) {
            uint8_t *at=dest+y*dest_stride+2*x;
            const unsigned from=y*2*words+2*x;
            pixel_word(at,image_cpu?plane_load(image_cpu+from):source_word(image+from),0);
        }
}

void native_raster_fill(uint8_t *end,uint16_t size) {
    if(semantic_only()) return;
    uint8_t *cpu=cpu_words(end,-40,-2,width(size),height(size));
    for(unsigned y=0;y<height(size);++y) {
        int inside=0;
        for(unsigned x=0;x<width(size);++x) {
            uint8_t *at=end-40*y-2*x;
            const uint16_t original=cpu?plane_load(cpu-40*y-2*x):source_word(at);
            /* Inclusive right-to-left fill uses the parity of all preceding
             * edge bits. Compute those sixteen carries together; a set edge
             * remains included regardless of the incoming carry. */
            uint16_t parity=original;
            parity^=(uint16_t)(parity<<1);parity^=(uint16_t)(parity<<2);
            parity^=(uint16_t)(parity<<4);parity^=(uint16_t)(parity<<8);
            const uint16_t filled=(uint16_t)(original|((uint16_t)(parity<<1)^(inside?0xffffu:0u)));
            inside^=parity>>15;
            if(cpu) plane_store(cpu-40*y-2*x,filled);else pixel_word(at,0xffff,filled);
        }
    }
}
extern void native_lockstep_draw_op(void);
void native_raster_composite(uint8_t *mask,uint8_t *dest,uint16_t size,PlaneOp op) {
    if(semantic_only()) return;
    const unsigned words=width(size),rows=height(size);
    uint8_t *cpu=op==PLANE_COMPLEMENT?NULL:cpu_words(mask,-40,-2,words,rows);
    for(unsigned y=0;y<height(size);++y) {
        if(cpu && native_chunky_mask_rows(dest-40*y,cpu-40*y,NULL,words,1,0,0,0,-2,op==PLANE_SET)) {
            native_lockstep_draw_op();continue;
        }
        for(unsigned x=0;x<width(size);++x) {
            unsigned offset=40*y+2*x;
            uint16_t a=source_word(mask-offset);
            pixel_word(dest-offset,a,op==PLANE_SET?a:op==PLANE_CLEAR?0:(uint16_t)(source_word(dest-offset)^a));
        }
        native_lockstep_draw_op();   /* lockstep snapshots: the blitter's progress, row by row */
    }
}
void native_raster_clear(uint8_t *end,uint16_t size) {
    if(semantic_only()) return;
    uint8_t *cpu=cpu_words(end,-40,-2,width(size),height(size));
    for(unsigned y=0;y<height(size);++y)
        for(unsigned x=0;x<width(size);++x) {
            if(cpu) plane_store(cpu-40*y-2*x,0);
            else pixel_word(end-40*y-2*x,0xffff,0);
        }
}
void native_raster_copy_masked(uint8_t *mask,uint8_t *from,uint8_t *to,uint16_t size) {
    if(semantic_only()) return;
    for(unsigned y=0;y<height(size);++y)
        for(unsigned x=0;x<width(size);++x) {
            unsigned offset=40*y+2*x;
            /* C3040C retains the edge routine's 40-byte C modulo, while
             * A/B/D use the fill rectangle's 40-byte row stride. */
            unsigned source_offset=(40+2*width(size))*y+2*x;
            uint16_t a=source_word(mask-offset),b=source_word(from-offset);
            if(source_offset==offset) pixel_word(to-offset,a,b);
            else pixel_word(to-offset,0xffff,(uint16_t)((a&b)|(~a&source_word(to-source_offset))));
        }
}
void native_raster_lane(uint8_t *mask,uint8_t *pattern,uint8_t *dest,uint16_t size,int16_t modulo,int set) {
    if(semantic_only()) return;
    int stride=(int)(2*width(size))+(int16_t)((uint16_t)modulo&0xfffeu);
    uint8_t *mask_cpu=cpu_words(mask,-40,-2,width(size),height(size));
    uint8_t *pattern_cpu=cpu_words(pattern,-stride,-2,width(size),height(size));
    if(mask_cpu && pattern_cpu && native_chunky_mask_rows(dest,mask_cpu,pattern_cpu,
        width(size),height(size),-40,-40,-stride,-2,set)) return;
    for(unsigned y=0;y<height(size);++y)
        for(unsigned x=0;x<width(size);++x) {
            unsigned offset=40*y+2*x;
            const int pattern_offset=(int)y*stride+2*(int)x;
            uint16_t a=mask_cpu?plane_load(mask_cpu-offset):source_word(mask-offset);
            uint16_t c=pattern_cpu?plane_load(pattern_cpu-pattern_offset):source_word(pattern-pattern_offset);
            pixel_word(dest-offset,(uint16_t)(a&c),set?(uint16_t)(a&c):0);
        }
}
