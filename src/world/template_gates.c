/* Terrain template selector gates ($C1C40C). */
#include "world/template_gates.h"

#include "game/fault.h"
#include "game/globals.h"
#include "game/memory.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include "game/game_image.h"
#include "game/stream.h"

static const gaddr directory[3] = {TEMPLATE_SELECTOR_X, TEMPLATE_SELECTOR_Y, TEMPLATE_SELECTOR_Z};
static const gaddr gates[3] = {TEMPLATE_GATES_X, TEMPLATE_GATES_Y, TEMPLATE_GATES_Z};

void build_template_bit_gates(void) {
    int axis, row;

    for (axis = 0; axis < 3; ++axis)
        for (row = 0; row < 2048; row += 4)
            wr_u32(GAME_ADDR(Shape_l0, gates[axis], l0) + (gaddr)row, 0);

    for (axis = 0; axis < 3; ++axis) {
        for (row = 0; row < 128; ++row) {
            int16_t relative = rd_s16(GAME_ADDR(Shape_w0, directory[axis], w0) + (gaddr)(2 * row));
            gaddr list;
            int16_t bytes;
            uint32_t n, i;

            if (relative <= 0) {
                native_game_image.page.c4.vars.error_code = (uint16_t)(0x43 + axis);
                fault_hook();
                return;
            }
            list = directory[axis] + (gaddr)(int32_t)relative;
            bytes = ((int16_t)stream_word(list));
            if (bytes < 0) continue;
            n = (uint16_t)((uint16_t)(bytes >> 1) - 1u);
            for (i = 0; i <= n; ++i) {
                uint16_t bit = rd_u16(GAME_ADDR(Shape_w0_w2, list, w2) + (gaddr)(2 * i));
                int16_t word_offset = (int16_t)bit >> 5;
                uint8_t *at = GAME_REF(uint8_t, gates[axis] + (gaddr)(16 * row + 4 * word_offset));
                Shape_l0 *at_ref = ((Shape_l0 *)at);
                at_ref->l0 = at_ref->l0 | (1u << (bit & 31u));
            }
        }
    }
}
