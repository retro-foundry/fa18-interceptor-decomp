#ifdef NDEBUG
#undef NDEBUG
#endif
#include "game/frontend.h"
#include "game/globals.h"
#include "flight/demo_corrections.h"
#include "platform/file_io.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

static void core(uint8_t out[3][164]) {
    const unsigned slots[3]={0,1,10};
    for(unsigned i=0;i<3;++i) memcpy(out[i],native_storage_range(CONTROL_RECORDS+512*slots[i],164),164);
}
static int pose_byte(unsigned at) {
    return (at>=12 && at<32) || (at>=102 && at<108) || (at>=128 && at<164);
}
int main(int argc,char **argv) {
    assert(argc==3 && native_file_mkdir(argv[2]));
    NativeFrontend *g=calloc(1,sizeof *g);char error[256];assert(g);
    assert(native_frontend_open(g,argv[1],argv[2],error,sizeof error));
    native_simulation_time_init(&g->simulation_time,60);g->simulation_draw=1;
    native_frontend_start_demo(g);
    NativeDemoCorrections corrections={0};corrections.stride=1;
    unsigned step=0;
    /* Obtain pending corrections from real high-rate flight, with no live
     * reference model. No synthetic damage or hit expectations are seeded. */
    for(;step<60*40 && !corrections.actor[0].frames;++step) {
        native_frontend_step(g,step%6!=0,(uint64_t)(step+1)*1000000/60);
        native_demo_corrections_after(&corrections,&g->simulation_time);
    }
    assert(step<60*40 && corrections.actor[0].frames==NATIVE_DEMO_CORRECTION_FRAMES);
    const NativeDemoCorrections pending=corrections;
    uint8_t before[3][164],after[3][164];core(before);
    const uint8_t mode=rd_u8(MODE_SELECT);
    /* Every ordinary mode rejects even already-pending demo corrections. */
    for(unsigned normal=0;normal<=9;++normal) if(normal!=3) {
        wr_u8(MODE_SELECT,(uint8_t)normal);corrections=pending;
        native_demo_corrections_before(&corrections,&g->simulation_time);core(after);
        assert(!memcmp(before,after,sizeof before));
    }
    wr_u8(MODE_SELECT,3);
    const uint8_t recorder=rd_u8(RECORDER_MODE);
    for(unsigned normal=0;normal<3;++normal) {
        wr_u8(RECORDER_MODE,(uint8_t)normal);corrections=pending;
        native_demo_corrections_before(&corrections,&g->simulation_time);core(after);
        assert(!memcmp(before,after,sizeof before));
    }
    wr_u8(RECORDER_MODE,recorder);
    wr_u8(MODE_SELECT,mode);corrections=pending;
    for(unsigned frame=0;frame<NATIVE_DEMO_CORRECTION_FRAMES;++frame) native_demo_corrections_before(&corrections,&g->simulation_time);
    core(after);
    for(unsigned actor=0;actor<3;++actor) for(unsigned at=0;at<164;++at)
        if(!pose_byte(at)) assert(before[actor][at]==after[actor][at]);
    assert(!corrections.actor[0].frames);
    /* Completing/wrapping the recording cancels assistance instead of
     * guiding the following live scene. */
    corrections=pending;core(before);wr_u32(PLAYBACK_BYTES,rd_u32(RECORDER_START)+1);
    native_demo_corrections_before(&corrections,&g->simulation_time);core(after);
    assert(corrections.stopped && !memcmp(before,after,sizeof before));
    native_demo_corrections_reset(&corrections);
    assert(!corrections.initialized && !corrections.stopped && corrections.stride==1);
    native_frontend_close(g);free(g);
    /* Reach a real missile in a fresh assisted demo. Freeze physics only
     * while checking the correction's own writes and exact position budget. */
    g=calloc(1,sizeof *g);assert(g);
    assert(native_frontend_open(g,argv[1],argv[2],error,sizeof error));
    native_simulation_time_init(&g->simulation_time,60);g->simulation_draw=1;
    g->demo_corrections=&corrections;native_frontend_start_demo(g);
    unsigned phase=0;
    amiga_runtime_memory_lock(1);
    for(step=0;step<60*105 && !corrections.actor[1].frames;++step) {
        phase+=50;const int pal=phase>=60;if(pal) phase-=60;
        native_frontend_step(g,pal,(uint64_t)(step+1)*1000000/60);
    }
    assert(step<60*105 && corrections.actor[1].duration==8);
    assert(rd_u16(CONTROL_RECORDS+512)&0x40);
    const NativeDemoActorCorrection missile=corrections.actor[1];
    core(before);
    for(unsigned frame=0;frame<missile.frames;++frame)
        native_demo_corrections_before(&corrections,&g->simulation_time);
    core(after);
    for(unsigned actor=0;actor<3;++actor) for(unsigned at=0;at<164;++at)
        if(!pose_byte(at)) assert(before[actor][at]==after[actor][at]);
    for(unsigned field=0;field<3;++field)
        assert(corrections.actor[1].applied[field]==missile.error[field]);
    assert(!corrections.actor[1].frames && !amiga_runtime_memory_violations());
    amiga_runtime_memory_lock(0);native_frontend_close(g);free(g);
    puts("Real aircraft/missile checkpoints: normal modes and recorders unchanged, pose-only writes, exact eased position budget, wrap/reset and zero allocation violations pass");
    return 0;
}
