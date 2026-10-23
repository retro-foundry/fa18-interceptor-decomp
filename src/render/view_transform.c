#include "render/view_transform.h"

#include "game/globals.h"
#include "game/records.h"
#include "game/shapes.h"
#include "render/frame_layouts.h"
#include "render/render_layouts.h"
#include "world/placement_records.h"
#include "game/game_vars.h"
#include "game/game_image.h"

void view_transform(Point3 *in, int16_t shift, int16_t *out) {
    int count = shift & 63;
    int16_t v[3];
    int row;

    v[0] = in->u00.s00.x;
    v[1] = (int16_t)(in->u00.s00.y - 0x28);
    v[2] = (int16_t)(in->z - 0xA3);
    for (row = 0; row < 3; row++) v[row] = (int16_t)(count > 15 ? (v[row] < 0 ? -1 : 0) : v[row] >> count);
    for (row = 0; row < 3; row++) {
        const MatrixRow *m = (const MatrixRow *)native_game_image.camera_matrix.value.m[row];
        int32_t sum = (int32_t)v[2] * m->z + (int32_t)v[1] * m->y + (int32_t)v[0] * m->x;
        out[row] = (int16_t)(sum >> 8);
    }
}

void grid_relative_position(PlacementEntry *record, int shift, int32_t out[3]) {
    uint16_t cell = record->u0C.s0C.cell;
    int16_t column = (int16_t)((cell >> 8) - (native_game_image.page.c4.vars.grid_origin_x & 0xFF));
    int16_t row = (int16_t)((cell & 0xFF) - (native_game_image.page.c4.vars.grid_origin_z & 0xFF));
    shift &= 15;
    out[0] = (int32_t)((uint32_t)(int32_t)record->x << shift) - ((int32_t)((uint32_t)(uint16_t)column << 16) >> 2);
    out[1] = (int32_t)((uint32_t)(int32_t)record->y << shift);
    out[2] = (int32_t)((uint32_t)(int32_t)record->z << shift) - ((int32_t)((uint32_t)(uint16_t)row << 16) >> 2);
}

void append_list_point(int16_t x, int16_t y, int16_t z, int shift, uint16_t tag) {
    uint8_t *p = ((uint8_t *)native_game_image.page.c4.vars.list_write);
    int count = shift & 63;
    int32_t a, b;
    a = (int32_t)((uint32_t)((int32_t)x * native_game_image.list_matrix.value.m00) + (uint32_t)((int32_t)y * native_game_image.list_matrix.value.m01) + (uint32_t)((int32_t)z * native_game_image.list_matrix.value.m02)) >> 8;
    b = (int32_t)((uint32_t)((int32_t)x * native_game_image.list_matrix.value.m20) + (uint32_t)((int32_t)y * native_game_image.list_matrix.value.m21) + (uint32_t)((int32_t)z * native_game_image.list_matrix.value.m22)) >> 8;
    a = count >= 32 ? 0 : (int32_t)((uint32_t)a << count);
    b = count >= 32 ? 0 : (int32_t)((uint32_t)b << count);
    ((Shape_l0_l4_l8_wC *)p)->l0 = a;
    ((Shape_l0_l4_l8_wC *)p)->l4 = 0;
    ((Shape_l0_l4_l8_wC *)p)->l8 = b;
    ((Shape_l0_l4_l8_wC *)p)->wC = tag;
    p += 16;
    ((Shape_l0_l4_l8_wC *)p)->l0 = 0;
    ((Shape_l0_l4_l8_wC *)p)->l4 = 0;
    ((Shape_l0_l4_l8_wC *)p)->l8 = 0;
    native_game_image.page.c4.vars.list_write = p;
}

void rotate_by_view_matrix(const int16_t v[3], int32_t out[3]) {
    int row, k;
    for (row = 0; row < 3; row++) {
        uint32_t sum = 0;
        for (k = 0; k < 3; k++)
            sum += (uint32_t)((int32_t)native_game_image.view_angle_matrix.value.m[row][k] * v[k]);
        out[row] = (int32_t)sum >> 8;
    }
    native_game_image.page.c4.vars.view_depth = (int16_t)out[2];
}

void transform_ground_points(const GroundPoint *src, int16_t count, int16_t shift, const int16_t offset[3], GameWord *out) {
    int16_t ox = (int16_t)(offset[0] + native_game_image.page.c4.vars.bound_offset_x[0]), oz = (int16_t)(offset[2] + ((int16_t)((uint16_t)native_game_image.page.c4.vars.bound_offset_x[2])));
    const int16_t *base = offset + 3;
    int count_bits = shift & 63;
    do {
    int16_t x = src->x, z = src->z, row;
        ++src;
        x = (int16_t)((count_bits >= 16 ? (x < 0 ? -1 : 0) : x >> count_bits) + ox);
        z = (int16_t)((count_bits >= 16 ? (z < 0 ? -1 : 0) : z >> count_bits) + oz);
        for (row = 0; row < 3; row++) {
            MatrixRow *m = ((MatrixRow *)&native_game_image.page.c4.vars.view_angle_matrix) + row;
            int32_t sum = (int32_t)((uint32_t)(x * m->x) + (uint32_t)(z * m->z));
            *out++ = (int16_t)((sum >> 8) + base[row]);
        }
    } while (--count > 0);
}

