#include "render/view_transform.h"

#include "game/globals.h"
#include "game/records.h"
#include "game/shapes.h"
#include "render/frame_layouts.h"
#include "render/render_layouts.h"
#include "world/placement_records.h"
#include "game/game_vars.h"
#include "game/game_image.h"
#include "game/storage.h"

void view_transform(Point3 *in, int16_t shift, int16_t *out) {
    int count = shift & 63;
    int16_t v[3];
    int row;

    v[0] = in->x;
    v[1] = (int16_t)(in->y - 0x28);
    v[2] = (int16_t)(in->z - 0xA3);
    for (row = 0; row < 3; row++) v[row] = (int16_t)(count > 15 ? (v[row] < 0 ? -1 : 0) : v[row] >> count);
    for (row = 0; row < 3; row++) {
        const MatrixRow *m = (const MatrixRow *)native_game_image.camera_matrix.m[row];
        int32_t sum = (int32_t)v[2] * m->z + (int32_t)v[1] * m->y + (int32_t)v[0] * m->x;
        out[row] = (int16_t)(sum >> 8);
    }
}

void grid_relative_position(PlacementEntry *record, int shift, int32_t out[3]) {
    uint16_t cell = (uint16_t)record->extra;
    int16_t column = (int16_t)((cell >> 8) - (native_game_image.grid_origin_x & 0xFF));
    int16_t row = (int16_t)((cell & 0xFF) - (native_game_image.grid_origin_z & 0xFF));
    shift &= 15;
    out[0] = (int32_t)((uint32_t)(int32_t)record->x << shift) - ((int32_t)((uint32_t)(uint16_t)column << 16) >> 2);
    out[1] = (int32_t)((uint32_t)(int32_t)record->y << shift);
    out[2] = (int32_t)((uint32_t)(int32_t)record->z << shift) - ((int32_t)((uint32_t)(uint16_t)row << 16) >> 2);
}

void append_list_point(int16_t x, int16_t y, int16_t z, int shift, uint16_t tag) {
    uint8_t *p = ((uint8_t *)native_game_image.list_write);
    int count = shift & 63;
    int32_t a, b;
    a = (int32_t)((uint32_t)((int32_t)x * native_game_image.list_matrix.m[0][0]) + (uint32_t)((int32_t)y * native_game_image.list_matrix.m[0][1]) + (uint32_t)((int32_t)z * native_game_image.list_matrix.m[0][2])) >> 8;
    b = (int32_t)((uint32_t)((int32_t)x * native_game_image.list_matrix.m[2][0]) + (uint32_t)((int32_t)y * native_game_image.list_matrix.m[2][1]) + (uint32_t)((int32_t)z * native_game_image.list_matrix.m[2][2])) >> 8;
    a = count >= 32 ? 0 : (int32_t)((uint32_t)a << count);
    b = count >= 32 ? 0 : (int32_t)((uint32_t)b << count);
    ((ListPoint *)p)->x = a;
    ((ListPoint *)p)->y = 0;
    ((ListPoint *)p)->z = b;
    ((ListPoint *)p)->tag = tag;
    p += 16;
    ((ListPoint *)p)->x = 0;
    ((ListPoint *)p)->y = 0;
    ((ListPoint *)p)->z = 0;
    native_game_image.list_write = p;
}

void rotate_by_view_matrix(const int16_t v[3], int32_t out[3]) {
    int row, k;
    for (row = 0; row < 3; row++) {
        uint32_t sum = 0;
        for (k = 0; k < 3; k++)
            sum += (uint32_t)((int32_t)native_game_image.view_angle_matrix.m[row][k] * v[k]);
        out[row] = (int32_t)sum >> 8;
    }
    native_game_image.view_depth = (int16_t)out[2];
}

