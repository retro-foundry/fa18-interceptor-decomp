/* C23A7E: replay the damaged-aircraft speed branch from a real demo hit.
 * This is an elapsed-time slew check, not a whole-flight qualification. */
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "game/frontend.h"
#include "game/globals.h"
#include "flight/main_loop_flight_controls.h"
#include "platform/file_io.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void branch(gaddr record) {
    FlightWorking w={0};w.record=record;
    const FlightWorking result=advance_main_loop_flight_record(w,NULL);
    assert(result.value==1 && result.record==record);
    assert(rd_u16(record+108)==rd_u16(record+110));
}
static int clamp(int value,int start) {
    return start<=0x1200?(value>0x1200?0x1200:value):(value<0x1200?0x1200:value);
}
static void slew(gaddr record,const uint8_t saved[164],unsigned hz,int start) {
    memcpy(native_storage_range(record,164),saved,164);
    wr_u16(record+108,(uint16_t)start);wr_u16(record+110,(uint16_t)start);
    NativeSimulationTime time;
    native_simulation_time_init(&time,hz);native_simulation_time_bind(&time);
    for(unsigned step=1;step<=hz*2;++step) {
        native_simulation_time_step(&time);branch(record);
        /* Independent desktop oracle. Production uses byte LUTs and 32-bit
         * carries; the test computes exact elapsed-time distance directly. */
        const int change=(int)((int64_t)step*0x90*74080/(hz*10287));
        const int expected=clamp(start+(start<=0x1200?change:-change),start);
        assert(rd_s16(record+108)==expected);
    }
    native_simulation_time_bind(NULL);
}
int main(int argc,char **argv) {
    assert(argc==3 && native_file_mkdir(argv[2]));
    NativeFrontend *g=calloc(1,sizeof *g);char error[256];assert(g);
    assert(native_frontend_open(g,argv[1],argv[2],error,sizeof error));
    g->flight_cadence.enabled=1;g->simulation_draw=0;native_frontend_start_demo(g);
    const gaddr record=CONTROL_RECORDS+10*512;
    unsigned step;
    for(step=0;step<50*110;++step) {
        native_frontend_step(g,1,(uint64_t)(step+1)*20000);
        if((rd_u8(record)&16) && (rd_u8(record+32)&2) && rd_s16(record+108)>0x1200) break;
    }
    assert(step<50*110 && rd_u8(0xc4578eu));
    uint8_t saved[164];memcpy(saved,native_storage_range(record,164),164);
    const int original_speed=rd_s16(record+108);
    /* Original inactive branch remains an exact capped +/-144-word step. */
    branch(record);assert(rd_s16(record+108)==clamp(original_speed-0x90,original_speed));
    const int starts[]={original_speed,2*0x1200-original_speed,0x1200-1,0x1200+1,
                        0x1200-0x90,0x1200+0x90,0x1200};
    for(unsigned i=0;i<sizeof starts/sizeof *starts;++i) {
        slew(record,saved,50,starts[i]);slew(record,saved,60,starts[i]);
    }
    native_frontend_close(g);free(g);
    puts("Real demo damage branch: exact elapsed-time speed slew at 50/60 Hz, including endpoint clamps");
    return 0;
}
