#ifndef FA18_NATIVE_SCENE_H
#define FA18_NATIVE_SCENE_H
#include "game/frontend.h"
/* Projection caller's depth-sort input: masked record Z in ordinary views,
 * final scaled view coefficient in independent views. */
uint32_t native_scene_project(void);
/* Presentation uses captured camera angles; do not advance the live tracker. */
uint32_t native_scene_project_resolved(void);
int native_scene_draw(NativeFrontend *game,int off_axis);
/* One frame of the model viewer: the draw page cleared, then its model. */
int native_scene_draw_viewer(NativeFrontend *game);
/* Isolated world tile: use all 180 original scene rows, with no panel. */
int native_scene_draw_full(NativeFrontend *game);
struct NativeWidescreen;
/* Isolated host terrain pass, or original tile with that common terrain base. */
int native_scene_draw_terrain(NativeFrontend *game,struct NativeWidescreen *wide);
int native_scene_draw_canvas(NativeFrontend *game,struct NativeWidescreen *wide);
#endif
