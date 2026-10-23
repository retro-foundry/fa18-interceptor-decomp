/* Complete original game-side timer/readout owners and setup bounds table.
 * Clock acquisition remains the original child, including its polling loop. */
#include "game/main_loop_timers.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include <stdlib.h>
#include "game/game_image.h"
#define SAMPLE_SECONDS 0xc45af2u
#define SAMPLE_FRACTION 0xc45af6u
#define POLL_SECONDS 0xc45afau
#define POLL_FRACTION 0xc45afeu
#define PREVIOUS_SECONDS 0xc45b02u
#define PREVIOUS_FRACTION 0xc45b06u
#define ELAPSED_SAMPLE 0xc45b0au
#define PARTIAL_TOTAL 0xc45b0eu
#define ELAPSED_TOTAL 0xc45b10u
#define NOTIFIED_TOTAL 0xc45b14u
#define TIMER_FLAGS 0xc458ceu
static MainTimerBounds consume(const MainTimerHooks *h,enum MainTimerChild child,MainTimerBounds bounds) {
    if(h && h->consume) return h->consume(h->context,child,bounds);
    abort();
}
static void child(const MainTimerHooks *h,enum MainTimerChild c) { consume(h,c,(MainTimerBounds){0}); }
static void byte(const MainTimerHooks *h,uint8_t *a,uint8_t v) { *a = v;  }
static void word(const MainTimerHooks *h,uint8_t *a,uint16_t v) { *(GameWord *)a = v;  }
static void longword(const MainTimerHooks *h,uint8_t *a,uint32_t v) { *(GameLong *)a = v;  }
static int test_byte(const MainTimerHooks *h,const uint8_t *a) { return *a!=0; }
/* A 20-byte setup bounds record: a box, then the six corner offsets the pass fills in. */
typedef struct GAME_PACKED { int16_t x0, y0, x1, y1; int16_t points[6]; } SetupBounds;
GAME_RECORD_SIZE(SetupBounds, 20);
static int16_t corner(int16_t width,int16_t height,int16_t x,int16_t y) {
    return (int16_t)(((int32_t)width*x+(int32_t)height*y)>>8);
}
void prepare_setup_bounds(const MainTimerHooks *h) {
    uint8_t *const table=((uint8_t *)&native_game_image.page.c4.vars.at_C44880);
    const uint8_t *cursor=table;
    SetupBounds *record; MainTimerBounds scaled; int16_t offset,width,height,points[6]; unsigned i;

    for(;;) {
        offset=*(const GameWord *)cursor; cursor+=2;
        if(offset<0) return;
        record=(SetupBounds *)(table+(int32_t)offset);
        for(;;) {

            if(record->x0==-1) break;
            width=(int16_t)(((uint16_t)record->x1)-((uint16_t)record->x0)); height=(int16_t)(((uint16_t)record->y1)-((uint16_t)record->y0));
             scaled=consume(h,MT_SCALE_BOUNDS,(MainTimerBounds){width,height});
            width=scaled.width; height=scaled.height;
            points[0]=corner(width,height,-88,241); points[1]=corner(width,height,-241,-88);
            points[2]=corner(width,height,-88,-241); points[3]=corner(width,height,241,-88);
            points[4]=(int16_t)(0u-(uint16_t)points[0]); points[5]=(int16_t)(0u-(uint16_t)points[1]);
            points[0]=(int16_t)(points[0]+record->x0); points[1]=(int16_t)(points[1]+record->y0);
            points[2]=(int16_t)(points[2]+record->x0); points[3]=(int16_t)(points[3]+record->y0);
            points[4]=(int16_t)(points[4]+record->x1); points[5]=(int16_t)(points[5]+record->y1);

            for(i=0;i<6;++i) record->points[i] = points[i];
            ++record;
        }
    }
}
static uint32_t elapsed(const MainTimerHooks *h, uint32_t seconds, Shape_l0 *fraction) {
    uint32_t delta=seconds; int32_t quotient; uint32_t remainder;
    delta-=native_game_image.page.c4.vars.readout_sample;
    delta=0u-delta;
    delta=(uint16_t)delta*1000u;
    remainder=native_game_image.page.c4.vars.u5AF6.sample_fraction;
    remainder-=fraction->l0;
    quotient=(int32_t)remainder/1000;
    /* DIVS overflow preserves the dividend before EXT.L of its low word. */
    if(quotient>=-32768 && quotient<=32767) remainder=(uint16_t)quotient;
    quotient=(int16_t)remainder;
    delta+=(uint32_t)quotient;  return delta;
}
void begin_main_loop_timers(const MainTimerHooks *h) {
    uint32_t previous,delta,old,total,current; uint16_t flags,partial; uint8_t count,level;
    child(h,MT_SAMPLE_BEGIN); previous=native_game_image.page.c4.vars.previous_seconds;
    if((int32_t)previous>=0) {
        flags=native_game_image.page.c4.vars.message_state;
        if(flags&0x100) {
            native_game_image.page.c4.vars.message_state = (uint16_t)(flags&0xfebf);
            longword(h,((uint8_t *)&native_game_image.page.c4.vars.elapsed_total),0); longword(h,((uint8_t *)&native_game_image.page.c4.vars.notified_total),0); return;
        }
        delta=elapsed(h, previous, ((Shape_l0 *)((uint8_t *)&native_game_image.page.c4.vars.previous_fraction)));
        old=native_game_image.page.c4.vars.elapsed_total; native_game_image.page.c4.vars.elapsed_total = old+delta;
        partial=native_game_image.page.c4.vars.partial_total; native_game_image.page.c4.vars.partial_total = (uint16_t)(partial+delta);
        partial=native_game_image.page.c4.vars.partial_total;
        if((int16_t)partial>=125) word(h,((uint8_t *)&native_game_image.page.c4.vars.partial_total),0);
        total=native_game_image.page.c4.vars.elapsed_total;
        total-=native_game_image.page.c4.vars.notified_total;

        if((int32_t)total>=10000) {
            flags=native_game_image.page.c4.vars.message_state; native_game_image.page.c4.vars.message_state = (uint16_t)(flags|0x40);
            old=native_game_image.page.c4.vars.notified_total; native_game_image.page.c4.vars.notified_total = old+total;
        }
    }
    current=native_game_image.page.c4.vars.readout_sample;
    if(current!=native_game_image.page.c4.vars.previous_seconds) {
        longword(h,((uint8_t *)&native_game_image.page.c4.vars.previous_seconds),current);
        count=native_game_image.page.c4.vars.zoom_readout_flags; native_game_image.page.c4.vars.zoom_readout_flags = (uint8_t)(count-1);

        if(test_byte(h,((uint8_t *)&native_game_image.page.c4.vars.command_gear_message))) {
            count=native_game_image.page.c4.vars.command_gear_message; native_game_image.page.c4.vars.command_gear_message = count&0x7f;
            count=native_game_image.page.c4.vars.command_gear_message; native_game_image.page.c4.vars.command_gear_message = (uint8_t)(count-1);
            if((int8_t)(count-1)<0) byte(h,((uint8_t *)&native_game_image.page.c4.vars.command_gear_message),0);
        }
         child(h,MT_COUNT_FIRST);
         child(h,MT_COUNT_SECOND);
         child(h,MT_COUNT_THIRD);
        level=native_game_image.page.c4.vars.player_flags_e;
        if(test_byte(h,((uint8_t *)&native_game_image.page.c4.vars.magnitude_alert_latch))) {
             level=(uint8_t)(level+1);
            if((int8_t)level>15) { level=15;  }
        } else {
             if((int8_t)level<0) goto save_fraction;
             level=(uint8_t)(level-1);
        }
        byte(h,((uint8_t *)&native_game_image.page.c4.vars.player_flags_e),level);
    }
save_fraction:
    longword(h,((uint8_t *)((uint8_t *)&native_game_image.page.c4.vars.previous_fraction)),native_game_image.page.c4.vars.u5AF6.sample_fraction);
}
int poll_main_loop_timers(const MainTimerHooks *h) {
    uint32_t previous,delta; uint16_t divisor,partial; uint8_t index;
    child(h,MT_SAMPLE_POLL); previous=native_game_image.page.c4.vars.readout_source_valid;
    if((int32_t)previous<0) return 1;
    delta=elapsed(h, previous, ((Shape_l0 *)((uint8_t *)&native_game_image.page.c4.vars.poll_fraction))); longword(h,((uint8_t *)&native_game_image.page.c4.vars.readout_divisor),delta);
    if((int32_t)delta>32767) return 1;
    divisor=native_game_image.page.c4.vars.u58DA.stream_skip;
    divisor=(uint16_t)((divisor&7)+1);
    /* DIVU overflow leaves the dividend unchanged. */
    if(delta/divisor<=65535) delta=delta/divisor;
     index=native_game_image.page.c4.vars.visit_clock_01;

    partial=native_game_image.page.c2.vars.month_names_226[(int8_t)index];
    return (int16_t)delta>=(int16_t)partial;
}
void sample_main_loop_readout(const MainTimerHooks *h) {
    uint32_t divisor,result,quotient; int16_t value;

    if(((int32_t)native_game_image.page.c4.vars.readout_source_valid)>=0) {
        divisor=native_game_image.page.c4.vars.readout_divisor;
        if((int32_t)divisor>32767) {
            result=9999;
            word(h,((uint8_t *)&native_game_image.page.c4.vars.readout_value),(uint16_t)result); goto latch;
        }
        else {
            result=800000;
            /* A zero divisor is an original exception boundary. The adapter
             * raises it; portable arithmetic must not invent a result. */
            if(!(uint16_t)divisor) {
                if(!h || !h->divide_zero) abort();
                result=h->divide_zero(h->context);
            } else {
                quotient=result/(uint16_t)divisor;
                if(quotient<=65535) result=((result%(uint16_t)divisor)<<16)|(uint16_t)quotient;

            }
        }
        value=(int16_t)result;
        if(value<((int16_t)native_game_image.page.c4.vars.readout_minimum)) word(h,((uint8_t *)&native_game_image.page.c4.vars.readout_minimum),(uint16_t)value);

        if(value>((int16_t)native_game_image.page.c4.vars.readout_maximum)) word(h,((uint8_t *)&native_game_image.page.c4.vars.readout_maximum),(uint16_t)value);
        word(h,((uint8_t *)&native_game_image.page.c4.vars.readout_value),(uint16_t)value);
    }
latch:
    longword(h,((uint8_t *)&native_game_image.page.c4.vars.readout_source_valid),native_game_image.page.c4.vars.readout_sample); longword(h,((uint8_t *)((uint8_t *)&native_game_image.page.c4.vars.poll_fraction)),native_game_image.page.c4.vars.u5AF6.sample_fraction);
}
