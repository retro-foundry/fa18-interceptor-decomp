/* C0EFD4 scene material stage: the background and prepared bit-1 map coverage
 * used by terrain.c/canvas.c, painted once before UPDATE_MATRIX_MARK. */
#include "render/material_phase.h"
#if (defined(FA18_AMIGA_RTG040) || defined(FA18_AMIGA_FAST_CORE)) && defined(__GNUC__)
#include "render/widescreen.h"
#include "platform/cooperative.h"
#include "game/storage.h"
#include "render/canvas_span.h"
#include <stddef.h>
#include <string.h>
extern uint8_t *native_storage_source;
NativeWidescreen *native_material_owner;

typedef struct {uint16_t end;uint8_t colour;} Background;
typedef struct {uint16_t lo,hi;} Coverage;
static struct {
    uint8_t *pixels,*display;
    unsigned height,bytes,bg_count,bg_end;
    Background bg[400];
    _Alignas(4) uint32_t rows[200];
    Coverage second[200];
    _Alignas(4) uint32_t bits[200][10];
} phase;
/* floor(at/320), exact for every uint16_t address, without target division. */
static const uint8_t row_of_64[1024]={
    0,0,0,0,0,1,1,1,1,1,2,2,2,2,2,3,3,3,3,3,4,4,4,4,4,5,5,5,5,5,6,6,
    6,6,6,7,7,7,7,7,8,8,8,8,8,9,9,9,9,9,10,10,10,10,10,11,11,11,11,11,12,12,12,12,
    12,13,13,13,13,13,14,14,14,14,14,15,15,15,15,15,16,16,16,16,16,17,17,17,17,17,18,18,18,18,18,19,
    19,19,19,19,20,20,20,20,20,21,21,21,21,21,22,22,22,22,22,23,23,23,23,23,24,24,24,24,24,25,25,25,
    25,25,26,26,26,26,26,27,27,27,27,27,28,28,28,28,28,29,29,29,29,29,30,30,30,30,30,31,31,31,31,31,
    32,32,32,32,32,33,33,33,33,33,34,34,34,34,34,35,35,35,35,35,36,36,36,36,36,37,37,37,37,37,38,38,
    38,38,38,39,39,39,39,39,40,40,40,40,40,41,41,41,41,41,42,42,42,42,42,43,43,43,43,43,44,44,44,44,
    44,45,45,45,45,45,46,46,46,46,46,47,47,47,47,47,48,48,48,48,48,49,49,49,49,49,50,50,50,50,50,51,
    51,51,51,51,52,52,52,52,52,53,53,53,53,53,54,54,54,54,54,55,55,55,55,55,56,56,56,56,56,57,57,57,
    57,57,58,58,58,58,58,59,59,59,59,59,60,60,60,60,60,61,61,61,61,61,62,62,62,62,62,63,63,63,63,63,
    64,64,64,64,64,65,65,65,65,65,66,66,66,66,66,67,67,67,67,67,68,68,68,68,68,69,69,69,69,69,70,70,
    70,70,70,71,71,71,71,71,72,72,72,72,72,73,73,73,73,73,74,74,74,74,74,75,75,75,75,75,76,76,76,76,
    76,77,77,77,77,77,78,78,78,78,78,79,79,79,79,79,80,80,80,80,80,81,81,81,81,81,82,82,82,82,82,83,
    83,83,83,83,84,84,84,84,84,85,85,85,85,85,86,86,86,86,86,87,87,87,87,87,88,88,88,88,88,89,89,89,
    89,89,90,90,90,90,90,91,91,91,91,91,92,92,92,92,92,93,93,93,93,93,94,94,94,94,94,95,95,95,95,95,
    96,96,96,96,96,97,97,97,97,97,98,98,98,98,98,99,99,99,99,99,100,100,100,100,100,101,101,101,101,101,102,102,
    102,102,102,103,103,103,103,103,104,104,104,104,104,105,105,105,105,105,106,106,106,106,106,107,107,107,107,107,108,108,108,108,
    108,109,109,109,109,109,110,110,110,110,110,111,111,111,111,111,112,112,112,112,112,113,113,113,113,113,114,114,114,114,114,115,
    115,115,115,115,116,116,116,116,116,117,117,117,117,117,118,118,118,118,118,119,119,119,119,119,120,120,120,120,120,121,121,121,
    121,121,122,122,122,122,122,123,123,123,123,123,124,124,124,124,124,125,125,125,125,125,126,126,126,126,126,127,127,127,127,127,
    128,128,128,128,128,129,129,129,129,129,130,130,130,130,130,131,131,131,131,131,132,132,132,132,132,133,133,133,133,133,134,134,
    134,134,134,135,135,135,135,135,136,136,136,136,136,137,137,137,137,137,138,138,138,138,138,139,139,139,139,139,140,140,140,140,
    140,141,141,141,141,141,142,142,142,142,142,143,143,143,143,143,144,144,144,144,144,145,145,145,145,145,146,146,146,146,146,147,
    147,147,147,147,148,148,148,148,148,149,149,149,149,149,150,150,150,150,150,151,151,151,151,151,152,152,152,152,152,153,153,153,
    153,153,154,154,154,154,154,155,155,155,155,155,156,156,156,156,156,157,157,157,157,157,158,158,158,158,158,159,159,159,159,159,
    160,160,160,160,160,161,161,161,161,161,162,162,162,162,162,163,163,163,163,163,164,164,164,164,164,165,165,165,165,165,166,166,
    166,166,166,167,167,167,167,167,168,168,168,168,168,169,169,169,169,169,170,170,170,170,170,171,171,171,171,171,172,172,172,172,
    172,173,173,173,173,173,174,174,174,174,174,175,175,175,175,175,176,176,176,176,176,177,177,177,177,177,178,178,178,178,178,179,
    179,179,179,179,180,180,180,180,180,181,181,181,181,181,182,182,182,182,182,183,183,183,183,183,184,184,184,184,184,185,185,185,
    185,185,186,186,186,186,186,187,187,187,187,187,188,188,188,188,188,189,189,189,189,189,190,190,190,190,190,191,191,191,191,191,
    192,192,192,192,192,193,193,193,193,193,194,194,194,194,194,195,195,195,195,195,196,196,196,196,196,197,197,197,197,197,198,198,
    198,198,198,199,199,199,199,199,200,200,200,200,200,201,201,201,201,201,202,202,202,202,202,203,203,203,203,203,204,204,204,204,
};

