#include "render/storage_view.h"
#include "render/polygon_clip.h"
#include "render/m68k_memory.h"
#include "render/model_clip.h"
#if defined(FA18_AMIGA_RTG060) && defined(__GNUC__) && defined(__m68k__)
#include "render/polygon_clip_060.h"
#endif
#include "platform/cooperative.h"

#include "game/fault.h"
#include "game/globals.h"
#include "game/storage.h"
#include "math/integer.h"
#include "render/render_polygon.h"
#include "game/records.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include "render/widescreen.h"
#include "render/chunky.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include "game/game_image.h"
extern void native_lockstep_draw_op(void);

/* Stage layout: stage k's previous vertex at CLIP_STATES + $10k, its first
 * at + 6; flags: started[k] at CLIP_FLAGS + k, passed[k] at + 4 + k. */

static ClipPoint get(Point3 *a) {
    ClipPoint p;
    p.x = a->x;
    p.y = a->y;
    p.z = a->z;
    return p;
}

static void put(Point3 *a, ClipPoint p) {
    a->x = p.x;
    a->y = p.y;
    a->z = p.z;
}

/* The coordinate the stage's plane tests, signed so that "inside" is
 * value <= z. */
/* vbcc's bounded inliner otherwise leaves generic plane tests and point
 * copies in the vertex loop. These local expressions specialize each source
 * stage without changing the streaming write order or signed-word negation.
 * Arguments are side-effect-free local values or checked live byte views. */
#define CLIP_TESTED(stage,p) ((stage)==CLIP_Y_POS?(p).y: \
    (stage)==CLIP_Y_NEG?(int16_t)-(p).y: \
    (stage)==CLIP_X_POS?(p).x:(int16_t)-(p).x)
#define CLIP_INSIDE(stage,p) (CLIP_TESTED((stage),(p))<=(p).z)

/* 68000 DIVS.W: on overflow the dividend's words stand in. */
static void divs_w(int32_t dividend, int16_t divisor, int16_t *quotient, int16_t *remainder) {
    if(!divisor) abort();
    const uint32_t packed=native_divs_word(dividend,divisor);
    *quotient=(int16_t)packed;*remainder=(int16_t)(packed>>16);
}

static int16_t rounded(int32_t dividend, int16_t divisor, int16_t half) {
#if defined(FA18_AMIGA) && defined(__GNUC__) && defined(__m68k__)
    /* The crossing numerator is a signed-word product. Keep the original
     * packed DIVS.W result, including overflow, and its signed rounding. */
    if(!divisor)abort();
    __asm__ volatile(
        "divs.w %[divisor],%[value]\n\tswap %[value]\n\t"
        "tst.w %[value]\n\tbpl.s 1f\n\tneg.w %[value]\n"
        "1: cmp.w %[value],%[half]\n\tbgt.s 3f\n\t"
        "swap %[value]\n\ttst.w %[value]\n\tbpl.s 2f\n\t"
        "subq.w #1,%[value]\n\tbra.s 4f\n"
        "2: addq.w #1,%[value]\n\tbra.s 4f\n"
        "3: swap %[value]\n4:"
        : [value] "+&d"(dividend) : [divisor] "d"(divisor),[half] "d"(half) : "cc");
    return (int16_t)dividend;
#else
    int16_t q, r;
    divs_w(dividend, divisor, &q, &r);
    if (r < 0) r = (int16_t)-r;
    if (half > r) return q;
    return (int16_t)(q < 0 ? q - 1 : q + 1);
#endif
}

#if (defined(FA18_AMIGA_RTG040) || defined(FA18_AMIGA_FAST_CORE)) && defined(__GNUC__)
extern inline __attribute__((always_inline)) ClipPoint clip_crossing(int,ClipPoint,ClipPoint);
#endif
ClipPoint clip_crossing(int stage, ClipPoint prev, ClipPoint cur) {
    int y_axis = stage == CLIP_Y_POS || stage == CLIP_Y_NEG;
    int negative = stage == CLIP_Y_NEG || stage == CLIP_X_NEG;
    int16_t axis_cur = y_axis ? cur.y : cur.x, axis_prev = y_axis ? prev.y : prev.x;
    int16_t other_cur = y_axis ? cur.x : cur.y, other_prev = y_axis ? prev.x : prev.y;
    int16_t delta = (int16_t)(axis_cur - axis_prev);
    int16_t denominator = (int16_t)((int16_t)(prev.z - cur.z) + (negative ? (int16_t)-delta : delta));
    int16_t factor = (int16_t)(negative ? prev.z + axis_prev : prev.z - axis_prev);
    int16_t half, axis, other;
    ClipPoint p;

    if (denominator == 0) fatal_error((uint16_t)(stage + 2)); /* the original crashes */
    half = (int16_t)((denominator < 0 ? (int16_t)-denominator : denominator) >> 1);
    axis = (int16_t)(rounded((int32_t)delta * factor, denominator, half) + axis_prev);
    other = (int16_t)(rounded((int32_t)(int16_t)(other_cur - other_prev) * factor, denominator, half) + other_prev);
    if (y_axis) { p.y = axis; p.x = other; }
    else { p.x = axis; p.y = other; }
    p.z = negative ? (int16_t)-axis : axis;
    return p;
}


/* C2469E/C247C0/C248B2/C24996 retain separate, fixed clipping planes.
 * These views share the original live state bytes for this invocation. */
typedef struct {
    uint8_t *flags,*states,*scratch;
#if defined(FA18_NATIVE) && (defined(FA18_AMIGA_RTG040) || defined(FA18_AMIGA_FAST_CORE)) && defined(__GNUC__)
    unsigned writes;
#endif
} ClipAccess;
#if defined(FA18_NATIVE) && (defined(FA18_AMIGA_RTG040) || defined(FA18_AMIGA_FAST_CORE)) && defined(__GNUC__)
#define CLIP_NOTE(view,bits) ((view)->writes|=(bits))
#else
#define CLIP_NOTE(view,bits) ((void)0)
#endif
static ClipAccess clip_access(void) {
    uint8_t *p=native_storage_view(CLIP_FLAGS,CLIP_STATES+64-CLIP_FLAGS);
    ClipAccess result={0};
    result.flags=p;result.states=p+CLIP_STATES-CLIP_FLAGS;result.scratch=p+CLIP_SCRATCH-CLIP_FLAGS;
    return result;
}
#define CLIP_LOAD(p) ((ClipPoint){(int16_t)native_storage_load16(p), \
    (int16_t)native_storage_load16((p)+2),(int16_t)native_storage_load16((p)+4)})
