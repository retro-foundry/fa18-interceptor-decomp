#include "math/integer.h"
/* Commands of an object's draw stream. */
#include "render/draw_stream.h"

#include "game/globals.h"
#include "render/plane_tests.h"
#include "render/polygon_clip.h"
#include "render/render_line.h"
#include "render/projection.h"
#include "game/records.h"
#include "game/shapes.h"
#include "render/frame_layouts.h"
#include "render/render_layouts.h"
#include "game/game_vars.h"
#include "render/widescreen.h"
#include <stdio.h>
#include <string.h>
#include <stddef.h>
#include <stdlib.h>
#include "game/game_image.h"
#include "game/stream.h"

typedef struct { int16_t x, y, z; } Vertex;

/* The model frame is native scratch handed in by the caller; `frame` is its base and the offsets below are signed. */
#if defined(FA18_AMIGA)
/* Native scratch values on 020+: use the existing unaligned word/long views.
 * Fixed-size memcpy calls otherwise enter Exec CopyMem for every frame field. */
static int16_t frame_w(const uint8_t *frame, int off) { return (int16_t)native_storage_load16(frame+off); }
static int32_t frame_l(const uint8_t *frame, int off) { return (int32_t)native_storage_load32(frame+off); }
static void frame_store_w(uint8_t *frame, int off, uint16_t v) { native_storage_store16(frame+off,v); }
static void frame_store_l(uint8_t *frame, int off, uint32_t v) { native_storage_store32(frame+off,v); }
#else
static int16_t frame_w(const uint8_t *frame, int off) { int16_t v; memcpy(&v, frame + off, sizeof v); return v; }
static int32_t frame_l(const uint8_t *frame, int off) { int32_t v; memcpy(&v, frame + off, sizeof v); return v; }
static void frame_store_w(uint8_t *frame, int off, uint16_t v) { memcpy(frame + off, &v, sizeof v); }
static void frame_store_l(uint8_t *frame, int off, uint32_t v) { memcpy(frame + off, &v, sizeof v); }
#endif


/* C203D0/C20592 reject their whole command from the second workspace
 * point before emitting any faces. This is the original viewport gate. */
static int reject_square_origin(Vertex corner) {
    const NativeWidescreen *canvas=native_canvas_current();
    /* One corner cannot bound a structure in the added columns or rows.
     * Let C246A0's canvas path clip each emitted face against the camera
     * and final image. Compact 320x200 drawing retains the source gate. */
    if(canvas && (canvas->width>320 || native_canvas_height(canvas)>200)) return 0;
    return corner.x > corner.z || (int16_t)-corner.x > corner.z ||
        corner.y > corner.z || (int16_t)-corner.y > corner.z;
}

static int16_t next_word(StreamPtr *stream) {
    int16_t w = *(const GameWord *)*stream;
    *stream += 2;
    return w;
}

/* The clipper input's first vertex ($C4BF94). */
static uint8_t *clip_vertices(void) { return (uint8_t *)&native_game_image.clip_input.vertex[0]; }
static uint8_t *vertex_at(int16_t offset) { return native_game_image.view_vertex_bytes + (int32_t)offset; }
/* The same vertex as a pointer. WORKSPACES +- 32768 lies inside the image (0xC40390..0xC50390), so no range check is needed. */
static Point3 *workspace_point(int16_t offset) { return (Point3 *)(native_game_image.view_vertex_bytes + (int32_t)offset); }

/* C206FE-C20798 store alternating lanes of fixed-point intermediate points.
 * DIVS overflow preserves the dividend before EXT.L takes its low word. */
static void interpolate_segment_lane(uint8_t *first,uint8_t *last,uint32_t *output,int16_t divisions) {
    int32_t position[3],step[3];
    if(!divisions) { /* Original DIVS divide-by-zero exception. */
        fputs("model interpolation has a zero divisor\n",stderr);abort();
    }
    for(unsigned k=0;k<3;++k) {
        position[k]=(int32_t)((const GameWord *)first)[k]*16;
        int32_t delta=(int32_t)((const GameWord *)last)[k]*16-position[k];
        int32_t quotient=delta/divisions;
        step[k]=quotient<-32768 || quotient>32767?(int16_t)delta:(int16_t)quotient;
    }
    const unsigned count=(uint16_t)(divisions-2)+1u; /* Initial body, then DBRA. */
    for(unsigned i=0;i<count;++i,output+=6) {
        for(unsigned k=0;k<3;++k) {
            position[k]=(int32_t)((uint32_t)position[k]+(uint32_t)step[k]);
            output[k] = (uint32_t)position[k];
        }
    }
}
int draw_interpolated_segments(StreamPtr *stream,uint8_t *frame) {
    uint32_t *const points=(uint32_t *)((uint8_t *)&native_game_image.strip_points);
    DrawFrame *frame_ref = ((DrawFrame *)((frame) - 150));
    frame_ref->result = 0;
    const int16_t divisions=next_word(stream);
    frame_ref->segments_left = divisions;
    for(unsigned lane=0;lane<2;++lane) {
        uint8_t *first=vertex_at(next_word(stream));
        uint8_t *last=vertex_at(next_word(stream));
        interpolate_segment_lane(first,last,points+3*lane,divisions);
    }
    native_game_image.current_colour = next_word(stream);
    const uint32_t *point=points;
    frame_ref->segments_left = (uint16_t)(frame_ref->segments_left-1);
    do {
        for(unsigned k=0;k<6;++k) {
            const int32_t value=(int32_t)point[k];
            /* C207B4-C207D6 round the shifted low word using ASR's carry. */
            (*(GameWord *)((uint8_t *)&(&native_game_image.segment_points)->x0 + (2*k)) = (int16_t)((int16_t)((value>>4)+((uint32_t)value>>3&1u))));
        }
        point+=6;
        frame_ref->result = (uint16_t)(frame_ref->result|draw_clipped_segment());
        frame_ref->segments_left = (uint16_t)(frame_ref->segments_left-1);
    } while(((int16_t)frame_ref->segments_left)>0);
    return frame_ref->result;
}

int draw_stream_circles(StreamPtr *stream,uint8_t *frame) {
    DrawFrame *frame_ref = ((DrawFrame *)((frame) - 150));
frame_ref->result = 0; frame_ref->last_circle = 0;
    while(!frame_ref->last_circle) {
        uint8_t *point=vertex_at(next_word(stream));
        native_game_image.current_colour = (uint16_t)next_word(stream);
        uint16_t radius=(uint16_t)next_word(stream);
        if(radius&0x8000u) { frame_ref->last_circle = 1; radius&=0x7fffu; }
        draw_scaled_view_circle((const Point3 *)point,frame_ref->view_shift,(int16_t)radius);
        frame_ref->result = (uint16_t)(frame_ref->result|(native_game_image.projected_pair.x!=-1 || native_game_image.projected_pair.y!=-1));
    }
    return frame_ref->result;
}

/* A vertex of the transformed workspace, the clipper input or a record's own bank: three words. */
static Vertex get(const uint8_t *a) {
    const Point3 *p = (const Point3 *)a;
    Vertex v;
    v.x = p->x;
    v.y = p->y;
    v.z = p->z;
    return v;
}
static void put(uint8_t *a, Vertex v) {
    Point3 *p = (Point3 *)a;
    p->x = v.x;
    p->y = v.y;
    p->z = v.z;
}

static Vertex minus(Vertex a, Vertex b) {
    Vertex v;
    v.x = (int16_t)(a.x - b.x);
    v.y = (int16_t)(a.y - b.y);
    v.z = (int16_t)(a.z - b.z);
    return v;
}

static Vertex plus(Vertex a, Vertex b) {
    Vertex v;
    v.x = (int16_t)(a.x + b.x);
    v.y = (int16_t)(a.y + b.y);
    v.z = (int16_t)(a.z + b.z);
    return v;
}

