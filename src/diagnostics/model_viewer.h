#ifndef FA18_DIAGNOSTICS_MODEL_VIEWER_H
#define FA18_DIAGNOSTICS_MODEL_VIEWER_H
/* Host-only model viewer (fa18_native --model-viewer, docs/MODEL_DATA.md).
 * One model descriptor is drawn by the real renderer after everything else of a scene frame, onto the 3D rows of the draw
 * page cleared to black, with its own zoom and rotation. The scene is only the host for the renderer's state; its own
 * models are still drawn first, so the game state does not change, and are then wiped. */
#include <stdint.h>
#include "world/placement_records.h"
#if defined(FA18_AMIGA_RTG040)
typedef struct NativeModelViewerSaved {int unused;} NativeModelViewerSaved;
static inline int native_model_viewer_active(void) {return 0;}
static inline void native_model_viewer_clear(void) {}
static inline int native_model_viewer_begin(PlacementEntry *record,uint16_t *header,NativeModelViewerSaved *saved) {(void)record;(void)header;(void)saved;return 0;}
static inline void native_model_viewer_end(const NativeModelViewerSaved *saved) {(void)saved;}
#else
#include "game/records.h"
typedef struct NativeModelViewerSaved {Matrix3 matrix; int zoom_scale; int alternate_list;} NativeModelViewerSaved;
typedef struct NativeModelViewerState {
    int active;
    int index;          /* model descriptor, -1 for none */
    int shift;          /* the placement's bound shift: the scale of the model's units */
    int distance;       /* view units straight ahead of the camera */
    double yaw,pitch,roll; /* degrees about the world axes */
} NativeModelViewerState;
extern NativeModelViewerState native_model_viewer;
enum {NATIVE_MODEL_DESCRIPTORS=134};
/* Parse "INDEX[,DISTANCE[,SHIFT[,YAW,PITCH,ROLL]]]" (index -1: no model, only the cleared background); returns 0 when malformed. */
int native_model_viewer_parse(const char *text);
/* A key (SDL keycode): arrows turn, PageUp/PageDown or [ ] change the model, +/- zoom, S shifts the scale, R resets; returns
 * nonzero when it was a viewer key. */
int native_model_viewer_key(uint32_t key);
/* The window title for the current state. */
void native_model_viewer_title(char *text,unsigned size);
int native_model_viewer_active(void);
void native_model_viewer_clear(void);
/* Turn `record` into the viewer's placement and the view matrix into the rotated one; false when there is nothing to draw. */
int native_model_viewer_begin(PlacementEntry *record,uint16_t *header,NativeModelViewerSaved *saved);
void native_model_viewer_end(const NativeModelViewerSaved *saved);
#endif
#endif
