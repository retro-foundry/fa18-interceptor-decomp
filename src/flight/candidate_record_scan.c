#include "math/integer.h"
/* Source block $C26EBE-$C270AA: bounded candidate selection and proximity. */
#include "flight/candidate_record_scan.h"

#include "game/globals.h"
#include "render/plane_tests.h"
#include "game/records.h"
#include "game/shapes.h"
#include "world/placement_records.h"
#include "game/game_vars.h"

static int32_t distance_component(int32_t position, int32_t relative) {
    int32_t difference = (int32_t)((uint32_t)position - (uint32_t)relative);
    return difference < 0 ? (int32_t)(0u - (uint32_t)difference) : difference;
}

static int inside_cube(gaddr candidate, int32_t x, int32_t y, int32_t z,
                       int32_t bound, int subtract_half_velocity) {
    int32_t position[3];
    int32_t relative[3] = {x, y, z};
    int i;

    for (i = 0; i < 3; i++) {
        position[i] = GAME_GET_OFF(s32, ControlRecord, candidate, position_x, (gaddr)(4 * i));
        if (subtract_half_velocity)
            position[i] = (int32_t)((uint32_t)position[i] -
                                    (uint32_t)(GAME_GET_OFF(s32, ControlRecord, candidate, f3E, (gaddr)(4 * i)) >> 1));
        if (distance_component(position[i], relative[i]) > bound) return 0;
    }
    return 1;
}

void scan_candidate_record_from(CandidateScanWork *work, int16_t start_offset,
                                int32_t relative_x, int32_t relative_y,
                                int32_t relative_z) {
    int16_t offset = start_offset;
    gaddr selected = CONTROL_RECORDS + (gaddr)(int32_t)GAME_VAR_GET_AS(s16, Vars_C4, script_record);
    uint16_t selected_first = GAME_GET(ControlRecord, selected, head);
    uint16_t selected_second = GAME_GET(ControlRecord, selected, f02w);
    uint8_t selected_byte_5e = GAME_GET(ControlRecord, selected, f5E);
    uint8_t selected_class = GAME_GET(ControlRecord, selected, f62) & 0xF0u;

    work->selected_record = selected;
    work->candidate_record = 0;
    work->candidate_offset = 0;
    work->candidate_class = 0;
    work->route = CANDIDATE_SCAN_DONE;
    for (;;) {
        gaddr candidate;
        uint16_t first, second;
        uint8_t kind, candidate_class;
        int32_t far_bound, near_bound;

        offset = (int16_t)(offset + 0x200);
        if (offset > 0x1E00) {
            work->candidate_offset = offset;
            return;
        }
        candidate = CONTROL_RECORDS + (gaddr)(int32_t)offset;
        first = GAME_GET(ControlRecord, candidate, head);
        second = GAME_GET(ControlRecord, candidate, f02w);
        if (!(first & 0x40u) || (first & 0x600u)) continue;
        if (GAME_GET(ControlRecord, candidate, f5E) == selected_byte_5e) continue;
        if (!(selected_first & 0x08u) && !(first & 0x08u)) continue;

        kind = GAME_GET(ControlRecord, candidate, f62);
        candidate_class = kind & 0xF0u;
        if (kind != 0x15u && candidate_class == 0x30u) continue;
        if (kind == 0x15u) {
            far_bound = 0x5000;
            near_bound = 0x1000;
        } else if (candidate_class == 0x20u) {
            far_bound = 0xA0000;
            near_bound = 0;
        } else if (!selected_class || selected_class != candidate_class) {
            far_bound = 0x10000;
            near_bound = 0x5000;
        } else if (!(selected_second & 0x0100u) && !(second & 0x0100u)) {
            far_bound = 0x7000;
            near_bound = 0x1000;
        } else {
            far_bound = 0x6000;
            near_bound = 0x800;
        }
        if (candidate_class != 0x20u) {
            work->near_bound = near_bound;
            work->near_bound_assigned = 1;
        }

        if (!inside_cube(candidate, relative_x, relative_y, relative_z,
                         far_bound, 0)) continue;
        GAME_VAR_SET(Vars_C4, display_selection_flag_01, 1);
        GAME_SET(ControlRecord, candidate, f02w, second | 1u);
        work->candidate_record = candidate;
        work->candidate_offset = offset;
        work->candidate_class = candidate_class;

        if (candidate_class == 0x20u) {
            work->route = CANDIDATE_SCAN_CLASS_20;
            return;
        }
        if (!inside_cube(candidate, relative_x, relative_y, relative_z,
                         near_bound, 0) &&
            !inside_cube(candidate, relative_x, relative_y, relative_z,
                         near_bound, 1)) continue;

        if (first & 0x1000u) {
            GAME_SET(ControlRecord, candidate, head, first | 0x0200u);
            if (candidate_class) {
                GAME_SET(ControlRecord, candidate, status, GAME_GET(ControlRecord, candidate, status) | 2u);
                GAME_VAR_SET(Vars_C4, history_record, (uint16_t)offset);
                GAME_SET(ControlRecord, candidate, f02b, GAME_GET(ControlRecord, candidate, f02b) | 0x10u);
                GAME_SET(ControlRecord, candidate, kind, 1);
            }
        }
        work->route = CANDIDATE_SCAN_SIDE_RESULT;
        return;
    }
}

