#if (defined(FA18_AMIGA_RTG040) || defined(FA18_AMIGA_FAST_CORE)) && defined(__GNUC__)
/* The GCC canvas uses its native divide path. Other modules keep
 * their reciprocal arithmetic. */
#define FA18_CANVAS_NATIVE_DIVIDE 1
#endif
#include "render/canvas.h"
#include "render/circle.h"
#include "render/canvas_span.h"
#include "render/m68k_memory.h"
#include "render/extended.h"
#include "game/globals.h"
#include "platform/cooperative.h"
#include "render/material_phase.h"
#include "render/chunky.h"
#include <stdlib.h>
#include <string.h>
#include "math/integer.h"
#include "game/records.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include "game/game_image.h"
#include "game/stream.h"
#ifdef FA18_AMIGA
typedef int32_t CanvasValue;
#else
typedef int64_t CanvasValue;
#endif

/* Original tuples have signed-word depth; near clipping inserts depth one.
 * Preserve the complete software-canvas quotient, including offscreen values,
 * while replacing its added long divides with exact reciprocal lookups. */
static inline int32_t project_ratio(int32_t numerator,int32_t depth) {
#ifdef FA18_AMIGA
    return native_divs32_16(numerator,(uint16_t)depth);
#else
    return numerator/depth;
#endif
}

#if defined(FA18_AMIGA) && defined(__GNUC__) && defined(__m68k__)
static inline void canvas_unpack_points(NativeCanvasPoint *output,const Point3 *input,
                                        unsigned count,unsigned shift) {
    unsigned remaining=count-1;int32_t coordinate;
    /* The source tuple has three signed words. The destination has three
     * signed longs. A word shift retains exactly the original low 16 bits. */
#if defined(FA18_AMIGA_RTG060)
    if(!shift) {
        __asm__ volatile("1:\n\t.rept 3\n\tmove.w (%[in])+,%[value]\n\t"
            "ext.l %[value]\n\tmove.l %[value],(%[out])+\n\t.endr\n\t"
            "dbra %[remaining],1b"
            : [in] "+&a"(input),[out] "+&a"(output),[remaining] "+&d"(remaining),[value] "=&d"(coordinate)
            : : "cc","memory");
        return;
    }
#endif
    __asm__ volatile("1:\n\t.rept 3\n\tmove.w (%[in])+,%[value]\n\t"
        "lsl.w %[shift],%[value]\n\text.l %[value]\n\tmove.l %[value],(%[out])+\n\t.endr\n\t"
        "dbra %[remaining],1b"
        : [in] "+&a"(input),[out] "+&a"(output),[remaining] "+&d"(remaining),[value] "=&d"(coordinate)
        : [shift] "d"(shift) : "cc","memory");
}

static inline void canvas_project_points(NativeCanvasScreen *output,const NativeCanvasPoint *input,
                                         unsigned count,int cx,int cy,int subpixel) {
    unsigned remaining=count-1;int32_t x,y,depth;
    /* Near clipping has proved positive signed-word depths and signed-word
     * coordinates. Multiply words, optionally retain eight fractional bits,
     * and divide by the same depth for both screen coordinates. */
#define PROJECT_POINTS(SCALE) \
    __asm__ volatile("1: move.w 2(%[in]),%[x]\n\tmove.w 6(%[in]),%[y]\n\t" \
        "moveq #0,%[depth]\n\tmove.w 10(%[in]),%[depth]\n\t" \
        "muls.w #160,%[x]\n\tmuls.w #90,%[y]\n\t" SCALE \
        "divs.l %[depth],%[x]\n\tdivs.l %[depth],%[y]\n\t" \
        "neg.l %[x]\n\tadd.l %[cx],%[x]\n\tneg.l %[y]\n\tadd.l %[cy],%[y]\n\t" \
        "move.l %[x],(%[out])+\n\tmove.l %[y],(%[out])+\n\tlea 12(%[in]),%[in]\n\t" \
        "dbra %[remaining],1b" \
        : [in] "+&a"(input),[out] "+&a"(output),[remaining] "+&d"(remaining), \
          [x] "=&d"(x),[y] "=&d"(y),[depth] "=&d"(depth) \
        : [cx] "d"(cx),[cy] "d"(cy) : "cc","memory")
    if(subpixel) {
        cx*=256;cy*=256;
        PROJECT_POINTS("asl.l #8,%[x]\n\tasl.l #8,%[y]\n\t");
    } else PROJECT_POINTS("");
#undef PROJECT_POINTS
}
#endif

/* Only RTG-040 adds a prepared-material parameter to these private calls. */
#if (defined(FA18_AMIGA_RTG040) || defined(FA18_AMIGA_FAST_CORE)) && defined(__GNUC__)
#define CANVAS_PREPARED_PARAMETER ,int prepared_materials
#define CANVAS_PREPARED_ARG(value) ,value
#else
#define CANVAS_PREPARED_PARAMETER
#define CANVAS_PREPARED_ARG(value)
#endif

/* Cache geometry, never a completed image or a colour operation. The key is
 * the complete shifted CLIP_INPUT tuple sequence used by crossing/project_ratio.
 * Replaying only the written scratch prefixes preserves later source owners
 * (including reuse_projection), and leaves old suffix/intersection bytes alone. */
#if (defined(FA18_AMIGA_RTG040) || defined(FA18_AMIGA_FAST_CORE)) && defined(__GNUC__)
#if defined(FA18_AMIGA_RTG060)
static int live_scene_canvas(const NativeWidescreen *w);
/* The live canvas only consumes projected vertices and the retained row
 * spans on a hit. Keep twice as many preparations in less Fast RAM. */
enum { CANVAS_GEOMETRY_SETS=512 };
#else
enum { CANVAS_GEOMETRY_SETS=256 };
#endif
enum { CANVAS_GEOMETRY_ENTRIES=2*CANVAS_GEOMETRY_SETS,
       CANVAS_GEOMETRY_INPUT=16,CANVAS_GEOMETRY_OUTPUT=32 };
typedef struct {uint16_t offset,count;} CanvasGeometrySpan;
typedef struct {
    unsigned valid,hash,count,height,subpixel,clipped_count,edge_count,first_y,last_y;
    NativeCanvasPoint input[CANVAS_GEOMETRY_INPUT];
    NativeCanvasScreen screen[CANVAS_GEOMETRY_OUTPUT];
#if !defined(FA18_AMIGA_RTG060)
    NativeCanvasPoint clipped[CANVAS_GEOMETRY_OUTPUT];
    NativeCanvasEdge edges[CANVAS_GEOMETRY_OUTPUT];
#endif
    CanvasGeometrySpan rows[200];
} CanvasGeometry;
static CanvasGeometry geometry_cache[CANVAS_GEOMETRY_ENTRIES];
static uint8_t geometry_next[CANVAS_GEOMETRY_SETS];
static uint32_t terrain_seen[CANVAS_GEOMETRY_ENTRIES];
static uint8_t terrain_seen_next[CANVAS_GEOMETRY_SETS];
static unsigned geometry_pending_hash;
static int geometry_busy;
static inline __attribute__((always_inline)) void geometry_copy(void *destination,const void *source,unsigned bytes) {
#if defined(__m68k__)
    native_m68k_copy_longs(destination,source,bytes>>2);
#else
    memcpy(destination,source,bytes);
#endif
}
static int geometry_equal(const NativeCanvasPoint *a,const NativeCanvasPoint *b,unsigned count) {
#if defined(__m68k__)
    return native_m68k_equal_longs(a,b,count*3u);
#else
    for(unsigned i=0;i<count;++i)if(a[i].x!=b[i].x || a[i].y!=b[i].y || a[i].z!=b[i].z)return 0;
    return 1;
#endif
}
#define CANVAS_GEOMETRY_PARAMETER ,CanvasGeometry *geometry
#define CANVAS_GEOMETRY_ARG(value) ,value
static int geometry_overlap(const void *a,size_t an,const void *b,size_t bn) {
    const uintptr_t x=(uintptr_t)a,y=(uintptr_t)b;
    return x>=y?x-y<bn:y-x<an;
}
static int geometry_eligible(NativeWidescreen *w,uint8_t *pixels,unsigned count) {
    if(geometry_busy || count>CANVAS_GEOMETRY_INPUT || w->width!=320 ||
       native_canvas_height(w)>200 || w->atmosphere.active ||
#if defined(FA18_AMIGA_RTG060)
       !live_scene_canvas(w))return 0;
#else
       !native_cooperative_geometry_stable())return 0;
#endif
    const size_t bytes=320u*native_canvas_height(w);
    /* Do not let an output write alter its owner or original source records.
     * The ordinary scanner continues to handle these unusual aliasing calls. */
    if(geometry_overlap(pixels,bytes,w,sizeof *w) &&
       pixels!=w->indices && pixels!=w->terrain)return 0;
    const uint8_t *source=native_storage_range(0xc00000u,0x80000u);
    return !geometry_overlap(w,sizeof *w,source,0x80000u) &&
        !geometry_overlap(pixels,bytes,source,0x80000u) &&
        !geometry_overlap(pixels,bytes,geometry_cache,sizeof geometry_cache) &&
        !geometry_overlap(w,sizeof *w,geometry_cache,sizeof geometry_cache);
}
static unsigned geometry_rotate(unsigned x) {return (x<<5)|(x>>27);}
static CanvasGeometry *geometry_entry(NativeWidescreen *w,unsigned count,int subpixel,int *hit) {
    unsigned hash=0x25c04050u^count^(native_canvas_height(w)<<8)^((unsigned)subpixel<<24);
    for(unsigned i=0;i<count;++i) {
        const NativeCanvasPoint p=w->scratch.input[i];
        hash=geometry_rotate(geometry_rotate(geometry_rotate(hash)^(unsigned)p.x)^(unsigned)p.y)^(unsigned)p.z;
    }
    /* Keep two candidates at each index so a second model using the same
     * index cannot continually evict the first one. Fold high bits into the
     * index, and still require every input vertex to match. */
    hash^=hash>>16;hash^=hash>>8;
    const unsigned set=hash&(CANVAS_GEOMETRY_SETS-1);
    CanvasGeometry *entries=&geometry_cache[2*set];
    *hit=0;
    for(unsigned i=0;i<2;++i) {
        CanvasGeometry *entry=&entries[i];
        if(entry->valid && entry->hash==hash && entry->count==count &&
           entry->height==native_canvas_height(w) && entry->subpixel==(unsigned)subpixel &&
           geometry_equal(entry->input,w->scratch.input,count)) {
            geometry_next[set]=(uint8_t)(i^1u);*hit=1;return entry;
        }
    }
    if(w->raster_suppressed)return NULL;
    /* Moving terrain usually never repeats an entire projected polygon.
     * Remember two recent fingerprints before recording its full row list.
     * A fingerprint collision can admit a cold entry, but a real hit still
     * requires the complete geometry key above. */
    if(subpixel && terrain_seen[2*set]!=hash && terrain_seen[2*set+1]!=hash) {
        terrain_seen[2*set+terrain_seen_next[set]]=hash;
        terrain_seen_next[set]^=1;
        return NULL;
    }
    const unsigned next=!entries[0].valid?0u:!entries[1].valid?1u:geometry_next[set];
    geometry_next[set]=(uint8_t)(next^1u);geometry_pending_hash=hash;
    return &entries[next];
}
#else
#define CANVAS_GEOMETRY_PARAMETER
#define CANVAS_GEOMETRY_ARG(value)
#endif

