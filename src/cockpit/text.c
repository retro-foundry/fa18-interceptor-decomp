/* Text and numeral plotting with the CPU (cockpit displays). */
#include "cockpit/text.h"

#include "game/globals.h"

#define ROW_BYTES 40
#include "render/chunky.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include "game/game_image.h"
#include "game/stream.h"

static NativeTextCoverage *coverage;
void native_text_coverage_bind(NativeTextCoverage *owner) { coverage=owner; }
static void cover(const uint8_t *dest,uint32_t pixels,uint32_t cell) {
    if(!coverage) return;
    for(unsigned plane=0;plane<4;++plane) {
        const uint8_t *const base=coverage->planes[plane];
        if(dest<base || dest-base>=40*200) continue;
        const unsigned offset=(unsigned)(dest-base);
        for(unsigned byte=0;byte<4 && offset+byte<40*200;++byte) {
            const uint8_t mask=(uint8_t)(cell>>(24-8*byte));
            const uint8_t ink=(uint8_t)(pixels>>(24-8*byte));
            coverage->cells[offset+byte]|=mask;
            coverage->ink[offset+byte]=(uint8_t)((coverage->ink[offset+byte]&~mask)|(ink&mask));
        }
        break;
    }
}

/* Four bytes of a bitplane row, the leftmost eight pixels first, as the 32 bits of `cover`/`ink` read from the left:
 * the bits under `cover` take `ink`, the others are kept. */
static void plane_lanes(uint8_t *dest, uint32_t cover, uint32_t ink) {
    unsigned lane;
    for (lane = 0; lane < 4; ++lane) {
        const unsigned shift = 24 - 8 * lane;
        const uint8_t keep = (uint8_t)~(cover >> shift), put = (uint8_t)((ink & cover) >> shift);
        dest[lane] = (uint8_t)((dest[lane] & keep) | put);
    }
}

void plot_glyph8(const uint8_t *glyph, uint8_t *dest, int shift, int rows, int draw) {
#if (defined(FA18_AMIGA_RTG040) || defined(FA18_AMIGA_FAST_CORE)) && defined(__GNUC__)
    if(!coverage && native_chunky_glyph8(glyph,dest,shift,rows,draw)) return;
#endif
    const uint8_t *row = glyph;
    while (rows-- > 0) {
        uint32_t pixels = ((uint32_t)*row++ << 24) >> shift;
        cover(dest,pixels,pixels);
        if(native_chunky_span(dest,pixels,draw?pixels:0,4)) {dest+=ROW_BYTES;continue;}
        plane_lanes(dest, pixels, draw ? pixels : 0);
        dest += ROW_BYTES;
    }
}

void plot_glyph3(const uint8_t *glyph, uint8_t *dest, int shift, int rows, GlyphMode mode) {
#if (defined(FA18_AMIGA_RTG040) || defined(FA18_AMIGA_FAST_CORE)) && defined(__GNUC__)
    if(!coverage && native_chunky_glyph3(glyph,dest,shift,rows,mode==GLYPH_CLEAR,mode==GLYPH_INVERSE)) return;
#endif
    const uint32_t cell = 0xE0000000u >> shift;
    const uint8_t *row = glyph;
    while (rows-- > 0) {
        const uint32_t pixels = mode==GLYPH_CLEAR?0:((uint32_t)*row << 24) >> shift;
        ++row;
        cover(dest,pixels,cell);
        if(native_chunky_span(dest,cell,mode==GLYPH_INVERSE?~pixels:pixels,4)) {dest+=ROW_BYTES;continue;}
        plane_lanes(dest, cell, mode == GLYPH_CLEAR ? 0 : (mode == GLYPH_DRAW ? pixels : ~pixels));
        dest += ROW_BYTES;
    }
}

void format_hex(uint8_t *p, uint32_t value, int8_t width) {
    int8_t i;
    uint8_t *text = p + width;

    for (i = 0; i < width; i++) {
        int8_t digit = (int8_t)((value & 15) + '0');
        if (digit > '9') digit = (int8_t)(digit + 7);
        *text-- = (uint8_t)digit;
        value >>= 4;
    }
    width--;
    text++;
    for (i = 0; i < width; i++) {
        if (*text != '0') break;
        *text++ = ' ';
    }
}

