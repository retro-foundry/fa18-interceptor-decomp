#ifdef NDEBUG
#undef NDEBUG
#endif
#include "flight/carrier_sub.h"
#include "game/frontend.h"
#include "game/game_image.h"
#include "flight/simulation_time.h"
#include "flight/records.h"
#include "world/scene_dispatch.h"
#include "render/display.h"
#include "flight/flight.h"
#include "render/extended.h"
#include "world/placement_records.h"
#include "flight/flight_dynamics.h"
#include "flight/flight_motion_helpers.h"
#include "flight/record_layouts.h"
#include "flight/candidate_record_update.h"
#include "math/matrix.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static DynamicsState collision(void *context,enum DynamicsChild child,DynamicsState w) {
    (void)context;
    MotionState motion={w.primary,w.detail,w.x,w.y,w.z,w.rate_x,w.rate_y,w.rate_z,
        w.root,w.record,(int32_t)(uintptr_t)w.geometry,w.scene,w.table,(Point3 *)w.face,w.child_equal};
    if(child==DY_COMPONENT_COLLISION) motion=test_component_motion(motion,NULL);
    else {assert(child==DY_FACE_COLLISION);motion=test_face_motion(motion,NULL);}
    return (DynamicsState){motion.value,motion.selector,motion.x,motion.y,motion.z,motion.nx,motion.ny,motion.nz,
        motion.root,motion.record,(uint8_t *)(uintptr_t)motion.ref_x,motion.scene,motion.table,(PlacementEntry *)motion.face,motion.child_equal};
}

static void preview_frame(const NativeFrontend *game,const NativeWidescreen *wide,const char *prefix,unsigned frame) {
    char path[4096];snprintf(path,sizeof path,"%s-%03u.ppm",prefix,frame);
    FILE *image=fopen(path,"wb");assert(image);fprintf(image,"P6\n%u %u\n255\n",wide->width,NATIVE_WIDE_HEIGHT);
    for(unsigned i=0;i<wide->width*NATIVE_WIDE_HEIGHT;++i) {
        unsigned colour=game->palette[wide->indices[i]&15];
        fputc(((colour>>8)&15)*17,image);fputc(((colour>>4)&15)*17,image);fputc((colour&15)*17,image);
    }
    assert(!fclose(image));
}