static int overlap(const void *a,size_t an,const void *b,size_t bn) {
    const uintptr_t x=(uintptr_t)a,y=(uintptr_t)b;
    return x>=y?x-y<bn:y-x<an;
}
int native_material_begin(NativeWidescreen *w) {
    native_material_sync();
    const unsigned height=native_canvas_height(w),bytes=320u*height;
    if(w->width!=320 || !height || height>200 || w->raster_suppressed ||
       w->atmosphere.enabled || !native_cooperative_nonrendering())return 0;
    uint8_t *pixels=native_canvas_materials(w),*display=native_canvas_pixels(w);
    const uint8_t *source=native_storage_source;
    if(!source || overlap(w,sizeof *w,source,0x80000u) ||
       overlap(pixels,bytes,source,0x80000u) || overlap(display,bytes,source,0x80000u) ||
       (pixels!=w->terrain && pixels!=w->indices && overlap(pixels,bytes,w,sizeof *w)) ||
       (display!=w->indices && display!=w->terrain && overlap(display,bytes,w,sizeof *w)) ||
       (pixels!=display && overlap(pixels,bytes,display,bytes)) ||
       overlap(w,sizeof *w,&phase,sizeof phase) || overlap(pixels,bytes,&phase,sizeof phase) ||
       overlap(display,bytes,&phase,sizeof phase) || overlap(source,0x80000u,&phase,sizeof phase) ||
       overlap(w,sizeof *w,&native_material_owner,sizeof native_material_owner) ||
       overlap(pixels,bytes,&native_material_owner,sizeof native_material_owner) ||
       overlap(display,bytes,&native_material_owner,sizeof native_material_owner) ||
       overlap(source,0x80000u,&native_material_owner,sizeof native_material_owner) ||
       overlap(w,sizeof *w,&native_storage_source,sizeof native_storage_source) ||
       overlap(pixels,bytes,&native_storage_source,sizeof native_storage_source) ||
       overlap(display,bytes,&native_storage_source,sizeof native_storage_source))return 0;
    phase.pixels=pixels;phase.display=display;phase.height=height;phase.bytes=bytes;
    phase.bg_count=phase.bg_end=0;memset(phase.rows,0,height*sizeof phase.rows[0]);
    native_material_owner=w;return 1;
}
static int offset_of(uint8_t *pixels,unsigned count,unsigned *offset) {
    const uintptr_t at=(uintptr_t)pixels-(uintptr_t)phase.pixels;
    if(at>=phase.bytes || count>phase.bytes-at)return 0;
    *offset=(unsigned)at;return 1;
}
/* A map span only ORs bit one. Background pixels that already carry
 * that bit are part of the final coverage before any map packet arrives.
 * Whole water rows can therefore reject redundant polygon raster work. */
