#ifdef NDEBUG
#undef NDEBUG
#endif
#include "game/frontend.h"
#include "game/game_image.h"
#include "game/clock.h"
#include "flight/flight.h"
#include "render/presentation.h"
#include "render/extended.h"
#include "render/model.h"
#include "platform/runtime_memory.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Exercise the actual typed game at both restored rates. Extra world/HUD
 * draws must preserve every live byte and the original timer/audio owners. */
int main(int argc,char **argv) {
    assert(argc==4);
    const unsigned rate=(unsigned)atoi(argv[3]);assert(rate==50 || rate==60);
    NativeFrontend *game=calloc(1,sizeof *game),*before=malloc(sizeof *before);
    NativePresentation *p=malloc(sizeof *p);
    NativeWidescreen *wide=calloc(1,sizeof *wide);
    struct GameImage *state=malloc(sizeof *state);
    assert(game && before && p && wide && state);
    char error[256];assert(native_frontend_open(game,argv[1],argv[2],error,sizeof error));
    native_presentation_init(p);game->presentation=p;
    native_simulation_time_init(&game->simulation_time,rate);
    game->simulation_draw=1;game->flight_cadence.enabled=1;
    native_extended_prepare(wide);native_frontend_start_demo(game);
    unsigned draws=0,worlds=0,blended=0;
    amiga_runtime_memory_lock(1);
    for(unsigned step=1;step<=rate*35;++step) {
        game->fog_enabled=step>rate*20;
        const int pal_due=step*50/rate!=(step-1)*50/rate;
        native_frontend_step(game,pal_due,(uint64_t)step*1000000/rate);
        if(!p->captures || step%7) continue;
        memcpy(before,game,sizeof *before);memcpy(state,&native_game_image,sizeof *state);
        const NativeClockStats clock=native_clock_stats();
        const uint16_t retained=native_model_retained_result();
        const uint64_t span=p->current_us-p->previous_us;
        /* Uneven extra draws cover endpoints, interpolation and clamping at
         * a faster presentation cadence without advancing simulation. */
        for(unsigned phase=0;phase<5;++phase) {
            const uint64_t now=p->current_us+span*phase/4;
            const NativeFrontend *view=native_presentation_draw(p,game,now);
            if(view==game) continue;
            ++draws;
            assert(!memcmp(before,game,sizeof *before));assert(!memcmp(state,&native_game_image,sizeof *state));
            const struct GameImage *a=(const struct GameImage *)p->previous->storage.source;
            const struct GameImage *b=(const struct GameImage *)p->current->storage.source;
            const struct GameImage *output=(const struct GameImage *)view->storage.source;
            if(span) for(unsigned axis=0;axis<3;++axis)
                if(a->control[0].position[axis]!=b->control[0].position[axis] &&
                   output->control[0].position[axis]!=b->control[0].position[axis]) {++blended;break;}
            native_extended_draw(wide,p,game,view,now,native_extended_width(phase&1?21:16,9,10,11));
            if(wide->world_passes) {assert(wide->world_passes==1);++worlds;}
            assert(!memcmp(before,game,sizeof *before));assert(!memcmp(state,&native_game_image,sizeof *state));
            assert(native_model_retained_result()==retained);
            const NativeClockStats after=native_clock_stats();
            assert(clock.requests==after.requests && clock.last_microseconds==after.last_microseconds);
            p->interpolation_enabled=0;
            view=native_presentation_draw(p,game,now);
            assert(view!=game);
            output=(const struct GameImage *)view->storage.source;
            assert(!memcmp(output->control[0].position,b->control[0].position,sizeof b->control[0].position));
            assert(!memcmp(before,game,sizeof *before));assert(!memcmp(state,&native_game_image,sizeof *state));
            p->interpolation_enabled=1;
        }
    }
    assert(draws>20 && worlds>20 && blended>0);
    assert(!amiga_runtime_memory_violations());amiga_runtime_memory_lock(0);
    printf("%u Hz: %u isolated images, %u continuous world draws, %u blended aircraft poses; live image, buffers, input, audio and clocks preserved\n",rate,draws,worlds,blended);
    native_frontend_close(game);free(game);free(before);free(p);free(wide);free(state);
    return 0;
}
