/* C23E6E's cold reset path through the real record-loop child dispatcher.
 * This is an isolated child-contract setup, not a completed-flight claim. */
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "game/frontend.h"
#include "game/game_image.h"
#include "flight/records.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
int main(int argc,char **argv) {
    assert(argc==3);
    NativeFrontend *game=calloc(1,sizeof *game);assert(game);char error[256];
    assert(native_frontend_open(game,argv[1],argv[2],error,sizeof error));
    for(unsigned i=1;i<16;++i) native_game_image.control[i].head=0;
    ControlRecord *record=&native_game_image.control[6];
    record->head=0x40;record->object_type=0x30;record->f02w=0;
    record->kind=0;record->position[1]=0;record->maneuver_timer=0xffff;
    native_game_image.context_aux=0;
    native_game_image.post_input_event=0;native_game_image.stream_skip=0;
    native_game_image.context_smooth=1;native_game_image.context_select=1;
    native_game_image.context_publish_return_mode=1;
    native_game_image.target_record=0;native_game_image.context_readouts=0xff;
    native_game_image.view_side=0;
    native_control_records_update();
    assert(native_game_image.target_record==6 && native_game_image.view_record==6*512);
    assert(native_game_image.context_readouts==0 && native_game_image.view_side==4);
    assert(native_game_image.fire_state==0xfe && native_game_image.update_mask==0xff);
    puts("C23E88/C23E94 dispatch C1BEE8, clear readouts, then C1B7A6 detail four");
    native_frontend_close(game);free(game);return 0;
}