void scan_candidate_record(CandidateScanWork *work,
                           int32_t relative_x, int32_t relative_y,
                           int32_t relative_z) {
    int16_t offset = GAME_VAR_GET_AS(s16, Vars_C4, script_record);
    gaddr selected = CONTROL_RECORDS + (gaddr)(int32_t)offset;
    work->near_bound = 0;
    work->near_bound_assigned = 0;
    GAME_VAR_SET(Vars_C4, display_selection_flag_01, 0);
    GAME_SET(ControlRecord, selected, state, GAME_GET(ControlRecord, selected, state) & 0x3Fu);
    if ((GAME_GET(ControlRecord, selected, f62) & 0xF0u) == 0x20u) {
        work->selected_record = selected;
        work->candidate_record = 0;
        work->candidate_offset = offset;
        work->candidate_class = 0;
        work->route = CANDIDATE_SCAN_DONE;
        return;
    }
    scan_candidate_record_from(work, offset, relative_x, relative_y, relative_z);
}

int candidate_side_result(gaddr candidate, gaddr selected) {
    uint16_t selected_first = GAME_GET(ControlRecord, selected, head);
    uint16_t candidate_first = GAME_GET(ControlRecord, candidate, head);

    if (selected_first & 0x08u) {
        if (!GAME_GET(ControlRecord, selected, f5E)) {
            gaddr metadata = GAME_VAR_GET(Vars_C1, mode_table);
            if (GAME_GET(ControlRecord, selected, f62) == 0 && !(candidate_first & 0x08u))
                GAME_SET(Shape_w40_w44_w48, metadata, w44, GAME_GET(Shape_w40_w44_w48, metadata, w44) + 1u);
            else if (GAME_GET(ControlRecord, selected, f62) == 1 && !(candidate_first & 0x08u))
                GAME_SET(Shape_w40_w44_w48, metadata, w40, GAME_GET(Shape_w40_w44_w48, metadata, w40) + 1u);
        }
        if (candidate_first & 0x08u) {
            GAME_SET(ControlRecord, candidate, status, GAME_GET(ControlRecord, candidate, status) | 0x80u);
            GAME_SET(ControlRecord, selected, status, GAME_GET(ControlRecord, selected, status) | 0x80u);
            return 0x40;
        }
    }

    GAME_SET(ControlRecord, candidate, status, GAME_GET(ControlRecord, candidate, status) & 0x7Fu);
    GAME_SET(ControlRecord, selected, status, GAME_GET(ControlRecord, selected, status) & 0x7Fu);
    if (!GAME_VAR_GET(Vars_C4, script_record) && !(GAME_GET(ControlRecord, candidate, f62) & 0xF0u)) {
        gaddr metadata = GAME_VAR_GET(Vars_C1, mode_table);
        GAME_SET(Shape_w40_w44_w48, metadata, w48, GAME_GET(Shape_w40_w44_w48, metadata, w48) + 1u);
    }
    return 0x40;
}

