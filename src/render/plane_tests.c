#include "math/integer.h"
/* Plane-side tests over face streams. */
#include "render/plane_tests.h"

#include "math/fixed_math.h"
#include "game/globals.h"
#include "game/records.h"
#include "game/shapes.h"
#include "world/placement_records.h"
#include "game/game_vars.h"
#include "game/game_image.h"
#include "game/stream.h"

#define POINTS 0xA4 /* a record's point table */

/* 68000 ASR by a register count (modulo 64). */
static int32_t asr_long(int32_t v, int count) {
    count &= 63;
    return count >= 32 ? (v < 0 ? -1 : 0) : v >> count;
}

static int16_t asr_word(int16_t v, int count) {
    count &= 63;
    return count >= 16 ? (int16_t)(v < 0 ? -1 : 0) : (int16_t)(v >> count);
}

static int16_t word_at(const ControlRecord *record, int16_t offset, int k) {
    return (*(GameWord *)((const uint8_t *)record + ((int32_t)(int16_t)(offset + POINTS) + (int32_t)(2 * k))));
}

/* n . e for one face: < 0 when the face is behind. */
static int face_behind(IndexedFace *face, ControlRecord *record, int16_t shift, int16_t eye_x, int32_t eye_y, int16_t eye_z) {
    int16_t p = face->first, q = face->second, r = (int16_t)(((int16_t)face->third) & 0xFFF);
    int16_t u[3], v[3], n[3], e[3];
    int k, count = (int16_t)(7 + shift);
    int32_t sum;

    for (k = 0; k < 3; k++) {
        u[k] = (int16_t)(word_at(record, q, k) - word_at(record, p, k));
        v[k] = (int16_t)(word_at(record, r, k) - word_at(record, p, k));
    }
    n[0] = (int16_t)asr_long((int32_t)((uint32_t)(u[1] * v[2]) - (uint32_t)(u[2] * v[1])), count);
    n[1] = (int16_t)asr_long((int32_t)((uint32_t)(u[2] * v[0]) - (uint32_t)(u[0] * v[2])), count);
    n[2] = (int16_t)asr_long((int32_t)((uint32_t)(u[0] * v[1]) - (uint32_t)(u[1] * v[0])), count);

    e[0] = (int16_t)-(int16_t)(asr_word(word_at(record, p, 0), shift) + record->x_fraction - eye_x);
    e[1] = (int16_t)-(int16_t)((uint32_t)asr_long(word_at(record, p, 1), shift) + (uint32_t)record->height
                               - (uint32_t)eye_y);
    e[2] = (int16_t)-(int16_t)(asr_word(word_at(record, p, 2), shift) + record->z_fraction - eye_z);

    /* The sign of the true sum of the last addition (BLT after ADD.L). */
    sum = (int32_t)((uint32_t)(n[2] * e[2]) + (uint32_t)(n[0] * e[0]));
    return native_add_sign32(sum,(int32_t)(n[1] * e[1])) < 0;
}

/* A list of face pointers ended by a word of ones. On the 68000 that word is read as the sign of a long whose first
 * word it is; here the pointers are native longs, so the end is tested on the first word itself (a face address is
 * even, so its low half is never all ones). */
int faces_all_behind(StreamPtr *stream, ControlRecord *record, int16_t shift, int16_t eye_x, int32_t eye_y, int16_t eye_z) {
    for (;;) {
        if (FACE_LIST_END(*stream)) { *stream += 4; break; }
        const uint8_t *face_at = *(const GamePointer *)*stream;
        *stream += 4;
        if (!face_behind((IndexedFace *)face_at, record, shift, eye_x, eye_y, eye_z)) {
            while (!FACE_LIST_END(*stream)) *stream += 4;
            *stream += 2;
            return 0;
        }
    }
    *stream -= 2;
    return 1;
}

/* The sign of the true sum of the last ADD.L. */
static int sum_not_negative(int32_t first, int32_t second, int32_t third) {
    int32_t sum = (int32_t)((uint32_t)first + (uint32_t)second);
    return native_add_sign32(sum,third) >= 0;
}

static FaceTestResult point_result(const int16_t point[3], const int16_t normal[3], const int16_t eye[3]) {
    int16_t bound = native_game_image.bound_shift, q[3];
    int k;
    for (k = 0; k < 3; k++) q[k] = asr_word(point[k], bound);
    q[0] = (int16_t)(q[0] + native_game_image.bound_offset_x[0]);
    q[2] = (int16_t)(q[2] + ((int16_t)((uint16_t)native_game_image.bound_offset_x[2])));
    for (k = 0; k < 3; k++) q[k] = (int16_t)(q[k] - eye[k]);
    return (FaceTestResult){sum_not_negative(q[2] * normal[2], q[0] * normal[0], q[1] * normal[1]),q[0]*normal[0]};
}
int point_toward_eye(const int16_t point[3], const int16_t normal[3], const int16_t eye[3]) {
    return point_result(point,normal,eye).passes;
}

