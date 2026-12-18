/* Focused original C2D082, C2D16C, C2F1C0 and C2651E effect checks. */
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "game/frontend.h"
#include "game/game_image.h"
#include "flight/control_records.h"
#include "flight/simulation_time.h"
#include "render/canvas.h"
#include "render/circle.h"
#include "render/extended.h"
#include "render/history_projection.h"
#include "render/projection.h"
#include "render/widescreen.h"
#include "input/control_actions.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void expiry_radius(void) {
    /* Independent DIVU.W result, including the two sign-extended final
     * stages. The original preserves the dividend on quotient overflow. */
    for(unsigned scale=0;scale<=15;++scale) {
        const int16_t numerator=(int16_t)(0x2800u*scale/6u+0x2800u);
        assert(native_expiry_circle_radius((uint16_t)scale,0)==127);
        for(int distance=1;distance<=32767;++distance) {
            const uint32_t quotient=(uint32_t)(int32_t)numerator/(unsigned)distance;
            const int16_t radius=quotient>65535u?numerator:(int16_t)quotient;
            assert(native_expiry_circle_radius((uint16_t)scale,(int16_t)distance)==(radius>127?127:radius));
        }
    }
}

static void identity_view(void) {
    memset(&native_game_image.view_angle_matrix,0,sizeof native_game_image.view_angle_matrix);
    for(unsigned i=0;i<3;++i)native_game_image.view_angle_matrix.m[i][i]=256;
    native_game_image.line_style=0x000fffffu;native_game_image.poly_complement=0;
}

static void circle_raster(NativeWidescreen *w,uint8_t *expected) {
    const size_t bytes=320u*NATIVE_WIDE_HEIGHT;
    native_game_image.current_colour=10;
    memset(w->indices,5,bytes);memset(expected,5,bytes);
    draw_filled_circle(100,75,45);
    const CircleTable *table=(const CircleTable *)native_game_image.circle_spans_ptr;
    /* The normal original interior walk contains two symmetric halves,
     * keeping the original repeated middle span and inclusive endpoints. */
    for(int i=0;i<90;++i) {
        const int span=i<45?i:89-i;
        const int first=100+table->spans[span].left,last=100+table->spans[span].right;
        memset(expected+(75-44+i+NATIVE_VERTICAL_EXTRA)*320+first,10,(size_t)(last-first+1));
    }
    assert(!memcmp(w->indices,expected,bytes));
    CircleRows rows;
    assert(!native_circle_clipped_rows(table,0,1,179,&rows));
    assert(native_circle_clipped_rows(table,1,1,179,&rows) && rows.row==1);
    assert(native_circle_clipped_rows(table,2,4,179,&rows));
    assert(rows.row==1 && rows.span==table->spans+2 && rows.rising==1 && rows.falling==4);
    assert(native_circle_clipped_rows(table,179,4,179,&rows));
    assert(rows.row==176 && rows.rising==3 && rows.falling==0);
    const unsigned points=w->points;
    w->raster_suppressed=1;draw_filled_circle(160,80,127);w->raster_suppressed=0;
    assert(w->points==points+1 && table->radius==127 && !memcmp(w->indices,expected,bytes));
}

static void clipped_expiry_shape(NativeWidescreen *w,uint8_t *expected) {
    const size_t bytes=320u*NATIVE_WIDE_HEIGHT;
    identity_view();memset(w->indices,5,bytes);
    assert(draw_shape(0,0,800,8,1,0,0));
    memcpy(expected,w->indices,bytes);
    unsigned top=NATIVE_WIDE_HEIGHT,bottom=0;
    for(unsigned y=0;y<NATIVE_WIDE_HEIGHT;++y)for(unsigned x=0;x<320;++x) {
        if(expected[y*320+x]==5)continue;
        if(y<top)top=y;
        if(y>bottom)bottom=y;
    }
    assert(top+2<bottom);
    const unsigned cutoff=(top+bottom)/2;
    w->raster_height=cutoff+1;
    memset(w->indices,5,bytes);
    assert(draw_shape(0,0,800,8,1,0,0));
    assert(!memcmp(w->indices,expected,(cutoff+1)*320u));
    for(unsigned at=(cutoff+1)*320u;at<bytes;++at)assert(w->indices[at]==5);
    w->raster_height=NATIVE_WIDE_HEIGHT;
}

