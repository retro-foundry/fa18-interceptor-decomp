/* Four active-plane submissions and selected-table display ($C2FD8C). */
#include "render/active_planes.h"

#include "render/display_records.h"
#include "game/globals.h"
#include "game/hardware.h"
#include "game/memory.h"
#include "render/render_polygon.h"
#include "render/chunky.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include "game/game_image.h"
#include "game/stream.h"


static void submit_plane(gaddr table, int index, uint16_t control, uint16_t size,
                         gaddr busy_count) {
    uint8_t *plane = game_image_ptr(GAME_PTR(PlaneTable, table)->plane[index] + 0x28u);
    NativeChunky *chunky=native_chunky_current();
    if(chunky && chunky->semantic_only) return;
    unsigned rows=size>>6;
    if(!rows) rows=1024;
    for(unsigned i=0;i<rows*20u;++i)
        if(!native_chunky_span(plane+2*i,0xffff,control==0x03FA?0xffff:0,2))
            ((GameWord *)plane)[i] = (int16_t)(control==0x03FA?0xffff:0);
    (void)busy_count; /* Hardware poll counters have no host event clock. */
}

static int select_record(int wide, const ActivePlaneHooks *hooks) {
    if (hooks && hooks->select_record)
        return hooks->select_record(wide, hooks->context);
    return prepare_display_records(wide, 0);
}

void submit_active_planes(const ActivePlaneHooks *hooks) {
    gaddr table = native_game_image.page.c4.vars.page_plane_table;
    uint16_t size = (uint16_t)((native_game_image.page.c4.vars.line_last_row << 6) + 0x14u);
    uint32_t saved_mask;
    int selected, polygon;
    int i;

    submit_plane(table,0,0x0100,size,0);
    submit_plane(table, 1, 0x03FA, size, ACTIVE_PLANE_BUSY_1);
    submit_plane(table, 2, native_game_image.page.c4.vars.condition_met_a ? 0x03FA : 0x0100,
                 size, ACTIVE_PLANE_BUSY_2);
    submit_plane(table, 3, 0x0100, size, ACTIVE_PLANE_BUSY_3);

    saved_mask = native_game_image.page.c4.vars.render_buffers_b[4];
    native_game_image.page.c4.vars.render_buffers_b[4] = ((const PlaneTable *)GAME_PTR(uint8_t, table))->plane[3];
    selected = select_record(0, hooks);
    if (!selected) {
        polygon = hooks && hooks->prepare_polygon
                ? hooks->prepare_polygon(hooks->context) : prepare_polygon();
        if (!polygon && native_game_image.page.c4.vars.condition_met_a) {
            if (hooks && hooks->composite) hooks->composite(hooks->context);
            else composite_polygon_plane(2, PLANE_CLEAR);
        }
    }
    native_game_image.page.c4.vars.render_buffers_b[4] = saved_mask;

    if (native_game_image.page.c4.vars.context_select || select_record(1, hooks)) {
        native_game_image.page.c4.vars.display_secondary_record = 0;
        return;
    }
    native_game_image.page.c4.vars.display_secondary_record = native_game_image.page.c4.vars.uB390.sB390.poly_vertices_word;
    for (i = 0; i < 5; ++i)
        native_game_image.page.c4.vars.display_secondary_record_02[i] = (*(uint32_t *)((uint8_t *)&native_game_image.page.c4.vars.uB390.sB390.uB392.poly_vertices_02 + (int32_t)(i * 4)));
}
