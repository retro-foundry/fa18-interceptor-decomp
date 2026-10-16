/* Task-owned timer notification for cooperative PAL audio checkpoints.
 * Open the main EClock first; close this alarm before closing that clock. */
#ifndef FA18_AMIGA_ALARM_H
#define FA18_AMIGA_ALARM_H
#include "platform/amiga.h"
typedef struct {
    struct MsgPort *port;
    struct timerequest *request;
    int opened,armed;
} NativeAmigaAlarm;
int native_amiga_alarm_open(NativeAmigaAlarm *alarm);
void native_amiga_alarm_arm(NativeAmigaAlarm *alarm,NativeCounter deadline);
int native_amiga_alarm_ready(NativeAmigaAlarm *alarm);
void native_amiga_alarm_close(NativeAmigaAlarm *alarm);
#endif
