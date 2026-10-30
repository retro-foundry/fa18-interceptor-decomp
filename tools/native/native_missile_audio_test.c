/* C237D8-C237F8 -> C12950 -> C13176: viewed-aircraft launch audio. */
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "game/frontend.h"
#include "game/game_image.h"
#include "flight/flight_record_actions.h"
#include "input/control_actions.h"
#include "audio/audio_records.h"
#include "audio/sound.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc,char **argv) {
    assert(argc==3);
    NativeFrontend *game=calloc(1,sizeof *game);assert(game);
    char error[256];assert(native_frontend_open(game,argv[1],argv[2],error,sizeof error));
    native_frontend_start_demo(game);
    for(unsigned i=0;i<300;++i) native_frontend_tick(game);
    const ControlRecord aircraft=*player_record();
    const uint16_t amraams=native_game_image.player_log->amraams_fired;
    const uint16_t sidewinders=native_game_image.player_log->sidewinders_fired;
    unsigned heard=0;
    for(unsigned source=0;source<=4;source+=4) for(unsigned viewed=0;viewed<=4;viewed+=4)
    for(unsigned kind=0x20;kind<=0x30;kind+=0x10) for(unsigned loaded=0;loaded<2;++loaded) {
        free_all_voices();memset(&game->audio,0,sizeof game->audio);
        native_game_image.control[source]=aircraft;
        ControlRecord *owner=&native_game_image.control[source];
        owner->weapon_state=(uint8_t)kind;owner->stores=loaded?0x11:0;
        native_game_image.view_record=(uint16_t)(viewed*512);
        native_game_image.stream_mode=2;native_game_image.context_select=0;
        native_game_image.fire_state=0;native_game_image.fire_alert_countdown=0;
        native_game_image.warning_causes=0;native_game_image.event_bits=0;
        const FlightActionState action={.source=owner,.record=&native_game_image.control[source+1]};
        try_primary_flight_record_action(action,NULL);
        const int audible=loaded && source==viewed;
        assert(native_game_image.fire_state==(audible?0xfb:0));
        assert(native_game_image.fire_alert_countdown==(audible?8:0));
        if(loaded) assert(owner->stores==(kind==0x30?0x10:0x01));
        else assert(!owner->stores);
        native_game_image.context_state=native_game_image.pause_a=native_game_image.post_input_event=0;
        native_game_image.post_input_aux=1;native_game_image.target_record=(uint16_t)source;
        native_game_image.command_gear_message=0;native_game_image.fire_record_pending_01=0;
        native_game_image.tone_mute=0;native_game_image.tick_clock=1;
        native_game_image.master_volume=63u<<16;
        update_control_actions(NULL,NULL);
        Voice *launch=(Voice *)native_game_image.sound_voices[12];assert(launch);
        assert((native_game_image.voice_slots[2]==(uint8_t *)launch)==audible);
        if(audible) {
            unsigned nonzero=0;int16_t pcm[960*2];
            for(unsigned tick=0;tick<8;++tick) {
                native_audio_tick(&game->audio);native_audio_render(&game->audio,pcm,960,48000);
                for(unsigned i=0;i<960;++i) {assert(!pcm[2*i]);nonzero+=pcm[2*i+1]!=0;}
            }
            assert(nonzero>1000);++heard;
        }
    }
    assert(heard==4);
    assert(native_game_image.player_log->amraams_fired==amraams+2);
    assert(native_game_image.player_log->sidewinders_fired==sidewinders+2);
    native_frontend_close(game);free(game);
    puts("16 launch cases: both missiles, viewed/other aircraft, empty stores; original voice produces right-channel PCM and preserves firing statistics");
    return 0;
}