/* The next vertex's offset from `a`, less `a`: the edge from a vertex to
 * the one after it. */
static Vertex edge_after(const uint8_t *a) { return minus(get(a + 6), get(a)); }

/* C20656-C206E2. The face predicate counts rejection but never suppresses
 * the following pairs. Their depth gate is zero AND, not a sign test. */
int draw_tested_segment_pairs(StreamPtr *stream,uint8_t *frame) {
    DrawFrame *frame_ref2 = ((DrawFrame *)((frame) - 150));
    for(unsigned point=0;point<3;++point)
        put(clip_vertices()+6*point,get(vertex_at(next_word(stream))));
        frame_ref2->tested = (uint16_t)(frame_ref2->tested+1);
    const uint16_t kind=(uint16_t)((const GameWord *)*stream)[1];   /* the long's low word is the stream's second */
    *stream+=4;
    int16_t eye[3];
    for(unsigned axis=0;axis<3;++axis) eye[axis]=frame_w(frame, (int)offsetof(DrawFrame, eye) - 150 + 2*(int)axis);
    if(!face_test_passes(kind,((uint8_t *)(uintptr_t)(frame_ref2->test_table)),stream,eye))
        frame_ref2->failed = (uint16_t)(frame_ref2->failed+1);
    native_game_image.current_colour = next_word(stream);
    frame_ref2->pairs_left = next_word(stream);
    uint8_t *pair_base=native_game_image.view_vertex_bytes;   /* a game address: a drawn segment's step replaces it below, as the register did */
    for(;;) {
        const int16_t count=frame_ref2->pairs_left;
        frame_ref2->pairs_left = (uint16_t)(count-1);
        /* SUBQ/BLT uses signed overflow: 8000 -> 7FFF still exits. */
        if(count<=0) break;
        const Vertex first=get((pair_base+(int32_t)next_word(stream)));
        const Vertex second=get((pair_base+(int32_t)next_word(stream)));
        put((uint8_t *)&native_game_image.segment_points,first);put((uint8_t *)&native_game_image.segment_points.x1,second);
        if(!((uint16_t)first.z & (uint16_t)second.z)) {
            SegmentDrawResult result=draw_clipped_segment_result();
            if(result.line.kind==LINE_DRAW_SIZE)
                pair_base=(uint8_t *)(uintptr_t)(int32_t)result.line.step_both;
        }
    }
    return 1;
}

/* ---- segments ------------------------------------------------------------ */

static int selected_segment(StreamPtr *stream, int clipped) {
    uint16_t depth0, depth1;
    native_game_image.line_style = 0xFFFFFFFFu;
    Point3 *first_ref = workspace_point(next_word(stream));
    native_game_image.segment_points.x0 = first_ref->x; native_game_image.segment_points.y0 = first_ref->y;
    depth0 = ((uint16_t)first_ref->z);
    native_game_image.segment_points.z0 = depth0;
    Point3 *second_ref = workspace_point(next_word(stream));
    native_game_image.segment_points.x1 = second_ref->x; native_game_image.segment_points.y1 = second_ref->y;
    depth1 = ((uint16_t)second_ref->z);
    native_game_image.current_colour = (uint16_t)next_word(stream);
    if ((int16_t)(depth0 & depth1) < 0) return 0;
    native_game_image.segment_points.z1 = depth1;
    return clipped ? draw_clipped_segment() : draw_projected_segment();
}

int draw_selected_segment(StreamPtr *stream) {
    return selected_segment(stream, 0);
}
int draw_selected_segment_clipped(StreamPtr *stream) {
    return selected_segment(stream, 1);
}

int draw_selected_segment_near(StreamPtr *stream) {
    if (native_game_image.projection_y >= -0xC0) {
        *stream += 6;
        return 0;
    }
    return selected_segment(stream, 1);
}

int draw_segment_pairs(StreamPtr *stream) {
    int drawn = 0, last = 0;
    native_game_image.line_style = 0xFFFFFFFFu;
    native_game_image.current_colour = (uint16_t)next_word(stream);
    while (!last) {
        int16_t a = next_word(stream), b = next_word(stream);
        uint8_t *va;
        if (b < 0) {
            last = 1;
            b &= 0x7FFF;
        }
        va = vertex_at(a);
        put((uint8_t *)&native_game_image.segment_points, get(va));
        Point3 *vb_ref = workspace_point(b);
        native_game_image.segment_points.x1 = vb_ref->x; native_game_image.segment_points.y1 = vb_ref->y;
        if ((int16_t)(((uint16_t)workspace_point(a)->z) & ((uint16_t)vb_ref->z)) < 0) continue; /* both behind */
        native_game_image.segment_points.z1 = ((uint16_t)vb_ref->z);
        drawn |= draw_clipped_segment();
    }
    return drawn;
}

int draw_segment_pairs_near(StreamPtr *stream) {
    if (native_game_image.projection_y < -0xC0) return draw_segment_pairs(stream);
    while (next_word(stream) >= 0) {}
    return 0;
}

int draw_segment_run(StreamPtr *stream) {
    uint16_t head = (uint16_t)next_word(stream);
    int16_t count = (int16_t)(head >> 8);
    uint8_t *v = vertex_at(next_word(stream));
    int drawn = 0;
    native_game_image.current_colour = head & 0x3F;
    do {
        put((uint8_t *)&native_game_image.segment_points, get(v));
        put((uint8_t *)&native_game_image.segment_points.x1, get(v + 6));
        v += 12;
        drawn |= draw_clipped_segment();
    } while (--count > 0);
    return drawn;
}

int draw_offset_segments(StreamPtr *stream) {
    int16_t base;
    int drawn = 0, last = 0;
    Vertex shift;
    native_game_image.current_colour = (uint16_t)next_word(stream);
    base = next_word(stream);
    shift = edge_after(vertex_at(base));
    while (!last) {
        int16_t a = next_word(stream), b;
        if (*(const GameWord *)*stream < 0) last = 1;
        b = (int16_t)(next_word(stream) & 0x7FFF);
        put((uint8_t *)&native_game_image.segment_points, minus(get(vertex_at(a)), shift));
        put((uint8_t *)&native_game_image.segment_points.x1, minus(get(vertex_at(b)), shift));
        drawn |= draw_clipped_segment();
    }
    return drawn;
}

/* ---- faces --------------------------------------------------------------- */

/* The clipper input header for four corners; returns where they go. */
static uint8_t *four_corners(void) {
    native_game_image.clip_input.shift = 0;
    native_game_image.clip_input.count = 4;
    return clip_vertices();
}

static int parallelogram(StreamPtr *stream, uint16_t planes, uint16_t colour, uint16_t complement) {
    uint8_t *v;
    uint8_t *in;
    Vertex p0, p1, p2, p3;
    native_game_image.line_style = (native_game_image.line_style & 0xFFFFu) | ((uint32_t)(uint16_t)(planes) << 16);
    native_game_image.line_style = (native_game_image.line_style & 0xFFFF0000u) | (uint16_t)(colour);
    native_game_image.poly_complement = (native_game_image.poly_complement & 0xFFFFu) | ((uint32_t)(uint16_t)(complement) << 16);
    native_game_image.poly_complement = (native_game_image.poly_complement & 0xFFFF0000u) | (uint16_t)(0);
    native_game_image.current_colour = (uint16_t)next_word(stream);
    v = vertex_at(next_word(stream));
    in = four_corners();
    p0 = get(v);
    p1 = get(v + 6);
    p2 = get(v + 12);
    p3 = minus(p2, minus(p1, p0));
    put(in, p0);
    put(in + 6, p1);
    put(in + 12, p2);
    if ((int16_t)(p0.z & p1.z & p2.z & p3.z) < 0) return 0;
    put(in + 18, p3);
    return clip_and_draw_polygon();
}

int draw_parallelogram_face(StreamPtr *stream) { return parallelogram(stream, 8, 8, 0); }
int draw_parallelogram_face_2(StreamPtr *stream) { return parallelogram(stream, 2, 0, 2); }