#define CLIP_STORE(p,value) do { \
    native_storage_store16((p),(uint16_t)(value).x); \
    native_storage_store16((p)+2,(uint16_t)(value).y); \
    native_storage_store16((p)+4,(uint16_t)(value).z); \
} while(0)
#if defined(FA18_AMIGA_RTG060) && defined(__GNUC__) && defined(__m68k__)
/* A uniformly classified list publishes the same two tuples at each
 * reached stage. Copy twelve bytes per stage while leaving its gap intact. */
static void publish_uniform_states(ClipAccess *view,const ClipPoint *first,const ClipPoint *last,
    unsigned reject,unsigned count) {
    static const uint32_t starts[]={0x01000000u,0x01010000u,0x01010100u,0x01010101u,0x01010101u};
    static const uint32_t passes[]={0,0xff000000u,0xffff0000u,0xffffff00u,0xffffffffu};
    native_storage_store32(view->flags,starts[reject]);
    native_storage_store32(view->flags+4,((uint8_t)count*0x01010101u)&passes[reject]);
    unsigned reached=reject<4?reject+1:4;
    uint8_t *states=view->states;
    if(reached<3) {
        for(unsigned stage=0;stage<reached;++stage) {
            CLIP_STORE(states+16*stage,*last);
            CLIP_STORE(states+16*stage+6,*first);
        }
        return;
    }
    --reached;
    __asm__ volatile(
        "movem.w (%[last]),%%d0-%%d2\n\tmovem.w (%[first]),%%d3-%%d5\n"
        "1: movem.w %%d0-%%d5,(%[states])\n\tlea 16(%[states]),%[states]\n\tdbra %[n],1b"
        : [states] "+&a"(states),[n] "+&d"(reached)
        : [last] "a"(last),[first] "a"(first)
        : "d0","d1","d2","d3","d4","d5","cc","memory");
}
int native_clip_uniform_publication_check(void) {
    uint32_t random=0x59d2c42bu;
    for(unsigned i=0;i<1024;++i) {
        uint8_t states[64],expected[64],flags[8]={0},expected_flags[8]={0};
        ClipPoint points[2];
        for(unsigned k=0;k<2;++k) {
            random=random*1664525u+1013904223u;points[k].x=(int16_t)(random>>16);
            random=random*1664525u+1013904223u;points[k].y=(int16_t)(random>>16);
            random=random*1664525u+1013904223u;points[k].z=(int16_t)(random>>16);
        }
        memset(states,(int)(random&255u),sizeof states);memcpy(expected,states,sizeof states);
        const unsigned reject=i%5u,count=3+i%13u,reached=reject<4?reject+1:4;
        for(unsigned stage=0;stage<reached;++stage) {
            CLIP_STORE(expected+16*stage,points[1]);CLIP_STORE(expected+16*stage+6,points[0]);
            expected_flags[stage]=1;
            expected_flags[stage+4]=(uint8_t)(stage<reject?count:0);
        }
        ClipAccess view={.states=states,.flags=flags};
        publish_uniform_states(&view,points,points+1,reject,count);
        if(memcmp(flags,expected_flags,sizeof flags) || memcmp(states,expected,sizeof states))return 0;
    }
    return 1;
}
#endif
/* Compile the four source planes separately. Constant stage numbers remove
 * the generic per-vertex plane switch and recursive-stage dispatch.
 * X_POS passing during Y_NEG closure retains C24974's high return word;
 * X_NEG crossing during X_POS closure retains C249D6's current Y word. */
#define CLIP_APPEND(view,p,out) do { \
    put((out)->next, (p));++(out)->next;++(out)->count; \
} while(0)
#define CLIP_PASS(stage,next,view,p,out,through_scratch) do { \
    if(through_scratch) {CLIP_STORE(view->scratch,p);CLIP_NOTE(view,1u);} \
    if((stage)==CLIP_X_POS && out->model_carry && out->first_stage==CLIP_Y_NEG) { \
        *out->model_carry=(uint16_t)(0xc24974u>>16);CLIP_NOTE(view,2u); \
    } \
    next(view,p,out); \
    ++view->flags[4+(stage)]; \
} while(0)
#if (defined(FA18_AMIGA_RTG040) || defined(FA18_AMIGA_FAST_CORE)) && defined(__GNUC__)
static inline __attribute__((always_inline)) void clip_x_negative(ClipAccess *,ClipPoint,ClipOutput *);
static inline __attribute__((always_inline)) void clip_x_positive(ClipAccess *,ClipPoint,ClipOutput *);
static inline __attribute__((always_inline)) void clip_y_negative(ClipAccess *,ClipPoint,ClipOutput *);
static inline __attribute__((always_inline)) void clip_y_positive(ClipAccess *,ClipPoint,ClipOutput *);
#endif
#define CLIP_STAGE(name,stage,next) \
static void name(ClipAccess *view,ClipPoint cur,ClipOutput *out); \
static void name(ClipAccess *view,ClipPoint cur,ClipOutput *out) { \
    if(!view->flags[stage]) { \
        CLIP_STORE(view->states+16*(stage)+6,cur);++view->flags[stage]; \
    } else { \
        const ClipPoint prev=CLIP_LOAD(view->states+16*(stage)); \
        if(CLIP_INSIDE((stage),prev)!=CLIP_INSIDE((stage),cur)) { \
            if((stage)==CLIP_X_NEG && out->model_carry && out->first_stage==CLIP_X_POS) { \
                *out->model_carry=(uint16_t)cur.y;CLIP_NOTE(view,2u); \
            } \
            const ClipPoint crossing=clip_crossing((stage),prev,cur); \
            CLIP_STORE(view->scratch,crossing);CLIP_NOTE(view,1u);CLIP_STORE(view->states+16*(stage),cur); \
            CLIP_PASS(stage,next,view,crossing,out,0);goto test; \
        } \
    } \
    CLIP_STORE(view->states+16*(stage),cur); \
test: \
    if(CLIP_INSIDE((stage),cur)) CLIP_PASS(stage,next,view,cur,out,(stage)<CLIP_X_NEG); \
}
#ifdef _MSC_VER
/* These conditions deliberately specialize the source's fixed planes. */
#pragma warning(push)
#pragma warning(disable:4127)
#endif
CLIP_STAGE(clip_x_negative,CLIP_X_NEG,CLIP_APPEND)
CLIP_STAGE(clip_x_positive,CLIP_X_POS,clip_x_negative)
CLIP_STAGE(clip_y_negative,CLIP_Y_NEG,clip_x_positive)
CLIP_STAGE(clip_y_positive,CLIP_Y_POS,clip_y_negative)
#ifdef _MSC_VER
#pragma warning(pop)
#endif
#undef CLIP_STAGE
#undef CLIP_PASS
#undef CLIP_APPEND

