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
typedef struct { unsigned input;DemoActorCheckpoint actor[3]; } DemoCheckpoint;
#include "flight/demo_checkpoints.h"

static const unsigned slots[3]={0,1,10};
static const unsigned offsets[NATIVE_DEMO_CORRECTION_FIELDS]={20,24,28,102,104,106};
void native_demo_corrections_reset(NativeDemoCorrections *s) {
    if(!s) return;
    const unsigned stride=s->stride;
    memset(s,0,sizeof *s);s->stride=stride;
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
    for(unsigned actor=0;actor<3;++actor) {
        NativeDemoActorCorrection *a=&s->actor[actor];
        if(!a->frames) continue;
        const gaddr r=CONTROL_RECORDS+512*slots[actor];
        if(!eligible(r,a->kind,a->damaged)) {a->frames=0;++s->skipped;continue;}
        int moved=0,rotated=0;
        for(unsigned field=0;field<NATIVE_DEMO_CORRECTION_FIELDS;++field) {
            const int32_t delta=a->step[field]+(a->frames<=a->remainder[field]);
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
        --a->frames;++s->frames;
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
        const gaddr r=CONTROL_RECORDS+512*slots[actor];
        const DemoActorCheckpoint *target=&p->actor[actor];
        if(!target->active || !eligible(r,target->kind,target->damaged)) {++s->skipped;continue;}
        NativeDemoActorCorrection *a=&s->actor[actor];a->kind=target->kind;a->damaged=target->damaged;a->frames=NATIVE_DEMO_CORRECTION_FRAMES;
        for(unsigned field=0;field<NATIVE_DEMO_CORRECTION_FIELDS;++field) {
            const int32_t expected=field<3?target->position[field]:target->angle[field-3];
            int32_t error=(int32_t)((uint32_t)expected-(uint32_t)value(r,field));
            if(field>=3) {if(error>14400) error-=28800;if(error<-14400) error+=28800;}
            const uint32_t magnitude=error<0?0u-(uint32_t)error:(uint32_t)error;
            if(magnitude>s->maximum_error[actor][field]) s->maximum_error[actor][field]=magnitude;
            /* Sixteen bounded increments add up to the measured error exactly.
             * Signed shift plus a 0..15 remainder needs no wide math/divide. */
            a->step[field]=error>>NATIVE_DEMO_CORRECTION_SHIFT;
            a->remainder[field]=(uint8_t)(error-(int32_t)((uint32_t)a->step[field]<<NATIVE_DEMO_CORRECTION_SHIFT));
        }
        ++s->corrections;
    }
}
