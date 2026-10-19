/* Polygon compositing.
 *
 * Polygons are rasterised by drawing their outline with one-dot lines into a
 * single-plane mask buffer and filling it with the blitter. The filled mask is
 * then applied to each of the page's bitplanes: planes whose colour bit is set
 * get the mask ORed in, the others get it cleared. All blits run descending,
 * from the last word of the bounding box. */
#include "render/render_polygon.h"

#include "game/globals.h"
#include "game/hardware.h"
#include "game/memory.h"
#include "render/plot.h"
#include "render/render_buffers.h"
#include "render/render_line.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#ifdef FA18_NATIVE
#include "render/raster.h"
#include "render/canvas.h"
#include "render/chunky.h"
#include "game/game_image.h"
#endif

/* Mask (A) combined with the page plane (B) into the plane (D). */
#ifndef FA18_NATIVE
static const uint16_t composite_minterm[] = {
    [PLANE_CLEAR] = MINTERM_NOTA_AND_B,
    [PLANE_SET] = MINTERM_A_OR_B,
    [PLANE_COMPLEMENT] = MINTERM_A_XOR_B,
};
#endif

void composite_polygon_plane(int plane_index, PlaneOp op) {
    gaddr planes = native_game_image.page.c4.vars.page_plane_table;
    gaddr plane = rd_u32(GAME_ADDR(Shape_l0, planes, l0) + (gaddr)(int32_t)(int16_t)(plane_index * 4));
    gaddr dest = plane + native_game_image.page.c4.vars.poly_plane_offset;

    native_game_image.page.c4.vars.u5956.poly_plane_bits = (uint16_t)(native_game_image.page.c4.vars.u5956.poly_plane_bits >> 1);

#ifdef FA18_NATIVE
    native_raster_composite(native_game_image.page.c4.vars.poly_mask_source,dest,native_game_image.page.c4.vars.poly_blit_size,op);
#else
    wait_blitter();
    custom_write(BLTCON0, (uint16_t)(SRCA | SRCB | DEST | composite_minterm[op]));
    custom_write(BLTCON1, BLITREVERSE);
    custom_write_ptr(BLTAPT, native_game_image.page.c4.vars.poly_mask_source);
    custom_write_ptr(BLTBPT, dest);
    custom_write_ptr(BLTDPT, dest);
    custom_write(BLTSIZE, native_game_image.page.c4.vars.poly_blit_size);
#endif
}

/* One-dot blitter lines draw a single pixel per raster row, so the area fill
 * that follows toggles exactly once per edge on every row it crosses. The
 * shared vertex row belongs to one edge only (setup_line starts below the
 * upper end), and horizontal edges contribute nothing. */
void draw_polygon_edge(int16_t x0, int16_t y0, int16_t x1, int16_t y1, int16_t last_row) {
    LineSetup edge;
#ifndef FA18_NATIVE
    gaddr start;
#endif

    if (!setup_line(x0, y0, x1, y1, last_row, 0, 1, &edge)) return;
#ifdef FA18_NATIVE
    native_raster_line(native_game_image.page.c4.vars.render_buffers_b[4],&edge,PLANE_COMPLEMENT,1);
#else
    start = native_game_image.page.c4.vars.render_buffers_b[4] + (gaddr)edge.offset;

    wait_blitter();
    custom_write(BLTCON0, (uint16_t)(edge.shift + (SRCA | SRCC | DEST | MINTERM_LINE_XOR)));
    custom_write(BLTCON1, edge.con1);
    custom_write(BLTAMOD, (uint16_t)edge.step_both);
    custom_write(BLTDMOD, 40);
    custom_write(BLTCMOD, 40);
    custom_write(BLTAPTL, (uint16_t)edge.error);
    custom_write_ptr(BLTDPT, start);
    custom_write_ptr(BLTCPT, start);
    custom_write_ptr(BLTAFWM, 0xFFFFFFFFu);
    custom_write(BLTBDAT, 0xFFFF);
    custom_write(BLTADAT, 0x8000);
    custom_write(BLTBMOD, (uint16_t)edge.step_minor);
    custom_write(BLTSIZE, edge.size);
#endif
}

