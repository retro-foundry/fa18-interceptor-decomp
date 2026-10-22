/* The distance-only test missed a takeoff failure in the player aircraft.
 * Compare the disk demo's discrete controls with the pre-adapter source path,
 * then exercise takeoff, climb and turns through 90 seconds of live physics. */
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "game/frontend.h"
#include "game/clock.h"
#include "game/globals.h"
#include "flight/flight.h"
#include "flight/record_matrix_update.h"
#include "math/matrix.h"
#include "render/chunky.h"
#include "render/widescreen.h"
#include "platform/file_io.h"
#include "game/records.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game/game_image.h"
#include "tool_memory.h"

typedef struct { uint32_t cursor;uint8_t controls[5]; } InputSample;
static InputSample reference[1024];
static unsigned references;
static uint64_t now;
#ifdef FA18_AMIGA
static NativeTimeSample clock_read(void *context) {
    (void)context;return (NativeTimeSample){(uint32_t)(now/1000000),(uint32_t)(now%1000000)};
}
#else
static uint64_t clock_read(void *context) { (void)context;return now; }
#endif

static void identity_rotation(NativeFrontend *g,unsigned rate) {
    const gaddr record=CONTROL_RECORDS+512*15;
    const uint16_t angles[][3]={{101,713,211},{28791,6023,28763},{27823,4111,1183}};
    native_game_image.page.c4.vars.u59B4.stream_mode = 0;native_game_image.page.c4.vars.post_input_event = 0;native_game_image.page.c4.vars.record_updates_on = 0;
    GAME_REF(Shape_b3_b5_w26_and_6_more_e2fded, record)->b62 = 0x20;GAME_REF(Shape_b3_b5_w26_and_6_more_e2fded, record)->b3 = 0;GAME_REF(Shape_b3_b5_w26_and_6_more_e2fded, record)->b5 = 0;
    native_simulation_time_init(&g->simulation_time,rate);
    native_simulation_time_bind(&g->simulation_time);
    for(unsigned pose=0;pose<sizeof angles/sizeof *angles;++pose) {
        set_record_orientation(record,angles[pose][0],angles[pose][1],angles[pose][2]);
        GAME_REF(Shape_b3_b5_w26_and_6_more_e2fded, record)->l50 = 0;GAME_REF(Shape_b3_b5_w26_and_6_more_e2fded, record)->w54 = 0;
        GAME_REF(Shape_b3_b5_w26_and_6_more_e2fded, record)->l56 = 0;GAME_REF(Shape_b3_b5_w26_and_6_more_e2fded, record)->w5A = 0;GAME_REF(Shape_b3_b5_w26_and_6_more_e2fded, record)->w26 = 0;
        for(unsigned step=0;step<rate*2;++step) {
            RecordMatrixRun run={0};
            native_simulation_time_step(&g->simulation_time);
            update_record_nonclass_matrix(record,&run,NULL,NULL);
            for(unsigned axis=0;axis<3;++axis)
                assert(rd_u16(GAME_ADDR(Shape_b3_b5_w26_and_6_more_e2fded, record, w66) + 2*axis)==angles[pose][axis]);
        }
    }
    native_simulation_time_bind(NULL);
}