static void event_sink(void *context,const ControlSoundCall *call) {
    unsigned *events=context;
    if(call->kind==CONTROL_EVENT_SIX)++*events;
}

static void history_cadence(NativeWidescreen *w,unsigned rate) {
    NativeSimulationTime *time=calloc(1,sizeof *time);assert(time);
    native_simulation_time_init(time,rate);
    NativeSimulationTime *previous=native_simulation_time_bind(time);
    ControlRecord *record=&native_game_image.control[10];
    memset(record,0,sizeof *record);record->head=0x440;record->object_type=0x12;
    record->speed=1200;record->status=2;record->f02w=0x1000;record->velocity[0]=0x100;
    native_game_image.script_record=native_game_image.history_record=10*512;
    native_game_image.history_count=native_game_image.history_next=0;
    native_game_image.post_input_event=0;
    memset(&native_game_image.projection_origin,0,sizeof native_game_image.projection_origin);
    identity_view();
    unsigned samples=0;
    for(unsigned step=0;step<2*rate;++step) {
        native_simulation_time_step(time);
        record->position[0]=(int32_t)(step*128)-0x4000;
        record->position[1]=0;record->position[2]=0x18000;
        record_position_history();
        if(native_simulation_source_due()) {
            const uint32_t *slot=(const uint32_t *)(HISTORY_SLOTS+(samples%6)*12);
            assert(slot[0]==(uint32_t)record->position[0]);++samples;
        }
        const unsigned count=samples<6?samples:6;
        assert(native_game_image.history_next==samples%6);
        assert(native_game_image.history_count==count);
        assert(record->history_length==(count>5?4:count?count-1:0));
    }
    assert(samples==14);
    HistoryProjectionWork history={0};memset(w->indices,5,320u*NATIVE_WIDE_HEIGHT);
    assert(draw_history_projection(&history));
    assert(history.projection_count==17);
    unsigned smoke=0;
    for(unsigned i=0;i<320u*NATIVE_WIDE_HEIGHT;++i)smoke+=w->indices[i]==3 || w->indices[i]==12;
    assert(smoke>0);

    /* Original source countdown starts at four history intervals once the
     * damaged aircraft stops leaving smoke. The fine frames retain slots. */
    record->speed=0;
    unsigned decays=0;
    while(native_game_image.history_count) {
        native_simulation_time_step(time);record_position_history();
        decays+=native_simulation_source_due()!=0;
        assert(record->history_length==4-decays);
    }
    assert(decays==4 && native_game_image.history_next==0);

    /* C12950 consumes positive impact delays at source cadence. */
    native_game_image.context_state=native_game_image.pause_a=native_game_image.post_input_event=0;
    native_game_image.post_input_aux=1;native_game_image.target_record=0;
    native_game_image.command_gear_message=native_game_image.event_bits=native_game_image.fire_state=0;
    native_game_image.selection_active_01=120;native_game_image.selection_active_02=60;
    native_game_image.fire_record_pending_01=3;
    unsigned events=0,due=0;
    while(due<3) {
        native_simulation_time_step(time);due+=native_simulation_source_due()!=0;
        update_control_actions(event_sink,&events);
        assert(native_game_image.fire_record_pending_01==3-due);
        assert(events==(due==3));
    }
    native_simulation_time_bind(previous);free(time);
}

int main(int argc,char **argv) {
    assert(argc==3);expiry_radius();
    NativeFrontend *game=calloc(1,sizeof *game);NativeWidescreen *w=calloc(1,sizeof *w);
    uint8_t *expected=malloc(320u*NATIVE_WIDE_HEIGHT);assert(game && w && expected);
    char error[256];assert(native_frontend_open(game,argv[1],argv[2],error,sizeof error));
    native_frontend_start_demo(game);for(unsigned i=0;i<300;++i)native_frontend_tick(game);
    w->width=320;w->raster_height=NATIVE_WIDE_HEIGHT;
    NativeWidescreen *old=native_canvas_bind(w);
    circle_raster(w,expected);clipped_expiry_shape(w,expected);
    history_cadence(w,50);history_cadence(w,60);
    native_canvas_bind(old);native_frontend_close(game);free(expected);free(w);free(game);
    puts("Original expiry radius, clipped shape, symmetric circle raster, suppressed coverage, 50/60 Hz history and impact sound delay passed");
    return 0;
}
