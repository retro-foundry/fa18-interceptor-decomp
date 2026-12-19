#ifndef FA18_NATIVE_CHUNKY_H
#define FA18_NATIVE_CHUNKY_H
#include "game/memory.h"
#include "render/render_line.h"
#include <stdint.h>
struct NativeFrontend;
struct NativeWidescreen;
enum { NATIVE_CHUNKY_WIDTH=320,NATIVE_CHUNKY_HEIGHT=200,NATIVE_CHUNKY_BYTES=320*200 };
enum { NATIVE_CHUNKY_ADDRESS_SHIFT=8,NATIVE_CHUNKY_ADDRESS_BLOCKS=0x80000>>NATIVE_CHUNKY_ADDRESS_SHIFT };
enum { NATIVE_MARK_WIDTH=32,NATIVE_MARK_HEIGHT=32,NATIVE_MARK_POINTS=40 };
typedef struct {
    uint8_t pixels[NATIVE_MARK_WIDTH*NATIVE_MARK_HEIGHT];
    uint8_t materials[NATIVE_MARK_WIDTH*NATIVE_MARK_HEIGHT];
    uint16_t points[2*NATIVE_MARK_POINTS];
    unsigned count,x,rows,valid;
} NativeMarkCache;
typedef struct {
    uint32_t pattern;
    uint8_t final_row,count;
    uint16_t positions[40];
} NativeHudGlyph;
/* Indexed pages and unfogged material indices. Legacy addresses identify a
 * colour component and pixel position only; they never back screen bitplanes. */
typedef struct NativeChunky {
    uint8_t pages[2][NATIVE_CHUNKY_BYTES],materials[2][NATIVE_CHUNKY_BYTES];
    uint32_t components[2][4];
    uint8_t component_lookup[NATIVE_CHUNKY_ADDRESS_BLOCKS];
    uint32_t first_component,end_components;
    NativeStorage *storage;
    struct NativeWidescreen *canvas;
    unsigned writes,worlds,plane_accesses;
    int disjoint_components; /* Checked once at attachment for fused points. */
    /* Publication tokens: a fused primitive increments once if its final
     * displayed pixels change. Their delta is not a plane-operation count. */
    uint32_t revision[2],published_revision;
    unsigned published_page,publishes;
    int published_valid;
    uint16_t canonical_last_row;
    int semantic_only,presented,live,defer_publication;
    unsigned hud_skip_page;
    const void *hud_plane_table;
    unsigned hud_page,hud_standard_pixel_masks;
    unsigned fresh_material_bytes,fresh_material_page;
    NativeHudGlyph hud_glyphs[64];
    NativeMarkCache mark[2];
    unsigned mark_reuses,mark_updates;
} NativeChunky;
void native_chunky_attach(struct NativeFrontend *game,NativeChunky *output,struct NativeWidescreen *canvas,
    const struct NativeFrontend *layout);
void native_chunky_detach(NativeChunky *output);
void native_chunky_storage_bind(NativeStorage *storage);
NativeChunky *native_chunky_current(void);
void native_chunky_copy(NativeChunky *destination,const NativeChunky *source);
int native_chunky_screen_range(const void *address,size_t bytes);
int native_chunky_span(uint8_t *address,uint32_t coverage,uint32_t ink,unsigned bytes);
/* The message's draw plus two clear components share the same 3x5 cells. */
int native_chunky_message_cells(const void *table,const uint8_t *const *glyphs,
    const uint16_t *positions,unsigned count,unsigned colour);
#if (defined(FA18_AMIGA_RTG040) || defined(FA18_AMIGA_FAST_CORE)) && defined(__GNUC__)
/* Complete three-pixel cells without bound text coverage. Zero retains the
 * scalar owner for component-layout, source or destination exceptions. */
int native_chunky_glyph3(const uint8_t *glyph,uint8_t *destination,int shift,int rows,int clear,int inverse);
int native_chunky_hud_glyph3(const uint8_t *glyph,const void *table,unsigned plane,unsigned offset,
    int shift,int clear,int inverse);
/* Source bits cover eight pixels; the same source and component exceptions
 * retain the scalar owner. Call only without bound text coverage. */
int native_chunky_glyph8(const uint8_t *glyph,uint8_t *destination,int shift,int rows,int draw);
/* Compose a complete four-component glyph directly in the indexed image.
 * The source mask selects covered pixels, and unchanged lanes stay clean. */
