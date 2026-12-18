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
#define TEXT_BLANK   ((const uint8_t *)native_game_image.text_blank) /* 26 spaces */
#define TEXT_ALT     ((const uint8_t *)native_game_image.text_alt) /* "ALT:" */
#define TEXT_HDG     ((const uint8_t *)native_game_image.text_hdg) /* "HDG:" */
#define TEXT_SPD     ((const uint8_t *)native_game_image.text_spd) /* "SPD:" */
#define TEXT_MIG29   ((const uint8_t *)native_game_image.text_mig29)
#define TEXT_MIG25   ((const uint8_t *)native_game_image.text_mig25)
#define TEXT_AF1     ((const uint8_t *)native_game_image.text_af1)
#define TEXT_F16     ((const uint8_t *)native_game_image.text_f16)
#define TEXT_CRUISE  ((const uint8_t *)native_game_image.text_cruise)
#define TEXT_NO_SIG  ((const uint8_t *)native_game_image.text_no_sig)
#define TEXT_707     ((const uint8_t *)native_game_image.text_707)
#define TEXT_767     ((const uint8_t *)native_game_image.text_767)

#define SMALL_DRAW    0x0FCA
#define SMALL_INVERSE 0x0F3A
#define SMALL_CLEAR   0x0F0A

static void copy_string(uint8_t *to, const uint8_t *source) {
    uint8_t c;
    while ((c = *source++) != 0) *to++ = c;
}

static void set_kind(uint8_t kind) {
    native_game_image.message_flags_5862 = (uint8_t)((native_game_image.message_flags_5862 & 0x3F) | kind);
}

static int8_t count_down(uint8_t *at) {
    int8_t left = (int8_t)((*at) - 1);
    (*at) = (uint8_t)left;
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
        switch (record->object_type) {
        case 0x12: name = TEXT_MIG29; break;
        case 0x13: name = TEXT_MIG25; break;
        case 0x14: name = TEXT_AF1; set_kind(0x40); break;
        case 0x16: name = TEXT_707; set_kind(0x40); break;
        case 0x17: name = TEXT_767; set_kind(0x40); break;
        case 0x10: name = TEXT_F16; set_kind(0x40); break;
        case 0x15: name = TEXT_CRUISE; set_kind(0x80); break;
        }
    }
    if (name) copy_string(native_game_image.message_line + 4, name);
}

static TextDrawResult write_page(ControlRecord *record, uint16_t page) {
    uint8_t *label = native_game_image.message_line + 13;

    if (page == 1) {
        copy_string(label, TEXT_ALT);
        format_decimal(native_game_image.message_line + 0x17, (uint32_t)(record->position[1] >> 10) * 5, 5, 0);
        return (TextDrawResult){.kind=TEXT_DRAW_FORMAT_POLICY,.keep_zeros=0}; /* C32494 */
    } else if (page == 2) {
        copy_string(label, TEXT_HDG);
        format_decimal(native_game_image.message_line + 0x16, (uint32_t)(int32_t)divu_word((int32_t)((int16_t)record->heading) >> 3, 10), 3,
                       1);
        return (TextDrawResult){.kind=TEXT_DRAW_FORMAT_POLICY,.keep_zeros=1}; /* C324C6 */
    } else if (page == 3) {
        int16_t speed = 0;
        copy_string(label, TEXT_SPD);
        if (!(((uint8_t)(record->head >> 8)) & 0x80)) {
            speed = ((int16_t)record->speed);
            if (speed < 0) speed = (int16_t)-speed;
        }
        format_decimal(native_game_image.message_line + 0x16, (uint32_t)(int32_t)divu_word(speed, 12), 4, 0);
        return (TextDrawResult){.kind=TEXT_DRAW_FORMAT_POLICY,.keep_zeros=0}; /* C32506 */
    }
    return (TextDrawResult){0};
}

