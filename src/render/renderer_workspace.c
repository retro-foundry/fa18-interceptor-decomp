/* Source renderer workspace operations; no device registers. */
#include "render/render_state.h"
#include "game/shapes.h"
#include "game/game_image.h"
#define BLOCK_BYTES 40

void clear_renderer_blocks(gaddr blocks) {
    gaddr block[4];
    int i, n;
    for (i = 0; i < 4; i++) block[i] = rd_u32(GAME_ADDR(Shape_l0, blocks, l0) + (gaddr)(4 * i));
    for (i = 0; i < 4; i++)
        for (n = 0; n < BLOCK_BYTES; n += 4) wr_u32(GAME_ADDR(Shape_l0, block[i], l0) + (gaddr)n, 0);
}

void fill_column(gaddr *dest, uint16_t value, int16_t stride) {
    int i;
    for (i = 0; i < 16; i++) {
        (*GAME_REF(GameWord, *dest)) = value;
        *dest += (gaddr)(int32_t)stride;
    }
}
