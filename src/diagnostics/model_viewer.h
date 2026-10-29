#ifndef FA18_DIAGNOSTICS_MODEL_VIEWER_H
#define FA18_DIAGNOSTICS_MODEL_VIEWER_H
/* Host-only model viewer (the fa18_model_viewer executable, docs/MODEL_DATA.md).
 * One model descriptor is drawn by the real renderer onto the 3D rows of the draw page cleared to black, with its own zoom and
 * rotation. No scene runs: native_model_viewer_prepare sets the renderer's state directly. */
#include <stdint.h>
#include "world/placement_records.h"
#if defined(FA18_AMIGA)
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
    double pan_x,pan_y; /* view units to the right of and above the straight-ahead point */
    double yaw,pitch,roll; /* degrees about the world axes */
} NativeModelViewerState;
extern NativeModelViewerState native_model_viewer;
enum {NATIVE_MODEL_DESCRIPTORS=134};
/* Parse "INDEX[,DISTANCE[,SHIFT[,YAW,PITCH,ROLL[,PANX,PANY]]]]" (index -1: no model, only the cleared background); returns 0 when malformed. */
int native_model_viewer_parse(const char *text);
/* Blender's viewport navigation (docs/MODEL_DATA.md). A key (SDL keycode and modifiers): numpad 1/3/7 front/right/top, with Ctrl the
 * opposite side; numpad 4/6/8/2 orbit, with Ctrl pan; numpad 9 the opposite side; numpad +/- zoom; Home or numpad . frame the model
 * again; PageUp/PageDown or [ ] change the model; S shifts the scale; , . roll. Returns nonzero when it was a viewer key. */
int native_model_viewer_key(uint32_t key,uint16_t modifiers);
/* Mouse motion in window pixels with the SDL button mask: middle or left button orbits, with Shift pans, with Ctrl zooms.
 * picture_per_pixel converts window pixels to picture pixels, so a pan follows the cursor. */
int native_model_viewer_drag(float dx,float dy,uint32_t buttons,uint16_t modifiers,float picture_per_pixel);
/* The wheel: zoom; with Ctrl pan sideways, with Shift pan up and down. */
int native_model_viewer_wheel(float y,uint16_t modifiers);
/* The window title for the current state. */
void native_model_viewer_title(char *text,unsigned size);
/* The renderer's state without a scene: the flight palette, the viewpoint at the origin looking straight ahead, the player's record. */
struct NativeFrontend;
void native_model_viewer_prepare(struct NativeFrontend *game);
int native_model_viewer_active(void);
void native_model_viewer_clear(void);
/* Turn `record` into the viewer's placement and the view matrix into the rotated one; false when there is nothing to draw. */
int native_model_viewer_begin(PlacementEntry *record,uint16_t *header,NativeModelViewerSaved *saved);
void native_model_viewer_end(const NativeModelViewerSaved *saved);
#endif
#endif