int main(int argc,char **argv) {
    setbuf(stdout,NULL);
    assert(argc==3 || argc==4);
    NativeFrontend *game=calloc(1,sizeof *game);assert(game);char error[256];
    assert(native_frontend_open(game,argv[1],argv[2],error,sizeof error));
    native_frontend_start_demo(game);
    for(unsigned i=0;i<300;++i) native_frontend_tick(game);
    native_game_image.mode_select=8;
    native_game_image.recorder_mode=0;
    native_game_image.scene_dispatch_limit=127;
    NativeCarrierSub *previous=native_carrier_sub_bind(&game->carrier_sub);
    initialize_scene_from_mode(NULL);
    ControlRecord *sub=&native_game_image.control[NATIVE_CARRIER_SUB_SLOT],*player=&native_game_image.control[0];
    printf("sub type=%u head=%04x pos=%d,%d,%d\n",sub->object_type,sub->head,sub->position[0],sub->position[1],sub->position[2]);
    assert(sub->object_type==0x21 && (sub->head&0x40));
    assert(native_game_image.control[14].object_type==0x20);
    NativeWidescreen *wide=calloc(1,sizeof *wide);assert(wide);
    native_extended_prepare(wide);wide->width=640;
    native_record_pose_position(player,sub->position[0],300*256,sub->position[2]-2000*256);
    set_record_orientation(player,0,0,0);
    native_game_image.context_select=0;native_game_image.view_record=0;
    native_game_image.view_mode=0;native_game_image.view_side=0;
    assert(native_flight_draw_canvas(game,wide)==NATIVE_FLIGHT_COMPLETE);
    RecordSlot *shot=(RecordSlot *)&native_game_image.slot_table;
    /* Controlled projectile at a real hull point, through the rendered
     * original component geometry. No synthetic collision result is used. */
    memset(shot,0,sizeof *shot);shot->x=(int32_t)sub->x_fraction*256;shot->y=50*256;shot->z=((int32_t)sub->z_fraction-500)*256;
    shot->cell_x=sub->cell_x;shot->cell_z=sub->cell_z;shot->record=0;
    const DynamicsHooks hooks={.consume_values=collision};
    native_carrier_sub_bind(NULL);
    assert(collide_scene_motion((DynamicsState){0},0,&hooks).primary==1 && !game->carrier_sub.hits);
    native_carrier_sub_bind(&game->carrier_sub);
    for(unsigned i=1;i<=3;++i) {
        assert(collide_scene_motion((DynamicsState){0},0,&hooks).primary==1);
        assert(game->carrier_sub.hits==i && game->carrier_sub.sinking==(i==3));
    }
    puts("Original hull geometry accepts three cannon contacts; vanilla remains immune");
    if(argc==4) {
        NativeSimulationTime time;native_simulation_time_init(&time,60);
        NativeSimulationTime *old_time=native_simulation_time_bind(&time);
        native_record_pose_position(player,sub->position[0]-2000*256,220*256,sub->position[2]);
        set_record_orientation(player,0,21600,0);
        native_game_image.post_input_event=0;
        native_simulation_time_step(&time);native_carrier_sub_step();
        for(unsigned i=0;i<3;++i) assert(native_flight_draw_canvas(game,wide)==NATIVE_FLIGHT_COMPLETE);
        for(unsigned frame=0;frame<=156;++frame) {
            if(frame) for(unsigned step=0;step<5;++step) {
                native_simulation_time_step(&time);native_carrier_sub_step();
            }
            assert(native_flight_draw_canvas(game,wide)==NATIVE_FLIGHT_COMPLETE);
            if(frame%25==0) printf("preview frame=%u age=%u sinking=%u height=%d\n",frame,game->carrier_sub.age,game->carrier_sub.sinking,sub->position[1]);
            preview_frame(game,wide,argv[3],frame);
        }
        native_simulation_time_bind(old_time);native_carrier_sub_bind(previous);
        free(wide);native_frontend_close(game);free(game);return 0;
    }
    native_carrier_sub_reset();
    ControlRecord *missile=&native_game_image.control[1];
    memset(missile,0,sizeof *missile);missile->head=0x1048;
    native_record_pose_position(missile,sub->position[0],50*256,sub->position[2]-500*256);
    native_game_image.script_record=512;
    CandidateUpdateWork candidate={0};
    int missile_contact=update_candidate_record(&candidate,missile->position[0],missile->position[1],missile->position[2]);
    printf("missile contact=%x hits=%u\n",missile_contact,game->carrier_sub.hits);
    assert(missile_contact==0x20 && game->carrier_sub.sinking);
    uint8_t *before=malloc((size_t)wide->width*NATIVE_WIDE_HEIGHT);assert(before);
    game->carrier_sub.age=14*256;
    memcpy(before,wide->indices,(size_t)wide->width*NATIVE_WIDE_HEIGHT);
    native_canvas_bind(wide);native_carrier_sub_draw(game);native_canvas_bind(NULL);
    unsigned changed=0;
    for(unsigned i=0;i<wide->width*NATIVE_WIDE_HEIGHT;++i) changed+=before[i]!=wide->indices[i];
    printf("spark pixels changed=%u\n",changed);assert(changed>50);
    const NativeCarrierSub effect=game->carrier_sub;
    memcpy(before,wide->indices,(size_t)wide->width*NATIVE_WIDE_HEIGHT);
    native_canvas_bind(wide);native_carrier_sub_draw(game);native_canvas_bind(NULL);
    assert(!memcmp(before,wide->indices,(size_t)wide->width*NATIVE_WIDE_HEIGHT));
    assert(!memcmp(&effect,&game->carrier_sub,sizeof effect));
    char preview[4096];snprintf(preview,sizeof preview,"%s-sparks.ppm",argv[2]);
    FILE *image=fopen(preview,"wb");assert(image);fprintf(image,"P6\n%u %u\n255\n",wide->width,NATIVE_WIDE_HEIGHT);
    for(unsigned i=0;i<wide->width*NATIVE_WIDE_HEIGHT;++i) {
        unsigned colour=game->palette[wide->indices[i]&15];
        fputc(((colour>>8)&15)*17,image);fputc(((colour>>4)&15)*17,image);fputc((colour&15)*17,image);
    }
    assert(!fclose(image));free(before);
    missile->head=0;native_game_image.script_record=0;native_game_image.stream_mode=0;
    game->carrier_sub.sinking=0;
    for(unsigned i=0;i<3;++i) assert(native_flight_draw_canvas(game,wide)==NATIVE_FLIGHT_COMPLETE);
    before=malloc((size_t)wide->width*NATIVE_WIDE_HEIGHT);assert(before);
    memcpy(before,wide->indices,(size_t)wide->width*NATIVE_WIDE_HEIGHT);
    game->carrier_sub=effect;
    assert(native_flight_draw_canvas(game,wide)==NATIVE_FLIGHT_COMPLETE);
    changed=0;
    for(unsigned i=0;i<wide->width*NATIVE_WIDE_HEIGHT;++i) changed+=before[i]!=wide->indices[i];
    assert(changed>50);free(before);
    printf("Ordinary world pass draws %u spark pixels without a manual effect call\n",changed);
    const ControlRecord before_submerge=*sub;
    const NativeCarrierSub before_effect=game->carrier_sub;
    const uint16_t hidden=game->render_hidden_records;
    native_record_pose_position(sub,sub->position[0],-1000*256,sub->position[2]);
    game->carrier_sub.age=89*256;
    for(unsigned i=0;i<3;++i) assert(native_flight_draw_canvas(game,wide)==NATIVE_FLIGHT_COMPLETE);
    before=malloc((size_t)wide->width*NATIVE_WIDE_HEIGHT);assert(before);
    memcpy(before,wide->indices,(size_t)wide->width*NATIVE_WIDE_HEIGHT);
    game->render_hidden_records|=(uint16_t)(1u<<NATIVE_CARRIER_SUB_SLOT);
    assert(native_flight_draw_canvas(game,wide)==NATIVE_FLIGHT_COMPLETE);
    assert(!memcmp(before,wide->indices,(size_t)wide->width*NATIVE_WIDE_HEIGHT));
    game->render_hidden_records=hidden;game->carrier_sub.sinking=0;
    assert(native_flight_draw_canvas(game,wide)==NATIVE_FLIGHT_COMPLETE);
    assert(memcmp(before,wide->indices,(size_t)wide->width*NATIVE_WIDE_HEIGHT));
    free(before);*sub=before_submerge;game->carrier_sub=before_effect;
    puts("Submerged hull renders exactly the uncovered sea; disabling the enhancement exposes the underwater geometry");
    NativePresentation *presentation=malloc(sizeof *presentation);assert(presentation);
    NativeFrontend *saved=malloc(sizeof *saved);struct GameImage *saved_image=malloc(sizeof *saved_image);
    assert(saved && saved_image);native_presentation_init(presentation);
    native_simulation_time_init(&game->simulation_time,60);
    game->simulation_us=1000000;native_presentation_capture(presentation,game);
    game->simulation_us+=16667;native_presentation_capture(presentation,game);
    memcpy(saved,game,sizeof *saved);memcpy(saved_image,&native_game_image,sizeof *saved_image);
    for(unsigned i=0;i<5;++i) {
        assert(native_presentation_canvas(presentation,game,game->simulation_us+8333,wide)!=game);
        assert(!memcmp(saved,game,sizeof *saved));
        assert(!memcmp(saved_image,&native_game_image,sizeof *saved_image));
    }
    free(saved_image);free(saved);free(presentation);
    puts("Sparks are visible and repeatable; repeated interpolated world draws preserve every live byte");
    const ControlRecord initial=*sub;
    const uint8_t admitted=native_game_image.scene_dispatch_admitted,created=native_game_image.scene_dispatch_created,expired=native_game_image.scene_dispatch_aux;
    const uint8_t phase=native_game_image.player_phase;
    for(unsigned rate=50;rate<=60;rate+=10) {
        *sub=initial;native_carrier_sub_reset();
        native_simulation_time_init(&game->simulation_time,rate);
        NativeSimulationTime *previous_time=native_simulation_time_bind(&game->simulation_time);
        assert(!native_carrier_sub_hit(sub,&native_game_image.control[8],3));
        const ControlRecord carrier=native_game_image.control[14];
        assert(!native_carrier_sub_hit(&native_game_image.control[14],player,3));
        assert(!memcmp(&carrier,&native_game_image.control[14],sizeof carrier));
        native_carrier_sub_bind(NULL);assert(!native_carrier_sub_hit(sub,player,3));
        native_carrier_sub_bind(&game->carrier_sub);
        assert(native_carrier_sub_hit(sub,player,1));assert(!game->carrier_sub.sinking);
        assert(native_carrier_sub_hit(sub,player,1));assert(!game->carrier_sub.sinking);
        assert(native_carrier_sub_hit(sub,player,1));assert(game->carrier_sub.sinking);
        assert(native_carrier_sub_hit(sub,player,3));assert(game->carrier_sub.hits==3);
        native_game_image.post_input_event=1;native_carrier_sub_step();assert(!game->carrier_sub.age);
        native_game_image.post_input_event=0;
        unsigned step=0;int32_t last_height=sub->position[1];
        for(;step<rate*14 && !game->carrier_sub.sunk;++step) {
            native_simulation_time_step(&game->simulation_time);native_carrier_sub_step();
            assert(sub->position[1]<=last_height);last_height=sub->position[1];
            assert(native_game_image.scene_dispatch_admitted==admitted && native_game_image.scene_dispatch_created==created && native_game_image.scene_dispatch_aux==expired);
            assert(native_game_image.player_phase==phase);
        }
        assert(game->carrier_sub.sunk && !(sub->head&0x40));
        assert(step>rate*12 && step<rate*13);
        assert(native_carrier_sub_removed(sub));
        const SceneStreamEntry *entry=(const SceneStreamEntry *)native_game_image.post_input_record_list;
        for(;entry->template_offset>=0;++entry)
            if((entry->source_word&127)==NATIVE_CARRIER_SUB_SLOT) assert(dispatch_scene_records(entry,0,-1)<0);
        assert(!(sub->head&0x40));
        sub->maneuver_timer=0xffff;
        assert(native_flight_draw_canvas(game,wide)==NATIVE_FLIGHT_COMPLETE);
        assert(!(sub->head&0x40));
        printf("%u Hz: three cannon hits, %.3f second sinking, no mission counter changes or respawn\n",rate,(double)step/rate);
        native_simulation_time_bind(previous_time);
    }
    *sub=initial;native_carrier_sub_reset();
    native_game_image.control[1].object_type=0;
    assert(native_carrier_sub_hit(sub,&native_game_image.control[1],3));assert(game->carrier_sub.sinking);
    native_carrier_sub_reset();assert(!game->carrier_sub.sinking && !game->carrier_sub.sunk && !game->carrier_sub.hits);
    native_carrier_sub_bind(previous);
    free(wide);native_frontend_close(game);free(game);return 0;
}