static void feed(ClipAccess *view,int stage,ClipPoint p,ClipOutput *out) {
    switch(stage) {
    case CLIP_Y_POS: clip_y_positive(view,p,out);break;
    case CLIP_Y_NEG: clip_y_negative(view,p,out);break;
    case CLIP_X_POS: clip_x_positive(view,p,out);break;
    case CLIP_X_NEG: clip_x_negative(view,p,out);break;
    default: abort();
    }
}

void clip_stage(int stage,ClipPoint p,ClipOutput *out) {
    ClipAccess view=clip_access();feed(&view,stage,p,out);
}

/* Stage 0's closing edge and the later stages', in order: the last vertex
 * to the first, passed on without being counted. 0 on a degenerate edge. */
static int close_stages(ClipAccess *view,ClipOutput *out) {
    int stage;
    for (stage = CLIP_Y_POS; stage <= CLIP_X_NEG; stage++) {
        ClipPoint last, first, crossing;
        if (!view->flags[4+stage]) continue;
        last = CLIP_LOAD(view->states+16*stage);
        first = CLIP_LOAD(view->states+16*stage+6);
        if (CLIP_INSIDE(stage, last) == CLIP_INSIDE(stage, first)) continue;
        {
            /* A degenerate closing edge drops the polygon (error 6 + stage). */
            int y_axis = stage < CLIP_X_POS, negative = stage == CLIP_Y_NEG || stage == CLIP_X_NEG;
            int16_t delta = (int16_t)((y_axis ? last.y : last.x) - (y_axis ? first.y : first.x));
            if ((int16_t)((int16_t)(first.z - last.z) + (negative ? (int16_t)-delta : delta)) == 0) {
                CLIP_NOTE(view,4u);
                native_game_image.error_code = (uint16_t)(6 + stage);
                fault_hook();
                return 0;
            }
        }
        crossing = clip_crossing(stage, first, last);
        if (stage < CLIP_X_NEG) {
            CLIP_STORE(view->scratch,crossing);
            CLIP_NOTE(view,1u);
            out->first_stage = stage + 1;
            feed(view,stage+1,crossing,out);
        } else {
            put(out->next, crossing);
            ++out->next;
            out->count++;
        }
    }
    return 1;
}

#if defined(FA18_NATIVE) && (defined(FA18_AMIGA_RTG040) || defined(FA18_AMIGA_FAST_CORE)) && defined(__GNUC__)
/* The canvas has already shifted/projected these exact input vertices.
 * No source stage crosses when all coordinates are inside the four planes.
 * Preserve each stage's final tuples, flags, output and retained high word. */
static int retained_overlaps(const uint16_t *word,const void *bytes,unsigned count) {
    const uintptr_t a=(uintptr_t)word,b=(uintptr_t)bytes;
    return word && (a>=b?a-b<count:b-a<2);
}
#if defined(FA18_AMIGA_RTG060) && defined(__m68k__)
/* The caller has proved every shifted coordinate lies between -z and z.
 * Whole projection is then in [-1,319] by [-1,179]. For fractional
 * coordinates, round toward the screen centre's original signed quotient
 * before the single lower clamp, exactly as the source projection does. */
static void publish_compact_projection(uint8_t *output,uint8_t *vertices,
    const NativeCanvasPoint *points,const NativeCanvasScreen *screen,unsigned count,int fractional) {
    unsigned remaining=count-1;int32_t x,y;
#define REUSED_VERTEX(FRACTIONAL) \
    __asm__ volatile("1: move.w 2(%[points]),(%[output])+\n\t" \
        "move.w 6(%[points]),(%[output])+\n\tmove.w 10(%[points]),(%[output])+\n\t" \
        "lea 12(%[points]),%[points]\n\t" \
        "move.l (%[screen])+,%[x]\n\tmove.l (%[screen])+,%[y]\n\t" FRACTIONAL \
        "tst.l %[x]\n\tbpl.s 4f\n\tmoveq #0,%[x]\n4:\n\t" \
        "tst.l %[y]\n\tbpl.s 5f\n\tmoveq #0,%[y]\n5:\n\t" \
        "move.w %[x],(%[vertices])+\n\tmove.w %[y],(%[vertices])+\n\t" \
        "dbra %[remaining],1b" \
        : [output] "+&a"(output),[vertices] "+&a"(vertices),[points] "+&a"(points), \
          [screen] "+&a"(screen),[remaining] "+&d"(remaining),[x] "=&d"(x),[y] "=&d"(y) \
        : : "cc","memory")
    if(fractional)REUSED_VERTEX(
        "cmpi.l #40704,%[x]\n\tbge.s 2f\n\taddi.l #255,%[x]\n2:\n\tasr.l #8,%[x]\n\t"
        "cmpi.l #22784,%[y]\n\tbge.s 3f\n\taddi.l #255,%[y]\n3:\n\tasr.l #8,%[y]\n\t");
    else REUSED_VERTEX("");
#undef REUSED_VERTEX
}

/* Compare the compact publication against independent signed projection
 * over every direction, including centre, frustum edges and depth one. */
