/* Terrain template selector gates ($C1C40C). */
#include "world/template_gates.h"

#include "game/fault.h"
#include "game/globals.h"
#include "game/memory.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include "game/game_image.h"
#include "game/stream.h"

static uint8_t *directory(int axis) { return ((axis == 0) ? (uint8_t *)((uint8_t *)&native_game_image.template_selector_x.at[0]) : ((axis == 1) ? (uint8_t *)((uint8_t *)&native_game_image.template_selector_y.at[0]) : (uint8_t *)((uint8_t *)&native_game_image.template_selector_z.at[0]))); }
static uint8_t *gates(int axis) { return ((axis == 0) ? (uint8_t *)((uint8_t *)&native_game_image.page.c1.vars.template_gates_x) : ((axis == 1) ? (uint8_t *)((uint8_t *)&native_game_image.page.c1.vars.template_gates_y) : (uint8_t *)((uint8_t *)&native_game_image.page.c1.vars.template_gates_z))); }

void build_template_bit_gates(void) {
    int axis, row;

    for (axis = 0; axis < 3; ++axis)
        for (row = 0; row < 2048; row += 4)
            *(GameLong *)(gates(axis) + row) = 0;

    for (axis = 0; axis < 3; ++axis) {
        for (row = 0; row < 128; ++row) {
            int16_t relative = ((WordTable *)directory(axis))->w[row];
            const uint8_t *list;
            int16_t bytes;
            uint32_t n, i;

            if (relative <= 0) {
                native_game_image.page.c4.vars.error_code = (uint16_t)(0x43 + axis);
                fault_hook();
                return;
            }
            list = directory(axis) + (int32_t)relative;
            bytes = *(const GameWord *)list;
            if (bytes < 0) continue;
            n = (uint16_t)((uint16_t)(bytes >> 1) - 1u);
            for (i = 0; i <= n; ++i) {
                uint16_t bit = (uint16_t)*(const GameWord *)(list + 2 + 2 * i);
                int16_t word_offset = (int16_t)bit >> 5;
                uint8_t *at = gates(axis) + (16 * row + 4 * word_offset);
                Shape_l0 *at_ref = ((Shape_l0 *)at);
                at_ref->l0 = at_ref->l0 | (1u << (bit & 31u));
            }
        }
    }
}
