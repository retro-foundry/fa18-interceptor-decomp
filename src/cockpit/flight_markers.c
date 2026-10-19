/* Tactical-map grid, record markers and scene-position labels.
 *
 * C2B564 draws two families of labelled lines and then a marker for every
 * active control record; C2B3C2 projects the scene-position stream and numbers
 * the visible rows. The routines were transliterated from 68k, one operation
 * at a time, and are written here as ordinary C. They still keep the source's
 * word-sized arithmetic where it is observable, and the value the last
 * drawing operation left in the result register (MarkerDrawOutput), which
 * the input system reads back. */
#include "cockpit/flight_markers.h"
#include "cockpit/frame_labels.h"
#include "game/globals.h"
#include "game/game_vars.h"
#include "game/game_image.h"
#include "game/shapes.h"
#include "render/projection.h"
#include "render/render_line.h"

#define V (native_game_image.page.c4.vars)

enum {
    GRID_DEPTH_AXIS0 = 9184, GRID_FAR_AXIS0 = 0xef60,     /* span of the lines along the first axis */
    GRID_NEAR_AXIS1 = 5184, GRID_FAR_AXIS1 = 0xea40,      /* span of the lines along the second axis */
    MARKER_SHAPES = 0xc2b7e4,                             /* word offsets of the marker line streams */
    CLASS_TWENTY_STREAM = 0xc2b91e,
    GRID_ADJUST_WORDS_BASE = 0xc1d7e2
};

static uint16_t *segment_points(void) { return (uint16_t *)&native_game_image.segment_points.value; }
static uint8_t stream_byte(gaddr address) { return GAME_REF(Shape_b0, address)->b0; }
static uint16_t stream_word(gaddr address) { return GAME_REF(Shape_w0, address)->w0; }

/* Three products summed in 32 bits, as the source's accumulations wrap, then
 * scaled down by the matrix's 8 fraction bits. */
static int32_t dot3(int16_t a, int16_t x, int16_t b, int16_t y, int16_t c, int16_t z) {
    return (int32_t)((uint32_t)((int32_t)a * x) + (uint32_t)((int32_t)b * y) + (uint32_t)((int32_t)c * z)) >> 8;
}

/* C2AFFA: offset the view-space point by the packed X (high word) and Z (low
 * word) offset, rotate it by the view matrix, and store the three results as
 * words. Returns the third before truncation, which is also the depth. */
static int32_t transform_point(uint32_t offset, uint16_t x, uint16_t y, uint16_t z, uint16_t out[3]) {
    const Matrix3 *m = &native_game_image.view_angle_matrix.value;
    const int16_t xs = (int16_t)(x + (uint16_t)(offset >> 16)), ys = (int16_t)y, zs = (int16_t)(z + (uint16_t)offset);
    out[0] = (uint16_t)dot3(m->m00, xs, m->m01, ys, m->m02, zs);
    out[1] = (uint16_t)dot3(m->m10, xs, m->m11, ys, m->m12, zs);
    const int32_t depth = dot3(m->m20, xs, m->m21, ys, m->m22, zs);
    out[2] = (uint16_t)depth;
    return depth;
}

static void output_depth(MarkerDrawOutput *out, int32_t depth) {
    *out = (MarkerDrawOutput){.kind = MARKER_DRAW_DEPTH, .depth = depth};
}

/* Shared C2BAA8 tail: signed byte triples (dy, dx, run - 1) form horizontal
 * marker segments around (x, y); a first byte of $80 ends the stream. */
static void draw_marker_stream(uint16_t x, uint16_t y, gaddr stream, MarkerDrawOutput *out) {
    for (;;) {
        const uint8_t first = stream_byte(stream++);
        if (first == 0x80) return;
        const int16_t dy = (int8_t)first;
        const int16_t dx = (int8_t)stream_byte(stream++);
        const int16_t run = (int8_t)(uint8_t)(stream_byte(stream++) - 1);
        const uint16_t row = (uint16_t)(y + dy), start = (uint16_t)(x + dx);
        if ((int32_t)(int16_t)y + dy < 0 || (int16_t)row > 179) continue;
        if ((int32_t)(int16_t)x + dx < 0) continue;
        const uint16_t end = (uint16_t)(start + run);
        if ((int16_t)end > 319) continue;
        const LineDrawResult line = draw_line_to_row_result((int16_t)start, (int16_t)row, (int16_t)end, (int16_t)row,
                                                            (int16_t)V.line_last_row);
        if (line.kind != LINE_DRAW_NONE) *out = (MarkerDrawOutput){.kind = MARKER_DRAW_LINE, .line = line};
    }
}