static NativeWidescreen *active;
NativeWidescreen *native_canvas_current(void) { return active; }
NativeWidescreen *native_canvas_bind(NativeWidescreen *w) {
    NativeWidescreen *previous=active;active=w;return previous;
}
static int polygon_colours(uint8_t colours[16]) {
    const int given=((int16_t)((uint16_t)native_game_image.line_style))>=0;
    if(given && ((uint16_t)native_game_image.poly_complement)) {
        for(unsigned value=0;value<16;++value) colours[value]=(uint8_t)((value&~4u)|((value&8u)>>1));
        return 1;
    }
    const unsigned colour=given?((uint16_t)native_game_image.line_style):native_game_image.current_colour;
    const unsigned complement=given?((uint16_t)(native_game_image.poly_complement >> 16)):(((uint16_t)(native_game_image.poly_complement >> 16))&1u?15u:0u);
    const unsigned planes=((uint8_t)(native_game_image.line_style >> 16))&15u;
    if(planes==15u && !(complement&15u)) {memset(colours,(int)(colour&15u),16);return 0;}
    for(unsigned value=0;value<16;++value)
        colours[value]=(uint8_t)(((value&(~planes|complement))|(colour&planes&~complement))^(planes&complement));
    return 0;
}
#if (defined(FA18_AMIGA_RTG040) || defined(FA18_AMIGA_FAST_CORE)) && defined(__GNUC__)
/* The unfogged span kernels need only this affine colour operation. Build
 * the sixteen-entry map only if a general per-pixel walk is required. */
static inline __attribute__((always_inline)) int polygon_masks(uint32_t *keep,uint32_t *flip) {
    const int given=((int16_t)((uint16_t)native_game_image.line_style))>=0;
    if(given && ((uint16_t)native_game_image.poly_complement)) {
        *keep=UINT32_C(0x0b0b0b0b);*flip=0;return 1;
    }
    const unsigned colour=given?((uint16_t)native_game_image.line_style):native_game_image.current_colour;
    const unsigned complement=given?((uint16_t)(native_game_image.poly_complement >> 16)):(((uint16_t)(native_game_image.poly_complement >> 16))&1u?15u:0u);
    const unsigned planes=((uint8_t)(native_game_image.line_style >> 16))&15u;
    *keep=native_canvas_byte_lanes((~planes|complement)&15u);
    *flip=native_canvas_byte_lanes(((colour&planes&~complement)^(planes&complement))&15u);
    return 0;
}
#endif
static int canvas_line(NativeWidescreen *w,uint8_t *pixels,int32_t x0,int32_t y0,int32_t x1,int32_t y1);
static int canvas_plot(NativeWidescreen *w,uint8_t *pixels,int32_t x,int32_t y,int pair,int rows);
static void colour_pixel(NativeWidescreen *w,uint8_t *pixels,unsigned x,unsigned y,const uint8_t colours[16]) {
    if(w->raster_suppressed) return;
    const unsigned at=y*w->width+x;
    if(w->atmosphere.active) {
        const uint8_t value=colours[native_canvas_materials(w)[at]&15u];
        native_canvas_materials(w)[at]=value;
        if(!native_atmosphere_visible(&w->atmosphere,x,y)) return;
        native_canvas_pixels(w)[at]=w->atmosphere.ground_mode?
            native_atmosphere_ground_colour(value,w->ground_fog[at]):
            native_atmosphere_model_colour(value,w->atmosphere.primitive_fog_q12,w->ground_fog[at],
                (int)x-w->atmosphere.cx,(int)y-w->atmosphere.cy);
    } else pixels[at]=colours[pixels[at]&15u];
}
static int pixel(NativeWidescreen *w,uint8_t *pixels,int x,int y,const uint8_t colours[16]) {
    if(x<0 || x>=(int)w->width || y<0 || y>=(int)native_canvas_height(w)) return 0;
    colour_pixel(w,pixels,(unsigned)x,(unsigned)y,colours);return 1;
}
/* Two-intersection rows share the existing intersection scratch. Leave
 * edge DDAs untouched so a third crossing can retain the general walk. */
static int paired_rows(NativeCanvasScratch *s,unsigned edge_count,int first_y,int last_y) {
    for(int y=first_y;y<=last_y;++y) s->intersections[3*y]=0;
    for(unsigned i=0;i<edge_count;++i) {
        const NativeCanvasEdge *edge=&s->edges[i];
        uint32_t quotient=edge->quotient,remainder=edge->remainder;
        const uint32_t step=edge->quotient_step,part=edge->remainder_step,denominator=edge->denominator;
        const uint32_t origin=(uint32_t)edge->origin;
        const int negative=edge->negative,descending=edge->descending;
        int32_t *row=s->intersections+3*edge->first;
        for(unsigned y=edge->first;y<=edge->last;++y,row+=3) {
            if(row[0]==2) return 0;
            const int32_t x=(int32_t)(origin+(negative?0u-quotient:quotient));
            if(!row[0]) row[1]=x;
            else if(x<row[1]) {row[2]=row[1];row[1]=x;}
            else row[2]=x;
            ++row[0];
            if(y<edge->last) {
                if(descending) {
                    quotient-=step;
                    if(remainder<part) {--quotient;remainder+=denominator-part;}
                    else remainder-=part;
                } else {
                    quotient+=step;
                    if(remainder>=denominator-part) {++quotient;remainder-=denominator-part;}
                    else remainder+=part;
                }
            }
        }
    }
    return 1;
}
/* Original general row walk. The suppressed renderer shares this with the
 * ordinary scan so its retained intersections and edge phases stay exact. */
static inline unsigned general_intersections(NativeCanvasScratch *s,unsigned edge_count,int y) {
    unsigned edges=0;
    for(unsigned i=0;i<edge_count;++i) {
        NativeCanvasEdge *edge=&s->edges[i];
        if((unsigned)y>=edge->first && (unsigned)y<=edge->last) {
            const int32_t x=(int32_t)((uint32_t)edge->origin+
                (edge->negative?0u-edge->quotient:edge->quotient));
            unsigned j=edges++;
            while(j && s->intersections[j-1]>x) {s->intersections[j]=s->intersections[j-1];--j;}
            s->intersections[j]=x;
            if((unsigned)y<edge->last) {
                if(edge->descending) {
                    edge->quotient-=edge->quotient_step;
                    if(edge->remainder<edge->remainder_step) {
                        --edge->quotient;edge->remainder+=edge->denominator-edge->remainder_step;
                    } else edge->remainder-=edge->remainder_step;
                } else {
                    edge->quotient+=edge->quotient_step;
                    if(edge->remainder>=edge->denominator-edge->remainder_step) {
                        ++edge->quotient;edge->remainder-=edge->denominator-edge->remainder_step;
                    } else edge->remainder+=edge->remainder_step;
                }
            }
        }
    }
    return edges;
}
#if (defined(FA18_AMIGA_RTG040) || defined(FA18_AMIGA_FAST_CORE)) && defined(__GNUC__)
/* paired_rows has already proved at most two crossings on each row.
 * Keep unfogged spans independent of the atmosphere/per-pixel branches. */
static int paired_spans(uint8_t *pixels,unsigned width,const int32_t *rows,
    int first_y,int last_y,int subpixel,int solid,uint32_t ink,uint32_t keep,uint32_t flip,int cross) {
    const int shift=subpixel?8:0,before=subpixel?127:0,after=subpixel?128:0;
    int drawn=0;
    if(solid) {
        for(int y=first_y;y<=last_y;++y) {
            if(!(y&15)) native_cooperative_poll();
            const int32_t *row=rows+3*y;
            if(row[0]!=2) continue;
            int first=(row[1]+before)>>shift,last=(row[2]-after)>>shift;
            if(first<0) first=0;if(last>=(int)width) last=(int)width-1;
            if(first<=last) {native_canvas_fill_span(pixels+y*width+first,(unsigned)(last-first+1),ink);drawn=1;}
        }
    } else {
        for(int y=first_y;y<=last_y;++y) {
            if(!(y&15)) native_cooperative_poll();
            const int32_t *row=rows+3*y;
            if(row[0]!=2) continue;
            int first=(row[1]+before)>>shift,last=(row[2]-after)>>shift;
            if(first<0) first=0;if(last>=(int)width) last=(int)width-1;
            if(first<=last) {native_canvas_map_span(pixels+y*width+first,(unsigned)(last-first+1),keep,flip,cross);drawn=1;}
        }
    }
    return drawn;
}
#endif


#if (defined(FA18_AMIGA_RTG040) || defined(FA18_AMIGA_FAST_CORE)) && defined(__GNUC__)
static int live_scene_canvas(const NativeWidescreen *w) {
    const NativeChunky *owner=native_chunky_current();
    return owner && owner->canvas==w && owner->live && owner->presented &&
        native_cooperative_nonrendering();
}
static int live_discarded_canvas(const NativeWidescreen *w) {
    return w->raster_suppressed && live_scene_canvas(w);
}
typedef struct {int last;uint32_t x,step,error,part,limit,direction;} CanvasScanEdge;
/* Adjacent map faces often traverse the same projected edge in opposite
 * directions. Retain the exact first-row division and step for that edge,
 * deriving the reversed directed quotient without another wide divide. */
