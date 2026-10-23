/* The cockpit message line (see message_line.h). */
#include "cockpit/message_line.h"

#include "game/globals.h"
#include "game/memory.h"
#include "cockpit/numbers.h"
#include "cockpit/text.h"
#include "game/records.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include "game/game_image.h"

#define LINE_LENGTH  26
#define ENTRY_SIZE   28
#define LINE_LAYOUT  0xC31998u /* small text, 4 pixels a character */

/* Strings in the game, each ending in a zero. */
#define TEXT_BLANK   ((uint8_t *)&native_game_image.text_blank.at[0]) /* 26 spaces */
#define TEXT_ALT     ((uint8_t *)&native_game_image.text_alt.at[0]) /* "ALT:" */
#define TEXT_HDG     ((uint8_t *)&native_game_image.text_hdg.at[0]) /* "HDG:" */
#define TEXT_SPD     ((uint8_t *)&native_game_image.text_spd.at[0]) /* "SPD:" */
#define TEXT_MIG29   ((uint8_t *)&native_game_image.text_mig29.at[0])
#define TEXT_MIG25   ((uint8_t *)&native_game_image.text_mig25.at[0])
#define TEXT_AF1     ((uint8_t *)&native_game_image.text_af1.at[0])
#define TEXT_F16     ((uint8_t *)&native_game_image.text_f16.at[0])
#define TEXT_CRUISE  ((uint8_t *)&native_game_image.text_cruise.at[0])
#define TEXT_NO_SIG  ((uint8_t *)&native_game_image.text_no_sig.at[0])
#define TEXT_707     ((uint8_t *)&native_game_image.text_707.at[0])
#define TEXT_767     ((uint8_t *)&native_game_image.text_767.at[0])

#define SMALL_DRAW    0x0FCA
#define SMALL_INVERSE 0x0F3A
#define SMALL_CLEAR   0x0F0A

static void copy_string(uint8_t *to, const uint8_t *source) {
    uint8_t c;
    while ((c = *source++) != 0) *to++ = c;
}

static void set_kind(uint8_t kind) {
    native_game_image.page.c4.vars.message_flags_5862 = (uint8_t)((native_game_image.page.c4.vars.message_flags_5862 & 0x3F) | kind);
}

static int8_t count_down(Shape_b0 *at) {
    int8_t left = (int8_t)(at->b0 - 1);
    at->b0 = (uint8_t)left;
    return left;
}

/* DIVU.W: on overflow the dividend's low word stays. */
static int16_t divu_word(int32_t dividend, uint16_t divisor) {
    uint32_t q = (uint32_t)dividend / divisor;
    return (int16_t)(q > 0xFFFF ? (uint16_t)dividend : (uint16_t)q);
}

/* The selected record's type, with the line's kind: 1 friendly, 2 hostile. */
static void write_type(ControlRecord *record) {
    const uint8_t *name = NULL;

    set_kind(0x80);
    if (!(record->status & 0x40)) {
        name = TEXT_NO_SIG;
        set_kind(0);
    } else {
        switch (record->f62) {
        case 0x12: name = TEXT_MIG29; break;
        case 0x13: name = TEXT_MIG25; break;
        case 0x14: name = TEXT_AF1; set_kind(0x40); break;
        case 0x16: name = TEXT_707; set_kind(0x40); break;
        case 0x17: name = TEXT_767; set_kind(0x40); break;
        case 0x10: name = TEXT_F16; set_kind(0x40); break;
        case 0x15: name = TEXT_CRUISE; set_kind(0x80); break;
        }
    }
    if (name) copy_string(native_game_image.page.c4.vars.message_line + 4, name);
}

static TextDrawResult write_page(ControlRecord *record, uint16_t page) {
    uint8_t *label = native_game_image.page.c4.vars.message_line + 13;

    if (page == 1) {
        copy_string(label, TEXT_ALT);
        format_decimal(native_game_image.page.c4.vars.message_line + 0x17, (uint32_t)(record->position_y >> 10) * 5, 5, 0);
        return (TextDrawResult){.kind=TEXT_DRAW_FORMAT_POLICY,.keep_zeros=0}; /* C32494 */
    } else if (page == 2) {
        copy_string(label, TEXT_HDG);
        format_decimal(native_game_image.page.c4.vars.message_line + 0x16, (uint32_t)(int32_t)divu_word((int32_t)((int16_t)record->u66.s66.f68) >> 3, 10), 3,
                       1);
        return (TextDrawResult){.kind=TEXT_DRAW_FORMAT_POLICY,.keep_zeros=1}; /* C324C6 */
    } else if (page == 3) {
        int16_t speed = 0;
        copy_string(label, TEXT_SPD);
        if (!(record->u00.s00.u00.s00.f00b & 0x80)) {
            speed = ((int16_t)record->f6E);
            if (speed < 0) speed = (int16_t)-speed;
        }
        format_decimal(native_game_image.page.c4.vars.message_line + 0x16, (uint32_t)(int32_t)divu_word(speed, 12), 4, 0);
        return (TextDrawResult){.kind=TEXT_DRAW_FORMAT_POLICY,.keep_zeros=0}; /* C32506 */
    }
    return (TextDrawResult){0};
}

