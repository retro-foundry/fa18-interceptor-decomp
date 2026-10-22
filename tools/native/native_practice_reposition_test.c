/* Actual ENTER/C23228 composition at the original ready boundary. Only the
 * readiness latch is selected; records/transforms/data use normal startup. */
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "game/frontend.h"
#include "game/globals.h"
#include "game/clock.h"
#include "menu/menu.h"
#include "flight/records.h"
#include "math/matrix.h"
#include "platform/runtime_memory.h"
static unsigned frames,rate;
static int32_t expected[3];
static unsigned checked;
static void observe(void *context,unsigned record,enum NativeFlightStage stage,int completed,const int32_t *point) {
    (void)context;(void)point;
    if(record!=CONTROL_RECORDS || stage!=NATIVE_FLIGHT_CONTROLS || completed) return;
    for(unsigned axis=0;axis<3;++axis) assert(rd_s32(record+20+4*axis)==expected[axis]);
    assert(rd_s32(record+16)==(expected[1]>>8));
    assert(rd_s16(record+6)==(int16_t)(expected[0]>>22));
    assert(rd_s16(record+8)==(int16_t)(expected[2]>>22));
    ++checked;
}
static void tick(NativeFrontend *g) {
    const unsigned next=frames+1;
    native_frontend_service(g,next*50/60>frames*50/60,
        next*rate/60>frames*rate/60,(uint64_t)next*1000000/60);
    frames=next;
}
static void key(NativeFrontend *g,int k) {
    native_frontend_event(g,k,1);
    for(unsigned i=0;i<3;++i) tick(g);
    native_frontend_event(g,k,0);
    for(unsigned i=0;i<30;++i) tick(g);
}
int main(int argc,char **argv) {
    assert(argc==4);rate=(unsigned)atoi(argv[3]);
    NativeFrontend *g=calloc(1,sizeof *g);assert(g);
    char error[256];assert(native_frontend_open(g,argv[1],argv[2],error,sizeof error));
    native_simulation_time_init(&g->simulation_time,rate);
    g->flight_cadence.enabled=1;
    native_clock_set_source(NULL,NULL);native_frontend_start_menu(g);
    amiga_runtime_memory_lock(1);
    for(unsigned i=0;i<1000;++i) tick(g);
    key(g,'4');
    for(unsigned i=0;i<10000 && rd_u32(STAGE_CALLBACK)!=0xc10dae;++i) tick(g);
    assert(rd_u8(MODE_SELECT)==125 && rd_u32(STAGE_CALLBACK)==0xc10dae);
    const gaddr player=CONTROL_RECORDS,lead=CONTROL_RECORDS+0x800;
    for(unsigned attempt=0;attempt<8;++attempt) {
        const uint8_t weapon=rd_u8(player+99);
        local_to_world(lead,lead+RECORD_INVERSE,9,1,-97,expected);
        wr_u8(COMMAND_WEAPON_PAUSE,0xff); /* C234BE stream-end readiness. */
        native_menu_key(g,13,1);
        assert(rd_u8(player+2)&8);
        native_records_flight_observer(observe,NULL);
        native_control_records_update(NULL);
        native_records_flight_observer(NULL,NULL);
        assert(rd_u8(COMMAND_WEAPON_PAUSE)==0xfe);
        assert(!(rd_u8(player+2)&9));
        assert(rd_u8(player+99)==weapon && rd_u8(player+98)==17);
        assert(checked==attempt+1);
        native_menu_key(g,13,0);
    }
    assert(!amiga_runtime_memory_violations());amiga_runtime_memory_lock(0);
    printf("Practice ENTER: eight original reposition operations, %u Hz startup, zero heap violations\n",rate);
    native_frontend_close(g);free(g);return 0;
}
