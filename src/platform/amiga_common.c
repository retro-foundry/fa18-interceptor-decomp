/* Shared Intuition input and cooperative timer.device pacing. */
#include "platform/amiga.h"
#include "game/image_pointers.h"
#include "platform/amiga_alarm.h"
#include "platform/counter.h"
#include "platform/amiga_os.h"
#include <devices/inputevent.h>
#include <devices/timer.h>
#include <dos/dos.h>
#include <intuition/intuitionbase.h>
#include <proto/dos.h>
#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/timer.h>
#include <string.h>
#include "game/game_image.h"
struct Device *TimerBase;

/* Lockstep with an outside driver (tools/amiberry/amiberry_peer.py): the game's clock is virtual, one 50 Hz tick per
 * count in <dir>/step, and every tick is acknowledged in <dir>/ack once the loop has done its work for it and is
 * waiting again, so the driver can look at the screen of exactly that tick. Real time does not enter the simulation. */
static struct {
    int on;char step[96],ack[96],mem[96],inject[96];
    uint32_t frequency,now,seen,acked,grants,stage,dump_offset,dump_length;
} lockstep;
void native_amiga_clock_lockstep(const char *directory,uint32_t frequency) {
    memset(&lockstep,0,sizeof lockstep);
    {
        size_t length=strlen(directory);if(length>sizeof lockstep.step-8) length=sizeof lockstep.step-8;
        memcpy(lockstep.step,directory,length);memcpy(lockstep.step+length,"/step",6);
        memcpy(lockstep.ack,directory,length);memcpy(lockstep.ack+length,"/ack",5);
        memcpy(lockstep.mem,directory,length);memcpy(lockstep.mem+length,"/mem",5);
        memcpy(lockstep.inject,directory,length);memcpy(lockstep.inject+length,"/inject",8);
    }
    lockstep.frequency=frequency;lockstep.on=1;lockstep.acked=0xffffffffu;
}
uint32_t native_amiga_clock_lockstep_grants(void) {return lockstep.grants;}
uint32_t native_amiga_clock_lockstep_stage(void) {return lockstep.stage;}
static uint32_t lockstep_counter(uint32_t steps) {
    /* a few ticks past the exact tick, so every deadline the pacers derived for it has been reached */
    /* Exact floor(steps*frequency/50), modulo the 32-bit EClock counter.
     * Split both operands so even UINT32_MAX needs no 64-bit runtime helper. */
    const uint32_t fraction=steps%50u;
    return (steps/50u)*lockstep.frequency + fraction*(lockstep.frequency/50u)
        + fraction*(lockstep.frequency%50u)/50u + 16u;
}
/* dos.library directly: the main loop runs under the gameplay allocation lock, and C stdio allocates. */
static int lockstep_read(const char *path,uint32_t *value,uint32_t *grants,uint32_t *stage,uint32_t *offset,uint32_t *length) {
    char text[80];BPTR file=Open((CONST_STRPTR)path,MODE_OLDFILE);LONG got,i=0;uint32_t number[5]={0,0,0,0,0};unsigned field;
    if(!file) return 0;
    got=Read(file,text,sizeof text-1);Close(file);
    if(got<=0) return 0;
    for(field=0;field<5;++field) {
        while(i<got && text[i]==' ') ++i;
        while(i<got && text[i]>='0' && text[i]<='9') number[field]=number[field]*10+(uint32_t)(text[i++]-'0');
    }
    *value=number[0];*grants=number[1];*stage=number[2];*offset=number[3];*length=number[4];return 1;
}
static const char *lockstep_screen="rtg";
void native_amiga_clock_lockstep_screen(const char *name) {lockstep_screen=name;}
static void lockstep_write(const char *path,uint32_t value) {
    char text[48];unsigned length=0,digits=0;uint32_t rest=value;char reverse[11];
    do {reverse[digits++]=(char)('0'+rest%10);rest/=10;} while(rest);
    while(digits) text[length++]=reverse[--digits];
    text[length++]=' ';
    for(const char *c=lockstep_screen;*c && length<sizeof text-2;++c) text[length++]=*c;
    text[length++]='\n';
    BPTR file=Open((CONST_STRPTR)path,MODE_NEWFILE);
    if(file) {Write(file,text,length);Close(file);}
}
/* The range of the game image the driver asked for with this step (decimal offset and length after the stage),
 * written to <dir>/mem before the acknowledgement so the driver can compare memory with the original's. */
