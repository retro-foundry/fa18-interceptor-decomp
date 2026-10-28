#ifndef FA18_NATIVE_PRESENTATION_H
#define FA18_NATIVE_PRESENTATION_H
#include "game/frontend.h"
#include "game/game_image.h"
#include "render/display.h"
#include "cockpit/text.h"
#ifndef FA18_AMIGA
/* The reconstructed core addresses one native GameImage. Snapshots retain its
 * typed values and pointers. Isolated drawing saves/restores that same image
 * and its original buffer owner, so copied pointers never alias live output.
 * All five complete owners are reserved before gameplay. */
struct NativePresentation {
    NativeFrontend snapshots[2],work,hud_source,saved;
    struct GameImage images[5];
    NativeFrontend *previous,*current;
    uint16_t retained[2],hud_retained;
    unsigned captures,draws,resets;
    int interpolation_enabled,reset_pending,hud_valid;
    uint64_t previous_us,current_us;
    uint16_t pending_spawn_mask,spawn_mask,demo_pose_mask;
    uint8_t text_mask[2][40*200];
    NativeTextCoverage hud_text;
};
void native_presentation_init(NativePresentation *p);
void native_presentation_copy(NativeFrontend *to,const NativeFrontend *from);
void native_presentation_capture(NativePresentation *p,const NativeFrontend *game);
void native_presentation_spawn(NativePresentation *p,const ControlRecord *record);
void native_presentation_text(NativePresentation *p,const PlaneTable *planes,unsigned offset,
                              const uint8_t *glyph,unsigned shift,int erase);
void native_presentation_redrawn(NativePresentation *p,const NativeFrontend *game);
void native_presentation_new_screen(NativePresentation *p);
void native_presentation_text_overlay(const NativePresentation *p,const NativeFrontend *game,
                                    uint8_t *indices,unsigned width,int left,unsigned top);
const NativeFrontend *native_presentation_draw(NativePresentation *p,NativeFrontend *game,uint64_t time_us);
const NativeFrontend *native_presentation_held(NativePresentation *p,NativeFrontend *game);
const NativeFrontend *native_presentation_tile(NativePresentation *p,NativeFrontend *game,uint64_t time_us,int offset);
const NativeFrontend *native_presentation_world_tile(NativePresentation *p,NativeFrontend *game,uint64_t time_us,int x,int y,const NativePixelRegion *region);
struct NativeWidescreen;
const NativeFrontend *native_presentation_terrain(NativePresentation *p,NativeFrontend *game,uint64_t time_us,struct NativeWidescreen *wide);
const NativeFrontend *native_presentation_canvas(NativePresentation *p,NativeFrontend *game,uint64_t time_us,struct NativeWidescreen *wide);
enum NativeHudOverlay { NATIVE_HUD_FIXED,NATIVE_HUD_CANONICAL,NATIVE_HUD_ORIGINAL,NATIVE_HUD_EXTENDED };
const NativeFrontend *native_presentation_hud(NativePresentation *p,NativeFrontend *game,unsigned background);
const NativeFrontend *native_presentation_overlay(NativePresentation *p,NativeFrontend *game,unsigned background,enum NativeHudOverlay mode);
uint16_t native_presentation_angle(uint16_t a,uint16_t b,uint32_t alpha);
#endif
#endif
