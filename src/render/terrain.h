#ifndef FA18_NATIVE_TERRAIN_H
#define FA18_NATIVE_TERRAIN_H
struct NativeWidescreen;
/* Host presentation only. Inputs are the original, unsheared camera and
 * CLIP_INPUT map packet; destination storage is reserved at startup. */
void native_terrain_background(struct NativeWidescreen *wide);
void native_terrain_polygon(struct NativeWidescreen *wide);
#ifdef FA18_AMIGA
/* Close the narrow sky/sea fringe before the scene's models are drawn. */
void native_terrain_repair_horizon(struct NativeWidescreen *wide,int display_ready);
#endif
#if (defined(FA18_AMIGA_RTG040) || defined(FA18_AMIGA_FAST_CORE)) && defined(__GNUC__)
/* Scene map pass after background initialization of its material rows. */
void native_terrain_polygon_prepared(struct NativeWidescreen *wide);
#endif
/* Seed the original 320x200 page before its scenery/model owners run. */
void native_terrain_seed_tile(const struct NativeWidescreen *wide,int x,int y);
#endif