typedef struct {
    unsigned valid;
    NativeCanvasScreen a,b;
    NativeCanvasEdge edge;
} MaterialEdgeMemo;
static MaterialEdgeMemo material_edges[128];
static MaterialEdgeMemo *material_edge_entry(NativeCanvasScreen a,NativeCanvasScreen b,unsigned first,unsigned last) {
    const NativeCanvasScreen low=a.y<b.y?a:b,high=a.y<b.y?b:a;
    unsigned hash=(unsigned)low.x^geometry_rotate((unsigned)low.y);
    hash=geometry_rotate(hash)^(unsigned)high.x;
    hash=geometry_rotate(hash)^(unsigned)high.y^(first<<8)^last;
    hash^=hash>>16;hash^=hash>>8;
    return &material_edges[hash&127u];
}
static int material_edge_restore(const MaterialEdgeMemo *memo,NativeCanvasScreen a,NativeCanvasScreen b,
                                 unsigned first,unsigned last,NativeCanvasEdge *edge) {
    if(!memo->valid || memo->edge.first!=first || memo->edge.last!=last)return 0;
    if(memo->a.x==a.x && memo->a.y==a.y && memo->b.x==b.x && memo->b.y==b.y) {
        *edge=memo->edge;return 1;
    }
    if(memo->a.x!=b.x || memo->a.y!=b.y || memo->b.x!=a.x || memo->b.y!=a.y)return 0;
    *edge=memo->edge;
    const uint32_t span=b.x<a.x?(uint32_t)a.x-(uint32_t)b.x:(uint32_t)b.x-(uint32_t)a.x;
    edge->origin=a.x;edge->negative=b.x<a.x;edge->descending=b.y<a.y;
    edge->quotient=span-edge->quotient-(edge->remainder!=0);
    if(edge->remainder)edge->remainder=edge->denominator-edge->remainder;
    return 1;
}
static inline __attribute__((always_inline)) void scan_edge_start(CanvasScanEdge *to,const NativeCanvasEdge *edge) {
    const int negative=edge->negative^edge->descending;
    to->last=(int)edge->last;
    to->x=(uint32_t)edge->origin+(edge->negative?0u-edge->quotient:edge->quotient);
    to->step=negative?0u-edge->quotient_step:edge->quotient_step;
    to->direction=negative?UINT32_MAX:1u;
    to->error=edge->descending?edge->denominator-1u-edge->remainder:edge->remainder;
    to->part=edge->remainder_step;to->limit=edge->denominator-edge->remainder_step;
}
static inline __attribute__((always_inline)) void scan_edge_next(CanvasScanEdge *edge) {
    edge->x+=edge->step;
    if(edge->error>=edge->limit) {edge->x+=edge->direction;edge->error-=edge->limit;}
    else edge->error+=edge->part;
}
/* Advance one exact directed edge at a time. Keeping both complete DDAs
 * live in the paired loop exceeds the 68k data registers. These two small
 * row lists keep each edge's quotient and remainder in registers. */
static void scan_material_edge(int32_t *rows,const NativeCanvasEdge *edge) {
    CanvasScanEdge scan;scan_edge_start(&scan,edge);
    int32_t *out=rows+edge->first;
    unsigned remaining=edge->last-edge->first;
#if defined(FA18_AMIGA) && defined(__m68k__)
    /* Fractional Y is 90*256 times a signed word divided by positive
     * depth. Its largest edge denominator is below 2^31, so the sum of
     * two remainders cannot overflow an unsigned long. */
    __asm__ volatile(
        "1: move.l %[x],(%[out])+\n\tadd.l %[step],%[x]\n\t"
        "add.l %[part],%[error]\n\tcmp.l %[denominator],%[error]\n\tbcs.s 2f\n\t"
        "sub.l %[denominator],%[error]\n\tadd.l %[direction],%[x]\n"
        "2: dbra %[remaining],1b"
        : [out] "+&a"(out),[x] "+&d"(scan.x),[error] "+&d"(scan.error),
          [remaining] "+&d"(remaining)
        : [step] "d"(scan.step),[denominator] "d"(edge->denominator),[direction] "d"(scan.direction),
          [part] "d"(scan.part)
        : "cc","memory");
#else
    do {*out++=(int32_t)scan.x;scan_edge_next(&scan);}while(remaining--);
#endif
}
static int scan_material_edges(NativeCanvasScratch *s,unsigned edge_count,unsigned first,unsigned last) {
    int32_t rows[2][200];
    for(unsigned i=0;i<edge_count;++i) {
        const NativeCanvasEdge *edge=&s->edges[i];
        scan_material_edge(rows[edge->descending],edge);
    }
    return native_material_map_edges(rows[0],rows[1],first,last);
}
/* A nonmonotone map face can have more than two crossings. Walk each
 * directed edge once in the existing register-resident DDA, then merge
 * the small per-row crossing lists. If a row exceeds this compact storage,
 * the original row scanner still owns the complete unchanged edge set. */
enum { MATERIAL_ROW_CROSSINGS=8 };
typedef struct {
    uint8_t count[200];
    int32_t x[200][MATERIAL_ROW_CROSSINGS];
} MaterialCrossings;
static int collect_material_crossings(NativeCanvasScratch *s,unsigned edge_count,unsigned first,unsigned last,
                                      MaterialCrossings *rows) {
    memset(rows->count+first,0,last-first+1);
#if defined(FA18_AMIGA_RTG060) && defined(__m68k__)
    for(unsigned i=0;i<edge_count;++i) {
        const NativeCanvasEdge *edge=&s->edges[i];
        CanvasScanEdge scan;scan_edge_start(&scan,edge);
        uint8_t *counts=rows->count+edge->first;
        int32_t (*crossings)[MATERIAL_ROW_CROSSINGS]=rows->x+edge->first;
        unsigned remaining=edge->last-edge->first,index;
        /* Walk each edge directly into the row's next free crossing.
         * A ninth crossing declines before any live edge or pixel write. */
        __asm__ volatile(
            "moveq #0,%[index]\n"
            "1: move.b (%[counts]),%[index]\n\tcmpi.b #8,%[index]\n\tbeq.s 3f\n\t"
            "move.l %[x],(%[crossings],%[index].l*4)\n\taddq.b #1,(%[counts])+\n\t"
            "lea 32(%[crossings]),%[crossings]\n\t"
            "add.l %[step],%[x]\n\tadd.l %[part],%[error]\n\t"
            "cmp.l %[denominator],%[error]\n\tbcs.s 2f\n\t"
            "sub.l %[denominator],%[error]\n\tadd.l %[direction],%[x]\n"
            "2: dbra %[remaining],1b\n3:"
            : [counts] "+&a"(counts),[crossings] "+&a"(crossings),
              [x] "+&d"(scan.x),[error] "+&d"(scan.error),
              [remaining] "+&d"(remaining),[index] "=&d"(index)
            : [step] "d"(scan.step),[denominator] "d"(edge->denominator),
              [direction] "d"(scan.direction),[part] "d"(scan.part)
            : "cc","memory");
        if((uint16_t)remaining!=UINT16_MAX)return 0;
    }
#else
    int32_t values[200];
    for(unsigned i=0;i<edge_count;++i) {
        const NativeCanvasEdge *edge=&s->edges[i];
        scan_material_edge(values,edge);
        for(unsigned y=edge->first;y<=edge->last;++y) {
            const unsigned count=rows->count[y];
            if(count==MATERIAL_ROW_CROSSINGS)return 0;
            rows->x[y][count]=values[y];rows->count[y]=(uint8_t)(count+1);
        }
    }
#endif
    return 1;
}
static void sort_material_crossings(int32_t *x,unsigned count) {
    for(unsigned i=1;i<count;++i) {
        const int32_t value=x[i];unsigned at=i;
        while(at && x[at-1]>value) {x[at]=x[at-1];--at;}
        x[at]=value;
    }
}
static int scan_general_material_edges(NativeCanvasScratch *s,unsigned edge_count,unsigned first,unsigned last,int *drawn) {
    MaterialCrossings rows;
    if(!collect_material_crossings(s,edge_count,first,last,&rows))return 0;
    *drawn=0;
    for(unsigned y=first;y<=last;++y) {
        if(!(y&15u))native_cooperative_poll();
        int32_t *x=rows.x[y];const unsigned count=rows.count[y];
        sort_material_crossings(x,count);
        for(unsigned i=0;i+1<count;i+=2) {
            int lo=(x[i]+127)>>8,hi=(x[i+1]-128)>>8;
            if(lo<0)lo=0;if(hi>=320)hi=319;
            if(lo<=hi) {native_material_map_row(y,(unsigned)lo,(unsigned)hi+1);*drawn=1;}
        }
    }
    return 1;
}
/* Differential oracle for the retained directed row scanner. */
int native_canvas_general_scan_check(void) {
    NativeCanvasScratch *scratch=malloc(sizeof *scratch);
    MaterialCrossings *rows=malloc(sizeof *rows);
    if(!scratch || !rows) {free(scratch);free(rows);return 0;}
    uint32_t random=0x874a5be1u;
    int good=1;
    for(unsigned test=0;test<1024 && good;++test) {
        unsigned edge_count=2+test%12;
        NativeCanvasEdge original[13];
        unsigned counts[200]={0};
        for(unsigned i=0;i<edge_count;++i) {
            random=random*1664525u+1013904223u;
            unsigned first=(random>>16)%150u;
            if(test&1u)first%=8u;
            random=random*1664525u+1013904223u;
            unsigned last=first+((random>>16)%(200u-first));
            if(test&1u)last=199u-last%8u;
            random=random*1664525u+1013904223u;
            const uint32_t denominator=1+(random>>8);
            random=random*1664525u+1013904223u;
            NativeCanvasEdge *edge=&original[i];
            *edge=(NativeCanvasEdge){.first=first,.last=last,
                .origin=(int32_t)((int)(random>>16)-32768)*4,
                .negative=(int)(random&1u),.descending=(int)((random>>1)&1u),
                .denominator=denominator,.quotient=(random>>8)&65535u,
                .remainder=random%denominator,.quotient_step=(random>>24),
                .remainder_step=(random>>1)%denominator};
            for(unsigned y=first;y<=last;++y)++counts[y];
        }
        memcpy(scratch->edges,original,edge_count*sizeof original[0]);
        int fits=1;for(unsigned y=0;y<200;++y)if(counts[y]>MATERIAL_ROW_CROSSINGS)fits=0;
        if(collect_material_crossings(scratch,edge_count,0,199,rows)!=fits ||
           memcmp(scratch->edges,original,edge_count*sizeof original[0])) {good=0;break;}
        if(!fits)continue;
        for(unsigned y=0;y<200;++y) {
            const unsigned count=general_intersections(scratch,edge_count,(int)y);
            sort_material_crossings(rows->x[y],rows->count[y]);
            if(count!=rows->count[y] || memcmp(scratch->intersections,rows->x[y],count*sizeof(int32_t))) {
                good=0;break;
            }
        }
    }
    free(rows);free(scratch);return good;
}
/* Scene terrain materials were initialized by native_terrain_background.
 * Every intervening map operation returns four-bit values. For this specific
 * mask/ink, (material & 13) ^ 2 is therefore exactly material | 2. */
