/* Connected C0EFD4 scene slice: view, terrain, scenery and aircraft records.
 * The HUD/panel slice follows in native/hud.c. */
#include "world/scene.h"
#include "render/model.h"
#include "flight/control_effects.h"
#include "world/scene_placements.h"
#include "game/update_sequence.h"
#include "game/globals.h"
#include "math/matrix_route.h"
#include "math/fixed_math.h"
#include "render/view.h"
#include "flight/attitude.h"
#include "cockpit/cockpit.h"
#include "game/stages.h"
#include "render/active_planes.h"
#include "render/display_records.h"
#include "world/map_packet.h"
#include "render/polygon_clip.h"
#include "render/projection.h"
#include "world/followup_placements.h"
#include "game/main_loop_control_messages.h"
#include "world/grid_projection_packet.h"
#include "render/render_line.h"
#include "render/render_polygon.h"
#include "render/plot.h"
#include "render/terrain.h"
#include "render/material_phase.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "render/widescreen.h"
#include "render/chunky.h"
#include "game/records.h"
#include "game/game_vars.h"
#include "game/game_image.h"

static uint32_t project(int resolved) {
    const int context = native_game_image.context_select != 0;
    uint32_t factor = 0;
    /* C2D99C dispatches to the aiming route for an independent camera. Its
     * final scaled coefficient supersedes C29042's earlier origin output. */
    if (context) factor = (uint32_t)(resolved?view_pose_depth_factor():aim_view_depth_factor());
    else dispatch_matrix_route(NULL,NULL);
    seed_projection();
    if (!context) {
        ControlRecord *const record = control_record_at((int32_t)native_game_image.view_record);
        factor = record->position[2] & 0x3fffffu; /* C1C5F0/C1C5F4. */
    }
    update_view_octant();
    update_attitude_flags();
    return factor;
}
uint32_t native_scene_project(void) { return project(0); }
uint32_t native_scene_project_resolved(void) { return project(1); }
static int source_polygon(NativeFrontend *game,NativeWidescreen *terrain) {
    /* C2AA9C -> C246A0 map clipping leaves an observable word in the later
     * model frame. C1F074 expiry skips initialization and C1F8DE returns it.
     * Publish the actual clipping owner's retained output, not reference RAM. */
    uint16_t carry=native_model_retained_result();
    int drawn=0;
#if defined(FA18_NATIVE) && (defined(FA18_AMIGA_RTG040) || defined(FA18_AMIGA_FAST_CORE)) && defined(__GNUC__)
    if(terrain)drawn=native_clip_terrain_retained(terrain,&carry);
#else
    (void)terrain;
#endif
    if(!drawn)drawn=clip_and_draw_polygon_retained(&carry);
    if(drawn)++game->terrain_polygons;
    native_model_retain_result(carry);
    return 0; /* Packet walker expects submission success, including rejection. */
}
static int polygon(void *context,int16_t origin) {
    (void)origin;return source_polygon(context,NULL);
}
static int32_t followup(void *context,const FollowupPlacementEvent *call) {
    ScenePlacementCall descriptor={.routine=call->routine,.parameters=call->parameters,.header=call->header,
        .prior_result=call->prior_result};
    return native_scene_placement(context,&descriptor);
}
static void grid_triangle(void *context) {
    (void)context;
    NativeWidescreen *w=native_canvas_current();
    if(w) native_canvas_input(w,native_canvas_pixels(w));else draw_polygon();
}
static void grid_pixel(void *context,int16_t x,int16_t y,int adjacent) {
    (void)context;if(adjacent) plot_pixel_pair(x,y);else plot_pixel(x,y);
}
typedef struct {
    NativeFrontend *game;
    int off_axis,full_height;
    struct NativeWidescreen *terrain;
    int terrain_only,canvas,x,y;
} SceneDraw;
extern int native_exact_raster;
static int terrain_polygon(void *context,int16_t origin) {
    SceneDraw *draw=context;
    (void)origin;
#if (defined(FA18_AMIGA_RTG040) || defined(FA18_AMIGA_FAST_CORE)) && defined(__GNUC__)
    /* UPDATE_DISPLAY_PLANES initialized these material rows before UPDATE_MAP. */
    if(draw->canvas)native_terrain_polygon_prepared(draw->terrain);else
#endif
    native_terrain_polygon(draw->terrain);
    if(draw->canvas) {
        NativeChunky *chunky=native_chunky_current();
        if(chunky) ++chunky->semantic_only;
        const int result=source_polygon(draw->game,draw->terrain);
        if(chunky) --chunky->semantic_only;
        return result;
    }
    return 0;
}
static int tile_background(int wide,void *context) {
    (void)context;return prepare_display_records_tile(wide);
}
static UpdateSequenceResult scene_child(void *context,enum UpdateSequenceChild child) {
    SceneDraw *draw=context;
    NativeFrontend *game=draw->game;
    const enum PlacementVisibility visibility=draw->canvas?
        PLACEMENT_VISIBILITY_CURRENT_IMAGE:PLACEMENT_VISIBILITY_CACHED;
    const ScenePlacementHooks placements={native_scene_placement,game,visibility};
    const FollowupPlacementHooks followups={followup,game,visibility};
    UpdateSequenceResult result={0,0};
    if(draw->terrain_only && child>=UPDATE_MATRIX_MARK && child<=UPDATE_FALSE_SCENE)
        return result;
    switch(child) {
    case UPDATE_COCKPIT_SLIDE:
        step_cockpit_slide();
        if(game->chunky) {
            game->chunky->canonical_last_row=native_game_image.line_last_row;
            if(game->chunky->presented && !game->chunky->live) native_game_image.line_last_row = 179;
        }
        if(draw->full_height) native_game_image.line_last_row = 179;
        break;
    case UPDATE_LIST_RESET: reset_list(); break;
    case UPDATE_BUFFERS: {
        const UpdateSequenceHooks hooks={scene_child,draw};
        return submit_update_display_buffers(&hooks);
    }
    case UPDATE_DISPLAY_PLANES: {
        if(game->chunky && draw->terrain) {
            unsigned rows=(unsigned)native_game_image.line_last_row+1;
            if(rows>200) rows=200;
            draw->terrain->raster_height=game->chunky->presented && !game->chunky->live?200:rows;
        }
        const ActivePlaneHooks planes={.select_record=tile_background};
        NativeChunky *chunky=native_chunky_current();
        if(chunky && draw->canvas) ++chunky->semantic_only;
        submit_active_planes(draw->off_axis?&planes:NULL);
        if(chunky && draw->canvas) --chunky->semantic_only;
        if(draw->canvas && !draw->terrain_only && game->chunky &&
           draw->terrain==game->chunky->canvas)native_material_begin(draw->terrain);
        if(draw->terrain_only || draw->canvas) native_terrain_background(draw->terrain);
        /* The unfogged background initializes every material byte in the
         * visible world to an original four-bit colour. Map/model material
         * writes in that region also retain four-bit indices. */
        if(draw->canvas && !draw->terrain_only && chunky && draw->terrain==chunky->canvas &&
           !draw->terrain->raster_suppressed && !draw->terrain->atmosphere.enabled && draw->terrain->width==320 &&
           native_game_image.draw_page<2 && draw->terrain->target_materials==chunky->materials[native_game_image.draw_page]) {
            chunky->fresh_material_bytes=320u*native_canvas_height(draw->terrain);
            chunky->fresh_material_page=1u+native_game_image.draw_page;
        }
        ++game->scene_frames; break;
    }
    case UPDATE_MAP: {
        FA18MapPacketDepthStageResult depth=prepare_map_packet_depth();
        const int shared=draw->terrain_only || draw->canvas;
        const MapPacketHooks hooks={.context=shared?(void *)draw:(void *)game,
            .draw_polygon=shared?terrain_polygon:polygon,.stable_view=draw->canvas && !native_exact_raster};
        for(int wide=0;wide<2;++wide) {
            if(!wide && !depth.run_normal_pass) continue;
            native_game_image.current_colour = 6;
            if(run_map_packet_pass(depth.metric,wide,&hooks)) {
                fprintf(stderr,"native map packet pass failed: wide=%d tick=%u height=%d metric=%d octant=%d table=%d\n",
                        wide,game->ticks,player_record()->position[1],
                        depth.metric,((int8_t)native_game_image.view_octant),native_game_image.condition_byte_a); abort();
            }
        }
        break;
    }
    case UPDATE_MATRIX_MARK: {
        const int published=draw->canvas && native_material_publish(draw->terrain);
        native_material_sync();
        /* Retain all source map clipping/raster side effects, including the
         * model frame's carried word; replace only its bitmap before models. */
        if(draw->canvas) {
#ifdef FA18_AMIGA
            native_terrain_repair_horizon(draw->terrain,published);
#endif
            if(!published && !draw->terrain->raster_suppressed && !draw->terrain->atmosphere.active)
                memcpy(native_canvas_pixels(draw->terrain),native_canvas_materials(draw->terrain),
                    (size_t)draw->terrain->width*native_canvas_height(draw->terrain));
            native_canvas_bind(draw->terrain);
        } else if(draw->terrain) native_terrain_seed_tile(draw->terrain,draw->x,draw->y);
        /* C2EC90's fixed matrix mark is a directional graphic, not a world
         * position at the previous model's scale. Keep its original colour. */
        if(draw->canvas) {
            draw->terrain->atmosphere.object_fog_only=1;
            draw->terrain->atmosphere.primitive_fog_q12=0;
        }
        draw_fixed_matrix_mark();
        if(draw->canvas) draw->terrain->atmosphere.object_fog_only=0;
        break;
    }
    case UPDATE_PRIMARY_SCENE: visit_scene_placements(0,&placements); break;
    case UPDATE_ALTERNATE_SCENE: visit_scene_placements(1,&placements); break;
    case UPDATE_GRID: {
        const GridProjectionHooks grid={.triangle=grid_triangle,.pixel=grid_pixel};
        if(draw->canvas) draw->terrain->atmosphere.ground_mode=1;
        draw_grid_projection_packet(((uint8_t *)(native_storage_buffers + 0x4400)),&grid);
        if(draw->canvas) draw->terrain->atmosphere.ground_mode=0;
        break;
    }
    case UPDATE_RANGE_DECISION: result.value=flagged_slot_in_range(); break;
    case UPDATE_FLAGGED_SCENE: case UPDATE_TRUE_SCENE: case UPDATE_FALSE_SCENE:
        native_control_effects(); break;
    case UPDATE_TRUE_FOLLOWUP: case UPDATE_FALSE_FOLLOWUP:
        visit_followup_placements(&followups); break;
    case UPDATE_DISPLAY_END:
        result.value=(uint32_t)prepare_full_display_selection();
        result.owner_finished=1; break; /* C0DA90/C0DA9C: both unlink C0EFD4. */
    default: fprintf(stderr,"native scene child unavailable: %u\n",(unsigned)child); abort();
    }
    return result;
}
int native_exact_raster;
static int draw_scene_sequence(SceneDraw *draw) {
    const UpdateSequenceHooks hooks={scene_child,draw};
    const int result=run_game_scene_sequence(&hooks);
    /* UPDATE_DISPLAY_END is an alternate buffer-return branch, not the
     * end of an ordinary world pass. Effects belong after that pass. */
    if(result && !draw->terrain_only) native_carrier_sub_draw(draw->game);
    return result;
}
int native_scene_draw(NativeFrontend *game,int off_axis) {
    SceneDraw draw={.game=game,.off_axis=off_axis};
    if(game->chunky) {
        game->chunky->presented=!native_exact_raster;
        native_chunky_world_target(game);
        /* Lockstep draws the world as the original does (its blitter operations replayed into the chunky pages),
         * not by the canvas, whose terrain samples half pixels. */
        if(!native_exact_raster) {draw.terrain=game->chunky->canvas;draw.canvas=1;}
        if(game->chunky->presented && !native_exact_raster) draw.off_axis=1;
    }
    const int result=draw_scene_sequence(&draw);
    native_material_sync();
    if(game->chunky) native_canvas_bind(NULL);
    return result;
}
int native_scene_draw_full(NativeFrontend *game) {
    SceneDraw draw={.game=game,.off_axis=1,.full_height=1};
    return draw_scene_sequence(&draw);
}
int native_scene_draw_terrain(NativeFrontend *game,struct NativeWidescreen *wide) {
    SceneDraw draw={.game=game,.off_axis=1,.full_height=1,.terrain=wide,.terrain_only=1};
    return draw_scene_sequence(&draw);
}
int native_scene_draw_canvas(NativeFrontend *game,NativeWidescreen *wide) {
    if(native_canvas_current()) abort();
    wide->world_passes=wide->polygons=wide->segments=wide->points=0;
    SceneDraw draw={.game=game,.off_axis=1,.full_height=1,.terrain=wide,.canvas=1};
    const int result=draw_scene_sequence(&draw);
    native_material_sync();
    native_canvas_bind(NULL);
    wide->world_passes=(unsigned)(result!=0);
    return result;
}
/* The model viewer's frame (diagnostics/model_viewer.c): no records, terrain or HUD, only the renderer's own steps. */
int native_scene_draw_viewer(NativeFrontend *game) {
    SceneDraw draw={.game=game};
    const ScenePlacementHooks placements={native_scene_placement,game,PLACEMENT_VISIBILITY_CACHED};
    scene_child(&draw,UPDATE_LIST_RESET);
    scene_child(&draw,UPDATE_DISPLAY_PLANES);
    visit_viewer_placement(&placements);
    return 1;
}
