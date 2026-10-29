#ifdef NDEBUG
#undef NDEBUG
#endif
#include "game/frontend.h"
#include "game/game_image.h"
#include "game/clock.h"
#include "platform/runtime_memory.h"
#ifdef FA18_AMIGA
#include "render/chunky.h"
#include "render/widescreen.h"
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

#ifdef FA18_AMIGA
static uint32_t now;
static NativeTimeSample clock_read(void *context) {
    (void)context;return (NativeTimeSample){now/1000000u,now%1000000u};
}
#else
static uint64_t now;
static uint64_t clock_read(void *context) {(void)context;return now;}
#endif
static unsigned rate,steps,phase,last_stage=~0u,prompts;
static int held_key;
static unsigned release_at;
static unsigned clearance_checks;
static FILE *keys;
static void event(NativeFrontend *game,int key,int down) {
    native_frontend_event(game,key,down);
    fprintf(keys,"F %u K %d 0 0 %d\n",game->ticks,key,down);
}
static void press(NativeFrontend *game,int key) {
    assert(!held_key);held_key=key;release_at=steps+3;event(game,key,1);
}
static void tick(NativeFrontend *game,int navigate) {
    ++steps;
#ifdef FA18_AMIGA
    now=(steps/rate)*1000000u+(steps%rate)*1000000u/rate;
#else
    now=(uint64_t)steps*1000000/rate;
#endif
    if(held_key && steps>=release_at) {event(game,held_key,0);held_key=0;}
    phase+=50;const int pal=phase>=rate;if(pal) phase-=rate;
    native_frontend_service(game,pal,1,now);
    if(pal) native_audio_advance(&game->audio,960,48000);
    const unsigned stage=native_game_image.stage_callback;
    if(stage!=last_stage) {
        printf("{\"tick\":%u,\"stage\":\"%06X\",\"mode\":%u,\"context\":%u,\"screen\":%u}\n",
            game->ticks,stage,native_game_image.mode_select,native_game_image.context_state,game->screen);
        last_stage=stage;
        if(stage==ROUTINE_QUEUE_MESSAGE_FOUR) {
            static const char granted[]="   SECURITY CLEARANCE GRANTED   ";
            const uint8_t *script=(const uint8_t *)native_game_image.message_cracked_by_a_ha.line0.text;
            assert(!memcmp(script,granted,sizeof granted));
            assert(script[sizeof granted]==20 && script[sizeof granted+1]==0xff);
            ++clearance_checks;
        }
        if(navigate && !held_key) {
            /* Ordinary original briefing acknowledgement / aircraft choice.
             * These are the same keys as the retained mission routes, sent
             * at their actual consumers rather than an old startup delay. */
            if(stage==STAGE_FOLLOW_MENU_KEY_OR_COUNTDOWN || stage==STAGE_LEAVE_DELAYED_MENU_MESSAGE) {
                press(game,13);++prompts;
            } else if(stage==STAGE_RESTART_MENU_SMOOTHING) {press(game,'1');++prompts;}
        }
    }
}
int main(int argc,char **argv) {
    assert(argc==7);rate=(unsigned)atoi(argv[3]);const unsigned mode=(unsigned)atoi(argv[4]);
    const int next=atoi(argv[5]);assert((rate==50 || rate==60) && mode>=3 && mode<=8);
    keys=fopen(argv[6],"w");assert(keys);fputs("E9K_INPUT_V1\n",keys);
    NativeFrontend *game=calloc(1,sizeof *game);assert(game);char error[256];
    assert(native_frontend_open(game,argv[1],argv[2],error,sizeof error));
#ifdef FA18_AMIGA
    NativeChunky *indexed=calloc(1,sizeof *indexed);
    NativeWidescreen *canvas=calloc(1,sizeof *canvas);assert(indexed && canvas);
    native_chunky_attach(game,indexed,canvas,game);indexed->defer_publication=1;
#endif
    assert(native_game_image.player_log->started);
    native_simulation_time_init(&game->simulation_time,rate);
    game->flight_cadence.enabled=1;game->simulation_draw=1;
    native_clock_set_source(clock_read,NULL);native_frontend_start_menu(game);
    amiga_runtime_memory_lock(1);
    while((game->menu_setup.pending || native_game_image.stage_callback!=STAGE_C0FCB4) && steps<rate*30) tick(game,0);
    assert(native_game_image.stage_callback==STAGE_C0FCB4 && !game->menu_setup.pending);
    press(game,next?'7':282+(int)mode-3);
    for(unsigned i=0;i<rate*3 && native_game_image.mode_select!=mode;++i) tick(game,0);
    assert(native_game_image.mode_select==mode);
    for(unsigned i=0;i<rate*180 && native_game_image.stage_callback!=STAGE_AFTER_EXPIRY;++i) tick(game,1);
    assert(native_game_image.stage_callback==STAGE_AFTER_EXPIRY);
    assert(native_game_image.mode_select==mode && !native_game_image.recorder_mode);
    assert(game->scene_selected && game->record_updates && game->simulation_time.steps);
    while(held_key) tick(game,0);
    /* The existing Shift+Escape command abandons this flight. No objective,
     * aircraft pose, completion bit or saved grade is supplied by the test. */
    event(game,304,1);press(game,27);
    for(unsigned i=0;i<rate*180 && !(game->screen==NATIVE_MENU && !game->menu_setup.pending && native_game_image.stage_callback==STAGE_C0FCB4);++i) tick(game,0);
    event(game,304,0);
    assert(game->screen==NATIVE_MENU && native_game_image.stage_callback==STAGE_C0FCB4 && !game->menu_setup.pending);
    assert(!native_game_image.mode_select && !game->postflight_resets && !game->input_count);
    assert(!amiga_runtime_memory_violations());amiga_runtime_memory_lock(0);
    printf("{\"passed\":true,\"mode\":%u,\"rate\":%u,\"next\":%d,\"prompts\":%u,\"callbacks\":%u,\"clearance_checks\":%u}\n",
           mode,rate,next,prompts,game->postflight_callbacks,clearance_checks);
#ifdef FA18_AMIGA
    assert(!indexed->plane_accesses);
#endif
    native_frontend_close(game);
#ifdef FA18_AMIGA
    native_chunky_detach(indexed);free(canvas);free(indexed);
#endif
    free(game);assert(!fclose(keys));return 0;
}
