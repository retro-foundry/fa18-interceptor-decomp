#include "render/view_transform.h"

#include "game/globals.h"
#include "game/records.h"
#include "game/shapes.h"
#include "render/frame_layouts.h"
#include "render/render_layouts.h"
#include "world/placement_records.h"
#include "game/game_vars.h"

void view_transform(gaddr in, int16_t shift, gaddr out) {
    int count = shift & 63;
    int16_t v[3];
    int row;

    v[0] = GAME_GET(Point3, in, x);
    v[1] = (int16_t)(GAME_GET(Point3, in, y) - 0x28);
    v[2] = (int16_t)(GAME_GET(Point3, in, z) - 0xA3);
    for (row = 0; row < 3; row++) v[row] = (int16_t)(count > 15 ? (v[row] < 0 ? -1 : 0) : v[row] >> count);
    for (row = 0; row < 3; row++) {
        gaddr m = CAMERA_MATRIX + (gaddr)(6 * row);
        int32_t sum = (int32_t)v[2] * GAME_GET(MatrixRow, m, z) + (int32_t)v[1] * GAME_GET(MatrixRow, m, y) + (int32_t)v[0] * GAME_GET(MatrixRow, m, x);
        GAME_SET_OFF(s16, Shape_w0, out, w0, (gaddr)(2 * row), (int16_t)(sum >> 8));
    }
}

void grid_relative_position(gaddr record, int shift, int32_t out[3]) {
    uint16_t cell = GAME_GET(PlacementEntry, record, cell);
    int16_t column = (int16_t)((cell >> 8) - (GAME_VAR_GET(Vars_C4, grid_origin_x) & 0xFF));
    int16_t row = (int16_t)((cell & 0xFF) - (GAME_VAR_GET(Vars_C4, grid_origin_z) & 0xFF));
    shift &= 15;
    out[0] = (int32_t)((uint32_t)(int32_t)GAME_GET(PlacementEntry, record, x) << shift) - ((int32_t)((uint32_t)(uint16_t)column << 16) >> 2);
    out[1] = (int32_t)((uint32_t)(int32_t)GAME_GET(PlacementEntry, record, y) << shift);
    out[2] = (int32_t)((uint32_t)(int32_t)GAME_GET(PlacementEntry, record, z) << shift) - ((int32_t)((uint32_t)(uint16_t)row << 16) >> 2);
}

void append_list_point(int16_t x, int16_t y, int16_t z, int shift, uint16_t tag) {
    gaddr p = GAME_VAR_GET(Vars_C4, list_write);
    int count = shift & 63;
    int32_t a, b;
    a = (int32_t)((uint32_t)((int32_t)x * GAME_GET(Matrix3, LIST_MATRIX, m00)) + (uint32_t)((int32_t)y * GAME_GET(Matrix3, LIST_MATRIX, m01)) + (uint32_t)((int32_t)z * GAME_GET(Matrix3, LIST_MATRIX, m02))) >> 8;
    b = (int32_t)((uint32_t)((int32_t)x * GAME_GET(Matrix3, LIST_MATRIX, m20)) + (uint32_t)((int32_t)y * GAME_GET(Matrix3, LIST_MATRIX, m21)) + (uint32_t)((int32_t)z * GAME_GET(Matrix3, LIST_MATRIX, m22))) >> 8;
    a = count >= 32 ? 0 : (int32_t)((uint32_t)a << count);
    b = count >= 32 ? 0 : (int32_t)((uint32_t)b << count);
    GAME_SET(Shape_l0_l4_l8_wC, p, l0, a);
    GAME_SET(Shape_l0_l4_l8_wC, p, l4, 0);
    GAME_SET(Shape_l0_l4_l8_wC, p, l8, b);
    GAME_SET(Shape_l0_l4_l8_wC, p, wC, tag);
    p += 16;
    GAME_SET(Shape_l0_l4_l8_wC, p, l0, 0);
    GAME_SET(Shape_l0_l4_l8_wC, p, l4, 0);
    GAME_SET(Shape_l0_l4_l8_wC, p, l8, 0);
    GAME_VAR_SET(Vars_C4, list_write, p);
}

void rotate_by_view_matrix(const int16_t v[3], int32_t out[3]) {
    int row, k;
    for (row = 0; row < 3; row++) {
        uint32_t sum = 0;
        for (k = 0; k < 3; k++)
            sum += (uint32_t)((int32_t)GAME_GET_OFF(s16, Matrix3, VIEW_ANGLE_MATRIX, m00, (gaddr)(6 * row + 2 * k)) * v[k]);
        out[row] = (int32_t)sum >> 8;
    }
    GAME_VAR_SET(Vars_C4, view_depth, (int16_t)out[2]);
}

void transform_ground_points(gaddr src, int16_t count, int16_t shift, const int16_t offset[3], gaddr out) {
    int16_t ox = (int16_t)(offset[0] + GAME_VAR_GET(Vars_C4, bound_offset_x)), oz = (int16_t)(offset[2] + GAME_VAR_GET_AS(s16, Vars_C4, bound_offset_z));
    const int16_t *base = offset + 3;
    int count_bits = shift & 63;
    do {
        int16_t x = GAME_GET(GroundPoint, src, x), z = GAME_GET(GroundPoint, src, z), row;
        src += 4;
        x = (int16_t)((count_bits >= 16 ? (x < 0 ? -1 : 0) : x >> count_bits) + ox);
        z = (int16_t)((count_bits >= 16 ? (z < 0 ? -1 : 0) : z >> count_bits) + oz);
        for (row = 0; row < 3; row++) {
            gaddr m = VIEW_ANGLE_MATRIX + (gaddr)(6 * row);
            int32_t sum = (int32_t)((uint32_t)(x * GAME_GET(MatrixRow, m, x)) + (uint32_t)(z * GAME_GET(MatrixRow, m, z)));
            GAME_SET(Shape_w0, out, w0, (int16_t)((sum >> 8) + base[row]));
            out += 2;
        }
    } while (--count > 0);
}