static void cover_background_bit(unsigned at,unsigned count) {
    const unsigned end=at+count;
    unsigned first=row_of_64[at>>6];
    const unsigned last=row_of_64[(end-1u)>>6];
    const unsigned x=at-320u*first,tail=end-320u*last;
    if(first==last) {
        native_material_map_row(first,x,tail);
        return;
    }
    if(x) {native_material_map_row(first,x,320);++first;}
    native_material_map_full_rows(first,last+(tail==320u));
    if(tail<320u)native_material_map_row(last,0,tail);
}
int native_material_background(uint8_t *pixels,unsigned count,unsigned colour) {
    unsigned at;
    if(!native_material_owner)return 0;
    if(!count)return 1;
    if(colour>15 || !offset_of(pixels,count,&at) || at!=phase.bg_end ||
       !native_cooperative_nonrendering()) {native_material_finish();return 0;}
    if(phase.bg_count && phase.bg[phase.bg_count-1].colour==colour)
        phase.bg[phase.bg_count-1].end=(uint16_t)(at+count);
    else {
        if(phase.bg_count==400) {native_material_finish();return 0;}
        phase.bg[phase.bg_count++]=(Background){(uint16_t)(at+count),(uint8_t)colour};
    }
    phase.bg_end=at+count;
    if(colour&2u)cover_background_bit(at,count);
    return 1;
}
/* Pixel zero is the most significant bit of the first long. Keep complete
 * spans in native aligned words; complex rows are frequently covered again
 * by adjacent map packets. */
static inline void mask_span(uint32_t *mask,unsigned first,unsigned last) {
    if(first>=last)return;
    const unsigned start=first>>5,end=(last-1)>>5;
    const uint32_t leading=UINT32_MAX>>(first&31u);
    const uint32_t trailing=UINT32_MAX<<(31u-((last-1)&31u));
    if(start==end)mask[start]|=leading&trailing;
    else {
        mask[start]|=leading;mask[end]|=trailing;
        for(unsigned word=start+1;word<end;++word)mask[word]=UINT32_MAX;
    }
}
int native_material_map_ready(const uint8_t *pixels,unsigned width,unsigned height) {
    return native_material_owner && pixels==phase.pixels && width==320 &&
        height==phase.height && phase.bg_end==phase.bytes && native_cooperative_nonrendering();
}
/* Single intervals, empty rows and fully covered rows occupy one long.
 * The two spare high bits distinguish a second interval and bit coverage. */
#define ROW_DOUBLE UINT32_C(0x80000000)
#define ROW_MASK UINT32_C(0x40000000)
#define ROW_FLAGS (ROW_DOUBLE|ROW_MASK)
enum { ROW_FULL=320 };
static inline uint32_t pack_row(unsigned first,unsigned last) {
    return (uint32_t)first<<16|last;
}
static inline Coverage unpack_row(uint32_t row) {
    return (Coverage){(uint16_t)((row&~ROW_FLAGS)>>16),(uint16_t)row};
}
static inline int mask_contains(const uint32_t *mask,unsigned first,unsigned last) {
    const unsigned start=first>>5,end=(last-1)>>5;
    const uint32_t leading=UINT32_MAX>>(first&31u);
    const uint32_t trailing=UINT32_MAX<<(31u-((last-1)&31u));
    if(start==end) {
        const uint32_t required=leading&trailing;
        return (mask[start]&required)==required;
    }
    if((mask[start]&leading)!=leading || (mask[end]&trailing)!=trailing)return 0;
    for(unsigned word=start+1;word<end;++word)if(mask[word]!=UINT32_MAX)return 0;
    return 1;
}
static inline int row_contains(unsigned y,unsigned first,unsigned last) {
    const uint32_t row=phase.rows[y];
    if(row==ROW_FULL)return 1;
    if(!row)return 0;
    if(row&ROW_MASK)return mask_contains(phase.bits[y],first,last);
    const Coverage primary=unpack_row(row);
    if(first>=primary.lo && last<=primary.hi)return 1;
    return (row&ROW_DOUBLE) && first>=phase.second[y].lo && last<=phase.second[y].hi;
}
int native_material_contains_rect(unsigned first_y,unsigned last_y,unsigned first,unsigned last) {
    if(first_y>last_y || last_y>=phase.height || first>=last || last>320)return 0;
    for(unsigned y=first_y;y<=last_y;++y)if(!row_contains(y,first,last))return 0;
    return 1;
}
/* Trim rows whose entire projected column range is already covered. The
 * intervening rows still follow the polygon's exact directed edge rule. */
