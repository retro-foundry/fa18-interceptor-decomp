#ifndef FA18_COOPERATIVE_H
#define FA18_COOPERATIVE_H
/* Optional hardware service at bounded work boundaries. No task, allocation
 * or frontend copy; desktop/browser retain their existing audio owners. */
void native_cooperative_set(void (*service)(void *),void *context);
/* Raster service which neither changes canvas geometry/dimensions nor
 * replaces this registration. Audio voice state and pixel writes are allowed.
 * Unknown services retain the ordinary scan, including mutable scratch. */
void native_cooperative_set_geometry_stable(void (*service)(void *),void *context);
int native_cooperative_geometry_stable(void);
/* Service that neither observes nor writes render pixel/material buffers,
 * changes canvas geometry/dimensions or storage binding, nor replaces this
 * registration. Reading shared source state and updating audio are allowed.
 * Unlike geometry_stable, this permits a scene-owned deferred material pass. */
void native_cooperative_set_nonrendering(void (*service)(void *),void *context);
#ifdef FA18_AMIGA
struct Node;
/* The dedicated timer port has no other message owner. An armed request
 * with an empty reply list can skip the task-context service call. */
void native_cooperative_set_nonrendering_timer(void (*service)(void *),void *context,
    const int *armed,struct Node *const volatile *head,const struct Node *tail);
#endif
int native_cooperative_nonrendering(void);
void native_cooperative_service(void);
#ifdef FA18_AMIGA
#define native_cooperative_poll() native_cooperative_service()
#else
#define native_cooperative_poll() ((void)0)
#endif
#endif