void clear_polygon_mask(void) {
    gaddr mask = native_game_image.page.c4.vars.poly_mask_end;

#ifdef FA18_NATIVE
    native_raster_clear(mask,native_game_image.page.c4.vars.poly_blit_size);
#else
    /* A, B and D all address the mask; NOT A AND B is zero everywhere. */
    wait_blitter();
    custom_write(BLTCON0, (uint16_t)(SRCA | SRCB | DEST | MINTERM_NOTA_AND_B));
    custom_write(BLTCON1, BLITREVERSE);
    custom_write_ptr(BLTAPT, mask);
    custom_write_ptr(BLTBPT, mask);
    custom_write_ptr(BLTDPT, mask);
    custom_write(BLTSIZE, native_game_image.page.c4.vars.poly_blit_size);
#endif
}

static int16_t abs16(int16_t v) { return v < 0 ? (int16_t)-v : v; }

/* The bounding box as the original scans it: the first two points order
 * each axis, and every later point only moves the side it passes (the
 * third point moves the minimum when below it, else the maximum). */
static void polygon_bounds(gaddr v, int count, int16_t *minx, int16_t *miny, int16_t *maxx, int16_t *maxy) {
    int16_t x0 = ((int16_t)GAME_REF(Shape_w0_w2_w4_w6_w8_wA, v)->w0), y0 = ((int16_t)GAME_REF(Shape_w0_w2_w4_w6_w8_wA, v)->w2), x1 = ((int16_t)GAME_REF(Shape_w0_w2_w4_w6_w8_wA, v)->w4), y1 = ((int16_t)GAME_REF(Shape_w0_w2_w4_w6_w8_wA, v)->w6);
    int16_t x2 = ((int16_t)GAME_REF(Shape_w0_w2_w4_w6_w8_wA, v)->w8), y2 = ((int16_t)GAME_REF(Shape_w0_w2_w4_w6_w8_wA, v)->wA);
    int i;
    if (x1 < x0) { int16_t t = x0; x0 = x1; x1 = t; }
    if (x2 < x0) x0 = x2; else if (x2 > x1) x1 = x2;
    if (y1 < y0) { int16_t t = y0; y0 = y1; y1 = t; }
    if (y2 < y0) y0 = y2; else if (y2 > y1) y1 = y2;
    for (i = 3; i < count; i++) {
        int16_t x = rd_s16(GAME_ADDR(Shape_w0_w2_w4_w6_w8_wA, v, w0) + (gaddr)(4 * i)), y = rd_s16(GAME_ADDR(Shape_w0_w2_w4_w6_w8_wA, v, w0) + (gaddr)(4 * i + 2));
        if (x <= x0) x0 = x; else if (x > x1) x1 = x;
        if (y <= y0) y0 = y; else if (y > y1) y1 = y;
    }
    *minx = x0; *maxx = x1; *miny = y0; *maxy = y1;
}

int prepare_polygon(void) { return prepare_polygon_to_row(((int16_t)native_game_image.page.c4.vars.line_last_row)); }

