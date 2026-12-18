/* The bounded screen projection used by the HUD ($C2EC90). */
#include "render/projection.h"
#include "render/model_clip.h"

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
#include "render/canvas.h"
#include "render/widescreen.h"
#include "math/integer.h"
#include "game/game_image.h"
#include "game/stream.h"

/* 1 accepted, 0 refused with the flags clear ($C2EC70/$C2ED6C), -1 refused at
 * $C2EC82, whose MOVE.L #-1 leaves the negative flag that makes a model
 * command stream give up (BLT after the dispatch at $C1F944). */
static int project_view_point_flags(int16_t x, int16_t y, int16_t depth) {
    const Point3 point={x,y,depth};
    if(native_model_clip_distance(&point)<0) return 0;
    int16_t sx, sy;
    if(native_canvas_current()) {
        if(!native_canvas_project(x,y,depth,90,&sx,&sy)) {native_game_image.projected_pair.x = -1;native_game_image.projected_pair.y = -1;return 0;}
        native_game_image.projected_pair.x = sx;native_game_image.projected_pair.y = sy;return 1;
    }
    if (x >= depth || y >= depth || (int16_t)-x >= depth || (int16_t)-y >= depth) {
        native_game_image.projected_pair.x = -1; native_game_image.projected_pair.y = -1;
        return -1;
    }
    if (depth <= 0) {
        native_game_image.error_code = 0x1B;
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
    if (sy > ((int16_t)native_game_image.line_last_row)) {
        native_game_image.projected_pair.x = -1; native_game_image.projected_pair.y = -1;
        return -1;
    }
    native_game_image.projected_pair.x = (uint16_t)sx;
    native_game_image.projected_pair.y = (uint16_t)sy;
    return 1;
}

int project_view_point(int16_t x, int16_t y, int16_t depth) {
    return project_view_point_flags(x, y, depth) > 0;
}

int project_view_point_mode_flags(int16_t x, int16_t y, int16_t depth,
                            int16_t mode, int16_t size, int16_t radius) {
    int16_t px, py;
    int shown = project_view_point_flags(x, y, depth);
    if (shown <= 0) return shown;
    px = native_game_image.projected_pair.x;
    py = native_game_image.projected_pair.y;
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

int project_view_point_mode(int16_t x, int16_t y, int16_t depth,
                            int16_t mode, int16_t size, int16_t radius) {
    return project_view_point_mode_flags(x, y, depth, mode, size, radius) > 0;
}

void draw_fixed_matrix_mark(void) {
    static const int16_t point[3] = { (int16_t)0xE000, 0x3800, (int16_t)0xE000 };
    int16_t result[3];
    int row;
    for (row = 0; row < 3; row++) {
        MatrixRow *m = ((MatrixRow *)&native_game_image.view_angle_matrix) + row;
        uint32_t sum = (uint32_t)((int32_t)point[0] * m->x);
        sum += (uint32_t)((int32_t)point[1] * m->y);
        sum += (uint32_t)((int32_t)point[2] * m->z);
        result[row] = (int16_t)((int32_t)sum >> 8);
    }
    native_game_image.current_colour = 9;
    project_view_point_mode(result[0], result[1], result[2], -4,
                            0, 8);
}

static int16_t shift_word(int16_t value, int16_t count) {
    unsigned bits = (uint16_t)count & 63;
    return bits >= 16 ? 0 : (int16_t)((uint16_t)value << bits);
}

void draw_scaled_view_circle(const Point3 *point_ref, int16_t shift, int16_t radius) {
    int16_t x = shift_word(point_ref->x, shift);
    int16_t y = shift_word(point_ref->y, shift);
    int16_t z = shift_word(point_ref->z, shift);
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

void draw_scaled_stream_circle(StreamPtr stream, int16_t shift) {
    const GameWord *words = (const GameWord *)stream;
    Point3 *point = (Point3 *)(DISPLAY_VERTEX_BASE + (int32_t)words[0]);
    native_game_image.current_colour = (uint16_t)words[1];
    draw_scaled_view_circle(point, shift, words[2]);
}

int16_t native_expiry_circle_radius(uint16_t scale,int16_t distance) {
    if(distance<=0)return 127;
    /* C2D0C6 DIVU.W, ADDI.W, EXT.L, then another DIVU.W. At the
     * final stages the sign-extended numerator overflows the unsigned word
     * quotient; the original retains its dividend and draws a pixel pair. */
    const uint16_t numerator=(uint16_t)(native_divu_word(0x2800u*scale,6)+0x2800u);
    const int16_t radius=(int16_t)native_divu_word((uint32_t)(int32_t)(int16_t)numerator,(uint16_t)distance);
    return radius>127?127:radius;
}

/* The shape tables ($C2D16C): per kind, byte (x, y, z) offsets for each
 * part and a colour per part; each part's word in SHAPE_POINT_SETS picks
 * its list of word (x, y, z) points. */
#define SHAPE_POINT_SETS 0xC2D03Eu
#define SHAPE_POINT_LISTS 0xC2CEBEu

typedef struct { const int8_t *offsets;
 const uint8_t *colours; int parts; } ShapeKind;

static ShapeKind shape_kind(int8_t kind) {
    ShapeKind k = {(const int8_t *)((uint8_t *)&native_game_image.marker_offsets_kind1), ((uint8_t *)&native_game_image.marker_colours_kind1), 12};
    if (kind <= 1) return k;
    if (kind == 2) { k.colours = ((uint8_t *)&native_game_image.marker_colours_kind2); return k; }
    if (kind == 3) { k.offsets = (const int8_t *)((uint8_t *)&native_game_image.marker_offsets_kind3); k.colours = ((uint8_t *)&native_game_image.marker_colours_kind3); k.parts = 9; return k; }
    if (kind == 4) { k.offsets = (const int8_t *)((uint8_t *)&native_game_image.marker_offsets_kind4); k.colours = ((uint8_t *)&native_game_image.marker_colours_kind4); return k; }
    k.offsets = (const int8_t *)((uint8_t *)&native_game_image.marker_offsets_kind5);
    k.colours = ((uint8_t *)&native_game_image.marker_colours_kind5);
    return k;
}

/* A view-space point to the screen, or 0 outside the view. */
static int shape_point(int16_t x, int16_t y, int16_t z, int16_t shift, int16_t *sx, int16_t *sy) {
    int16_t vx, vy, vz;
    const unsigned bits=(uint16_t)shift&63u;
    x=(int16_t)native_asr32(x,bits);y=(int16_t)native_asr32(y,bits);z=(int16_t)native_asr32(z,bits);
    vx = (int16_t)((int32_t)((uint32_t)((int32_t)native_game_image.view_angle_matrix.m[0][0] * x) +
                             (uint32_t)((int32_t)native_game_image.view_angle_matrix.m[0][1] * y) +
                             (uint32_t)((int32_t)native_game_image.view_angle_matrix.m[0][2] * z)) >> 8);
    vy = (int16_t)((int32_t)((uint32_t)((int32_t)native_game_image.view_angle_matrix.m[1][0] * x) +
                             (uint32_t)((int32_t)native_game_image.view_angle_matrix.m[1][1] * y) +
                             (uint32_t)((int32_t)native_game_image.view_angle_matrix.m[1][2] * z)) >> 8);
    {
        int32_t depth = (int32_t)((uint32_t)((int32_t)native_game_image.view_angle_matrix.m[2][0] * x) +
                                  (uint32_t)((int32_t)native_game_image.view_angle_matrix.m[2][1] * y) +
                                  (uint32_t)((int32_t)native_game_image.view_angle_matrix.m[2][2] * z)) >> 8;
        if (depth <= 0) return 0;
        vz = (int16_t)depth;
    }
    NativeWidescreen *canvas=native_canvas_current();
    /* Keep the extra viewport available on expanded canvases. For the
     * original view C2D2E0-C2D32E accepts the whole projected triangle,
     * including edge vertices above/below the current raster. C2FF48 clips
     * the resulting spans; rejecting a single vertex loses an entire shard. */
    if(canvas && (canvas->width>320 || NATIVE_WIDE_HEIGHT>200) &&
       native_canvas_project(vx,vy,vz,89,sx,sy))return 1;
    if(vz<=0)return 0;
    if (vx > vz || (int16_t)-vx > vz || vy > vz || (int16_t)-vy > vz) return 0;
    *sx = (int16_t)((int32_t)vx * 160 / vz + 160);
    if (*sx < 0) *sx = 0;
    else if (*sx >= 320) *sx = 319;
    *sy = (int16_t)((int32_t)vy * 90 / vz + 90);
    if (*sy < 0) *sy = 0;
    else if (*sy >= 180) *sy = 179;
    *sx = (int16_t)(319 - *sx);
    *sy = (int16_t)(179 - *sy);
    if(canvas)native_atmosphere_primitive(&canvas->atmosphere,vx,vy,vz);
    return 1;
}

int draw_shape(int16_t x, int16_t y, int16_t z, uint16_t scale, int8_t kind, int16_t radius, int16_t shift) {
    ShapeKind k = shape_kind(kind);
    int drawn = 0, part;

    native_game_image.poly_vertex_words[0] = 3;
    const unsigned bits=(uint16_t)shift&63u;
    for (part = k.parts - 1; part >= 0; part--) {
        const int8_t *offset_bytes = k.offsets + 3 * part;
        Point3 *points;
        int16_t px=(int16_t)(x+native_asr32((int16_t)(offset_bytes[0]*scale),bits));
        int16_t py=(int16_t)(y+native_asr32((int16_t)(offset_bytes[1]*scale),bits));
        int16_t pz=(int16_t)(z+native_asr32((int16_t)(offset_bytes[2]*scale),bits));
        uint16_t set = native_game_image.shape_point_sets[part + scale];
        Point2 *out = (((Point2 *)(((uint8_t *)native_game_image.poly_vertex_words) + (2))));
        int visible = 1;

        native_game_image.current_colour = kind ? k.colours[part] : 13;
        points = ((Point3 *)*(GamePointer *)((uint8_t *)native_game_image.shape_point_lists + (int32_t)set));
        do {
            int16_t sx, sy, dx = 0, dy = 0, dz = 0;
            if (kind != 3) {
                dx = points->x;
                dy = points->y;
                dz = points->z;
                ++points;
            }
            if (!shape_point((int16_t)(dx + px), (int16_t)(dy + py), (int16_t)(dz + pz), shift, &sx, &sy)) {
                visible = 0;
                break;
            }
            out->x = (uint16_t)sx;
            out->y = (uint16_t)sy;
            ++out;
        } while (kind != 3 && native_address((uint32_t)(uintptr_t)(out)) < POLY_VERTICES + 14);
        if (!visible) continue;
        if (kind == 0) draw_line(native_game_image.poly_vertex_words[1], native_game_image.poly_vertex_words[2], native_game_image.poly_vertex_words[3],
                                 native_game_image.poly_vertex_words[4]);
        else if (kind == 3) draw_filled_circle(native_game_image.poly_vertex_words[1], native_game_image.poly_vertex_words[2], radius);
        else draw_polygon();
        drawn = 1;
    }
    return drawn;
}
