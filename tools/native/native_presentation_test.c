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
#include "render/model.h"
#include "platform/runtime_memory.h"

int main(int argc,char **argv) {
    assert(argc==3 || argc==4);
    const unsigned mode=argc==4?(unsigned)atoi(argv[3]):1;
    assert(mode==1 || (mode>=3 && mode<=8));
    NativeFrontend *game=calloc(1,sizeof *game),*before=calloc(1,sizeof *before);
    NativePresentation *p=calloc(1,sizeof *p);assert(game && before && p);
    native_presentation_init(p);
    char error[256];assert(native_frontend_open(game,argv[1],argv[2],error,sizeof error));
    game->presentation=p;
    native_clock_set_source(NULL,NULL);
    assert(native_presentation_angle(28720,80,32768)==0);
    assert(native_presentation_angle(80,28720,32768)==0);
    assert(native_presentation_angle(100,500,0)==100);
    assert(native_presentation_angle(100,500,65536)==500);
    unsigned seen=0,changed=0,pose_changed=0;
    amiga_runtime_memory_lock(1);
    const unsigned limit=mode==1?9000:mode==3?18000:12000;
    for(unsigned tick=0;tick<limit;++tick) {
        static const unsigned startup[]={1800,3000,4100,5000,5400,6100};
        static const int keys[]={32,50,13,50,49,13};
        static const unsigned mission_ticks[]={1800,3000,4500,6500,8000,14500};
        const int mission_keys[]={32,54,282+(int)mode-3,13,13,49};
        const unsigned *times=mode==1?startup:mission_ticks;
        const int *input=mode==1?keys:mission_keys;
        const unsigned count=mode==1 || mode==3?6:5;
        for(unsigned i=0;i<count;++i) {
            if(tick==times[i]) native_frontend_event(game,input[i],1);
            if(tick==times[i]+2) native_frontend_event(game,input[i],0);
        }
        if(mode==1) {
            if(tick==6250) native_frontend_event(game,'=',1);
            if(tick==8000) native_frontend_event(game,'=',0);
            if(tick==6450) native_frontend_event(game,'p',1);
            if(tick==6452) native_frontend_event(game,'p',0);
            if(tick==6550) native_frontend_event(game,'p',1);
            if(tick==6552) native_frontend_event(game,'p',0);
            if(tick==6700) native_frontend_event(game,'2',1);
            if(tick==6702) native_frontend_event(game,'2',0);
        }
        native_frontend_tick(game);
        if(p->captures<2 || tick<6200 || tick%5) continue;
        memcpy(before,game,sizeof *game);
        const uint16_t retained=native_model_retained_result();
        const NativeClockStats clock=native_clock_stats();
        const uint64_t span=p->current_us-p->previous_us;
        const NativeFrontend *image=native_presentation_draw(p,game,p->current_us+span/4);
        if(image!=game) {
            ++seen;
            const int32_t x=rd_s32(CONTROL_RECORDS+20);
            const uint8_t *v=image->storage.source+CONTROL_RECORDS+20-0xc00000u;
            const uint32_t render_x=(uint32_t)v[0]<<24|(uint32_t)v[1]<<16|(uint32_t)v[2]<<8|v[3];
            pose_changed+=(uint32_t)x!=render_x;
            uint8_t pixels[320*256];memcpy(pixels,image->indices,sizeof pixels);
            image=native_presentation_draw(p,game,p->current_us+3*span/4);
            changed+=memcmp(pixels,image->indices,sizeof pixels)!=0;
        }
        assert(!memcmp(before,game,sizeof *game));
        assert(retained==native_model_retained_result());
        const NativeClockStats after=native_clock_stats();assert(!memcmp(&clock,&after,sizeof clock));
        assert(!amiga_runtime_memory_violations());
    }
    amiga_runtime_memory_lock(0);
    fprintf(stderr,"seen=%u changed=%u pose=%u captures=%u draws=%u stage=%06x screen=%u\n",seen,changed,pose_changed,p->captures,p->draws,rd_u32(STAGE_CALLBACK),game->screen);
    assert(seen>20 && (mode!=1 || (changed>0 && pose_changed>0)));
    assert(rd_u8(MODE_SELECT)==mode);
    printf("%u isolated renders; %u moving poses; %u distinct intermediate images; live state/clock/audio unchanged, zero heap violations\n",seen,pose_changed,changed);
    native_frontend_close(game);free(p);free(before);free(game);
    return 0;
}
