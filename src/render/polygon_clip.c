#include "render/storage_view.h"
#include "render/polygon_clip.h"

#include "game/fault.h"
#include "game/globals.h"
#include "game/storage.h"
#include "math/integer.h"
#include "render/render_polygon.h"
#ifdef FA18_NATIVE
#include "render/widescreen.h"
#include "render/chunky.h"
#endif

/* Stage layout: stage k's previous vertex at CLIP_STATES + $10k, its first
 * at + 6; flags: started[k] at CLIP_FLAGS + k, passed[k] at + 4 + k. */

static ClipPoint get(gaddr a) {
    ClipPoint p;
    p.x = rd_s16(a);
    p.y = rd_s16(a + 2);
    p.z = rd_s16(a + 4);
    return p;
}

static void put(gaddr a, ClipPoint p) {
    wr_s16(a, p.x);
    wr_s16(a + 2, p.y);
    wr_s16(a + 4, p.z);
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
    int16_t q, r;
    divs_w(dividend, divisor, &q, &r);
    if (r < 0) r = (int16_t)-r;
    if (half > r) return q;
    return (int16_t)(q < 0 ? q - 1 : q + 1);
}

#if defined(FA18_AMIGA_RTG040) && defined(__GNUC__)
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
typedef struct {uint8_t *flags,*states,*scratch;} ClipAccess;
static ClipAccess clip_access(void) {
    uint8_t *p=native_storage_view(CLIP_FLAGS,CLIP_STATES+64-CLIP_FLAGS);
    return (ClipAccess){p,p+CLIP_STATES-CLIP_FLAGS,p+CLIP_SCRATCH-CLIP_FLAGS};
}
#define CLIP_LOAD(p) ((ClipPoint){(int16_t)native_storage_load16(p), \
    (int16_t)native_storage_load16((p)+2),(int16_t)native_storage_load16((p)+4)})
#define CLIP_STORE(p,value) do { \
    native_storage_store16((p),(uint16_t)(value).x); \
    native_storage_store16((p)+2,(uint16_t)(value).y); \
    native_storage_store16((p)+4,(uint16_t)(value).z); \
} while(0)
/* Compile the four source planes separately. Constant stage numbers remove
 * the generic per-vertex plane switch and recursive-stage dispatch.
 * X_POS passing during Y_NEG closure retains C24974's high return word;
 * X_NEG crossing during X_POS closure retains C249D6's current Y word. */
#define CLIP_APPEND(view,p,out) do { \
    put((out)->next,(p));(out)->next+=6;++(out)->count; \
} while(0)
#define CLIP_PASS(stage,next,view,p,out,through_scratch) do { \
    if(through_scratch) CLIP_STORE(view->scratch,p); \
    if((stage)==CLIP_X_POS && out->model_carry && out->first_stage==CLIP_Y_NEG) \
        *out->model_carry=(uint16_t)(0xc24974u>>16); \
    next(view,p,out); \
    ++view->flags[4+(stage)]; \
} while(0)
#if defined(FA18_AMIGA_RTG040) && defined(__GNUC__)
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
            if((stage)==CLIP_X_NEG && out->model_carry && out->first_stage==CLIP_X_POS) \
                *out->model_carry=(uint16_t)cur.y; \
            const ClipPoint crossing=clip_crossing((stage),prev,cur); \
            CLIP_STORE(view->scratch,crossing);CLIP_STORE(view->states+16*(stage),cur); \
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
                wr_u16(ERROR_CODE, (uint16_t)(6 + stage));
                fault_hook();
                return 0;
            }
        }
        crossing = clip_crossing(stage, first, last);
        if (stage < CLIP_X_NEG) {
            CLIP_STORE(view->scratch,crossing);
            out->first_stage = stage + 1;
            feed(view,stage+1,crossing,out);
        } else {
            put(out->next, crossing);
            out->next += 6;
            out->count++;
        }
    }
    return 1;
}

#if defined(FA18_NATIVE) && defined(FA18_AMIGA_RTG040) && defined(__GNUC__)
/* The canvas has already shifted/projected these exact input vertices.
 * No source stage crosses when all coordinates are inside the four planes.
 * Preserve each stage's final tuples, flags, output and retained high word. */
static int retained_overlaps(const uint16_t *word,const void *bytes,unsigned count) {
    const uintptr_t a=(uintptr_t)word,b=(uintptr_t)bytes;
    return word && (a>=b?a-b<count:b-a<2);
}
static int reuse_projection(NativeWidescreen *canvas,uint16_t *carry) {
    const unsigned count=rd_u16(CLIP_INPUT+2);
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
    native_storage_store16(vertices,(uint16_t)count);
    const int left=(int)(canvas->width-320)/2,top=NATIVE_WIDE_HEIGHT-200;
    for(unsigned i=0;i<count;++i) {
        const NativeCanvasPoint p=points[i];
        const ClipPoint value={(int16_t)p.x,(int16_t)p.y,(int16_t)p.z};
        CLIP_STORE(output+6*i,value);
        int x=canvas->scratch.screen[i].x-left,y=canvas->scratch.screen[i].y-top;
        if(x<0)x=0;else if(x>319)x=319;
        if(y<0)y=0;else if(y>179)y=179;
        native_storage_store16(vertices+2+4*i,(uint16_t)x);
        native_storage_store16(vertices+4+4*i,(uint16_t)y);
    }
    const ClipPoint first={(int16_t)points[0].x,(int16_t)points[0].y,(int16_t)points[0].z};
    const ClipPoint last={(int16_t)points[count-1].x,(int16_t)points[count-1].y,(int16_t)points[count-1].z};
    for(unsigned stage=0;stage<4;++stage) {
        CLIP_STORE(view.states+16*stage,last);CLIP_STORE(view.states+16*stage+6,first);
        view.flags[stage]=1;view.flags[4+stage]=(uint8_t)count;
    }
    CLIP_STORE(view.scratch,last);
    if(carry)*carry=(uint16_t)(0xc24974u>>16);
    draw_polygon();
    wr_u16(LIST_COUNT,(uint16_t)(rd_u16(LIST_COUNT)+1));
    return 1;
}
#endif

