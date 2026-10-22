/* C23A7E/C2651E/C0D04C: replay speed and smoke history from a real demo hit.
 * These are elapsed-time subsystem checks, not whole-flight qualification. */
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "game/frontend.h"
#include "game/globals.h"
#include "flight/main_loop_flight_controls.h"
#include "flight/control_records.h"
#include "render/history_projection.h"
#include "render/widescreen.h"
#include "render/render_line.h"
#include "platform/file_io.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game/game_image.h"
#include "tool_memory.h"

static void branch(gaddr record) {
    FlightWorking w={0};w.record=record;
    const FlightWorking result=advance_main_loop_flight_record(w,NULL);
    assert(result.value==1 && result.record==record);
    assert(((uint16_t)GAME_REF(Shape_b0_b20_w6C_w6E, record)->w6C)==GAME_REF(Shape_b0_b20_w6C_w6E, record)->w6E);
}
static int clamp(int value,int start) {
    return start<=0x1200?(value>0x1200?0x1200:value):(value<0x1200?0x1200:value);
}
static void slew(gaddr record,const uint8_t saved[164],unsigned hz,int start) {
    memcpy(native_storage_range(record,164),saved,164);
    GAME_REF(Shape_b0_b20_w6C_w6E, record)->w6C = (uint16_t)start;GAME_REF(Shape_b0_b20_w6C_w6E, record)->w6E = (uint16_t)start;
    NativeSimulationTime time;
    native_simulation_time_init(&time,hz);native_simulation_time_bind(&time);
    for(unsigned step=1;step<=hz*2;++step) {
        native_simulation_time_step(&time);branch(record);
        /* Independent desktop oracle. Production uses byte LUTs and 32-bit
         * carries; the test computes exact elapsed-time distance directly. */
        const int change=(int)((int64_t)step*0x90*74080/(hz*10287));
        const int expected=clamp(start+(start<=0x1200?change:-change),start);
        assert(GAME_REF(Shape_b0_b20_w6C_w6E, record)->w6C==expected);
    }
    native_simulation_time_bind(NULL);
}
/* Replay the real hit's velocity through C2651E, independently integrating
 * elapsed source time. This isolates history sampling from subsequent AI. */