int native_clip_compact_projection_check(void) {
    uint32_t random=0x5a2e7d81u;
    for(unsigned trial=0;trial<256;++trial) {
        NativeCanvasPoint points[8];NativeCanvasScreen screen[8];
        uint8_t output[48],vertices[32];
        int16_t expected[16];
        for(unsigned i=0;i<8;++i) {
            random=random*1664525u+1013904223u;
            const int32_t z=1+(random>>16)%32767u;
            random=random*1664525u+1013904223u;
            int32_t x=(int32_t)((random>>16)%(2*z+1))-z;
            random=random*1664525u+1013904223u;
            int32_t y=(int32_t)((random>>16)%(2*z+1))-z;
            if(trial&1u)x=i&1u?-z:z;
            if(trial&2u)y=i&2u?-z:z;
            points[i]=(NativeCanvasPoint){x,y,z};
            int32_t px=159-x*160/z,py=89-y*90/z;
            expected[2*i]=(int16_t)(px<0?0:px);
            expected[2*i+1]=(int16_t)(py<0?0:py);
        }
        for(unsigned fractional=0;fractional<2;++fractional) {
            const int scale=fractional?256:1;
            for(unsigned i=0;i<8;++i) {
                const NativeCanvasPoint v=points[i];
                screen[i]=(NativeCanvasScreen){159*scale-v.x*160*scale/v.z,89*scale-v.y*90*scale/v.z};
            }
            publish_compact_projection(output,vertices,points,screen,8,fractional);
            for(unsigned i=0;i<8;++i) {
                const ClipPoint actual=CLIP_LOAD(output+6*i);
                if(actual.x!=points[i].x || actual.y!=points[i].y || actual.z!=points[i].z ||
                   (int16_t)native_storage_load16(vertices+4*i)!=expected[2*i] ||
                   (int16_t)native_storage_load16(vertices+4*i+2)!=expected[2*i+1])return 0;
            }
        }
    }
    return 1;
}
#endif
static int reuse_projection(NativeWidescreen *canvas,uint16_t *carry,int fractional) {
    const unsigned count=native_game_image.clip_input.count;
    /* Keep the complete output list below the input header. */
    if(count<3 || count>(CLIP_INPUT-CLIP_OUTPUT)/6) return 0;
    const unsigned bytes=6*count;
    const uint8_t *input=native_storage_view(CLIP_INPUT+4,bytes);
    uint8_t *output=native_storage_view(CLIP_OUTPUT,bytes);
    ClipAccess view=clip_access();
    if(retained_overlaps(carry,input,bytes) || retained_overlaps(carry,output,bytes) ||
       retained_overlaps(carry,view.flags,CLIP_STATES+64-CLIP_FLAGS) ||
       retained_overlaps(carry,&canvas->scratch,sizeof canvas->scratch)) return 0;
    const NativeCanvasPoint *points=canvas->scratch.input;
    for(unsigned i=0;i<count;++i) {
        const NativeCanvasPoint p=points[i];
        /* Use mathematical negation: signed-word -32768 is excluded here,
         * leaving its source overflow behaviour with the staged owner. */
        if(p.z<=0 || p.x>p.z || -p.x>p.z || p.y>p.z || -p.y>p.z) return 0;
    }
    uint8_t *vertices=native_storage_view(POLY_VERTICES,2+4*count);
    if(retained_overlaps(carry,vertices,2+4*count)) return 0;
    if(fractional)native_lockstep_draw_op();
    native_storage_store16(vertices,(uint16_t)count);
#if defined(FA18_AMIGA_RTG060) && defined(__m68k__)
    if(canvas->width==320)
        publish_compact_projection(output,vertices+2,points,canvas->scratch.screen,count,fractional);
    else
#endif
    {
    const int left=(int)(canvas->width-320)/2,top=NATIVE_WIDE_HEIGHT-200;
    for(unsigned i=0;i<count;++i) {
        const NativeCanvasPoint p=points[i];
        const ClipPoint value={(int16_t)p.x,(int16_t)p.y,(int16_t)p.z};
        CLIP_STORE(output+6*i,value);
        int x=canvas->scratch.screen[i].x-left,y=canvas->scratch.screen[i].y-top;
        if(fractional) {
            /* Truncating the signed Q8 quotient again gives the original
             * signed whole quotient. These vertices are inside all four
             * mathematical planes, so the original DIVS.W cannot overflow. */
            x=159-(((left+159)*256-canvas->scratch.screen[i].x)/256);
            y=89-(((top+89)*256-canvas->scratch.screen[i].y)/256);
        }
        if(x<0)x=0;else if(x>319)x=319;
        if(y<0)y=0;else if(y>179)y=179;
        native_storage_store16(vertices+2+4*i,(uint16_t)x);
        native_storage_store16(vertices+4+4*i,(uint16_t)y);
    }
    }
    const ClipPoint first={(int16_t)points[0].x,(int16_t)points[0].y,(int16_t)points[0].z};
    const ClipPoint last={(int16_t)points[count-1].x,(int16_t)points[count-1].y,(int16_t)points[count-1].z};
#if defined(FA18_AMIGA_RTG060) && defined(__m68k__)
    publish_uniform_states(&view,&first,&last,4,count);
#else
    for(unsigned stage=0;stage<4;++stage) {
        CLIP_STORE(view.states+16*stage,last);CLIP_STORE(view.states+16*stage+6,first);
        view.flags[stage]=1;view.flags[4+stage]=(uint8_t)count;
    }
#endif
    CLIP_STORE(view.scratch,last);
    if(carry)*carry=(uint16_t)(0xc24974u>>16);
    native_draw_clipped_polygon();
    native_game_image.list_count = (uint16_t)(native_game_image.list_count+1);
    return 1;
}
int native_clip_terrain_retained(NativeWidescreen *canvas,uint16_t *carry) {
    if(!canvas || canvas->raster_suppressed || native_canvas_current() || native_model_clip_current() ||
       !native_cooperative_nonrendering())return 0;
    return reuse_projection(canvas,carry,1);
}
#endif

/* Project the clipped vertices into POLY_VERTICES; 0 at z <= 0. */
static int project(const ClipOutput *out) {
    const Point3 *src = ((Point3 *)native_game_image.corner_screen);
    uint8_t *dst = ((uint8_t *)native_game_image.poly_vertex_words);
    ((Point2 *)dst)->x = out->count;
    dst += 2;
#if defined(FA18_AMIGA) && defined(__GNUC__) && defined(__m68k__)
    if(!out->count)return 1;
    unsigned remaining=out->count-1;
    int32_t x,y,depth,result;
    /* Positive signed-word depth, original DIVS.W overflow and word
     * clamping. Keep the partially projected list if a later depth fails. */
    __asm__ volatile(
        "1: move.w (%[src])+,%[x]\n\tmove.w (%[src])+,%[y]\n\tmove.w (%[src])+,%[z]\n\t"
        "ble 8f\n\t"
        "muls.w #160,%[x]\n\tdivs.w %[z],%[x]\n\tadd.w #160,%[x]\n\t"
        "bpl.s 2f\n\tmoveq #0,%[x]\n\tbra.s 3f\n"
        "2: cmp.w #319,%[x]\n\tble.s 3f\n\tmove.w #319,%[x]\n"
        "3: neg.w %[x]\n\tadd.w #319,%[x]\n\tmove.w %[x],(%[dst])+\n\t"
        "muls.w #90,%[y]\n\tdivs.w %[z],%[y]\n\tadd.w #90,%[y]\n\t"
        "bpl.s 4f\n\tmoveq #0,%[y]\n\tbra.s 5f\n"
        "4: cmp.w #179,%[y]\n\tble.s 5f\n\tmove.w #179,%[y]\n"
        "5: neg.w %[y]\n\tadd.w #179,%[y]\n\tmove.w %[y],(%[dst])+\n\t"
        "dbra %[remaining],1b\n\tmoveq #1,%[result]\n\tbra.s 9f\n"
        "8: moveq #0,%[result]\n9:"
        : [src] "+&a"(src),[dst] "+&a"(dst),[remaining] "+&d"(remaining),
          [x] "=&d"(x),[y] "=&d"(y),[z] "=&d"(depth),[result] "=d"(result)
        : : "cc","memory");
    return result;
#else
    int i;
    for (i = 0; i < out->count; i++, src++) {
        ClipPoint p = get(src);
        int16_t x, y, q, r;
        if (p.z <= 0) return 0;
        divs_w((int32_t)p.x * 0xA0, p.z, &q, &r);
        x = (int16_t)(q + 0xA0);
        if (x < 0) x = 0; else if (x >= 0x140) x = 0x13F;
        divs_w((int32_t)p.y * 0x5A, p.z, &q, &r);
        y = (int16_t)(q + 0x5A);
        if (y < 0) y = 0; else if (y >= 0xB4) y = 0xB3;
        Point2 *dst_ref = ((Point2 *)dst);
        dst_ref->x = (int16_t)(0x13F - x);
        dst_ref->y = (int16_t)(0xB3 - y);
        dst += 4;
    }
    return 1;
#endif
}