#if defined(FA18_AMIGA) && defined(__GNUC__) && defined(__m68k__)
static int vertex_ranges_overlap(const void *a,unsigned an,const void *b,unsigned bn) {
    const uintptr_t x=(uintptr_t)a,y=(uintptr_t)b;
    return an && bn && (x>=y?x-y<bn:y-x<an);
}
void native_transform_xyz_points(const Point3 *src,unsigned count,unsigned shift,
    const int16_t origin[3],const Matrix3 *matrix,GameWord *out) {
    unsigned remaining=count-1;
    int32_t x,y,z,sum,term;
    /* The same wrapped Q8 dot products used by the source model commands.
     * Read the live matrix and publish each coordinate in its original order. */
#define MODEL_ROW(mx,my,mz) \
    "move.w %[x],%[sum]\n\tmuls.w " mx "(%[matrix]),%[sum]\n\t" \
    "move.w %[y],%[term]\n\tmuls.w " my "(%[matrix]),%[term]\n\tadd.l %[term],%[sum]\n\t" \
    "move.w %[z],%[term]\n\tmuls.w " mz "(%[matrix]),%[term]\n\tadd.l %[term],%[sum]\n\t" \
    "asr.l #8,%[sum]\n\tmove.w %[sum],(%[out])+\n\t"
    __asm__ volatile(
        "1: move.w (%[in])+,%[x]\n\tmove.w (%[in])+,%[y]\n\tmove.w (%[in])+,%[z]\n\t"
        "asr.w %[shift],%[x]\n\tasr.w %[shift],%[y]\n\tasr.w %[shift],%[z]\n\t"
        "add.w 0(%[origin]),%[x]\n\tadd.w 2(%[origin]),%[y]\n\tadd.w 4(%[origin]),%[z]\n\t"
        MODEL_ROW("0","2","4")
        MODEL_ROW("6","8","10")
        MODEL_ROW("12","14","16")
        "dbra %[remaining],1b"
        : [in] "+&a"(src),[out] "+&a"(out),[remaining] "+&d"(remaining),
          [x] "=&d"(x),[y] "=&d"(y),[z] "=&d"(z),[sum] "=&d"(sum),[term] "=&d"(term)
        : [shift] "d"(shift),[matrix] "a"(matrix),[origin] "a"(origin) : "cc","memory");
#undef MODEL_ROW
}
void native_transform_xz_points(const GroundPoint *src,unsigned count,unsigned shift,
    int16_t ox,int16_t oz,const Matrix3 *matrix,const int16_t *base,GameWord *out) {
    unsigned remaining=count-1;
    int32_t x,z,sum,term;
    /* The original consumes X/Z words and writes three wrapped Q8 dot
     * products. ASR.W uses the same six-bit count, including 16..63.
     * Keep the matrix and base reads ordered with the output writes. */
#define GROUND_ROW(mx,mz,b) \
        "move.w %[x],%[sum]\n\t" \
        "muls.w " mx "(%[matrix]),%[sum]\n\t" \
        "move.w %[z],%[term]\n\t" \
        "muls.w " mz "(%[matrix]),%[term]\n\t" \
        "add.l %[term],%[sum]\n\tasr.l #8,%[sum]\n\t" \
        "add.w " b "(%[base]),%[sum]\n\tmove.w %[sum],(%[out])+\n\t"
    __asm__ volatile(
            "1: move.w (%[src])+,%[x]\n\tmove.w (%[src])+,%[z]\n\t"
            "asr.w %[shift],%[x]\n\tasr.w %[shift],%[z]\n\t"
            "add.w %[ox],%[x]\n\tadd.w %[oz],%[z]\n\t"
            GROUND_ROW("0","4","0")
            GROUND_ROW("6","10","2")
            GROUND_ROW("12","16","4")
            "dbra %[remaining],1b"
            : [src] "+&a"(src),[out] "+&a"(out),[remaining] "+&d"(remaining),
              [x] "=&d"(x),[z] "=&d"(z),[sum] "=&d"(sum),[term] "=&d"(term)
            : [shift] "d"(shift),[ox] "d"(ox),[oz] "d"(oz),
              [matrix] "a"(matrix),[base] "a"(base) : "cc","memory");
#undef GROUND_ROW
}
#endif