static void smoke(gaddr record,const uint8_t saved[164],unsigned hz,NativeWidescreen *canvas) {
    memcpy(native_storage_range(record,164),saved,164);
    const int16_t offset=(int16_t)(record-CONTROL_RECORDS);
    wr_s16(SCRIPT_RECORD,offset);wr_s16(HISTORY_RECORD,offset);
    wr_u8(HISTORY_COUNT,0);wr_u8(HISTORY_NEXT,0);wr_u8(record+61,0);
    wr_u8(POST_INPUT_EVENT,0);
    assert(rd_u8(record+2)&16);
    int32_t origin[3],velocity[3];
    for(unsigned axis=0;axis<3;++axis) {
        origin[axis]=rd_s32(record+20+4*axis);velocity[axis]=rd_s32(record+62+4*axis);
    }
    NativeSimulationTime time;
    native_simulation_time_init(&time,hz);native_simulation_time_bind(&time);
    unsigned samples=0;
    for(unsigned step=1;step<=2*hz;++step) {
        native_simulation_time_step(&time);
        for(unsigned axis=0;axis<3;++axis)
            wr_s32(record+20+4*axis,origin[axis]+(int32_t)((int64_t)velocity[axis]*step*74080/(hz*10287)));
        const unsigned before=rd_u8(HISTORY_NEXT);
        record_position_history();
        samples+=rd_u8(HISTORY_NEXT)!=before;
    }
    assert(samples==14 && rd_u8(HISTORY_COUNT)==6 && rd_u8(record+61)==4);
    /* The six positions must span five original intervals, within one fine
     * step of sampling quantization, rather than five 60 Hz increments. */
    unsigned axis=abs(velocity[0])>abs(velocity[2])?0:2;
    int32_t oldest=rd_s32(HISTORY_SLOTS+12*rd_u8(HISTORY_NEXT)+4*axis);
    unsigned newest=(rd_u8(HISTORY_NEXT)+5)%6;
    int32_t last=rd_s32(HISTORY_SLOTS+12*newest+4*axis);
    const int64_t span=llabs((int64_t)last-oldest),expected=5*llabs((int64_t)velocity[axis]);
    assert(expected>0 && llabs(span-expected)<llabs((int64_t)velocity[axis])*74080/(hz*10287)+2);

    /* Look across the captured motion and render its actual history circles
     * into the same indexed canvas used by browser presentation. */
    unsigned depth_axis=axis==0?2:0;
    for(unsigned row=0;row<3;++row) for(unsigned col=0;col<3;++col)
        wr_s16(VIEW_ANGLE_MATRIX+6*row+2*col,(row==0?col==axis:row==1?col==1:col==depth_axis)?256:0);
    for(unsigned col=0;col<3;++col)
        wr_s32(PROJECTION_ORIGIN+4*col,rd_s32(record+20+4*col)-(col==depth_axis?262144:0));
    canvas->width=500;memset(canvas->indices,0,sizeof canvas->indices);
    reset_line_style();native_canvas_bind(canvas);
    HistoryProjectionWork history={0};
    assert(draw_history_projection(&history) && history.projection_count==17);
    native_canvas_bind(NULL);
    unsigned left=500,right=0,pixels=0;
    for(unsigned y=0;y<NATIVE_WIDE_HEIGHT;++y) for(unsigned x=0;x<500;++x)
        if(canvas->indices[y*500+x]) {if(x<left) left=x;if(x>right) right=x;++pixels;}
    assert(pixels && right-left>10);

    const unsigned next=rd_u8(HISTORY_NEXT);
    wr_u8(POST_INPUT_EVENT,1);record_position_history();assert(rd_u8(HISTORY_NEXT)==next);
    wr_u8(POST_INPUT_EVENT,0);wr_s16(SCRIPT_RECORD,0);record_position_history();assert(rd_u8(HISTORY_NEXT)==next);
    wr_s16(SCRIPT_RECORD,offset);wr_u8(record+2,(uint8_t)(rd_u8(record+2)&~16u));
    unsigned decay;
    for(decay=0;decay<hz && rd_u8(record+61);++decay) {
        native_simulation_time_step(&time);record_position_history();
    }
    assert(decay>hz*4/10 && decay<hz*7/10 && !rd_u8(HISTORY_COUNT) && !rd_u8(HISTORY_NEXT));
    native_simulation_time_bind(NULL);
    printf("Smoke %u Hz: %u source samples, span %lld, %u canvas pixels over %u columns, decay %u steps\n",
        hz,samples,(long long)span,pixels,right-left+1,decay);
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
        if((GAME_REF(Shape_b0_b20_w6C_w6E, record)->b0&16) && (GAME_REF(Shape_b0_b20_w6C_w6E, record)->b20&2) && GAME_REF(Shape_b0_b20_w6C_w6E, record)->w6C>0x1200) break;
    }
    assert(step<50*110 && native_game_image.page.c4.vars.menu_context_flag_02);
    uint8_t saved[164];memcpy(saved,native_storage_range(record,164),164);
    const int original_speed=GAME_REF(Shape_b0_b20_w6C_w6E, record)->w6C;
    /* Original inactive branch remains an exact capped +/-144-word step. */
    branch(record);assert(GAME_REF(Shape_b0_b20_w6C_w6E, record)->w6C==clamp(original_speed-0x90,original_speed));
    const int starts[]={original_speed,2*0x1200-original_speed,0x1200-1,0x1200+1,
                        0x1200-0x90,0x1200+0x90,0x1200};
    for(unsigned i=0;i<sizeof starts/sizeof *starts;++i) {
        slew(record,saved,50,starts[i]);slew(record,saved,60,starts[i]);
    }
    NativeWidescreen *canvas=calloc(1,sizeof *canvas);assert(canvas);
    const unsigned rates[]={25,30,50,60};
    for(unsigned i=0;i<4;++i) smoke(record,saved,rates[i],canvas);
    free(canvas);
    native_frontend_close(g);free(g);
    puts("Real demo damage: speed slew/clamps at 50/60 Hz and smoke sampling/render/expiry at 25/30/50/60 Hz");
    return 0;
}