static inline __attribute__((always_inline)) void set_material_bit_span(uint8_t *p,unsigned count) {
    if(native_material_owner && native_material_map(p,count))return;
    while(count && ((uintptr_t)p&3u)) {*p++|=2u;--count;}
#if defined(__m68k__)
    unsigned blocks=count>>5;
    if(blocks) {
        uint8_t *out=p;
        __asm__ volatile("1:\n\t.rept 8\n\tor.l %2,(%0)+\n\t.endr\n\tsubq.l #1,%1\n\tbne 1b"
            :"+a"(out),"+&d"(blocks):"d"(UINT32_C(0x02020202)):"cc","memory");
        p+=count&~31u;count&=31u;
    }
#endif
    while(count>=4) {native_canvas_span_store(p,native_canvas_span_load(p)|UINT32_C(0x02020202));p+=4;count-=4;}
    while(count) {*p++|=2u;--count;}
}

static inline __attribute__((always_inline)) int geometry_spans(uint8_t *pixels,const CanvasGeometry *geometry,
    int solid,int material,uint32_t keep,uint32_t flip,int cross) {
    int drawn=0;
    for(unsigned y=geometry->first_y;y<=geometry->last_y;++y) {
        if(!(y&15))native_cooperative_poll();
        const CanvasGeometrySpan span=geometry->rows[y];
        if(span.count) {
            if(material==2) {
                const unsigned first=span.offset-320u*y;
                native_material_map_row(y,first,first+span.count);
            } else {
                uint8_t *out=pixels+span.offset;
                if(solid)native_canvas_fill_span(out,span.count,flip);
                else if(material)set_material_bit_span(out,span.count);
                else native_canvas_map_span(out,span.count,keep,flip,cross);
            }
            drawn=1;
        }
    }
    return drawn;
}
static int geometry_draw(NativeWidescreen *w,uint8_t *pixels,CanvasGeometry *geometry,int prepared_materials) {
    NativeCanvasScratch *s=&w->scratch;
    geometry_copy(s->screen,geometry->screen,geometry->clipped_count*sizeof s->screen[0]);
#if !defined(FA18_AMIGA_RTG060)
    geometry_copy(s->clipped,geometry->clipped,geometry->clipped_count*sizeof s->clipped[0]);
    const int discarded=live_discarded_canvas(w);
    if(!discarded)geometry_copy(s->edges,geometry->edges,geometry->edge_count*sizeof s->edges[0]);
#endif
    ++w->polygons;
    if(w->raster_suppressed) {
        /* Reuse projection and the initial edge DDAs, then advance exactly
         * the rows the original suppressed walk would visit. Its first
         * covered span returns immediately without publishing any pixels. */
        native_material_sync();
        for(unsigned y=geometry->first_y;y<=geometry->last_y;++y) {
            if(!(y&15u)) native_cooperative_poll();
#if !defined(FA18_AMIGA_RTG060)
            if(!discarded)general_intersections(s,geometry->edge_count,(int)y);
#endif
            if(geometry->rows[y].count)return 1;
        }
        return 0;
    }
    uint32_t keep,flip;const int cross=polygon_masks(&keep,&flip);
    if(!cross && !keep)return geometry_spans(pixels,geometry,1,0,0,flip,0);
    if(prepared_materials && geometry->subpixel && !cross &&
       keep==UINT32_C(0x0d0d0d0d) && flip==UINT32_C(0x02020202)) {
        if(native_material_map_ready(pixels,w->width,native_canvas_height(w)))
            return geometry_spans(pixels,geometry,0,2,0,0,0);
        return geometry_spans(pixels,geometry,0,1,0,0,0);
    }
    return geometry_spans(pixels,geometry,0,0,keep,flip,cross);
}

/* Keep two exact edge DDAs live along the validated monotone chains. Compile
 * common opaque integer and mapped fractional loops with fixed mode bits.
 * Original game storage, canvas scratch and descriptors stay intact. */
static inline __attribute__((always_inline)) int scan_row_loop(NativeCanvasScratch *s,unsigned edge_count,
    uint8_t *pixels,unsigned width,int first_y,int last_y,int subpixel,int solid,
    uint32_t ink,uint32_t keep,uint32_t flip,int cross,int set_material_bit,const unsigned starts[2],int *drawn,
    CanvasGeometry *geometry) {
    unsigned ia=starts[0],ib=starts[1];CanvasScanEdge a,b;
    scan_edge_start(&a,&s->edges[ia]);scan_edge_start(&b,&s->edges[ib]);
    const int shift=subpixel?8:0,before=subpixel?127:0,after=subpixel?128:0;
    int result=0;
    int y=first_y;
    while(y<=last_y) {
        if(a.last<y) {if(++ia==edge_count)ia=0;scan_edge_start(&a,&s->edges[ia]);}
        if(b.last<y) {if(!ib)ib=edge_count;--ib;scan_edge_start(&b,&s->edges[ib]);}
        int stop=a.last<b.last?a.last:b.last;
        if(stop>last_y)stop=last_y;
        if(stop<y)stop=y;
        /* Edges entirely beyond opposite sides of the terrain viewport
         * cover whole rows. Their clamped DDAs are stationary, so record
         * complete row bands between the original audio service points. */
        if(set_material_bit==2 && !geometry && !a.step && !a.part && !b.step && !b.part &&
           (((int32_t)a.x<=128 && (int32_t)b.x>=(int32_t)(width-1)*256+128) ||
            ((int32_t)b.x<=128 && (int32_t)a.x>=(int32_t)(width-1)*256+128))) {
            while(y<=stop) {
                if(!(y&15))native_cooperative_poll();
                int end=(y|15)+1;
                if(end>stop+1)end=stop+1;
                native_material_map_full_rows((unsigned)y,(unsigned)end);
                y=end;
            }
            result=1;continue;
        }
        do {
            if(!(y&15))native_cooperative_poll();
            int32_t left=(int32_t)a.x,right=(int32_t)b.x;
            if(left>right) {int32_t t=left;left=right;right=t;}
            int first=(left+before)>>shift,last=(right-after)>>shift;
            if(first<0)first=0;if(last>=(int)width)last=(int)width-1;
            if(geometry) {
                geometry->rows[y].offset=first<=last?(uint16_t)(y*320+first):0;
                geometry->rows[y].count=first<=last?(uint16_t)(last-first+1):0;
            }
            if(first<=last) {
                if(set_material_bit==2)native_material_map_row((unsigned)y,(unsigned)first,(unsigned)last+1);
                else {
                    uint8_t *out=pixels+y*width+first;const unsigned count=(unsigned)(last-first+1);
                    if(solid)native_canvas_fill_span(out,count,ink);
                    else if(set_material_bit)set_material_bit_span(out,count);
                    else native_canvas_map_span(out,count,keep,flip,cross);
                }
                result=1;
            }
            scan_edge_next(&a);scan_edge_next(&b);
        } while(++y<=stop);
    }
    *drawn=result;return 1;
}
static __attribute__((noinline)) int scan_paired_edges(NativeCanvasScratch *s,unsigned edge_count,
    uint8_t *pixels,unsigned width,int first_y,int last_y,int subpixel,int solid,
    uint32_t ink,uint32_t keep,uint32_t flip,int cross,int prepared_materials,int *drawn,CanvasGeometry *geometry,
    unsigned height,unsigned clipped_count) {
    const uintptr_t output=(uintptr_t)pixels,scratch=(uintptr_t)s;
    if(output>=scratch?output-scratch<sizeof *s:scratch-output<(size_t)width*(last_y+1))return 0;
    unsigned starts[2]={0,0},counts[2]={0,0};
    for(unsigned i=0;i<edge_count;++i) {
        const NativeCanvasEdge *edge=&s->edges[i];const unsigned d=(unsigned)edge->descending;
        if(!counts[d] || edge->first<s->edges[starts[d]].first)starts[d]=i;
        ++counts[d];
    }
    if(!counts[0] || !counts[1])return 0;
    /* Ascending source edges run forward, descending edges backward. Each
     * chain must cover the visible rows once, without gaps or overlaps. */
    for(unsigned d=0;d<2;++d) {
        unsigned i=starts[d],row=(unsigned)first_y;
        for(unsigned n=counts[d];n;--n) {
            const NativeCanvasEdge *edge=&s->edges[i];
            if((unsigned)edge->descending!=d || edge->first!=row)return 0;
            row=edge->last+1;
            if(!d) {if(++i==edge_count)i=0;}
            else {if(!i)i=edge_count;--i;}
        }
        if(row!=(unsigned)last_y+1)return 0;
    }
    if(geometry) {
        geometry->hash=geometry_pending_hash;
        geometry->count=native_game_image.clip_input.count;geometry->height=height;geometry->subpixel=(unsigned)subpixel;
        geometry->clipped_count=clipped_count;
        geometry_copy(geometry->input,s->input,geometry->count*sizeof s->input[0]);
        geometry_copy(geometry->screen,s->screen,clipped_count*sizeof s->screen[0]);
        geometry->first_y=(unsigned)first_y;geometry->last_y=(unsigned)last_y;
        geometry->edge_count=edge_count;
#if !defined(FA18_AMIGA_RTG060)
        geometry_copy(geometry->clipped,s->clipped,clipped_count*sizeof s->clipped[0]);
        geometry_copy(geometry->edges,s->edges,edge_count*sizeof s->edges[0]);
#endif
        geometry->valid=1;
    }
    if(prepared_materials && !solid && subpixel && !cross &&
       keep==UINT32_C(0x0d0d0d0d) && flip==UINT32_C(0x02020202)) {
        if(native_material_map_ready(pixels,width,height)) {
            if(!geometry && (edge_count!=2 || s->edges[0].quotient_step ||
               s->edges[0].remainder_step || s->edges[1].quotient_step || s->edges[1].remainder_step)) {
                *drawn=scan_material_edges(s,edge_count,(unsigned)first_y,(unsigned)last_y);
                return 1;
            }
            return scan_row_loop(s,edge_count,pixels,width,first_y,last_y,1,0,0,0,0,0,2,starts,drawn,geometry);
        }
        return scan_row_loop(s,edge_count,pixels,width,first_y,last_y,1,0,0,0,0,0,1,starts,drawn,geometry);
    }
    if(solid && !subpixel)
        return scan_row_loop(s,edge_count,pixels,width,first_y,last_y,0,1,ink,0,0,0,0,starts,drawn,geometry);
    if(!solid && subpixel && !cross)
        return scan_row_loop(s,edge_count,pixels,width,first_y,last_y,1,0,0,keep,flip,0,0,starts,drawn,geometry);
    return scan_row_loop(s,edge_count,pixels,width,first_y,last_y,subpixel,solid,ink,keep,flip,cross,0,starts,drawn,geometry);
}
/* A discarded live model needs the exact coverage return for its source
 * command stream. One covered sample proves it without constructing the
 * private edge DDAs; a failed row retains the complete ordinary scanner.
 * The source polygon still projects and updates its canonical state. */