/* The info pages for the selected record: 1 when the line is to be drawn. */
static int info_line(int16_t selected,TextDrawResult *format) {
    uint16_t page;

    if ((int8_t)native_game_image.info_redraws <= 0) {
        int8_t request = (int8_t)native_game_image.info_request;
        if (request < 0) {
            native_game_image.info_request = 1;
            page = (uint16_t)(native_game_image.info_page + 1);
            if ((int16_t)page > 3) page = 1;
        } else if (!(request & 1)) {
            return 0;
        } else {
            page = native_game_image.info_page;
        }
        native_game_image.info_page = (uint16_t)(page | 0x8000);
        native_game_image.info_redraws = 2;
    }
    page = native_game_image.info_page;
    if (!(page & 0x8000)) return count_down(((uint8_t *)((uint8_t *)&native_game_image.info_redraws))) >= 0;
    page &= 0x7FFF;
    native_game_image.info_page = page;
    copy_string(native_game_image.message_line, TEXT_BLANK);
    {
        ControlRecord *record = control_record_at((int32_t)selected);
        write_type(record);
        *format=write_page(record, page);
    }
    return 1;
}

static void copy_entry(uint16_t entry) {
    /* the 26 characters, then the entry's sound byte as the terminator the line buffer expects */
    const uint8_t *from = native_game_image.message_table[entry & 0xFF].text;
    int i;
    for (i = 0; i <= LINE_LENGTH; i++) native_game_image.message_line[i] = from[i];
}

/* The message entry: 1 when the line is to be drawn. */
static int message_text(void) {
    int16_t page = ((int16_t)native_game_image.info_page);

    if (page == 0) {
        uint16_t entry = native_game_image.message_shown;
        if (entry == native_game_image.message_drawn) {
            if ((int8_t)native_game_image.info_redraws <= 0) return 0;
            native_game_image.info_redraws = (uint8_t)(native_game_image.info_redraws - 1);
            return 1;
        }
        native_game_image.message_drawn = entry;
        copy_entry(entry);
        native_game_image.info_redraws = 2;
        return 1;
    }
    /* The info has gone: a blank line (entry 0). */
    native_game_image.info_page = page > 0 ? 0xFFFF : 0;
    copy_entry(0);
    return 1;
}

static TextDrawResult line_in_plane(int16_t plane, uint16_t mode) {
    SmallText line = small_text_line(LINE_LENGTH, native_game_image.message_line, text_layout(((uint8_t *)native_game_image.layout_eight)), 0x1E0C, 0xC, plane, mode, 1);
    if (native_game_image.context_select && !native_game_image.text_always) return (TextDrawResult){0};
    return draw_small_text(&line);
}

static TextDrawResult draw_line(void) {
    uint8_t kind = (uint8_t)(native_game_image.message_flags_5862 >> 6);
    int16_t first = kind == 0 ? 0 : kind == 1 ? 4 : 0xC, second = kind < 2 ? 0xC : 4, third = kind == 0 ? 4 : 0;

    if(!native_game_image.context_select && (int8_t)native_game_image.message_redraws>=0) {
        SmallText text=small_text_line(LINE_LENGTH,native_game_image.message_line,
            text_layout(((uint8_t *)native_game_image.layout_eight)),0x1E0C,0xC,first,SMALL_DRAW,1);
        TextDrawResult result;
        if(draw_message_cells(&text,&result)) {
            native_game_image.message_redraws=(uint8_t)(native_game_image.message_redraws-1);
            return result;
        }
    }
    TextDrawResult result=line_in_plane(first, SMALL_DRAW);
    if (native_game_image.context_select) {
        SmallText below = small_text_line(LINE_LENGTH, native_game_image.message_line, text_layout(((uint8_t *)native_game_image.layout_eight)), 0x1B14, 0xC, 0xC, SMALL_INVERSE, 0);
        if (!native_game_image.text_always) return result;
        return draw_small_text(&below);
    }
    if ((int8_t)native_game_image.message_redraws < 0) return result;
    native_game_image.message_redraws = (uint8_t)(native_game_image.message_redraws - 1);
    line_in_plane(second, SMALL_CLEAR);
    return line_in_plane(third, SMALL_CLEAR);
}

TextDrawResult draw_message_line(void) {
    int16_t selected = native_game_image.selected_record;
    TextDrawResult format={0};

    if (selected >= 0 && !(native_game_image.cockpit_flags & 0x81) && count_down(((uint8_t *)((uint8_t *)&native_game_image.info_delay))) < 0) {
        native_game_image.info_delay = 0xFF;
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