static void demo(const char *adf,const char *saves,unsigned rate) {
    NativeFrontend *g=calloc(1,sizeof *g);char error[256];assert(g);
#ifdef FA18_COMPACT_VIDEO
    NativeChunky *o=calloc(1,sizeof *o);NativeWidescreen *w=calloc(1,sizeof *w);assert(o && w);
#endif
    assert(native_frontend_open(g,adf,saves,error,sizeof error));
#ifdef FA18_COMPACT_VIDEO
    native_chunky_attach(g,o,w,g);
#endif
    g->flight_cadence.enabled=1;g->simulation_draw=0;
    if(rate) native_simulation_time_init(&g->simulation_time,rate);
    native_frontend_start_demo(g);native_clock_set_source(clock_read,NULL);
    const unsigned hz=rate?rate:50;
    const unsigned service_hz=hz<50?60:hz;
    unsigned phase=0,flight_phase=0,matched=0,moving=0,airborne=0;
    uint32_t last_cursor=0;int32_t takeoff_height=0;
    for(unsigned step=0;step<service_hz*90;++step) {
        now=(uint64_t)(step+1)*1000000/service_hz;
        phase+=50;const int pal=phase>=service_hz;if(pal) phase-=service_hz;
        flight_phase+=hz;const int due=flight_phase>=service_hz;
        if(due)flight_phase-=service_hz;
        const unsigned before=g->record_updates;
        const int32_t x=((int32_t)CONTROL_RECORD(CONTROL_RECORDS)->u14.position_x),z=((int32_t)CONTROL_RECORD(CONTROL_RECORDS)->position_z);
        native_frontend_service(g,pal,due,(NativeCounter)now);
        if(before==g->record_updates) continue;
        const uint32_t cursor=native_game_image.page.c4.vars.playback_bytes;
        if(!cursor) continue;
        if(!takeoff_height) takeoff_height=CONTROL_RECORD(CONTROL_RECORDS)->position_y;
        const uint8_t controls[5]={CONTROL_RECORD(CONTROL_RECORDS)->f2B,CONTROL_RECORD(CONTROL_RECORDS)->f39&15,
            CONTROL_RECORD(CONTROL_RECORDS)->f28,CONTROL_RECORD(CONTROL_RECORDS)->f29,CONTROL_RECORD(CONTROL_RECORDS)->f2A};
        if(!rate) {
            if(cursor==last_cursor) continue;
            assert(references<sizeof reference/sizeof *reference);
            reference[references].cursor=cursor;
            memcpy(reference[references++].controls,controls,sizeof controls);
        } else {
            if(cursor!=last_cursor) {
                unsigned index=0;
                while(index<references && reference[index].cursor!=cursor) ++index;
                assert(index<references);
                if(memcmp(reference[index].controls,controls,sizeof controls)) {
                    fprintf(stderr,"%u Hz demo control mismatch at cursor %u: throttle %u vs %u\n",
                        rate,cursor,controls[0],reference[index].controls[0]);
                    for(unsigned k=0;k<5;++k) fprintf(stderr," field %u: %u vs %u\n",k,controls[k],reference[index].controls[k]);
                    abort();
                }
                ++matched;
            }
            if(matched>=150) {
                assert(CONTROL_RECORD(CONTROL_RECORDS)->position_y>=takeoff_height);
                assert(!(CONTROL_RECORD(CONTROL_RECORDS)->u00.s00.u00.head&0x200)); /* collision damage */
                ++airborne;
                moving+=x!=((int32_t)CONTROL_RECORD(CONTROL_RECORDS)->u14.position_x) || z!=((int32_t)CONTROL_RECORD(CONTROL_RECORDS)->position_z);
            }
        }
        last_cursor=cursor;
    }
    if(rate) {
        assert(matched>550 && airborne>hz*50 && moving==airborne);
        assert(g->simulation_time.steps>hz*75);
        printf("%u Hz: %u exact recorded control samples; %u moving airborne steps through takeoff/climb/turns\n",
               rate,matched,airborne);
        identity_rotation(g,rate);
    } else printf("Source reference: %u recorded control samples\n",references);
    native_clock_set_source(NULL,NULL);native_frontend_close(g);
#ifdef FA18_COMPACT_VIDEO
    native_chunky_detach(o);free(w);free(o);
#endif
    free(g);
}
int main(int argc,char **argv) {
    setvbuf(stdout,NULL,_IONBF,0);
    assert((argc==3 || argc==4) && native_file_mkdir(argv[2]));
    demo(argv[1],argv[2],0);
    if(argc==4) {
        assert(!strcmp(argv[3],"25") || !strcmp(argv[3],"30"));
        demo(argv[1],argv[2],(unsigned)atoi(argv[3]));
    } else {demo(argv[1],argv[2],50);demo(argv[1],argv[2],60);}
    return 0;
}
