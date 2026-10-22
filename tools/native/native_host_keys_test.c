/* SDL key queue -> playable host boundary -> real Free Flight input/body. */
#include "game/frontend.h"
#include "menu/menu.h"
#include <SDL3/SDL_main.h>
#include "platform/host_input.h"
#include "diagnostics/frame_capture.h"
#include "game/globals.h"
#include "input/player_input.h"
#include "game/records.h"
#include "game/game_vars.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game/game_image.h"

typedef struct {
    NativeFrameCapture entry,body;
    NativeReplay clock;
    const char *prefix;
    char entry_path[4096],body_path[4096];
    unsigned entries,bodies,pending_bodies,views,left_seen,right_seen,releases;
    int left_axis,right_axis;
} HostKeysRun;

static int key_event(NativeFrontend *game,int key,int down,unsigned modifiers,int repeat) {
    SDL_Event event={0};
    event.type=down?SDL_EVENT_KEY_DOWN:SDL_EVENT_KEY_UP;
    event.key.down=down!=0;
    event.key.repeat=repeat!=0;
    event.key.key=(SDL_Keycode)key;event.key.mod=(SDL_Keymod)modifiers;
    event.key.scancode=SDL_GetScancodeFromKey((SDL_Keycode)key,NULL);
    if(!SDL_PushEvent(&event)) return 0;
    while(SDL_PollEvent(&event))
        if(!native_host_event(game,&event,0)) return 0;
    return 1;
}
static void observe(NativeFrontend *game,enum NativeFrameBoundary boundary,uint16_t saved_tick,void *context) {
    HostKeysRun *run=context;
    run->clock.iteration=game->update_iterations;
    if(boundary==NATIVE_FRAME_INPUT_BEGIN && game->ticks>=6500 && game->input_count) {
        snprintf(run->entry_path,sizeof run->entry_path,"%s.entry.%u",run->prefix,run->entries);
        run->entry=(NativeFrameCapture){.replay=&run->clock,.prefix=run->entry_path,
            .iteration=game->update_iterations,.count=1};
        native_frame_capture(game,NATIVE_FRAME_BODY_BEGIN,saved_tick,&run->entry);
        printf("{\"entry\":%u,\"tick\":%u,\"keys\":[",run->entries++,game->ticks);
        for(unsigned i=0;i<game->input_count;++i)
            printf("%s%u",i?",":"",game->input_keys[(game->input_read+i)%256]);
        puts("]}");run->pending_bodies=2;
    }
    if(boundary==NATIVE_FRAME_BODY_BEGIN) {
        if(run->entry.begun) native_frame_capture(game,NATIVE_FRAME_BODY_END,saved_tick,&run->entry);
        if(game->ticks>=6500) {
            const uint8_t rudder=native_game_image.page.c4.vars.command_trim_input;
            const int axis=((int8_t)CONTROL_RECORD(CONTROL_RECORDS)->f29);
            if(rudder==0x80) {++run->left_seen;if(axis<run->left_axis) run->left_axis=axis;}
            if(rudder==0x40) {++run->right_seen;if(axis>run->right_axis) run->right_axis=axis;}
            if(!rudder && game->ticks>6700) ++run->releases;
            run->views|=1u<<native_game_image.page.c4.vars.view_mode;
        }
        if(run->pending_bodies) {
            --run->pending_bodies;
            snprintf(run->body_path,sizeof run->body_path,"%s.%u",run->prefix,run->bodies);
            run->body=(NativeFrameCapture){.replay=&run->clock,.prefix=run->body_path,
                .iteration=game->update_iterations,.count=1};
        }
    }
    if(!run->body.prefix || run->body.complete) return;
    native_frame_capture(game,boundary,saved_tick,&run->body);
    if(run->body.complete) {
        printf("{\"capture\":%u,\"before_tick\":%u,\"after_tick\":%u,\"saved_tick\":%u}\n",
            run->bodies++,run->body.before_tick,run->body.after_tick,run->body.saved_tick);
    }
}
static int mapping(void) {
    static const int keys[]={SDLK_COMMA,SDLK_PERIOD,SDLK_KP_0,SDLK_KP_1,SDLK_KP_2,
        SDLK_KP_3,SDLK_KP_4,SDLK_KP_5,SDLK_KP_6,SDLK_KP_7,SDLK_KP_8,SDLK_KP_9,
        SDLK_KP_PERIOD,SDLK_KP_DIVIDE,SDLK_KP_MULTIPLY,SDLK_KP_MINUS,SDLK_KP_PLUS,SDLK_KP_ENTER};
    static const uint8_t raw[]={0x38,0x39,0x0f,0x1d,0x1e,0x1f,0x2d,0x2e,0x2f,
        0x3d,0x3e,0x3f,0x3c,0x5c,0x5d,0x4a,0x5e,0x43};
    for(unsigned i=0;i<sizeof keys/sizeof *keys;++i)
        if(native_menu_raw_key(keys[i],1)!=raw[i] || native_menu_raw_key(keys[i],0)!=(raw[i]|0x80u)) return 0;
    for(unsigned i=2;i<12;++i)
        if(native_menu_raw_key(256+(int)i-2,1)!=raw[i]) return 0;
    return native_menu_raw_key(SDLK_UNKNOWN,1)==0xff;
}
static int recorded_input_boundary(NativeFrontend *game) {
    NativeFrontend *before=malloc(sizeof *before);
    if(!before) return 0;
    memcpy(before,game,sizeof *before);
    SDL_Event events[5]={{0}};
    events[0].type=SDL_EVENT_KEY_DOWN;events[0].key.key=SDLK_SPACE;
    events[1].type=SDL_EVENT_MOUSE_MOTION;events[1].motion.xrel=5;events[1].motion.yrel=-7;
    events[2].type=SDL_EVENT_MOUSE_BUTTON_DOWN;events[2].button.button=SDL_BUTTON_LEFT;
    events[3].type=SDL_EVENT_MOUSE_BUTTON_DOWN;events[3].button.button=SDL_BUTTON_RIGHT;
    events[4].type=SDL_EVENT_KEY_UP;events[4].key.key=SDLK_SPACE;
    for(unsigned i=0;i<5;++i)
        if(!native_host_event(game,&events[i],1) || memcmp(before,game,sizeof *before)) {free(before);return 0;}
    free(before);
    SDL_Event quit={0};quit.type=SDL_EVENT_QUIT;
    if(native_host_event(game,&quit,0) || native_host_event(game,&quit,1)) return 0;
    const uint8_t x=game->mouse_x_counter,y=game->mouse_y_counter;
    const uint16_t buttons=game->mouse_buttons;
    if(!native_host_event(game,&events[1],0) || game->mouse_x_counter!=(uint8_t)(x+5) ||
       game->mouse_y_counter!=(uint8_t)(y-7)) return 0;
    if(!native_host_event(game,&events[2],0) || !(game->mouse_buttons&MOUSE_LEFT) ||
       !native_host_event(game,&events[3],0) || !(game->mouse_buttons&MOUSE_RIGHT)) return 0;
    game->mouse_x_counter=x;game->mouse_y_counter=y;game->mouse_buttons=buttons;
    return 1;
}
int main(int argc,char **argv) {
    if(argc!=4 || !mapping()) return 1;
    SDL_SetMainReady();
    if(!SDL_Init(SDL_INIT_EVENTS)) return 1;
    NativeFrontend *game=calloc(1,sizeof *game);char error[256];int result=1;
    HostKeysRun run={.prefix=argv[3]};
    if(!game) goto done;
    if(!native_frontend_open(game,argv[1],argv[2],error,sizeof error)) {fprintf(stderr,"%s\n",error);goto done;}
    if(!recorded_input_boundary(game)) {fputs("Recorded input boundary failed\n",stderr);goto done;}
    game->observe_frame=observe;game->frame_context=&run;
    const unsigned startup[]={1800,3000,4100,5000,5400};
    const int menu_keys[]={SDLK_SPACE,SDLK_2,SDLK_RETURN,SDLK_2,SDLK_1};
    const int keypad[]={SDLK_KP_2,SDLK_KP_4,SDLK_KP_6,SDLK_KP_1,SDLK_KP_7,
        SDLK_KP_8,SDLK_KP_9,SDLK_KP_5,SDLK_KP_3,SDLK_KP_PERIOD,SDLK_KP_0};
    while(game->ticks<8000) {
        if(game->ticks==2100 && !key_event(game,SDLK_SPACE,1,0,0)) goto done;
        if(game->ticks==2102 && !key_event(game,SDLK_SPACE,0,0,0)) goto done;
        for(unsigned i=0;i<sizeof startup/sizeof *startup;++i) {
            if(game->ticks==startup[i] && !key_event(game,menu_keys[i],1,0,0)) goto done;
            if(game->ticks==startup[i]+2 && !key_event(game,menu_keys[i],0,0,0)) goto done;
        }
        if(game->ticks==6500) {
            if(native_game_image.page.c1.vars.stage_callback!=STAGE_AFTER_EXPIRY)
                fprintf(stderr,"Host-key startup: screen %s stage %06X mode %u\n",native_frontend_screen(game),native_game_image.page.c1.vars.stage_callback,native_game_image.page.c4.vars.mode_select);
            if(native_game_image.page.c1.vars.stage_callback!=STAGE_AFTER_EXPIRY || !key_event(game,SDLK_COMMA,1,0,1) || game->input_count) goto done;
        }
        if(game->ticks==6700 && !key_event(game,SDLK_COMMA,1,0,0)) goto done;
        if(game->ticks==6780 && !key_event(game,SDLK_COMMA,0,0,0)) goto done;
        if(game->ticks==6860 && !key_event(game,SDLK_PERIOD,1,0,0)) goto done;
        if(game->ticks==6940 && !key_event(game,SDLK_PERIOD,0,0,0)) goto done;
        for(unsigned i=0;i<sizeof keypad/sizeof *keypad;++i) {
            const unsigned tick=7020+80*i,modifiers=(i&1)?SDL_KMOD_NUM:0;
            if(game->ticks==tick && !key_event(game,keypad[i],1,modifiers,0)) goto done;
            if(game->ticks==tick+8 && !key_event(game,keypad[i],0,modifiers,0)) goto done;
        }
        native_frontend_tick(game);
    }
    const unsigned expected_views=(1u<<0)|(1u<<5)|(1u<<6)|(1u<<12)|(1u<<13);
    if(run.entries!=26 || run.bodies!=52 || !run.left_seen || !run.right_seen ||
        !run.releases || run.left_axis>=0 || run.right_axis<=0 ||
        (run.views&expected_views)!=expected_views || game->input_count || native_game_image.page.c4.vars.command_trim_input) {
        fprintf(stderr,"Host controls failed: entries=%u bodies=%u rudder=%u/%u axis=%d/%d views=%X\n",
            run.entries,run.bodies,run.left_seen,run.right_seen,run.left_axis,run.right_axis,run.views);goto done;
    }
    result=0;
done:
    if(game) {native_frontend_close(game);free(game);}SDL_Quit();return result;
}
