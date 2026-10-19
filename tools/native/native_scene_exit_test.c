/* The actual native frontend must propagate C0DA38's enclosing-frame exit.
 * Validation supplies the alternate-path flag; disk/input create game state. */
#include "game/frontend.h"
#include "diagnostics/frame_capture.h"
#include "game/globals.h"
#include "game/game_vars.h"
#include <stdio.h>
#include <stdlib.h>
#include "game/game_image.h"

typedef struct {
    NativeFrameCapture capture;
    unsigned hud_frames,control_frames,scene_frames,glyphs;
} ExitFixture;
static void observe(NativeFrontend *game,enum NativeFrameBoundary boundary,uint16_t saved_tick,void *context) {
    ExitFixture *fixture=context;
    if(boundary==NATIVE_FRAME_BODY_BEGIN && fixture->capture.replay->iteration==fixture->capture.iteration) {
        native_game_image.page.c4.vars.update_display_flags = native_game_image.page.c4.vars.update_display_flags|0x2000u;
        /* C32CEE would decrement this source message delay. It must be skipped. */
        native_game_image.page.c4.vars.message_delay = 10;native_game_image.page.c4.vars.u574A.s574A.message_queue_word = 0;native_game_image.page.c4.vars.message_state_a = 0;native_game_image.page.c4.vars.message_state_d = 0;
        fixture->hud_frames=game->hud_frames;fixture->control_frames=game->control_frames;
        fixture->scene_frames=game->scene_frames;fixture->glyphs=game->glyphs;
    }
    native_frame_capture(game,boundary,saved_tick,&fixture->capture);
}
int main(int argc,char **argv) {
    if(argc!=5) return 1;
    NativeFrontend *game=calloc(1,sizeof *game);NativeReplay replay={0};
    ExitFixture fixture={0};char error[256];int result=1;
    if(!game) return 1;
    if(!native_replay_load(&replay,argv[2],error,sizeof error) ||
       !native_frontend_open(game,argv[1],argv[3],error,sizeof error)) {
        fprintf(stderr,"%s\n",error);goto done;
    }
    fixture.capture=(NativeFrameCapture){.replay=&replay,.prefix=argv[4],.iteration=2365,.count=1};
    game->begin_update=native_replay_update;game->update_context=&replay;
    game->observe_frame=observe;game->frame_context=&fixture;
    while(game->ticks<12000 && !fixture.capture.complete) {
        if(game->ticks==1800) native_frontend_event(game,32,1);
        if(game->ticks==1802) native_frontend_event(game,32,0);
        native_frontend_tick(game);
    }
    if(!fixture.capture.complete || !fixture.capture.owner_exit || game->flight_timer_pending ||
       game->hud_frames!=fixture.hud_frames || game->control_frames!=fixture.control_frames ||
       game->scene_frames!=fixture.scene_frames || game->glyphs!=fixture.glyphs ||
       native_game_image.page.c4.vars.cell_timer!=0x60 || native_game_image.page.c4.vars.u58DA.stream_skip!=fixture.capture.saved_tick ||
       native_game_image.page.c4.vars.message_delay!=10 || native_game_image.page.c4.vars.uB390.sB390.poly_vertices_word!=4 || !game->display_pending) {
        fputs("Native alternate selection did not exit before HUD/timer/counter/message and resume display\n",stderr);goto done;
    }
    printf("{\"before_tick\":%u,\"after_tick\":%u,\"saved_tick\":%u,\"owner_exit\":true}\n",
           fixture.capture.before_tick,fixture.capture.after_tick,fixture.capture.saved_tick);
    result=0;
done:
    native_replay_close(&replay);native_frontend_close(game);free(game);return result;
}
