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
#include "render/raster.h"
#include "render/canvas.h"
#include "render/chunky.h"
#include "game/game_image.h"
#include "game/stream.h"

/* Mask (A) combined with the page plane (B) into the plane (D). */

extern void native_lockstep_draw_op(void);
void composite_polygon_plane(int plane_index, PlaneOp op) {
    const PlaneTable *const planes = ((PlaneTable *)native_game_image.page_plane_table);
    uint8_t *const dest = planes->plane[(int16_t)plane_index] + native_game_image.poly_plane_offset;

    native_game_image.poly_plane_bits = (uint16_t)(native_game_image.poly_plane_bits >> 1);

    native_raster_composite(native_game_image.poly_mask_source,dest,native_game_image.poly_blit_size,op);
    native_lockstep_draw_op();   /* lockstep snapshots: one per plane of a polygon */
}

/* One-dot blitter lines draw a single pixel per raster row, so the area fill
 * that follows toggles exactly once per edge on every row it crosses. The
 * shared vertex row belongs to one edge only (setup_line starts below the
 * upper end), and horizontal edges contribute nothing. */
void draw_polygon_edge(int16_t x0, int16_t y0, int16_t x1, int16_t y1, int16_t last_row) {
    LineSetup edge;

    if (!setup_line(x0, y0, x1, y1, last_row, 0, 1, &edge)) return;
    native_raster_line(native_game_image.render_buffers_b[4],&edge,PLANE_COMPLEMENT,1);
}

void clear_polygon_mask(void) {
    native_raster_clear(native_game_image.poly_mask_end,native_game_image.poly_blit_size);
}

static int16_t abs16(int16_t v) { return v < 0 ? (int16_t)-v : v; }

/* The bounding box as the original scans it: the first two points order
 * each axis, and every later point only moves the side it passes (the
 * third point moves the minimum when below it, else the maximum). */
typedef struct GAME_PACKED PolyPoint { int16_t x, y; } PolyPoint;
/* The vertex buffer at POLY_VERTICES: the count, then (x, y) word pairs. */
typedef struct GAME_PACKED PolyVertices { int16_t count; PolyPoint points[1]; } PolyVertices;

static void polygon_bounds(const PolyPoint *v, int count, int16_t *minx, int16_t *miny, int16_t *maxx, int16_t *maxy) {
    int16_t x0 = v[0].x, y0 = v[0].y, x1 = v[1].x, y1 = v[1].y;
    int16_t x2 = v[2].x, y2 = v[2].y;
    int i;
    if (x1 < x0) { int16_t t = x0; x0 = x1; x1 = t; }
    if (x2 < x0) x0 = x2; else if (x2 > x1) x1 = x2;
    if (y1 < y0) { int16_t t = y0; y0 = y1; y1 = t; }
    if (y2 < y0) y0 = y2; else if (y2 > y1) y1 = y2;
    for (i = 3; i < count; i++) {
        int16_t x = v[i].x, y = v[i].y;
        if (x <= x0) x0 = x; else if (x > x1) x1 = x;
        if (y <= y0) y0 = y; else if (y > y1) y1 = y;
    }
    *minx = x0; *maxx = x1; *miny = y0; *maxy = y1;
}

#if defined(FA18_AMIGA_RTG060) && defined(__GNUC__) && defined(__m68k__)
/* Source projection has already clipped every coordinate to a signed
 * screen word. Keep the four bounds live through the remaining tuples. */
static inline void clipped_bounds(const PolyPoint *v,unsigned count,
    int16_t *minx,int16_t *miny,int16_t *maxx,int16_t *maxy) {
    unsigned rest=count-2,x,y,lo_x,hi_x,lo_y,hi_y;
    __asm__ volatile(
        "move.w (%[v])+,%[lx]\n\tmove.w %[lx],%[hx]\n\t"
        "move.w (%[v])+,%[ly]\n\tmove.w %[ly],%[hy]\n"
        "1: move.w (%[v])+,%[x]\n\tmove.w (%[v])+,%[y]\n\t"
        "cmp.w %[lx],%[x]\n\tbge.s 2f\n\tmove.w %[x],%[lx]\n\tbra.s 3f\n"
        "2: cmp.w %[hx],%[x]\n\tble.s 3f\n\tmove.w %[x],%[hx]\n"
        "3: cmp.w %[ly],%[y]\n\tbge.s 4f\n\tmove.w %[y],%[ly]\n\tbra.s 5f\n"
        "4: cmp.w %[hy],%[y]\n\tble.s 5f\n\tmove.w %[y],%[hy]\n"
        "5: dbra %[rest],1b"
        : [v] "+&a"(v),[rest] "+&d"(rest),[x] "=&d"(x),[y] "=&d"(y),
          [lx] "=&d"(lo_x),[hx] "=&d"(hi_x),[ly] "=&d"(lo_y),[hy] "=&d"(hi_y)
        : : "cc","memory");
    *minx=(int16_t)lo_x;*maxx=(int16_t)hi_x;*miny=(int16_t)lo_y;*maxy=(int16_t)hi_y;
}
#endif

