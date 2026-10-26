/* The scene template stream and its control-record creation ($C28B34). */
#include <string.h>
#include "world/scene_dispatch.h"

#include "game/globals.h"
#include "math/matrix.h"
#include "flight/control_records.h"
#include "math/fixed_math.h"
#include "cockpit/numbers.h"
#include "game/stages.h"
#include "flight/record_layouts.h"
#include "game/records.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include "game/game_image.h"
#include "game/stream.h"

static int16_t record_offset(uint16_t index) {
    return (int16_t)(uint16_t)(index << 9);
}

static uint8_t template_kind(const uint8_t *descriptor) {
    int16_t selector = *(const int16_t *)descriptor;
    uint16_t offset;

    if (selector >= 0) selector = (selector & 0x4000) ? *(const int16_t *)(descriptor + 2) : *(const int16_t *)(descriptor + 4);
    offset = (uint16_t)selector & 0x0FFFu;
    return (*(const uint8_t *)((const uint8_t *)&((const SceneDescriptor *)descriptor)->attributes + (offset))) & 15u;
}

static int16_t adjustment(uint16_t bits, int shift, uint8_t sign_bit) {
    int16_t value = (int16_t)((bits >> shift) & 3u);
    if ((uint8_t)native_game_image.sample_fraction & sign_bit) value = (int16_t)-value;
    return value;
}

static Waypoint *geometry(uint16_t offset) {
    uint8_t *base = ((uint8_t *)&native_game_image.view_parameter_table);
    return (Waypoint *)(base + (int32_t)*(GameWord *)(base + (int32_t)(int16_t)offset));
}

static void record_components(ControlRecord *record, int16_t x, int16_t z, int16_t dx, int16_t dz, int32_t height) {
    uint32_t x_fixed = ((uint32_t)(int32_t)x<<22)+((uint32_t)(int32_t)dx<<8);
    uint32_t z_fixed = ((uint32_t)(int32_t)z<<22)+((uint32_t)(int32_t)dz<<8);

    record->cell_x = x;
    record->cell_z = z;
    record->x_fraction = dx;
    record->z_fraction = dz;
    record->height = height;
    record->position[0] = x_fixed;
    record->position[1] = (uint32_t)height << 8;
    record->position[2] = z_fixed;
}

