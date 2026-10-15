/* Shared Intuition input and cooperative timer.device pacing. */
#include "platform/amiga.h"
#include "platform/counter.h"
#include "platform/amiga_os.h"
#include <devices/inputevent.h>
#include <devices/timer.h>
#include <dos/dos.h>
#include <intuition/intuitionbase.h>
#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/timer.h>
#include <string.h>
struct Device *TimerBase;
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
    struct EClockVal stamp;ReadEClock(&stamp);
    return stamp.ev_lo;
}
uint32_t native_amiga_clock_wait(NativeAmigaClock *c,uint32_t ticks,uint32_t signals) {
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
