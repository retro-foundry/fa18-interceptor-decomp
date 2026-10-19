#include "render/view_transform.h"

#include "game/globals.h"
#include "game/records.h"
#include "game/shapes.h"
#include "render/frame_layouts.h"
#include "render/render_layouts.h"
#include "world/placement_records.h"
#include "game/game_vars.h"
#include "game/game_image.h"

void view_transform(gaddr in, int16_t shift, gaddr out) {
    int count = shift & 63;
    int16_t v[3];
    int row;

    v[0] = GAME_REF(Point3, in)->u00.s00.x;
    v[1] = (int16_t)(GAME_REF(Point3, in)->u00.s00.y - 0x28);
    v[2] = (int16_t)(GAME_REF(Point3, in)->z - 0xA3);
    for (row = 0; row < 3; row++) v[row] = (int16_t)(count > 15 ? (v[row] < 0 ? -1 : 0) : v[row] >> count);
    for (row = 0; row < 3; row++) {
        gaddr m = CAMERA_MATRIX + (gaddr)(6 * row);
        int32_t sum = (int32_t)v[2] * GAME_REF(MatrixRow, m)->z + (int32_t)v[1] * GAME_REF(MatrixRow, m)->y + (int32_t)v[0] * GAME_REF(MatrixRow, m)->x;
        wr_s16(GAME_ADDR(Shape_w0, out, w0) + (gaddr)(2 * row), (int16_t)(sum >> 8));
    }
}

void grid_relative_position(gaddr record, int shift, int32_t out[3]) {
    uint16_t cell = GAME_REF(PlacementEntry, record)->u0C.s0C.cell;
    int16_t column = (int16_t)((cell >> 8) - (native_game_image.page.c4.vars.grid_origin_x & 0xFF));
    int16_t row = (int16_t)((cell & 0xFF) - (native_game_image.page.c4.vars.grid_origin_z & 0xFF));
    shift &= 15;
    out[0] = (int32_t)((uint32_t)(int32_t)GAME_REF(PlacementEntry, record)->x << shift) - ((int32_t)((uint32_t)(uint16_t)column << 16) >> 2);
    out[1] = (int32_t)((uint32_t)(int32_t)GAME_REF(PlacementEntry, record)->y << shift);
    out[2] = (int32_t)((uint32_t)(int32_t)GAME_REF(PlacementEntry, record)->z << shift) - ((int32_t)((uint32_t)(uint16_t)row << 16) >> 2);
}

void append_list_point(int16_t x, int16_t y, int16_t z, int shift, uint16_t tag) {
    gaddr p = native_game_image.page.c4.vars.list_write;
    int count = shift & 63;
    int32_t a, b;
    a = (int32_t)((uint32_t)((int32_t)x * GAME_REF(Matrix3, LIST_MATRIX)->m00) + (uint32_t)((int32_t)y * GAME_REF(Matrix3, LIST_MATRIX)->m01) + (uint32_t)((int32_t)z * GAME_REF(Matrix3, LIST_MATRIX)->m02)) >> 8;
    b = (int32_t)((uint32_t)((int32_t)x * GAME_REF(Matrix3, LIST_MATRIX)->m20) + (uint32_t)((int32_t)y * GAME_REF(Matrix3, LIST_MATRIX)->m21) + (uint32_t)((int32_t)z * GAME_REF(Matrix3, LIST_MATRIX)->m22)) >> 8;
    a = count >= 32 ? 0 : (int32_t)((uint32_t)a << count);
    b = count >= 32 ? 0 : (int32_t)((uint32_t)b << count);
    GAME_REF(Shape_l0_l4_l8_wC, p)->l0 = a;
    GAME_REF(Shape_l0_l4_l8_wC, p)->l4 = 0;
    GAME_REF(Shape_l0_l4_l8_wC, p)->l8 = b;
    GAME_REF(Shape_l0_l4_l8_wC, p)->wC = tag;
    p += 16;
    GAME_REF(Shape_l0_l4_l8_wC, p)->l0 = 0;
    GAME_REF(Shape_l0_l4_l8_wC, p)->l4 = 0;
    GAME_REF(Shape_l0_l4_l8_wC, p)->l8 = 0;
    native_game_image.page.c4.vars.list_write = p;
}

void rotate_by_view_matrix(const int16_t v[3], int32_t out[3]) {
    int row, k;
    for (row = 0; row < 3; row++) {
        uint32_t sum = 0;
        for (k = 0; k < 3; k++)
            sum += (uint32_t)((int32_t)rd_s16(GAME_ADDR(Matrix3, VIEW_ANGLE_MATRIX, m00) + (gaddr)(6 * row + 2 * k)) * v[k]);
        out[row] = (int32_t)sum >> 8;
    }
    native_game_image.page.c4.vars.view_depth = (int16_t)out[2];
}

void transform_ground_points(gaddr src, int16_t count, int16_t shift, const int16_t offset[3], gaddr out) {
    int16_t ox = (int16_t)(offset[0] + native_game_image.page.c4.vars.bound_offset_x), oz = (int16_t)(offset[2] + ((int16_t)native_game_image.page.c4.vars.bound_offset_z));
    const int16_t *base = offset + 3;
    int count_bits = shift & 63;
    do {
        int16_t x = GAME_REF(GroundPoint, src)->x, z = GAME_REF(GroundPoint, src)->z, row;
        src += 4;
        x = (int16_t)((count_bits >= 16 ? (x < 0 ? -1 : 0) : x >> count_bits) + ox);
        z = (int16_t)((count_bits >= 16 ? (z < 0 ? -1 : 0) : z >> count_bits) + oz);
        for (row = 0; row < 3; row++) {
            gaddr m = VIEW_ANGLE_MATRIX + (gaddr)(6 * row);
            int32_t sum = (int32_t)((uint32_t)(x * GAME_REF(MatrixRow, m)->x) + (uint32_t)(z * GAME_REF(MatrixRow, m)->z));
            GAME_REF(Shape_w0, out)->w0 = (int16_t)((sum >> 8) + base[row]);
            out += 2;
        }
    } while (--count > 0);
}