#if defined(FA18_NATIVE) && (defined(FA18_AMIGA_RTG040) || defined(FA18_AMIGA_FAST_CORE)) && defined(__GNUC__)
static inline ClipPoint shifted_point(const Point3 *p,unsigned shift) {
    return (ClipPoint){
        (int16_t)((uint32_t)(int32_t)p->x<<shift),
        (int16_t)((uint32_t)(int32_t)p->y<<shift),
        (int16_t)((uint32_t)(int32_t)p->z<<shift)};
}
static inline unsigned first_reject(ClipPoint p) {
    if(!CLIP_INSIDE(CLIP_Y_POS,p))return CLIP_Y_POS;
    if(!CLIP_INSIDE(CLIP_Y_NEG,p))return CLIP_Y_NEG;
    if(!CLIP_INSIDE(CLIP_X_POS,p))return CLIP_X_POS;
    if(!CLIP_INSIDE(CLIP_X_NEG,p))return CLIP_X_NEG;
    return 4;
}
#if defined(FA18_AMIGA_RTG060) && defined(__m68k__)
/* The map's unshifted tuples can be classified directly as signed words.
 * Select the first rejected plane once, then prove that all other vertices
 * reach and leave the same plane. Negation remains a wrapping word. */
static int uniform_unshifted(const Point3 *points,unsigned count,unsigned reject) {
    unsigned remaining=count-2;
    const Point3 *input=points+1;
    int32_t x,y,z,result;
#define Y_POS "cmp.w %[z],%[y]\n\t"
#define Y_NEG "neg.w %[y]\n\tcmp.w %[z],%[y]\n\t"
#define X_POS "cmp.w %[z],%[x]\n\t"
#define X_NEG "neg.w %[x]\n\tcmp.w %[z],%[x]\n\t"
#define UNIFORM(TEST) \
    __asm__ volatile("1: move.w (%[input])+,%[x]\n\tmove.w (%[input])+,%[y]\n\t" \
        "move.w (%[input])+,%[z]\n\t" TEST \
        "dbra %[remaining],1b\n\tmoveq #1,%[result]\n\tbra.s 3f\n" \
        "2: moveq #0,%[result]\n3:" \
        : [input] "+&a"(input),[remaining] "+&d"(remaining),[x] "=&d"(x), \
          [y] "=&d"(y),[z] "=&d"(z),[result] "=&d"(result) \
        : : "cc","memory")
    switch(reject) {
    case CLIP_Y_POS: UNIFORM(Y_POS "ble.s 2f\n\t");break;
    case CLIP_Y_NEG: UNIFORM(Y_POS "bgt.s 2f\n\t" Y_NEG "ble.s 2f\n\t");break;
    case CLIP_X_POS: UNIFORM(Y_POS "bgt.s 2f\n\t" Y_NEG "bgt.s 2f\n\t" X_POS "ble.s 2f\n\t");break;
    case CLIP_X_NEG: UNIFORM(Y_POS "bgt.s 2f\n\t" Y_NEG "bgt.s 2f\n\t" X_POS "bgt.s 2f\n\t" X_NEG "ble.s 2f\n\t");break;
    default: UNIFORM(Y_POS "bgt.s 2f\n\t" Y_NEG "bgt.s 2f\n\t" X_POS "bgt.s 2f\n\t" X_NEG "bgt.s 2f\n\t");break;
    }
#undef UNIFORM
#undef X_NEG
#undef X_POS
#undef Y_NEG
#undef Y_POS
    return result;
}

int native_clip_uniform_check(void) {
    uint32_t random=0xad31f77bu;
    for(unsigned trial=0;trial<4096;++trial) {
        Point3 points[15];const unsigned count=3+trial%13;
        const unsigned target=(trial/13)%5;
        for(unsigned i=0;i<count;++i) {
            random=random*1664525u+1013904223u;
            int16_t x=(int16_t)(random>>16);
            random=random*1664525u+1013904223u;
            int16_t y=(int16_t)(random>>16);
            random=random*1664525u+1013904223u;
            int16_t z=(int16_t)(random>>16);
            if(!(trial&1) || i+1<count) {
                z=(int16_t)(1+((uint16_t)z%16000));
                x=(int16_t)(x%(z+1));y=(int16_t)(y%(z+1));
                if(target==CLIP_Y_POS)y=(int16_t)(z+1);
                else if(target==CLIP_Y_NEG)y=(int16_t)(-z-1);
                else if(target==CLIP_X_POS)x=(int16_t)(z+1);
                else if(target==CLIP_X_NEG)x=(int16_t)(-z-1);
            }
            points[i]=(Point3){x,y,z};
        }
        const unsigned reject=first_reject(shifted_point(points,0));
        int expected=1;
        for(unsigned i=1;i<count;++i)
            if(first_reject(shifted_point(points+i,0))!=reject)expected=0;
        if(uniform_unshifted(points,count,reject)!=expected)return 0;
    }
    return 1;
}
#endif
/* A polygon whose vertices all reach the same plane without crossing
 * has a known source-state result. Preserve its first/last tuples and
 * each stage's exact count, scratch and optional map carried word.
 * Mixed classifications retain the original streaming crossing owner. */
