/* Blitter line drawing. */
#include "render/render_line.h"
#include "render/model_clip.h"
#include "render/chunky.h"

#include "render/clip.h"
#include "game/globals.h"
#include "game/hardware.h"
#include "game/memory.h"
#include "game/records.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include "render/raster.h"
#include "render/canvas.h"
#include "game/game_image.h"
#include "game/stream.h"

#define ROW_BYTES 40

int setup_line(int16_t x0, int16_t y0, int16_t x1, int16_t y1, int16_t last_row,
               int keep_horizontal, int one_dot, LineSetup *line) {
    int16_t dx, rows_left;

    if (y1 == y0) {
        if (!keep_horizontal) return 0;
        line->rows = 0;
        line->row = (int16_t)(y0 + 1);
        if (line->row > last_row) return 0;
        dx = (int16_t)(x1 - x0);
        line->x = x0;
    } else if ((uint16_t)y1 > (uint16_t)y0) {
        line->rows = (int16_t)(y1 - y0 - 1);
        line->row = (int16_t)(y0 + 1);
        if (line->row > last_row) return 0;
        dx = (int16_t)(x1 - x0);
        line->x = x0;
    } else {
        line->rows = (int16_t)(y0 - y1 - 1);
        dx = (int16_t)(x0 - x1);
        line->dx = dx; /* C2FAC2 computes the delta before the last-row rejection. */
        line->row = (int16_t)(y1 + 1);
        if (line->row > last_row) return 0;
        line->x = x1;
    }
    line->offset = (int32_t)(int16_t)(line->row * ROW_BYTES + ((uint16_t)line->x >> 3));
    line->shift = (uint16_t)((line->x & 15) << 12);

    /* Octant: the blitter always steps down; x-major lines step x each dot. */
    line->con1 = (uint16_t)(LINEMODE | (one_dot ? ONEDOT : 0));
    if (dx >= 0) {
        line->x_major = (uint16_t)dx >= (uint16_t)line->rows;
        if (line->x_major) line->con1 |= OCT_SUD;
    } else {
        dx = (int16_t)-dx;
        line->x_major = (uint16_t)dx >= (uint16_t)line->rows;
        line->con1 |= line->x_major ? (OCT_SUD | OCT_AUL) : OCT_SUL;
    }
    line->dx = dx;

    rows_left = (int16_t)(last_row - line->row);
    {
        int16_t major, minor;
        line->clipped = 0;
        if (line->x_major) {
            major = dx;
            minor = line->rows;
            if (minor > rows_left) {
                /* Shorten to the visible fraction, rounding to nearest:
                 * length = 2 * rows_left * dx / rows, halved with round-up. */
                int32_t scaled = (int32_t)((uint32_t)((int32_t)rows_left * dx) * 2u);
                int32_t quotient = scaled / minor;
                uint16_t low = (quotient >= -32768 && quotient <= 32767) ? (uint16_t)quotient
                                                                        : (uint16_t)scaled;
                line->length = (int16_t)(((int16_t)low >> 1) + (low & 1));
                line->clipped = 1;
            } else {
                line->length = major;
            }
        } else {
            major = line->rows;
            minor = dx;
            line->length = major > rows_left ? rows_left : major;
        }
        /* Bresenham terms in the blitter's 4x scale. */
        if ((int32_t)(int16_t)(minor * 4) - (int32_t)(int16_t)(major * 2) < 0) line->con1 |= SIGNFLAG;
        line->error = (int16_t)(minor * 4 - major * 2);
        line->step_minor = (int16_t)(minor * 4);
        line->step_both = (int16_t)(minor * 4 - major * 4);
    }
    line->size = (uint16_t)(((uint16_t)line->length << 6) + 0x42);
    return 1;
}

/* The colour of a line: its own when LINE_COLOUR is non-negative, else the
 * current polygon colour. */
static int colour_bit(int plane_bit) {
    if (((int16_t)((uint16_t)native_game_image.line_style)) >= 0) return (((uint8_t)native_game_image.line_style) >> plane_bit) & 1;
    return ((uint8_t)native_game_image.poly_plane_bits >> plane_bit) & 1;
}

void draw_line(int16_t x0, int16_t y0, int16_t x1, int16_t y1) {
    draw_line_to_row(x0, y0, x1, y1, ((int16_t)native_game_image.line_last_row));
}

void draw_line_to_row(int16_t x0, int16_t y0, int16_t x1, int16_t y1, int16_t last_row) {
    if(native_chunky_hud_line_hidden(x0,y0,x1,y1) && !native_canvas_current()) {
        native_game_image.poly_plane_bits=native_game_image.current_colour;
        return;
    }
    draw_line_to_row_result(x0,y0,x1,y1,last_row);
}

