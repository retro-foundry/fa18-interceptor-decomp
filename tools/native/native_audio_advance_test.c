/* Hardware scheduling must retain the PCM path's exact request order,
 * timestamps, byte phases and original voice RAM, without producing PCM. */
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "game/frontend.h"
#include "game/game_image.h"
#include "game/clock.h"
#include "platform/runtime_memory.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef FA18_TEST_CLOCK32
void native_audio_advance_clock32(NativeAudio *,unsigned,unsigned);
#define native_audio_advance native_audio_advance_clock32
#endif

typedef struct {NativeAudioEvent events[256];unsigned count;} Events;
static void record(void *context,const NativeAudioEvent *event) {
    Events *e=context;assert(e->count<256);e->events[e->count++]=*event;
}
int main(int argc,char **argv) {
    assert(argc==3);
    NativeFrontend *g=calloc(1,sizeof *g);
    NativeStorage *before=malloc(sizeof *before),*expected=malloc(sizeof *expected);
    struct GameImage *image_before=malloc(sizeof *image_before),*image_expected=malloc(sizeof *image_expected);
    int16_t pcm[4096*2];assert(g && before && expected && image_before && image_expected);
    static const unsigned blocks[]={0,1,2,31,960,4096};
    unsigned checks=0,requests=0;
    for(unsigned run=0;run<4;++run) {
        const unsigned demo=run&1,rate=run<2?44100:48000;
        char error[256];assert(native_frontend_open(g,argv[1],argv[2],error,sizeof error));
        g->flight_cadence.enabled=1;native_clock_set_source(NULL,NULL);
        if(demo) native_frontend_start_demo(g);
        for(unsigned tick=0;tick<2000;++tick) {
            g->audio.observe=NULL;native_frontend_tick(g);
            const unsigned frames=blocks[tick%6];
            NativeAudio initial=g->audio;Events reference={0},actual={0};
            memcpy(before,&g->storage,sizeof *before);
            memcpy(image_before,&native_game_image,sizeof *image_before);
            g->audio.observe=record;g->audio.observe_context=&reference;
            native_audio_render(&g->audio,pcm,frames,rate);
            NativeAudio rendered=g->audio;memcpy(expected,&g->storage,sizeof *expected);
            memcpy(image_expected,&native_game_image,sizeof *image_expected);
            g->audio=initial;memcpy(&g->storage,before,sizeof *before);
            memcpy(&native_game_image,image_before,sizeof *image_before);
            g->audio.observe=record;g->audio.observe_context=&actual;
            native_audio_advance(&g->audio,frames,rate);
            assert(!memcmp(expected,&g->storage,sizeof *expected));
            assert(!memcmp(image_expected,&native_game_image,sizeof *image_expected));
            assert(!memcmp(rendered.channels,g->audio.channels,sizeof rendered.channels));
            assert(!memcmp(rendered.streams,g->audio.streams,sizeof rendered.streams));
            assert(rendered.sample_requests==g->audio.sample_requests);
            assert(rendered.sample_frames==g->audio.sample_frames && rendered.pending==g->audio.pending);
            assert(reference.count==actual.count);
            for(unsigned i=0;i<actual.count;++i) {
                const NativeAudioEvent *a=&reference.events[i],*b=&actual.events[i];
                assert(a->kind==b->kind && a->channel==b->channel && a->tick==b->tick &&
                    a->output_frame==b->output_frame && a->voice==b->voice);
                assert(!memcmp(&a->sample,&b->sample,sizeof a->sample));
                assert(a->buffer.data==b->buffer.data && a->buffer.bytes==b->buffer.bytes);
            }
            requests+=actual.count;++checks;
        }
        g->audio.observe=NULL;native_frontend_close(g);
    }
    printf("Hardware audio: %u blocks, %u requests; PCM-identical RAM, streams and event timing\n",checks,requests);
    free(image_expected);free(image_before);free(expected);free(before);free(g);return 0;
}