static int prepare_uniform_polygon(unsigned shift,unsigned count,ClipAccess *view,ClipOutput *out) {
    if(count>15 || shift>=16 ||
       retained_overlaps(out->model_carry,native_storage_source,0x80000u))return -1;
    const Point3 *input=native_game_image.clip_input.vertex;
#if !defined(FA18_AMIGA_RTG060) || !defined(__m68k__)
    ClipPoint points[15];
#endif
    const ClipPoint first=shifted_point(input,shift);
    const unsigned reject=first_reject(first);
    ClipPoint last=first;
#if defined(FA18_AMIGA_RTG060) && defined(__m68k__)
    if(!shift) {
        if(!uniform_unshifted(input,count,reject))return -1;
        last=shifted_point(input+count-1,0);
    } else {
        for(unsigned i=1;i<count;++i) {
            last=shifted_point(input+i,shift);
            if(first_reject(last)!=reject)return -1;
        }
    }
    publish_uniform_states(view,&first,&last,reject,count);
#else
    points[0]=first;
    for(unsigned i=1;i<count;++i) {
        points[i]=shifted_point(input+i,shift);
        if(first_reject(points[i])!=reject)return -1;
    }
    last=points[count-1];
    const unsigned reached=reject<4?reject+1:4;
    for(unsigned stage=0;stage<reached;++stage) {
        CLIP_STORE(view->states+16*stage,last);
        CLIP_STORE(view->states+16*stage+6,first);
        view->flags[stage]=1;
        view->flags[4+stage]=stage<reject?(uint8_t)count:0;
    }
#endif
    if(reject) {CLIP_STORE(view->scratch,last);CLIP_NOTE(view,1u);}
    if(reject>CLIP_X_POS && out->model_carry && out->first_stage==CLIP_Y_NEG) {
        *out->model_carry=(uint16_t)(0xc24974u>>16);CLIP_NOTE(view,2u);
    }
    if(reject!=4)return 0;
#if defined(FA18_AMIGA_RTG060) && defined(__m68k__)
    if(!shift) {
        memcpy(out->next,input,count*sizeof *input);
        out->next+=count;
    } else for(unsigned i=0;i<count;++i)put(out->next++,shifted_point(input+i,shift));
#else
    for(unsigned i=0;i<count;++i)put(out->next++,points[i]);
#endif
    out->count=(uint16_t)count;
    return project(out);
}
#endif

static int prepare_streamed_polygon(int16_t shift,int16_t count,ClipAccess *view,ClipOutput *out) {
    int16_t i;
    uint8_t *src = ((uint8_t *)&native_game_image.clip_input.vertex[0]);

    /* Stage 0 inline: like clip_stage, but a degenerate crossing only
     * records error 1 and skips the vertex. */
    for (i = 0; i < count; i++, src += 6) {
        ClipPoint cur;
        int s = shift & 63;
        cur.x = (int16_t)(s >= 32 ? 0 : (uint32_t)(int32_t)((Point3 *)src)->x << s);
        cur.y = (int16_t)(s >= 32 ? 0 : (uint32_t)(int32_t)((Point3 *)src)->y << s);
        cur.z = (int16_t)(s >= 32 ? 0 : (uint32_t)(int32_t)((Point3 *)src)->z << s);
        if (view->flags[0]) {
            ClipPoint prev = CLIP_LOAD(view->states);
            if (CLIP_INSIDE(CLIP_Y_POS, prev) != CLIP_INSIDE(CLIP_Y_POS, cur)) {
                int16_t delta = (int16_t)(cur.y - prev.y);
                if ((int16_t)((int16_t)(prev.z - cur.z) + delta) == 0) {
                    CLIP_NOTE(view,4u);
                    native_game_image.error_code = 1;
                    fault_hook();
                    continue;
                }
            }
        }
        clip_y_positive(view,cur,out);
    }
    if (!close_stages(view,out)) {
        native_game_image.clip_errors = (uint16_t)(native_game_image.clip_errors + 1);
        native_game_image.error_code = 0x0A;
        fault_hook();
        return 0;
    }
    if (out->count <= 2) return 0;
    if (!project(out)) return 0;
    return 1;
}

#if defined(FA18_AMIGA_RTG060) && defined(__GNUC__) && defined(__m68k__)
static int prepare_native_stream(int16_t shift,int16_t count,ClipAccess *view,ClipOutput *out) {
    ClipStream060 stream={
        .input=native_game_image.clip_input.vertex,.output=out->next,.states=view->states,
        .scratch=view->scratch,.flags=view->flags,.remaining=(uint16_t)count,
        .shift=(uint16_t)shift&63u,.first_stage=(uint16_t)out->first_stage,
        .carry_present=out->model_carry!=NULL
    };
    const int result=native_clip_stream_060(&stream);
    out->next=stream.output;out->count=stream.count;out->first_stage=stream.first_stage;
    view->writes|=stream.writes;
    if(stream.writes&2u)*out->model_carry=stream.carry;
    if(stream.fatal)fatal_error(stream.fatal);
    if(stream.error) {native_game_image.error_code=stream.error;fault_hook();}
    if(!result) {
        native_game_image.clip_errors=(uint16_t)(native_game_image.clip_errors+1);
        native_game_image.error_code=0x0A;fault_hook();return 0;
    }
    return out->count>2 && project(out);
}
#endif
static int prepare_clipped_polygon(int16_t shift,int16_t count,ClipAccess *view,ClipOutput *out) {
    int16_t i;

    out->next = ((Point3 *)native_game_image.corner_screen);
    out->count = 0;
    for(i=0;i<8;++i) view->flags[i]=0;

#if defined(FA18_NATIVE) && (defined(FA18_AMIGA_RTG040) || defined(FA18_AMIGA_FAST_CORE)) && defined(__GNUC__)
    const int uniform=prepare_uniform_polygon((unsigned)shift&63u,(unsigned)count,view,out);
    if(uniform>=0)return uniform;
#endif

#if defined(FA18_AMIGA_RTG060) && defined(__GNUC__) && defined(__m68k__)
    if(count<=15 && !retained_overlaps(out->model_carry,native_storage_source,0x80000u))
        return prepare_native_stream(shift,count,view,out);
#endif
    return prepare_streamed_polygon(shift,count,view,out);
}