LineDrawResult draw_line_to_row_result(int16_t x0, int16_t y0, int16_t x1, int16_t y1, int16_t last_row) {
    LineSetup line;
    const PlaneTable *planes;
    int bit;

    native_game_image.poly_plane_bits = native_game_image.current_colour;
    if(native_canvas_current()) {
        native_canvas_line(x0,y0,x1,y1);
        /* Screen-only world callers discard the line return. The clipped
         * segment owner below retains its original canonical return instead. */
        if(x0<0 || x0>=320 || x1<0 || x1>=320 || y0<0 || y0>179 || y1<0 || y1>179)
            return (LineDrawResult){0};
        if(!setup_line(x0,y0,x1,y1,last_row,1,0,&line))
            return (uint16_t)y1<(uint16_t)y0?(LineDrawResult){.kind=LINE_DRAW_X_DELTA,.x_delta=line.dx}:
                (LineDrawResult){0};
        return (LineDrawResult){.kind=LINE_DRAW_SIZE,.size=line.size,.step_both=line.step_both};
    }
    if (!setup_line(x0, y0, x1, y1, last_row, 1, 0, &line)) {
        if((uint16_t)y1<(uint16_t)y0)
            return (LineDrawResult){.kind=LINE_DRAW_X_DELTA,.x_delta=line.dx};
        return (LineDrawResult){0};
    }

    planes = ((PlaneTable *)native_game_image.page_plane_table);
    int indexed=0;
    if(native_chunky_current()) {
        uint8_t *addresses[4];for(unsigned c=0;c<4;++c) addresses[c]=planes->plane[c];
        const uint8_t colour=((int16_t)((uint16_t)native_game_image.line_style))>=0?((uint8_t)native_game_image.line_style):(uint8_t)native_game_image.poly_plane_bits;
        indexed=native_chunky_line(addresses,&line,((uint8_t)(native_game_image.line_style >> 16)),colour);
    }
    for(bit=0;!indexed && bit<4;++bit) {
        if(!((((uint8_t)(native_game_image.line_style >> 16))>>bit)&1)) continue;
        native_raster_line(planes->plane[3-bit],&line,
                          colour_bit(bit)?PLANE_SET:PLANE_CLEAR,0);
    }
    /* C2FB4C also returns the signed blitter stride. C20656 retains it as
     * the base of subsequent vertex offsets after a clipped pair draws. */
    return (LineDrawResult){.kind=LINE_DRAW_SIZE,.size=line.size,.step_both=line.step_both};
}

void reset_line_style(void) {
    /* One long write: LINE_PLANES = all four, LINE_COLOUR = -1 (object colour). */
    native_game_image.line_style = 0x000FFFFFu;
}

/* A view-space point on the 320 x 180 view, mirrored as the clipper does;
 * 0 when it is behind or outside the view pyramid. */
static int project_point(Point3 *p, int16_t *x, int16_t *y) {
    int16_t px = p->x, py = p->y, pz = p->z, sx, sy;
    if (pz <= 0 || px > pz || -px > pz || py > pz || -py > pz) return 0;
    sx = (int16_t)((int32_t)px * 0xA0 / pz + 0xA0);
    if (sx < 0) sx = 0; else if (sx >= 0x140) sx = 0x13F;
    sy = (int16_t)((int32_t)py * 0x5A / pz + 0x5A);
    if (sy < 0) sy = 0; else if (sy >= 0xB4) sy = 0xB3;
    *x = (int16_t)(0x13F - sx);
    *y = (int16_t)(0xB3 - sy);
    return 1;
}

int draw_projected_segment(void) {
    if(native_model_clip_current()) {
        const Point3 saved[2]={*(Point3 *)&native_game_image.segment_points,*(Point3 *)&native_game_image.segment_points.x1};
        Point3 points[2]={saved[0],saved[1]};
        if(!native_model_clip_segment(&points[0],&points[1])) return 0;
        const NativeModelClipPlane *plane=native_model_clip_bind(NULL);
        *(Point3 *)&native_game_image.segment_points=points[0];*(Point3 *)&native_game_image.segment_points.x1=points[1];
        const int result=draw_projected_segment();
        *(Point3 *)&native_game_image.segment_points=saved[0];*(Point3 *)&native_game_image.segment_points.x1=saved[1];
        native_model_clip_bind(plane);return result;
    }
    if(native_canvas_current()) {
        int16_t points[6];for(unsigned i=0;i<6;++i) points[i]=(*(GameWord *)((uint8_t *)&(&native_game_image.segment_points)->x0 + (2*i)));
        return native_canvas_segment(points,0);
    }
    int16_t x0, y0, x1, y1;
    if (!project_point(((Point3 *)&native_game_image.segment_points), &x0, &y0) || !project_point(((Point3 *)&native_game_image.segment_points.x1), &x1, &y1)) return 0;
    draw_line(x0, y0, x1, y1);
    return 1;
}

/* ---- a segment clipped to the view pyramid ($C2EE4A) ---------------------- */

typedef struct { int16_t x, y, z; } SegmentPoint;

static SegmentPoint segment_point(Point3 *a) {
    SegmentPoint p;
    p.x = a->x;
    p.y = a->y;
    p.z = a->z;
    return p;
}

