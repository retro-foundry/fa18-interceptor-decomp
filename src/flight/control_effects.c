/* C1518C -> C15688/C159AE/C15AD4 and C153FC: flight control effects.
 * All frame storage below is native scratch, separate from game records. */
#include "game/game_image.h"
#include "game/stream.h"
#include "world/placement_records.h"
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

enum { ACTION_FRAME=0x4600 };
static uint32_t action_child(void *context,enum RecordActionChild child);
#ifndef FA18_AMIGA
static void (*effects_observer)(void *,int);
static void *effects_context;
void native_control_effects_observer(void (*observe)(void *,int),void *context) {
    effects_observer=observe;effects_context=context;
}
#endif
static DynamicsState collision_child(void *context,enum DynamicsChild child,DynamicsState w) {
    (void)context;
    MotionState motion={w.primary,w.detail,w.x,w.y,w.z,w.rate_x,w.rate_y,w.rate_z,
                       w.root,w.record,(int32_t)(uint32_t)(uintptr_t)(w.geometry),w.scene,w.table,(Point3 *)w.face,w.child_equal};
    if(child==DY_COMPONENT_COLLISION) motion=test_component_motion(motion,NULL);
    else if(child==DY_FACE_COLLISION) motion=test_face_motion(motion,NULL);
    else {fprintf(stderr,"native control collision child unavailable: %u\n",(unsigned)child);abort();}
    return (DynamicsState){motion.value,motion.selector,motion.x,motion.y,motion.z,motion.nx,motion.ny,motion.nz,
                          motion.root,motion.record,((uint8_t *)(uintptr_t)(motion.ref_x)),motion.scene,motion.table,(PlacementEntry *)motion.face,motion.child_equal};
}
static uint32_t action_child(void *context,enum RecordActionChild child) {
    const int16_t index=*(const int16_t *)context;
    const RecordActionHooks hooks={action_child,context};
    switch(child) {
    case RA_INITIALISE_DIRECTION: aim_control_record_action(&hooks);break;
    case RA_CHECK_RECORD: {
        const DynamicsHooks collision={.context=context,.consume_values=collision_child};
        return collide_scene_motion((DynamicsState){0},(int32_t)index,&collision).primary;
    }
    case RA_CHECK_GROUND: {
        ProjectSceneMotionFrame ground={{0}};
        ground.slot_index=(uint32_t)(int32_t)index;
        project_scene_motion((MotionState){0}, &ground, NULL);return 0;
    }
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
    const RecordActionHooks actions={action_child,(void *)&index};
    if(child==MC_BEGIN_RECORD) initialise_control_record_action(&actions);
    else advance_control_record_action(index,&actions);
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
        { GameLong *const frame = (GameLong *)((uint8_t *)(native_storage_buffers + ACTION_FRAME)); frame[2] = 6; frame[3] = child==MC_CONTROL_ALERT_FIRST?30:22; }
        const RecordActionHooks alert={alert_child,NULL};
        start_control_record_alert(((StartControlRecordAlertFrame *)(native_storage_buffers + ACTION_FRAME)), &alert);break;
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
