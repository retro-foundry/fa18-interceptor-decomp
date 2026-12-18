#ifndef FA18_GAME_VIEW_TRANSFORM_H
#define FA18_GAME_VIEW_TRANSFORM_H
#include "game/records.h"
#include "world/placement_records.h"

/* Rotate a point into view space ($C1F2EE): the three words at `in`,
 * offset by (0, -$28, -$A3), shifted down by `shift`, multiplied by
 * CAMERA_MATRIX (8 fraction bits); three words stored at `out`. */

#include "game/memory.h"

void view_transform(Point3 *in, int16_t shift, int16_t *out);

/* A record's position relative to the grid origin ($C1EBE0): its +$06,
 * +$08, +$0A words shifted up by `shift` (0-15), x and z less the grid
 * cell (+$0E high and low bytes, minus GRID_ORIGIN_X/Z) as 16.16 / 4. */
void grid_relative_position(PlacementEntry *record, int shift, int32_t out[3]);

/* Append a point to the list at LIST_WRITE ($C25876): rows 0 and 2 of
 * LIST_MATRIX applied to (x, y, z) (8 fraction bits) and shifted up by
 * `shift`, then `tag`; the next three longs are cleared. */
void append_list_point(int16_t x, int16_t y, int16_t z, int shift, uint16_t tag);

/* `v` rotated by VIEW_ANGLE_MATRIX (8 fraction bits); the depth's low
 * word also to VIEW_DEPTH ($C2CE82). */
void rotate_by_view_matrix(const int16_t v[3], int32_t out[3]);

/* Ground points (x, z word pairs at `src`, y = 0): each shifted down by
 * `shift`, moved by offset[0] + BOUND_OFFSET_X and offset[2] +
 * BOUND_OFFSET_Z, rotated by VIEW_ANGLE_MATRIX (8 fraction bits) and moved
 * by offset[3..5], to three words at `out`; at least one point ($C098C6). */
void transform_ground_points(const GroundPoint *src, int16_t count, int16_t shift, const int16_t offset[6], GameWord *out);

#if defined(FA18_AMIGA) && defined(__GNUC__) && defined(__m68k__)
/* Shared ground/flat-model kernel. Count is positive and shift uses the
 * original six-bit count. Matrix and base are live, native-order words. */
void native_transform_xyz_points(const Point3 *src,unsigned count,unsigned shift,
    const int16_t origin[3],const Matrix3 *matrix,GameWord *out);
void native_transform_xz_points(const GroundPoint *src,unsigned count,unsigned shift,
    int16_t ox,int16_t oz,const Matrix3 *matrix,const int16_t *base,GameWord *out);
#endif

/* The bound record's points from byte offset `first` into the workspaces
 * ($C1F99A), `count` of them (at least one), placed at its caller's frame
 * position (-$20.. longs, scaled by -6(A6)) with the shadow offsets, the
 * point shift at -8(A6): with bound +7 bit 0 through BOUND_MATRIX and then
 * VIEW_ANGLE_MATRIX (or view_transform while -$7F(A6) bit 0 is set);
 * otherwise straight through VIEW_ANGLE_MATRIX, or for flat (x, z) points
 * (bit 1) moved after it by -$78(A6)... */
void transform_bound_points(int16_t count, int16_t first, uint8_t *frame);

#endif
