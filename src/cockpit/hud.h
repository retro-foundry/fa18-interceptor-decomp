#ifndef FA18_NATIVE_HUD_H
#define FA18_NATIVE_HUD_H
#include "game/frontend.h"
enum { NATIVE_HUD_HIDDEN_ORIGIN=0x320 };
/* Direct instrument/panel slice of C0EFD4; full frame ordering is pending. */
NativeInputReturn native_hud_draw(uint16_t saved_tick);
/* Extended presentation leaves the scenery beside a panned panel visible. */
NativeInputReturn native_hud_draw_extended(uint16_t saved_tick);
/* Original gates deciding whether the instrument panel is part of this view. */
int native_hud_panel_visible(void);
struct GameImage;
int native_hud_panel_visible_for(const struct GameImage *image);
/* Complete indexed frame redraw, retaining the source slide/flash phase. */
void native_hud_present_redraw(int original_branch);
#endif
