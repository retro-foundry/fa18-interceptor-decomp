/* Text and numeral plotting with the CPU (cockpit displays). */
#include "cockpit/text.h"

#include "game/globals.h"

#define ROW_BYTES 40
#include "render/chunky.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include "game/game_image.h"

static NativeTextCoverage *coverage;
void native_text_coverage_bind(NativeTextCoverage *owner) { coverage=owner; }
static void cover(gaddr dest,uint32_t pixels,uint32_t cell) {
    if(!coverage) return;
    for(unsigned plane=0;plane<4;++plane) {
        const gaddr base=coverage->planes[plane];
        if(dest<base || dest-base>=40*200) continue;
        const unsigned offset=dest-base;
        for(unsigned byte=0;byte<4 && offset+byte<40*200;++byte) {
            const uint8_t mask=(uint8_t)(cell>>(24-8*byte));
            const uint8_t ink=(uint8_t)(pixels>>(24-8*byte));
            coverage->cells[offset+byte]|=mask;
            coverage->ink[offset+byte]=(uint8_t)((coverage->ink[offset+byte]&~mask)|(ink&mask));
        }
        break;
    }
}

void plot_glyph8(gaddr glyph, gaddr dest, int shift, int rows, int draw) {
#if defined(FA18_AMIGA_RTG040) && defined(__GNUC__)
    if(!coverage && native_chunky_glyph8(glyph,dest,shift,rows,draw)) return;
#endif
    while (rows-- > 0) {
        uint32_t pixels = ((uint32_t)GAME_REF(Shape_b0, glyph)->b0 << 24) >> shift;
        cover(dest,pixels,pixels);
        if(native_chunky_span(dest,pixels,draw?pixels:0,4)) {glyph+=1;dest+=ROW_BYTES;continue;}
        uint32_t plane = GAME_REF(Shape_l0, dest)->l0;
        GAME_REF(Shape_l0, dest)->l0 = draw ? (plane | pixels) : (plane & ~pixels);
        glyph += 1;
        dest += ROW_BYTES;
    }
}

void plot_glyph3(gaddr glyph, gaddr dest, int shift, int rows, GlyphMode mode) {
#if defined(FA18_AMIGA_RTG040) && defined(__GNUC__)
    if(!coverage && native_chunky_glyph3(glyph,dest,shift,rows,mode==GLYPH_CLEAR,mode==GLYPH_INVERSE)) return;
#endif
    const uint32_t cell = 0xE0000000u >> shift;
    while (rows-- > 0) {
        const uint32_t pixels = mode==GLYPH_CLEAR?0:((uint32_t)GAME_REF(Shape_b0, glyph)->b0 << 24) >> shift;
        cover(dest,pixels,cell);
        if(native_chunky_span(dest,cell,mode==GLYPH_INVERSE?~pixels:pixels,4)) {glyph+=1;dest+=ROW_BYTES;continue;}
        uint32_t plane = GAME_REF(Shape_l0, dest)->l0 & ~cell;
        if (mode != GLYPH_CLEAR) {
            plane |= (mode == GLYPH_DRAW ? pixels : ~pixels) & cell;
        }
        GAME_REF(Shape_l0, dest)->l0 = plane;
        glyph += 1;
        dest += ROW_BYTES;
    }
}

void format_hex(gaddr p, uint32_t value, int8_t width) {
    int8_t i;

    p += (gaddr)(int32_t)width;
    for (i = 0; i < width; i++) {
        int8_t digit = (int8_t)((value & 15) + '0');
        if (digit > '9') digit = (int8_t)(digit + 7);
        GAME_REF(Shape_b0, p--)->b0 = (uint8_t)digit;
        value >>= 4;
    }
    width--;
    p++;
    for (i = 0; i < width; i++) {
        if (GAME_REF(Shape_b0, p)->b0 != '0') break;
        GAME_REF(Shape_b0, p++)->b0 = ' ';
    }
}

SmallText small_text_line(int count, gaddr chars, gaddr layout, gaddr rows, int16_t x_origin, int16_t plane,
                          uint16_t mode, int in_view) {
    SmallText text;
    text.count = count;
    text.layout = layout;
    text.chars = chars;
    text.plane_offset = plane;
    text.mode = mode;
    text.column = in_view ? ((int16_t)native_game_image.page.c4.vars.span_origin) : 0;
    text.x_origin = x_origin;
    text.rows = rows + (in_view ? native_game_image.page.c4.vars.redraw_state_long : 0);
    return text;
}

