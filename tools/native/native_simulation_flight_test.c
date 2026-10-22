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
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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
    wr_u16(STREAM_MODE,0);wr_u8(POST_INPUT_EVENT,0);wr_u8(RECORD_UPDATES_ON,0);
    wr_u8(record+0x62,0x20);wr_u8(record+3,0);wr_u8(record+5,0);
    native_simulation_time_init(&g->simulation_time,rate);
    native_simulation_time_bind(&g->simulation_time);
    for(unsigned pose=0;pose<sizeof angles/sizeof *angles;++pose) {
        set_record_orientation(record,angles[pose][0],angles[pose][1],angles[pose][2]);
        wr_u32(record+0x50,0);wr_u16(record+0x54,0);
        wr_u32(record+0x56,0);wr_u16(record+0x5a,0);wr_u16(record+0x26,0);
        for(unsigned step=0;step<rate*2;++step) {
            RecordMatrixRun run={0};
            native_simulation_time_step(&g->simulation_time);
            update_record_nonclass_matrix(record,&run,NULL,NULL);
            for(unsigned axis=0;axis<3;++axis)
                assert(rd_u16(record+0x66+2*axis)==angles[pose][axis]);
        }
    }
    native_simulation_time_bind(NULL);
}

/* Original C2D868-C2D8A4 permits a negative pitch word. Replaying an old
 * flight after the briefing timing changed reached this stall at pitch 0,
 * response -60 and aborted in the canonical-angle adapter. */
static void signed_stall_pitch(NativeFrontend *g,unsigned rate) {
    const gaddr record=CONTROL_RECORDS;
    wr_u8(RECORD_UPDATES_ON,1);wr_u16(STREAM_MODE,0);
    wr_u8(record+5,0);wr_u8(record+3,0);wr_u8(record+0x20,2);
    const unsigned rates[]={0,rate};
    for(unsigned i=0;i<2;++i) {
        native_simulation_time_init(&g->simulation_time,rate);
        native_simulation_time_bind(rates[i]?&g->simulation_time:NULL);
        set_record_orientation(record,0,0,0);wr_s16(record+0x26,-60);
        native_simulation_time_step(&g->simulation_time);
        uint16_t angles[3]={0,0,0};
        assert(finish_record_matrix_angles(record,angles));
        assert(rd_s16(record+0x66)==(rates[i]?28797:-25));
        assert(rd_s16(record+0x26)==(rates[i]?(rate==50?-55:-56):-25));
        native_simulation_time_bind(NULL);
    }
    /* The healthy, airborne low-speed branch reaches the same source tail. */
    native_simulation_time_init(&g->simulation_time,rate);
    native_simulation_time_bind(&g->simulation_time);
    wr_u8(record+0x20,0);wr_u8(record+0x62,0x11);wr_u16(record+0x22,0);
    wr_u16(record+0x6e,0);wr_u32(record+0x56,0);wr_u16(record+0x5a,0);
    set_record_orientation(record,0,0,0);wr_s16(record+0x26,-60);
    native_simulation_time_step(&g->simulation_time);
    uint16_t stalled[3]={0,0,0};
    assert(finish_record_matrix_angles(record,stalled));
    assert(rd_u16(record+0x66)==28797);
    wr_u8(record+0x20,2);
    native_simulation_time_init(&g->simulation_time,rate);
    native_simulation_time_bind(&g->simulation_time);
    set_record_orientation(record,28790,0,0);wr_u16(record+0x26,80);
    native_simulation_time_step(&g->simulation_time);
    uint16_t angles[3]={28790,0,0};
    assert(finish_record_matrix_angles(record,angles));
    assert(rd_u16(record+0x66)==(rate==50?0:28799));
    native_simulation_time_step(&g->simulation_time);
    assert(finish_record_matrix_angles(record,angles));
    assert(rd_u16(record+0x66)==(rate==50?12:0));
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
        const int32_t x=rd_s32(CONTROL_RECORDS+20),z=rd_s32(CONTROL_RECORDS+28);
        native_frontend_service(g,pal,due,(NativeCounter)now);
        if(before==g->record_updates) continue;
        const uint32_t cursor=rd_u32(PLAYBACK_BYTES);
        if(!cursor) continue;
        if(!takeoff_height) takeoff_height=rd_s32(CONTROL_RECORDS+24);
        const uint8_t controls[5]={rd_u8(CONTROL_RECORDS+0x2b),rd_u8(CONTROL_RECORDS+0x39)&15,
            rd_u8(CONTROL_RECORDS+0x28),rd_u8(CONTROL_RECORDS+0x29),rd_u8(CONTROL_RECORDS+0x2a)};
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
                assert(rd_s32(CONTROL_RECORDS+24)>=takeoff_height);
                assert(!(rd_u16(CONTROL_RECORDS)&0x200)); /* collision damage */
                ++airborne;
                moving+=x!=rd_s32(CONTROL_RECORDS+20) || z!=rd_s32(CONTROL_RECORDS+28);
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
    if(argc==4 && !strcmp(argv[3],"stall")) {
        NativeFrontend *g=calloc(1,sizeof *g);char error[256];assert(g);
        assert(native_frontend_open(g,argv[1],argv[2],error,sizeof error));
        signed_stall_pitch(g,50);signed_stall_pitch(g,60);
        native_frontend_close(g);free(g);
        puts("Source and 50/60 Hz stall/damage pitch and endpoint checks pass");
        return 0;
    }
    demo(argv[1],argv[2],0);
    if(argc==4) {
        assert(!strcmp(argv[3],"25") || !strcmp(argv[3],"30"));
        demo(argv[1],argv[2],(unsigned)atoi(argv[3]));
    } else {demo(argv[1],argv[2],50);demo(argv[1],argv[2],60);}
    return 0;
}
