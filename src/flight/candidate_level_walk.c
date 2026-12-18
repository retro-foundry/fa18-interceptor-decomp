/* Level and linked-volume selection ($C27504-$C27666). */
#include "flight/candidate_level_walk.h"

#include "flight/candidate_record_scan.h"
#include "game/globals.h"
#include "flight/record_layouts.h"
#include "game/records.h"
#include "game/shapes.h"
#include "world/placement_records.h"
#include "game/game_vars.h"
#include "game/game_image.h"
#include "game/stream.h"

static int point_inside_bounds(const VolumeBounds *bounds, int32_t x, int32_t y, int32_t z) {
    return (int16_t)y <= bounds->height_limit &&
           x > bounds->x_min && x < bounds->x_max &&
           z > bounds->z_min && z < bounds->z_max;
}

void select_candidate_level(CandidateLevelWork *work) {
    ControlRecord *selected = control_record_at((int32_t)((int32_t)((int16_t)native_game_image.script_record)));
    /* last_placement is still 0 before the first placement: the original then reads low memory, address 0. */
    const uint8_t *level = native_game_image.last_placement ? native_game_image.last_placement : native_storage_buffers;
    int16_t count = ((int8_t)native_game_image.emitted_count);
    int16_t iteration = 0;
    int16_t index = -1;

    work->selected = selected;
    work->volume_stream = NULL;
    work->bounds_stream = NULL;
    work->level_cursor = level;
    work->table_index = index;
    work->level_iteration = iteration;
    work->x = work->y = work->z = 0;
    work->x_adjustment = work->z_adjustment = 0;
    work->route = selected->height > 0x7FFF ?
                  CANDIDATE_LEVEL_STOP_ZERO : CANDIDATE_LEVEL_TERMINAL;
    if (work->route == CANDIDATE_LEVEL_STOP_ZERO) return;

    for (;;) {
        uint16_t level_word = *(const GameWord *)level;
        uint32_t volume_address;
        const uint8_t *volume;
        const uint8_t *bounds;
        const DescriptorPacket *packet;
        int8_t delta_x, delta_z;
        int32_t x, y, z;

        level -= 0x18;
        iteration = (int16_t)(iteration + 1);
        work->level_cursor = level;
        work->level_iteration = iteration;
        if ((level_word & 0x50u) || index >= 10) goto next_level;
        index = (int16_t)(index + 1);
        work->table_index = index;
        volume = native_game_image.descriptor_pointers[index];
        volume_address = native_address((uint32_t)(uintptr_t)volume);
        if ((int32_t)volume_address < 0) goto next_level;
        packet = &native_game_image.descriptor_packets[index];
        /* Original packet +2/+3 are the low word's X/Z bytes, regardless
         * of how the native uint32_t is stored. Bounds start at +4. */
        bounds = (const uint8_t *)&packet->header;
        delta_x = (int8_t)((uint8_t)selected->cell_x - (uint8_t)(packet->extra >> 8));
        if (delta_x > 1 || delta_x < -1) goto next_level;
        delta_z = (int8_t)((uint8_t)selected->cell_z - (uint8_t)packet->extra);
        if (delta_z > 1 || delta_z < -1) goto next_level;

        work->x_adjustment = (int32_t)delta_x * 0x4000;
        /* D1 still has the original pointer's high word when
         * MOVE.B/EXT.W/SWAP/ASR.L computes this offset ($C27592-$C275AE).
         * A native load address must not change the resulting displacement. */
        work->z_adjustment = (int32_t)(((uint32_t)(uint16_t)(int16_t)delta_z << 16) |
                                       (volume_address >> 16)) >> 2;
        x = (int32_t)((uint32_t)(int32_t)selected->x_fraction +
                      (uint32_t)work->x_adjustment);
        y = selected->height;
        z = (int32_t)((uint32_t)(int32_t)selected->z_fraction +
                      (uint32_t)work->z_adjustment);
        work->x = x;
        work->y = y;
        work->z = z;
        if (!point_inside_bounds((const VolumeBounds *)bounds, x, y, z)) goto next_level;

        native_game_image.display_selection_flag_01 = 1;
        volume += 0xA;
        bounds += 0xA;
        for (;;) {
            uint32_t next;
            if (point_inside_bounds((const VolumeBounds *)bounds, x, y, z)) {
                work->volume_stream = volume;
                work->bounds_stream = bounds;
                work->route = (selected->f02w & 2u) ?
                              CANDIDATE_LEVEL_PLANES : CANDIDATE_LEVEL_STOP_ZERO;
                return;
            }
            next = *(const GameLong *)(bounds + 10);
            if ((int32_t)next < 0) break;
            bounds = ((uint8_t *)(uintptr_t)(next));
            volume = (*(const GamePointer *)(volume + 10));
        }
next_level:
        if (iteration >= count || index >= 10) return;
    }
}

/* The three MULS products and the final ADD.L sign test ($C276E2-$C27706). */
static int plane_is_nonnegative(CandidateLevelWork *work,
                                const uint8_t **normals, const uint8_t **bounds,
                                int32_t x, int32_t y, int32_t z) {
    int32_t dx, dz, first, third;
    int16_t dy;
    const uint8_t *n = *normals + 6;
    const uint8_t *b = *bounds;
    const Point3 *normal = (const Point3 *)n, *bound = (const Point3 *)b;
    dx = (int32_t)((uint32_t)x - (uint32_t)(int32_t)bound->x);
    dy = (int16_t)(y - bound->y);
    dz = (int32_t)((uint32_t)z - (uint32_t)(int32_t)bound->z);
    first = (int32_t)((uint32_t)((int32_t)normal->x * (int16_t)dx) +
                      (uint32_t)((int32_t)normal->y * dy));
    third = (int32_t)normal->z * (int16_t)dz;
    work->plane_d3 = dx;
    work->plane_d4 = (int32_t)(((uint32_t)y & 0xFFFF0000u) | (uint16_t)dy);
    *normals = n + 6;
    *bounds = b + 6;
    return (int32_t)((uint32_t)first + (uint32_t)third) >= 0;
}