/* C2B928: an aircraft marker of class $20, drawn at the projected first point. */
static void draw_class_twenty_marker(MarkerDrawOutput *out) {
    const uint16_t *points = segment_points();
    if ((int8_t)V.menu_transition_flag < 0) return;
    if (!project_view_point_mode((int16_t)points[0], (int16_t)points[1], (int16_t)points[2], -5, 0, 0)) return;
    V.u5954.current_colour = 3;
    draw_marker_stream((uint16_t)native_game_image.projected_pair.value.u00.s00.x,
                       (uint16_t)native_game_image.projected_pair.value.u00.s00.y, CLASS_TWENTY_STREAM, out);
}

/* The wrapped difference between two 4-bit positions, negated: how far the
 * marker moves toward the stored one ($C2B9xx). */
static int16_t nibble_step(uint8_t position, uint8_t stored) {
    const int difference = (int8_t)position - (int8_t)stored;
    uint8_t step = (uint8_t)(position - stored);
    if (difference < 0) { if ((int8_t)step <= -8) step = (uint8_t)(step + 16); }
    else if ((int8_t)step >= 8) step = (uint8_t)(step - 16);
    return (int16_t)(int8_t)(uint8_t)(0u - step);
}

/* C2B952: the marker for one record. The record's first point is already in
 * the segment points; this adds a second transform of its position, projects
 * the first, keeps the record's heading and screen-position history (+$70,
 * +$71), and draws the marker shape the heading selects. */
static void draw_record_marker(ControlRecord *record, uint16_t drop, MarkerDrawOutput *out) {
    uint16_t *points = segment_points();
    output_depth(out, transform_point((uint32_t)(int32_t)(int16_t)points[0], (uint16_t)(record->u14.position_x >> 16), drop,
                                      (uint16_t)(record->position_z >> 16), points + 3));
    if (!project_view_point_mode((int16_t)points[0], (int16_t)points[1], (int16_t)points[2], -5, 0, 0)) {
        V.origin_auxiliary_flag = 0;
        return;
    }
    uint16_t x = (uint16_t)native_game_image.projected_pair.value.u00.s00.x;
    uint16_t y = (uint16_t)native_game_image.projected_pair.value.u00.s00.y;
    if ((uint16_t)(CONTROL_ADDR(record) - CONTROL_RECORDS) == V.origin_selected_offset) {
        const int on_screen = (int8_t)V.origin_auxiliary_flag < 0 ||
            ((int16_t)x >= 20 && (int16_t)x <= 300 && (int16_t)y >= 14 && (int16_t)y <= 186);
        if (on_screen) V.origin_auxiliary_flag = 1;
    }
    uint8_t heading;
    int direct = 0;
    if (!V.context_smooth) {
        uint16_t skip = V.u58DA.stream_skip;
        const int8_t gate = (int8_t)V.menu_transition_flag;
        if (gate < 0) return;
        if (gate) skip &= (uint16_t)(int16_t)gate;
        direct = (!gate || skip) && (int8_t)record->f71 >= 0;
    }
    if (direct) {
        x = (uint16_t)(x + nibble_step((uint8_t)(x & 15), (uint8_t)(record->f70 >> 4)));
        y = (uint16_t)(y + nibble_step((uint8_t)(y & 15), (uint8_t)(record->f70 & 15)));
        heading = record->f71;
        *out = (MarkerDrawOutput){.kind = MARKER_DRAW_HEADING, .heading = (int8_t)heading};
    } else {
        /* Count 1800-unit turns in the record's angle, after the first 900. */
        uint16_t angle = record->u66.s66.f68;
        int difference = (int16_t)angle - 900;
        angle = (uint16_t)(angle - 900);
        heading = 0;
        if (difference >= 0) {
            for (;;) {
                ++heading;
                if ((int8_t)heading > 15) { heading = 0; break; }
                difference = (int16_t)angle - 1800;
                angle = (uint16_t)(angle - 1800);
                if (difference < 0) break;
            }
        }
        *out = (MarkerDrawOutput){.kind = MARKER_DRAW_HEADING, .heading = (int8_t)heading};
        record->f71 = heading;
        record->f70 = (uint8_t)(((x & 15) << 4) | (y & 15));
        if (!V.context_smooth) return;
        if (!(V.u58DA.s58DA.display_force & 1)) return;
    }
    const int16_t shape = (int16_t)(2 * (int8_t)heading);
    *out = (MarkerDrawOutput){.kind = MARKER_DRAW_SHAPE_OFFSET, .shape_offset = shape};
    draw_marker_stream(x, y, MARKER_SHAPES + (gaddr)(int32_t)(int16_t)stream_word(MARKER_SHAPES + (gaddr)(int32_t)shape), out);
}

