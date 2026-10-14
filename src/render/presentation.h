#ifndef FA18_NATIVE_PRESENTATION_H
#define FA18_NATIVE_PRESENTATION_H
#include "game/frontend.h"
#include "render/display.h"
#include "cockpit/text.h"
#ifndef FA18_AMIGA

/* Four complete, upfront storage owners, including plane pages and scratch.
 * The original renderer writes gameplay state as well as pixels. Reusing it
 * requires a separate storage owner, not temporarily editing the live pose. */
struct NativePresentation {
    NativeFrontend snapshots[2],work,hud_source;
    NativeFrontend *previous,*current;
    uint16_t retained[2];
    uint16_t hud_retained;
    unsigned captures,draws;
    unsigned resets;
    /* Widescreen still needs isolated snapshots when pose blending is off. */
    int interpolation_enabled;
    int reset_pending;
    int hud_valid;
    uint64_t previous_us,current_us;
    uint16_t pending_spawn_mask,spawn_mask;
    uint16_t demo_pose_mask;
    /* C32CEE glyph footprints on each original page, reserved upfront.
     * Colours remain owned by the live bitmap, including typing/erasure. */
    uint8_t text_mask[2][40*200];
    NativeTextCoverage hud_text;
};
void native_presentation_init(NativePresentation *p);
void native_presentation_capture(NativePresentation *p,const NativeFrontend *game);
/* Original initialization has finished. The next capture owns its new lifetime;
 * presentation must reach that endpoint before exposing it. */
void native_presentation_spawn(NativePresentation *p,uint32_t record);
/* Observe C330FE's actual seven-row glyph, including all-plane erasure;
 * never advance message state. */
void native_presentation_text(NativePresentation *p,uint32_t planes,uint32_t offset,
    uint32_t glyph,unsigned shift,int erase);
/* Before C32CEE types new text, discard retained bottom glyph bits that the
 * live scene/HUD overwrote since the captured pre-draw bitmap. */
void native_presentation_redrawn(NativePresentation *p,const NativeFrontend *game);
/* A new screen must not reuse another flight's held scene or glyph history. */
void native_presentation_new_screen(NativePresentation *p);
void native_presentation_text_overlay(const NativePresentation *p,const NativeFrontend *game,
    uint8_t *indices,unsigned width,int left,unsigned top);
/* Time uses the fixed simulation clock, including its sub-step fraction.
 * A work-copy result is valid only until the next presentation/tile draw. */
const NativeFrontend *native_presentation_draw(NativePresentation *p,NativeFrontend *game,uint64_t time_us);
/* Extended presentation of a source-held flight scene. Original output still
 * uses the retained bitmap; this draw never advances its pose or message. */
const NativeFrontend *native_presentation_held(NativePresentation *p,NativeFrontend *game);
/* Shares the interpolated pose, but omits instruments and keeps writes isolated. */
const NativeFrontend *native_presentation_tile(NativePresentation *p,NativeFrontend *game,uint64_t time_us,int offset);
const NativeFrontend *native_presentation_world_tile(NativePresentation *p,NativeFrontend *game,uint64_t time_us,int x,int y,const NativePixelRegion *region);
struct NativeWidescreen;
const NativeFrontend *native_presentation_terrain(NativePresentation *p,NativeFrontend *game,uint64_t time_us,struct NativeWidescreen *wide);
const NativeFrontend *native_presentation_canvas(NativePresentation *p,NativeFrontend *game,uint64_t time_us,struct NativeWidescreen *wide);
/* Original cockpit/HUD at zero horizontal origin over a constant background.
 * Uses the most recent successful centre's pre-HUD state, not a tile's state.
 * Result is invalidated by the next work draw; never changes the live owner. */
const NativeFrontend *native_presentation_hud(NativePresentation *p,NativeFrontend *game,unsigned background);
enum NativeHudOverlay { NATIVE_HUD_FIXED,NATIVE_HUD_CANONICAL,NATIVE_HUD_ORIGINAL,NATIVE_HUD_EXTENDED };
/* FIXED retains external readouts without the panel's background fill;
 * CANONICAL unpans for side columns; ORIGINAL retains centre HUD clipping;
 * EXTENDED retains that clipping but omits the vacated-panel side fill. */
const NativeFrontend *native_presentation_overlay(NativePresentation *p,NativeFrontend *game,unsigned background,enum NativeHudOverlay mode);
/* Original turns have 28800 units, not the full uint16_t range. */
uint16_t native_presentation_angle(uint16_t previous,uint16_t current,uint32_t alpha);
#endif /* desktop/browser presentation */
#endif
