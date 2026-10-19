/* Double-buffered display pages. */
#include "render/render_page.h"

#include "game/globals.h"
#include "game/memory.h"
#include "render/render_line.h"
#include "game/game_vars.h"

/* Each page has a four-plane pointer table and a five-entry table. */
#define PLANE_TABLE_BYTES 0x10
#define PAGE_TABLE_BYTES 0x14

void select_draw_page(void) {
    gaddr planes = PAGE0_PLANE_TABLE, pointers = PAGE0_POINTER_TABLE;
    if (GAME_VAR_GET(Vars_C4, draw_page)) {
        planes += PLANE_TABLE_BYTES;
        pointers += PAGE_TABLE_BYTES;
    }
    GAME_VAR_SET(Vars_C4, page_plane_table, planes);
    GAME_VAR_SET(Vars_C4, page_pointer_table, pointers);
}

void draw_page_debug_mark(void) {
    GAME_VAR_SET(Vars_C4, line_style, 0xfffff);
    GAME_VAR_SET(Vars_C4, current_colour, 13);
    if(GAME_VAR_GET(Vars_C4, draw_page)) draw_line(0,0,8,9);
}
