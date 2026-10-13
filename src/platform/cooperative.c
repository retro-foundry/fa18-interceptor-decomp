#include "platform/cooperative.h"
static void (*callback)(void *);
static void *callback_context;
void native_cooperative_set(void (*service)(void *),void *context) {
    callback=service;callback_context=context;
}
void native_cooperative_service(void) {if(callback) callback(callback_context);}
