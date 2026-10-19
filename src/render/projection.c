/* The bounded screen projection used by the HUD ($C2EC90). */
#include "render/projection.h"

#include "render/circle.h"
#include "game/fault.h"
#include "math/fixed_math.h"
#include "game/globals.h"
#include "game/memory.h"
#include "render/plot.h"
#include "render/render_line.h"
#include "render/render_polygon.h"
#include "game/records.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#ifdef FA18_NATIVE
#include "render/canvas.h"
#include "game/game_image.h"
#endif

int project_view_point(int16_t x, int16_t y, int16_t depth) {
    int16_t sx, sy;
#ifdef FA18_NATIVE
    if(native_canvas_current()) {
        if(!native_canvas_project(x,y,depth,90,&sx,&sy)) {GAME_REF(ScreenPair, PROJECTED_PAIR)->u00.f00l = 0xffffffffu;return 0;}
        GAME_REF(ScreenPair, PROJECTED_PAIR)->u00.s00.x = sx;GAME_REF(ScreenPair, PROJECTED_PAIR)->u00.s00.y = sy;return 1;
    }
#endif
    if (x >= depth || y >= depth || (int16_t)-x >= depth || (int16_t)-y >= depth) {
        GAME_REF(ScreenPair, PROJECTED_PAIR)->u00.f00l = 0xFFFFFFFFu;
        return 0;
    }
    if (depth <= 0) {
        native_game_image.page.c4.vars.error_code = 0x1B;
        fault_hook();
        return 0;
    }
    sx = (int16_t)((int32_t)x * 160 / depth + 160);
    sy = (int16_t)((int32_t)y * 90 / depth + 90);
    if (sx < 0) sx = 0;
    else if (sx >= 320) sx = 319;
    if (sy < 0) sy = 0;
    else if (sy >= 180) sy = 179;
    sx = (int16_t)(319 - sx);
    sy = (int16_t)(180 - sy);
    if (sy > ((int16_t)native_game_image.page.c4.vars.line_last_row)) {
        GAME_REF(ScreenPair, PROJECTED_PAIR)->u00.f00l = 0xFFFFFFFFu;
        return 0;
    }
    GAME_REF(ScreenPair, PROJECTED_PAIR)->u00.s00.x = (uint16_t)sx;
    GAME_REF(ScreenPair, PROJECTED_PAIR)->u00.s00.y = (uint16_t)sy;
    return 1;
}

int project_view_point_mode(int16_t x, int16_t y, int16_t depth,
                            int16_t mode, int16_t size, int16_t radius) {
    int16_t px, py;
    if (!project_view_point(x, y, depth)) return 0;
    px = GAME_REF(ScreenPair, PROJECTED_PAIR)->u00.s00.x;
    py = GAME_REF(ScreenPair, PROJECTED_PAIR)->u00.s00.y;
    if (mode >= 0) {
        int16_t block = (int16_t)(0x30 >> (mode >= 16 ? 15 : mode));
        int16_t pair = (int16_t)(0x50 >> (mode >= 16 ? 15 : mode));
        if (block >= size) plot_pixel_block(px, py);
        else if (pair >= size) plot_pixel_pair(px, py);
        else plot_pixel(px, py);
        return 1;
    }
    switch (mode) {
    case -1: plot_pixel(px, py); return 1;
    case -2: plot_pixel_pair(px, py); return 1;
    case -3: plot_pixel_block(px, py); return 1;
    case -4: draw_filled_circle(px, py, radius); return 1;
    default: return 1;
    }
}

void draw_display_stream_point(uint32_t stream, int16_t mode,
                               int16_t size, int16_t radius) {
    gaddr point = DISPLAY_VERTEX_BASE + (gaddr)(int32_t)GAME_REF(Shape_w0_w2, stream)->w0;
    native_game_image.page.c4.vars.u5954.current_colour = ((uint16_t)GAME_REF(Shape_w0_w2, stream)->w2);
    project_view_point_mode(GAME_REF(Point3, point)->u00.s00.x, GAME_REF(Point3, point)->u00.s00.y,
                            GAME_REF(Point3, point)->z, mode, size, radius);
}

