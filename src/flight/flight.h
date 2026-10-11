#ifndef FA18_NATIVE_FLIGHT_H
#define FA18_NATIVE_FLIGHT_H
#include "game/frontend.h"
void native_flight_initialize(NativeFrontend *game);
/* Startup shortcut: skip the demo banner and followup delays, retaining setup. */
void native_flight_start_demo(NativeFrontend *game);
/* Modes whose source startup/update composition is connected. */
int native_flight_enabled(const NativeFrontend *game);
enum NativeFlightResult { NATIVE_FLIGHT_WAIT, NATIVE_FLIGHT_COMPLETE, NATIVE_FLIGHT_OWNER_EXIT };
/* WAIT suspends C25312. OWNER_EXIT skips C0EFD4's remaining children. */
/* A menu selection already ran C0FCB4 in this update; its published flight
 * callback belongs to the following update. */
int native_flight_tick(NativeFrontend *game,int stage_already_ran);
/* Original C0F020-C0F2F0 body, including its camera tracking step. */
int native_flight_draw_body(NativeFrontend *game,uint16_t saved_tick);
/* Isolated rendering builds projection from the captured/interpolated camera. */
int native_flight_draw_presentation(NativeFrontend *game,uint16_t saved_tick,NativePresentation *presentation);
/* Presentation-only off-axis world tile. Never call on the live owner. */
int native_flight_draw_tile(NativeFrontend *game,int offset);
int native_flight_draw_world_tile(NativeFrontend *game,int x,int y);
struct NativeWidescreen;
int native_flight_draw_terrain(NativeFrontend *game,struct NativeWidescreen *wide);
int native_flight_draw_over_terrain(NativeFrontend *game,struct NativeWidescreen *wide,int x,int y);
/* C10B90 recorder/root refresh after aircraft selection. */
void native_flight_reset_aircraft(NativeFrontend *game);
/* C10BAE shared cancel/reset, including C10A24's smoothing cancel child. */
void native_flight_cancel_context(NativeFrontend *game);
#endif