static int16_t row_dot(MatrixRow *row, int16_t x, int16_t y, int16_t z) {
    return (int16_t)((int32_t)((uint32_t)((int32_t)x * row->x) + (uint32_t)((int32_t)y * row->y) +
                               (uint32_t)((int32_t)z * row->z)) >> 8);
}

static void rotate_store(MatrixRow *matrix, int16_t x, int16_t y, int16_t z, Point3 *out) {
    out->u00.s00.x = row_dot(matrix, x, y, z);
    out->u00.s00.y = row_dot(matrix + 1, x, y, z);
    out->z = row_dot(matrix + 2, x, y, z);
}

void transform_bound_points(int16_t count, int16_t first, uint8_t *frame) {
    ModelBound *bound = ((ModelBound *)native_game_image.page.c4.vars.bound_record);
    uint8_t *in = (uint8_t *)bound + 0xA + (int32_t)first;
    uint8_t *out;
    uint8_t mode = bound->f07;
    TransformBoundPointsFrame *frame_ref = ((TransformBoundPointsFrame *)((frame) - 127));
    int down = (8 - frame_ref->l06) & 63, shift = frame_ref->l08 & 63;
    int32_t x = frame_ref->l20 + ((int32_t)native_game_image.page.c4.vars.shadow_offset_x);
    int32_t y = frame_ref->l1C, z = frame_ref->l18 + native_game_image.page.c4.vars.shadow_offset_z;

    if (mode & 1) {
        y += native_game_image.page.c4.vars.shadow_offset_y;
        x >>= down;
        y >>= down;
        z >>= down;
        out = ((uint8_t *)&native_game_image.page.c4.vars.u8390.display_vertex_base) + (int32_t)first;
        do {
            int16_t px = (int16_t)(((Point3 *)in)->u00.s00.x >> shift), py = (int16_t)(((Point3 *)in)->u00.s00.y >> shift);
            int16_t pz = (int16_t)(((Point3 *)in)->z >> shift);
            in += 6;
            if (frame_ref->l7F & 1) {
                view_transform(((Point3 *)(in - 6)), frame_ref->l08, (int16_t *)out);
            } else {
                rotate_store(((MatrixRow *)&native_game_image.page.c4.vars.view_angle_matrix), (int16_t)(row_dot(((MatrixRow *)&native_game_image.page.c4.vars.bound_matrix), px, py, pz) + (int16_t)x), (int16_t)(row_dot(((MatrixRow *)((uint8_t *)&native_game_image.page.c4.vars.bound_matrix + 6)), px, py, pz) + (int16_t)y), (int16_t)(row_dot(((MatrixRow *)((uint8_t *)&native_game_image.page.c4.vars.bound_matrix + 12)), px, py, pz) + (int16_t)z), (Point3 *)out);
            }
            out += 6;
        } while (--count > 0);
        return;
    }
    x >>= down;
    y >>= down;
    z >>= down;
    frame_ref->l12 = (uint16_t)y;
    if (!(mode & 2)) {
        out = ((uint8_t *)&native_game_image.page.c4.vars.u8390.display_vertex_base) + (int32_t)first;
        do {
            int16_t px = (int16_t)((((Point3 *)in)->u00.s00.x >> shift) + (int16_t)x);
            int16_t py = (int16_t)((((Point3 *)in)->u00.s00.y >> shift) + (int16_t)y);
            int16_t pz = (int16_t)((((Point3 *)in)->z >> shift) + (int16_t)z);
            in += 6;
            rotate_store(((MatrixRow *)&native_game_image.page.c4.vars.view_angle_matrix), px, py, pz, (Point3 *)out);
            out += 6;
        } while (--count > 0);
        return;
    }
    /* Flat points: (x, z) pairs on the ground, moved by the frame's offset. */
    out = ((uint8_t *)&native_game_image.page.c4.vars.u8390.display_vertex_base) + (int32_t)(int16_t)(first + (first >> 1));
    do {
        int16_t px = (int16_t)((((Point3 *)in)->u00.s00.x >> shift) + (int16_t)x);
        int16_t pz = (int16_t)((((Point3 *)in)->u00.s00.y >> shift) + (int16_t)z);
        Matrix3 *m = (&native_game_image.view_angle_matrix.value);
        in += 4;
        Point3 *out_ref = (Point3 *)out;
        out_ref->u00.s00.x = (int16_t)((int16_t)((int32_t)((uint32_t)((int32_t)px * m->m00) + (uint32_t)((int32_t)pz * m->m02)) >> 8) +
                              frame_ref->l78);
        out_ref->u00.s00.y = (int16_t)((int16_t)((int32_t)((uint32_t)((int32_t)px * m->m10) + (uint32_t)((int32_t)pz * m->m12)) >> 8) +
                                  frame_ref->l76);
        out_ref->z = (int16_t)((int16_t)((int32_t)((uint32_t)((int32_t)px * m->m20) + (uint32_t)((int32_t)pz * m->m22)) >> 8) +
                                  frame_ref->l74);
        out += 6;
    } while (--count > 0);
}