int draw_parallelogram_face_near(StreamPtr *stream) {
    uint8_t *v;
    uint8_t *in;
    Vertex p0, p1, p2, p3;
    native_game_image.current_colour = (uint16_t)next_word(stream);
    v = vertex_at(next_word(stream));
    if (native_game_image.projection_y < -0x80) return 0;
    in = four_corners();
    p0 = get(v);
    p1 = get(v + 6);
    p2 = get(v + 12);
    p3 = minus(p2, minus(p1, p0));
    put(in, p0);
    put(in + 6, p1);
    put(in + 12, p2);
    put(in + 18, p3);
    /* The original's offsets run past the corners (from the fourth). */
    if ((int16_t)(p3.z & ((uint16_t)*(const GameWord *)(in + 28)) & ((uint16_t)*(const GameWord *)(in + 34)) & ((uint16_t)*(const GameWord *)(in + 40))) < 0) return 0;
    return clip_and_draw_polygon();
}

int draw_offset_face(StreamPtr *stream) {
    int16_t a, b, c, d;
    uint8_t *in;
    Vertex vb, vc, vd, p3;
    native_game_image.current_colour = (uint16_t)next_word(stream);
    a = next_word(stream);
    b = next_word(stream);
    c = next_word(stream);
    d = next_word(stream);
    in = four_corners();
    vb = get(vertex_at(b));
    vc = get(vertex_at(c));
    vd = get(vertex_at(d));
    p3 = minus(vd, edge_after(vertex_at(a)));
    put(in, vb);
    put(in + 6, vc);
    put(in + 12, vd);
    put(in + 18, p3);
    if ((int16_t)(vb.z & vc.z & vd.z & p3.z) < 0) return 0;
    return clip_and_draw_polygon();
}

int draw_mixed_face(StreamPtr *stream) {
    int16_t a, b, c;
    uint8_t *in;
    Vertex va, vc, shift, p1, p2;
    native_game_image.current_colour = (uint16_t)next_word(stream);
    a = next_word(stream);
    in = four_corners();
    va = get(vertex_at(a));
    b = next_word(stream);
    shift = edge_after(vertex_at(b));
    p1 = minus(va, shift);
    c = next_word(stream);
    vc = get(vertex_at(c));
    p2 = minus(vc, shift);
    put(in, va);
    put(in + 6, p1);
    put(in + 12, p2);
    put(in + 18, vc);
    if ((int16_t)(va.z & p1.z & p2.z & vc.z) < 0) return 0;
    return clip_and_draw_polygon();
}

/* ---- derived points ------------------------------------------------------ */

static void parallelograms_at(uint8_t *v) {
    Vertex p0 = get(v), p1 = get(v + 6), p2 = get(v + 12), p3 = get(v + 18);
    Vertex d = minus(p0, p1), e = minus(p2, p1);
    put(v + 24, plus(p2, d));
    put(v + 30, plus(p3, d));
    put(v + 36, plus(p3, e));
    put(v + 42, plus(plus(p3, e), d));
}

void extend_parallelograms(StreamPtr *stream) { parallelograms_at(vertex_at(next_word(stream))); }

static Vertex scaled_edge(Vertex b, int16_t shift) {
    int s = shift < 0 ? (int16_t)-shift : shift;
    s &= 63;
    if (shift >= 0) {
        b.x = (int16_t)(s >= 16 ? 0 : (uint16_t)b.x << s);
        b.y = (int16_t)(s >= 16 ? 0 : (uint16_t)b.y << s);
        b.z = (int16_t)(s >= 16 ? 0 : (uint16_t)b.z << s);
    } else {
        b.x = (int16_t)(s >= 16 ? (b.x < 0 ? -1 : 0) : b.x >> s);
        b.y = (int16_t)(s >= 16 ? (b.y < 0 ? -1 : 0) : b.y >> s);
        b.z = (int16_t)(s >= 16 ? (b.z < 0 ? -1 : 0) : b.z >> s);
    }
    return b;
}

void extend_parallelograms_scaled(StreamPtr *stream) {
    uint8_t *v = vertex_at(next_word(stream));
    int16_t shift = next_word(stream);
    Vertex q1 = get(v + 6), q2 = get(v + 12), q3 = get(v + 18);
    Vertex a = minus(q1, q2), b = scaled_edge(minus(q2, q3), shift);
    Vertex p8 = minus(q3, b);
    put(v + 48, p8);
    put(v + 54, minus(p8, a));
    parallelograms_at(v);
}

static void six_point_block_at(uint8_t *v) {
    Vertex p0 = get(v), p1 = get(v + 6), p2 = get(v + 12), p5 = get(v + 30);
    Vertex edge = minus(p0, p1);
    for(unsigned i = 0; i < 4; ++i) put(v + 36 + 6*i, plus(get(v + 12 + 6*i), edge));
    Vertex p10 = plus(p5, minus(p2, p1));
    put(v + 60, p10);
    put(v + 66, plus(p10, edge));
}

void extend_six_point_block(StreamPtr *stream) {
    six_point_block_at(vertex_at(next_word(stream))); /* C20FC4-C21050. */
}

void extend_six_point_block_scaled(StreamPtr *stream) {
    uint8_t *v = vertex_at(next_word(stream));
    int16_t shift = next_word(stream);
    Vertex p2 = get(v + 12), p3 = get(v + 18), p4 = get(v + 24);
    Vertex p12 = minus(p4, scaled_edge(minus(p3, p4), shift));
    put(v + 72, p12);
    put(v + 78, minus(p12, minus(p2, p3)));
    six_point_block_at(v); /* C20F78-C20FC2 continues at C20FCC. */
}

/* ---- grids of segments ---------------------------------------------------- */

static Vertex half(Vertex v) {
    Vertex h;
    h.x = (int16_t)(v.x >> 1);
    h.y = (int16_t)(v.y >> 1);
    h.z = (int16_t)(v.z >> 1);
    return h;
}

static void segment(Vertex a, Vertex b, int *drawn) {
    put((uint8_t *)&native_game_image.segment_points, a);
    put((uint8_t *)&native_game_image.segment_points.x1, b);
    *drawn |= draw_clipped_segment();
}

int draw_segment_grid(StreamPtr *stream) {
    uint8_t *q;
    int16_t rows;
    Vertex u, v;
    int drawn = 0;

    native_game_image.line_style = (native_game_image.line_style & 0xFFFFu) | ((uint32_t)(uint16_t)(0x0F) << 16);
    native_game_image.line_style = (native_game_image.line_style & 0xFFFF0000u) | (uint16_t)(0xFFFF);
    native_game_image.poly_complement = (native_game_image.poly_complement & 0xFFFFu) | ((uint32_t)(uint16_t)(0) << 16);
    native_game_image.poly_complement = (native_game_image.poly_complement & 0xFFFF0000u) | (uint16_t)(0);
    native_game_image.current_colour = (uint16_t)next_word(stream);
    q = vertex_at(next_word(stream)) + 12;
    rows = next_word(stream);
    u = minus(get(q - 12), get(q));
    v = minus(get(q - 6), get(q));
    for (;;) {
        int16_t columns = next_word(stream);
        Vertex along = {0, 0, 0};
        for (;;) {
            Vertex a = half(along);
            segment(plus(get(q), a), plus(plus(get(q), v), a), &drawn);
            if (--columns <= 0) break;
            along = plus(along, u);
        }
        if (--rows <= 0) break;
        q += 6;
    }
    return drawn;
}