/* Project the clipped vertices into POLY_VERTICES; 0 at z <= 0. */
static int project(const ClipOutput *out) {
    gaddr src = CLIP_OUTPUT, dst = POLY_VERTICES;
    int i;
    wr_u16(dst, out->count);
    dst += 2;
    for (i = 0; i < out->count; i++, src += 6) {
        ClipPoint p = get(src);
        int16_t x, y, q, r;
        if (p.z <= 0) return 0;
        divs_w((int32_t)p.x * 0xA0, p.z, &q, &r);
        x = (int16_t)(q + 0xA0);
        if (x < 0) x = 0; else if (x >= 0x140) x = 0x13F;
        divs_w((int32_t)p.y * 0x5A, p.z, &q, &r);
        y = (int16_t)(q + 0x5A);
        if (y < 0) y = 0; else if (y >= 0xB4) y = 0xB3;
        wr_s16(dst, (int16_t)(0x13F - x));
        wr_s16(dst + 2, (int16_t)(0xB3 - y));
        dst += 4;
    }
    return 1;
}

int clip_and_draw_polygon_retained(uint16_t *model_carry) {
#ifdef FA18_NATIVE
    NativeWidescreen *canvas=native_canvas_current();
    if(canvas) {
        /* Submit unsheared geometry once. Still execute C246A0 on the original
         * bitmap to preserve its scratch, count and retained-result contract. */
        const int drawn=native_canvas_input(canvas,native_canvas_pixels(canvas));
        NativeChunky *chunky=native_chunky_current();
        if(chunky) ++chunky->semantic_only;
        native_canvas_bind(NULL);
#if defined(FA18_AMIGA_RTG040) && defined(__GNUC__)
        const int canonical=reuse_projection(canvas,model_carry)?1:clip_and_draw_polygon_retained(model_carry);
#else
        const int canonical=clip_and_draw_polygon_retained(model_carry);
#endif
        if(chunky) --chunky->semantic_only;
        native_canvas_bind(canvas);
        return chunky && !chunky->presented?canonical:drawn;
    }
#endif
    int16_t shift = rd_s16(CLIP_INPUT), count = rd_s16(CLIP_INPUT + 2), i;
    gaddr src = CLIP_INPUT + 4;
    ClipOutput out = {.model_carry=model_carry, .first_stage=CLIP_Y_NEG};

    if (count < 3) {
        wr_u16(ERROR_CODE, 0x1F);
        fault_hook();
        return 0;
    }
    ClipAccess access=clip_access();ClipAccess *view=&access;
    out.next = CLIP_OUTPUT;
    out.count = 0;
    for(i=0;i<8;++i) view->flags[i]=0;

    /* Stage 0 inline: like clip_stage, but a degenerate crossing only
     * records error 1 and skips the vertex. */
    for (i = 0; i < count; i++, src += 6) {
        ClipPoint cur;
        int s = shift & 63;
        cur.x = (int16_t)(s >= 32 ? 0 : (uint32_t)(int32_t)rd_s16(src) << s);
        cur.y = (int16_t)(s >= 32 ? 0 : (uint32_t)(int32_t)rd_s16(src + 2) << s);
        cur.z = (int16_t)(s >= 32 ? 0 : (uint32_t)(int32_t)rd_s16(src + 4) << s);
        if (view->flags[0]) {
            ClipPoint prev = CLIP_LOAD(view->states);
            if (CLIP_INSIDE(CLIP_Y_POS, prev) != CLIP_INSIDE(CLIP_Y_POS, cur)) {
                int16_t delta = (int16_t)(cur.y - prev.y);
                if ((int16_t)((int16_t)(prev.z - cur.z) + delta) == 0) {
                    wr_u16(ERROR_CODE, 1);
                    fault_hook();
                    continue;
                }
            }
        }
        clip_y_positive(view,cur,&out);
    }
    if (!close_stages(view,&out)) {
        wr_u16(CLIP_ERRORS, (uint16_t)(rd_u16(CLIP_ERRORS) + 1));
        wr_u16(ERROR_CODE, 0x0A);
        fault_hook();
        return 0;
    }
    if (out.count <= 2) return 0;
    if (!project(&out)) return 0;
    draw_polygon();
    wr_u16(LIST_COUNT, (uint16_t)(rd_u16(LIST_COUNT) + 1));
    return 1;
}

int clip_and_draw_polygon(void) { return clip_and_draw_polygon_retained(NULL); }