#if defined(FA18_AMIGA_RTG060) && defined(__GNUC__) && defined(__m68k__)
int native_clip_stream_check(void) {
    enum { RECORD_BYTES=CLIP_INPUT-POLY_VERTICES, STATE_BYTES=CLIP_STATES+64-CLIP_FLAGS };
    uint8_t *records=native_storage_view(POLY_VERTICES,RECORD_BYTES);
    uint8_t *flags=native_storage_view(CLIP_FLAGS,STATE_BYTES);
    uint8_t output[RECORD_BYTES],state[STATE_BYTES];
    uint32_t random=0x6ab81f35u;
    unsigned accepted=0;
    for(unsigned trial=0;trial<8192;++trial) {
        const unsigned count=3+trial%13,shift=trial<4096?(trial/13)%3:(trial/13)&63u;
        Point3 *points=native_game_image.clip_input.vertex;
        points[0]=(Point3){0,0,500};points[1]=(Point3){2000,-1500,300};
        for(unsigned i=2;i<count;++i) {
            random=random*1664525u+1013904223u;points[i].x=(int16_t)((random>>16)%4096u-2048u);
            random=random*1664525u+1013904223u;points[i].y=(int16_t)((random>>16)%4096u-2048u);
            random=random*1664525u+1013904223u;points[i].z=(int16_t)((random>>16)%4096u-2048u);
        }
        if(trial>=4096)for(unsigned i=0;i<count;++i) {
            random=random*1664525u+1013904223u;points[i].x=(int16_t)(random>>16);
            random=random*1664525u+1013904223u;points[i].y=(int16_t)(random>>16);
            random=random*1664525u+1013904223u;points[i].z=(int16_t)(random>>16);
        }
        native_game_image.clip_input.count=(uint16_t)count;native_game_image.clip_input.shift=(uint16_t)shift;
        uint16_t carry_a=(uint16_t)random,carry_b=carry_a;
        memset(records,(int)(random&255u),RECORD_BYTES);
        memset(flags,(int)((random>>8)&255u),STATE_BYTES);memset(flags,0,8);
        ClipAccess va=clip_access();
        ClipStream060 probe={.input=points,.output=(Point3 *)native_game_image.corner_screen,
            .states=va.states,.scratch=va.scratch,.flags=va.flags,.remaining=(uint16_t)count,
            .shift=(uint16_t)shift,.first_stage=CLIP_Y_NEG,.carry=carry_a,.carry_present=trial&1u};
        native_clip_stream_060(&probe);
        if(probe.fatal)continue;
        ++accepted;
        memset(records,(int)(random&255u),RECORD_BYTES);
        memset(flags,(int)((random>>8)&255u),STATE_BYTES);memset(flags,0,8);va=clip_access();
        native_game_image.clip_errors=123;native_game_image.error_code=0xabcd;
        ClipOutput a={.next=(Point3 *)native_game_image.corner_screen,
            .model_carry=trial&1?&carry_a:NULL,.first_stage=CLIP_Y_NEG};
        const int result_a=prepare_native_stream((int16_t)shift,(int16_t)count,&va,&a);
        const uint16_t error_a=native_game_image.error_code,errors_a=native_game_image.clip_errors;
        memcpy(output,records,RECORD_BYTES);memcpy(state,flags,STATE_BYTES);
        memset(records,(int)(random&255u),RECORD_BYTES);
        memset(flags,(int)((random>>8)&255u),STATE_BYTES);memset(flags,0,8);
        native_game_image.clip_errors=123;native_game_image.error_code=0xabcd;
        ClipAccess vb=clip_access();
        ClipOutput b={.next=(Point3 *)native_game_image.corner_screen,
            .model_carry=trial&1?&carry_b:NULL,.first_stage=CLIP_Y_NEG};
        const int result_b=prepare_streamed_polygon((int16_t)shift,(int16_t)count,&vb,&b);
        if(result_a!=result_b || carry_a!=carry_b || va.writes!=vb.writes || a.count!=b.count ||
           a.next!=b.next || a.first_stage!=b.first_stage ||
           error_a!=native_game_image.error_code || errors_a!=native_game_image.clip_errors ||
           memcmp(output,records,RECORD_BYTES) || memcmp(state,flags,STATE_BYTES)) {
            printf("Native clip mismatch at trial %u shift %u count %u: results %d/%d carry %04x/%04x writes %u/%u outputs %u/%u stage %u/%u\n",
                trial,shift,count,result_a,result_b,carry_a,carry_b,va.writes,vb.writes,a.count,b.count,a.first_stage,b.first_stage);
            return 0;
        }
    }
    printf("Native assembly clipping: %u complete source-stream comparisons passed\n",accepted);
    return accepted>=8000;
}
#endif

#if defined(FA18_NATIVE) && (defined(FA18_AMIGA_RTG040) || defined(FA18_AMIGA_FAST_CORE)) && defined(__GNUC__)
/* Reuse C2469E's pure geometry preparation, never its drawing. The complete
 * raw input header/tuple key retains signed shifts and word overflow. Four
 * streaming planes emit at most 16*n+15 vertices: n<=15 keeps every possible
 * output write below CLIP_INPUT even for non-convex/wrapped source geometry.
 * Admit small, non-faulting results only. Keep untouched stage gaps, scratch
 * and projected suffixes live; ordinary drawing still reads current colours.
 */
