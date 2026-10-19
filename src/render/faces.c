/* Faces drawn from the transformed vertex table. */
#include "render/faces.h"

#include "game/globals.h"
#include "render/polygon_clip.h"
#include "game/records.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include "game/game_image.h"

/* Copy the vertex at `v` to `*dst`; returns its z. */
static uint16_t copy_vertex(Point3 **dst, const Point3 *v) {
    **dst = *v;
    ++*dst;
    return ((uint16_t)v->z);
}

/* The vertices follow the clipper input's header. */
static Point3 *start_input(int16_t count) {
    native_game_image.clip_input.value.u00.s00.shift = 0; /* no shift */
    native_game_image.clip_input.value.u00.s00.count = count;
    return (Point3 *)(&native_game_image.clip_input.value + 1);
}

int draw_indexed_face(gaddr *face) {
    int16_t count = GAME_REF(Shape_w0_w2, *face)->w0, i, reads = count < 3 ? 3 : count;
    Point3 *dst = start_input(count);
    uint16_t behind = 0xFFFF;

    *face += 2;
    for (i = 0; i < reads; i++, *face += 2) behind &= copy_vertex(&dst, GAME_PTR(Point3, WORKSPACES + (gaddr)(int32_t)GAME_REF(Shape_w0_w2, *face)->w0));
    native_game_image.page.c4.vars.u5954.current_colour = ((uint16_t)GAME_REF(Shape_w0_w2, *face)->w0);
    *face += 2;
    if ((int16_t)behind < 0) return 0;
    return clip_and_draw_polygon();
}

int draw_outlined_face(gaddr *face) {
    int16_t count = GAME_REF(Shape_w0_w2, *face)->w0;
    gaddr v = WORKSPACES + (gaddr)(int32_t)GAME_REF(Shape_w0_w2, *face)->w2;
    Point3 *dst = start_input(count);
    uint16_t behind = 0xFFFF;
    uint32_t i, copies = (uint32_t)(uint16_t)(count - 3) + 4; /* count + 1 */
    int drawn;

    *face += 4;
    for (i = 0; i < copies; i++, v += 6) behind &= copy_vertex(&dst, GAME_PTR(Point3, v));
    if ((int16_t)behind < 0) return 0;
    native_game_image.page.c4.vars.u5954.current_colour = 7;
    native_game_image.page.c4.vars.u56E6.s56E6.u56E6.line_style_word = 3;      /* planes */
    native_game_image.page.c4.vars.u56E6.s56E6.u56E8.line_colour = 3;  /* colour */
    drawn = clip_and_draw_polygon();
    native_game_image.page.c4.vars.u56E6.s56E6.u56E6.line_style_word = 0xF;
    native_game_image.page.c4.vars.u56E6.s56E6.u56E8.line_colour = 0xFFFF;
    return drawn;
}

/* Two points (x, y, z words) and, further on, the halfway and quarter-way points between them. */
typedef struct GAME_PACKED {
    int16_t from[3];       /* +00 */
    int16_t to[3];         /* +06 */
    uint8_t unknown_0C[18];
    int16_t halfway[3];    /* +1E */
    int16_t quarter[3];    /* +24 */
} EdgePoints;
GAME_RECORD_SIZE(EdgePoints, 0x2A);

void split_edge(gaddr points) {
    EdgePoints *edge = GAME_REF(EdgePoints, points);
    int16_t p[3], d[3];
    int k;
    for (k = 0; k < 3; k++) {
        p[k] = edge->from[k];
        d[k] = (int16_t)((int16_t)(edge->to[k] - p[k]) >> 1);
        edge->halfway[k] = (int16_t)(p[k] + d[k]);
    }
    for (k = 0; k < 3; k++)
        edge->quarter[k] = (int16_t)(p[k] + (int16_t)(d[k] >> 1));
}

int draw_coloured_face(gaddr *face) {
    int16_t count = GAME_REF(Shape_w0_w2, *face)->w0;
    gaddr v = WORKSPACES;
    Point3 *dst = start_input(count);
    uint16_t behind = 0xFFFF;
    uint32_t i, copies = (uint32_t)(uint16_t)(count - 4) + 4; /* count, for four or more */

    *face += 2;
    for (i = 0; i < copies; i++, v += 6) behind &= copy_vertex(&dst, GAME_PTR(Point3, v));
    native_game_image.page.c4.vars.u5954.current_colour = ((uint16_t)GAME_REF(Shape_w0_w2, *face)->w0);
    *face += 2;
    if ((int16_t)behind < 0) return 0;
    return clip_and_draw_polygon();
}

void split_record_and_stream_edges(gaddr *stream) {
    split_edge(CONTROL_RECORDS + (gaddr)(int32_t)(int16_t)(((int16_t)native_game_image.page.c4.vars.script_record) + 0xA4));
    split_edge(WORKSPACES + (gaddr)(int32_t)((int16_t)(*GAME_REF(GameWord, *stream))));
    *stream += 2;
}
