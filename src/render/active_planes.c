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

#ifndef FA18_NATIVE
static void normalize_busy_count(gaddr count) {
    int16_t first = GAME_GET(Shape_w0_l0_w2, count, w0), second = GAME_GET(Shape_w0_l0_w2, count, w2);
    /* CLR.W/SWAP/MOVE.W clears the high word after the signed comparison. */
    GAME_SET(Shape_w0_l0_w2, count, l0, (uint16_t)(first > second ? first : second));
}

#endif

static void submit_plane(gaddr table, int index, uint16_t control, uint16_t size,
                         gaddr busy_count) {
    uint32_t plane = GAME_GET_OFF(u32, Shape_l0, table, l0, (gaddr)(index * 4)) + 0x28u;
#ifdef FA18_NATIVE
    NativeChunky *chunky=native_chunky_current();
    if(chunky && chunky->semantic_only) return;
    unsigned rows=size>>6;
    if(!rows) rows=1024;
    for(unsigned i=0;i<rows*20u;++i)
        if(!native_chunky_span(plane+2*i,0xffff,control==0x03FA?0xffff:0,2))
            GAME_SET_OFF(u16, Shape_w0, plane, w0, 2*i, control==0x03FA?0xffff:0);
    (void)busy_count; /* Hardware poll counters have no host event clock. */
#else
    if (busy_count) {
        GAME_SET(Shape_w0, busy_count, w0, (uint16_t)(GAME_GET(Shape_w0, busy_count, w0) + count_blitter_polls()));
        normalize_busy_count(busy_count);
    } else wait_blitter();
    custom_write(BLTCON0, control);
    custom_write_ptr(BLTCPT, plane);
    custom_write_ptr(BLTDPT, plane);
    custom_write(BLTSIZE, size);
#endif
}

static int select_record(int wide, const ActivePlaneHooks *hooks) {
    if (hooks && hooks->select_record)
        return hooks->select_record(wide, hooks->context);
    return prepare_display_records(wide, 0);
}

void submit_active_planes(const ActivePlaneHooks *hooks) {
    gaddr table = GAME_VAR_GET(Vars_C4, page_plane_table);
    uint16_t size = (uint16_t)((GAME_VAR_GET(Vars_C4, line_last_row) << 6) + 0x14u);
    uint32_t saved_mask;
    int selected, polygon;
    int i;

#ifdef FA18_NATIVE
    submit_plane(table,0,0x0100,size,0);
#else
    wait_blitter();
    custom_write(BLTCON0, 0x0100);
    custom_write(BLTCON1, 0);
    custom_write(BLTADAT, 0xFFFF);
    custom_write(BLTAFWM, 0xFFFF);
    custom_write(BLTALWM, 0xFFFF);
    custom_write(BLTBMOD, 1);
    custom_write(BLTCMOD, 1);
    custom_write(BLTDMOD, 1);
    {
        uint32_t plane = GAME_GET(Shape_l0_lC, table, l0) + 0x28u;
        custom_write_ptr(BLTCPT, plane);
        custom_write_ptr(BLTDPT, plane);
        custom_write(BLTSIZE, size);
    }
#endif
    submit_plane(table, 1, 0x03FA, size, ACTIVE_PLANE_BUSY_1);
    submit_plane(table, 2, GAME_VAR_GET(Vars_C4, condition_met_a) ? 0x03FA : 0x0100,
                 size, ACTIVE_PLANE_BUSY_2);
    submit_plane(table, 3, 0x0100, size, ACTIVE_PLANE_BUSY_3);

    saved_mask = GAME_VAR_GET(Vars_C4, poly_mask_plane);
    GAME_VAR_SET(Vars_C4, poly_mask_plane, GAME_GET(Shape_l0_lC, table, lC));
    selected = select_record(0, hooks);
    if (!selected) {
        polygon = hooks && hooks->prepare_polygon
                ? hooks->prepare_polygon(hooks->context) : prepare_polygon();
        if (!polygon && GAME_VAR_GET(Vars_C4, condition_met_a)) {
            if (hooks && hooks->composite) hooks->composite(hooks->context);
            else composite_polygon_plane(2, PLANE_CLEAR);
        }
    }
    GAME_VAR_SET(Vars_C4, poly_mask_plane, saved_mask);

    if (GAME_VAR_GET(Vars_C4, context_select) || select_record(1, hooks)) {
        GAME_VAR_SET(Vars_C4, display_secondary_record, 0);
        return;
    }
    GAME_VAR_SET(Vars_C4, display_secondary_record, GAME_VAR_GET(Vars_C4, poly_vertices_word));
    for (i = 0; i < 5; ++i)
        GAME_VAR_SET_OFF(u32, Vars_C4, display_secondary_record_02, (gaddr)(i * 4), GAME_VAR_GET_OFF(u32, Vars_C4, poly_vertices_02, (gaddr)(i * 4)));
}