static int16_t row_dot(gaddr row, int16_t x, int16_t y, int16_t z) {
    return (int16_t)((int32_t)((uint32_t)((int32_t)x * GAME_GET(MatrixRow, row, x)) + (uint32_t)((int32_t)y * GAME_GET(MatrixRow, row, y)) +
                               (uint32_t)((int32_t)z * GAME_GET(MatrixRow, row, z))) >> 8);
}

static void rotate_store(gaddr matrix, int16_t x, int16_t y, int16_t z, gaddr out) {
    GAME_SET(Point3, out, x, row_dot(matrix, x, y, z));
    GAME_SET(Point3, out, y, row_dot(matrix + 6, x, y, z));
    GAME_SET(Point3, out, z, row_dot(matrix + 12, x, y, z));
}

void transform_bound_points(int16_t count, int16_t first, gaddr frame) {
    gaddr bound = GAME_VAR_GET(Vars_C4, bound_record), in = bound + 0xA + (gaddr)(int32_t)first, out;
    uint8_t mode = GAME_GET(ModelBound, bound, f07);
    int down = (8 - GAME_GET(TransformBoundPointsFrame, frame, l06)) & 63, shift = GAME_GET(TransformBoundPointsFrame, frame, l08) & 63;
    int32_t x = GAME_GET(TransformBoundPointsFrame, frame, l20) + GAME_VAR_GET_AS(s32, Vars_C4, shadow_offset_x);
    int32_t y = GAME_GET(TransformBoundPointsFrame, frame, l1C), z = GAME_GET(TransformBoundPointsFrame, frame, l18) + GAME_VAR_GET(Vars_C4, shadow_offset_z);

    if (mode & 1) {
        y += GAME_VAR_GET(Vars_C4, shadow_offset_y);
        x >>= down;
        y >>= down;
        z >>= down;
        out = WORKSPACES + (gaddr)(int32_t)first;
        do {
            int16_t px = (int16_t)(GAME_GET(Point3, in, x) >> shift), py = (int16_t)(GAME_GET(Point3, in, y) >> shift);
            int16_t pz = (int16_t)(GAME_GET(Point3, in, z) >> shift);
            in += 6;
            if (GAME_GET(TransformBoundPointsFrame, frame, l7F) & 1) {
                view_transform(in - 6, GAME_GET(TransformBoundPointsFrame, frame, l08), out);
            } else {
                rotate_store(VIEW_ANGLE_MATRIX, (int16_t)(row_dot(BOUND_MATRIX, px, py, pz) + (int16_t)x),
                             (int16_t)(row_dot(BOUND_MATRIX + 6, px, py, pz) + (int16_t)y),
                             (int16_t)(row_dot(BOUND_MATRIX + 12, px, py, pz) + (int16_t)z), out);
            }
            out += 6;
        } while (--count > 0);
        return;
    }
    x >>= down;
    y >>= down;
    z >>= down;
    GAME_SET(TransformBoundPointsFrame, frame, l12, (uint16_t)y);
    if (!(mode & 2)) {
        out = WORKSPACES + (gaddr)(int32_t)first;
        do {
            int16_t px = (int16_t)((GAME_GET(Point3, in, x) >> shift) + (int16_t)x);
            int16_t py = (int16_t)((GAME_GET(Point3, in, y) >> shift) + (int16_t)y);
            int16_t pz = (int16_t)((GAME_GET(Point3, in, z) >> shift) + (int16_t)z);
            in += 6;
            rotate_store(VIEW_ANGLE_MATRIX, px, py, pz, out);
            out += 6;
        } while (--count > 0);
        return;
    }
    /* Flat points: (x, z) pairs on the ground, moved by the frame's offset. */
    out = WORKSPACES + (gaddr)(int32_t)(int16_t)(first + (first >> 1));
    do {
        int16_t px = (int16_t)((GAME_GET(Point3, in, x) >> shift) + (int16_t)x);
        int16_t pz = (int16_t)((GAME_GET(Point3, in, y) >> shift) + (int16_t)z);
        gaddr m = VIEW_ANGLE_MATRIX;
        in += 4;
        GAME_SET(Point3, out, x, (int16_t)((int16_t)((int32_t)((uint32_t)((int32_t)px * GAME_GET(Matrix3, m, m00)) + (uint32_t)((int32_t)pz * GAME_GET(Matrix3, m, m02))) >> 8) +
                              GAME_GET(TransformBoundPointsFrame, frame, l78)));
        GAME_SET(Point3, out, y, (int16_t)((int16_t)((int32_t)((uint32_t)((int32_t)px * GAME_GET(Matrix3, m, m10)) + (uint32_t)((int32_t)pz * GAME_GET(Matrix3, m, m12))) >> 8) +
                                  GAME_GET(TransformBoundPointsFrame, frame, l76)));
        GAME_SET(Point3, out, z, (int16_t)((int16_t)((int32_t)((uint32_t)((int32_t)px * GAME_GET(Matrix3, m, m20)) + (uint32_t)((int32_t)pz * GAME_GET(Matrix3, m, m22))) >> 8) +
                                  GAME_GET(TransformBoundPointsFrame, frame, l74)));
        out += 6;
    } while (--count > 0);
}