int draw_segment_lattice(StreamPtr *stream) {
    uint8_t *q;
    int16_t count, n;
    Vertex u, v, far, along;
    int drawn = 0;

    native_game_image.line_style = (native_game_image.line_style & 0xFFFFu) | ((uint32_t)(uint16_t)(0x0F) << 16);
    native_game_image.line_style = (native_game_image.line_style & 0xFFFF0000u) | (uint16_t)(0xFFFF);
    native_game_image.poly_complement = (native_game_image.poly_complement & 0xFFFFu) | ((uint32_t)(uint16_t)(0) << 16);
    native_game_image.poly_complement = (native_game_image.poly_complement & 0xFFFF0000u) | (uint16_t)(0);
    native_game_image.current_colour = (uint16_t)next_word(stream);
    q = vertex_at(next_word(stream)) + 12;
    count = next_word(stream);
    u = minus(get(q - 12), get(q));
    v = minus(get(q - 6), get(q));
    far = plus(minus(get(q), half(v)), u);
    /* Lines across v, then lines across u from the far corner. */
    along.x = along.y = along.z = 0;
    for (n = count;;) {
        Vertex s0 = plus(get(q), half(along));
        segment(s0, plus(s0, u), &drawn);
        if (--n <= 0) break;
        along = plus(along, v);
    }
    along.x = along.y = along.z = 0;
    for (n = count;;) {
        Vertex s0 = minus(far, half(along));
        segment(s0, minus(s0, u), &drawn);
        if (--n <= 0) break;
        along = plus(along, v);
    }
    return drawn;
}

/* ---- more derived points --------------------------------------------------- */

void offset_block_copies(StreamPtr *stream) {
    uint8_t *base = vertex_at(next_word(stream));
    uint8_t *ref = vertex_at(*(const GameWord *)*stream);
    int k, i;
    *stream += 2;
    for (k = 0; k < 3; k++) {
        Vertex d = minus(get(ref + 6 * k), get(base));
        for (i = 1; i <= 5; i++) put(base + 0xB4 + 0x1E * k + 6 * (i - 1), plus(get(base + 6 * i), d));
    }
    *stream += 2 + (int32_t)*(const GameWord *)*stream;
}

void extend_block_scaled(StreamPtr *stream) {
    uint8_t *v = vertex_at(next_word(stream));
    int16_t shift = next_word(stream);
    Vertex q1 = get(v + 6), q2 = get(v + 12), q3 = get(v + 18), b = minus(q2, q3), f;
    int s = (shift < 0 ? (int16_t)-shift : shift) & 63;
    if (shift >= 0) {
        b.x = (int16_t)(s >= 16 ? 0 : (uint16_t)b.x << s);
        b.y = (int16_t)(s >= 16 ? 0 : (uint16_t)b.y << s);
        b.z = (int16_t)(s >= 16 ? 0 : (uint16_t)b.z << s);
    } else {
        b.x = (int16_t)(s >= 16 ? (b.x < 0 ? -1 : 0) : b.x >> s);
        b.y = (int16_t)(s >= 16 ? (b.y < 0 ? -1 : 0) : b.y >> s);
        b.z = (int16_t)(s >= 16 ? (b.z < 0 ? -1 : 0) : b.z >> s);
    }
    put(v + 0x3C, minus(q3, b));
    put(v + 0x36, plus(q3, minus(q2, q1)));
    put(v + 0x42, plus(get(v + 0x2A), minus(get(v + 0x1E), get(v + 0x24))));
    put(v + 0x48, plus(get(v + 0x42), minus(get(v + 0x30), get(v + 0x24))));
    f = minus(get(v + 0x18), get(v + 0x24));
    put(v + 0x4E, plus(get(v + 0x1E), f));
    put(v + 0x54, plus(get(v + 0x30), f));
    put(v + 0x5A, plus(get(v + 0x2A), f));
    put(v + 0x60, plus(get(v + 0x42), f));
    put(v + 0x66, plus(get(v + 0x48), f));
}

/* ---- more faces ------------------------------------------------------------ */

int draw_side_face(StreamPtr *stream) {
    ModelBound *bound = (ModelBound *)native_game_image.bound_record;
    uint8_t *in = clip_vertices();
    uint8_t *v;
    int16_t a, b, first, second, shift = (int16_t)(bound->detail_levels & 15), grid = native_game_image.bound_shift;
    int16_t ax, az, ex, ez;
    int side, flagged, first_path;
    Vertex p0;

    native_game_image.clip_input.count = 3; /* the shift word is left as it was */
    native_game_image.current_colour = (uint16_t)next_word(stream);
    a = next_word(stream);
    b = next_word(stream);
    flagged = b < 0;
    b &= 0x7FFF;
    ax = (*(GameWord *)((uint8_t *)&bound->hull_x + ((int32_t)a)));
    az = (*(GameWord *)((uint8_t *)&bound->hull_z + ((int32_t)a)));
    ex = (int16_t)(ax - (*(GameWord *)((uint8_t *)&bound->hull_x + ((int32_t)b))));
    ez = (int16_t)(az - (*(GameWord *)((uint8_t *)&bound->hull_z + ((int32_t)b))));
    /* Which side of the edge a..b the eye is on. */
    ax = (int16_t)((ax >> shift) + native_game_image.bound_offset_x[0]);
    az = (int16_t)((az >> shift) + ((int16_t)((uint16_t)native_game_image.bound_offset_x[2])));
    ax = (int16_t)((uint16_t)ax << (grid & 15)) ;
    az = (int16_t)((uint16_t)az << (grid & 15));
    if ((grid & 63) >= 16) ax = az = 0;
    ax = (int16_t)(ax + native_game_image.projection_words[0]);
    az = (int16_t)(az + native_game_image.projection_words[2]);
    side = native_add_sign32((int32_t)ax * ex,(int32_t)az * ez) >= 0 ? 1 : -1; /* BGE after ADD.L: the true sign */
    first = next_word(stream);
    p0 = get(vertex_at(first));
    put(in, p0);
    second = next_word(stream);
    v = vertex_at(second);
    first_path = (side >= 0) != flagged;
    if (first_path) {
        Vertex p1 = get(v), p2 = get(v + 12);
        put(in + 6, p1);
        put(in + 12, p2);
        if ((int16_t)(p0.z & p1.z & p2.z) < 0) return 0;
    } else {
        Vertex q0 = get(v), q1 = get(v + 6), p2 = minus(get(v + 12), minus(q1, q0));
        put(in + 6, q1);
        put(in + 12, p2);
        if ((int16_t)(p2.z & p0.z & q1.z) < 0) return 0;
    }
    return clip_and_draw_polygon();
}

int draw_quad_list(StreamPtr *stream) {
    int drawn = 0;
    native_game_image.current_colour = 12;
    native_game_image.line_style = (native_game_image.line_style & 0xFFFFu) | ((uint32_t)(uint16_t)(8) << 16);
    native_game_image.line_style = (native_game_image.line_style & 0xFFFF0000u) | (uint16_t)(8);
    native_game_image.poly_complement = (native_game_image.poly_complement & 0xFFFFu) | ((uint32_t)(uint16_t)(0) << 16);
    native_game_image.poly_complement = (native_game_image.poly_complement & 0xFFFF0000u) | (uint16_t)(0);
    native_game_image.clip_input.shift = 0; native_game_image.clip_input.count = 4;
    for (;;) {
        int16_t o[4];
        uint8_t *in = clip_vertices();
        uint16_t behind = 0xFFFF;
        int k;
        o[0] = next_word(stream);
        if (o[0] < 0) break;
        for (k = 1; k < 4; k++) o[k] = next_word(stream);
        for (k = 0; k < 4; k++, in += 6) {
            Vertex p = get(vertex_at(o[k]));
            put(in, p);
            behind &= (uint16_t)p.z;
        }
        if ((int16_t)behind < 0) continue;
        drawn |= clip_and_draw_polygon();
    }
    return drawn;
}

