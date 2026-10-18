#include "platform/cooperative.h"
static void (*callback)(void *);
static void *callback_context;
static int geometry_stable;
static int nonrendering;
void native_cooperative_set(void (*service)(void *),void *context) {
    callback=service;callback_context=context;geometry_stable=nonrendering=!service;
}
void native_cooperative_set_geometry_stable(void (*service)(void *),void *context) {
    callback=service;callback_context=context;geometry_stable=1;nonrendering=!service;
}
void native_cooperative_set_nonrendering(void (*service)(void *),void *context) {
    callback=service;callback_context=context;geometry_stable=nonrendering=1;
}
int native_cooperative_nonrendering(void) {return !callback || nonrendering;}
int native_cooperative_geometry_stable(void) {return !callback || geometry_stable;}
void native_cooperative_service(void) {if(callback) callback(callback_context);}