int candidate_terminal_result(gaddr selected) {
    int32_t height = GAME_GET(ControlRecord, selected, height);
    int32_t result = height;

    if (GAME_GET_AS(s8, ControlRecord, selected, f7B) >= 0 &&
        (GAME_GET(ControlRecord, selected, f62) & 0xF0u) == 0x10u &&
        !(GAME_GET(ControlRecord, selected, f7B) & 0x0Fu)) {
        int shift = GAME_GET(ControlRecord, selected, detail_shift) & 0x0Fu;
        int offset;
        for (offset = 0xA6; offset <= 0xB2; offset += 6) {
            result = (int32_t)((uint32_t)height +
                               (uint32_t)(int32_t)(GAME_GET_OFF(s16, ControlRecord, selected, head, (gaddr)offset) >> shift));
            if (result < 0) return 0x10;
        }
    }
    return result < 0 ? 0x10 : 0;
}

void prepare_candidate_probe(CandidateProbe *probe, gaddr candidate,
                             int pass, int32_t relative_x,
                             int32_t relative_y, int32_t relative_z) {
    int16_t selected_offset = GAME_VAR_GET_AS(s16, Vars_C4, script_record);
    int16_t other_offset = GAME_VAR_GET(Vars_C4, view_record);
    int16_t eye_x, eye_z;
    int32_t eye_y;
    int16_t shift = GAME_GET(ControlRecord, candidate, detail_shift) & 0x0F;
    gaddr list, first;

    eye_x = (int16_t)(((uint32_t)relative_x & 0x3FFFFFu) >> 8);
    eye_y = relative_y >> 8;
    eye_z = (int16_t)(((uint32_t)relative_z & 0x3FFFFFu) >> 8);
    if (other_offset == selected_offset) {
        gaddr selected = CONTROL_RECORDS + (gaddr)(int32_t)other_offset;
        gaddr point = selected + (pass ? 0xB6u : 0xA4u);
        int offset_shift = GAME_GET(ControlRecord, selected, detail_shift) & 0x0F;
        eye_x = (int16_t)(eye_x + (GAME_GET(Point3, point, x) >> offset_shift));
        eye_y = (int32_t)((uint32_t)eye_y +
                          (uint32_t)(int32_t)(GAME_GET(Point3, point, y) >> offset_shift));
        eye_z = (int16_t)(eye_z + (GAME_GET(Point3, point, z) >> offset_shift));
    }
    list = GAME_GET(ControlRecord, candidate, f62) == 0x20u ? 0xC39168u : 0xC39E48u;
    first = GAME_GET(Shape_l0, list, l0);
    list += 4;

    probe->candidate_record = candidate;
    probe->face_list = list;
    probe->last_face_input = 0;
    probe->first_face = first;
    probe->eye_x = eye_x;
    probe->eye_y = eye_y;
    probe->eye_z = eye_z;
    probe->shift = shift;
    probe->first_height = (int16_t)(GAME_GET_OFF(s16, ControlRecord, candidate, head, (gaddr)(int32_t)(int16_t)(GAME_GET_AS(s16, Shape_w0, first, w0) + 0xA4) + 2) >> shift);
    probe->below_first_height = (int16_t)eye_y < probe->first_height;
    probe->edge_cursor = first;
    probe->edge_a_offset = 0;
    probe->edge_b_offset = 0;
}

int scan_candidate_lower_faces(CandidateProbe *probe) {
    gaddr stream = probe->face_list;
    while (GAME_GET_AS(s16, Shape_w0, stream, w0) >= 0) {
        probe->last_face_input = stream;
        if (faces_all_behind(&stream, probe->candidate_record, probe->shift,
                             probe->eye_x, probe->eye_y, probe->eye_z)) {
            probe->face_list = stream;
            return 0x20;
        }
    }
    probe->face_list = stream;
    return 0;
}

