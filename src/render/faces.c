/* Faces drawn from the transformed vertex table. */
#include "render/faces.h"

#include "game/globals.h"
#include "render/polygon_clip.h"
#include "game/records.h"
#include "game/shapes.h"
#include "game/game_vars.h"

/* Copy the vertex at `v` to `*dst`; returns its z. */
static uint16_t copy_vertex(gaddr *dst, gaddr v) {
    GAME_SET(Shape_l0_w4, *dst, l0, GAME_GET(Point3, v, f00l));
    GAME_SET(Shape_l0_w4, *dst, w4, GAME_GET_AS(u16, Point3, v, z));
    *dst += 6;
    return GAME_GET_AS(u16, Point3, v, z);
}

static gaddr start_input(int16_t count) {
    GAME_SET(ClipInput, CLIP_INPUT, shift, 0); /* no shift */
    GAME_SET(ClipInput, CLIP_INPUT, count, count);
    return CLIP_INPUT + 4;
}

int draw_indexed_face(gaddr *face) {
    int16_t count = GAME_GET(Shape_w0_w2, *face, w0), i, reads = count < 3 ? 3 : count;
    gaddr dst = start_input(count);
    uint16_t behind = 0xFFFF;

    *face += 2;
    for (i = 0; i < reads; i++, *face += 2) behind &= copy_vertex(&dst, WORKSPACES + (gaddr)(int32_t)GAME_GET(Shape_w0_w2, *face, w0));
    GAME_VAR_SET(Vars_C4, current_colour, GAME_GET_AS(u16, Shape_w0_w2, *face, w0));
    *face += 2;
    if ((int16_t)behind < 0) return 0;
    return clip_and_draw_polygon();
}

int draw_outlined_face(gaddr *face) {
    int16_t count = GAME_GET(Shape_w0_w2, *face, w0);
    gaddr v = WORKSPACES + (gaddr)(int32_t)GAME_GET(Shape_w0_w2, *face, w2), dst = start_input(count);
    uint16_t behind = 0xFFFF;
    uint32_t i, copies = (uint32_t)(uint16_t)(count - 3) + 4; /* count + 1 */
    int drawn;

    *face += 4;
    for (i = 0; i < copies; i++, v += 6) behind &= copy_vertex(&dst, v);
    if ((int16_t)behind < 0) return 0;
    GAME_VAR_SET(Vars_C4, current_colour, 7);
    GAME_VAR_SET(Vars_C4, line_style_word, 3);      /* planes */
    GAME_VAR_SET(Vars_C4, line_colour, 3);  /* colour */
    drawn = clip_and_draw_polygon();
    GAME_VAR_SET(Vars_C4, line_style_word, 0xF);
    GAME_VAR_SET(Vars_C4, line_colour, 0xFFFF);
    return drawn;
}

void split_edge(gaddr points) {
    int16_t p[3], d[3];
    int k;
    for (k = 0; k < 3; k++) {
        p[k] = GAME_GET_OFF(s16, Shape_w0_w6_w1E_w24, points, w0, (gaddr)(2 * k));
        d[k] = (int16_t)((int16_t)(GAME_GET_OFF(s16, Shape_w0_w6_w1E_w24, points, w6, (gaddr)(2 * k)) - p[k]) >> 1);
        GAME_SET_OFF(s16, Shape_w0_w6_w1E_w24, points, w1E, (gaddr)(2 * k), (int16_t)(p[k] + d[k]));
    }
    for (k = 0; k < 3; k++)
        GAME_SET_OFF(s16, Shape_w0_w6_w1E_w24, points, w24, (gaddr)(2 * k), (int16_t)(p[k] + (int16_t)(d[k] >> 1)));
}

int draw_coloured_face(gaddr *face) {
    int16_t count = GAME_GET(Shape_w0_w2, *face, w0);
    gaddr v = WORKSPACES, dst = start_input(count);
    uint16_t behind = 0xFFFF;
    uint32_t i, copies = (uint32_t)(uint16_t)(count - 4) + 4; /* count, for four or more */

    *face += 2;
    for (i = 0; i < copies; i++, v += 6) behind &= copy_vertex(&dst, v);
    GAME_VAR_SET(Vars_C4, current_colour, GAME_GET_AS(u16, Shape_w0_w2, *face, w0));
    *face += 2;
    if ((int16_t)behind < 0) return 0;
    return clip_and_draw_polygon();
}

void split_record_and_stream_edges(gaddr *stream) {
    split_edge(CONTROL_RECORDS + (gaddr)(int32_t)(int16_t)(GAME_VAR_GET_AS(s16, Vars_C4, script_record) + 0xA4));
    split_edge(WORKSPACES + (gaddr)(int32_t)GAME_GET_AS(s16, Shape_w0, *stream, w0));
    *stream += 2;
}