int draw_view_grid_and_markers(MarkerDrawOutput *out) {
    uint16_t *points = segment_points();
    if ((int8_t)V.pause_a <= 0 || !V.context_select) return 0;
    V.u56E6.line_style = 0xfffff;
    V.u5954.current_colour = 8;

    /* The map's origin, negated and packed as the transform wants it: the X
     * and Z cell words as a high/low pair, the height as a word. */
    const uint32_t *origin = V.selector_origin;
    const uint16_t drop = (uint16_t)(0u - (origin[1] >> 16));
    const uint32_t origin_offset = ((uint32_t)(uint16_t)(0u - (origin[0] >> 16)) << 16) | (uint16_t)(0u - (origin[2] >> 16));

    for (int axis = 0; axis < 2; ++axis) {
        /* Line k lies at coordinate `across`; every other line is labelled
         * with `number`, which counts up as the lines do. */
        uint16_t across = axis ? 0xfeb0 : 0xf680, number = axis ? 34 : 115;
        int remaining = axis ? 16 : 24;
        const uint32_t offset = axis ? (192u << 16) | (origin_offset & 0xffff) : (origin_offset & 0xffff0000u) | 0xf660;
        do {
            const int labelled = remaining & 1;
            output_depth(out, transform_point(offset, axis ? GRID_NEAR_AXIS1 : across, drop, axis ? across : GRID_DEPTH_AXIS0, points));
            output_depth(out, transform_point(offset, axis ? GRID_FAR_AXIS1 : across, drop, axis ? across : GRID_FAR_AXIS0, points + 3));
            V.u5954.current_colour = 8;
            const SegmentDrawResult segment = draw_clipped_segment_result();
            *out = (MarkerDrawOutput){.kind = MARKER_DRAW_SEGMENT, .segment = segment};
            if (labelled && (uint16_t)segment.drawn) {
                /* The label sits at the clipped line's first vertex. */
                const uint32_t vertex = axis ? V.uB390.poly_vertices : V.uB390.sB390.uB392.sB392.uB394.poly_vertices_04;
                int16_t lx = (int16_t)(vertex >> 16), ly = (int16_t)vertex;
                int place = 1;
                if (!axis) {
                    lx = (int16_t)(lx - 12);
                    ly = (int16_t)(ly - 5);
                    if (ly < 8 || lx < 8) place = 0;
                    else if (lx >= 300) lx = 300;
                } else {
                    ly = (int16_t)(ly - 1);
                    if (ly < 4) ly = 4;
                    if (ly >= 175) ly = 175;
                    if (lx < 0) lx = 0;
                }
                if (place) {
                    V.u5954.current_colour = 2;
                    *out = (MarkerDrawOutput){.kind = MARKER_DRAW_NUMBER,
                        .number = native_draw_position_number(lx, ly, (int16_t)number, axis ? 1 : 2)};
                }
            }
            across = (uint16_t)(across + (axis ? 560 : 448));
            if (labelled) ++number;
        } while (--remaining > 0);
    }

    for (unsigned n = 0; n < 16; ++n) {
        ControlRecord *record = &native_game_image.records.control[n];
        const uint16_t head = record->u00.s00.u00.head;
        if (!(head & 64)) continue;
        if ((head & 8) && (record->u00.s00.u02.s02.f03 & 0x80)) continue;
        output_depth(out, transform_point(origin_offset, (uint16_t)(record->u14.position_x >> 16), drop,
                                          (uint16_t)(record->position_z >> 16), points));
        if (n && (record->f62 & 0xf0) == 0x20) {
            V.u5954.current_colour = 3;
            draw_class_twenty_marker(out);
            continue;
        }
        if (!n) V.u5954.current_colour = 13;
        else {
            V.u5954.current_colour = 3;
            if (!(V.mode_select == 3 && !(record->status & 0x40))) {
                if (head & 8) V.u5954.current_colour = 13;
                else V.u5954.current_colour = 1;
            }
        }
        draw_record_marker(record, drop, out);
    }
    return 1;
}

