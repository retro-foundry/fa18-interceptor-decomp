#ifdef NDEBUG
#undef NDEBUG
#endif
#include "render/polygon_clip.h"
#include "game/globals.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "tool_memory.h"

static ClipPoint point(gaddr a) {return (ClipPoint){GAME_REF(Shape_w0_w2_w4, a)->w0,GAME_REF(Shape_w0_w2_w4, a)->w2,GAME_REF(Shape_w0_w2_w4, a)->w4};}
static void store(gaddr a,ClipPoint p) {GAME_REF(Shape_w0_w2_w4, a)->w0 = p.x;GAME_REF(Shape_w0_w2_w4, a)->w2 = p.y;GAME_REF(Shape_w0_w2_w4, a)->w4 = p.z;}
static int in(int stage,ClipPoint p) {
    const int16_t v=stage==0?p.y:stage==1?(int16_t)-p.y:stage==2?p.x:(int16_t)-p.x;
    return v<=p.z;
}
static void reference(int stage,ClipPoint cur,ClipOutput *out);
/* Original C2469E/C247C0/C248B2/C24996 order, using scalar memory accesses. */
static void pass(int stage,ClipPoint p,ClipOutput *out,int scratch) {
    if(scratch) store(CLIP_SCRATCH,p);
    if(stage<3) {
        if(out->model_carry && out->first_stage==CLIP_Y_NEG && stage==CLIP_X_POS)
            *out->model_carry=(uint16_t)(0xc24974u>>16);
        reference(stage+1,p,out);
    } else {store(out->next,p);out->next+=6;++out->count;}
    wr_u8(GAME_ADDR(Vars_C4, Vars_C4_base, clip_flags_04) + stage, (uint8_t)(rd_u8(GAME_ADDR(Vars_C4, Vars_C4_base, clip_flags_04) + stage)+1));
}
static void reference(int stage,ClipPoint cur,ClipOutput *out) {
    const gaddr prev_at=CLIP_STATES+16*stage;
    if(!rd_u8(GAME_ADDR(Vars_C4, Vars_C4_base, clip_flags) + stage)) {
        store(prev_at+6,cur);wr_u8(GAME_ADDR(Vars_C4, Vars_C4_base, clip_flags) + stage, (uint8_t)(rd_u8(GAME_ADDR(Vars_C4, Vars_C4_base, clip_flags) + stage)+1));
    } else {
        const ClipPoint prev=point(prev_at);
        if(in(stage,prev)!=in(stage,cur)) {
            if(out->model_carry && out->first_stage==CLIP_X_POS && stage==CLIP_X_NEG)
                *out->model_carry=(uint16_t)cur.y;
            const ClipPoint crossing=clip_crossing(stage,prev,cur);
            store(CLIP_SCRATCH,crossing);store(prev_at,cur);pass(stage,crossing,out,0);
            goto test;
        }
    }
    store(prev_at,cur);
test:
    if(in(stage,cur)) pass(stage,cur,out,stage<3);
}
static uint32_t random_state=0x7314f19bu;
static unsigned random_word(void) {random_state=random_state*1664525u+1013904223u;return random_state>>16;}
static ClipPoint random_point(void) {
    ClipPoint p={(int16_t)((int)(random_word()%8193)-4096),(int16_t)((int)(random_word()%8193)-4096),
        (int16_t)(1+random_word()%8192)};return p;
}
/* Equal previous/current points exercise signed-word plane negation at its
 * limits without manufacturing a degenerate crossing or divide-by-zero. */
static const ClipPoint boundary_points[8]={
    {-32768,-32768,-32768},{32767,32767,32767},
    {-32768,32767,1},{32767,-32768,1},
    {0,0,-32768},{-32768,0,32767},{0,-32768,32767},{0,0,0}
};
static void write_point(NativeStorage *s,gaddr a,ClipPoint p) {
    uint8_t *v=native_storage_span(s,a,6);
    native_storage_store16(v,(uint16_t)p.x);native_storage_store16(v+2,(uint16_t)p.y);
    native_storage_store16(v+4,(uint16_t)p.z);
}
int main(void) {
    NativeStorage *a=calloc(1,sizeof *a),*b=calloc(1,sizeof *b);assert(a && b);
    for(unsigned i=0;i<sizeof a->source;++i) a->source[i]=(uint8_t)(i*37u+11u);
    memcpy(b,a,sizeof *a);
#ifdef FA18_AMIGA
    const unsigned cases=2048;
#else
    const unsigned cases=32768;
#endif
    for(unsigned test=0;test<cases;++test) {
        const unsigned stage=test&3u,first=(test>>2)&3u;
        const int boundary=test<512;
        const ClipPoint p=boundary?boundary_points[test>>6]:random_point();
        for(unsigned k=0;k<4;++k) {
            const ClipPoint prev=boundary?p:random_point(),initial=boundary?p:random_point();
            write_point(a,CLIP_STATES+16*k,prev);write_point(b,CLIP_STATES+16*k,prev);
            write_point(a,CLIP_STATES+16*k+6,initial);write_point(b,CLIP_STATES+16*k+6,initial);
            a->source[CLIP_FLAGS-0xc00000u+k]=b->source[CLIP_FLAGS-0xc00000u+k]=(uint8_t)((test>>k)&1u);
            a->source[CLIP_FLAGS-0xc00000u+4+k]=b->source[CLIP_FLAGS-0xc00000u+4+k]=(uint8_t)(255-k+test);
        }
        uint16_t carry_a=0x1ead,carry_b=carry_a;
        uint16_t *ca=test&16u?&carry_a:NULL,*cb=test&16u?&carry_b:NULL;
        if(test&32u) {ca=(uint16_t *)(a->source+CLIP_FLAGS-0xc00000u+4);cb=(uint16_t *)(b->source+CLIP_FLAGS-0xc00000u+4);}
        const gaddr output=test&64u?CLIP_STATES+16*((test>>7)&3u):CLIP_OUTPUT+(test>>9&1u);
        ClipOutput oa={.next=output,.count=(uint16_t)(0xfffeu+test%3u),.model_carry=ca,.first_stage=(int)first},ob=oa;
        ob.model_carry=cb;
        native_storage_bind(a);reference((int)stage,p,&oa);
        native_storage_bind(b);clip_stage((int)stage,p,&ob);
        assert(oa.next==ob.next && oa.count==ob.count && oa.first_stage==ob.first_stage && carry_a==carry_b);
        assert(!memcmp(a->source+CLIP_FLAGS-0xc00000u-8,b->source+CLIP_FLAGS-0xc00000u-8,CLIP_STATES+72-CLIP_FLAGS+8));
        assert(!memcmp(a->source+CLIP_OUTPUT-0xc00000u-8,b->source+CLIP_OUTPUT-0xc00000u-8,80));
    }
    assert(!memcmp(a,b,sizeof *a));native_storage_bind(NULL);free(b);free(a);
    printf("Clipping stages: %u scalar-oracle cases including 512 signed-word boundary cases, four stage entries/retained closing tags, counter wrap, odd output, live output/carry aliases and full storage match\n",cases);
    return 0;
}
