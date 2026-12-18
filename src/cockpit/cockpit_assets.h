#ifndef FA18_NATIVE_COCKPIT_ASSETS_H
#define FA18_NATIVE_COCKPIT_ASSETS_H
#include "assets/ofs.h"
#include "game/memory.h"
int native_cockpit_load(const AmigaOfs *disk,char *error,size_t capacity);
/* Original pix/inst5 BMHD xAspect/yAspect, already loaded at startup. */
int native_cockpit_pixel_aspect(unsigned *x,unsigned *y);
/* C16982 caches the loaded planes and creates C16AD4's four-plane union. */
void native_cockpit_prepare(uint8_t *workspace,uint8_t *mask);
/* Four-plane ILBM indices (0..15), cached at load time for indexed copies. */
int native_cockpit_indexed_image(const uint8_t *const sources[4],const uint8_t **pixels,
    unsigned *stride,unsigned *offset,unsigned *bytes);
/* Immutable frame image and its C16AD4 four-plane union mask. */
enum { NATIVE_FRAME_WIDTH=288,NATIVE_FRAME_HEIGHT=12 };
typedef struct {uint16_t left,right;} NativeFrameRun;
int native_cockpit_indexed_panel(const uint8_t *const sources[4],const uint8_t *mask,const uint8_t **pixels,
    const NativeFrameRun **runs,unsigned *stride,unsigned *offset,unsigned *bytes);
enum { NATIVE_PANEL_WIDTH=320,NATIVE_PANEL_HEIGHT=55 };
typedef struct {
    uint16_t left[NATIVE_PANEL_HEIGHT],right[NATIVE_PANEL_HEIGHT];
    uint8_t background;
} NativePanelOutline;
/* Startup-only derived silhouette from the loaded inst5.
 * Original bitmap, planes and mask remain unchanged. */
void native_cockpit_outline(NativePanelOutline *outline);
#endif