int draw_quad_strip(StreamPtr *stream) {
    uint8_t *q;
    int16_t count;
    Vertex a, b;
    int drawn = 0;

    native_game_image.line_style = (native_game_image.line_style & 0xFFFFu) | ((uint32_t)(uint16_t)(2) << 16);
    native_game_image.line_style = (native_game_image.line_style & 0xFFFF0000u) | (uint16_t)(0);
    native_game_image.poly_complement = (native_game_image.poly_complement & 0xFFFFu) | ((uint32_t)(uint16_t)(2) << 16);
    native_game_image.poly_complement = (native_game_image.poly_complement & 0xFFFF0000u) | (uint16_t)(0);
    q = vertex_at(next_word(stream)) + 18;
    count = next_word(stream);
    {
        Vertex p0 = get(q - 18), p1 = get(q - 12), p3 = get(q), d = minus(p1, p3);
        Vertex tripled;
        tripled.x = (int16_t)((int16_t)(d.x * 3) >> 1);
        tripled.y = (int16_t)((int16_t)(d.y * 3) >> 1);
        tripled.z = (int16_t)((int16_t)(d.z * 3) >> 1);
        a = plus(tripled, minus(p0, p3));
        b = minus(get(q - 6), p3);
    }
    native_game_image.clip_input.shift = 0; native_game_image.clip_input.count = 4;
    for (;;) {
        Vertex p = get(q);
        put((uint8_t *)&native_game_image.clip_input.vertex[0], p);
        put((uint8_t *)&native_game_image.clip_input.vertex[1], plus(p, a));
        put((uint8_t *)&native_game_image.clip_input.vertex[2], plus(plus(p, b), a));
        put((uint8_t *)&native_game_image.clip_input.vertex[3], plus(p, b));
        drawn |= clip_and_draw_polygon();
        if (--count <= 0) break;
        q += 6;
    }
    return drawn;
}

/* ---- grids of faces -------------------------------------------------------- */

static int grid_face(Vertex p0, Vertex p1, Vertex p2, Vertex p3) {
    native_game_image.clip_input.shift = 0; native_game_image.clip_input.count = 4;
    put((uint8_t *)&native_game_image.clip_input.vertex[0], p0);
    put((uint8_t *)&native_game_image.clip_input.vertex[1], p1);
    put((uint8_t *)&native_game_image.clip_input.vertex[2], p2);
    put((uint8_t *)&native_game_image.clip_input.vertex[3], p3);
    return clip_and_draw_polygon();
}

static int face_grid(StreamPtr *stream) {
    uint8_t *q;
    int16_t rows;
    Vertex u, v, w;
    int drawn = 0;

    q = vertex_at(next_word(stream)) + 18;
    rows = next_word(stream);
    u = minus(get(q - 18), get(q));
    v = minus(get(q - 12), get(q));
    w = minus(get(q - 6), get(q));
    for (;;) {
        int16_t columns = next_word(stream);
        Vertex along = {0, 0, 0};
        for (;;) {
            Vertex a = half(along), p = plus(get(q), a), r = plus(plus(get(q), w), a);
            drawn |= grid_face(p, plus(p, u), plus(r, u), r);
            if (--columns <= 0) break;
            along = plus(along, v);
        }
        if (--rows <= 0) break;
        q += 6;
    }
    return drawn;
}

int draw_face_grid(StreamPtr *stream) {
    native_game_image.current_colour = 0x0D;
    native_game_image.line_style = (native_game_image.line_style & 0xFFFFu) | ((uint32_t)(uint16_t)(2) << 16);
    native_game_image.line_style = (native_game_image.line_style & 0xFFFF0000u) | (uint16_t)(0);
    native_game_image.poly_complement = (native_game_image.poly_complement & 0xFFFFu) | ((uint32_t)(uint16_t)(2) << 16);
    native_game_image.poly_complement = (native_game_image.poly_complement & 0xFFFF0000u) | (uint16_t)(0);
    return face_grid(stream);
}

int draw_face_grid_plain(StreamPtr *stream) {
    native_game_image.line_style = 0x000FFFFF;
    native_game_image.current_colour = (uint16_t)next_word(stream);
    return face_grid(stream);
}

static int lattice_face(Vertex p0, Vertex p1, Vertex p2, Vertex p3,
                        const LatticeFaceHooks *hooks, int back, Vertex along) {
    int drawn;
    native_game_image.clip_input.shift = 0; native_game_image.clip_input.count = 4;
    put((uint8_t *)&native_game_image.clip_input.vertex[0], p0);
    put((uint8_t *)&native_game_image.clip_input.vertex[1], p1);
    put((uint8_t *)&native_game_image.clip_input.vertex[2], p2);
    put((uint8_t *)&native_game_image.clip_input.vertex[3], p3);
    if (hooks && hooks->before) {
        int16_t v[3] = {along.x, along.y, along.z};
        hooks->before(back, v, hooks->context);
    }
    drawn = clip_and_draw_polygon();
    if (hooks && hooks->after) hooks->after(back, drawn, hooks->context);
    return drawn;
}

static int face_lattice(StreamPtr *stream, const LatticeFaceHooks *hooks) {
    uint8_t *p2a;
    int16_t count, n;
    Vertex u, v, h, far1, far2, along;
    int drawn = 0;

    p2a = vertex_at(next_word(stream)) + 12;
    count = next_word(stream);
    u = minus(get(p2a - 12), get(p2a));
    v = minus(get(p2a - 6), get(p2a));
    h = half(v);
    far1 = plus(minus(get(p2a), h), u);
    far2 = plus(minus(get(p2a + 6), h), u);
    along.x = along.y = along.z = 0;
    for (n = count;;) {
        Vertex a = half(along), p = plus(get(p2a), a), r = plus(get(p2a + 6), a);
        drawn |= lattice_face(p, plus(p, u), plus(r, u), r, hooks, 0, along);
        if (--n <= 0) break;
        along = plus(along, v);
    }
    /* The faces back from the far edge are drawn, but not counted. */
    along.x = along.y = along.z = 0;
    for (n = count;;) {
        Vertex a = half(along), p = minus(far1, a), r = minus(far2, a);
        lattice_face(p, minus(p, u), minus(r, u), r, hooks, 1, along);
        if (--n <= 0) break;
        along = plus(along, v);
    }
    return drawn;
}

int draw_face_lattice_with_hooks(StreamPtr *stream, const LatticeFaceHooks *hooks) {
    native_game_image.current_colour = 0x0D;
    native_game_image.line_style = (native_game_image.line_style & 0xFFFFu) | ((uint32_t)(uint16_t)(2) << 16);
    native_game_image.line_style = (native_game_image.line_style & 0xFFFF0000u) | (uint16_t)(0);
    native_game_image.poly_complement = (native_game_image.poly_complement & 0xFFFFu) | ((uint32_t)(uint16_t)(2) << 16);
    native_game_image.poly_complement = (native_game_image.poly_complement & 0xFFFF0000u) | (uint16_t)(0);
    return face_lattice(stream, hooks);
}

int draw_face_lattice_plain_with_hooks(StreamPtr *stream, const LatticeFaceHooks *hooks) {
    native_game_image.line_style = 0x000FFFFF;
    native_game_image.current_colour = (uint16_t)next_word(stream);
    return face_lattice(stream, hooks);
}

int draw_face_lattice(StreamPtr *stream) {
    return draw_face_lattice_with_hooks(stream, 0);
}

int draw_face_lattice_plain(StreamPtr *stream) {
    return draw_face_lattice_plain_with_hooks(stream, 0);
}

int draw_block_face(StreamPtr *stream) {
    uint8_t *block;
    uint8_t *in = clip_vertices();
    Vertex side, across, p;

    native_game_image.current_colour = (uint16_t)next_word(stream);
    block = vertex_at(next_word(stream));
    if (native_game_image.projection_y < -0x80) return 0;
    native_game_image.clip_input.shift = 0;
    native_game_image.clip_input.count = 4;
    side = edge_after(block);
    across = edge_after(block + 6);
    p = get(block + 18);
    put(in, p);
    p = plus(p, side);
    put(in + 6, p);
    p = plus(p, across);
    put(in + 12, p);
    p = minus(p, side);
    put(in + 18, p);
    /* Every corner behind the eye: nothing. */
    {   /* the four corners are consecutive 6-byte points; their z words are the +4, +10, +16 and +22 reads */
        const Point3 *corner = (const Point3 *)((uint8_t *)&native_game_image.clip_input.vertex[0]);
        if ((int16_t)(corner[0].z & corner[1].z & corner[2].z & corner[3].z) < 0) return 0;
    }
    return clip_and_draw_polygon();
}