static void lockstep_dump(void) {
    if(!lockstep.dump_length || lockstep.dump_offset>0x80000u || lockstep.dump_length>0x80000u-lockstep.dump_offset) return;
    BPTR file=Open((CONST_STRPTR)lockstep.mem,MODE_NEWFILE);
    if(file) {
        /* pointer words in the original's numbering: the driver compares with its memory */
        uint8_t *copy=AllocVec(lockstep.dump_length,MEMF_ANY);
        if(copy) {
            memcpy(copy,(uint8_t *)&native_game_image+lockstep.dump_offset,lockstep.dump_length);
            native_image_pointers_to_original(copy,lockstep.dump_offset,lockstep.dump_length);
            Write(file,copy,(LONG)lockstep.dump_length);FreeVec(copy);
        }
        Close(file);
    }
}
/* Bytes of the original's memory the driver sends with a step ("OFFSET HEXBYTES" lines, offsets from $C00000): state
 * that follows its real timing, which the virtual clock cannot reproduce. */
uint8_t native_lockstep_pages[64000];int native_lockstep_pages_pending;
uint16_t native_lockstep_palette[32];int native_lockstep_palette_pending;int native_lockstep_hold;
static void lockstep_inject(void) {
    static char small[131072+64];
    char *text=small;LONG capacity=(LONG)sizeof small-1;
    BPTR file=Open((CONST_STRPTR)lockstep.inject,MODE_OLDFILE);LONG got,i=0;
    if(!file) return;
    {   /* a whole-image transplant is over a megabyte of hex: take a buffer that size for this one read */
        LONG size;Seek(file,0,OFFSET_END);size=Seek(file,0,OFFSET_BEGINNING);
        if(size>capacity) {char *big=AllocVec((ULONG)size+64,MEMF_ANY);if(big) {text=big;capacity=size;}}
    }
    got=Read(file,text,capacity);Close(file);
    while(i<got) {
        uint32_t offset=0;
        while(i<got && text[i]!=' ' && text[i]!='\n') {
            const char c=text[i++];offset=offset*16+(uint32_t)(c<='9'?c-'0':(c|32)-'a'+10);
        }
        if(i<got && text[i]==' ') ++i;
        if(offset==0xffffffdu) {   /* the first frames are over: the picture follows the updates again */
            native_lockstep_hold=0;
            while(i<got && text[i]!='\n') ++i;
            if(i<got) ++i;
            continue;
        }
        if(offset==0xffffffeu) {   /* the original's colour registers */
            unsigned at=0;
            while(i+3<got && text[i]!='\n' && at<32) {
                uint16_t value=0;
                for(unsigned d=0;d<4;++d) {const char c=text[i++];value=(uint16_t)(value*16+(c<='9'?c-'0':(c|32)-'a'+10));}
                native_lockstep_palette[at++]=value;
            }
            native_lockstep_palette_pending=1;
            while(i<got && text[i]!='\n') ++i;
            if(i<got) ++i;
            continue;
        }
        if(offset==0xfffffffu) {   /* the original's two bitmap pages, planar: 8 planes of 8000 bytes */
            unsigned at=0;
            while(i+1<got && text[i]!='\n' && at<sizeof native_lockstep_pages) {
                const char a=text[i],b=text[i+1];
                native_lockstep_pages[at++]=(uint8_t)((a<='9'?a-'0':(a|32)-'a'+10)*16+(b<='9'?b-'0':(b|32)-'a'+10));
                i+=2;
            }
            native_lockstep_pages_pending=1;
            while(i<got && text[i]!='\n') ++i;
            if(i<got) ++i;
            continue;
        }
        const uint32_t start=offset;
        while(i+1<got && text[i]!='\n') {
            const char a=text[i],b=text[i+1];
            const unsigned value=(unsigned)((a<='9'?a-'0':(a|32)-'a'+10)*16+(b<='9'?b-'0':(b|32)-'a'+10));
            if(offset<0x80000u) ((uint8_t *)&native_game_image)[offset++]=(uint8_t)value;
            i+=2;
        }
        if(offset>start) native_image_pointers_from_original(start,offset-start);
        while(i<got && text[i]!='\n') ++i;
        if(i<got) ++i;
    }
    if(text!=small) FreeVec(text);
}
static uint32_t lockstep_wait(NativeAmigaClock *c,uint32_t signals) {
    for(;;) {
        uint32_t steps,grants,stage,offset,length;
        if(lockstep.acked!=lockstep.seen) {lockstep_dump();lockstep_write(lockstep.ack,lockstep.seen);lockstep.acked=lockstep.seen;}
        if(lockstep_read(lockstep.step,&steps,&grants,&stage,&offset,&length) && steps!=lockstep.seen) {
            lockstep_inject();lockstep.dump_offset=offset;lockstep.dump_length=length;lockstep.seen=steps;lockstep.grants=grants;lockstep.stage=stage;lockstep.now=lockstep_counter(steps);return 0;
        }
        const uint32_t timer_signal=1UL<<c->port->mp_SigBit;
        SetSignal(0,timer_signal);
        c->request->tr_node.io_Command=TR_ADDREQUEST;
        c->request->tr_time.tv_secs=0;c->request->tr_time.tv_micro=c->frequency/100u;
        SendIO((struct IORequest *)c->request);
        const uint32_t received=Wait(timer_signal|signals|SIGBREAKF_CTRL_C);
        if(!CheckIO((struct IORequest *)c->request)) AbortIO((struct IORequest *)c->request);
        WaitIO((struct IORequest *)c->request);
        if(received&(signals|SIGBREAKF_CTRL_C)) return received&(signals|SIGBREAKF_CTRL_C);
    }
}
int native_amiga_video_events(NativeAmigaVideo *v,NativeFrontend *game) {
    struct IntuiMessage *message;int running=1;
    while((message=(struct IntuiMessage *)GetMsg(v->window->UserPort))) {
        const ULONG kind=message->Class;const UWORD code=message->Code,qualifier=message->Qualifier;
        const WORD x=message->MouseX,y=message->MouseY;ReplyMsg((struct Message *)message);
        if(kind==IDCMP_CLOSEWINDOW) running=0;
        else if(kind==IDCMP_RAWKEY) {
            const unsigned raw=code&0x7f;const int down=(code&0x80)==0;
            if(down && raw==0x33 && (qualifier&IEQUALIFIER_CONTROL)) {running=0;continue;}
            if(qualifier&IEQUALIFIER_REPEAT) continue;
            if(raw==0x60 || raw==0x61) native_frontend_event(game,raw==0x60?304:303,down);
            else native_frontend_raw_event(game,(uint8_t)raw,down);
        } else if(kind==IDCMP_MOUSEMOVE) native_frontend_mouse(game,x,y);
        else if(kind==IDCMP_MOUSEBUTTONS) {
            if(code==SELECTDOWN || code==SELECTUP) native_frontend_button(game,0,code==SELECTDOWN);
            if(code==MENUDOWN || code==MENUUP) native_frontend_button(game,1,code==MENUDOWN);
        }
    }
    return running;
}
int native_amiga_clock_open(NativeAmigaClock *c) {
    c->port=CreateMsgPort();if(!c->port) return 0;
    c->request=(struct timerequest *)CreateIORequest(c->port,sizeof *c->request);
    if(!c->request || OpenDevice(TIMERNAME,UNIT_ECLOCK,(struct IORequest *)c->request,0)) return 0;
    c->opened=1;TimerBase=c->request->tr_node.io_Device;
    struct EClockVal stamp;c->frequency=ReadEClock(&stamp);
    if(c->frequency) c->us_per_tick_q12=(UINT32_C(1000000)<<12)/c->frequency;
    return c->frequency!=0;
}
NativeCounter native_amiga_clock_now(void) {
    if(lockstep.on) return lockstep.now;
    struct EClockVal stamp;ReadEClock(&stamp);
    return stamp.ev_lo;
}
uint32_t native_amiga_clock_wait(NativeAmigaClock *c,uint32_t ticks,uint32_t signals) {
    if(lockstep.on) return lockstep_wait(c,signals);
    if(!ticks) return 0;
    const uint32_t timer_signal=1UL<<c->port->mp_SigBit;
    /* WaitIO reaps the previous reply, but a completed request can leave its
     * port signal set. Clear only our idle port before arming the next timer. */
    SetSignal(0,timer_signal);
    c->request->tr_node.io_Command=TR_ADDREQUEST;
    /* UNIT_ECLOCK uses the timeval's two longs as EClock high/low words.
     * No microsecond conversion or division in this interrupt-driven wait. */
    c->request->tr_time.tv_secs=0;c->request->tr_time.tv_micro=ticks;
    SendIO((struct IORequest *)c->request);
    const uint32_t received=Wait(timer_signal|signals|SIGBREAKF_CTRL_C);
    if(!CheckIO((struct IORequest *)c->request)) AbortIO((struct IORequest *)c->request);
    WaitIO((struct IORequest *)c->request);
    return received&(signals|SIGBREAKF_CTRL_C);
}
void native_amiga_clock_close(NativeAmigaClock *c) {
    if(c->opened) CloseDevice((struct IORequest *)c->request);
    if(c->request) DeleteIORequest((struct IORequest *)c->request);
    if(c->port) DeleteMsgPort(c->port);memset(c,0,sizeof *c);TimerBase=NULL;
}

