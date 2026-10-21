#include "math/integer.h"
/* Source block $C26EBE-$C270AA: bounded candidate selection and proximity. */
#include "flight/candidate_record_scan.h"

#include "game/globals.h"
#include "render/plane_tests.h"
#include "game/records.h"
#include "game/shapes.h"
#include "world/placement_records.h"
#include "game/game_vars.h"
#include "game/game_image.h"
#include "game/stream.h"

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
        position[i] = CONTROL_RECORD(candidate)->position[i];
        if (subtract_half_velocity)
            position[i] = (int32_t)((uint32_t)position[i] -
                                    (uint32_t)(CONTROL_RECORD(candidate)->velocity[i] >> 1));
        if (distance_component(position[i], relative[i]) > bound) return 0;
    }
    return 1;
}

void scan_candidate_record_from(CandidateScanWork *work, int16_t start_offset,
                                int32_t relative_x, int32_t relative_y,
                                int32_t relative_z) {
    int16_t offset = start_offset;
    ControlRecord *selected = CONTROL_RECORD(CONTROL_RECORDS + (gaddr)(int32_t)((int16_t)native_game_image.page.c4.vars.script_record));
    uint16_t selected_first = selected->u00.s00.u00.head;
    uint16_t selected_second = selected->u00.s00.u02.f02w;
    uint8_t selected_byte_5e = selected->f5E;
    uint8_t selected_class = selected->f62 & 0xF0u;

    work->selected_record = CONTROL_ADDR(selected);
    work->candidate_record = 0;
    work->candidate_offset = 0;
    work->candidate_class = 0;
    work->route = CANDIDATE_SCAN_DONE;
    for (;;) {
        ControlRecord *candidate;
        uint16_t first, second;
        uint8_t kind, candidate_class;
        int32_t far_bound, near_bound;

        offset = (int16_t)(offset + 0x200);
        if (offset > 0x1E00) {
            work->candidate_offset = offset;
            return;
        }
        candidate = CONTROL_RECORD(CONTROL_RECORDS + (gaddr)(int32_t)offset);
        first = candidate->u00.s00.u00.head;
        second = candidate->u00.s00.u02.f02w;
        if (!(first & 0x40u) || (first & 0x600u)) continue;
        if (candidate->f5E == selected_byte_5e) continue;
        if (!(selected_first & 0x08u) && !(first & 0x08u)) continue;

        kind = candidate->f62;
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

        if (!inside_cube(CONTROL_ADDR(candidate), relative_x, relative_y, relative_z,
                         far_bound, 0)) continue;
        native_game_image.page.c4.vars.display_selection_flag_01 = 1;
        candidate->u00.s00.u02.f02w = second | 1u;
        work->candidate_record = CONTROL_ADDR(candidate);
        work->candidate_offset = offset;
        work->candidate_class = candidate_class;

        if (candidate_class == 0x20u) {
            work->route = CANDIDATE_SCAN_CLASS_20;
            return;
        }
        if (!inside_cube(CONTROL_ADDR(candidate), relative_x, relative_y, relative_z,
                         near_bound, 0) &&
            !inside_cube(CONTROL_ADDR(candidate), relative_x, relative_y, relative_z,
                         near_bound, 1)) continue;

        if (first & 0x1000u) {
            candidate->u00.s00.u00.head = first | 0x0200u;
            if (candidate_class) {
                candidate->status = candidate->status | 2u;
                native_game_image.page.c4.vars.history_record = (uint16_t)offset;
                candidate->u00.s00.u02.s02.f02b = candidate->u00.s00.u02.s02.f02b | 0x10u;
                candidate->u04.s04.u04.s04.kind = 1;
            }
        }
        work->route = CANDIDATE_SCAN_SIDE_RESULT;
        return;
    }
}

void scan_candidate_record(CandidateScanWork *work,
                           int32_t relative_x, int32_t relative_y,
                           int32_t relative_z) {
    int16_t offset = ((int16_t)native_game_image.page.c4.vars.script_record);
    ControlRecord *selected = CONTROL_RECORD(CONTROL_RECORDS + (gaddr)(int32_t)offset);
    work->near_bound = 0;
    work->near_bound_assigned = 0;
    native_game_image.page.c4.vars.display_selection_flag_01 = 0;
    selected->u04.s04.u04.s04.state = selected->u04.s04.u04.s04.state & 0x3Fu;
    if ((selected->f62 & 0xF0u) == 0x20u) {
        work->selected_record = CONTROL_ADDR(selected);
        work->candidate_record = 0;
        work->candidate_offset = offset;
        work->candidate_class = 0;
        work->route = CANDIDATE_SCAN_DONE;
        return;
    }
    scan_candidate_record_from(work, offset, relative_x, relative_y, relative_z);
}