SceneLabelResult draw_scene_position_labels(void) {
    SceneLabelResult result = {0};
    if (V.mode_select != 1) return result;
    if ((int8_t)V.context_state < 5) return result;
    if ((int32_t)V.u5A66.position_bias >= (int32_t)0xfe800000u) return result;
    ++V.postflight_prefix_tick;

    /* The labels are measured from the map origin, or from the viewed record's
     * position. The longs are read for each row: they can overlap the row counter. */
    const ControlRecord *view = V.context_select ? 0 :
        CONTROL_RECORD(CONTROL_RECORDS + (gaddr)(int32_t)(int16_t)V.view_record);
    const Matrix3 *m = &native_game_image.view_angle_matrix.value;
    gaddr entry = SCENE_POSE_TABLE;                  /* 16-byte pose entries */
    V.hud_line_index = 0;
    for (;;) {
        int skip = 0;
        if ((int8_t)V.context_state > 5 && !V.post_input_event) {
            if ((uint8_t)V.hud_line_index != V.scene_pose_entry && V.context_state == 6) skip = 1;
            else if (V.menu_transition_flag && !(V.postflight_prefix_tick & 1)) skip = 1;
        }
        if (skip) {
            entry += 16;
            if ((int16_t)stream_word(entry) < 0) return result;
            ++V.hud_line_index;
            continue;
        }
        uint32_t offset = (uint32_t)(int32_t)(int16_t)stream_word(entry);
        uint32_t screen_y = (uint32_t)(int32_t)(int16_t)stream_word(entry + 2);
        uint32_t x = (uint32_t)(int32_t)(int16_t)stream_word(entry + 4);
        uint32_t y = (uint32_t)(int32_t)(int16_t)stream_word(entry + 6);
        uint32_t z = (uint32_t)(int32_t)(int16_t)stream_word(entry + 8);
        result = (SceneLabelResult){SCENE_LABEL_ROW_Z, (int32_t)z, {0}};
        entry += 10;
        if ((int16_t)offset < 0) {
            /* The entry names a control record by its index. */
            if ((uint16_t)offset == 0xffff) return result;
            entry += 6;
            const uint16_t index = (uint16_t)(((uint16_t)offset & 0x7fff) << 9);
            const ControlRecord *named = CONTROL_RECORD(CONTROL_RECORDS + (gaddr)(int32_t)(int16_t)index);
            if (!(named->u00.s00.u00.s00.flags & 0x40)) { ++V.hud_line_index; continue; }
            offset = named->u14.position_x;
            screen_y = named->position_z;
        } else {
            /* The entry holds a position in the stream's own units. */
            offset = ((offset << 16) | (offset >> 16)) << 8;
            screen_y = ((screen_y << 16) | (screen_y >> 16)) << 8;
            const gaddr adjust = GRID_ADJUST_WORDS_BASE + (gaddr)(int32_t)(int16_t)(uint16_t)(x << 2);
            uint32_t row_x = (uint32_t)(int32_t)(int16_t)stream_word(adjust);
            uint32_t row_y = (uint32_t)(int32_t)(int16_t)stream_word(adjust + 2);
            row_x = (row_x << 8) << 2;
            row_y = (row_y << 8) << 2;
            offset += row_x;
            screen_y += row_y;
            row_x = (uint32_t)(int32_t)(int16_t)stream_word(entry);
            row_y = (uint32_t)(int32_t)(int16_t)stream_word(entry + 2);
            entry += 6;
            row_x <<= 4;
            row_y <<= 4;
            y = (y << 8) << 2;
            z = (z << 8) << 2;
            y += row_x;
            z += row_y;
            offset += y;
            screen_y += z;
        }
        /* Position relative to the origin, scaled down 14 bits. */
        uint32_t origin[3];
        if (view) { origin[0] = view->u14.position_x; origin[1] = view->position_y; origin[2] = view->position_z; }
        else for (int i = 0; i < 3; ++i) origin[i] = V.selector_origin[i];
        const int32_t px = (int32_t)(offset - origin[0]) >> 14;
        const int32_t py = (int32_t)(0u - origin[1]) >> 14;
        const int32_t pz = (int32_t)(screen_y - origin[2]) >> 14;
        /* Rotate: the first two rows land in offset and screen_y, the third in x. */
        offset = (uint32_t)dot3(m->m00, (int16_t)px, m->m01, (int16_t)py, m->m02, (int16_t)pz);
        screen_y = (uint32_t)dot3(m->m10, (int16_t)px, m->m11, (int16_t)py, m->m12, (int16_t)pz);
        const uint32_t third = (uint32_t)((int32_t)m->m22 * (int16_t)pz);
        result = (SceneLabelResult){SCENE_LABEL_MATRIX_Z, (int32_t)third, {0}};
        x = (uint32_t)((int32_t)((uint32_t)((int32_t)m->m20 * (int16_t)px) + (uint32_t)((int32_t)m->m21 * (int16_t)py) + third) >> 8);

        V.u5954.current_colour = 2;
        project_view_point_mode((int16_t)offset, (int16_t)screen_y, (int16_t)x, -1, 0, 0);
        const int16_t number = (int16_t)(V.hud_line_index + 1);
        if ((int16_t)V.projected_pair >= 0) {
            V.u5954.current_colour = 9;
            result.kind = SCENE_LABEL_NUMBER;
            result.number = native_draw_position_number((int16_t)V.projected_pair, (int16_t)V.projected_pair_02, number, 0);
        }
        ++V.hud_line_index;
    }
}