int native_material_uncovered_rows(int *first_y,int *last_y,unsigned first,unsigned last) {
    int top=*first_y,bottom=*last_y;
    if(top<0 || top>bottom || (unsigned)bottom>=phase.height || first>=last || last>320)return 1;
    while(top<=bottom && row_contains((unsigned)top,first,last))++top;
    if(top>bottom)return 0;
    while(bottom>top && row_contains((unsigned)bottom,first,last))--bottom;
    *first_y=top;*last_y=bottom;return 1;
}
static inline void extend_span(Coverage *r,unsigned first,unsigned last) {
    if(first<r->lo)r->lo=(uint16_t)first;
    if(last>r->hi)r->hi=(uint16_t)last;
}
static inline __attribute__((always_inline)) int map_row_simple(unsigned y,unsigned first,unsigned last) {
    const uint32_t row=phase.rows[y];
    if(row==ROW_FULL)return 1;
    if(!first && last==320) {phase.rows[y]=ROW_FULL;return 1;}
    if(!row) {phase.rows[y]=pack_row(first,last);return 1;}
    if(row&ROW_MASK) {mask_span(phase.bits[y],first,last);return 1;}
    if(!(row&ROW_FLAGS)) {
        unsigned lo=row>>16,hi=(uint16_t)row;
        if(first>=lo && last<=hi)return 1;
        if(first<=hi && last>=lo) {
            if(first<lo)lo=first;
            if(last>hi)hi=last;
            phase.rows[y]=pack_row(lo,hi);return 1;
        }
    }
    return 0;
}
static __attribute__((noinline)) void map_row_complex(unsigned y,unsigned first,unsigned last) {
    const uint32_t row=phase.rows[y];
    Coverage r=unpack_row(row);
    if(!(row&ROW_FLAGS)) {
        if(last<r.lo) {
            phase.second[y]=r;
            phase.rows[y]=ROW_DOUBLE|pack_row(first,last);
        } else {
            phase.second[y]=(Coverage){(uint16_t)first,(uint16_t)last};
            phase.rows[y]=ROW_DOUBLE|row;
        }
        return;
    }
    Coverage *other=&phase.second[y];
    if(first<=r.hi && last>=r.lo) {
        extend_span(&r,first,last);
        if(r.hi>=other->lo) {
            extend_span(&r,other->lo,other->hi);
            phase.rows[y]=pack_row(r.lo,r.hi);
        } else phase.rows[y]=ROW_DOUBLE|pack_row(r.lo,r.hi);
    } else if(first<=other->hi && last>=other->lo) {
        extend_span(other,first,last);
    } else {
        memset(phase.bits[y],0,40);
        mask_span(phase.bits[y],r.lo,r.hi);
        mask_span(phase.bits[y],other->lo,other->hi);
        mask_span(phase.bits[y],first,last);
        phase.rows[y]=ROW_MASK;
    }
}
void native_material_map_row(unsigned y,unsigned first,unsigned last) {
    if(!map_row_simple(y,first,last))map_row_complex(y,first,last);
}
void native_material_map_full_rows(unsigned first,unsigned last) {
    if(first<last)native_canvas_fill_longs((uint8_t *)(phase.rows+first),last-first,ROW_FULL);
}
int native_material_map_edges(const int32_t *a,const int32_t *b,unsigned first,unsigned last) {
#if defined(FA18_AMIGA_RTG060) && defined(__m68k__)
    int drawn=0;
    unsigned y=first;
    while(y<=last) {
        if(!(y&15u))native_cooperative_poll();
        unsigned stop=(y|15u)+1u;
        if(stop>last+1u)stop=last+1u;
        while(y<stop) {
            const int32_t *left=a+y,*right=b+y;
            uint32_t *rows=phase.rows+y,*bits=phase.bits[y];
            unsigned remaining=stop-y-1;
            int lo,hi;uint32_t row,old_lo,leading,trailing;
            /* Complete the common empty/single/full row merges in registers.
             * A disjoint interval or an existing complex row returns its
             * exact clipped span to the shared merge owner. */
            __asm__ volatile(
                "1: move.l (%[left])+,%[lo]\n\tmove.l (%[right])+,%[hi]\n\t"
                "move.l (%[rows]),%[row]\n\t"
                "cmpi.l #320,%[row]\n\tbne.s 2f\n\ttst.l %[drawn]\n\tbne.w 8f\n"
                "2: cmp.l %[lo],%[hi]\n\tbge.s 3f\n\texg %[lo],%[hi]\n"
                "3: addi.l #127,%[lo]\n\taddi.l #128,%[hi]\n\t"
                "asr.l #8,%[lo]\n\tasr.l #8,%[hi]\n\t"
                "tst.l %[lo]\n\tbpl.s 4f\n\tmoveq #0,%[lo]\n"
                "4: cmpi.l #320,%[hi]\n\tble.s 5f\n\tmove.l #320,%[hi]\n"
                "5: cmp.l %[hi],%[lo]\n\tbge.w 8f\n\tmoveq #1,%[drawn]\n\t"
                "cmpi.l #320,%[row]\n\tbeq.w 8f\n\t"
                "tst.l %[row]\n\tbeq.w 7f\n\t"
                "tst.l %[lo]\n\tbne.s 6f\n\tcmpi.w #320,%[hi]\n\tbeq.w 7f\n"
                "6: cmpi.l #0x40000000,%[row]\n\t"
                "beq.w 11f\n\tbcs.s 12f\n\t"
                /* A repeated span contained by either retained interval
                 * never changes that row's union. */
                "move.l %[row],%[old_lo]\n\tswap %[old_lo]\n\tandi.w #0x3fff,%[old_lo]\n\t"
                "cmp.w %[old_lo],%[lo]\n\tblt.s 13f\n\tcmp.w %[row],%[hi]\n\tble.w 8f\n"
                "13: move.l %c[second_offset](%[rows]),%[row]\n\tmove.l %[row],%[old_lo]\n\tswap %[old_lo]\n\t"
                "cmp.w %[old_lo],%[lo]\n\tblt.w 9f\n\tcmp.w %[row],%[hi]\n\tble.w 8f\n\tbra.w 9f\n"
                "12: move.l %[row],%[old_lo]\n\tswap %[old_lo]\n\t"
                "cmp.w %[old_lo],%[hi]\n\tblt.w 9f\n\tcmp.w %[row],%[lo]\n\tbgt.w 9f\n\t"
                "cmp.w %[old_lo],%[lo]\n\tble.s 10f\n\tmove.w %[old_lo],%[lo]\n"
                "10: cmp.w %[row],%[hi]\n\tbge.s 7f\n\tmove.w %[row],%[hi]\n"
                "7: swap %[lo]\n\tmove.w %[hi],%[lo]\n\t"
                "cmp.l %[row],%[lo]\n\tbeq.w 8f\n\tmove.l %[lo],(%[rows])\n"
                "bra.w 8f\n"
                /* The complex coverage row uses ten big-endian bit words.
                 * Merge the two ends and assign any complete middle words. */
                "11: move.l %[lo],%[row]\n\tlsr.l #5,%[row]\n\t"
                "move.l %[hi],%[old_lo]\n\tsubq.l #1,%[old_lo]\n\tlsr.l #5,%[old_lo]\n\t"
                "andi.l #31,%[lo]\n\tneg.l %[hi]\n\tandi.l #31,%[hi]\n\t"
                "moveq #-1,%[leading]\n\tlsr.l %[lo],%[leading]\n\t"
                "moveq #-1,%[trailing]\n\tlsl.l %[hi],%[trailing]\n\t"
                "cmp.l %[old_lo],%[row]\n\tbne.s 14f\n\t"
                "and.l %[trailing],%[leading]\n\tor.l %[leading],(%[bits],%[row].l*4)\n\tbra.s 8f\n"
                "14: or.l %[leading],(%[bits],%[row].l*4)\n\t"
                "or.l %[trailing],(%[bits],%[old_lo].l*4)\n"
                "15: addq.l #1,%[row]\n\tcmp.l %[old_lo],%[row]\n\tbge.s 8f\n\t"
                "move.l #-1,(%[bits],%[row].l*4)\n\tbra.s 15b\n"
                "8: addq.l #4,%[rows]\n\tlea 40(%[bits]),%[bits]\n\tdbra %[remaining],1b\n"
                "9:"
                : [left] "+&a"(left),[right] "+&a"(right),[rows] "+&a"(rows),[bits] "+&a"(bits),
                  [remaining] "+&d"(remaining),[drawn] "+&d"(drawn),
                  [lo] "=&d"(lo),[hi] "=&d"(hi),[row] "=&d"(row),[old_lo] "=&d"(old_lo),
                  [leading] "=&d"(leading),[trailing] "=&d"(trailing)
                : [second_offset] "i"(offsetof(__typeof__(phase),second)-offsetof(__typeof__(phase),rows))
                : "cc","memory");
            if((uint16_t)remaining==UINT16_MAX)y=stop;
            else {
                y=stop-1u-remaining;
                native_material_map_row(y,(unsigned)lo,(unsigned)hi);
                ++y;
            }
        }
    }
    return drawn;
#else
    int drawn=0;
    for(unsigned y=first;y<=last;++y) {
        if(!(y&15u))native_cooperative_poll();
        if(drawn && phase.rows[y]==ROW_FULL)continue;
        const int32_t x=a[y],other=b[y];
        int lo=((x<other?x:other)+127)>>8;
        int hi=((x<other?other:x)-128)>>8;
        if(lo<0)lo=0;
        if(hi>=320)hi=319;
        if(lo<=hi) {
            if(!map_row_simple(y,(unsigned)lo,(unsigned)hi+1))
                map_row_complex(y,(unsigned)lo,(unsigned)hi+1);
            drawn=1;
        }
    }
    return drawn;
#endif
}
int native_material_map(uint8_t *pixels,unsigned count) {
    unsigned at;
    if(!native_material_owner)return 0;
    if(!count)return 1;
    if(phase.bg_end!=phase.bytes || !offset_of(pixels,count,&at) ||
       !native_cooperative_nonrendering()) {native_material_finish();return 0;}
    const unsigned y=row_of_64[at>>6],first=at-320*y,last=first+count;
    if(last>320) {native_material_finish();return 0;}
    native_material_map_row(y,first,last);
    return 1;
}
#if defined(FA18_AMIGA_RTG060) && defined(__m68k__)
/* A large uniform span sends the same eight register lanes to both Fast
 * RAM pages. Keep the register setup and saved-register frame outside
 * the short-span path. */