int candidate_side_result(ControlRecord *candidate, ControlRecord *selected) {
    uint16_t selected_first = selected->u00.s00.u00.head;
    uint16_t candidate_first = candidate->u00.s00.u00.head;

    if (selected_first & 0x08u) {
        if (!selected->f5E) {
            /* the table is only dereferenced on the two counted cases: its address may be stale otherwise */
            if (selected->f62 == 0 && !(candidate_first & 0x08u)) {
                const gaddr metadata_addr = native_game_image.page.c1.vars.mode_table;
                stream_store_word((metadata_addr) + 68u, (uint16_t)(((uint16_t)stream_word((metadata_addr) + 68u)) + 1u));
            } else if (selected->f62 == 1 && !(candidate_first & 0x08u)) {
                const gaddr metadata_addr = native_game_image.page.c1.vars.mode_table;
                stream_store_word((metadata_addr) + 64u, (uint16_t)(((uint16_t)stream_word((metadata_addr) + 64u)) + 1u));
            }
        }
        if (candidate_first & 0x08u) {
            candidate->status = candidate->status | 0x80u;
            selected->status = selected->status | 0x80u;
            return 0x40;
        }
    }

    candidate->status = candidate->status & 0x7Fu;
    selected->status = selected->status & 0x7Fu;
    if (!native_game_image.page.c4.vars.script_record && !(candidate->f62 & 0xF0u)) {
        const gaddr metadata_addr = native_game_image.page.c1.vars.mode_table;
        stream_store_word((metadata_addr) + 72u, (uint16_t)(((uint16_t)stream_word((metadata_addr) + 72u)) + 1u));
    }
    return 0x40;
}

int candidate_terminal_result(ControlRecord *selected) {
    int32_t height = selected->height;
    int32_t result = height;

    if (((int8_t)selected->f7B) >= 0 &&
        (selected->f62 & 0xF0u) == 0x10u &&
        !(selected->f7B & 0x0Fu)) {
        int shift = selected->detail_shift & 0x0Fu;
        int offset;
        for (offset = 0xA6; offset <= 0xB2; offset += 6) {
            result = (int32_t)((uint32_t)height +
                               (uint32_t)(int32_t)((*(GameWord *)((uint8_t *)&GAME_PTR(ControlRecord, CONTROL_ADDR(selected))->u00.s00.u00.head + ((int32_t)offset))) >> shift));
            if (result < 0) return 0x10;
        }
    }
    return result < 0 ? 0x10 : 0;
}

void prepare_candidate_probe(CandidateProbe *probe, ControlRecord *candidate, int pass, int32_t relative_x, int32_t relative_y, int32_t relative_z) {
    int16_t selected_offset = ((int16_t)native_game_image.page.c4.vars.script_record);
    int16_t other_offset = native_game_image.page.c4.vars.view_record;
    int16_t eye_x, eye_z;
    int32_t eye_y;
    int16_t shift = candidate->detail_shift & 0x0F;
    gaddr list;
    gaddr first;

    eye_x = (int16_t)(((uint32_t)relative_x & 0x3FFFFFu) >> 8);
    eye_y = relative_y >> 8;
    eye_z = (int16_t)(((uint32_t)relative_z & 0x3FFFFFu) >> 8);
    if (other_offset == selected_offset) {
        ControlRecord *selected = CONTROL_RECORD(CONTROL_RECORDS + (gaddr)(int32_t)other_offset);
        Point3 *point = GAME_PTR(Point3, CONTROL_ADDR(selected) + (pass ? 0xB6u : 0xA4u));
        int offset_shift = selected->detail_shift & 0x0F;
        eye_x = (int16_t)(eye_x + (point->u00.s00.x >> offset_shift));
        eye_y = (int32_t)((uint32_t)eye_y +
                          (uint32_t)(int32_t)(point->u00.s00.y >> offset_shift));
        eye_z = (int16_t)(eye_z + (point->z >> offset_shift));
    }
    list = candidate->f62 == 0x20u ? 0xC39168u : 0xC39E48u;
    first = GAME_LONG(list);
    list += 4;

    probe->candidate_record = CONTROL_ADDR(candidate);
    probe->face_list = list;
    probe->last_face_input = 0;
    probe->first_face = first;
    probe->eye_x = eye_x;
    probe->eye_y = eye_y;
    probe->eye_z = eye_z;
    probe->shift = shift;
    probe->first_height = (int16_t)((*(GameWord *)((uint8_t *)&GAME_PTR(ControlRecord, CONTROL_ADDR(candidate))->u00.s00.u00.head + ((int32_t)(int32_t)(int16_t)(((int16_t)GAME_WORD(first)) + 0xA4) + 2))) >> shift);
    probe->below_first_height = (int16_t)eye_y < probe->first_height;
    probe->edge_cursor = first;
    probe->edge_a_offset = 0;
    probe->edge_b_offset = 0;
}