static int16_t row_dot(gaddr row, int16_t x, int16_t y, int16_t z) {
    return (int16_t)((int32_t)((uint32_t)((int32_t)x * GAME_REF(MatrixRow, row)->x) + (uint32_t)((int32_t)y * GAME_REF(MatrixRow, row)->y) +
                               (uint32_t)((int32_t)z * GAME_REF(MatrixRow, row)->z)) >> 8);
}

static void rotate_store(gaddr matrix, int16_t x, int16_t y, int16_t z, gaddr out) {
    GAME_REF(Point3, out)->u00.s00.x = row_dot(matrix, x, y, z);
    GAME_REF(Point3, out)->u00.s00.y = row_dot(matrix + 6, x, y, z);
    GAME_REF(Point3, out)->z = row_dot(matrix + 12, x, y, z);
}

void transform_bound_points(int16_t count, int16_t first, gaddr frame) {
    gaddr bound = native_game_image.page.c4.vars.bound_record, in = bound + 0xA + (gaddr)(int32_t)first, out;
    uint8_t mode = GAME_REF(ModelBound, bound)->f07;
    int down = (8 - GAME_REF(TransformBoundPointsFrame, (frame) - 127u)->l06) & 63, shift = GAME_REF(TransformBoundPointsFrame, (frame) - 127u)->l08 & 63;
    int32_t x = GAME_REF(TransformBoundPointsFrame, (frame) - 127u)->l20 + ((int32_t)native_game_image.page.c4.vars.shadow_offset_x);
    int32_t y = GAME_REF(TransformBoundPointsFrame, (frame) - 127u)->l1C, z = GAME_REF(TransformBoundPointsFrame, (frame) - 127u)->l18 + native_game_image.page.c4.vars.shadow_offset_z;

    if (mode & 1) {
        y += native_game_image.page.c4.vars.shadow_offset_y;
        x >>= down;
        y >>= down;
        z >>= down;
        out = WORKSPACES + (gaddr)(int32_t)first;
        do {
            int16_t px = (int16_t)(GAME_REF(Point3, in)->u00.s00.x >> shift), py = (int16_t)(GAME_REF(Point3, in)->u00.s00.y >> shift);
            int16_t pz = (int16_t)(GAME_REF(Point3, in)->z >> shift);
            in += 6;
            if (GAME_REF(TransformBoundPointsFrame, (frame) - 127u)->l7F & 1) {
                view_transform(in - 6, GAME_REF(TransformBoundPointsFrame, (frame) - 127u)->l08, out);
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
    GAME_REF(TransformBoundPointsFrame, (frame) - 127u)->l12 = (uint16_t)y;
    if (!(mode & 2)) {
        out = WORKSPACES + (gaddr)(int32_t)first;
        do {
            int16_t px = (int16_t)((GAME_REF(Point3, in)->u00.s00.x >> shift) + (int16_t)x);
            int16_t py = (int16_t)((GAME_REF(Point3, in)->u00.s00.y >> shift) + (int16_t)y);
            int16_t pz = (int16_t)((GAME_REF(Point3, in)->z >> shift) + (int16_t)z);
            in += 6;
            rotate_store(VIEW_ANGLE_MATRIX, px, py, pz, out);
            out += 6;
        } while (--count > 0);
        return;
    }
    /* Flat points: (x, z) pairs on the ground, moved by the frame's offset. */
    out = WORKSPACES + (gaddr)(int32_t)(int16_t)(first + (first >> 1));
    do {
        int16_t px = (int16_t)((GAME_REF(Point3, in)->u00.s00.x >> shift) + (int16_t)x);
        int16_t pz = (int16_t)((GAME_REF(Point3, in)->u00.s00.y >> shift) + (int16_t)z);
        gaddr m = VIEW_ANGLE_MATRIX;
        in += 4;
        GAME_REF(Point3, out)->u00.s00.x = (int16_t)((int16_t)((int32_t)((uint32_t)((int32_t)px * GAME_REF(Matrix3, m)->m00) + (uint32_t)((int32_t)pz * GAME_REF(Matrix3, m)->m02)) >> 8) +
                              GAME_REF(TransformBoundPointsFrame, (frame) - 127u)->l78);
        GAME_REF(Point3, out)->u00.s00.y = (int16_t)((int16_t)((int32_t)((uint32_t)((int32_t)px * GAME_REF(Matrix3, m)->m10) + (uint32_t)((int32_t)pz * GAME_REF(Matrix3, m)->m12)) >> 8) +
                                  GAME_REF(TransformBoundPointsFrame, (frame) - 127u)->l76);
        GAME_REF(Point3, out)->z = (int16_t)((int16_t)((int32_t)((uint32_t)((int32_t)px * GAME_REF(Matrix3, m)->m20) + (uint32_t)((int32_t)pz * GAME_REF(Matrix3, m)->m22)) >> 8) +
                                  GAME_REF(TransformBoundPointsFrame, (frame) - 127u)->l74);
        out += 6;
    } while (--count > 0);
}
