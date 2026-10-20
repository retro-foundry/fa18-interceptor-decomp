/* C1518C -> C15688/C159AE/C15AD4 and C153FC: flight control effects.
 * All frame storage below is native scratch, separate from game records. */
#include "game/game_image.h"
#include "game/stream.h"
#include "flight/control_effects.h"
#include "game/main_loop_control_messages.h"
#include "flight/record_control_actions.h"
#include "flight/flight_record_actions.h"
#include "flight/flight_dynamics.h"
#include "flight/flight_motion_helpers.h"
#include "render/corner_view.h"
#include "render/render_line.h"
#include "audio/sound.h"
#include "math/fixed_math.h"
#include "game/shapes.h"
#include <stdio.h>
#include <stdlib.h>

enum { ACTION_FRAME=0x4600,AIM_FRAME=0x4900,
       DIRECTION_FRAME=0x4940,NORMAL_FRAME=0x4980,COLLISION_FRAME=0x4a00 };
static uint32_t action_child(void *context,enum RecordActionChild child);
#ifndef FA18_AMIGA
static void (*effects_observer)(void *,int);
static void *effects_context;
void native_control_effects_observer(void (*observe)(void *,int),void *context) {
    effects_observer=observe;effects_context=context;
}
#endif
static gaddr collision_frame(void *context) {(void)context;return COLLISION_FRAME;}
static DynamicsState collision_child(void *context,enum DynamicsChild child,DynamicsState w) {
    (void)context;
    MotionState motion={w.primary,w.detail,w.x,w.y,w.z,w.rate_x,w.rate_y,w.rate_z,
                       w.root,CONTROL_ADDR(w.record),w.geometry,w.scene,w.table,w.face,w.child_equal};
    if(child==DY_COMPONENT_COLLISION) motion=test_component_motion(motion,COLLISION_FRAME,NULL);
    else if(child==DY_FACE_COLLISION) motion=test_face_motion(motion,COLLISION_FRAME,NULL);
    else {fprintf(stderr,"native control collision child unavailable: %u\n",(unsigned)child);abort();}
    return (DynamicsState){motion.value,motion.selector,motion.x,motion.y,motion.z,motion.nx,motion.ny,motion.nz,
                          motion.root,CONTROL_RECORD(motion.record),motion.point_x,motion.scene,motion.table,motion.face,motion.child_equal};
}
static FlightActionState direction_child(void *context,enum FlightActionChild child,FlightActionState w) {
    (void)context;
    if(child==FA_DIRECTION_LENGTH) {
        w.selector=(uint32_t)magnitude3((int16_t)w.detail,(int16_t)w.x,(int16_t)w.y);return w;
    }
    fprintf(stderr,"native control direction child unavailable: %u\n",(unsigned)child);abort();
}
static uint32_t action_child(void *context,enum RecordActionChild child) {
    const int16_t index=*(const int16_t *)context;
    const RecordActionHooks hooks={action_child,context};
    switch(child) {
    case RA_INITIALISE_DIRECTION:
        stream_store_long(((AIM_FRAME) - 20u) + 28u, (uint32_t)((uint32_t)(int32_t)index));
        aim_control_record_action(AIM_FRAME,&hooks);break;
    case RA_TRANSFORM_DIRECTION:
        stream_store_long((DIRECTION_FRAME) + 8u, (uint32_t)((uint32_t)(int32_t)((int16_t)stream_word(((AIM_FRAME) - 20u) + 18u))));
        for(unsigned i=0;i<3;++i)
            wr_u32(GAME_ADDR(Shape_l8_lC, DIRECTION_FRAME, lC) + 4*i, (uint32_t)(int32_t)rd_s16(GAME_ADDR(Shape_wn14_wn2_l8, (AIM_FRAME) - 20u, wn14) + -(2*i)));
        publish_control_record_direction(DIRECTION_FRAME,&hooks);break;
    case RA_PROJECT_DIRECTION: {
        for(unsigned i=0;i<4;++i) wr_u32(GAME_ADDR(Shape_l8, NORMAL_FRAME, l8) + 4*i, rd_u32(GAME_ADDR(Shape_l8_lC, DIRECTION_FRAME, l8) + 4*i));
        const FlightActionHooks direction={.context=context,.consume_values=direction_child};
        normalise_flight_record_direction(GAME_PTR(NormaliseFlightRecordDirectionFrame, NORMAL_FRAME), &direction);break;
    }
    case RA_CHECK_RECORD: {
        stream_store_long((COLLISION_FRAME) + 8u, (uint32_t)((uint32_t)(int32_t)index));
        const DynamicsHooks collision={.frame=collision_frame,.context=context,.consume_values=collision_child};
        return collide_scene_motion((DynamicsState){0},&collision).primary;
    }
    case RA_CHECK_GROUND:
        stream_store_long((COLLISION_FRAME) + 8u, (uint32_t)((uint32_t)(int32_t)index));
        project_scene_motion((MotionState){0}, GAME_PTR(ProjectSceneMotionFrame, COLLISION_FRAME), NULL);return 0;
    case RA_DRAW_SPECIAL: draw_control_record(index,CONTROL_RECORD_PAIRS);break;
    case RA_DRAW_TRACKED: draw_control_record(index,CONTROL_RECORD_LAYERS);break;
    case RA_DRAW_STANDARD: draw_control_record(index,CONTROL_RECORD_POINT);break;
    default: fprintf(stderr,"native control record child unavailable: %u\n",(unsigned)child);abort();
    }
    return 0;
}
static uint32_t alert_child(void *context,enum RecordActionChild child) {
    (void)context;
    if(child==RA_RESERVE_ALERT) free_voice(2);
    else if(child==RA_START_ALERT) play_sound(10,2,0);
    else abort();
    return 0;
}
static MessageWorking control_child_dispatch(enum MainControlChild child);
/* The record children: `work.offset` carries the loop index. */
static MessageWorking control_record_child(void *context,enum MainControlChild child,MessageWorking work) {
    (void)context;
    if(child!=MC_BEGIN_RECORD && child!=MC_ADVANCE_RECORD) return control_child_dispatch(child);
    const int16_t index=(int16_t)work.offset;
    stream_store_long((ACTION_FRAME) + 8u, (uint32_t)((uint32_t)(int32_t)index));
    const RecordActionHooks actions={action_child,(void *)&index};
    if(child==MC_BEGIN_RECORD) initialise_control_record_action(ACTION_FRAME,&actions);
    else advance_control_record_action(ACTION_FRAME,&actions);
    return (MessageWorking){0};
}
static MessageWorking control_child(void *context,enum MainControlChild child) {
    (void)context;
    return control_child_dispatch(child);
}
static MessageWorking control_child_dispatch(enum MainControlChild child) {
    switch(child) {
    case MC_RESET_FACE_STATE: reset_line_style();break;
    case MC_CONTROL_TONE: case MC_CONTROL_FALLBACK_TONE: start_sound_6(28,48);break;
    case MC_CONTROL_ALERT_FIRST: case MC_CONTROL_ALERT_SECOND: {
        stream_store_long((ACTION_FRAME) + 8u, (uint32_t)(6));stream_store_long((ACTION_FRAME) + 12u, (uint32_t)(child==MC_CONTROL_ALERT_FIRST?30:22));
        const RecordActionHooks alert={alert_child,NULL};
        start_control_record_alert(GAME_PTR(StartControlRecordAlertFrame, ACTION_FRAME), &alert);break;
    }
    default: fprintf(stderr,"native control effect child unavailable: %u\n",(unsigned)child);abort();
    }
    return (MessageWorking){0};
}
void native_control_effects(void) {
#ifndef FA18_AMIGA
    if(effects_observer) effects_observer(effects_context,0);
#endif
    const MainControlHooks controls={.consume=control_child,.consume_values=control_record_child};
    advance_main_loop_control_records(&controls);
#ifndef FA18_AMIGA
    if(effects_observer) effects_observer(effects_context,1);
#endif
}