enum { CLIP_PREP_SETS=256,CLIP_PREP_ENTRIES=2*CLIP_PREP_SETS,CLIP_PREP_INPUT=15,CLIP_PREP_OUTPUT=32 };
typedef struct {
    uint32_t hash;
    uint16_t input_count,carry_present,output_count,draw,writes,carry;
    uint8_t input[4+6*CLIP_PREP_INPUT],flags[8],states[4][12],scratch[6];
    uint8_t output[6*CLIP_PREP_OUTPUT],vertices[2+4*CLIP_PREP_OUTPUT];
} ClipPreparation;
static ClipPreparation clip_preparations[CLIP_PREP_ENTRIES];
static uint8_t clip_next[CLIP_PREP_SETS];
static uint32_t clip_map_seen[CLIP_PREP_ENTRIES];
static uint8_t clip_map_seen_next[CLIP_PREP_SETS];
static uint32_t clip_pending_hash;
static inline __attribute__((always_inline)) void clip_copy(void *destination,const void *source,unsigned bytes) {
#if defined(__m68k__)
    const unsigned longs=bytes>>2;
    native_m68k_copy_longs(destination,source,longs);
    if(bytes&2u)native_storage_store16((uint8_t *)destination+4*longs,
        native_storage_load16((const uint8_t *)source+4*longs));
#else
    memcpy(destination,source,bytes);
#endif
}
static int clip_equal(const uint8_t *a,const uint8_t *b,unsigned bytes) {
#if defined(__m68k__)
    const unsigned longs=bytes>>2;
    if(!native_m68k_equal_longs(a,b,longs))return 0;
    return !(bytes&2u) || native_storage_load16(a+4*longs)==native_storage_load16(b+4*longs);
#else
    for(unsigned i=0;i<bytes;i+=2)if(native_storage_load16(a+i)!=native_storage_load16(b+i))return 0;
    return 1;
#endif
}
static ClipPreparation *clip_preparation(unsigned count,uint16_t *carry,int *hit) {
    *hit=0;
    if(count<3 || count>CLIP_PREP_INPUT || !native_storage_source)return NULL;
    /* A retained word within source bytes can change later stage reads.
     * Such calls always keep the original streaming owner. */
    if(retained_overlaps(carry,native_storage_source,0x80000u) ||
       retained_overlaps(carry,clip_preparations,sizeof clip_preparations))return NULL;
    const uint8_t *input=native_storage_source+CLIP_INPUT-0xc00000u;
    unsigned hash=count^((carry!=NULL)<<8);
    for(unsigned i=0;i<4+6*count;i+=2)hash=((hash<<5)|(hash>>27))^native_storage_load16(input+i);
    hash^=hash>>16;hash^=hash>>8;
    const unsigned set=hash&(CLIP_PREP_SETS-1);
    ClipPreparation *entries=&clip_preparations[2*set];
    for(unsigned i=0;i<2;++i) {
        ClipPreparation *entry=&entries[i];
        if(entry->hash==hash && entry->input_count==count && entry->carry_present==(carry!=NULL) &&
           clip_equal(entry->input,input,4+6*count)) {
            clip_next[set]=(uint8_t)(i^1u);*hit=1;return entry;
        }
    }
    /* Moving terrain rarely repeats its complete shifted vertices. Learn
     * only recurring map keys, keeping one-use polygons from replacing
     * the already useful model and map preparations. */
    if(carry && clip_map_seen[2*set]!=hash && clip_map_seen[2*set+1]!=hash) {
        clip_map_seen[2*set+clip_map_seen_next[set]]=hash;
        clip_map_seen_next[set]^=1;
        return NULL;
    }
    const unsigned next=!entries[0].input_count?0u:!entries[1].input_count?1u:clip_next[set];
    clip_next[set]=(uint8_t)(next^1u);clip_pending_hash=hash;
    return &entries[next];
}
static void clip_prepared_restore(const ClipPreparation *entry,ClipAccess *view,uint16_t *carry) {
    clip_copy(view->flags,entry->flags,8);
    for(unsigned i=0;i<4;++i)if(entry->flags[i])clip_copy(view->states+16*i,entry->states[i],12);
    if(entry->writes&1u)clip_copy(view->scratch,entry->scratch,6);
    clip_copy(native_storage_source+CLIP_OUTPUT-0xc00000u,entry->output,6*entry->output_count);
    if(entry->draw)clip_copy(native_storage_source+POLY_VERTICES-0xc00000u,entry->vertices,2+4*entry->output_count);
    if(entry->writes&2u)*carry=entry->carry;
}
static void clip_prepared_save(ClipPreparation *entry,unsigned count,ClipAccess *view,const ClipOutput *out,int draw) {
    if((view->writes&4u) || out->count>CLIP_PREP_OUTPUT || (!draw && out->count>2))return;
    entry->hash=clip_pending_hash;
    entry->input_count=(uint16_t)count;entry->carry_present=out->model_carry!=NULL;
    entry->output_count=out->count;entry->draw=(uint16_t)draw;entry->writes=(uint16_t)view->writes;
    if(view->writes&2u)entry->carry=*out->model_carry;
    clip_copy(entry->input,native_storage_source+CLIP_INPUT-0xc00000u,4+6*count);
    clip_copy(entry->flags,view->flags,8);
    for(unsigned i=0;i<4;++i)if(view->flags[i])clip_copy(entry->states[i],view->states+16*i,12);
    if(view->writes&1u)clip_copy(entry->scratch,view->scratch,6);
    clip_copy(entry->output,native_storage_source+CLIP_OUTPUT-0xc00000u,6*out->count);
    if(draw)clip_copy(entry->vertices,native_storage_source+POLY_VERTICES-0xc00000u,2+4*out->count);
}
#endif

int clip_and_draw_polygon_retained(uint16_t *model_carry) {
    if(native_model_clip_current()) {
        /* Keep the shared input owner intact. Sub faces are convex; allow
         * one extra crossing vertex within the original bounded workspace. */
        static Point3 saved[255],clipped[255];
        const unsigned count=native_game_image.clip_input.count;
        if(count>255u) abort();
        memcpy(saved,native_game_image.clip_input.vertex,sizeof saved);
        const unsigned size=native_model_clip_polygon(clipped,255,saved,count);
        const NativeModelClipPlane *plane=native_model_clip_bind(NULL);
        int result=0;
        if(size>=3) {
            native_game_image.clip_input.count=(uint16_t)size;
            memcpy(native_game_image.clip_input.vertex,clipped,size*sizeof *clipped);
            result=clip_and_draw_polygon_retained(model_carry);
        }
        native_game_image.clip_input.count=(uint16_t)count;
        memcpy(native_game_image.clip_input.vertex,saved,sizeof saved);
        native_model_clip_bind(plane);
        return result;
    }
    native_lockstep_draw_op();
    NativeWidescreen *canvas=native_canvas_current();
    if(canvas) {
        /* Submit unsheared geometry once. Still execute C246A0 on the original
         * bitmap to preserve its scratch, count and retained-result contract. */
        const int drawn=native_canvas_input(canvas,native_canvas_pixels(canvas));
        NativeChunky *chunky=native_chunky_current();
        if(chunky) ++chunky->semantic_only;
        native_canvas_bind(NULL);
#if (defined(FA18_AMIGA_RTG040) || defined(FA18_AMIGA_FAST_CORE)) && defined(__GNUC__)
        const int canonical=reuse_projection(canvas,model_carry,0)?1:clip_and_draw_polygon_retained(model_carry);
#else
        const int canonical=clip_and_draw_polygon_retained(model_carry);
#endif
        if(chunky) --chunky->semantic_only;
        native_canvas_bind(canvas);
        return chunky && !chunky->presented?canonical:drawn;
    }
    const int16_t shift=((int16_t)native_game_image.clip_input.shift),count=((int16_t)native_game_image.clip_input.count);
    if(count<3) {
        native_game_image.error_code = 0x1f;fault_hook();return 0;
    }
    ClipAccess access=clip_access();
    int prepared;
#if defined(FA18_NATIVE) && (defined(FA18_AMIGA_RTG040) || defined(FA18_AMIGA_FAST_CORE)) && defined(__GNUC__)
    int hit;
    ClipPreparation *entry=clip_preparation((unsigned)count,model_carry,&hit);
    if(hit) {
        clip_prepared_restore(entry,&access,model_carry);prepared=entry->draw;
    } else
#endif
    {
        ClipOutput out={.model_carry=model_carry,.first_stage=CLIP_Y_NEG};
        prepared=prepare_clipped_polygon(shift,count,&access,&out);
#if defined(FA18_NATIVE) && (defined(FA18_AMIGA_RTG040) || defined(FA18_AMIGA_FAST_CORE)) && defined(__GNUC__)
        if(entry)clip_prepared_save(entry,(unsigned)count,&access,&out,prepared);
#endif
    }
    if(!prepared)return 0;
    native_draw_clipped_polygon();
    native_game_image.list_count = (uint16_t)(native_game_image.list_count+1);
    return 1;
}

int clip_and_draw_polygon(void) { return clip_and_draw_polygon_retained(NULL); }
