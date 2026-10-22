/* Double-buffered display pages. */
#include "render/render_page.h"

#include "game/globals.h"
#include "game/memory.h"
#include "render/render_line.h"
#include "game/game_vars.h"
#include "game/game_image.h"

/* Each page has a four-plane pointer table and a five-entry table. */
#define PLANE_TABLE_BYTES 0x10
#define PAGE_TABLE_BYTES 0x14

void select_draw_page(void) {
    const uint8_t *planes = ((uint8_t *)&native_game_image.page.c4.vars.page0_plane_table);
    const uint8_t *pointers = GAME_PTR(uint8_t, PAGE0_POINTER_TABLE);
    if (native_game_image.page.c4.vars.draw_page) {
        planes += PLANE_TABLE_BYTES;
        pointers += PAGE_TABLE_BYTES;
    }
    native_game_image.page.c4.vars.page_plane_table = (const PlaneTable *)planes;
    native_game_image.page.c4.vars.page_pointer_table = (uint8_t *)pointers;
}

void draw_page_debug_mark(void) {
    native_game_image.page.c4.vars.u56E6.line_style = 0xfffff;
    native_game_image.page.c4.vars.u5954.current_colour = 13;
    if(native_game_image.page.c4.vars.draw_page) draw_line(0,0,8,9);
}
