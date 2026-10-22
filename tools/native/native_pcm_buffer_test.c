/* Component ownership check using the actual frontend's sample resolver.
 * Synthetic voice inputs exercise the boundary; normal-key PCM replays are
 * checked separately and never receive these component states. */
#include "game/frontend.h"
#include "audio/sound.h"
#include "game/globals.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game/game_image.h"
#include "tool_memory.h"

int main(int argc,char **argv) {
    if(argc!=3) return 1;
    NativeFrontend *game=calloc(1,sizeof *game);
    NativeStorage *other=calloc(1,sizeof *other);
    NativeStorage *before=calloc(1,sizeof *before),*expected=calloc(1,sizeof *expected);
    char error[256];
    if(!game || !other || !before || !expected || !native_frontend_open(game,argv[1],argv[2],error,sizeof error)) {
        fprintf(stderr,"PCM owner startup: %s\n",game && other?error:"allocation failed");return 1;
    }
    static const gaddr bases[]={0x7000,0xc60000};
    const gaddr voice=rd_u32(GAME_ADDR(Vars_C0, Vars_C0_base, sound_voices) + 4*SOUND_PROGRAMMED);
    assert(voice);
    for(unsigned bank=0;bank<2;++bank) {
        free_all_voices();
        /* A stop/start within one host block must discard the old buffer. */
        int16_t stereo[2];
        int8_t *owned=(int8_t *)native_storage_span(&game->storage,bases[bank],32);
        int8_t *decoy=(int8_t *)native_storage_span(other,bases[bank],32);
        owned[1]=7;decoy[1]=127;
        /* C500D8 publishes the odd address; the sample fetch aligns it. */
        GAME_REF(Shape_l0_l4_l8_lC_l10, voice)->l0 = bases[bank]+1;GAME_REF(Shape_l0_l4_l8_lC_l10, voice)->l4 = 32;
        GAME_REF(Shape_l0_l4_l8_lC_l10, voice)->l8 = 310u<<16;GAME_REF(Shape_l0_l4_l8_lC_l10, voice)->lC = 21u<<16;
        GAME_REF(Shape_l0_l4_l8_lC_l10, voice)->l10 = 0xffffffffu;native_game_image.page.c4.vars.uFF26.master_volume = 0x3f0000u;
        native_game_image.page.c4.vars.voice_slots = voice;native_audio_request_channel(0);
        native_audio_render(&game->audio,stereo,1,48000);
        assert(game->audio.streams[0].current.data==owned && game->audio.streams[0].current.bytes==32);
        /* Keep this short observation inside the current byte: no new game
         * voice request occurs while the other data owner is bound. */
        game->audio.streams[0].cursor=1;game->audio.streams[0].phase=0;
        game->audio.streams[0].period=65535;game->audio.channels[0].period=-1;
        const unsigned requests=game->audio.sample_requests;
        native_storage_bind(other);
        native_audio_render(&game->audio,stereo,1,48000);
        assert(stereo[0]==7*21*2 && !stereo[1]);
        owned[1]=-9;
        native_audio_render(&game->audio,stereo,1,48000);
        assert(stereo[0]==-9*21*2 && !stereo[1]);
        assert(game->audio.sample_requests==requests);
        native_storage_bind(&game->storage);
        /* Hardware playback must make exactly the same original buffer
         * requests and RAM changes, including handoffs at either host rate. */
        for(unsigned rate=44100;rate<=48000;rate+=3900) {
            game->audio.streams[0].period=310;game->audio.channels[0].period=310;
            NativeAudio initial=game->audio;
            memcpy(before,&game->storage,sizeof *before);
            int16_t block[1920];
            native_audio_render(&game->audio,block,960,rate);
            NativeAudio rendered=game->audio;
            memcpy(expected,&game->storage,sizeof *expected);
            memcpy(&game->storage,before,sizeof *before);game->audio=initial;
            native_audio_advance(&game->audio,960,rate);
            assert(!memcmp(expected,&game->storage,sizeof *expected));
            assert(!memcmp(rendered.channels,game->audio.channels,sizeof rendered.channels));
            assert(!memcmp(rendered.streams,game->audio.streams,sizeof rendered.streams));
            assert(rendered.sample_requests==game->audio.sample_requests);
            assert(rendered.sample_frames==game->audio.sample_frames);
            assert(rendered.pending==game->audio.pending);
        }
    }
    native_frontend_close(game);free(other);free(before);free(expected);free(game);
    puts("Two owned PCM banks preserve aligned, signed, live bytes across unrelated global data bindings");
    return 0;
}