/* The info pages for the selected record: 1 when the line is to be drawn. */
static int info_line(int16_t selected,TextDrawResult *format) {
    uint16_t page;

    if ((int8_t)native_game_image.page.c4.vars.info_redraws <= 0) {
        int8_t request = (int8_t)native_game_image.page.c4.vars.info_request;
        if (request < 0) {
            native_game_image.page.c4.vars.info_request = 1;
            page = (uint16_t)(native_game_image.page.c4.vars.info_page + 1);
            if ((int16_t)page > 3) page = 1;
        } else if (!(request & 1)) {
            return 0;
        } else {
            page = native_game_image.page.c4.vars.info_page;
        }
        native_game_image.page.c4.vars.info_page = (uint16_t)(page | 0x8000);
        native_game_image.page.c4.vars.info_redraws = 2;
    }
    page = native_game_image.page.c4.vars.info_page;
    if (!(page & 0x8000)) return count_down(((Shape_b0 *)((uint8_t *)&native_game_image.page.c4.vars.info_redraws))) >= 0;
    page &= 0x7FFF;
    native_game_image.page.c4.vars.info_page = page;
    copy_string(native_game_image.page.c4.vars.message_line, TEXT_BLANK);
    {
        ControlRecord *record = control_record_at((int32_t)selected);
        write_type(record);
        *format=write_page(record, page);
    }
    return 1;
}

static void copy_entry(uint16_t entry) {
    const uint8_t *from = ((uint8_t *)((uint8_t *)&native_game_image.message_table.at[0])) + ENTRY_SIZE * (entry & 0xFF) + 1;
    int i;
    for (i = 0; i <= LINE_LENGTH; i++) native_game_image.page.c4.vars.message_line[i] = from[i];
}

/* The message entry: 1 when the line is to be drawn. */
static int message_text(void) {
    int16_t page = ((int16_t)native_game_image.page.c4.vars.info_page);

    if (page == 0) {
        uint16_t entry = native_game_image.page.c4.vars.message_shown;
        if (entry == native_game_image.page.c4.vars.message_drawn) {
            if ((int8_t)native_game_image.page.c4.vars.info_redraws <= 0) return 0;
            native_game_image.page.c4.vars.info_redraws = (uint8_t)(native_game_image.page.c4.vars.info_redraws - 1);
            return 1;
        }
        native_game_image.page.c4.vars.message_drawn = entry;
        copy_entry(entry);
        native_game_image.page.c4.vars.info_redraws = 2;
        return 1;
    }
    /* The info has gone: a blank line (entry 0). */
    native_game_image.page.c4.vars.info_page = page > 0 ? 0xFFFF : 0;
    copy_entry(0);
    return 1;
}

static TextDrawResult line_in_plane(int16_t plane, uint16_t mode) {
    SmallText line = small_text_line(LINE_LENGTH, native_game_image.page.c4.vars.message_line, text_layout(((uint8_t *)&native_game_image.layout_eight.at[0])), 0x1E0C, 0xC, plane, mode, 1);
    if (native_game_image.page.c4.vars.context_select && !native_game_image.page.c4.vars.text_always) return (TextDrawResult){0};
    return draw_small_text(&line);
}

static TextDrawResult draw_line(void) {
    uint8_t kind = (uint8_t)(native_game_image.page.c4.vars.message_flags_5862 >> 6);
    int16_t first = kind == 0 ? 0 : kind == 1 ? 4 : 0xC, second = kind < 2 ? 0xC : 4, third = kind == 0 ? 4 : 0;

    TextDrawResult result=line_in_plane(first, SMALL_DRAW);
    if (native_game_image.page.c4.vars.context_select) {
        SmallText below = small_text_line(LINE_LENGTH, native_game_image.page.c4.vars.message_line, text_layout(((uint8_t *)&native_game_image.layout_eight.at[0])), 0x1B14, 0xC, 0xC, SMALL_INVERSE, 0);
        if (!native_game_image.page.c4.vars.text_always) return result;
        return draw_small_text(&below);
    }
    if ((int8_t)native_game_image.page.c4.vars.message_redraws < 0) return result;
    native_game_image.page.c4.vars.message_redraws = (uint8_t)(native_game_image.page.c4.vars.message_redraws - 1);
    line_in_plane(second, SMALL_CLEAR);
    return line_in_plane(third, SMALL_CLEAR);
}

TextDrawResult draw_message_line(void) {
    int16_t selected = native_game_image.page.c4.vars.selected_record;
    TextDrawResult format={0};

    if (selected >= 0 && !(native_game_image.page.c4.vars.u58CC.cockpit_flags & 0x81) && count_down(((Shape_b0 *)((uint8_t *)&native_game_image.page.c4.vars.info_delay))) < 0) {
        native_game_image.page.c4.vars.info_delay = 0xFF;
        if (!info_line(selected,&format)) return (TextDrawResult){0};
    } else if (!message_text()) {
        return (TextDrawResult){0};
    }
    TextDrawResult result=draw_line();
    /* C3267A and its packed-BCD child preserve the chosen zero policy.
     * C32662/C32622 may then skip text entirely; otherwise the actual
     * renderer's last character/glyph supersedes that formatting output. */
    return result.kind==TEXT_DRAW_NONE?format:result;
}
