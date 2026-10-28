#ifdef NDEBUG
#undef NDEBUG
#endif
#include "game/frontend.h"
#include "game/game_image.h"
#include "flight/record_matrix_update.h"
#include "flight/simulation_time.h"
#include "math/matrix.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

/* Retained f2eeac6 regression: original C2D868-C2D8A4 signed response
 * from the recorded post-briefing stall, plus canonical fine endpoints. */
static void check(NativeFrontend *game,unsigned rate) {
    ControlRecord *record=player_record();
    native_game_image.record_updates_on=1;native_game_image.stream_mode=0;
    record->kind=0;record->f02w=0;record->status=2;
    for(unsigned timed=0;timed<2;++timed) {
        native_simulation_time_init(&game->simulation_time,rate);
        native_simulation_time_bind(timed?&game->simulation_time:NULL);
        set_record_orientation(record,0,0,0);record->pitch_advance=(uint16_t)-60;
        native_simulation_time_step(&game->simulation_time);
        uint16_t angles[3]={0};assert(finish_record_matrix_angles(record,angles));
        assert((int16_t)record->pitch==(timed?28797:-25));
        assert((int16_t)record->pitch_advance==(timed?(rate==50?-55:-56):-25));
        native_simulation_time_bind(NULL);
    }
    native_simulation_time_init(&game->simulation_time,rate);
    native_simulation_time_bind(&game->simulation_time);
    record->status=0;record->object_type=0x11;record->depth_sin=0;record->speed=0;
    record->pitch_rate=record->yaw_rate=record->roll_rate=0;
    set_record_orientation(record,0,0,0);record->pitch_advance=(uint16_t)-60;
    native_simulation_time_step(&game->simulation_time);
    uint16_t stalled[3]={0};assert(finish_record_matrix_angles(record,stalled));
    assert(record->pitch==28797);
    record->status=2;
    native_simulation_time_init(&game->simulation_time,rate);
    native_simulation_time_bind(&game->simulation_time);
    set_record_orientation(record,28790,0,0);record->pitch_advance=80;
    native_simulation_time_step(&game->simulation_time);
    uint16_t angles[3]={28790,0,0};assert(finish_record_matrix_angles(record,angles));
    assert(record->pitch==(rate==50?0:28799));
    native_simulation_time_step(&game->simulation_time);
    assert(finish_record_matrix_angles(record,angles));assert(record->pitch==(rate==50?12:0));
    native_simulation_time_bind(NULL);
}
int main(int argc,char **argv) {
    assert(argc==3);
    NativeFrontend *game=calloc(1,sizeof *game);char error[256];assert(game);
    assert(native_frontend_open(game,argv[1],argv[2],error,sizeof error));
    check(game,50);check(game,60);
    native_frontend_close(game);free(game);
    puts("Original and 50/60 Hz signed stall response and endpoint checks pass");
    return 0;
}
