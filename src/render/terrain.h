#ifndef FA18_NATIVE_TERRAIN_H
#define FA18_NATIVE_TERRAIN_H
struct NativeWidescreen;
/* Host presentation only. Inputs are the original, unsheared camera and
 * CLIP_INPUT map packet; destination storage is reserved at startup. */
void native_terrain_background(struct NativeWidescreen *wide);
void native_terrain_polygon(struct NativeWidescreen *wide);
/* Seed the original 320x200 page before its scenery/model owners run. */
void native_terrain_seed_tile(const struct NativeWidescreen *wide,int x,int y);
#endif