void transform_ground_points(const GroundPoint *src, int16_t count, int16_t shift, const int16_t offset[3], GameWord *out) {
    int16_t ox = (int16_t)(offset[0] + native_game_image.bound_offset_x[0]), oz = (int16_t)(offset[2] + ((int16_t)((uint16_t)native_game_image.bound_offset_x[2])));
    const int16_t *base = offset + 3;
    int count_bits = shift & 63;
#if defined(FA18_AMIGA) && defined(__GNUC__) && defined(__m68k__)
    if(count>0) {
        native_transform_xz_points(src,(unsigned)count,(unsigned)count_bits,ox,oz,
            &native_game_image.view_angle_matrix,base,out);
        return;
    }
#endif
    do {
    int16_t x = src->x, z = src->z, row;
        ++src;
        x = (int16_t)((count_bits >= 16 ? (x < 0 ? -1 : 0) : x >> count_bits) + ox);
        z = (int16_t)((count_bits >= 16 ? (z < 0 ? -1 : 0) : z >> count_bits) + oz);
        for (row = 0; row < 3; row++) {
            MatrixRow *m = ((MatrixRow *)&native_game_image.view_angle_matrix) + row;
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
    out->x = row_dot(matrix, x, y, z);
    out->y = row_dot(matrix + 1, x, y, z);
    out->z = row_dot(matrix + 2, x, y, z);
}

void transform_bound_points(int16_t count, int16_t first, uint8_t *frame) {
    ModelBound *bound = ((ModelBound *)native_game_image.bound_record);
    uint8_t *in = (uint8_t *)bound + 0xA + (int32_t)first;
    uint8_t *out;
    uint8_t mode = bound->draw_flags;
    DrawFrame *frame_ref = ((DrawFrame *)((frame) - 150));
    int down = (8 - frame_ref->scale) & 63, shift = frame_ref->view_shift & 63;
    int32_t x = frame_ref->origin[0] + ((int32_t)native_game_image.shadow_offset[0]);
    int32_t y = frame_ref->origin[1], z = frame_ref->origin[2] + native_game_image.shadow_offset[2];

    if (mode & 1) {
        y += native_game_image.shadow_offset[1];
        x >>= down;
        y >>= down;
        z >>= down;
        out = native_game_image.view_vertex_bytes + (int32_t)first;
#if defined(FA18_AMIGA) && defined(__GNUC__) && defined(__m68k__)
        const unsigned bytes=(unsigned)count*6u;
        if(count>0 && count<=128 && !(frame_ref->camera_flags&1) &&
           !vertex_ranges_overlap(in,bytes,out,bytes) &&
           !vertex_ranges_overlap(out,bytes,frame_ref,sizeof *frame_ref) &&
           !vertex_ranges_overlap(out,bytes,native_game_image.bound_matrix,18) &&
           !vertex_ranges_overlap(out,bytes,&native_game_image.view_angle_matrix,18)) {
            Point3 local[128];
            const int16_t zero[3]={0,0,0},origin[3]={(int16_t)x,(int16_t)y,(int16_t)z};
            native_transform_xyz_points((const Point3 *)in,(unsigned)count,(unsigned)shift,zero,
                (const Matrix3 *)native_game_image.bound_matrix,(GameWord *)local);
            native_transform_xyz_points(local,(unsigned)count,0,origin,
                &native_game_image.view_angle_matrix,(GameWord *)out);
            return;
        }
#endif
        do {
            int16_t px = (int16_t)(((Point3 *)in)->x >> shift), py = (int16_t)(((Point3 *)in)->y >> shift);
            int16_t pz = (int16_t)(((Point3 *)in)->z >> shift);
            in += 6;
            if (native_storage_load16((const uint8_t *)frame_ref + offsetof(DrawFrame, camera_flags)) & 1) {
                view_transform(((Point3 *)(in - 6)), frame_ref->view_shift, (int16_t *)out);
            } else {
                rotate_store(((MatrixRow *)&native_game_image.view_angle_matrix), (int16_t)(row_dot(((MatrixRow *)&native_game_image.bound_matrix), px, py, pz) + (int16_t)x), (int16_t)(row_dot(((MatrixRow *)&native_game_image.bound_matrix[3]), px, py, pz) + (int16_t)y), (int16_t)(row_dot(((MatrixRow *)&native_game_image.bound_matrix[6]), px, py, pz) + (int16_t)z), (Point3 *)out);
            }
            out += 6;
        } while (--count > 0);
        return;
    }
    x >>= down;
    y >>= down;
    z >>= down;
    frame_ref->screen_origin[1] = (uint16_t)y;
    if (!(mode & 2)) {
        out = native_game_image.view_vertex_bytes + (int32_t)first;
#if defined(FA18_AMIGA) && defined(__GNUC__) && defined(__m68k__)
        if(count>0) {
            const int16_t origin[3]={(int16_t)x,(int16_t)y,(int16_t)z};
            native_transform_xyz_points((const Point3 *)in,(unsigned)count,(unsigned)shift,
                origin,&native_game_image.view_angle_matrix,(GameWord *)out);
            return;
        }
#endif
        do {
            int16_t px = (int16_t)((((Point3 *)in)->x >> shift) + (int16_t)x);
            int16_t py = (int16_t)((((Point3 *)in)->y >> shift) + (int16_t)y);
            int16_t pz = (int16_t)((((Point3 *)in)->z >> shift) + (int16_t)z);
            in += 6;
            rotate_store(((MatrixRow *)&native_game_image.view_angle_matrix), px, py, pz, (Point3 *)out);
            out += 6;
        } while (--count > 0);
        return;
    }
    /* Flat points: (x, z) pairs on the ground, moved by the frame's offset. */
    out = native_game_image.view_vertex_bytes + (int32_t)(int16_t)(first + (first >> 1));
#if defined(FA18_AMIGA) && defined(__GNUC__) && defined(__m68k__)
    if(count>0) {
        native_transform_xz_points((const GroundPoint *)in,(unsigned)count,(unsigned)shift,
            (int16_t)x,(int16_t)z,&native_game_image.view_angle_matrix,frame_ref->horizontal,(GameWord *)out);
        return;
    }
#endif
    do {
        int16_t px = (int16_t)((((Point3 *)in)->x >> shift) + (int16_t)x);
        int16_t pz = (int16_t)((((Point3 *)in)->y >> shift) + (int16_t)z);
        Matrix3 *m = (&native_game_image.view_angle_matrix);
        in += 4;
        Point3 *out_ref = (Point3 *)out;
        out_ref->x = (int16_t)((int16_t)((int32_t)((uint32_t)((int32_t)px * m->m[0][0]) + (uint32_t)((int32_t)pz * m->m[0][2])) >> 8) +
                              frame_ref->horizontal[0]);
        out_ref->y = (int16_t)((int16_t)((int32_t)((uint32_t)((int32_t)px * m->m[1][0]) + (uint32_t)((int32_t)pz * m->m[1][2])) >> 8) +
                                  frame_ref->horizontal[1]);
        out_ref->z = (int16_t)((int16_t)((int32_t)((uint32_t)((int32_t)px * m->m[2][0]) + (uint32_t)((int32_t)pz * m->m[2][2])) >> 8) +
                                  frame_ref->horizontal[2]);
        out += 6;
    } while (--count > 0);
}