int prepare_polygon_to_row(int16_t last) {
    int16_t minx, miny, maxx, maxy, height, width;
    gaddr v = POLY_VERTICES + 2;
    int16_t count = ((int16_t)native_game_image.page.c4.vars.uB390.sB390.poly_vertices_word), i;

    polygon_bounds(v, count, &minx, &miny, &maxx, &maxy);
    if (miny > last) return 1;
    height = abs16((int16_t)(maxy - miny));
    width = abs16((int16_t)(maxx - minx));
    if (height > 2 ? width > 1 : height == 2 ? width > 2 : 0) goto fill;
    if (height > 2 || (height < 2 && width > 1)) {
        uint32_t style = native_game_image.page.c4.vars.u56E6.line_style;
        if (!native_game_image.page.c4.vars.keep_line_style) native_game_image.page.c4.vars.u56E6.line_style = 0x000FFFFFu;
        draw_line(minx, miny, maxx, maxy);
        native_game_image.page.c4.vars.u56E6.line_style = style;
        return 1;
    }
    {
        int16_t row = (int16_t)(miny + 1);
        if (row > last) return 1;
        if (height == 2) plot_pixel_block(maxx, row);
        else if (width == 0) plot_pixel(minx, row);
        else plot_pixel_pair(maxx, row);
        return 1;
    }

fill:
    {
        int16_t left = (int16_t)(minx - 1 < 0 ? 0 : minx - 1);
        int16_t words, modulo, clipped = 0;
        int32_t corner, cut = 0;
        uint16_t size;

        native_game_image.page.c4.vars.poly_min_x = left;
        native_game_image.page.c4.vars.poly_max_x = maxx;
        native_game_image.page.c4.vars.poly_min_y = miny;
        native_game_image.page.c4.vars.poly_max_y = maxy;
        native_game_image.page.c4.vars.u5956.poly_plane_bits = native_game_image.page.c4.vars.u5954.current_colour;
        native_game_image.page.c4.vars.poly_edges_left = (int16_t)(count - 1);
#if defined(FA18_AMIGA_RTG040) && defined(__GNUC__)
        NativeChunky *chunky=native_chunky_current();
        if(count>=3 && chunky && chunky->semantic_only) {
            /* Suppressed raster edges only prepare a local LineSetup. The
             * original counter reaches zero before the final closing edge. */
            native_game_image.page.c4.vars.poly_edges_left = 0;
        } else
#endif
        {
        i = 0;
        do {
            gaddr p = v + (gaddr)(4 * i);
            draw_polygon_edge(GAME_REF(Shape_w0_w2_w4_w6, p)->w0, GAME_REF(Shape_w0_w2_w4_w6, p)->w2, GAME_REF(Shape_w0_w2_w4_w6, p)->w4, GAME_REF(Shape_w0_w2_w4_w6, p)->w6, last);
            i++;
            native_game_image.page.c4.vars.poly_edges_left = (int16_t)(native_game_image.page.c4.vars.poly_edges_left - 1);
        } while (native_game_image.page.c4.vars.poly_edges_left > 0);
        draw_polygon_edge(rd_s16(GAME_ADDR(Shape_w0_w2, v, w0) + (gaddr)(4 * i)), rd_s16(GAME_ADDR(Shape_w0_w2, v, w0) + (gaddr)(4 * i + 2)), GAME_REF(Shape_w0_w2, v)->w0, GAME_REF(Shape_w0_w2, v)->w2, last);
        }

        words = (int16_t)((maxx >> 4) - (left >> 4));
        modulo = (int16_t)(0x27 - 2 * words);
        corner = (int32_t)(uint16_t)(maxy * 40) + (int16_t)(2 * (maxx >> 4));
        if (maxy > last) {
            clipped = (int16_t)(maxy - last);
            cut = (int16_t)(clipped * 40);
        }
        native_game_image.page.c4.vars.poly_plane_offset = corner - cut;
        native_game_image.page.c4.vars.poly_mask_end = corner + ((int32_t)native_game_image.page.c4.vars.render_buffers_b[4]) - cut;
        native_game_image.page.c4.vars.poly_mask_source = ((int32_t)native_game_image.page.c4.vars.poly_mask_end);
        size = (uint16_t)(((uint16_t)((int16_t)(maxy - miny + 1) - clipped) << 6) + (uint16_t)(words + 1));
        native_game_image.page.c4.vars.poly_blit_size = size;

#ifdef FA18_NATIVE
        (void)modulo; /* Direct plane rows use the same effective stride. */
        native_raster_fill(native_game_image.page.c4.vars.poly_mask_end,size);
#else
        wait_blitter();
        custom_write(BLTCON0, 0x09F0);
        custom_write(BLTCON1, 0x000A);
        custom_write_ptr(BLTAPT, native_game_image.page.c4.vars.poly_mask_end);
        custom_write_ptr(BLTDPT, native_game_image.page.c4.vars.poly_mask_end);
        custom_write_ptr(BLTAFWM, 0xFFFFFFFFu);
        custom_write(BLTAMOD, (uint16_t)modulo);
        custom_write(BLTBMOD, (uint16_t)modulo);
        custom_write(BLTDMOD, (uint16_t)modulo);
        custom_write(BLTSIZE, size);
#endif
    }
    return 0;
}

