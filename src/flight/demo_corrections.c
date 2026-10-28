/* User-authorized assisted playback of the original disk demonstration.
 * One offline pose track at the current fine time; no second simulation. */
#include "flight/demo_corrections.h"
#include "flight/records.h"
#include "game/globals.h"
#include "math/matrix.h"
#include <stdio.h>
#include <string.h>
typedef struct {
    uint8_t kind,active,damaged,ground;
    int32_t position[3];
    uint16_t angle[3];
} DemoActorCheckpoint;
typedef struct { unsigned input;DemoActorCheckpoint actor[3]; } DemoCheckpoint;
#include "flight/demo_checkpoints.h"
#include "game/records.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include "game/game_image.h"
static const unsigned slots[3]={0,1,10};
static const unsigned offsets[6]={20,24,28,102,104,106};
static int angle_difference(int target,int actual) {
    int error=target-actual;
    if(error>14400) error-=28800;if(error<-14400) error+=28800;
    return error;
}
static int32_t fraction(int32_t difference,uint32_t alpha) {
    const uint32_t magnitude=difference<0?0u-(uint32_t)difference:(uint32_t)difference;
    const uint32_t result=(magnitude>>16)*alpha+((magnitude&65535u)*alpha>>16);
    return (int32_t)(difference<0?0u-result:result);
}
void native_demo_corrections_reset(NativeDemoCorrections *s) {
    if(!s) return;
    const unsigned stride=s->stride,actor_mask=s->actor_mask;
    memset(s,0,sizeof *s);s->stride=stride;s->actor_mask=actor_mask;
}
static int damaged(ControlRecord *r) {return (r->head&0x200)!=0 || (r->status&2)!=0;}
static int running(NativeDemoCorrections *s,const NativeSimulationTime *t) {
    if(!s || !t->rate || !t->steps || s->stopped || native_game_image.mode_select!=3 || native_game_image.recorder_mode!=3) return 0;
    const uint8_t *const cursor=native_game_image.playback_bytes,*const start=native_game_image.recorder_start;
    if(cursor<=start || cursor-start>2045) return 0;
    if(s->last_cursor && (uint32_t)(uintptr_t)cursor<s->last_cursor) {s->stopped=1;return 0;}
    if(!s->initialized) {
        uint32_t fingerprint=2166136261u;
        const uint8_t *const starts[2]={start,native_game_image.recorder_words};
        const unsigned sizes[2]={2045,2045*4};
        for(unsigned lane=0;lane<2;++lane) for(unsigned i=0;i<sizes[lane];++i) {
            /* Recorder words are converted once to native values at load.
             * Identify the same original byte stream on either endian. */
            uint8_t byte=starts[lane][i];
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
            if(lane) byte=starts[lane][i^1u];
#endif
            fingerprint=(fingerprint^byte)*16777619u;
        }
        if(fingerprint!=DEMO_RECORDING_FINGERPRINT) {
            fputs("Demo checkpoint assistance unavailable: recording fingerprint differs\n",stderr);
            s->stopped=1;return 0;
        }
        if(!s->stride) s->stride=1;
        s->initialized=1;
    }
    s->last_cursor=(uint32_t)(uintptr_t)cursor;return 1;
}
void native_demo_corrections_after(NativeDemoCorrections *s,const NativeSimulationTime *t) {
    if(!running(s,t)) return;
    s->last_step=t->steps;s->continuous_mask=0;
    const unsigned input=(unsigned)(native_game_image.playback_bytes-native_game_image.recorder_start);
    if(input>=DEMO_CHECKPOINT_COUNT) return;
    /* C1B27E has now advanced the recorder if this step crossed a coarse
     * boundary. input-1/input bracket the current time, not a past endpoint.
     * Apply after live dynamics, so they cannot overwrite this frame's pose. */
    const DemoCheckpoint *left=&demo_checkpoints[input-1],*right=&demo_checkpoints[input];
    const uint32_t reciprocal=t->denominator==7?613566756u:t->denominator==30861?139171u:83502u;
    const uint32_t alpha=(t->source_phase*reciprocal)>>16;
    for(unsigned actor=0;actor<3;++actor) {
        if(s->actor_mask && !(s->actor_mask&(1u<<actor))) continue;
        const DemoActorCheckpoint *a=&left->actor[actor],*b=&right->actor[actor];
        DemoActorCheckpoint launch;
        if(actor==1 && !a->active && b->active && left->actor[0].active && right->actor[0].active) {
            /* C2377E copies the owning aircraft's pose into its paired
             * missile. Its first recorded endpoint includes the first turn.
             * Interpolate that launch interval too: the previous inactive
             * record has no pose. Derive its origin from the two recorded
             * aircraft poses and the first recorded attachment offset. */
            launch=*b;
            for(unsigned lane=0;lane<3;++lane) {
                launch.position[lane]=(int32_t)((uint32_t)left->actor[0].position[lane]+
                    (uint32_t)b->position[lane]-(uint32_t)right->actor[0].position[lane]);
                launch.angle[lane]=left->actor[0].angle[lane];
            }
            a=&launch;
        }
        ControlRecord *const r = control_record_at((int32_t)(512*slots[actor]));
        if(!a->active || !b->active || a->kind!=b->kind || a->damaged!=b->damaged || a->ground!=b->ground ||
           !(r->head&0x40) || r->object_type!=a->kind || (unsigned)damaged(r)!=a->damaged ||
           ((((uint8_t)r->f02w)&0x80)!=0)!=a->ground) {
            s->pose_step[actor]=0;
            ++s->skipped;continue;
        }
        int32_t pose[6],delta[6];
        for(unsigned field=0;field<6;++field) {
            if(field<3) {
                const int32_t difference=(int32_t)((uint32_t)b->position[field]-(uint32_t)a->position[field]);
                pose[field]=(int32_t)((uint32_t)a->position[field]+(uint32_t)fraction(difference,alpha));
                delta[field]=(int32_t)((uint32_t)pose[field]-(*(GameLong *)((uint8_t *)r + (offsets[field]))));
            } else {
                const unsigned lane=field-3;
                pose[field]=a->angle[lane]+fraction(angle_difference(b->angle[lane],a->angle[lane]),alpha);
                if(pose[field]<0) pose[field]+=28800;if(pose[field]>=28800) pose[field]-=28800;
                delta[field]=angle_difference(pose[field],((uint16_t)*(GameWord *)((uint8_t *)r + (offsets[field]))));
            }
            const uint32_t magnitude=delta[field]<0?0u-(uint32_t)delta[field]:(uint32_t)delta[field];
            if(magnitude>s->maximum_error[actor][field]) s->maximum_error[actor][field]=magnitude;
        }
        const int16_t cell_x=r->cell_x,cell_z=r->cell_z;const uint8_t square=r->cell_square;
        native_record_pose_position(r,pose[0],pose[1],pose[2]);
        if(cell_x!=r->cell_x || cell_z!=r->cell_z || square!=r->cell_square) {
            /* C22C80 invalidates the region cache on cell changes. */
            native_game_image.update_mask = 255;r->region_square = 15;
        }
        set_record_orientation(r, (uint16_t)pose[3], (uint16_t)pose[4], (uint16_t)pose[5]);
        if(s->pose_step[actor] && s->pose_step[actor]+1==t->steps) s->continuous_mask|=1u<<slots[actor];
        s->pose_step[actor]=t->steps;
        ++s->frames;++s->corrections;
        if(s->observe) s->observe(s->observe_context,actor,delta,pose,input,t->source_phase);
    }
}
unsigned native_demo_corrections_continuity(const NativeDemoCorrections *s,const NativeSimulationTime *t) {
    return s && !s->stopped && s->last_step==t->steps?s->continuous_mask:0;
}