int native_chunky_glyph8_colour(const uint8_t *glyph,uint8_t *const destinations[4],
    int shift,int rows,uint8_t colour);
int native_chunky_hud_glyph8_colour(const uint8_t *glyph,unsigned character,const void *table,
    unsigned offset,int shift,uint8_t colour);
#endif
/* Ordered masked words from complete checked CPU views. A NULL pattern
 * means all mask bits; source row steps and +/-2 word steps stay inside
 * those live views. Declines overlapping component layouts/page spills. */
int native_chunky_mask_rows(uint8_t *destination,const uint8_t *mask,const uint8_t *pattern,
    unsigned words,unsigned rows,int destination_row,int mask_row,int pattern_row,int word_step,int set);
int native_chunky_bar(uint8_t *destination,unsigned words,unsigned rows,int stride,
    uint16_t first,uint16_t last,int set);
int native_chunky_read(const uint8_t *address,unsigned bytes,uint32_t *bits);
void native_chunky_clear(void);
void native_chunky_publish(struct NativeFrontend *game);
void native_chunky_changed(NativeChunky *output,unsigned page);
void native_chunky_world_target(struct NativeFrontend *game);
/* A discarded world does not need its overlaid HUD repainted. Persistent
 * cockpit artwork and instruments retain their normal update path. */
void native_chunky_begin_hud(NativeChunky *output);
void native_chunky_end_hud(NativeChunky *output);
int native_chunky_bitmap(const uint8_t *const sources[4],uint8_t *destination,unsigned words,unsigned rows,int stride);
/* C309B6/C30EAA's four unshifted $0FCE planes, composed together. Returns
 * zero when these addresses are not one owned indexed page. */
int native_chunky_panel_image(const uint8_t *mask,const uint8_t *const sources[4],uint8_t *const destinations[4],
    unsigned words,unsigned rows,int source_stride,int destination_stride);
/* Four solid cockpit-side plane fills, combined into one indexed rectangle. */
int native_chunky_panel_fill(uint8_t *const destinations[4],unsigned words,unsigned rows,uint8_t colour);
/* One original Bresenham walk for all enabled colour components. */
int native_chunky_line(uint8_t *const planes[4],const LineSetup *line,unsigned enabled,uint8_t colour);
/* Original single/pair/square masks, applied to all enabled components at
 * once. Invalid planes/row spill return zero before changing any pixels. */
int native_chunky_points(uint8_t *const planes[4],uint16_t mask,unsigned rows,unsigned enabled,uint8_t colour,int toggle);
/* The HUD's checked plane table identifies its page for the entire draw. */
int native_chunky_hud_points(const void *table,unsigned offset,uint16_t mask,unsigned rows,
    unsigned enabled,uint8_t colour,int toggle);
/* Absolute indexed offsets of a HUD shape, with all four colour components. */
int native_chunky_hud_pixels(const uint16_t *positions,unsigned count,uint8_t colour);
/* A cached, validated shape relative to a freshly painted world position. */
int native_chunky_hud_shape(const uint16_t *positions,unsigned count,unsigned base,unsigned extent,uint8_t colour);
#if defined(FA18_AMIGA_RTG060) && defined(__GNUC__)
int native_chunky_hud_lights(int x,int y,const uint8_t colours[5]);
int native_chunky_hud_text(const GameWord *layout,const uint8_t *chars,int count,
    int16_t column,int16_t x_origin,uint32_t rows,uint8_t colour);
#endif
typedef struct {unsigned first,count;uint8_t colour;} NativeHudStroke;
int native_chunky_hud_strokes(const uint16_t *positions,const NativeHudStroke *strokes,unsigned count,unsigned extent);
int native_chunky_hud_hidden(void);
int native_chunky_hud_text_hidden(uint32_t rows,int x_origin);
int native_chunky_hud_line_hidden(int x0,int y0,int x1,int y1);
/* Retain the stable cockpit's small moving mark when its quantized geometry
 * and current material/display pixels are unchanged. */
int native_chunky_mark_begin(void);
void native_chunky_mark_end(int mode);
int native_chunky_mark_composite(const uint8_t *clear,const uint8_t *mask,const uint8_t *pattern,
    unsigned offset,unsigned words,unsigned rows,int pattern_stride);
/* Skip only bitmap work aimed at an owned image during simulation catch-up. */
int native_chunky_skip_raster(const void *destination);
#endif