static __attribute__((noinline)) void fill_both_blocks(uint8_t *material,uint8_t *display,
    unsigned blocks,uint32_t ink) {
    const uint8_t *end=material+32u*blocks;
    __asm__ volatile(
        "move.l %[ink],%%d0\n\tmove.l %%d0,%%d1\n\tmove.l %%d0,%%d2\n\t"
        "move.l %%d0,%%d3\n\tmove.l %%d0,%%d4\n\tmove.l %%d0,%%d5\n\t"
        "move.l %%d0,%%d6\n\tmove.l %%d0,%%d7\n"
        "1: movem.l %%d0-%%d7,(%[material])\n\tmovem.l %%d0-%%d7,(%[display])\n\t"
        "lea 32(%[material]),%[material]\n\tlea 32(%[display]),%[display]\n\t"
        "cmpa.l %[end],%[material]\n\tbcs.s 1b"
        : [material] "+&a"(material),[display] "+&a"(display)
        : [ink] "a"(ink),[end] "a"(end)
        : "d0","d1","d2","d3","d4","d5","d6","d7","cc","memory");
}
#endif
/* Both complete outputs receive the same material indices at the scene's
 * publication boundary. Avoid reading the just-painted material page back.
 * Earlier observers still synchronize the material page by itself. */
static void fill_both(uint8_t *material,uint8_t *display,unsigned count,unsigned colour) {
#if defined(FA18_AMIGA) && defined(__m68k__)
#if defined(FA18_AMIGA_RTG060)
    if(((uintptr_t)material^(uintptr_t)display)&3u) {
#else
    if(count>=128 || (((uintptr_t)material^(uintptr_t)display)&3u)) {
#endif
        memset(material,(int)colour,count);memset(display,(int)colour,count);return;
    }
    if(count && ((uintptr_t)material&1u)) {
        *material++=*display++=(uint8_t)colour;--count;
    }
    const uint32_t ink=native_canvas_byte_lanes(colour);
    if(count>=2 && ((uintptr_t)material&2u)) {
        native_storage_store16(material,(uint16_t)ink);native_storage_store16(display,(uint16_t)ink);
        material+=2;display+=2;count-=2;
    }
#if defined(FA18_AMIGA_RTG060)
    if(count>=128) {
        const unsigned blocks=count>>5;
        fill_both_blocks(material,display,blocks,ink);
        material+=32u*blocks;display+=32u*blocks;count&=31u;
    }
#endif
    const unsigned words=count>>2;
    if(words) {
        uint8_t *end=material+4*words;
        const unsigned entry=4*((0u-words)&7u);
        __asm__ volatile("jmp (1f,%%pc,%[entry].w)\n1:\n\t.rept 8\n\t"
            "move.l %[ink],(%[m])+\n\tmove.l %[ink],(%[d])+\n\t.endr\n\t"
            "cmpa.l %[end],%[m]\n\tbcs 1b"
            : [m] "+&a"(material),[d] "+&a"(display)
            : [entry] "d"(entry),[end] "a"(end),[ink] "d"(ink) : "cc","memory");
    }
    if(count&2u) {
        native_storage_store16(material,(uint16_t)ink);native_storage_store16(display,(uint16_t)ink);
        material+=2;display+=2;
    }
    if(count&1u)*material=*display=(uint8_t)colour;
#else
    memset(material,(int)colour,count);memset(display,(int)colour,count);
#endif
}
typedef struct {unsigned position,first,count,colour,bg_index,bg_end,bg_colour;uint8_t *display;} Pending;
static inline __attribute__((always_inline)) void flush(Pending *p) {
    if(p->count) {
        if(p->display)fill_both(phase.pixels+p->first,p->display+p->first,p->count,p->colour);
        else memset(phase.pixels+p->first,(int)p->colour,p->count);
        p->count=0;
    }
}
static inline __attribute__((always_inline)) void append(Pending *p,unsigned count,unsigned colour) {
    if(!count)return;if(p->count && p->colour!=colour)flush(p);
    if(!p->count) {p->first=p->position;p->colour=colour;}
    p->count+=count;p->position+=count;
}
static inline __attribute__((always_inline)) void background_until(Pending *p,unsigned end,unsigned bit) {
    while(p->position<end) {
        unsigned stop=end<p->bg_end?end:p->bg_end;
        append(p,stop-p->position,p->bg_colour|bit);
        if(stop==p->bg_end && ++p->bg_index<phase.bg_count) {
            Background b=phase.bg[p->bg_index];p->bg_end=b.end;p->bg_colour=b.colour;
        }
    }
}
#if defined(FA18_AMIGA_RTG060) && defined(__m68k__)
/* Three disjoint polygons may force a row into its bitset representation,
 * then subsequent overlaps can make it one continuous interval again.
 * Recover that interval once, at publication, so full rows join bulk runs. */
static void compact_material_rows(void) {
    for(unsigned y=0;y<phase.height;++y) {
        if(!(phase.rows[y]&ROW_MASK))continue;
        const uint32_t *bits=phase.bits[y];
        unsigned first=0,last=9;
        while(first<10 && !bits[first])++first;
        if(first==10) {phase.rows[y]=0;continue;}
        while(last>first && !bits[last])--last;
        const unsigned lo=32u*first+(unsigned)__builtin_clz(bits[first]);
        const unsigned hi=32u*(last+1u)-(unsigned)__builtin_ctz(bits[last]);
        if(mask_contains(bits,lo,hi))phase.rows[y]=pack_row(lo,hi);
    }
}
#endif
static inline __attribute__((always_inline)) unsigned row_class(unsigned y) {
    const uint32_t row=phase.rows[y];
    return !row?0:row==ROW_FULL?2:4;
}
/* Expand eight coverage bits into eight indexed pixels. The table supplies
 * just the map bit in each byte; the current background colour is ORed into
 * both words. Build it as constants so it costs no startup preparation. */
#if defined(FA18_AMIGA) && defined(__m68k__)
#define MAP_NIBBLE(n) (((uint32_t)((n)&8u)<<22)|((uint32_t)((n)&4u)<<15)| \
                        ((uint32_t)((n)&2u)<<8)|((uint32_t)((n)&1u)<<1))