SmallText small_text_line(int count, const uint8_t *chars, const GameWord *layout, uint32_t rows, int16_t x_origin, int16_t plane,
                          uint16_t mode, int in_view) {
    SmallText text;
    text.count = count;
    text.layout = layout;
    text.chars = chars;
    text.plane_offset = plane;
    text.mode = mode;
    text.column = in_view ? ((int16_t)native_game_image.span_origin) : 0;
    text.x_origin = x_origin;
    text.rows = rows + (in_view ? native_game_image.redraw_state_long : 0);
    return text;
}

TextDrawResult draw_small_text(const SmallText *text) {
    TextDrawResult result={0};
    uint8_t *const plane = (*(GamePointer *)(((uint8_t *)native_game_image.page_plane_table) + ((int32_t)text->plane_offset)));
    int16_t column = (int16_t)(text->column * 2);
    const GameWord *layout = text->layout;
    const uint8_t *chars = text->chars;
    int i;

    for (i = 0; i < text->count; i++, layout += 2) {
    int16_t at = layout[0];
        uint16_t mode = (uint16_t)layout[1];
        uint8_t ch = chars[0];
        chars++;
        result=(TextDrawResult){TEXT_DRAW_CHARACTER,ch,0}; /* C327AA */
        int16_t left = (int16_t)(text->x_origin + column);
        uint8_t *dest;
        const uint8_t *glyph;
        /* BLT tests the true sign of the sum; the 40 limit the wrapped word. */
        if ((int32_t)left + at < 0 || (int16_t)(left + at) >= 40) continue;
        const uint32_t offset=(uint32_t)(int32_t)(int16_t)(column + at)+text->rows;
        dest=plane+offset;
        glyph = (((uint8_t *)&native_game_image.small_glyphs) + (uint32_t)(int32_t)native_game_image.small_glyphs[(ch - 0x20)]);
        result=(TextDrawResult){TEXT_DRAW_GLYPH,ch,glyph}; /* C327D6 */
        if (native_address((uint32_t)(uintptr_t)(dest)) & 1) {
            native_game_image.error_code = 0x46; /* C327FE's release C06C02 is RTS: glyph survives. */
            continue;
        }
        {
            uint16_t bits = (uint16_t)(text->mode | mode);
            uint16_t selector = (uint16_t)(bits & 0xF0);
            GlyphMode how = !selector ? GLYPH_CLEAR : (selector & 0xC0) ? GLYPH_DRAW : GLYPH_INVERSE;
#if (defined(FA18_AMIGA_RTG040) || defined(FA18_AMIGA_FAST_CORE)) && defined(__GNUC__)
            if(!coverage && !(text->plane_offset&3) && native_chunky_hud_glyph3(glyph,
                native_game_image.page_plane_table,(unsigned)text->plane_offset/4u,offset,
                (bits>>12)&15,how==GLYPH_CLEAR,how==GLYPH_INVERSE))continue;
#endif
            plot_glyph3(glyph, dest, (bits >> 12) & 15, 5, how);
        }
    }
    return result;
}
int draw_message_cells(const SmallText *text,TextDrawResult *result) {
    if(coverage || !native_chunky_current() || text->count!=26 || text->rows!=0x1e0c ||
       text->x_origin!=12 || text->mode!=0x0fca || text->column<-20 || text->column>20 ||
       (text->plane_offset!=0 && text->plane_offset!=4 && text->plane_offset!=12))return 0;
    const uint8_t *glyphs[26];uint16_t positions[26];unsigned count=0;
    const int column=2*text->column;
    TextDrawResult last={0};
    for(unsigned i=0;i<26;++i) {
        const unsigned pixel=12+4*i,shift=pixel&15u;
        const int at=(int)text->layout[2*i],left=text->x_origin+column+at;
        if(at!=(int)(2*(pixel>>4)) || (uint16_t)text->layout[2*i+1]!=(shift<<12))return 0;
        const uint8_t ch=text->chars[i];
        last=(TextDrawResult){TEXT_DRAW_CHARACTER,ch,0};
        if(left<0 || left>=40)continue;
        if(ch<0x20 || ch>=0x60)return 0;
        const int16_t glyph_offset=native_game_image.small_glyphs[ch-0x20];
        if(glyph_offset<0)return 0;
        const uint8_t *glyph=(const uint8_t *)native_game_image.small_glyphs+glyph_offset;
        last=(TextDrawResult){TEXT_DRAW_GLYPH,ch,glyph};
        glyphs[count]=glyph;
        positions[count++]=(uint16_t)(8*(text->rows+column+at)+shift);
    }
    if(!native_chunky_message_cells(native_game_image.page_plane_table,glyphs,positions,count,
                                    8u>>(text->plane_offset/4)))return 0;
    *result=last;return 1;
}

