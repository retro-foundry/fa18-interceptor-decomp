#include "platform/cooperative.h"
static void (*callback)(void *);
static void *callback_context;
static int geometry_stable=1;
static int nonrendering=1;
#ifdef FA18_AMIGA
static const int *timer_armed;
static struct Node *const volatile *timer_head;
static const struct Node *timer_tail;
#define CLEAR_TIMER_GATE() (timer_head=0)
#else
#define CLEAR_TIMER_GATE() ((void)0)
#endif
void native_cooperative_set(void (*service)(void *),void *context) {
    CLEAR_TIMER_GATE();
    callback=service;callback_context=context;geometry_stable=nonrendering=!service;
}
void native_cooperative_set_geometry_stable(void (*service)(void *),void *context) {
    CLEAR_TIMER_GATE();
    callback=service;callback_context=context;geometry_stable=1;nonrendering=!service;
}
void native_cooperative_set_nonrendering(void (*service)(void *),void *context) {
    CLEAR_TIMER_GATE();
    callback=service;callback_context=context;geometry_stable=nonrendering=1;
}
#ifdef FA18_AMIGA
void native_cooperative_set_nonrendering_timer(void (*service)(void *),void *context,
    const int *armed,struct Node *const volatile *head,const struct Node *tail) {
    native_cooperative_set_nonrendering(service,context);
    timer_armed=armed;timer_head=head;timer_tail=tail;
}
#endif
int native_cooperative_nonrendering(void) {return nonrendering;}
int native_cooperative_geometry_stable(void) {return geometry_stable;}
void native_cooperative_service(void) {
    if(!callback)return;
#ifdef FA18_AMIGA
    if(timer_head && *timer_armed && *timer_head==timer_tail)return;
#endif
    callback(callback_context);
}