/* timer.device UNIT_WAITECLOCK uses an absolute EClock high/low pair.
 * CheckIO hides the interrupt completion protocol; WaitIO reaps every reply
 * before the request is reused. The separate port never consumes Paula I/O. */
int native_amiga_alarm_open(NativeAmigaAlarm *a) {
    a->port=CreateMsgPort();if(!a->port)return 0;
    a->request=(struct timerequest *)CreateIORequest(a->port,sizeof *a->request);
    if(!a->request || OpenDevice(TIMERNAME,UNIT_WAITECLOCK,(struct IORequest *)a->request,0))return 0;
    a->opened=1;return 1;
}
static void alarm_reap(NativeAmigaAlarm *a) {
    if(!a->armed)return;
    if(!CheckIO((struct IORequest *)a->request))AbortIO((struct IORequest *)a->request);
    WaitIO((struct IORequest *)a->request);a->armed=0;
}
void native_amiga_alarm_arm(NativeAmigaAlarm *a,NativeCounter deadline) {
    if(lockstep.on)return; /* the virtual clock owns every deadline */
    struct EClockVal stamp;alarm_reap(a);ReadEClock(&stamp);
    /* Signed low-word deadlines are bounded to less than half a wrap, as in
     * the main pacer. Overdue audio debt stays immediately ready. */
    if(native_counter_reached(stamp.ev_lo,deadline))return;
    SetSignal(0,1UL<<a->port->mp_SigBit);
    a->request->tr_node.io_Command=TR_ADDREQUEST;
    a->request->tr_time.tv_secs=stamp.ev_hi+(deadline<stamp.ev_lo);
    a->request->tr_time.tv_micro=deadline;
    SendIO((struct IORequest *)a->request);a->armed=1;
}
int native_amiga_alarm_ready(NativeAmigaAlarm *a) {
    if(lockstep.on)return 1;
    if(!a->armed)return 1;
    /* SendIO clears IOF_QUICK and this dedicated port receives only the
     * timer request's reply. An empty message list therefore needs no Exec
     * call at a raster checkpoint. CheckIO and WaitIO still own completion
     * and removal when a reply appears. Read the interrupt-owned link once. */
    const volatile struct List *replies=&a->port->mp_MsgList;
    if(replies->lh_Head==(const struct Node *)&a->port->mp_MsgList.lh_Tail)return 0;
    if(!CheckIO((struct IORequest *)a->request))return 0;
    WaitIO((struct IORequest *)a->request);a->armed=0;return 1;
}
void native_amiga_alarm_close(NativeAmigaAlarm *a) {
    alarm_reap(a);
    if(a->opened)CloseDevice((struct IORequest *)a->request);
    if(a->request)DeleteIORequest((struct IORequest *)a->request);
    if(a->port)DeleteMsgPort(a->port);memset(a,0,sizeof *a);
}
