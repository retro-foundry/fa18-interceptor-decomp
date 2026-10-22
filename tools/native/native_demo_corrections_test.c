#ifdef NDEBUG
#undef NDEBUG
#endif
#include "game/frontend.h"
#include "game/globals.h"
#include "flight/demo_corrections.h"
#include "platform/file_io.h"
#include "game/records.h"
#include "game/game_vars.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "game/game_image.h"
#include "tool_memory.h"

static void core(uint8_t out[3][164]) {
    const unsigned slots[3]={0,1,10};
    for(unsigned i=0;i<3;++i) memcpy(out[i],native_storage_range(CONTROL_RECORDS+512*slots[i],164),164);
}
static int pose_byte(unsigned at) {
    return (at>=6 && at<32) || (at>=102 && at<108) || (at>=128 && at<164);
}
int main(int argc,char **argv) {
    assert(argc==3 && native_file_mkdir(argv[2]));
    NativeFrontend *g=calloc(1,sizeof *g);char error[256];assert(g);
    assert(native_frontend_open(g,argv[1],argv[2],error,sizeof error));
    native_simulation_time_init(&g->simulation_time,60);g->simulation_draw=1;
    native_frontend_start_demo(g);
    NativeDemoCorrections corrections={0};corrections.stride=1;
    unsigned step=0;
    /* Obtain an active reference from real high-rate flight, with no live
     * reference model. No synthetic damage or hit expectations are seeded. */
    for(;step<60*40 && (!corrections.corrections || corrections.last_cursor<=native_game_image.page.c4.vars.recorder_start+1);++step) {
        native_frontend_step(g,step%6!=0,(uint64_t)(step+1)*1000000/60);
        native_demo_corrections_after(&corrections,&g->simulation_time);
    }
    assert(step<60*40 && corrections.corrections>0);
    const NativeDemoCorrections pending=corrections;
    uint8_t before[3][164],after[3][164];core(before);
    const uint8_t mode=native_game_image.page.c4.vars.mode_select;
    /* Every ordinary mode rejects even already-initialized demo assistance. */
    for(unsigned normal=0;normal<=9;++normal) if(normal!=3) {
        native_game_image.page.c4.vars.mode_select = (uint8_t)normal;corrections=pending;
        native_demo_corrections_after(&corrections,&g->simulation_time);core(after);
        assert(!memcmp(before,after,sizeof before));
    }
    native_game_image.page.c4.vars.mode_select = 3;
    const uint8_t recorder=native_game_image.page.c4.vars.recorder_mode;
    for(unsigned normal=0;normal<3;++normal) {
        native_game_image.page.c4.vars.recorder_mode = (uint8_t)normal;corrections=pending;
        native_demo_corrections_after(&corrections,&g->simulation_time);core(after);
        assert(!memcmp(before,after,sizeof before));
    }
    native_game_image.page.c4.vars.recorder_mode = recorder;
    native_game_image.page.c4.vars.mode_select = mode;corrections=pending;
    native_demo_corrections_after(&corrections,&g->simulation_time);
    core(after);
    for(unsigned actor=0;actor<3;++actor) for(unsigned at=0;at<164;++at)
        if(!pose_byte(at)) assert(before[actor][at]==after[actor][at]);
    /* Same-time evaluation is idempotent: no delayed error remains. */
    core(before);native_demo_corrections_after(&corrections,&g->simulation_time);core(after);
    assert(!memcmp(before,after,sizeof before));
    /* Completing/wrapping the recording cancels assistance instead of
     * guiding the following live scene. */
    corrections=pending;core(before);native_game_image.page.c4.vars.playback_bytes = native_game_image.page.c4.vars.recorder_start+1;
    native_demo_corrections_after(&corrections,&g->simulation_time);core(after);
    assert(corrections.stopped && !memcmp(before,after,sizeof before));
    native_demo_corrections_reset(&corrections);
    assert(!corrections.initialized && !corrections.stopped && corrections.stride==1);
    native_frontend_close(g);free(g);
    /* Reach a real missile in a fresh assisted demo. Freeze physics only
     * while checking pose-only writes and same-time idempotence. */
    g=calloc(1,sizeof *g);assert(g);
    assert(native_frontend_open(g,argv[1],argv[2],error,sizeof error));
    native_simulation_time_init(&g->simulation_time,60);g->simulation_draw=1;
    g->demo_corrections=&corrections;native_frontend_start_demo(g);
    unsigned phase=0;
    amiga_runtime_memory_lock(1);
    for(step=0;step<60*105 && !(rd_u16(GAME_ADDR(ControlRecord, CONTROL_RECORDS, u00.s00.u00.head) + 512)&0x40);++step) {
        phase+=50;const int pal=phase>=60;if(pal) phase-=60;
        native_frontend_step(g,pal,(uint64_t)(step+1)*1000000/60);
    }
    assert(step<60*105 && corrections.corrections>0);
    assert(rd_u16(GAME_ADDR(ControlRecord, CONTROL_RECORDS, u00.s00.u00.head) + 512)&0x40);
    core(before);
    native_demo_corrections_after(&corrections,&g->simulation_time);
    core(after);
    for(unsigned actor=0;actor<3;++actor) for(unsigned at=0;at<164;++at)
        if(!pose_byte(at)) assert(before[actor][at]==after[actor][at]);
    core(before);native_demo_corrections_after(&corrections,&g->simulation_time);core(after);
    assert(!memcmp(before,after,sizeof before) && !amiga_runtime_memory_violations());
    /* The diagnostic can hold aircraft to the offline path while leaving
     * every missile byte to its own simulation, including launch frames. */
    corrections.actor_mask=5;core(before);
    native_demo_corrections_after(&corrections,&g->simulation_time);core(after);
    assert(!memcmp(before[1],after[1],sizeof before[1]));
    native_demo_corrections_reset(&corrections);assert(corrections.actor_mask==5);
    amiga_runtime_memory_lock(0);native_frontend_close(g);free(g);
    puts("Real aircraft/missile checkpoints: normal modes and recorders unchanged, pose-only writes, same-time idempotent poses, wrap/reset and zero allocation violations pass");
    return 0;
}