static int discarded_model_row(const NativeCanvasScreen *screen,unsigned count,int y,unsigned width) {
    int32_t crossings[CANVAS_GEOMETRY_OUTPUT];unsigned n=0;
    NativeCanvasScreen a=screen[count-1];
    for(unsigned i=0;i<count;++i) {
        const NativeCanvasScreen b=screen[i];
        if((a.y<y && b.y>=y) || (b.y<y && a.y>=y)) {
            const uint32_t dy=b.y<a.y?(uint32_t)a.y-(uint32_t)b.y:(uint32_t)b.y-(uint32_t)a.y;
            const uint32_t offset=y<a.y?(uint32_t)a.y-(uint32_t)y:(uint32_t)y-(uint32_t)a.y;
            const uint32_t dx=b.x<a.x?(uint32_t)a.x-(uint32_t)b.x:(uint32_t)b.x-(uint32_t)a.x;
            uint32_t remainder;
            const uint32_t q=native_muldiv32(dx,offset,dy,&remainder);
            const int32_t x=(int32_t)((uint32_t)a.x+(b.x<a.x?0u-q:q));
            unsigned at=n;
            while(at && crossings[at-1]>x) {crossings[at]=crossings[at-1];--at;}
            crossings[at]=x;++n;
        }
        a=b;
    }
    for(unsigned i=0;i+1<n;i+=2) {
        if(crossings[i+1]>=0 && crossings[i]<(int32_t)width)return 1;
    }
    return 0;
}
#endif

