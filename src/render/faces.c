/* Faces drawn from the transformed vertex table. */
#include "render/faces.h"

#include "game/globals.h"
#include "render/polygon_clip.h"
#include "game/records.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include "game/game_image.h"
#include "game/stream.h"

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

int draw_indexed_face(StreamPtr *face) {
    const GameWord *words = (const GameWord *)*face;   /* count, `reads` vertex offsets, colour */
    int16_t count = words[0], i, reads = count < 3 ? 3 : count;
    Point3 *dst = start_input(count);
    uint16_t behind = 0xFFFF;

    for (i = 0; i < reads; i++) behind &= copy_vertex(&dst, (const Point3 *)(((uint8_t *)&native_game_image.page.c4.vars.u8390.display_vertex_base) + (int16_t)words[1 + i]));
    native_game_image.page.c4.vars.u5954.current_colour = (uint16_t)words[1 + reads];
    *face += 2 * (2 + reads);
    if ((int16_t)behind < 0) return 0;
    return clip_and_draw_polygon();
}

int draw_outlined_face(StreamPtr *face) {
    const GameWord *head = (const GameWord *)*face;
    int16_t count = head[0];
    const uint8_t *v = ((uint8_t *)&native_game_image.page.c4.vars.u8390.display_vertex_base) + (int32_t)head[1];
    Point3 *dst = start_input(count);
    uint16_t behind = 0xFFFF;
    uint32_t i, copies = (uint32_t)(uint16_t)(count - 3) + 4; /* count + 1 */
    int drawn;

    *face += 4;
    for (i = 0; i < copies; i++, v += 6) behind &= copy_vertex(&dst, (const Point3 *)v);
    if ((int16_t)behind < 0) return 0;
    native_game_image.page.c4.vars.u5954.current_colour = 7;
    native_game_image.page.c4.vars.u56E6.s56E6.u56E6.line_style_word = 3;      /* planes */
    native_game_image.page.c4.vars.u56E6.s56E6.u56E8.line_colour = 3;  /* colour */
    drawn = clip_and_draw_polygon();
    native_game_image.page.c4.vars.u56E6.s56E6.u56E6.line_style_word = 0xF;
    native_game_image.page.c4.vars.u56E6.s56E6.u56E8.line_colour = 0xFFFF;
    return drawn;
}

void split_edge(EdgePoints *edge) {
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

int draw_coloured_face(StreamPtr *face) {
    const GameWord *head = (const GameWord *)*face;
    int16_t count = head[0];
    const uint8_t *v = ((uint8_t *)&native_game_image.page.c4.vars.u8390.display_vertex_base);
    Point3 *dst = start_input(count);
    uint16_t behind = 0xFFFF;
    uint32_t i, copies = (uint32_t)(uint16_t)(count - 4) + 4; /* count, for four or more */

    for (i = 0; i < copies; i++, v += 6) behind &= copy_vertex(&dst, (const Point3 *)v);
    native_game_image.page.c4.vars.u5954.current_colour = (uint16_t)head[1];
    *face += 4;
    if ((int16_t)behind < 0) return 0;
    return clip_and_draw_polygon();
}

void split_record_and_stream_edges(StreamPtr *stream) {
    split_edge((((EdgePoints *)(GAME_IMAGE_AT(CONTROL_RECORDS) + ((int32_t)(int16_t)(((int16_t)native_game_image.page.c4.vars.script_record) + 0xA4))))));
    split_edge((((EdgePoints *)(GAME_IMAGE_AT(WORKSPACES) + ((int32_t)*(const GameWord *)*stream)))));
    *stream += 2;
}