/* The truncated crossing with the segment's second point. */
static int enters(void *context, int axis, int side) {
    const int16_t *p = context;
    return !clip_to_view_plane(((Point3 *)&native_game_image.segment_points.x1), p[0], p[1], p[2], axis, side, 0);
}

static int16_t divs_quotient(int32_t dividend, int16_t divisor) {
    int32_t q = dividend / divisor;
    return q == (int16_t)q ? (int16_t)q : (int16_t)dividend;
}

int draw_clipped_segment(void) {
    return draw_clipped_segment_result().drawn;
}

SegmentDrawResult draw_clipped_segment_result(void) {
    if(native_model_clip_current()) {
        const Point3 saved[2]={*(Point3 *)&native_game_image.segment_points,*(Point3 *)&native_game_image.segment_points.x1};
        Point3 points[2]={saved[0],saved[1]};
        if(!native_model_clip_segment(&points[0],&points[1])) return (SegmentDrawResult){0};
        const NativeModelClipPlane *plane=native_model_clip_bind(NULL);
        *(Point3 *)&native_game_image.segment_points=points[0];*(Point3 *)&native_game_image.segment_points.x1=points[1];
        const SegmentDrawResult result=draw_clipped_segment_result();
        *(Point3 *)&native_game_image.segment_points=saved[0];*(Point3 *)&native_game_image.segment_points.x1=saved[1];
        native_model_clip_bind(plane);return result;
    }
    struct NativeWidescreen *canvas=native_canvas_current();
    if(canvas) {
        int16_t points[6];for(unsigned i=0;i<6;++i) points[i]=(*(GameWord *)((uint8_t *)&(&native_game_image.segment_points)->x0 + (2*i)));
        /* C20656 can consume the returned blitter stride as its next vertex
         * base. Preserve the original result and endpoint exchange exactly. */
        native_canvas_bind(NULL);
        NativeChunky *chunky=native_chunky_current();
        if(chunky) ++chunky->semantic_only;
        SegmentDrawResult result=draw_clipped_segment_result();
        if(chunky) --chunky->semantic_only;
        native_canvas_bind(canvas);
        const int drawn=native_canvas_segment(points,1);
        if(!chunky || chunky->presented) result.drawn=drawn;
        return result;
    }
    uint8_t *out = ((uint8_t *)native_game_image.poly_vertex_words);
    int pass;
    SegmentDrawResult result={0};

    for (pass = 0; pass < 2; pass++) {
        SegmentPoint p = segment_point(((Point3 *)&native_game_image.segment_points)), q = segment_point(((Point3 *)&native_game_image.segment_points.x1)), e;
        int16_t pv[3], qv[3], sx, sy;
        int plane;
        result=(SegmentDrawResult){.kind=SEGMENT_DRAW_ENDPOINT_Y,.y=p.y}; /* C2EE60. */
        pv[0] = p.x; pv[1] = p.y; pv[2] = p.z;
        qv[0] = q.x; qv[1] = q.y; qv[2] = q.z;
        switch (clip_edge_end(pv, qv, enters, pv, &plane)) {
        case CLIP_END_POINT: e = p; break;
        case CLIP_END_CROSSING: e = segment_point((&native_game_image.clip_point)); break;
        default: return result;
        }
        result.y=e.y; /* C2F03A loads the accepted crossing, when selected. */
        if (e.z <= 0) {
            native_game_image.error_code = 0x16;
            return result;
        }
        sx = (int16_t)(divs_quotient((int32_t)e.x * 0xA0, e.z) + 0xA0);
        if (sx < 0) sx = 0; else if (sx >= 0x140) sx = 0x13F;
        sy = (int16_t)(divs_quotient((int32_t)e.y * 0x5A, e.z) + 0x5A);
        if (sy < 0) sy = 0; else if (sy >= 0xB4) sy = 0xB3;
        ((GameWord *)out)[0] = (int16_t)(0x13F - sx);
        ((GameWord *)out)[1] = (int16_t)(0xB3 - sy);
        result.kind=SEGMENT_DRAW_SCREEN_Y;result.y=(int16_t)(0xB3-sy);
        out += 4;
        if (!pass) {
            /* The other end next: the two points change places. */
            SegmentPoint first = p;
            native_game_image.segment_points.x0 = q.x; native_game_image.segment_points.y0 = q.y; native_game_image.segment_points.z0 = q.z;
            native_game_image.segment_points.x1 = first.x; native_game_image.segment_points.y1 = first.y; native_game_image.segment_points.z1 = first.z;
        }
    }
    result.line=draw_line_to_row_result(((int16_t)native_game_image.poly_vertex_words[0]), native_game_image.poly_vertex_words[1],
        native_game_image.poly_vertex_words[2], native_game_image.poly_vertex_words[3],((int16_t)native_game_image.line_last_row));
    if(result.line.kind!=LINE_DRAW_NONE) result.kind=SEGMENT_DRAW_LINE;
    result.drawn=1;
    return result;
}