static int fill(NativeWidescreen *w,uint8_t *pixels,unsigned count,int subpixel CANVAS_PREPARED_PARAMETER CANVAS_GEOMETRY_PARAMETER) {
    NativeCanvasScratch *s=&w->scratch;
    uint8_t colours[16];int drawn=0;
    int32_t minx=s->screen[0].x,maxx=minx,miny=s->screen[0].y,maxy=miny;
    for(unsigned i=1;i<count;++i) {
        if(s->screen[i].x<minx) minx=s->screen[i].x;
        if(s->screen[i].x>maxx) maxx=s->screen[i].x;
        if(s->screen[i].y<miny) miny=s->screen[i].y;
        if(s->screen[i].y>maxy) maxy=s->screen[i].y;
    }
    /* prepare_polygon_to_row keeps distant/edge-on faces as lines or point pairs rather
     * than silently dropping a polygon whose projected area collapsed. */
    if(!subpixel) {
        const int32_t height=maxy-miny,width=maxx-minx;
        if(!(height>2?width>1:height==2?width>2:0)) {
            const int left=(int)(w->width-320)/2;
            if(height>2 || (height<2 && width>1))
                return canvas_line(w,pixels,minx-left,miny-NATIVE_VERTICAL_EXTRA,maxx-left,maxy-NATIVE_VERTICAL_EXTRA);
            return canvas_plot(w,pixels,(width?maxx:minx)-left,miny+1-NATIVE_VERTICAL_EXTRA,
                height==2 || width!=0,height==2?2:1);
        }
    }
    /* Every intersection lies inside these vertex bounds. Reject an empty
     * image before edge division/scan conversion, retaining the collapsed
     * face policy above and terrain's half-pixel sample centres. */
    const int32_t first_x=subpixel?128:0;
    const int32_t last_x=subpixel?((int32_t)w->width-1)*256+128:(int32_t)w->width-1;
    if(maxx<first_x || minx>last_x) return 0;
    /* The edge rule is min_y < sample_y <= max_y. */
    const CanvasValue low=subpixel?(((CanvasValue)miny-128)>>8)+1:(CanvasValue)miny+1;
    const CanvasValue high=subpixel?((CanvasValue)maxy-128)>>8:maxy;
    const int height=(int)native_canvas_height(w);
    int first_y=low<0?0:low>=height?height:(int)low;
    int last_y=high<0?-1:high>=height?height-1:(int)high;
    if(first_y>last_y) return 0;
#if (defined(FA18_AMIGA_RTG040) || defined(FA18_AMIGA_FAST_CORE)) && defined(__GNUC__)
    if(!subpixel && count<=CANVAS_GEOMETRY_OUTPUT && live_discarded_canvas(w)) {
        native_cooperative_poll();
        if(discarded_model_row(s->screen,count,first_y+(last_y-first_y)/2,w->width))return 1;
    }
    /* The live terrain owner only accumulates material bit one. If its
     * complete projected bounds are already covered, none of the face's
     * sample centres can change that union. Its independent source clip
     * still executes, and the host coverage return is unused by UPDATE_MAP. */
    if(prepared_materials && subpixel && native_material_owner==w && live_scene_canvas(w) &&
       native_material_map_ready(pixels,w->width,(unsigned)height)) {
        int first=(minx+127)>>8,last=((maxx-128)>>8)+1;
        if(first<0)first=0;
        if(last>320)last=320;
        if(first>=last)return 0;
        if(geometry) {
            /* A retained geometry entry needs its entire original row range. */
            if(native_material_contains_rect((unsigned)first_y,(unsigned)last_y,(unsigned)first,(unsigned)last)) {
                native_cooperative_poll();return 1;
            }
        } else {
            const int top=first_y,bottom=last_y;
            if(!native_material_uncovered_rows(&first_y,&last_y,(unsigned)first,(unsigned)last)) {
                native_cooperative_poll();return 1;
            }
            if(first_y!=top || last_y!=bottom)native_cooperative_poll();
        }
    }
#endif
#if defined(FA18_AMIGA) && defined(__GNUC__) && (defined(FA18_AMIGA_RTG040) || defined(FA18_AMIGA_FAST_CORE))
    const int memo_material_edges=prepared_materials && subpixel && native_material_owner==w &&
        !geometry_overlap(w,sizeof *w,material_edges,sizeof material_edges) &&
        !geometry_overlap(pixels,320u*(unsigned)height,material_edges,sizeof material_edges);
#endif
#if (defined(FA18_AMIGA_RTG040) || defined(FA18_AMIGA_FAST_CORE)) && defined(__GNUC__)
    int cross=0,solid=!w->atmosphere.active;
    uint32_t keep=0,flip=0;
    const int deferred_colours=!w->raster_suppressed && !w->atmosphere.active;
    if(deferred_colours) {
        cross=polygon_masks(&keep,&flip);colours[0]=(uint8_t)flip;
        solid=!cross && !keep;
    } else {
        cross=!w->raster_suppressed?polygon_colours(colours):0;
        if(!w->raster_suppressed) for(unsigned i=1;i<16;++i) if(colours[i]!=colours[0]) solid=0;
    }
#else
    const int cross=!w->raster_suppressed?polygon_colours(colours):0;
    int solid=!w->atmosphere.active;
    if(!w->raster_suppressed) for(unsigned i=1;i<16;++i) if(colours[i]!=colours[0]) solid=0;
    uint32_t keep=0,flip=0;
    if(!w->raster_suppressed && !w->atmosphere.active && !solid) {
        keep=native_canvas_byte_lanes(colours[15]^colours[0]);
        flip=native_canvas_byte_lanes(colours[0]);
    }
#endif
    /* With the current uniform model fog, each of the 16 possible material
     * results has one shade for the complete primitive. Retain the per-pixel
     * route when ground distance, ordered phase or HUD occlusion is needed. */
    const int model_shades=w->atmosphere.active && !w->atmosphere.ground_mode &&
        !w->atmosphere.occluded && !ATM_ORDERED_DITHER && !ATM_DIRECTIONAL_FOG;
    uint8_t shades[16];
    if(model_shades && !w->raster_suppressed) for(unsigned i=0;i<16;++i)
        shades[i]=native_atmosphere_model_colour(colours[i],w->atmosphere.primitive_fog_q12,0,0,0);
    /* Divide at each edge's first visible row, then carry quotient/remainder.
     * Keep the original directed endpoint and truncation toward zero: simply
     * reversing an edge would move fractional intersections by one pixel. */
    unsigned edge_count=0;
    NativeCanvasScreen a=s->screen[count-1];
    for(unsigned i=0;i<count;++i) {
        const NativeCanvasScreen b=s->screen[i];
        if(a.y!=b.y) {
            const int32_t bottom=a.y<b.y?a.y:b.y,top=a.y>b.y?a.y:b.y;
            CanvasValue first=subpixel?(((CanvasValue)bottom-128)>>8)+1:(CanvasValue)bottom+1;
            CanvasValue last=subpixel?((CanvasValue)top-128)>>8:top;
            if(first<first_y) first=first_y;if(last>last_y) last=last_y;
            if(first<=last) {
                NativeCanvasEdge *edge=&s->edges[edge_count++];
                const CanvasValue dy=(CanvasValue)b.y-a.y;
#if defined(FA18_AMIGA) && defined(__GNUC__) && (defined(FA18_AMIGA_RTG040) || defined(FA18_AMIGA_FAST_CORE))
                if(prepared_materials && subpixel && !w->atmosphere.active) {
                    const int32_t right=(int32_t)(w->width-1)*256+128;
                    const int outside_left=a.x<128 && b.x<128;
                    if(outside_left || (a.x>right && b.x>right)) {
                        /* Every intersection of this edge is beyond the same
                         * sample-centre boundary. Saturation there preserves
                         * the visible even-odd spans, and needs no wide divide. */
                        *edge=(NativeCanvasEdge){.first=(unsigned)first,.last=(unsigned)last,
                            .origin=outside_left?0:(int32_t)w->width*256,
                            .denominator=1,.descending=dy<0};
                        a=b;continue;
                    }
                }
#endif
#ifndef FA18_AMIGA
                const CanvasValue dx=(CanvasValue)b.x-a.x;
                const uint32_t width=(uint32_t)(dx<0?-dx:dx);
#endif
                const uint32_t denominator=(uint32_t)(dy<0?-dy:dy);
                const CanvasValue offset=(subpixel?first*256+128:first)-a.y;
#ifdef FA18_AMIGA
#if defined(__GNUC__) && (defined(FA18_AMIGA_RTG040) || defined(FA18_AMIGA_FAST_CORE))
                MaterialEdgeMemo *memo=NULL;
                if(memo_material_edges) {
                    memo=material_edge_entry(a,b,(unsigned)first,(unsigned)last);
                    if(material_edge_restore(memo,a,b,(unsigned)first,(unsigned)last,edge)) {a=b;continue;}
                }
#endif
                edge->first=(unsigned)first;edge->last=(unsigned)last;edge->origin=a.x;
                edge->negative=b.x<a.x;edge->descending=dy<0;edge->denominator=denominator;
                const uint32_t span=b.x<a.x?(uint32_t)a.x-(uint32_t)b.x:(uint32_t)b.x-(uint32_t)a.x;
                edge->quotient=native_muldiv32(span,(uint32_t)(dy<0?-offset:offset),denominator,&edge->remainder);
                edge->quotient_step=edge->remainder_step=0;
                if(first<last) edge->quotient_step=native_muldiv32(span,subpixel?256u:1u,
                    denominator,&edge->remainder_step);
#if defined(__GNUC__) && (defined(FA18_AMIGA_RTG040) || defined(FA18_AMIGA_FAST_CORE))
                if(memo) {*memo=(MaterialEdgeMemo){1,a,b,*edge};}
#endif
#else
                const uint64_t numerator=(uint64_t)width*(uint32_t)(dy<0?-offset:offset);
                edge->first=(unsigned)first;edge->last=(unsigned)last;edge->origin=a.x;
                edge->negative=dx<0;edge->descending=dy<0;edge->denominator=denominator;
                edge->quotient=(uint32_t)(numerator/denominator);
                edge->remainder=(uint32_t)(numerator-(uint64_t)edge->quotient*denominator);
                edge->quotient_step=edge->remainder_step=0;
                if(first<last) {
                    const uint64_t advance=(uint64_t)width*(subpixel?256:1);
                    edge->quotient_step=(uint32_t)(advance/denominator);
                    edge->remainder_step=(uint32_t)(advance-(uint64_t)edge->quotient_step*denominator);
                }
#endif
            }
        }
        a=b;
    }
    /* Three scratch words per row fit the compact RTG canvas. Larger or
     * multi-crossing polygons retain the original general scan. */
#if (defined(FA18_AMIGA_RTG040) || defined(FA18_AMIGA_FAST_CORE)) && defined(__GNUC__)
    if(!w->raster_suppressed && !w->atmosphere.active && height<=200 &&
       scan_paired_edges(s,edge_count,pixels,w->width,first_y,last_y,subpixel,
           solid,native_canvas_byte_lanes(colours[0]),keep,flip,cross,prepared_materials,&drawn,geometry,(unsigned)height,count))return drawn;
    /* A nonmonotone map face can still accumulate its clipped even-odd
     * spans in the material phase. Other general scanners observe pixels. */
    const int deferred_map=prepared_materials && subpixel && !w->raster_suppressed &&
        !w->atmosphere.active && !cross && keep==UINT32_C(0x0d0d0d0d) &&
        flip==UINT32_C(0x02020202) && native_material_map_ready(pixels,w->width,(unsigned)height);
    if(!deferred_map)native_material_sync();
    else if(live_scene_canvas(w) && height<=200 && scan_general_material_edges(s,edge_count,(unsigned)first_y,(unsigned)last_y,&drawn))return drawn;
#endif
    const int paired=!w->raster_suppressed && height<=NATIVE_CANVAS_CLIPPED/3 &&
        paired_rows(s,edge_count,first_y,last_y);
#if (defined(FA18_AMIGA_RTG040) || defined(FA18_AMIGA_FAST_CORE)) && defined(__GNUC__)
    if(paired && !w->atmosphere.active && !deferred_map)
        return paired_spans(pixels,w->width,s->intersections,first_y,last_y,subpixel,
            solid,native_canvas_byte_lanes(colours[0]),keep,flip,cross);
#endif
#if (defined(FA18_AMIGA_RTG040) || defined(FA18_AMIGA_FAST_CORE)) && defined(__GNUC__)
    if(deferred_colours) for(unsigned i=0;i<16;++i)
        colours[i]=native_canvas_span_byte((uint8_t)i,keep,flip,cross);
#endif
    for(int y=first_y;y<=last_y;++y) {
        if(!(y&15)) native_cooperative_poll();
        int32_t *intersections=paired?s->intersections+3*y+1:s->intersections;
        unsigned edges=paired?(unsigned)s->intersections[3*y]:general_intersections(s,edge_count,y);
        for(unsigned i=0;i+1<edges;i+=2) {
            int first=subpixel?(intersections[i]+127)>>8:intersections[i];
            int last=subpixel?(intersections[i+1]-128)>>8:intersections[i+1];
            if(first<0) first=0;
            if(last>=(int)w->width) last=(int)w->width-1;
            if(first>last) continue;
            /* Only coverage is observable without a raster: one covered span
             * establishes the same return as filling every remaining row. */
            if(w->raster_suppressed) return 1;
#if (defined(FA18_AMIGA_RTG040) || defined(FA18_AMIGA_FAST_CORE)) && defined(__GNUC__)
            if(deferred_map) {
                native_material_map_row((unsigned)y,(unsigned)first,(unsigned)last+1);
                drawn=1;continue;
            }
#endif
            if(solid) {native_canvas_fill_span(pixels+y*w->width+first,(unsigned)(last-first+1),native_canvas_byte_lanes(colours[0]));drawn=1;}
            else if(!w->atmosphere.active) {
                /* Apply the same colour-component operation to four indexed
                 * pixels at once; alignment bytes and clipped tails are exact. */
                native_canvas_map_span(pixels+y*w->width+first,(unsigned)(last-first+1),keep,flip,cross);
                drawn=1;
            }
            else if(model_shades) {
                uint8_t *materials=native_canvas_materials(w)+y*w->width;
                uint8_t *output=native_canvas_pixels(w)+y*w->width;
                for(int x=first;x<=last;++x) {
                    const unsigned material=materials[x]&15u;
                    materials[x]=colours[material];output[x]=shades[material];
                }
                drawn=1;
            }
            else for(int x=first;x<=last;++x) {colour_pixel(w,pixels,(unsigned)x,(unsigned)y,colours);drawn=1;}
        }
    }
    return drawn;
}
static NativeCanvasPoint crossing(NativeCanvasPoint a,NativeCanvasPoint b) {
    /* Near-clipped endpoints stay signed words. Their difference times the
     * crossing distance fits an unsigned 32-bit product, including -32768. */
    const int32_t factor=1-a.z,denominator=b.z-a.z;
    const uint32_t distance=(uint32_t)(factor<0?-factor:factor);
    const uint32_t divisor=(uint32_t)(denominator<0?-denominator:denominator);
    const int32_t dx=b.x-a.x,dy=b.y-a.y;
    uint32_t x,y;
#ifdef FA18_AMIGA
    uint32_t remainder;
    x=native_divu32_16((uint32_t)(dx<0?-dx:dx)*distance,(uint16_t)divisor,&remainder);
    y=native_divu32_16((uint32_t)(dy<0?-dy:dy)*distance,(uint16_t)divisor,&remainder);
#else
    x=(uint32_t)(dx<0?-dx:dx)*distance/divisor;
    y=(uint32_t)(dy<0?-dy:dy)*distance/divisor;
#endif
    return (NativeCanvasPoint){a.x+(dx<0?-(int32_t)x:(int32_t)x),
        a.y+(dy<0?-(int32_t)y:(int32_t)y),1};
}
static int canvas_input(NativeWidescreen *w, uint8_t *pixels, int subpixel CANVAS_PREPARED_PARAMETER) {
    NativeCanvasScratch *s=&w->scratch;
    const unsigned count=native_game_image.clip_input.count,shift=native_game_image.clip_input.shift&63u;
    if(count<3) return 0;
    if(count>NATIVE_CANVAS_VERTICES) abort();
#if (defined(FA18_AMIGA_RTG040) || defined(FA18_AMIGA_FAST_CORE)) && defined(__GNUC__)
    if(native_material_owner) {
        uint32_t keep,flip;
        if(w!=native_material_owner || !prepared_materials || !subpixel ||
           w->atmosphere.active || polygon_masks(&keep,&flip) ||
           keep!=UINT32_C(0x0d0d0d0d) || flip!=UINT32_C(0x02020202))
            native_material_finish();
    }
#endif
#if defined(FA18_AMIGA) && defined(__GNUC__) && defined(__m68k__)
    canvas_unpack_points(s->input,native_game_image.clip_input.vertex,count,shift);
#else
    for(unsigned i=0;i<count;++i) {
        Point3 *const at = (((Point3 *)((uint8_t *)&native_game_image.clip_input.vertex[i])));
        s->input[i].x=shift>=32?0:(int16_t)((uint32_t)(int32_t)at->x<<shift);
        s->input[i].y=shift>=32?0:(int16_t)((uint32_t)(int32_t)at->y<<shift);
        s->input[i].z=shift>=32?0:(int16_t)((uint32_t)(int32_t)at->z<<shift);
    }
#endif
#if (defined(FA18_AMIGA_RTG040) || defined(FA18_AMIGA_FAST_CORE)) && defined(__GNUC__)
    CanvasGeometry *geometry=NULL;
    if(geometry_eligible(w,pixels,count)) {
        int hit;
        geometry=geometry_entry(w,count,subpixel,&hit);geometry_busy=geometry!=NULL;
        if(hit) {
            const int result=geometry_draw(w,pixels,geometry,prepared_materials);
            geometry_busy=0;return result;
        }
    }
#endif
    if(w->atmosphere.active && !w->atmosphere.ground_mode) {
        CanvasValue sum[3]={0};
        /* CLIP_INPUT's optional common left shift is raster precision, not
         * physical displacement. Use the original model-space scale here. */
        for(unsigned i=0;i<count;++i) for(unsigned k=0;k<3;++k)
            sum[k]+=((int16_t *)&native_game_image.clip_input.vertex[i])[k];
        native_atmosphere_primitive(&w->atmosphere,(int32_t)(sum[0]/count),
            (int32_t)(sum[1]/count),(int32_t)(sum[2]/count));
    }
    unsigned size=0;
    const NativeCanvasPoint *projected=s->clipped;
#if defined(FA18_AMIGA_RTG060) && defined(__GNUC__) && defined(__m68k__)
    if(live_scene_canvas(w)) {
        /* The common entirely front-facing list needs no secondary tuple
         * buffer. Test depth only; the straddling list keeps exact clipping. */
        unsigned front=0;
        while(front<count && s->input[front].z>0)++front;
        if(front==count) {size=count;projected=s->input;}
    }
    if(!size)
#endif
    {
        NativeCanvasPoint previous=s->input[count-1];
        for(unsigned i=0;i<count;++i) {
            const NativeCanvasPoint current=s->input[i];
            if((previous.z>0)!=(current.z>0)) s->clipped[size++]=crossing(previous,current);
            if(current.z>0) s->clipped[size++]=current;
            previous=current;
        }
    }
    if(size<3) {
#if (defined(FA18_AMIGA_RTG040) || defined(FA18_AMIGA_FAST_CORE)) && defined(__GNUC__)
        if(geometry)geometry_busy=0;
#endif
        return 0;
    }
    const int cx=(int)(w->width-320)/2+159,cy=NATIVE_VERTICAL_EXTRA+89;
    /* Terrain meets the analytic horizon between pixel centres. Rounding
     * its distant vertices to complete rows before filling leaves intermittent
     * grass strips in water. Keep eight fractional bits through scan conversion;
     * model faces retain the source's integer/collapsed-face raster policy. */
#if defined(FA18_AMIGA) && defined(__GNUC__) && defined(__m68k__)
    canvas_project_points(s->screen,projected,size,cx,cy,subpixel);
#else
    const int scale=subpixel?256:1;
    for(unsigned i=0;i<size;++i) {
        /* Near clipping keeps each coordinate within its signed input word.
         * Even the 160*256 numerator fits int32_t, including depth one. */
        s->screen[i].x=cx*scale-project_ratio(160*scale*projected[i].x,projected[i].z);
        s->screen[i].y=cy*scale-project_ratio(90*scale*projected[i].y,projected[i].z);
    }
#endif
    ++w->polygons;
    const int result=fill(w,pixels,size,subpixel CANVAS_PREPARED_ARG(prepared_materials) CANVAS_GEOMETRY_ARG(geometry));
#if (defined(FA18_AMIGA_RTG040) || defined(FA18_AMIGA_FAST_CORE)) && defined(__GNUC__)
    if(geometry)geometry_busy=0;
#endif
    return result;
}
int native_canvas_input(NativeWidescreen *w,uint8_t *pixels) {
    return canvas_input(w,pixels,0 CANVAS_PREPARED_ARG(0));
}
int native_canvas_terrain_input(NativeWidescreen *w,uint8_t *pixels) {
    return canvas_input(w,pixels,1 CANVAS_PREPARED_ARG(0));
}
#if (defined(FA18_AMIGA_RTG040) || defined(FA18_AMIGA_FAST_CORE)) && defined(__GNUC__)
int native_canvas_terrain_input_prepared(NativeWidescreen *w,uint8_t *pixels) {
    return canvas_input(w,pixels,1,1);
}
#endif
void native_canvas_polygon(void) {
    native_material_sync();
    const unsigned count=native_game_image.poly_vertex_words[0];
    if(count<3) return;
    if(count>NATIVE_CANVAS_VERTICES) abort();
    const int left=(int)(active->width-320)/2;
    for(unsigned i=0;i<count;++i) {
        active->scratch.screen[i].x=left+native_game_image.poly_vertex_words[1 + 2*i];
        active->scratch.screen[i].y=NATIVE_VERTICAL_EXTRA+native_game_image.poly_vertex_words[2 + 2*i];
    }
    ++active->polygons;
    fill(active,native_canvas_pixels(active),count,0 CANVAS_PREPARED_ARG(0) CANVAS_GEOMETRY_ARG(NULL));
}
int native_canvas_project(int16_t x,int16_t y,int16_t z,int cy,int16_t *sx,int16_t *sy) {
    if(z<=0) return 0;
    const int px=159-project_ratio(160*(int32_t)x,z),py=cy-project_ratio(90*(int32_t)y,z);
    const int left=(int)(active->width-320)/2;
    if(px+left<0 || px+left>=(int)active->width || py+NATIVE_VERTICAL_EXTRA<0 || py+NATIVE_VERTICAL_EXTRA>=(int)native_canvas_height(active)) return 0;
    native_atmosphere_primitive(&active->atmosphere,x,y,z);
    *sx=(int16_t)px;*sy=(int16_t)py;return 1;
}
#if (defined(FA18_AMIGA_RTG040) || defined(FA18_AMIGA_FAST_CORE)) && defined(__GNUC__)
/* The complete adjusted line is inside the image. Retain its exact rational
 * phase while walking its pixels by the two constant byte strides. */