#define MAP_BYTE(n) {MAP_NIBBLE((n)>>4),MAP_NIBBLE(n)}
#define MAP_BLOCK(n) MAP_BYTE(n),MAP_BYTE((n)+1),MAP_BYTE((n)+2),MAP_BYTE((n)+3), \
    MAP_BYTE((n)+4),MAP_BYTE((n)+5),MAP_BYTE((n)+6),MAP_BYTE((n)+7), \
    MAP_BYTE((n)+8),MAP_BYTE((n)+9),MAP_BYTE((n)+10),MAP_BYTE((n)+11), \
    MAP_BYTE((n)+12),MAP_BYTE((n)+13),MAP_BYTE((n)+14),MAP_BYTE((n)+15)
static const uint32_t map_pixels[256][2]={
    MAP_BLOCK(0),MAP_BLOCK(16),MAP_BLOCK(32),MAP_BLOCK(48),
    MAP_BLOCK(64),MAP_BLOCK(80),MAP_BLOCK(96),MAP_BLOCK(112),
    MAP_BLOCK(128),MAP_BLOCK(144),MAP_BLOCK(160),MAP_BLOCK(176),
    MAP_BLOCK(192),MAP_BLOCK(208),MAP_BLOCK(224),MAP_BLOCK(240)
};
#undef MAP_BLOCK
#undef MAP_BYTE
#undef MAP_NIBBLE