TextDrawResult draw_small_text(const SmallText *text) {
    TextDrawResult result={0};
    gaddr plane = rd_u32(GAME_ADDR(Shape_l0, native_game_image.page.c4.vars.page_plane_table, l0) + (gaddr)(int32_t)text->plane_offset);
    int16_t column = (int16_t)(text->column * 2);
    gaddr layout = text->layout, chars = text->chars;
    int i;

    for (i = 0; i < text->count; i++, layout += 4) {
        int16_t at = GAME_REF(Shape_w0_w2, layout)->w0;
        uint16_t mode = ((uint16_t)GAME_REF(Shape_w0_w2, layout)->w2);
        uint8_t ch = GAME_REF(Shape_b0, chars++)->b0;
        result=(TextDrawResult){TEXT_DRAW_CHARACTER,ch,0}; /* C327AA */
        int16_t left = (int16_t)(text->x_origin + column);
        gaddr dest, glyph;
        /* BLT tests the true sign of the sum; the 40 limit the wrapped word. */
        if ((int32_t)left + at < 0 || (int16_t)(left + at) >= 40) continue;
        dest = (gaddr)(int32_t)(int16_t)(column + at) + text->rows + plane;
        glyph = SMALL_GLYPHS + (gaddr)(int32_t)rd_s16(GAME_ADDR(Vars_C3, Vars_C3_base, small_glyphs) + (gaddr)(int32_t)(int16_t)((ch - 0x20) * 2));
        result=(TextDrawResult){TEXT_DRAW_GLYPH,ch,glyph}; /* C327D6 */
        if (dest & 1) {
            native_game_image.page.c4.vars.error_code = 0x46; /* C327FE's release C06C02 is RTS: glyph survives. */
            continue;
        }
        {
            uint16_t bits = (uint16_t)(text->mode | mode);
            uint16_t selector = (uint16_t)(bits & 0xF0);
            GlyphMode how = !selector ? GLYPH_CLEAR : (selector & 0xC0) ? GLYPH_DRAW : GLYPH_INVERSE;
            plot_glyph3(glyph, dest, (bits >> 12) & 15, 5, how);
        }
    }
    return result;
}

void format_digits(gaddr end, int count, int hex, int keep_zeros) {
    uint32_t bcd = native_game_image.page.c4.vars.u5B22.display_value_bcd;
    gaddr p = end;
    int i;
    for (i = 0; i < count; i++) {
        int digit = (int)(bcd & 15) + '0';
        if (hex && digit > '9') digit += 7;
        GAME_REF(Shape_b0, --p)->b0 = (uint8_t)digit;
        bcd >>= 4;
    }
    if (keep_zeros) return;
    for (i = 0; i < count - 1 && GAME_REF(Shape_b0, p)->b0 == '0'; i++) GAME_REF(Shape_b0, p++)->b0 = ' ';
}

void format_small_hex(gaddr end, int count) { format_digits(end, count, 1, 0); }

Text text_line(int count, gaddr chars, gaddr layout, gaddr rows, int16_t x_origin) {
    Text text;
    text.count = count;
    text.layout = layout;
    text.chars = chars;
    text.column = 0;
    text.x_origin = x_origin;
    text.rows = rows;
    return text;
}

TextDrawResult draw_text(const Text *text) {
    TextDrawResult result={0};
    gaddr planes = native_game_image.page.c4.vars.page_plane_table;
    uint8_t colour = native_game_image.page.c4.vars.u5954.s5954.current_colour_01;
    int16_t column = (int16_t)(text->column * 2);
    int i, k;

    for (i = 0; i < text->count; i++) {
        int16_t at = rd_s16(GAME_ADDR(Shape_w0_w2, text->layout, w0) + (gaddr)(4 * i));
        uint16_t mode = rd_u16(GAME_ADDR(Shape_w0_w2, text->layout, w0) + (gaddr)(4 * i) + 2);
        uint8_t ch = rd_u8(GAME_ADDR(Shape_b0, text->chars, b0) + (gaddr)i);
        result=(TextDrawResult){TEXT_DRAW_CHARACTER,ch,0}; /* C32B12, including spaces. */
        int16_t left = (int16_t)(text->x_origin + column + at);
        gaddr offset, glyph;
        if (ch == ' ' || left < 0 || left >= 40) continue;
        offset = (gaddr)(int32_t)(int16_t)(at + column) + text->rows;
        glyph = SMALL_GLYPHS + (uint32_t)(int32_t)rd_s16(GAME_ADDR(Vars_C3, Vars_C3_base, small_glyphs) + (gaddr)(int32_t)(int16_t)((ch - 0x20) * 2));
        result=(TextDrawResult){TEXT_DRAW_GLYPH,ch,glyph}; /* C32B4C precedes odd-window skip. */
        if ((GAME_REF(Shape_l0, planes)->l0 + offset) & 1) continue;
        for (k = 0; k < 4; k++) {
            uint16_t bits = (uint16_t)(((colour >> (3 - k)) & 1 ? 0x0BFA : 0x0B0A) | mode);
            plot_glyph8(glyph, rd_u32(GAME_ADDR(Shape_l0, planes, l0) + (gaddr)(4 * k)) + offset, (bits >> 12) & 15, 5, (bits & 0xF0) != 0);
        }
    }
    return result;
}

void draw_text_in_view(Text *text) {
    text->column = ((int16_t)native_game_image.page.c4.vars.span_origin);
    text->rows += native_game_image.page.c4.vars.redraw_state_long;
    draw_text(text);
}

void print_bcd_in_view(gaddr end, int digits, int keep_zeros, Text *text) {
    format_digits(end, digits, 0, keep_zeros);
    /* C32AEE-C32AFE tests the first digit even when the decremented width
     * is negative. A one-digit zero stock is blank, as well as leading zeros
     * in wider fields. The small-text formatter has a separate contract. */
    if (!keep_zeros && digits == 1 && GAME_REF(Shape_bn1, (end) - 1u)->bn1 == '0') GAME_REF(Shape_bn1, (end) - 1u)->bn1 = ' ';
    draw_text_in_view(text);
}