static inline __attribute__((always_inline)) void visible_line_pixels(uint8_t *p,unsigned dots,
    int axis_step,int diagonal_step,uint32_t remainder,uint32_t minor,uint32_t gap,
    int solid,uint8_t ink,uint8_t keep) {
#if defined(__m68k__)
    /* Every dot is already clipped. The word counter covers the complete
     * native viewport and the unsigned comparison retains the exact DDA phase. */
    --dots;
    if(solid) {
        __asm__ volatile(
            "1: move.b %[ink],(%[p])\n\t"
            "adda.l %[axis],%[p]\n\t"
            "cmp.l %[gap],%[error]\n\t"
            "bcs.s 2f\n\t"
            "adda.l %[diagonal],%[p]\n\t"
            "sub.l %[gap],%[error]\n\tbra.s 3f\n"
            "2: add.l %[minor],%[error]\n"
            "3: dbra %[dots],1b"
            : [p] "+&a"(p),[dots] "+&d"(dots),[error] "+&d"(remainder)
            : [axis] "a"(axis_step),[diagonal] "a"(diagonal_step),
              [gap] "d"(gap),[minor] "d"(minor),[ink] "d"(ink) : "cc","memory");
    } else {
        unsigned pixel;
        __asm__ volatile(
            "1: move.b (%[p]),%[pixel]\n\t"
            "and.b %[keep],%[pixel]\n\tor.b %[ink],%[pixel]\n\t"
            "move.b %[pixel],(%[p])\n\t"
            "adda.l %[axis],%[p]\n\t"
            "cmp.l %[gap],%[error]\n\t"
            "bcs.s 2f\n\t"
            "adda.l %[diagonal],%[p]\n\t"
            "sub.l %[gap],%[error]\n\tbra.s 3f\n"
            "2: add.l %[minor],%[error]\n"
            "3: dbra %[dots],1b"
            : [p] "+&a"(p),[dots] "+&d"(dots),[error] "+&d"(remainder),[pixel] "=&d"(pixel)
            : [axis] "a"(axis_step),[diagonal] "a"(diagonal_step),
              [gap] "d"(gap),[minor] "d"(minor),[ink] "d"(ink),[keep] "d"(keep) : "cc","memory");
    }
#else
    for(;;) {
        *p=solid?ink:(uint8_t)((*p&keep)|ink);
        if(!--dots)break;
        p+=axis_step;
        if(remainder>=gap) {p+=diagonal_step;remainder-=gap;}
        else remainder+=minor;
    }
#endif
}
#endif
static int canvas_line(NativeWidescreen *w,uint8_t *pixels,int32_t x0,int32_t y0,int32_t x1,int32_t y1) {
    const unsigned planes=((uint8_t)(native_game_image.line_style >> 16))&15u;
    const unsigned colour=((int16_t)((uint16_t)native_game_image.line_style))>=0?((uint16_t)native_game_image.line_style):native_game_image.current_colour;
    if(y1<y0) {int32_t t=x0;x0=x1;x1=t;t=y0;y0=y1;y1=t;}
    /* C2FAB2 starts one row below the upper endpoint, including horizontals. */
    if(y1==y0) ++y1;
    ++y0;
    x0+=(int)(w->width-320)/2;x1+=(int)(w->width-320)/2;
    y0+=NATIVE_VERTICAL_EXTRA;y1+=NATIVE_VERTICAL_EXTRA;
    const CanvasValue dx=(CanvasValue)x1-x0,dy=(CanvasValue)y1-y0;
    const CanvasValue ax=dx<0?-dx:dx,ay=dy<0?-dy:dy;
    const int major_x=ax>=ay;
    const CanvasValue major=major_x?ax:ay,minor=major_x?ay:ax;
    const int direction=major_x?(dx<0?-1:1):(dy<0?-1:1);
    const int start=major_x?x0:y0,limit=major_x?(int)w->width:(int)native_canvas_height(w);
    CanvasValue first=direction>0?-(CanvasValue)start:(CanvasValue)start-limit+1;
    CanvasValue last=direction>0?(CanvasValue)limit-1-start:start;
    if(first<0) first=0;if(last>major) last=major;
    int drawn=0;
    CanvasValue offset=0,remainder=0;
    if(major && first<=last) {
#ifdef FA18_AMIGA
        uint32_t r=0;
        if(first)offset=(int32_t)native_muldiv32((uint32_t)first,(uint32_t)minor,(uint32_t)major,&r);
        r+=(uint32_t)major/2;
        if(r>=(uint32_t)major) {++offset;r-=(uint32_t)major;}
        remainder=(int32_t)r;
#else
        const CanvasValue numerator=first*minor+major/2;
        offset=numerator/major;remainder=numerator-offset*major;
#endif
    }
    /* Skip invisible major-axis steps without resetting the line phase.
     * Thus aspect changes cannot change its raster in the shared centre. */
    const int xstep=dx<0?-1:1,ystep=dy<0?-1:1;
    int x=(int)(x0+xstep*(major_x?first:offset));
    int y=(int)(y0+ystep*(major_x?offset:first));
    const unsigned image_height=native_canvas_height(w);
#if (defined(FA18_AMIGA_RTG040) || defined(FA18_AMIGA_FAST_CORE)) && defined(__GNUC__)
    const uintptr_t output=(uintptr_t)pixels,owner=(uintptr_t)w;
    const unsigned image_bytes=w->width*image_height;
    const int independent=pixels==w->indices || (output>=owner?
        output-owner>=sizeof *w:owner-output>=image_bytes);
    if(independent && !w->atmosphere.active && first<=last) {
        unsigned lo=0,hi=(unsigned)(last-first);
        int visible=(unsigned)x0<w->width && (unsigned)x1<w->width &&
            (unsigned)y0<image_height && (unsigned)y1<image_height;
        /* The major axis is already clipped. Restrict its exact DDA to the
         * minor viewport too. These bounds prove all products fit uint32_t;
         * extreme lines retain the general walk below. No endpoints move. */
        if(!visible && major>=minor && major>0 && major<=UINT32_MAX/1024u &&
           hi<1024u && w->width<=1024 && image_height<=1024) {
            const int c=major_x?y:x,extent=(int)(major_x?image_height:w->width);
            const int direction_minor=major_x?ystep:xstep;
            int lower,upper;
            if(c < -1024 || c > extent+1024) {++w->segments;return 0;}
            if(direction_minor>0) {lower=-c;upper=extent-1-c;}
            else {lower=c-extent+1;upper=c;}
            if(upper<0 || lower>(int)hi) {++w->segments;return 0;}
            if(!minor) {
                if(lower>0) {++w->segments;return 0;}
            } else {
                uint32_t rem;
                if(lower>0) {
                    const uint32_t n=(uint32_t)lower*(uint32_t)major-(uint32_t)remainder;
                    lo=native_quotient32(n,(uint32_t)minor,&rem);lo+=rem!=0;
                }
                if(upper<(int)hi) {
                    const uint32_t n=(uint32_t)(upper+1)*(uint32_t)major-(uint32_t)remainder;
                    unsigned stop=native_quotient32(n,(uint32_t)minor,&rem);stop+=rem!=0;
                    if(stop<=hi)hi=stop-1;
                }
            }
            if(lo>hi) {++w->segments;return 0;}
            if(lo) {
                uint32_t rem;
                unsigned offset=native_quotient32(lo*(uint32_t)minor,(uint32_t)major,&rem);
                rem+=(uint32_t)remainder;
                if(rem>=(uint32_t)major) {++offset;rem-=(uint32_t)major;}
                remainder=(CanvasValue)rem;
                x+=xstep*(int)(major_x?lo:offset);
                y+=ystep*(int)(major_x?offset:lo);
            }
            visible=1;
        }
        if(visible) {
            /* The clipped DDA has at least one visible pixel. Suppressed
             * rasters consume only that coverage result. */
            if(w->raster_suppressed) {++w->segments;return 1;}
            uint8_t *p=pixels+(unsigned)y*w->width+(unsigned)x;
            const unsigned dots=hi-lo+1;
            if(major_x && !minor) {
                if(xstep<0)p-=dots-1;
                if(planes==15u) native_canvas_fill_span(p,dots,native_canvas_byte_lanes(colour&15u));
                else native_canvas_map_span(p,dots,native_canvas_byte_lanes((~planes)&15u),
                    native_canvas_byte_lanes(colour&planes),0);
            } else {
                const int axis_step=major_x?xstep:ystep*(int)w->width;
                const int diagonal_step=major_x?ystep*(int)w->width:xstep;
                if(planes==15u) visible_line_pixels(p,dots,axis_step,diagonal_step,
                    (uint32_t)remainder,(uint32_t)minor,(uint32_t)(major-minor),1,(uint8_t)(colour&15u),0);
                else visible_line_pixels(p,dots,axis_step,diagonal_step,
                    (uint32_t)remainder,(uint32_t)minor,(uint32_t)(major-minor),0,(uint8_t)(colour&planes),(uint8_t)(15u&~planes));
            }
            ++w->segments;return 1;
        }
    }
#endif

    uint8_t colours[16];
    for(unsigned i=0;i<16;++i) colours[i]=(uint8_t)((i&~planes)|(colour&planes));
    for(CanvasValue k=first;k<=last;++k) {
        if((unsigned)x<w->width && (unsigned)y<image_height) {
            if(!w->raster_suppressed) {
                if(w->atmosphere.active) colour_pixel(w,pixels,(unsigned)x,(unsigned)y,colours);
                else {
                    const unsigned at=(unsigned)y*w->width+(unsigned)x;
                    pixels[at]=colours[pixels[at]&15u];
                }
            }
            drawn=1;
        }
        if(drawn && w->raster_suppressed) break;
        if(k<last) {
            if(major_x) x+=xstep;else y+=ystep;
            if(remainder>=major-minor) {
                if(major_x) y+=ystep;else x+=xstep;
                remainder-=major-minor;
            }
            else remainder+=minor;
        }
    }
    ++w->segments;return drawn;
}
int native_canvas_line(int32_t x0,int32_t y0,int32_t x1,int32_t y1) {
    native_material_sync();
    return canvas_line(active,native_canvas_pixels(active),x0,y0,x1,y1);
}
int native_canvas_segment(const int16_t points[6],int clip) {
    NativeCanvasPoint a={points[0],points[1],points[2]},b={points[3],points[4],points[5]};
    if(!clip) {
        /* Positive-depth segments may cross the image with one or both
         * endpoints outside it. The line raster clips coverage to the canvas;
         * endpoint visibility must not discard an otherwise visible edge. */
        if(a.z<=0 || b.z<=0) return 0;
    } else {
        if(a.z<=0 && b.z<=0) return 0;
        if(a.z<=0) a=crossing(a,b);
        if(b.z<=0) b=crossing(b,a);
    }
    native_atmosphere_primitive(&active->atmosphere,(a.x+b.x)/2,(a.y+b.y)/2,(a.z+b.z)/2);
    return native_canvas_line(159-project_ratio(160*a.x,a.z),89-project_ratio(90*a.y,a.z),
        159-project_ratio(160*b.x,b.z),89-project_ratio(90*b.y,b.z));
}
static int canvas_plot(NativeWidescreen *w,uint8_t *pixels,int32_t x,int32_t y,int pair,int rows) {
    const unsigned planes=((uint8_t)(native_game_image.line_style >> 16))&15u,colour=native_game_image.current_colour;
    const unsigned toggle=((int16_t)((uint16_t)native_game_image.line_style))>=0?((uint8_t)(native_game_image.poly_complement >> 16))&15u:0;
    uint8_t colours[16];
    for(unsigned i=0;i<16;++i) colours[i]=toggle?(uint8_t)(i^(toggle&planes)):
        (uint8_t)((i&~planes)|(colour&planes));
    const int px=x+(int)(w->width-320)/2,py=y+NATIVE_VERTICAL_EXTRA;
    int drawn=0;
    for(int row=0;row<(toggle?1:rows);++row) {
        drawn|=pixel(w,pixels,px,py+row,colours);
        if(pair) drawn|=pixel(w,pixels,px-1,py+row,colours);
    }
    ++w->points;return drawn;
}
void native_canvas_plot(int16_t x,int16_t y,int pair,int rows) {
    native_material_sync();
    canvas_plot(active,native_canvas_pixels(active),x,y,pair,rows);
}
void native_canvas_circle(int16_t x,int16_t y,int radius,const CircleTable *table) {
    native_material_sync();
    NativeWidescreen *w=active;
    if(w->raster_suppressed) {++w->points;return;}
    const unsigned colour=native_game_image.current_colour&15u,height=native_canvas_height(w);
    const uint32_t ink=native_canvas_byte_lanes(colour);
    uint8_t colours[16];memset(colours,(int)colour,sizeof colours);
    CircleRows rows={table->spans,(int16_t)(y-radius+1),(int16_t)(radius-1),(int16_t)radius};
    /* The compact view uses the same row-1 and bottom clipping as C2F250.
     * Expanded views retain their additional visible rows. */
    if(NATIVE_VERTICAL_EXTRA==0 && w->width==320 &&
       !native_circle_clipped_rows(table,y,(int16_t)radius,(int16_t)(height-1),&rows)) {
        ++w->points;return;
    }
    int row=rows.row,rising=rows.rising,falling=rows.falling;
    const CircleSpan *span=rows.span;
    const int left=(int)(w->width-320)/2;
    uint8_t *pixels=native_canvas_pixels(w);
    for(;;) {
        const int py=row+NATIVE_VERTICAL_EXTRA;
        if((unsigned)py<height) {
            int first=x+left+span->left,last=x+left+span->right;
            if(first<0)first=0;if(last>=(int)w->width)last=(int)w->width-1;
            if(first<=last) {
                if(!w->atmosphere.active)native_canvas_fill_span(pixels+(unsigned)py*w->width+first,(unsigned)(last-first+1),ink);
                else {
                    if(!(py&15) && native_cooperative_nonrendering())native_cooperative_poll();
                    for(int col=first;col<=last;++col)colour_pixel(w,pixels,(unsigned)col,(unsigned)py,colours);
                }
            }
        }
        ++row;
        if(rising>=0) {++span;if(--rising>=0) continue;}
        --span;if(--falling<0) break;
    }
    ++w->points;
}