int scan_candidate_lower_faces(CandidateProbe *probe) {
    StreamPtr stream = GAME_PTR(uint8_t, probe->face_list);
    while (*(const GameWord *)stream >= 0) {
        probe->last_face_input = GAME_ADDR_OF(stream);
        if (faces_all_behind(&stream, CONTROL_RECORD(probe->candidate_record), probe->shift, probe->eye_x, probe->eye_y, probe->eye_z)) {
            probe->face_list = GAME_ADDR_OF(stream);
            return 0x20;
        }
    }
    probe->face_list = GAME_ADDR_OF(stream);
    return 0;
}

int candidate_horizontal_edge_negative(const CandidateProbe *probe, int16_t point_a_offset, int16_t point_b_offset) {
    ControlRecord *candidate = CONTROL_RECORD(probe->candidate_record);
    Point3 *a = GAME_PTR(Point3, CONTROL_ADDR(candidate) + (gaddr)(int32_t)(int16_t)(point_a_offset + 0xA4));
    Point3 *b = GAME_PTR(Point3, CONTROL_ADDR(candidate) + (gaddr)(int32_t)(int16_t)(point_b_offset + 0xA4));
    int16_t ax = a->u00.s00.x, az = a->z;
    int16_t bx = b->u00.s00.x, bz = b->z;
    int16_t dx = (int16_t)(bx - ax);
    int16_t dz = (int16_t)(az - bz);
    int16_t from_x = (int16_t)-(int16_t)((int16_t)((ax >> probe->shift) +
                                  candidate->u0A.s0A.x_fraction) - probe->eye_x);
    int16_t from_z = (int16_t)-(int16_t)((int16_t)((az >> probe->shift) +
                                  candidate->z_fraction) - probe->eye_z);
    int32_t first = (int32_t)dx * from_z;
    int32_t second = (int32_t)dz * from_x;
    return native_add_sign32(first,second) < 0;
}

CandidateEdgeRoute walk_candidate_edges(CandidateProbe *probe, ControlRecord *selected, int pass) {
    const GameWord *cursor = GAME_PTR(GameWord, probe->edge_cursor);

    for (;;) {
        int16_t first = *cursor;
        int wrapped = 0;
        if (first < 0) {
            if (!pass && (selected->u04.s04.u04.s04.state & 0x40u))
                selected->f42 = 0;
            probe->edge_cursor = GAME_ADDR_OF(cursor);
            return CANDIDATE_EDGE_NEXT_PASS;
        }
        for (;;) {
            int16_t a = *cursor;
            int16_t b;
            ++cursor;
            if (a < 0) {
                a = (int16_t)(a & 0x0FFF);
                b = (int16_t)(first & 0x0FFF);
                wrapped = 1;
            } else {
                b = (int16_t)(*cursor & 0x0FFFu);
            }
            if (candidate_horizontal_edge_negative(probe, a, b)) {
                if (!wrapped) continue;
                probe->edge_cursor = GAME_ADDR_OF(cursor);
                probe->edge_a_offset = a;
                probe->edge_b_offset = b;
                return CANDIDATE_EDGE_DETAIL;
            }
            if (wrapped) break;
            while (*cursor >= 0) ++cursor;
            ++cursor;
            break;
        }
    }
}

static int16_t point_x(gaddr candidate, int offset) { return (*(GameWord *)((uint8_t *)&GAME_PTR(ControlRecord, candidate)->u00.s00.u00.head + ((int32_t)offset))); }
static int16_t point_z(gaddr candidate, int offset) { return (*(GameWord *)((uint8_t *)&GAME_PTR(ControlRecord, candidate)->u00.s00.u00.head + ((int32_t)offset + 4))); }

static int16_t relative_point_x(const CandidateProbe *probe, int16_t x) {
    return (int16_t)((int16_t)((x >> probe->shift) +
                      ((int16_t)stream_word((probe->candidate_record) + 12u))) - probe->eye_x);
}