static FaceTestResult face_result(uint16_t kind, const uint8_t *points, StreamPtr *faces, const int16_t eye[3]) {
    int16_t q[3], n[3], u[3], v[3], p[3];
    int k, shift;

    if (kind & 0x3000) {
        const uint8_t *face = points + (int32_t)*(const GameWord *)(*faces - 4);
        *faces += 2;
        for (k = 0; k < 3; k++) {
            q[k] = (*(const GameWord *)(face + (int32_t)(2 * k)));
            n[k] = (*(const GameWord *)((const uint8_t *)&((const Shape_w0_w6 *)face)->w6 + ((int32_t)(2 * k))));
        }
        return point_result(q,n,eye);
    }
    shift = (kind >> 7) & 7;
    for (k = 0; k < 3; k++) {
        p[k] = ((int16_t *)&native_game_image.clip_input.vertex[0])[k];
        u[k] = (int16_t)((int16_t)(((int16_t *)&native_game_image.clip_input.vertex[1])[k] - p[k]) << shift);
        v[k] = (int16_t)((int16_t)(((int16_t *)&native_game_image.clip_input.vertex[2])[k] - p[k]) << shift);
    }
    n[0] = (int16_t)((int32_t)((uint32_t)(u[1] * v[2]) - (uint32_t)(v[1] * u[2])) >> 8);
    n[1] = (int16_t)((int32_t)((uint32_t)(v[0] * u[2]) - (uint32_t)(u[0] * v[2])) >> 8);
    n[2] = (int16_t)((int32_t)((uint32_t)(u[0] * v[1]) - (uint32_t)(u[1] * v[0])) >> 8);
    return (FaceTestResult){sum_not_negative(n[2] * p[2], n[0] * p[0], n[1] * p[1]),n[0]*p[0]};
}
int face_toward_eye(uint16_t kind,const uint8_t *points,StreamPtr *faces,const int16_t eye[3]) {
    return face_result(kind,points,faces,eye).passes;
}

/* The low word of a dot product's absolute value, shifted down by 4. */
static int16_t abs_dot(const int16_t a[3], const int16_t b[3]) {
    int32_t first = (int32_t)((uint32_t)(a[2] * b[2]) + (uint32_t)(a[0] * b[0]));
    int32_t sum = (int32_t)((uint32_t)first + (uint32_t)(a[1] * b[1]));
    if (native_add_sign32(first,a[1] * b[1]) < 0) sum = (int32_t)(0u - (uint32_t)sum);
    return (int16_t)(sum >> 4);
}

static void horizontal_unit(int16_t x, int16_t z, int16_t out[3]) {
    int k;
    normalize_vector(0x100, x, 0, z);
    for (k = 0; k < 3; k++) out[k] = (uint16_t)native_game_image.normalized[k];
}

int edge_alignment(const uint8_t *edge, int16_t eye_x, int16_t eye_z, int16_t range) {
    int16_t along[3], toward[3], index;
    const int16_t *table;
    const int16_t *words = (const int16_t *)edge;

    horizontal_unit((int16_t)(words[2] - words[0]), (int16_t)(words[3] - words[1]), along);
    horizontal_unit((int16_t)(eye_x - native_game_image.bound_offset_x[0]), (int16_t)(eye_z - ((int16_t)((uint16_t)native_game_image.bound_offset_x[2]))), toward);
    table = ((native_game_image.projection_y > -0x80) ? (int16_t *)((uint8_t *)&native_game_image.alignment_near) : (int16_t *)((uint8_t *)&native_game_image.alignment_far));
    index = (int16_t)(range >> 4);
    if (index > 10) index = 11;
    return abs_dot(along, toward) < table[(int16_t)index] ? -1 : 0;
}

int edge_alignment_test(StreamPtr *stream, int16_t eye_x, int16_t eye_z, int16_t range) {
    const uint8_t *edge = native_game_image.bound_record + 0xA + (int32_t)*(const GameWord *)*stream;
    *stream += 2;
    if (native_game_image.projection_y <= -0x140 || native_game_image.attitude_near) return 0;
    return edge_alignment(edge, eye_x, eye_z, range);
}

/* $C1FB82: face kind bits 10-11 pick the bound-component test, on the
 * face's word before last as the offset; otherwise the face test itself. */
int face_test_passes(uint16_t kind, const uint8_t *points, StreamPtr *faces, const int16_t eye[3]) {
    if (kind & 0x0C00) return component_beyond_bound(kind, (int16_t)(*(const GameWord *)(*faces - 8) & 0x3FFF));
    return face_toward_eye(kind, points, faces, eye);
}
FaceTestResult face_test_result(uint16_t kind,const uint8_t *points,StreamPtr *faces,const int16_t eye[3]) {
    if(kind&0x0c00) {
        int16_t offset=(int16_t)(*(const GameWord *)(*faces - 8)&0x3fff);
        return (FaceTestResult){component_beyond_bound(kind,offset),offset};
    }
    return face_result(kind,points,faces,eye);
}