int prepare_polygon(void) { return prepare_polygon_to_row(((int16_t)native_game_image.line_last_row)); }

static inline int prepare_polygon_body(int16_t last,int semantic) {
    int16_t minx, miny, maxx, maxy, height, width;
    const PolyPoint *v = ((const PolyVertices *)((uint8_t *)native_game_image.poly_vertex_words))->points;
    int16_t count = ((int16_t)native_game_image.poly_vertex_words[0]), i;

#if defined(FA18_AMIGA_RTG060) && defined(__GNUC__) && defined(__m68k__)
    if(semantic)clipped_bounds(v,(unsigned)count,&minx,&miny,&maxx,&maxy);
    else
#endif
    polygon_bounds(v, count, &minx, &miny, &maxx, &maxy);
    if (miny > last) return 1;
    height = abs16((int16_t)(maxy - miny));
    width = abs16((int16_t)(maxx - minx));
    if (height > 2 ? width > 1 : height == 2 ? width > 2 : 0) goto fill;
    if (height > 2 || (height < 2 && width > 1)) {
        if(semantic) {
            /* Even a shortened line leaves the source colour in the
             * retained plane-bits word. Its setup is entirely local. */
            native_game_image.poly_plane_bits=native_game_image.current_colour;
            return 1;
        }
        uint32_t style = native_game_image.line_style;
        if (!native_game_image.keep_line_style) native_game_image.line_style = 0x000FFFFFu;
        draw_line(minx, miny, maxx, maxy);
        native_game_image.line_style = style;
        return 1;
    }
    {
        int16_t row = (int16_t)(miny + 1);
        if (row > last || semantic) return 1;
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

        native_game_image.poly_min_x = left;
        native_game_image.poly_max_x = maxx;
        native_game_image.poly_min_y = miny;
        native_game_image.poly_max_y = maxy;
        native_game_image.poly_plane_bits = native_game_image.current_colour;
        native_game_image.poly_edges_left = (int16_t)(count - 1);
        if(semantic)native_game_image.poly_edges_left=0;
        else
        {
#if (defined(FA18_AMIGA_RTG040) || defined(FA18_AMIGA_FAST_CORE)) && defined(__GNUC__)
        NativeChunky *chunky=native_chunky_current();
        if(count>=3 && chunky && chunky->semantic_only) {
            /* Suppressed raster edges only prepare a local LineSetup. The
             * original counter reaches zero before the final closing edge. */
            native_game_image.poly_edges_left = 0;
        } else
#endif
        {
        i = 0;
        do {
            draw_polygon_edge(v[i].x, v[i].y, v[i + 1].x, v[i + 1].y, last);
            i++;
            native_game_image.poly_edges_left = (int16_t)(native_game_image.poly_edges_left - 1);
        } while (native_game_image.poly_edges_left > 0);
        draw_polygon_edge(v[i].x, v[i].y, v[0].x, v[0].y, last);
        }
        }

        words = (int16_t)((maxx >> 4) - (left >> 4));
        modulo = (int16_t)(0x27 - 2 * words);
        corner = (int32_t)(uint16_t)(maxy * 40) + (int16_t)(2 * (maxx >> 4));
        if (maxy > last) {
            clipped = (int16_t)(maxy - last);
            cut = (int16_t)(clipped * 40);
        }
        native_game_image.poly_plane_offset = corner - cut;
        native_game_image.poly_mask_end = native_game_image.render_buffers_b[4] + corner - cut;
        native_game_image.poly_mask_source = native_game_image.poly_mask_end;
        size = (uint16_t)(((uint16_t)((int16_t)(maxy - miny + 1) - clipped) << 6) + (uint16_t)(words + 1));
        native_game_image.poly_blit_size = size;

        (void)modulo; /* Direct plane rows use the same effective stride. */
        if(!semantic)native_raster_fill(native_game_image.poly_mask_end,size);
    }
    return 0;
}

int prepare_polygon_to_row(int16_t last) {return prepare_polygon_body(last,0);}