void draw_fixed_matrix_mark(void) {
    static const int16_t point[3] = { (int16_t)0xE000, 0x3800, (int16_t)0xE000 };
    int16_t result[3];
    int row;
    for (row = 0; row < 3; row++) {
        gaddr m = VIEW_ANGLE_MATRIX + (gaddr)(row * 6);
        uint32_t sum = (uint32_t)((int32_t)point[0] * GAME_REF(MatrixRow, m)->x);
        sum += (uint32_t)((int32_t)point[1] * GAME_REF(MatrixRow, m)->y);
        sum += (uint32_t)((int32_t)point[2] * GAME_REF(MatrixRow, m)->z);
        result[row] = (int16_t)((int32_t)sum >> 8);
    }
    native_game_image.page.c4.vars.u5954.current_colour = 9;
    project_view_point_mode(result[0], result[1], result[2], -4,
                            0, 8);
}

static int16_t shift_word(int16_t value, int16_t count) {
    unsigned bits = (uint16_t)count & 63;
    return bits >= 16 ? 0 : (int16_t)((uint16_t)value << bits);
}

void draw_scaled_view_circle(uint32_t point, int16_t shift, int16_t radius) {
    int16_t x = shift_word(GAME_REF(Point3, point)->u00.s00.x, shift);
    int16_t y = shift_word(GAME_REF(Point3, point)->u00.s00.y, shift);
    int16_t z = shift_word(GAME_REF(Point3, point)->z, shift);
    int16_t ax = x < 0 ? (int16_t)-x : x;
    int16_t ay = y < 0 ? (int16_t)-y : y;
    int16_t az = z < 0 ? (int16_t)-z : z;
    int16_t length = (int16_t)magnitude3(ax, ay, az);
    int16_t shown = 127;
    if (length > 0) {
        uint32_t numerator = (uint32_t)(int32_t)radius;
        uint32_t quotient = numerator / (uint16_t)length;
        shown = quotient > 0xFFFFu ? radius : (int16_t)quotient;
        if (shown > 127) shown = 127;
    }
    project_view_point_mode(x, y, z, -4, 0, shown);
}

void draw_scaled_stream_circle(uint32_t stream, int16_t shift) {
    gaddr point = DISPLAY_VERTEX_BASE + (gaddr)(int32_t)GAME_REF(Shape_w0_w2_w4, stream)->w0;
    native_game_image.page.c4.vars.u5954.current_colour = ((uint16_t)GAME_REF(Shape_w0_w2_w4, stream)->w2);
    draw_scaled_view_circle(point, shift, GAME_REF(Shape_w0_w2_w4, stream)->w4);
}

/* The shape tables ($C2D16C): per kind, byte (x, y, z) offsets for each
 * part and a colour per part; each part's word in SHAPE_POINT_SETS picks
 * its list of word (x, y, z) points. */
#define SHAPE_POINT_SETS 0xC2D03Eu
#define SHAPE_POINT_LISTS 0xC2CEBEu

typedef struct { gaddr offsets, colours; int parts; } ShapeKind;

static ShapeKind shape_kind(int8_t kind) {
    ShapeKind k = {0xC2CF6Eu, 0xC2D001u, 12};
    if (kind <= 1) return k;
    if (kind == 2) { k.colours = 0xC2D00Du; return k; }
    if (kind == 3) { k.offsets = 0xC2CFE3u; k.colours = 0xC2D019u; k.parts = 9; return k; }
    if (kind == 4) { k.offsets = 0xC2CFBCu; k.colours = 0xC2D025u; return k; }
    k.offsets = 0xC2CF95u;
    k.colours = 0xC2D031u;
    return k;
}

