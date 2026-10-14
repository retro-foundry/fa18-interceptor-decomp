#ifndef FA18_NATIVE_CONTROL_EFFECTS_H
#define FA18_NATIVE_CONTROL_EFFECTS_H
/* C1518C's connected launch, motion and rendering tree. */
void native_control_effects(void);
#ifndef FA18_AMIGA
/* Read-only desktop qualification at the actual C1518C owner boundaries. */
void native_control_effects_observer(void (*observe)(void *,int),void *context);
#endif
#endif