int draw_offset_run(StreamPtr *stream) {
    uint16_t head = (uint16_t)next_word(stream);
    int16_t count = (int16_t)(head >> 8);
    Vertex shift;
    uint8_t *points;
    int drawn = 0;

    native_game_image.current_colour = head & 0x3F;
    shift = edge_after(vertex_at(next_word(stream)));
    points = vertex_at(next_word(stream));
    do {
        put((uint8_t *)&native_game_image.segment_points, minus(get(points), shift));
        put((uint8_t *)&native_game_image.segment_points.x1, minus(get(points + 6), shift));
        points += 12;
        drawn |= draw_clipped_segment();
    } while (--count > 0);
    return drawn;
}

int draw_split_square(StreamPtr *stream) {
    const GameWord *words = (const GameWord *)*stream;
    uint32_t colours = (uint32_t)(uint16_t)words[0] << 16 | (uint16_t)words[1];
    Vertex corner = get(native_game_image.view_vertex_bytes + 6);
    int16_t shift = native_game_image.bound_shift, dx, dz, a, b;
    int32_t sx, sz;
    int same;
    uint8_t *in = clip_vertices();

    *stream += 4;
    if (reject_square_origin(corner))
        return -1;
    native_game_image.clip_input.shift = 0; native_game_image.clip_input.count = 3;
    a = (int16_t)((uint16_t)native_game_image.bound_offset_x[0] << (shift & 63));
    b = (int16_t)((uint16_t)((int16_t)((uint16_t)native_game_image.bound_offset_x[2])) << (shift & 63));
    if ((shift & 63) >= 16) a = b = 0;
    /* The eye's offsets from the square's corner, with their true signs. */
    sx = (int32_t)(int16_t)-native_game_image.projection_words[0] - a;
    sz = (int32_t)(int16_t)-native_game_image.projection_words[2] - b;
    dx = (int16_t)sx;
    dz = (int16_t)sz;
    same = (sx < 0) == (sz < 0);
    if (sx < 0) dx = (int16_t)-dx;
    if (sz < 0) dz = (int16_t)-dz;
    native_game_image.current_colour = (uint16_t)(dz > dx ? colours : colours >> 16);
    put(in, get(native_game_image.view_vertex_bytes));
    if (same) {
        put(in + 6, get(native_game_image.view_vertex_bytes + 6));
        put(in + 12, get(native_game_image.view_vertex_bytes + 0x18));
    } else {
        put(in + 6, get(native_game_image.view_vertex_bytes + 0xC));
        put(in + 12, get(native_game_image.view_vertex_bytes + 0x12));
    }
    return clip_and_draw_polygon();
}

/* Which side of the bound record's edge a..b the eye is on: 1 at or in
 * front of it (the BGE after ADD.L takes the true sign). */
static int eye_side(int16_t a, int16_t b) {
    ModelBound *bound = (ModelBound *)native_game_image.bound_record;
    int16_t shift = (int16_t)(bound->detail_levels & 15), grid = native_game_image.bound_shift;
    int16_t ax = (*(GameWord *)((uint8_t *)&bound->hull_x + ((int32_t)a))), az = (*(GameWord *)((uint8_t *)&bound->hull_z + ((int32_t)a)));
    int16_t ex = (int16_t)(ax - (*(GameWord *)((uint8_t *)&bound->hull_x + ((int32_t)b))));
    int16_t ez = (int16_t)(az - (*(GameWord *)((uint8_t *)&bound->hull_z + ((int32_t)b))));

    ax = (int16_t)((ax >> shift) + native_game_image.bound_offset_x[0]);
    az = (int16_t)((az >> shift) + ((int16_t)((uint16_t)native_game_image.bound_offset_x[2])));
    ax = (int16_t)((uint16_t)ax << (grid & 15));
    az = (int16_t)((uint16_t)az << (grid & 15));
    if ((grid & 63) >= 16) ax = az = 0;
    ax = (int16_t)(ax + native_game_image.projection_words[0]);
    az = (int16_t)(az + native_game_image.projection_words[2]);
    return native_add_sign32((int32_t)ax * ex,(int32_t)az * ez) >= 0;
}

int draw_side_triangle(StreamPtr *stream) {
    uint8_t *in = clip_vertices();
    uint8_t *block;
    Vertex edge, q0, q1, q2, p;
    int16_t a, b, c;
    int flagged, first_path;

    native_game_image.clip_input.count = 3; /* the shift word is left as it was */
    native_game_image.current_colour = (uint16_t)next_word(stream);
    edge = edge_after(vertex_at(next_word(stream)));
    a = next_word(stream);
    b = next_word(stream);
    flagged = b < 0;
    first_path = eye_side(a, (int16_t)(b & 0x7FFF)) != flagged;
    c = next_word(stream);
    put(in, minus(get(vertex_at(c)), edge));
    block = vertex_at(next_word(stream));
    q0 = get(block);
    q1 = get(block + 6);
    q2 = get(block + 12);
    p = get(block + 18);
    if (first_path) {
        put(in + 6, p);
        p = plus(plus(p, minus(q1, q0)), minus(q2, q1));
    } else {
        p = plus(p, minus(q1, q0));
        put(in + 6, p);
        p = minus(plus(p, minus(q2, q1)), minus(q1, q0));
    }
    put(in + 12, p);
    {
        const Point3 *corner = (const Point3 *)((uint8_t *)&native_game_image.clip_input.vertex[0]);
        if ((int16_t)(corner[0].z & corner[1].z & corner[2].z) < 0) return 0;
    }
    return clip_and_draw_polygon();
}

/* The ground-square colour choice of $C20592/$C203D0: 1 when the eye's x and
 * z offsets from the square's corner have the same sign; `colour` gets the
 * second word of `colours` when the z offset is the larger, else the first. */
int square_diagonal(uint32_t colours, uint16_t *colour) {
    int16_t shift = native_game_image.bound_shift, a, b, dx, dz;
    int32_t sx, sz;

    a = (int16_t)((uint16_t)native_game_image.bound_offset_x[0] << (shift & 63));
    b = (int16_t)((uint16_t)((int16_t)((uint16_t)native_game_image.bound_offset_x[2])) << (shift & 63));
    if ((shift & 63) >= 16) a = b = 0;
    sx = (int32_t)(int16_t)-native_game_image.projection_words[0] - a;
    sz = (int32_t)(int16_t)-native_game_image.projection_words[2] - b;
    dx = (int16_t)(sx < 0 ? -(int16_t)sx : (int16_t)sx);
    dz = (int16_t)(sz < 0 ? -(int16_t)sz : (int16_t)sz);
    *colour = (uint16_t)(dz > dx ? colours : colours >> 16);
    return (sx < 0) == (sz < 0);
}