int candidate_horizontal_edge_negative(const CandidateProbe *probe,
                                       int16_t point_a_offset,
                                       int16_t point_b_offset) {
    gaddr candidate = probe->candidate_record;
    gaddr a = candidate + (gaddr)(int32_t)(int16_t)(point_a_offset + 0xA4);
    gaddr b = candidate + (gaddr)(int32_t)(int16_t)(point_b_offset + 0xA4);
    int16_t ax = GAME_GET(Point3, a, x), az = GAME_GET(Point3, a, z);
    int16_t bx = GAME_GET(Point3, b, x), bz = GAME_GET(Point3, b, z);
    int16_t dx = (int16_t)(bx - ax);
    int16_t dz = (int16_t)(az - bz);
    int16_t from_x = (int16_t)-(int16_t)((int16_t)((ax >> probe->shift) +
                                  GAME_GET(ControlRecord, candidate, x_fraction)) - probe->eye_x);
    int16_t from_z = (int16_t)-(int16_t)((int16_t)((az >> probe->shift) +
                                  GAME_GET(ControlRecord, candidate, z_fraction)) - probe->eye_z);
    int32_t first = (int32_t)dx * from_z;
    int32_t second = (int32_t)dz * from_x;
    return native_add_sign32(first,second) < 0;
}

CandidateEdgeRoute walk_candidate_edges(CandidateProbe *probe,
                                        gaddr selected, int pass) {
    gaddr cursor = probe->edge_cursor;

    for (;;) {
        int16_t first = GAME_GET_AS(s16, Shape_w0, cursor, w0);
        int wrapped = 0;
        if (first < 0) {
            if (!pass && (GAME_GET(ControlRecord, selected, state) & 0x40u))
                GAME_SET(ControlRecord, selected, f42, 0);
            probe->edge_cursor = cursor;
            return CANDIDATE_EDGE_NEXT_PASS;
        }
        for (;;) {
            int16_t a = GAME_GET_AS(s16, Shape_w0, cursor, w0);
            int16_t b;
            cursor += 2;
            if (a < 0) {
                a = (int16_t)(a & 0x0FFF);
                b = (int16_t)(first & 0x0FFF);
                wrapped = 1;
            } else {
                b = (int16_t)(GAME_GET(Shape_w0, cursor, w0) & 0x0FFFu);
            }
            if (candidate_horizontal_edge_negative(probe, a, b)) {
                if (!wrapped) continue;
                probe->edge_cursor = cursor;
                probe->edge_a_offset = a;
                probe->edge_b_offset = b;
                return CANDIDATE_EDGE_DETAIL;
            }
            if (wrapped) break;
            while (GAME_GET_AS(s16, Shape_w0, cursor, w0) >= 0) cursor += 2;
            cursor += 2;
            break;
        }
    }
}

static int16_t point_x(gaddr candidate, int offset) { return GAME_GET_OFF(s16, ControlRecord, candidate, head, (gaddr)offset); }
static int16_t point_z(gaddr candidate, int offset) { return GAME_GET_OFF(s16, ControlRecord, candidate, head, (gaddr)offset + 4); }

static int16_t relative_point_x(const CandidateProbe *probe, int16_t x) {
    return (int16_t)((int16_t)((x >> probe->shift) +
                      GAME_GET(Shape_wC_wE, probe->candidate_record, wC)) - probe->eye_x);
}

static int16_t relative_point_z(const CandidateProbe *probe, int16_t z) {
    return (int16_t)((int16_t)((z >> probe->shift) +
                      GAME_GET(Shape_wC_wE, probe->candidate_record, wE)) - probe->eye_z);
}