#if defined(FA18_AMIGA_RTG060)
void native_draw_clipped_polygon(void) {
#if defined(FA18_AMIGA_RTG060) && defined(__GNUC__) && defined(__m68k__)
    NativeChunky *chunky=native_chunky_current();
    const unsigned page=native_game_image.draw_page;
    const PlaneTable *planes=(const PlaneTable *)native_game_image.page_plane_table;
    if(chunky && chunky->semantic_only && chunky->live && chunky->presented &&
       chunky->disjoint_components && !native_canvas_current() && page<2 && planes &&
       planes==(const PlaneTable *)native_game_image.plane_table[page] &&
       (int16_t)native_game_image.poly_vertex_words[0]>=3) {
        /* The projected tuples and active component table are validated by
         * the clipping and indexed-page owners. All omitted blits were
         * already suppressed, including the point and line fallbacks. */
        unsigned matches=0;
        for(unsigned c=0;c<4;++c)
            matches+=planes->plane[c]==native_storage_buffers+chunky->components[page][c];
        if(matches==4) {
            if(!prepare_polygon_body((int16_t)native_game_image.line_last_row,1) &&
               !((int16_t)native_game_image.line_style>=0 && (uint16_t)native_game_image.poly_complement)) {
                const unsigned shifts=3u+((native_game_image.line_style>>19)&1u);
                native_game_image.poly_plane_bits=(uint16_t)(native_game_image.poly_plane_bits>>shifts);
            }
            return;
        }
    }
#endif
    draw_polygon();
}
#endif

void draw_polygon(void) {
    if(native_canvas_current()) {native_canvas_polygon();return;}
    int bit, given, complement_all = 0;
    uint8_t planes;

    if (prepare_polygon()) return;
#if (defined(FA18_AMIGA_RTG040) || defined(FA18_AMIGA_FAST_CORE)) && defined(__GNUC__)
    NativeChunky *chunky=native_chunky_current();
    if(chunky && chunky->semantic_only) {
        extern uint8_t *native_storage_source;
        const uint32_t table=native_address((uint32_t)(uintptr_t)(native_game_image.page_plane_table));
        /* Suppressed composites read at most these four table entries, then
         * only consume colour bits. Keep invalid/component tables with their
         * scalar owner, including partially valid tables and skipped planes. */
        if((native_storage_source && table-0xc00000u<=0x80000u-16u) ||
           native_storage_cpu_buffer(table,16)) {
            if(!(((int16_t)((uint16_t)native_game_image.line_style))>=0 && ((uint16_t)native_game_image.poly_complement))) {
                const unsigned shifts=3u+((((uint8_t)(native_game_image.line_style >> 16))>>3)&1u);
                native_game_image.poly_plane_bits = (uint16_t)(native_game_image.poly_plane_bits>>shifts);
            }
            return;
        }
    }
#endif
    given = ((int16_t)((uint16_t)native_game_image.line_style)) >= 0;
    if (given && ((uint16_t)native_game_image.poly_complement)) {
        blit_mask_between_planes();
    } else {
        planes = ((uint8_t)(native_game_image.line_style >> 16));
        for (bit = 0; bit < 4; bit++) {
            int set, complement;
            if (!(planes & (1 << bit))) {
                /* A skipped plane still consumes its colour bit, except the
                 * last: the original goes straight on to the mask clear. */
                if (bit < 3) native_game_image.poly_plane_bits = (uint16_t)(native_game_image.poly_plane_bits >> 1);
                continue;
            }
            if (given) {
                set = (((int16_t)((uint16_t)native_game_image.line_style)) >> bit) & 1;
                complement = (((int16_t)((uint16_t)(native_game_image.poly_complement >> 16))) >> bit) & 1;
            } else {
                set = native_game_image.poly_plane_bits & 1;
                if (bit == 0) complement_all = ((uint16_t)(native_game_image.poly_complement >> 16)) & 1;
                complement = complement_all;
            }
            composite_polygon_plane(3 - bit, complement ? PLANE_COMPLEMENT : set ? PLANE_SET : PLANE_CLEAR);
        }
    }
    clear_polygon_mask();
}

#define MARK_POLYGON 0xC4B432u /* word count, then (x, y) word pairs at 1/256 scale */

int scale_mark_polygon(void) {
    const PolyVertices *from = (const PolyVertices *)((uint8_t *)&native_game_image.display_secondary_record);
    PolyVertices *to = (PolyVertices *)((uint8_t *)native_game_image.poly_vertex_words);
    int16_t count = from->count;
    int i;

    if (count <= 0) return 0;
    to->count = count;
    for (i = 0; i < count; ++i) {
        to->points[i].x = (int16_t)((int16_t)((((uint16_t)from->points[i].x) * 0x18u) >> 8) + 0xC1 + native_game_image.span_origin_y);
        to->points[i].y = (int16_t)((int16_t)((((uint16_t)from->points[i].y) * 0x1Fu) >> 8) + 0xA2 + native_game_image.redraw_state_word);
    }
    return 1;
}

void draw_mark_polygon(void) {
    if (!scale_mark_polygon() || prepare_polygon_to_row(0xC7)) return;
    blit_lane(4, 1);
    clear_polygon_mask();
}