static void create_record(ControlRecord *record, uint8_t type, uint8_t index, uint8_t kind, uint16_t source_word, uint16_t flags, Waypoint *parameters, int8_t previous_status) {
    int16_t x = parameters->cell_x, z = parameters->cell_z;
    int16_t dx = parameters->x_fraction, dz = parameters->z_fraction;
    int32_t height = parameters->height;
    int i;

    memset(record, 0, 41 * 4);
    record->detail_shift = kind;
    record->object_type = type;
    record->record_index = index;
    record->view_entry = (uint8_t)((source_word >> 8) & 0x7Fu);
    if (flags & 0x8000u) record->head = (uint16_t)((record->head & 0xFF00u) | (uint8_t)(((uint8_t)record->head) | 8u));
    else if ((type & 0xF0u) == 0x10u)
        native_game_image.scene_dispatch_created = (uint8_t)(native_game_image.scene_dispatch_created + 1);
    if (flags & 0x4000u) record->kind = 8;
    if (flags & 0x2000u) record->head = (uint16_t)((record->head & 0xFF00u) | (uint8_t)(((uint8_t)record->head) | 1u));

    if (flags & 0x1000u) {
        int16_t add_x, add_z;
        if (native_game_image.sequence_flag) {
            add_x = native_game_image.scene_dispatch_shift_x;
            add_z = native_game_image.scene_dispatch_shift_z;
        } else {
            uint16_t bits = (uint16_t)native_game_image.sample_fraction;
            add_x = adjustment(bits, 1, 0x10u);
            add_z = adjustment(bits, 2, 0x20u);
            native_game_image.scene_dispatch_shift_x = add_x;
            native_game_image.scene_dispatch_shift_z = add_z;
        }
        if (flags & 0x80u) {
            add_x = (int16_t)(add_x >> 1);
            add_z = (int16_t)(add_z >> 1);
        }
        x = (int16_t)(x + add_x);
        z = (int16_t)(z + add_z);
    }

    record->zone = (uint8_t)(previous_status + 1);
    record->region_state = 3;
    if ((type & 0xF0u) != 0x20u) record->head = (uint16_t)(record->head | 0x1080u);

    if ((int16_t)source_word < 0) {
        uint16_t selector = source_word & 0x7F00u;
        if (selector) {
            Waypoint *at = geometry((uint16_t)(selector >> 7));
            memcpy(&record->view_a, &at->cell_x, 4 * 2);
            record->view_e = at->height;
        }
        record->view_link = 0xFF;
    } else {
        record->view_a = x;
        record->view_b = z;
        record->view_c = dx;
        record->view_d = dz;
        record->view_e = height;
        record->view_link = (uint8_t)((source_word >> 8) | 0x80u);
    }

    if (height) {
        record->command_flags = (uint8_t)(record->command_flags | 0xE0u);
        record->target_speed = 0x2000;
        record->speed = 0x2000;
    }
    record->head = (uint16_t)((record->head | 0x0140u) & 0x7FFFu);
    record->stores = 0x44;
    record->gun_rounds = 0x1F4;
    record->fuel = 0x0061A800u;
    record->weapon_state = 0x3D;
    record->marker_heading = 0xFF;
    record->control_flags = 0x06;
    record->control_flags = 0x10;
    record_components(record, x, z, dx, dz, height);
    set_record_orientation(record, 0, 0, 0);
}

int dispatch_scene_records(const SceneStreamEntry *entry, uint16_t count, int8_t previous_status) {
    uint32_t remaining = (uint32_t)count + 1u;
    int status = previous_status;

    while (remaining--) {
        int8_t incoming_status = previous_status;
        const SceneStreamEntry *current = entry;
        int16_t template_offset = current->template_offset;
        uint8_t type = (uint8_t)current->type_word;
        uint16_t source_word = current->source_word;
        uint16_t flags = (uint16_t)current->flags_word;
        uint8_t index = (uint8_t)(source_word & 0x7Fu);
        ControlRecord *record = control_record_at((int32_t)record_offset(index));
        ModelDescriptor *slot;
        const ModelDescriptor *template_slot;
        uint8_t *descriptor;
        uint8_t kind;
        int i;

        ++entry;
        status = -1;
        previous_status = -1;
        if ((flags & 0x0F00u) && (uint8_t)((flags >> 8) & 15u) != native_game_image.mode_select) continue;
        if (((uint8_t)record->head) & 0x40u) continue;

        slot = &native_game_image.model_descriptors[16 + index];
        template_slot = (const ModelDescriptor *)((const uint8_t *)native_game_image.model_descriptors + (int32_t)template_offset);
        *slot = *template_slot;
        descriptor = slot->data;
        kind = template_kind(descriptor);
        if (((int8_t)native_game_image.scene_dispatch_admitted) <= ((int8_t)native_game_image.scene_dispatch_created)) continue;
        if (record->object_type == 0x15 && record->cell_x) continue;
        if (((uint8_t)record->head) & 0x40u) continue;

        create_record(record, type, index, kind, source_word, flags, geometry((uint16_t)current->geometry_offset), incoming_status);
        status = 0;
        previous_status = 0;
    }
    return status;
}

int initialize_scene_record(const SceneStreamEntry *stream) {
    int status = dispatch_scene_records(stream, 0, -2);
    if (status >= 0) {
        uint16_t index = stream->source_word & 0x7Fu;
        ControlRecord *record = control_record_at((int32_t)record_offset(index));
        aim_record_at_view(record, stream);
    }
    return status;
}