int draw_square_faces(StreamPtr *stream) {
    const GameWord *words = (const GameWord *)*stream;
    uint32_t colours = (uint32_t)(uint16_t)words[0] << 16 | (uint16_t)words[1];
    uint16_t colour, second = (uint16_t)words[2];
    Vertex v0 = get(native_game_image.view_vertex_bytes), v1 = get(native_game_image.view_vertex_bytes + 6), v2 = get(native_game_image.view_vertex_bytes + 12), v3 = get(native_game_image.view_vertex_bytes + 18);
    Vertex d = minus(v0, v1), e = minus(v2, v1), p;
    uint8_t *in = clip_vertices();
    int drawn;

    *stream += 6;
    if (reject_square_origin(v1)) return -1;
    native_game_image.clip_input.shift = 0; native_game_image.clip_input.count = 4;
    if (square_diagonal(colours, &colour)) {
        native_game_image.current_colour = colour;
        put(in, v0);
        put(in + 6, v1);
        p = plus(v3, e);
        put(in + 12, p);
        put(in + 18, plus(p, d));
        drawn = clip_and_draw_polygon();
        native_game_image.current_colour = second;
        if (!native_game_image.attitude_latch) return drawn;
        put(in + 12, get(in + 18));
        p = plus(v0, e);
        put(in + 6, p);
        put(in + 18, minus(v0, minus(p, get(in + 12))));
    } else {
        native_game_image.current_colour = colour;
        put(in, v2);
        put(in + 6, v3);
        put(in + 12, plus(v3, d));
        put(in + 18, plus(v2, d));
        drawn = clip_and_draw_polygon();
        native_game_image.current_colour = second;
        if (!native_game_image.attitude_latch) return drawn;
        {
            Vertex c2 = get(in + 12), c3 = get(in + 18);
            put(in, v0);
            put(in + 6, c3);
            put(in + 18, c2);
            put(in + 12, plus(c3, minus(c2, v0)));
        }
    }
    return drawn | clip_and_draw_polygon();
}

/* Locals of the stream's caller that the shadow command reads and sets. */
#define F_SHIFT_TOTAL DRAW_FRAME_AT(shadow_shift)   /* word */
#define F_SCALE       DRAW_FRAME_AT(scale)   /* word */
#define F_VERTEX_SHIFT DRAW_FRAME_AT(view_shift)  /* word */
#define F_COUNT       DRAW_FRAME_AT(faces_left) /* word */
#define F_ORIGIN      DRAW_FRAME_AT(screen_origin)/* word[3] */
#define F_X           DRAW_FRAME_AT(origin)/* long */
#define F_Y           (DRAW_FRAME_AT(origin)+4)/* long */
#define F_Z           (DRAW_FRAME_AT(origin)+8)/* long */
#define F_POINT       DRAW_FRAME_AT(scaled_point)/* long[3] */

/* Whether the shadow of `record` at `height` is drawn at all: 1 drawn,
 * 0 not (the command returns 1), -1 far below (the command returns -1). */
static int shadow_wanted(ControlRecord *record, uint8_t *frame, int32_t *height) {
    int32_t level = ((int32_t)native_game_image.target_point.l[1]), floor;
    uint8_t kind = record->state & 0xC0;

    if (kind != 0 && kind != 0xC0) return 0;
    if (record->state & 0x40) {
        floor = (int32_t)(int16_t)-((int16_t)record->ground_height) << 8;
        if (level >= floor) return 0;
        level = (level - floor) >> (native_game_image.bound_shift & 63);
        frame_store_l(frame, F_POINT + 4, (uint32_t)level);
    } else {
        frame_store_l(frame, F_POINT + 4, (uint32_t)frame_l(frame, F_Y));
    }
    *height = level;
    if (level < -0x100000) return -1;
    if (!native_game_image.context_select && (int8_t)native_game_image.attitude_band < 3) {
        int32_t limit;
        if (((int16_t)native_game_image.stream_mode) == ((int16_t)native_game_image.target_record)) {
            if (!native_game_image.attitude_band) return 0;
            limit = -0x2000;
        } else {
            if (record->object_type == 0x30 || level >= -0x10000 || record->object_type == 0x14) return 1;
            if ((int8_t)native_game_image.attitude_band <= 1) return 0;
            limit = -0xA0000;
        }
        if (level < limit) return 0;
    }
    return 1;
}

/* A hull vertex at `offset` in the record's list, placed at the shadow. */
static Vertex shadow_vertex(const uint8_t *hull, int16_t offset, uint8_t *frame) {
    int16_t shift = frame_w(frame, F_VERTEX_SHIFT);
    int16_t x = (int16_t)((int16_t)((*(GameWord *)(hull + ((int32_t)offset))) >> (shift & 63)) + frame_w(frame, F_ORIGIN));
    int16_t y = frame_w(frame, F_ORIGIN + 2);
    int16_t z = (int16_t)((int16_t)((*(GameWord *)((hull + 4) + ((int32_t)offset))) >> (shift & 63)) + frame_w(frame, F_ORIGIN + 4));
    Vertex v;
    uint8_t *m = ((uint8_t *)&native_game_image.view_angle_matrix);
    v.x = (int16_t)((int32_t)((uint32_t)((int32_t)((Matrix3 *)m)->m[0][0] * x) + (uint32_t)((int32_t)((Matrix3 *)m)->m[0][1] * y) +
                              (uint32_t)((int32_t)((Matrix3 *)m)->m[0][2] * z)) >> 8);
    v.y = (int16_t)((int32_t)((uint32_t)((int32_t)((Matrix3 *)m)->m[1][0] * x) + (uint32_t)((int32_t)((Matrix3 *)m)->m[1][1] * y) +
                              (uint32_t)((int32_t)((Matrix3 *)m)->m[1][2] * z)) >> 8);
    v.z = (int16_t)((int32_t)((uint32_t)((int32_t)((Matrix3 *)m)->m[2][0] * x) + (uint32_t)((int32_t)((Matrix3 *)m)->m[2][1] * y) +
                              (uint32_t)((int32_t)((Matrix3 *)m)->m[2][2] * z)) >> 8);
    return v;
}

int draw_record_shadow(StreamPtr *stream, uint8_t *frame) {
    DrawFrame *frame_ref = ((DrawFrame *)((frame) - 150));
    ControlRecord *record = control_record_at((int32_t)((int32_t)((int16_t)native_game_image.script_record)));
    uint8_t *hull = (uint8_t *)record + 0xA4;
    int32_t height, top, scaled_y;
    int16_t shift, extra;
    int want = 0;

    want = shadow_wanted(record, frame, &height);
    if (want <= 0) return want < 0 ? -1 : 1;
    top = (int32_t)next_word(stream) << 8;
    if (top < record->position[1]) return 1;
    shift = native_game_image.bound_shift;
    extra = (int16_t)((int16_t)((int32_t)(int16_t)((uint32_t)-top >> 16) >> 5) - shift);
    if (extra > 0) {
        shift = (int16_t)(shift + extra);
        frame_ref->scaled_point[0] = (uint32_t)(frame_l(frame, F_X) >> (extra & 63));
        frame_store_l(frame, F_POINT + 4, (uint32_t)(top >> (shift & 63)));
        frame_store_l(frame, F_POINT + 8, (uint32_t)(frame_l(frame, F_Z) >> (extra & 63)));
    } else {
        extra = 0;
        frame_ref->scaled_point[0] = (uint32_t)frame_l(frame, F_X);
        frame_store_l(frame, F_POINT + 8, (uint32_t)frame_l(frame, F_Z));
    }
    frame_ref->shadow_shift = (uint16_t)shift;
    {
        int down = (8 - frame_w(frame, F_SCALE)) & 63;
        int by = extra > 0 ? shift & 63 : 0;
        int32_t x = frame_l(frame, F_POINT) + (((int32_t)native_game_image.shadow_offset[0]) >> by);
        int32_t z = frame_l(frame, F_POINT + 8) + (native_game_image.shadow_offset[2] >> by);
        scaled_y = frame_l(frame, F_POINT + 4);
        frame_ref->screen_origin[0] = (uint16_t)(x >> down);
        frame_store_w(frame, F_ORIGIN + 2, (uint16_t)(scaled_y >> down));
        frame_store_w(frame, F_ORIGIN + 4, (uint16_t)(z >> down));
    }
    native_game_image.current_colour = 0;
    native_game_image.clip_input.shift = 0;
    for (;;) {
        StreamPtr face = *stream;
        const GameWord *face_words = (const GameWord *)face;
        int16_t count = face_words[0];
        int visible = 1;
        if (face_words[1] == 0) {
            /* One-sided: the turn of its first three corners, seen from above. */
            int16_t a = face_words[2], b = face_words[3], c = face_words[4];
            int16_t x0 = (*(GameWord *)(hull + ((int32_t)a))), z0 = (*(GameWord *)((hull + 4) + ((int32_t)a)));
            int16_t dxb = (int16_t)((*(GameWord *)(hull + ((int32_t)b))) - x0), dxc = (int16_t)((*(GameWord *)(hull + ((int32_t)c))) - x0);
            int16_t dzb = (int16_t)((*(GameWord *)((hull + 4) + ((int32_t)b))) - z0);
            int16_t dzc = (int16_t)((*(GameWord *)((hull + 4) + ((int32_t)c))) - z0);
            visible = (int32_t)((uint32_t)((int32_t)dxc * dzb) - (uint32_t)((int32_t)dxb * dzc)) >> 8 >= 0;
        }
        if (visible) {
            uint8_t *in = clip_vertices();
            int16_t left = count;
            *stream = face + 4;
            native_game_image.clip_input.count = (uint16_t)count;
            do {
                put(in, shadow_vertex(hull, next_word(stream), frame));
                in += 6;
                frame_ref->faces_left = (uint16_t)--left;
            } while (left > 0);
            clip_and_draw_polygon();
        } else {
            *stream = face + 2 + 2 * count + 2;
        }
        {
            int16_t next = next_word(stream);
            if (next < 0 || (int32_t)next < record->height) return 1;
        }
    }
}