static int16_t shift_point(const ControlRecord *selected, int offset, int shift) {
    return (int16_t)((*(GameWord *)((uint8_t *)selected + ((int32_t)offset))) >> shift);
}

static void point_for_planes(const CandidateLevelWork *work, int point_offset,
                             int32_t xyz[3]) {
    int shift = work->selected->detail_shift & 0x0F;
    xyz[0] = (int16_t)(work->selected->x_fraction +
                       shift_point(work->selected, point_offset, shift));
    xyz[1] = (int32_t)((uint32_t)work->selected->height +
                       (uint32_t)(int32_t)shift_point(work->selected,
                                                        point_offset + 2, shift));
    xyz[2] = (int16_t)(work->selected->z_fraction +
                       shift_point(work->selected, point_offset + 4, shift));
    xyz[0] = (int32_t)((uint32_t)xyz[0] + (uint32_t)work->x_adjustment);
    xyz[2] = (int32_t)((uint32_t)xyz[2] + (uint32_t)work->z_adjustment);
}

static int any_plane_nonnegative(CandidateLevelWork *work,
                                  const int32_t xyz[3]) {
    const uint8_t *normals = work->volume_stream + 0x10;
    const uint8_t *bounds = work->bounds_stream + 0xE;
    int16_t remaining = *(const GameWord *)(work->volume_stream + 14);
    for (;;) {
        if (plane_is_nonnegative(work, &normals, &bounds,
                                 xyz[0], xyz[1], xyz[2]))
            return 1;
        remaining = (int16_t)(remaining - 1);
        if (remaining <= 0) return 0;
    }
}

static int special_point_result(CandidateLevelWork *work) {
    int32_t xyz[3];
    point_for_planes(work, 0xAA, xyz);
    if (!any_plane_nonnegative(work, xyz)) return 0x20;
    point_for_planes(work, 0xB0, xyz);
    if (any_plane_nonnegative(work, xyz)) {
        work->terminal_from_planes = 1;
        return candidate_terminal_result(work->selected);
    }
    return 0x20;
}

static void settle_zero_class_velocity(CandidateLevelWork *work, const int32_t accumulated[3]) {
    ControlRecord *selected = work->selected;
    int32_t response[3];
    uint16_t level_flags;
    const LevelLink *level = (const LevelLink *)(work->level_cursor + 0x18);
    ModelDescriptor *linked;
    int i;

    for (i = 0; i < 3; i++)
        response[i] = (int32_t)((uint32_t)selected->velocity[i] -
                                (uint32_t)accumulated[i]);
    level_flags = level->flags;
    linked = placement_model_descriptor(level->descriptor);
    if (!(level_flags & 0x50u) && (int32_t)native_address((uint32_t)(uintptr_t)linked->data) > 0) {
        const uint8_t *data = linked->data;
        const int16_t offset = model_header_selector(data);
        if (offset != -1 &&
            ((*(data + 7 + (uint16_t)(offset & 0x0FFF))) & 0x10u)) {
            for (i = 0; i < 3; i++)
                response[i] = (int32_t)((uint32_t)response[i] +
                               (uint32_t)(selected->velocity[i] >> 1));
        }
    }
    for (i = 0; i < 3; i++) {
        selected->position[i] = (int32_t)((uint32_t)selected->position[i] - (uint32_t)response[i]);
    }
}

int walk_candidate_level_planes(CandidateLevelWork *work) {
    ControlRecord *selected = work->selected;
    int32_t xyz[3] = {work->x, (int16_t)work->y, work->z};
    int32_t accumulated[3] = {0, 0, 0};
    uint8_t kind = selected->object_type & 0xF0u;
    int remaining_steps = 8;
    int i;

    for (i = 0; i < 3; i++)
        xyz[i] = (int32_t)((uint32_t)xyz[i] +
                 (uint32_t)(int32_t)shift_point(selected, 0xA4 + 2 * i,
                                             selected->detail_shift & 0x0F));
    xyz[1] = (int16_t)xyz[1];
    if (!kind) {
        for (i = 0; i < 3; i++) {
            int32_t velocity = selected->velocity[i];
            accumulated[i] = (int32_t)(0u - (uint32_t)(velocity >> 3));
            xyz[i] = (int32_t)((uint32_t)xyz[i] - (uint32_t)(velocity >> 8));
        }
    }
    for (;;) {
        if (!any_plane_nonnegative(work, xyz)) {
            if (!kind) settle_zero_class_velocity(work, accumulated);
            return 0x20;
        }
        if (kind == 0x10u) return special_point_result(work);
        if (kind) return selected->height < 0 ? 0x10 : 0;
        if (--remaining_steps < 0) return selected->height < 0 ? 0x10 : 0;
        for (i = 0; i < 3; i++) {
            int32_t velocity = selected->velocity[i];
            accumulated[i] = (int32_t)((uint32_t)accumulated[i] +
                                       (uint32_t)(velocity >> 3));
            xyz[i] = (int32_t)((uint32_t)xyz[i] + (uint32_t)(velocity >> 8));
        }
    }
}