static void expand_map_bytes(uint8_t *material,uint8_t *display,const uint8_t *bits,
                             unsigned count,unsigned colour) {
    const uint32_t ink=native_canvas_byte_lanes(colour);
    unsigned remaining=count-1,index=0;
    uint32_t first,second;
    /* One table lookup and two sequential long stores for each eight
     * pixels. The two independent scene owners can be published together. */
#define EXPAND_MAP(DISPLAY_STORES,DISPLAY_OPERANDS) \
    __asm__ volatile("1: move.b (%[bits])+,%[index]\n\t" \
        "move.l (%[table],%[index].l*8),%[first]\n\t" \
        "move.l 4(%[table],%[index].l*8),%[second]\n\t" \
        "or.l %[ink],%[first]\n\tor.l %[ink],%[second]\n\t" \
        "move.l %[first],(%[material])+\n\tmove.l %[second],(%[material])+\n\t" \
        DISPLAY_STORES "dbra %[remaining],1b" \
        : [bits] "+&a"(bits),[material] "+&a"(material),[remaining] "+&d"(remaining), \
          [index] "+&d"(index),[first] "=&d"(first),[second] "=&d"(second) DISPLAY_OPERANDS \
        : [table] "a"(map_pixels),[ink] "d"(ink) : "cc","memory")
#define DISPLAY_OUTPUT , [display] "+&a"(display)
    if(display)EXPAND_MAP("move.l %[first],(%[display])+\n\tmove.l %[second],(%[display])+\n\t",DISPLAY_OUTPUT);
    else EXPAND_MAP("",);
#undef DISPLAY_OUTPUT
#undef EXPAND_MAP
}
#endif

