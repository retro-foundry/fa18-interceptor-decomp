/* User-authorized assisted playback of the original disk demonstration.
 * Offline kinematic checkpoints only: no source simulation, state copies,
 * fabricated inputs, hits, damage, births, deaths, AI or contact flags. */
#include "flight/demo_corrections.h"
#include "game/globals.h"
#include "math/matrix.h"
#include <stdio.h>
#include <string.h>

typedef struct {
    uint8_t kind,active,damaged;
    int32_t position[3];
    uint16_t angle[3];
} DemoActorCheckpoint;
typedef struct { unsigned input,mask;DemoActorCheckpoint actor[3]; } DemoCheckpoint;
#include "flight/demo_checkpoints.h"

static const unsigned slots[3]={0,1,10};
static const unsigned offsets[NATIVE_DEMO_CORRECTION_FIELDS]={20,24,28,102,104,106};
/* Cubic Hermite correction: retain the arriving correction velocity, then
 * reach the new error with its interval-average velocity. Q10 basis values
 * for seven/eight fine steps; no stop/restart at each original input. */
static const uint16_t missile_error_8[9]={0,30,112,234,384,550,720,882,1024};
static const uint16_t missile_velocity_8[9]={0,98,144,150,128,90,48,14,0};
static const uint16_t missile_error_7[8]={0,39,143,295,478,672,858,1024};
static const uint16_t missile_velocity_7[8]={0,107,149,143,107,60,18,0};
static int32_t weighted_error(int32_t error,unsigned weight) {
    const uint32_t magnitude=error<0?0u-(uint32_t)error:(uint32_t)error;
    /* Split the product to avoid a wide multiply. Position weights are <=1;
     * the velocity term uses bounded correction rates, not world positions.
     * No division or runtime float. */
    const uint32_t scaled=(magnitude>>10)*weight+((magnitude&1023u)*weight>>10);
    return (int32_t)(error<0?0u-scaled:scaled);
}
static int angle_difference(int32_t target,int32_t actual) {
    int error=(int)(target-actual);
    if(error>14400) error-=28800;if(error<-14400) error+=28800;
    return error;
}
static const DemoCheckpoint *missile_interval(const NativeDemoCorrections *s,unsigned input) {
    unsigned index=s->checkpoint;
    if(index && demo_checkpoints[index-1].input==input) --index;
    if(!index || index>=DEMO_CHECKPOINT_COUNT || demo_checkpoints[index].input!=input ||
       demo_checkpoints[index-1].input+1!=input ||
       !demo_checkpoints[index-1].actor[1].active || !demo_checkpoints[index].actor[1].active)
        return NULL;
    return &demo_checkpoints[index];
}
static int interpolated_angle(const DemoCheckpoint *right,unsigned lane,unsigned phase,
    const NativeSimulationTime *t) {
    const uint32_t reciprocal=t->denominator==7?613566756u:t->rate==60?139171u:83502u;
    const uint32_t alpha=(phase*reciprocal)>>16;
    const int previous=right[-1].actor[1].angle[lane];
    const int delta=angle_difference(right->actor[1].angle[lane],previous);
    const int magnitude=delta<0?-delta:delta;
    const int fraction=(int)(((uint32_t)magnitude*alpha)>>16);
    int angle=previous+(delta<0?-fraction:fraction);
    if(angle<0) angle+=28800;if(angle>=28800) angle-=28800;
    return angle;
}
void native_demo_corrections_reset(NativeDemoCorrections *s) {
    if(!s) return;
    const unsigned stride=s->stride;
    const NativeDemoCorrectionObserver observe=s->observe;void *context=s->observe_context;
    memset(s,0,sizeof *s);s->stride=stride;s->observe=observe;s->observe_context=context;
}
static int damaged(gaddr r) {return (rd_u16(r)&0x200)!=0 || (rd_u8(r+32)&2)!=0;}
static int eligible(gaddr r,unsigned kind,unsigned damage) {
    return (rd_u16(r)&0x40) && rd_u8(r+98)==kind && (unsigned)damaged(r)==damage;
}
static int running(NativeDemoCorrections *s,const NativeSimulationTime *t) {
    if(!s || !t->rate || !t->steps || s->stopped || rd_u8(MODE_SELECT)!=3 ||
       rd_u8(RECORDER_MODE)!=3) return 0;
    const uint32_t cursor=rd_u32(PLAYBACK_BYTES),start=rd_u32(RECORDER_START);
    if(cursor<=start || cursor-start>2045) return 0;
    if(s->last_cursor && cursor<s->last_cursor) {s->stopped=1;return 0;}
    if(!s->initialized) {
        uint32_t fingerprint=2166136261u;
        const gaddr starts[2]={start,rd_u32(RECORDER_WORDS)};
        const unsigned sizes[2]={2045,2045*4};
        for(unsigned lane=0;lane<2;++lane) for(unsigned i=0;i<sizes[lane];++i)
            fingerprint=(fingerprint^rd_u8(starts[lane]+i))*16777619u;
        if(fingerprint!=DEMO_RECORDING_FINGERPRINT) {
            fputs("Demo checkpoint assistance unavailable: recording fingerprint differs\n",stderr);
            s->stopped=1;return 0;
        }
        if(!s->stride) s->stride=1;
        s->initialized=1;
    }
    s->last_cursor=cursor;return 1;
}
static int32_t value(gaddr r,unsigned field) {
    const unsigned at=offsets[field];
    return field<3?rd_s32(r+at):rd_u16(r+at);
}
static void write_value(gaddr r,unsigned field,int32_t v) {
    const unsigned at=offsets[field];
    if(field<3) wr_u32(r+at,(uint32_t)v);
    else {
        if(v<0) v+=28800;if(v>=28800) v-=28800;
        wr_u16(r+at,(uint16_t)v);
    }
}
void native_demo_corrections_before(NativeDemoCorrections *s,const NativeSimulationTime *t) {
    if(!running(s,t)) return;
    const unsigned input=rd_u32(PLAYBACK_BYTES)-rd_u32(RECORDER_START);
    const DemoCheckpoint *interval=missile_interval(s,input);
    /* The fine clock has already advanced, but C1B27E's player input pass
     * has not consumed the next recorded command yet. At source_due the
     * cursor still names the ending interval: wrap back to its late phase,
     * rather than jumping to the beginning of that same interval. */
    const unsigned reference_phase=t->source_phase>=t->numerator?
        t->source_phase-t->numerator:t->source_phase+t->denominator-t->numerator;
    for(unsigned actor=0;actor<3;++actor) {
        NativeDemoActorCorrection *a=&s->actor[actor];
        const int holding=actor==1 && !a->frames && a->duration;
        if(!a->frames && !holding) continue;
        const gaddr r=CONTROL_RECORDS+512*slots[actor];
        if(!eligible(r,a->kind,a->damaged)) {
            a->frames=a->duration=0;
            if(actor==1) memset(s->missile_step,0,sizeof s->missile_step);
            ++s->skipped;continue;
        }
        int moved=0,rotated=0;
        const unsigned phase=holding?a->duration:a->duration-a->frames+1;
        int32_t deltas[NATIVE_DEMO_CORRECTION_FIELDS];
        for(unsigned field=0;field<NATIVE_DEMO_CORRECTION_FIELDS;++field) {
            int32_t applied;
            if(actor==1 && field>=3 && interval) {
                const int target=interpolated_angle(interval,field-3,reference_phase,t);
                const int error=angle_difference(target,value(r,field));
                /* Two half gains ease the correction rate toward the moving
                 * offline attitude, instead of chasing a held past angle. */
                const int32_t wanted=error>>1;
                const int32_t step=s->missile_step[field]+((wanted-s->missile_step[field])>>1);
                applied=a->applied[field]+step;
            }
            else if(holding) applied=a->applied[field]+s->missile_step[field];
            else if(actor==1) {
                const uint16_t *position=a->duration==7?missile_error_7:missile_error_8;
                const uint16_t *velocity=a->duration==7?missile_velocity_7:missile_velocity_8;
                applied=weighted_error(a->error[field],position[phase])+
                    weighted_error(s->missile_start[field],velocity[phase]*a->duration);
            }
            else {
                /* Preserve the qualified aircraft corrections while measuring
                 * the shorter, eased missile intervals separately. */
                const int32_t step=a->error[field]>>NATIVE_DEMO_CORRECTION_SHIFT;
                const unsigned remainder=(uint32_t)a->error[field]&15u;
                applied=a->applied[field]+step+(a->frames<=remainder);
            }
            const int32_t delta=applied-a->applied[field];
            a->applied[field]=applied;deltas[field]=delta;
            if(actor==1) s->missile_step[field]=delta;
            if(!delta) continue;
            write_value(r,field,(int32_t)((uint32_t)value(r,field)+(uint32_t)delta));
            moved|=field<3;rotated|=field>=3;
        }
        if(moved) {
            /* C26322 publishes fractional coordinates from the long position.
             * Leave cell ownership to its next live dynamics/region pass. */
            wr_u16(r+12,(uint16_t)(rd_u32(r+20)>>8));
            wr_u16(r+14,(uint16_t)(rd_u32(r+28)>>8));
            wr_u32(r+16,(uint32_t)(rd_s32(r+24)>>8));
        }
        if(rotated) set_record_orientation(r,rd_u16(r+102),rd_u16(r+104),rd_u16(r+106));
        if(s->observe) s->observe(s->observe_context,actor,deltas,phase);
        if(!holding) --a->frames;++s->frames;
    }
}
void native_demo_corrections_after(NativeDemoCorrections *s,const NativeSimulationTime *t) {
    if(!running(s,t)) return;
    const unsigned input=rd_u32(PLAYBACK_BYTES)-rd_u32(RECORDER_START);
    while(s->checkpoint<DEMO_CHECKPOINT_COUNT && demo_checkpoints[s->checkpoint].input<input)
        ++s->checkpoint;
    if(s->checkpoint>=DEMO_CHECKPOINT_COUNT || demo_checkpoints[s->checkpoint].input!=input ||
       t->source_phase+t->numerator<t->denominator) return;
    const unsigned index=s->checkpoint++;
    if(s->cooldown) {--s->cooldown;return;}
    s->cooldown=s->stride-1;
    const DemoCheckpoint *p=&demo_checkpoints[index];
    for(unsigned actor=0;actor<3;++actor) {
        if(!(p->mask&(1u<<actor))) continue;
        const gaddr r=CONTROL_RECORDS+512*slots[actor];
        const DemoActorCheckpoint *target=&p->actor[actor];
        if(!target->active || !eligible(r,target->kind,target->damaged)) {++s->skipped;continue;}
        NativeDemoActorCorrection *a=&s->actor[actor];a->kind=target->kind;a->damaged=target->damaged;
        a->duration=actor==1?(t->rate==60?8:7):NATIVE_DEMO_CORRECTION_FRAMES;
        a->frames=a->duration;
        for(unsigned field=0;field<NATIVE_DEMO_CORRECTION_FIELDS;++field) {
            const int32_t expected=field<3?target->position[field]:target->angle[field-3];
            int32_t error=(int32_t)((uint32_t)expected-(uint32_t)value(r,field));
            if(field>=3) {if(error>14400) error-=28800;if(error<-14400) error+=28800;}
            const uint32_t magnitude=error<0?0u-(uint32_t)error:(uint32_t)error;
            if(magnitude>s->maximum_error[actor][field]) s->maximum_error[actor][field]=magnitude;
            a->error[field]=error;a->applied[field]=0;
            if(actor==1) s->missile_start[field]=s->missile_step[field];
        }
        ++s->corrections;
    }
}