void draw_polygon(void) {
#ifdef FA18_NATIVE
    if(native_canvas_current()) {native_canvas_polygon();return;}
#endif
    int bit, given, complement_all = 0;
    uint8_t planes;

#ifndef FA18_NATIVE
    custom_write(DMACON, 0x8400); /* blitter priority */
#endif
    if (prepare_polygon()) return;
#if defined(FA18_AMIGA_RTG040) && defined(__GNUC__)
    NativeChunky *chunky=native_chunky_current();
    if(chunky && chunky->semantic_only) {
        extern uint8_t *native_storage_source;
        const uint32_t table=native_game_image.page.c4.vars.page_plane_table;
        /* Suppressed composites read at most these four table entries, then
         * only consume colour bits. Keep invalid/component tables with their
         * scalar owner, including partially valid tables and skipped planes. */
        if((native_storage_source && table-0xc00000u<=0x80000u-16u) ||
           native_storage_cpu_buffer(table,16)) {
            if(!(((int16_t)native_game_image.page.c4.vars.u56E6.s56E6.u56E8.line_colour)>=0 && native_game_image.page.c4.vars.u56EA.s56EA.poly_mask_blit)) {
                const unsigned shifts=3u+((native_game_image.page.c4.vars.u56E6.s56E6.u56E6.s56E6.line_planes>>3)&1u);
                native_game_image.page.c4.vars.u5956.poly_plane_bits = (uint16_t)(native_game_image.page.c4.vars.u5956.poly_plane_bits>>shifts);
            }
            return;
        }
    }
#endif
    given = ((int16_t)native_game_image.page.c4.vars.u56E6.s56E6.u56E8.line_colour) >= 0;
    if (given && native_game_image.page.c4.vars.u56EA.s56EA.poly_mask_blit) {
        blit_mask_between_planes();
    } else {
        planes = native_game_image.page.c4.vars.u56E6.s56E6.u56E6.s56E6.line_planes;
        for (bit = 0; bit < 4; bit++) {
            int set, complement;
            if (!(planes & (1 << bit))) {
                /* A skipped plane still consumes its colour bit, except the
                 * last: the original goes straight on to the mask clear. */
                if (bit < 3) native_game_image.page.c4.vars.u5956.poly_plane_bits = (uint16_t)(native_game_image.page.c4.vars.u5956.poly_plane_bits >> 1);
                continue;
            }
            if (given) {
                set = (((int16_t)native_game_image.page.c4.vars.u56E6.s56E6.u56E8.line_colour) >> bit) & 1;
                complement = (((int16_t)native_game_image.page.c4.vars.u56EA.s56EA.u56EA.poly_complement_word) >> bit) & 1;
            } else {
                set = native_game_image.page.c4.vars.u5956.poly_plane_bits & 1;
                if (bit == 0) complement_all = native_game_image.page.c4.vars.u56EA.s56EA.u56EA.poly_complement_word & 1;
                complement = complement_all;
            }
            composite_polygon_plane(3 - bit, complement ? PLANE_COMPLEMENT : set ? PLANE_SET : PLANE_CLEAR);
        }
    }
    clear_polygon_mask();
#ifndef FA18_NATIVE
    custom_write(DMACON, 0x0400);
#endif
}

#define MARK_POLYGON 0xC4B432u /* word count, then (x, y) word pairs at 1/256 scale */

int scale_mark_polygon(void) {
    gaddr from = MARK_POLYGON, to = POLY_VERTICES;
    int16_t count = GAME_REF(Shape_w0_w2, from)->w0;

    from += 2;
    if (count <= 0) return 0;
    GAME_REF(Shape_w0_w2, to)->w0 = (uint16_t)count;
    for (to += 2; count-- > 0; from += 4, to += 4) {
        GAME_REF(Shape_w0_w2, to)->w0 = (uint16_t)((int16_t)((((uint16_t)GAME_REF(Shape_w0_w2, from)->w0) * 0x18u) >> 8) + 0xC1 + native_game_image.page.c4.vars.span_origin_y);
        GAME_REF(Shape_w0_w2, to)->w2 = (uint16_t)((int16_t)((((uint16_t)GAME_REF(Shape_w0_w2, from)->w2) * 0x1Fu) >> 8) + 0xA2 + native_game_image.page.c4.vars.redraw_state_word);
    }
    return 1;
}

void draw_mark_polygon(void) {
    if (!scale_mark_polygon() || prepare_polygon_to_row(0xC7)) return;
    blit_lane(4, 1);
    clear_polygon_mask();
}
