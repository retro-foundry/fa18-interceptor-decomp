/* Terrain template selector gates ($C1C40C). */
#include "world/template_gates.h"

#include "game/fault.h"
#include "game/globals.h"
#include "game/memory.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include "game/game_image.h"
#include "game/stream.h"
#include "world/template_cells.h"

static uint8_t *gates(int axis) { return ((axis == 0) ? (uint8_t *)((uint8_t *)&native_game_image.template_gates_x) : ((axis == 1) ? (uint8_t *)((uint8_t *)&native_game_image.template_gates_y) : (uint8_t *)((uint8_t *)&native_game_image.template_gates_z))); }

void build_template_bit_gates(void) {
    int axis, row;

    for (axis = 0; axis < 3; ++axis)
        for (row = 0; row < 2048; row += 4)
            *(GameLong *)(gates(axis) + row) = 0;

    for (axis = 0; axis < 3; ++axis) {
        for (row = 0; row < 128; ++row) {
            const TemplateCellSet *set = template_directory[axis][row];

            if (!set) {
                native_game_image.error_code = (uint16_t)(0x43 + axis);
                fault_hook();
                return;
            }
            for (int16_t i = 0; i < set->count; ++i) {
                uint16_t bit = (uint16_t)set->keys[i];
                int16_t word_offset = (int16_t)bit >> 5;
                uint8_t *at = gates(axis) + (16 * row + 4 * word_offset);
                Shape_l0 *at_ref = ((Shape_l0 *)at);
                at_ref->l0 = at_ref->l0 | (1u << (bit & 31u));
            }
        }
    }
}