static inline unsigned coverage_bit(const uint32_t *bits,unsigned x) {
    return ((bits[x>>5]>>(31u-(x&31u)))&1u)<<1;
}
static void publish_mask_run(Pending *p,const uint32_t *bits,unsigned row,unsigned end) {
    unsigned x=p->position-row,last=end-row;
    const unsigned colour=p->bg_colour;
    uint8_t *material=phase.pixels+row,*display=p->display?p->display+row:NULL;
#if defined(FA18_AMIGA) && defined(__m68k__)
    for(;x<last && (x&7u);++x) {
        const uint8_t value=(uint8_t)(colour|coverage_bit(bits,x));
        material[x]=value;if(display)display[x]=value;
    }
    unsigned count=(last-x)>>3;
#if defined(FA18_AMIGA_RTG060)
    /* A retained complex mask often contains long pure words between its
     * disjoint edges. Bulk-fill those uniform spans and reserve the byte
     * expansion table for words with genuinely mixed coverage. */
    if(count && (x&31u)) {
        unsigned leading=(32u-(x&31u))/8u;
        if(leading>count)leading=count;
        expand_map_bytes(material+x,display?display+x:NULL,(const uint8_t *)bits+(x>>3),leading,colour);
        x+=8u*leading;count-=leading;
    }
    while(count>=4) {
        const unsigned word=x>>5;
        const uint32_t coverage=bits[word];
        const int pure=coverage==0 || coverage==UINT32_MAX;
        unsigned run=1;
        while(4u*(run+1u)<=count) {
            const uint32_t next=bits[word+run];
            if(pure?next!=coverage:next==0 || next==UINT32_MAX)break;
            ++run;
        }
        if(pure) {
            const unsigned ink=colour|(coverage?2u:0u);
            if(display)fill_both(material+x,display+x,32u*run,ink);
            else memset(material+x,(int)ink,32u*run);
        } else expand_map_bytes(material+x,display?display+x:NULL,(const uint8_t *)bits+(x>>3),4u*run,colour);
        x+=32u*run;count-=4u*run;
    }
#endif
    if(count) {
        expand_map_bytes(material+x,display?display+x:NULL,(const uint8_t *)bits+(x>>3),count,colour);
        x+=count*8;
    }
#endif
    for(;x<last;++x) {
        const uint8_t value=(uint8_t)(colour|coverage_bit(bits,x));
        material[x]=value;if(display)display[x]=value;
    }
    p->position=end;
    if(end==p->bg_end && ++p->bg_index<phase.bg_count) {
        const Background b=phase.bg[p->bg_index];p->bg_end=b.end;p->bg_colour=b.colour;
    }
}
static void publish_mask_row(Pending *p,unsigned y) {
    flush(p);
    const unsigned row=y*320,end=row+320;
    while(p->position<end) {
        publish_mask_run(p,phase.bits[y],row,end<p->bg_end?end:p->bg_end);
    }
}
static void finish(uint8_t *display) {
    native_material_owner=NULL;
    if(!phase.bg_count)return;
    Pending p={0,0,0,0,0,phase.bg[0].end,phase.bg[0].colour,display};
    /* A declined background emission synchronizes only its already painted
     * prefix; the caller then executes its original eager span. */
    if(phase.bg_end!=phase.bytes) {background_until(&p,phase.bg_end,0);flush(&p);return;}
#if defined(FA18_AMIGA_RTG060) && defined(__m68k__)
    compact_material_rows();
#endif
    for(unsigned y=0;y<phase.height;) {
        unsigned kind=row_class(y);
        if(kind!=4) {
            unsigned end=y+1;while(end<phase.height && row_class(end)==kind)++end;
            background_until(&p,320*end,kind);y=end;
        } else {
            unsigned row=320*y;
            const uint32_t coverage=phase.rows[y];
            if(!(coverage&ROW_MASK)) {
                const Coverage first=unpack_row(coverage);
                background_until(&p,row+first.lo,0);
                background_until(&p,row+first.hi,2);
                if(coverage&ROW_DOUBLE) {
                    background_until(&p,row+phase.second[y].lo,0);
                    background_until(&p,row+phase.second[y].hi,2);
                }
                background_until(&p,row+320,0);
            } else publish_mask_row(&p,y);
            ++y;
        }
    }
    flush(&p);
}
void native_material_finish(void) {
    if(native_material_owner)finish(NULL);
}
int native_material_publish(NativeWidescreen *w) {
    if(native_material_owner!=w || phase.bg_end!=phase.bytes ||
       w->width!=320 || native_canvas_height(w)!=phase.height ||
       w->raster_suppressed || w->atmosphere.active ||
       native_canvas_materials(w)!=phase.pixels || native_canvas_pixels(w)!=phase.display ||
       !native_cooperative_nonrendering())return 0;
    finish(phase.display==phase.pixels?NULL:phase.display);
    return 1;
}
#endif