static int edge_side_negative(const CandidateProbe *probe,
                              int16_t dx, int16_t dz,
                              int16_t x, int16_t z) {
    int32_t a = (int32_t)dz * relative_point_x(probe, x);
    int32_t b = (int32_t)dx * relative_point_z(probe, z);
    return native_add_sign32(a,b) < 0;
}

void settle_candidate_edge_detail(const CandidateProbe *probe,
                                  gaddr selected, int pass) {
    gaddr candidate = probe->candidate_record;
    int p = GAME_GET(ControlRecord, candidate, f62) == 0x20u ? 0x1E8 : 0x1AC;
    int m = p + 6, r = p + 12;
    uint16_t bits = GAME_GET(ControlRecord, selected, f02w);
    int accepted = 0;

    if (pass && (bits & 0x0080u)) {
        int16_t px = point_x(candidate, p), pz = point_z(candidate, p);
        int16_t mx = point_x(candidate, m), mz = point_z(candidate, m);
        int16_t rx = point_x(candidate, r), rz = point_z(candidate, r);
        int16_t dx = (int16_t)(px - rx), dz = (int16_t)(rz - pz);

        if (!edge_side_negative(probe, dx, dz, rx, rz) &&
            edge_side_negative(probe, dx, dz, mx, mz)) {
            dx = (int16_t)(mx - rx);
            dz = (int16_t)(rz - mz);
            if (edge_side_negative(probe, dx, dz, rx, rz)) {
                int16_t test_x = (int16_t)(px + ((int16_t)(px - rx) >> 1));
                int16_t test_z = (int16_t)(pz + ((int16_t)(pz - rz) >> 1));
                if (!edge_side_negative(probe, dx, dz, test_x, test_z)) {
                    int32_t dot = (int32_t)((uint32_t)((int32_t)GAME_GET(ControlRecord, selected, f96) *
                                                GAME_GET(ControlRecord, candidate, f96)) +
                                              (uint32_t)((int32_t)GAME_GET(ControlRecord, selected, fA2) *
                                                GAME_GET(ControlRecord, candidate, fA2)));
                    accepted = dot >= 0x0E000000;
                }
            }
        }
    }

    if (pass) {
        if (accepted) bits |= 0x4000u;
        else if ((bits & 0xC000u) != 0xC000u) bits &= (uint16_t)~0x4000u;
        GAME_SET(ControlRecord, selected, f02w, bits);
    }
    GAME_SET(ControlRecord, selected, state, GAME_GET(ControlRecord, selected, state) | (pass ? 0x80u : 0x40u));
    GAME_SET(ControlRecord, selected, f4E, (uint16_t)probe->first_height);
}

int scan_candidate_detail_faces(CandidateProbe *probe, gaddr selected) {
    gaddr candidate = probe->candidate_record;
    gaddr list = GAME_GET(ControlRecord, candidate, f62) == 0x20u ? 0xC391E4u : 0xC39E68u;
    gaddr face = GAME_GET(Shape_l0, list, l0);
    int32_t selected_height = GAME_GET(ControlRecord, selected, height);
    int16_t offset = (int16_t)(GAME_GET(IndexedFace, face, first) + 0xA4);
    int32_t height = GAME_GET_OFF(s16, ControlRecord, candidate, head, (gaddr)(int32_t)offset + 2) >> probe->shift;

    list += 4;
    if (selected_height >= height) {
        list += 0x12;
        face = GAME_GET(Shape_l0, list, l0);
        list += 4;
        offset = (int16_t)(GAME_GET(IndexedFace, face, first) + 0xA4);
        height = (int16_t)((GAME_GET_OFF(s16, ControlRecord, candidate, head, (gaddr)(int32_t)offset + 2) >>
                            probe->shift) + 7);
        if (selected_height >= height) {
            probe->face_list = list;
            return 0;
        }
    }
    {
        probe->last_face_input = list;
        int behind = faces_all_behind(&list, candidate, probe->shift,
                                      probe->eye_x, probe->eye_y, probe->eye_z);
        probe->face_list = list;
        return behind ? 0x20 : 0;
    }
}