void format_digits(uint8_t *end, int count, int hex, int keep_zeros) {
    uint32_t bcd = native_game_image.display_value_bcd;
    uint8_t *text = end;
    int i;
    for (i = 0; i < count; i++) {
        int digit = (int)(bcd & 15) + '0';
        if (hex && digit > '9') digit += 7;
        *--text = (uint8_t)digit;
        bcd >>= 4;
    }
    if (keep_zeros) return;
    for (i = 0; i < count - 1 && *text == '0'; i++) *text++ = ' ';
}

Text text_line(int count, const uint8_t *chars, const GameWord *layout, uint32_t rows, int16_t x_origin) {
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
    const PlaneTable *const planes = ((PlaneTable *)native_game_image.page_plane_table);
    uint8_t colour = (uint8_t)native_game_image.current_colour;
    int16_t column = (int16_t)(text->column * 2);
    int i, k;

    for (i = 0; i < text->count; i++) {
        int16_t at = text->layout[2 * i];
        uint16_t mode = (uint16_t)text->layout[2 * i + 1];
        uint8_t ch = text->chars[i];
        result=(TextDrawResult){TEXT_DRAW_CHARACTER,ch,0}; /* C32B12, including spaces. */
        int16_t left = (int16_t)(text->x_origin + column + at);
        uint32_t offset;
        const uint8_t *glyph;
        if (ch == ' ' || left < 0 || left >= 40) continue;
        offset = (uint32_t)(int32_t)(int16_t)(at + column) + text->rows;
        glyph = (((uint8_t *)&native_game_image.small_glyphs) + (uint32_t)(int32_t)native_game_image.small_glyphs[(ch - 0x20)]);
        result=(TextDrawResult){TEXT_DRAW_GLYPH,ch,glyph}; /* C32B4C precedes odd-window skip. */
        if (((uintptr_t)(planes->plane[0] + offset) & 1)) continue;
#if (defined(FA18_AMIGA_RTG040) || defined(FA18_AMIGA_FAST_CORE)) && defined(__GNUC__)
        if(!coverage) {
            const uint8_t ink=mode&0xf0u?15u:colour;
            if(native_chunky_hud_glyph8_colour(glyph,(unsigned)ch-0x20u,planes,
                offset,(mode>>12)&15,ink))continue;
            uint8_t *destinations[4];
            for(k=0;k<4;++k)destinations[k]=planes->plane[k]+offset;
            if(native_chunky_glyph8_colour(glyph,destinations,(mode>>12)&15,5,ink))continue;
        }
#endif
        for (k = 0; k < 4; k++) {
            uint16_t bits = (uint16_t)(((colour >> (3 - k)) & 1 ? 0x0BFA : 0x0B0A) | mode);
            plot_glyph8(glyph, (planes->plane[k] + offset), (bits >> 12) & 15, 5, (bits & 0xF0) != 0);
        }
    }
    return result;
}

void draw_text_in_view(Text *text) {
    text->column = ((int16_t)native_game_image.span_origin);
    text->rows += native_game_image.redraw_state_long;
    if(!coverage && native_chunky_hud_text_hidden(text->rows,text->x_origin))return;
#if defined(FA18_AMIGA_RTG060) && defined(__GNUC__)
    if(!coverage && native_chunky_hud_text(text->layout,text->chars,text->count,text->column,
        text->x_origin,text->rows,(uint8_t)native_game_image.current_colour))return;
#endif
    draw_text(text);
}

void print_bcd_in_view(uint8_t *end, int digits, int keep_zeros, Text *text) {
    format_digits(end, digits, 0, keep_zeros);
    /* C32AEE-C32AFE tests the first digit even when the decremented width
     * is negative. A one-digit zero stock is blank, as well as leading zeros
     * in wider fields. The small-text formatter has a separate contract. */
    if (!keep_zeros && digits == 1) { if (end[-1] == '0') end[-1] = ' '; }
    draw_text_in_view(text);
}
