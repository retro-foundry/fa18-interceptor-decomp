#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game/frontend.h"
#include "game/globals.h"
#include "game/clock.h"
#include "render/presentation.h"
#include "render/widescreen.h"
#include "render/model.h"
#include "flight/flight_record_actions.h"
#include "platform/runtime_memory.h"
#include "game/records.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include "game/game_image.h"

static uint16_t word(const NativeFrontend *g,gaddr at) {
    const uint8_t *v=g->storage.source+at-0xc00000u;
    return (uint16_t)(v[0]*256u+v[1]);
}
static int32_t lng(const NativeFrontend *g,gaddr at) {
    return (int32_t)((uint32_t)word(g,at)*65536u+word(g,at+2));
}
static void advance(NativeFrontend *g,unsigned tick) {
    while(g->ticks<tick) native_frontend_tick(g);
}
static const NativeFrontend *image(NativePresentation *p,NativeFrontend *g,
    NativeFrontend *saved,NativeWidescreen *w,uint64_t time,unsigned width) {
    memcpy(saved,g,sizeof *g);
    const NativeClockStats clock=native_clock_stats();
    const uint16_t retained=native_model_retained_result();
    const NativeFrontend *view;
    if(width) {w->width=width;view=native_presentation_canvas(p,g,time,w);}
    else view=native_presentation_draw(p,g,time);
    assert(view!=g);
    assert(!memcmp(saved,g,sizeof *g));
    const NativeClockStats after=native_clock_stats();
    assert(!memcmp(&clock,&after,sizeof clock));
    assert(retained==native_model_retained_result());
    assert(!amiga_runtime_memory_violations());
    return view;
}
static void born(NativePresentation *p,gaddr r) {
    const unsigned slot=(r-CONTROL_RECORDS)/512;
    for(unsigned axis=0;axis<3;++axis)
        assert(lng(p->previous,r+20+4*axis)==lng(p->current,r+20+4*axis));
    assert(!memcmp(p->previous->storage.source+r-0xc00000u,
                   p->current->storage.source+r-0xc00000u,512));
    assert(p->spawn_mask&(1u<<slot));
    assert(!p->pending_spawn_mask);
}
static void initialized(void *context,gaddr record) {
    native_presentation_spawn(context,record);
}
static void wing_origin(const NativeFrontend *g,gaddr missile) {
    const gaddr parent=CONTROL_RECORDS;
    const uint8_t inventory=g->storage.source[parent+95-0xc00000u];
    const uint8_t aircraft=g->storage.source[parent+98-0xc00000u];
    const uint8_t category=g->storage.source[parent+99-0xc00000u]&0xf0;
    /* The source action-motion owner chooses the hardpoint from the stores, then
     * transforms it through the launching aircraft's inverse matrix. */
    const unsigned hardpoint=category==0x30?(inventory&15)+2:inventory>>4;
    const gaddr coefficients=(aircraft==16?0xc23a32u:0xc23a56u)+6*hardpoint;
    for(unsigned axis=0;axis<3;++axis) {
        int32_t offset=0;
        for(unsigned k=0;k<3;++k)
            offset+=(int16_t)word(g,coefficients+2*k)*
                (int16_t)word(g,parent+146+6*axis+2*k);
        assert(lng(g,missile+20+4*axis)==lng(g,parent+20+4*axis)+(offset>>6));
    }
}
int main(int argc,char **argv) {
    assert(argc==3);
    NativeFrontend *g=calloc(1,sizeof *g),*saved=calloc(1,sizeof *saved);
    NativePresentation *p=calloc(1,sizeof *p);
    NativeWidescreen *w=calloc(1,sizeof *w);
    uint8_t *pixels=calloc(NATIVE_WIDE_MAX_WIDTH,NATIVE_WIDE_HEIGHT);
    assert(g && saved && p && w && pixels);
    char error[256];assert(native_frontend_open(g,argv[1],argv[2],error,sizeof error));
    native_presentation_init(p);g->presentation=p;g->flight_cadence.enabled=1;
    native_clock_set_source(NULL,NULL);native_frontend_start_demo(g);
    amiga_runtime_memory_lock(1);
    const gaddr missile=CONTROL_RECORDS+512;
    advance(g,4593);
    assert(!(word(p->current,missile)&0x40u));
    const unsigned captures=p->captures,resets=p->resets;
    advance(g,4594);
    assert(p->captures==captures+1 && p->resets==resets);
    assert(word(p->current,missile)&0x40u);
    assert(p->current->storage.source[missile+98-0xc00000u]==1);
    born(p,missile);
    const uint64_t span=p->current_us-p->previous_us;
    assert(span==140000);
    /* Actual original launch, including position and orientation, not a
     * synthetic distance threshold. It has not moved on this source update. */
    assert(lng(p->current,missile+20)==288672612);
    assert(lng(p->current,missile+24)==1024880);
    assert(lng(p->current,missile+28)==295426221);
    wing_origin(p->current,missile);
    static const unsigned widths[]={0,500,658,1002,1126};
    unsigned images=0;
    for(unsigned k=0;k<5;++k) for(unsigned f=0;f<=4;++f) {
        const uint64_t time=p->current_us+span*f/4;
        const NativeFrontend *v=image(p,g,saved,w,time,widths[k]);
        assert(v->render_hidden_records==(f<4?p->spawn_mask:0));
        for(unsigned a=0;a<3;++a) {
            assert(lng(v,missile+20+4*a)==lng(p->current,missile+20+4*a));
            assert(word(v,missile+102+2*a)==word(p->current,missile+102+2*a));
        }
        if(f==4) wing_origin(v,missile);
        /* Compare the actual scene with the same pose and an inactive missile.
         * Checking only the three C22xxx entry points missed C1ED4C's direct
         * template draw, which exposed the new missile beside the old aircraft. */
        const unsigned size=widths[k]?widths[k]*256:320*256;
        memcpy(pixels,widths[k]?w->indices:v->indices,size);
        uint8_t *flags=p->current->storage.source+missile+1-0xc00000u;
        const uint8_t active=*flags;*flags&=(uint8_t)~0x40u;
        v=image(p,g,saved,w,time,widths[k]);
        *flags=active;
        const int changed=memcmp(pixels,widths[k]?w->indices:v->indices,size)!=0;
        assert(changed==(f==4));
        ++images;
    }
    /* Hidden records bypass every original record-model arm, including the
     * inactive negative-lifetime arm which would otherwise reactivate a slot.
     * The direct template arm must obey the same lifetime boundary. */
    image(p,g,saved,w,p->current_us,500);
    native_storage_bind(&p->work.storage);
    native_game_image.page.c4.vars.script_record = 512;GAME_REF(Shape_w0_l14_w4C, missile)->w0 = 0;GAME_REF(Shape_w0_l14_w4C, missile)->w4C = -1;
    const unsigned model_calls=p->work.model_calls;
    static const gaddr routes[]={0xc1ed4cu,0xc22ac0u,0xc22b1au,0xc22bbau};
    for(unsigned k=0;k<4;++k) {
        const ScenePlacementCall call={.routine=routes[k],.prior_result=73};
        assert(native_scene_placement(&p->work,&call)==73);
        assert(!GAME_REF(Shape_w0_l14_w4C, missile)->w0 && GAME_REF(Shape_w0_l14_w4C, missile)->w4C==-1);
        assert(p->work.model_calls==model_calls);
    }
    native_storage_bind(&g->storage);
    const uint64_t launch_time=p->current_us;
    advance(g,4601);
    assert(!p->spawn_mask && p->previous_us==launch_time);
    for(unsigned k=0;k<5;++k) for(unsigned f=0;f<=4;++f) {
        const NativeFrontend *v=image(p,g,saved,w,p->current_us+(p->current_us-p->previous_us)*f/4,widths[k]);
        assert(!v->render_hidden_records);
        for(unsigned a=0;a<3;++a) {
            const int32_t old=lng(p->previous,missile+20+4*a),now=lng(p->current,missile+20+4*a);
            assert(lng(v,missile+20+4*a)==old+((int64_t)now-old)*f/4);
        }
        ++images;
    }
    /* A source initializer can replace a slot without a detectable flag/type
     * change. Exercise the real common fire owner twice at the same position. */
    const FlightActionHooks hooks={.context=p,.initialized=initialized};
    FlightActionState action={.record=missile,.source=CONTROL_RECORDS};
    native_storage_bind(&g->storage);
    CONTROL_RECORD(CONTROL_RECORDS)->f5F = 0x22;
    native_game_image.page.c4.vars.u59B4.stream_mode = 1;
    try_primary_flight_record_action(action,&hooks);
    ++g->ticks;native_presentation_capture(p,g);
    const uint16_t flags=word(p->current,missile),type=word(p->current,missile+98);
    const int32_t start=lng(p->current,missile+20);
    try_primary_flight_record_action(action,&hooks);
    /* Identical identity bits and a small displacement used to blend old life. */
    assert(!((flags^GAME_REF(Shape_w0_l14_w4C, missile)->w0)&0x80c0u));
    assert(word(g,missile+98)==type);
    GAME_REF(Shape_w0_l14_w4C, missile)->l14 = start+16;
    ++g->ticks;native_presentation_capture(p,g);
    born(p,missile);
    for(unsigned k=0;k<5;++k) {
        const NativeFrontend *v=image(p,g,saved,w,p->current_us,widths[k]);
        assert(v->render_hidden_records&(1u<<1));
        assert(lng(v,missile+20)==start+16);
        ++images;
    }
    /* A camera cut has no delayed interval: show the new lifetime immediately,
     * and discard both the consumed event and its previous interval mask. */
    p->reset_pending=1;native_presentation_spawn(p,missile);
    ++g->ticks;native_presentation_capture(p,g);
    assert(!p->spawn_mask && !p->pending_spawn_mask);
    assert(p->current_us==p->previous_us);
    const NativeFrontend *v=image(p,g,saved,w,p->current_us,500);
    assert(!v->render_hidden_records);++images;
    /* Recreating the viewed record also invalidates the attached camera even
     * when its view selector, flags and nearby position still match. */
    native_presentation_spawn(p,CONTROL_RECORDS+word(p->current,VIEW_RECORD));
    ++g->ticks;native_presentation_capture(p,g);
    assert(!p->spawn_mask && p->current_us==p->previous_us);
    v=image(p,g,saved,w,p->current_us,500);
    assert(!v->render_hidden_records);++images;
    amiga_runtime_memory_lock(0);
    assert(!amiga_runtime_memory_violations());
    printf("Spawn history: original wing origin, %u pose checks, 25 visibility image pairs, four model routes, matching-identity slot reuse and camera cuts; live state/clock/allocations unchanged\n",images);
    native_frontend_close(g);free(pixels);free(w);free(p);free(saved);free(g);return 0;
}