/* ---- face tests ---------------------------------------------------------- */

static FaceTestResult stream_face_result(StreamPtr *stream, uint8_t *frame) {
    uint8_t *in = clip_vertices();
    StreamPtr faces;
    int16_t eye[3];
    uint16_t kind;
    int k;

    for (k = 0; k < 3; k++) put(in + 6 * k, get(vertex_at(next_word(stream))));
    kind = (uint16_t)next_word(stream);
    faces = *stream;
    for (k = 0; k < 3; k++) eye[k] = frame_w(frame, (int)offsetof(DrawFrame, eye) - 150 + 2 * k);
    FaceTestResult result=face_test_result(kind,((uint8_t *)(uintptr_t)(((DrawFrame *)((frame) - 150))->test_table)),&faces,eye);
    *stream=faces+(result.passes?0x12:0);
    return result;
}
uint16_t test_stream_face_accumulation(StreamPtr *stream,uint8_t *frame) {
    return (uint16_t)stream_face_result(stream,frame).accumulation;
}

/* The vertex offsets at `*face`, the last flagged by bit 15, into the
 * clipper input; at least three are read, and the first two unflagged.
 * -1 when every vertex is behind, else 0 with the count stored. */
static int build_face_vertices(StreamPtr *face) {
    uint8_t *in = clip_vertices();
    const Point3 *vertices = native_game_image.clip_input.vertex;   /* the same bytes as `in` */
    int16_t count = 3, behind, offset;

    put(in, get(vertex_at(next_word(face))));
    behind = vertices[0].z;
    in += 6;
    put(in, get(vertex_at(next_word(face))));
    behind &= vertices[1].z;
    in += 6;
    for (;;) {
        offset = next_word(face);
        if (offset < 0) break;
        put(in, get(vertex_at(offset)));
        behind &= vertices[count - 1].z;
        in += 6;
        count++;
    }
    put(in, get(vertex_at((int16_t)(offset & 0x7FFF))));
    behind &= vertices[count - 1].z;
    if (behind < 0) return -1;
    native_game_image.clip_input.count = (uint16_t)count;
    return 0;
}

/* Whether the face is drawn, and in what colour: the kind's own, or the
 * colour that follows it when the face test passes. `face` reads the kind
 * and that colour, `stream` is what the test reads and advances; `tested`
 * is 1 when the test passed, -1 when it failed, 0 when it did not run. */
/* `bias`: how far past the word the face test reads its point offset (at -4 from its stream position) the caller's
 * stream stands: 0 for an indexed list, whose offset sits before the face index; 4 when `stream` is just after the kind
 * word, where the offset is the next word ($C1FB8C reads it with (A2)+). */
static int face_colour(uint16_t kind, StreamPtr *face, StreamPtr *stream, uint8_t *frame,
                       uint16_t *colour, int *tested, unsigned bias) {
    StreamPtr faces = *stream + bias;
    int16_t eye[3];
    int k;

    *tested = 0;
    *colour = kind;
    if ((int16_t)kind < 0) return 1;
    for (k = 0; k < 3; k++) eye[k] = frame_w(frame, (int)offsetof(DrawFrame, eye) - 150 + 2 * k);
    *tested = face_test_passes(kind, ((uint8_t *)(uintptr_t)(((DrawFrame *)((frame) - 150))->test_table)), &faces, eye) ? 1 : -1;
    *stream = faces - bias;
    if (*tested < 0) return 1;
    if (!(kind & 0x4000)) return 0;
    *colour = (uint16_t)next_word(face);
    return 1;
}

/* The kind word and the draw, once the clipper input holds the face: the
 * test is counted in the frame at -$32 and its failures at -$34. */
static int tested_face_tail(StreamPtr *stream, uint8_t *frame) {
    DrawFrame *frame_ref = ((DrawFrame *)((frame) - 150));
    uint16_t kind = (uint16_t)next_word(stream), colour;
    int tested, draw = face_colour(kind, stream, stream, frame, &colour, &tested, 4);

    if (tested) frame_ref->tested = (uint16_t)(frame_ref->tested + 1);
    if (tested < 0) frame_ref->failed = (uint16_t)(frame_ref->failed + 1);
    if (tested < 0) {
        if (kind & 0x4000) *stream += 2;
    }
    if (!draw) return -1;
    native_game_image.current_colour = colour;
    return clip_and_draw_polygon();
}

int draw_tested_face(StreamPtr *stream, uint8_t *frame) {
    native_game_image.clip_input.shift = 0;
    if (build_face_vertices(stream)) return -1;
    return tested_face_tail(stream, frame);
}

int draw_tested_parallelogram(StreamPtr *stream, uint8_t *frame) {
    uint8_t *in = clip_vertices();
    Vertex p0, p1, p2, q;

    native_game_image.clip_input.shift = 0; native_game_image.clip_input.count = 4;
    p0 = get(vertex_at(next_word(stream)));
    p1 = get(vertex_at(next_word(stream)));
    p2 = get(vertex_at(next_word(stream)));
    put(in, p0);
    put(in + 6, p1);
    put(in + 12, p2);
    q = minus(p2, minus(p1, p0));
    if ((int16_t)((uint16_t)p0.z & (uint16_t)p1.z & (uint16_t)p2.z & (uint16_t)q.z) < 0) return -1;
    put(in + 18, q);
    return tested_face_tail(stream, frame);
}

int draw_indexed_face_list(StreamPtr *stream, uint8_t *frame) {
    DrawFrame *frame_ref3 = ((DrawFrame *)((frame) - 150));
    const uint8_t *base = (*(const GamePointer *)*stream);

    *stream += 4;
    native_game_image.clip_input.shift = 0;
    frame_ref3->result = 0;
    for (;;) {
        int16_t at = next_word(stream);
        StreamPtr face;
        uint16_t kind, colour;
        int tested;

        if (at < 0) return (int16_t)frame_ref3->result;
        face = base + (int32_t)at;
        if (build_face_vertices(&face)) continue;
        kind = (uint16_t)next_word(&face);
        if (!face_colour(kind, &face, stream, frame, &colour, &tested, 0)) continue;
        native_game_image.current_colour = colour;
        DrawFrame *frame_ref2 = frame_ref3;
        frame_ref2->result = (uint16_t)(frame_ref2->result | (uint16_t)clip_and_draw_polygon());
    }
}