static void initialize_special_scene_record(void) {
    ControlRecord *source = control_record_at(0);
    ControlRecord *record = control_record_at((int32_t)(0x800u));
    ControlRecord *viewed = control_record_at((int32_t)native_game_image.view_record);
    int32_t point[3];
    uint16_t x, z;
    int i;

    native_game_image.stream_mode = 4;
    native_game_image.script_record = 0x800;
    memcpy(record, source, 64 * 4);
    native_game_image.model_descriptors[20] = native_game_image.model_descriptors[3];
    update_view_matrix();
    local_to_world(viewed, &native_game_image.view_matrix, 0, 0, 0x48, point);
    record->object_type = 0x10;
    for (i = 0; i < 3; ++i) record->position[i] = point[i];
    x = (uint16_t)((uint16_t)((uint32_t)point[0] >> 16) >> 6);
    z = (uint16_t)((uint16_t)((uint32_t)point[2] >> 16) >> 6);
    record->cell_x = x;
    record->cell_z = z;
    record->cell_square = (uint8_t)((3u - (x & 3u)) + 4u * (3u - (z & 3u)));
    record->zone = 1;
    record->view_a = 0xFFFF;
    record->kind = 0;
    record->record_index = 4;
    native_game_image.history_count = 0;
    native_game_image.history_next = 0;
}

void initialize_scene_from_mode(const SceneDispatchHooks *hooks) {
    uint8_t raw_mode;
    int16_t mode, variant, entry_offset, shift;
    const uint8_t *block;
    uint8_t *stream;
    const SceneStreamEntry *entry;
    int first = 1;

    format_date_line();
    if (hooks && hooks->after_date) hooks->after_date(hooks->context);
    native_game_image.scene_dispatch_created = 0;
    native_game_image.scene_dispatch_aux = 0;
    native_game_image.scene_dispatch_gate = 0;
    raw_mode = native_game_image.mode_select;
    if (raw_mode == 0x7Du) {
        initialize_special_scene_record();
        if (hooks && hooks->special) hooks->special(hooks->context);
        return;
    }
    mode = (raw_mode == 0x7Eu || raw_mode == 0x7Fu) ? 10 : (int8_t)raw_mode;
    if (mode > 9 && raw_mode != 0x7Eu && raw_mode != 0x7Fu) return;
    variant = native_game_image.sequence_flag ? native_game_image.scene_dispatch_variant : ((uint16_t)native_game_image.sample_fraction & 3u);
    if (!native_game_image.sequence_flag && variant) {
        --variant;
        native_game_image.scene_dispatch_variant = variant;
    }
    entry_offset = (int16_t)((mode - 1) * 12 + variant * 4);
    block = SCENE_DISPATCH_TABLE + (int32_t)(*(int16_t *)((uint8_t *)&native_game_image.scene_data + (int32_t)entry_offset));
    native_game_image.scene_dispatch_admitted = (uint8_t)*(const int16_t *)((uint8_t *)&native_game_image.scene_data + (int32_t)entry_offset + 2);   /* the low byte of the entry's second word */
    shift = mode_offset();
    stream = block + (int32_t)*(const GameWord *)(block + ((int32_t)shift));
    native_game_image.post_input_record_list = stream;
    entry = (const SceneStreamEntry *)stream;
    if (hooks && hooks->selected) hooks->selected(stream, hooks->context);

    for (;;) {
        int accepted = first || (int8_t)((uint16_t)entry->flags_word & 0x7Fu) <= ((int8_t)native_game_image.scene_dispatch_limit);
        if (hooks && hooks->scan) hooks->scan(entry, accepted, first, hooks->context);
        else if (accepted) (void)initialize_scene_record(entry);
        first = 0;
        ++entry;
        if (entry->template_offset < 0) break;
    }
    if (hooks && hooks->finished) hooks->finished(entry, hooks->context);
}
