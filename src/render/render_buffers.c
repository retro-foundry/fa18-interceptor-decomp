#include "render/render_buffers.h"
#include <string.h>

#include "game/globals.h"
#include "game/hardware.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#ifdef FA18_NATIVE
#include "render/raster.h"
#include "render/chunky.h"
#include "game/game_image.h"
#endif

static void clear_longs(gaddr buffer, int count) {
#ifdef FA18_NATIVE
    /* Work banks are ordinary contiguous host storage, separate from the
     * indexed display pages. Validate once, rather than once per word. */
    memset(native_storage_range(buffer,(size_t)count*4),0,(size_t)count*4);
#else
    int i;
    for (i = 0; i < count; i++) wr_u32(GAME_ADDR(Shape_l0, buffer, l0) + (gaddr)(4 * i), 0);
#endif
}

void clear_render_buffers(void) {
    int i, used = native_game_image.page.c4.vars.fifth_buffer_used != 0;
    /* The original clears the buffers interleaved, a long of each at a
     * time; they do not overlap. */
#ifdef FA18_NATIVE
    for(i=0;i<4+used;++i) clear_longs(rd_u32(GAME_ADDR(Vars_C4, Vars_C4_base, render_buffers_a) + 4*(gaddr)i),RENDER_BUFFER_LONGS);
#else
    for (i = 0; i < RENDER_BUFFER_LONGS; i++) {
        int b;
        for (b = 0; b < 4; b++) wr_u32(GAME_ADDR(Shape_l0, rd_u32(GAME_ADDR(Vars_C4, Vars_C4_base, render_buffers_a) + (gaddr)(4 * b)), l0) + (gaddr)(4 * i), 0);
        if (used) wr_u32(GAME_ADDR(Shape_l0, native_game_image.page.c4.vars.render_buffers_a_10, l0) + (gaddr)(4 * i), 0);
    }
#endif
    for (i = 0; i < 5; i++) clear_longs(rd_u32(GAME_ADDR(Vars_C4, Vars_C4_base, render_buffers_b) + (gaddr)(4 * i)), RENDER_BUFFER_LONGS);
}

void blit_mask_between_planes(void) {
    gaddr table = native_game_image.page.c4.vars.page_plane_table;
    uint32_t offset = native_game_image.page.c4.vars.poly_plane_offset;
    uint32_t plane0 = GAME_REF(Shape_l0_l4, table)->l0 + offset, plane1 = GAME_REF(Shape_l0_l4, table)->l4 + offset;

#ifdef FA18_NATIVE
    native_raster_copy_masked(native_game_image.page.c4.vars.poly_mask_source,plane0,plane1,native_game_image.page.c4.vars.poly_blit_size);
#else
    wait_blitter();
    custom_write(BLTCON0, 0x0FCA);
    custom_write(BLTCON1, 0x0002);
    custom_write_ptr(BLTAPT, native_game_image.page.c4.vars.poly_mask_source);
    custom_write_ptr(BLTBPT, plane0);
    custom_write_ptr(BLTCPT, plane1);
    custom_write_ptr(BLTDPT, plane1);
    custom_write(BLTSIZE, native_game_image.page.c4.vars.poly_blit_size);
#endif
}

uint32_t clear_page_plane_tops(void) {
    NativeChunky *chunky=native_chunky_current();
    if(chunky) {
        for(unsigned page=0;page<2;++page) {
            memset(chunky->pages[page],0,320);memset(chunky->materials[page],0,320);
            native_chunky_changed(chunky,page);
        }
        return 0;
    }
    const uint32_t pattern=0; /* C2F59A-C2F5AA, shared by all ten stores. */
    int page, plane, i;
    for (page = 0; page < 2; page++)
        for (plane = 0; plane < 4; plane++) {
            gaddr p = rd_u32(GAME_ADDR(Vars_C4, Vars_C4_base, page0_plane_table) + (gaddr)(16 * page + 4 * plane));
            for (i = 0; i < 10; i++) wr_u32(GAME_ADDR(Shape_l0, p, l0) + (gaddr)(4 * i), pattern);
        }
    return pattern;
}

/* The C pointer and modulo the lane blit uses. */
static void lane_source(uint16_t size, uint32_t *c_pointer, int16_t *c_modulo) {
    int16_t row = (int16_t)(((int16_t)native_game_image.page.c4.vars.poly_max_y) - native_game_image.page.c4.vars.redraw_state_word - 0xB7);
    int16_t modulo = (int16_t)(3 - (int16_t)(size & 0x3F));
    uint32_t c = LANE_PATTERN + (uint32_t)(int32_t)(int16_t)(row * 4) - 2;
    if (modulo != 1 && (int16_t)(native_game_image.page.c4.vars.poly_min_x >> 4) == (int16_t)(((int16_t)native_game_image.page.c4.vars.span_origin) + 12)) c -= 2;
    *c_pointer = c;
    *c_modulo = modulo;
}

void blit_lane(int16_t plane_offset, int pattern) {
    uint32_t plane = rd_u32(GAME_ADDR(Shape_l0, native_game_image.page.c4.vars.page_plane_table, l0) + (gaddr)(int32_t)plane_offset) + native_game_image.page.c4.vars.poly_plane_offset;
    uint16_t size = native_game_image.page.c4.vars.poly_blit_size;
    uint32_t c;
    int16_t modulo;

    lane_source(size, &c, &modulo);
#ifdef FA18_NATIVE
    native_raster_lane(native_game_image.page.c4.vars.poly_mask_source,c,plane,size,modulo,pattern&1);
#else
    wait_blitter();
    custom_write(BLTCON0, (pattern & 1) ? 0x0FEC : 0x0F4C);
    custom_write(BLTCON1, 0x0002);
    custom_write_ptr(BLTAPT, native_game_image.page.c4.vars.poly_mask_source);
    custom_write_ptr(BLTCPT, c);
    custom_write(BLTCMOD, (uint16_t)modulo);
    custom_write_ptr(BLTBPT, plane);
    custom_write_ptr(BLTDPT, plane);
    custom_write(BLTSIZE, size);
#endif
}