static int16_t relative_point_z(const CandidateProbe *probe, int16_t z) {
    return (int16_t)((int16_t)((z >> probe->shift) +
                      ((int16_t)stream_word((probe->candidate_record) + 14u))) - probe->eye_z);
}

static int edge_side_negative(const CandidateProbe *probe,
                              int16_t dx, int16_t dz,
                              int16_t x, int16_t z) {
    int32_t a = (int32_t)dz * relative_point_x(probe, x);
    int32_t b = (int32_t)dx * relative_point_z(probe, z);
    return native_add_sign32(a,b) < 0;
}

void settle_candidate_edge_detail(const CandidateProbe *probe, ControlRecord *selected, int pass) {
    ControlRecord *candidate = CONTROL_RECORD(probe->candidate_record);
    int p = candidate->f62 == 0x20u ? 0x1E8 : 0x1AC;
    int m = p + 6, r = p + 12;
    uint16_t bits = selected->u00.s00.u02.f02w;
    int accepted = 0;

    if (pass && (bits & 0x0080u)) {
        int16_t px = point_x(CONTROL_ADDR(candidate), p), pz = point_z(CONTROL_ADDR(candidate), p);
        int16_t mx = point_x(CONTROL_ADDR(candidate), m), mz = point_z(CONTROL_ADDR(candidate), m);
        int16_t rx = point_x(CONTROL_ADDR(candidate), r), rz = point_z(CONTROL_ADDR(candidate), r);
        int16_t dx = (int16_t)(px - rx), dz = (int16_t)(rz - pz);

        if (!edge_side_negative(probe, dx, dz, rx, rz) &&
            edge_side_negative(probe, dx, dz, mx, mz)) {
            dx = (int16_t)(mx - rx);
            dz = (int16_t)(rz - mz);
            if (edge_side_negative(probe, dx, dz, rx, rz)) {
                int16_t test_x = (int16_t)(px + ((int16_t)(px - rx) >> 1));
                int16_t test_z = (int16_t)(pz + ((int16_t)(pz - rz) >> 1));
                if (!edge_side_negative(probe, dx, dz, test_x, test_z)) {
                    int32_t dot = (int32_t)((uint32_t)((int32_t)selected->f96 *
                                                candidate->f96) +
                                              (uint32_t)((int32_t)selected->fA2 *
                                                candidate->fA2));
                    accepted = dot >= 0x0E000000;
                }
            }
        }
    }

    if (pass) {
        if (accepted) bits |= 0x4000u;
        else if ((bits & 0xC000u) != 0xC000u) bits &= (uint16_t)~0x4000u;
        selected->u00.s00.u02.f02w = bits;
    }
    selected->u04.s04.u04.s04.state = selected->u04.s04.u04.s04.state | (pass ? 0x80u : 0x40u);
    selected->f4E = (uint16_t)probe->first_height;
}

int scan_candidate_detail_faces(CandidateProbe *probe, ControlRecord *selected) {
    ControlRecord *candidate = CONTROL_RECORD(probe->candidate_record);
    gaddr list = candidate->f62 == 0x20u ? 0xC391E4u : 0xC39E68u;
    IndexedFace *face = GAME_PTR(IndexedFace, GAME_LONG(list));
    int32_t selected_height = selected->height;
    int16_t offset = (int16_t)(face->first + 0xA4);
    int32_t height = (*(GameWord *)((uint8_t *)&GAME_PTR(ControlRecord, CONTROL_ADDR(candidate))->u00.s00.u00.head + ((int32_t)(int32_t)offset + 2))) >> probe->shift;

    list += 4;
    if (selected_height >= height) {
        list += 0x12;
        face = GAME_PTR(IndexedFace, GAME_LONG(list));
        list += 4;
        offset = (int16_t)(face->first + 0xA4);
        height = (int16_t)(((*(GameWord *)((uint8_t *)&GAME_PTR(ControlRecord, CONTROL_ADDR(candidate))->u00.s00.u00.head + ((int32_t)(int32_t)offset + 2))) >>
                            probe->shift) + 7);
        if (selected_height >= height) {
            probe->face_list = list;
            return 0;
        }
    }
    {
        probe->last_face_input = list;
        StreamPtr faces = GAME_PTR(uint8_t, list);
        int behind = faces_all_behind(&faces, candidate, probe->shift, probe->eye_x, probe->eye_y, probe->eye_z);
        probe->face_list = GAME_ADDR_OF(faces);
        return behind ? 0x20 : 0;
    }
}