/* A view-space point to the screen, or 0 outside the view. */
static int shape_point(int16_t x, int16_t y, int16_t z, int16_t shift, int16_t *sx, int16_t *sy) {
    int16_t vx, vy, vz;
    x = (int16_t)(x >> shift);
    y = (int16_t)(y >> shift);
    z = (int16_t)(z >> shift);
    vx = (int16_t)((int32_t)((uint32_t)((int32_t)GAME_REF(Matrix3, VIEW_ANGLE_MATRIX)->m00 * x) +
                             (uint32_t)((int32_t)GAME_REF(Matrix3, VIEW_ANGLE_MATRIX)->m01 * y) +
                             (uint32_t)((int32_t)GAME_REF(Matrix3, VIEW_ANGLE_MATRIX)->m02 * z)) >> 8);
    vy = (int16_t)((int32_t)((uint32_t)((int32_t)GAME_REF(Matrix3, VIEW_ANGLE_MATRIX)->m10 * x) +
                             (uint32_t)((int32_t)GAME_REF(Matrix3, VIEW_ANGLE_MATRIX)->m11 * y) +
                             (uint32_t)((int32_t)GAME_REF(Matrix3, VIEW_ANGLE_MATRIX)->m12 * z)) >> 8);
    {
        int32_t depth = (int32_t)((uint32_t)((int32_t)GAME_REF(Matrix3, VIEW_ANGLE_MATRIX)->m20 * x) +
                                  (uint32_t)((int32_t)GAME_REF(Matrix3, VIEW_ANGLE_MATRIX)->m21 * y) +
                                  (uint32_t)((int32_t)GAME_REF(Matrix3, VIEW_ANGLE_MATRIX)->m22 * z)) >> 8;
        if (depth <= 0) return 0;
        vz = (int16_t)depth;
    }
#ifdef FA18_NATIVE
    if(native_canvas_current()) return native_canvas_project(vx,vy,vz,89,sx,sy);
#endif
    if (vx > vz || (int16_t)-vx > vz || vy > vz || (int16_t)-vy > vz) return 0;
    *sx = (int16_t)((int32_t)vx * 160 / vz + 160);
    if (*sx < 0) *sx = 0;
    else if (*sx >= 320) *sx = 319;
    *sy = (int16_t)((int32_t)vy * 90 / vz + 90);
    if (*sy < 0) *sy = 0;
    else if (*sy >= 180) *sy = 179;
    *sx = (int16_t)(319 - *sx);
    *sy = (int16_t)(179 - *sy);
    return 1;
}

int draw_shape(int16_t x, int16_t y, int16_t z, uint16_t scale, int8_t kind, int16_t radius, int16_t shift) {
    ShapeKind k = shape_kind(kind);
    int drawn = 0, part;

    native_game_image.page.c4.vars.uB390.sB390.poly_vertices_word = 3;
    for (part = k.parts - 1; part >= 0; part--) {
        gaddr offset = k.offsets + (gaddr)(3 * part), points;
        int16_t px = (int16_t)(x + (int16_t)((int16_t)((int8_t)GAME_REF(Shape_b0_b1_b2, offset)->b0 * scale) >> shift));
        int16_t py = (int16_t)(y + (int16_t)((int16_t)((int8_t)GAME_REF(Shape_b0_b1_b2, offset)->b1 * scale) >> shift));
        int16_t pz = (int16_t)(z + (int16_t)((int16_t)((int8_t)GAME_REF(Shape_b0_b1_b2, offset)->b2 * scale) >> shift));
        uint16_t set = rd_u16(GAME_ADDR(Vars_C2, Vars_C2_base, shape_point_sets) + (gaddr)(2 * part + 2 * scale));
        gaddr out = POLY_VERTICES + 2;
        int visible = 1;

        native_game_image.page.c4.vars.u5954.current_colour = kind ? rd_u8(GAME_ADDR(Shape_b0, k.colours, b0) + (gaddr)part) : 13;
        points = rd_u32(GAME_ADDR(Vars_C2, Vars_C2_base, shape_point_lists) + (gaddr)set);
        do {
            int16_t sx, sy, dx = 0, dy = 0, dz = 0;
            if (kind != 3) {
                dx = GAME_REF(Shape_w0_w2_w4, points)->w0;
                dy = GAME_REF(Shape_w0_w2_w4, points)->w2;
                dz = GAME_REF(Shape_w0_w2_w4, points)->w4;
                points += 6;
            }
            if (!shape_point((int16_t)(dx + px), (int16_t)(dy + py), (int16_t)(dz + pz), shift, &sx, &sy)) {
                visible = 0;
                break;
            }
            GAME_REF(Shape_w0_w2, out)->w0 = (uint16_t)sx;
            GAME_REF(Shape_w0_w2, out)->w2 = (uint16_t)sy;
            out += 4;
        } while (kind != 3 && out < POLY_VERTICES + 14);
        if (!visible) continue;
        if (kind == 0) draw_line(native_game_image.page.c4.vars.uB390.sB390.uB392.sB392.poly_vertices_02_word, native_game_image.page.c4.vars.uB390.sB390.uB392.sB392.uB394.sB394.poly_vertices_04_word, native_game_image.page.c4.vars.uB390.sB390.uB392.sB392.uB394.sB394.poly_vertices_06,
                                 native_game_image.page.c4.vars.poly_vertices_08);
        else if (kind == 3) draw_filled_circle(native_game_image.page.c4.vars.uB390.sB390.uB392.sB392.poly_vertices_02_word, native_game_image.page.c4.vars.uB390.sB390.uB392.sB392.uB394.sB394.poly_vertices_04_word, radius);
        else draw_polygon();
        drawn = 1;
    }
    return drawn;
}
