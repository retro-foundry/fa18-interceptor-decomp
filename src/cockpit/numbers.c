/* Number formatting for the cockpit displays. */
#include "cockpit/numbers.h"

#include "game/globals.h"
#include "game/memory.h"
#include "cockpit/text.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include "game/game_image.h"
#include "game/stream.h"

uint32_t to_packed_bcd(uint32_t value) {
    static const uint32_t place_value[8] = {10000000u, 1000000u, 100000u, 10000u,
                                            1000u, 100u, 10u, 1u};
    uint32_t bcd = 0, digit = 0x10000000u;
    int place;
    for (place = 0; place < 8; place++, digit >>= 4) {
        while (value >= place_value[place]) {
            value -= place_value[place];
            bcd += digit;
        }
    }
    return bcd;
}

void pack_display_value(void) { native_game_image.page.c4.vars.u5B22.display_value_bcd = to_packed_bcd(native_game_image.page.c4.vars.display_value); }

uint8_t *format_decimal(uint8_t *end, uint32_t value, int count, int keep_zeros) {
    uint32_t bcd;
    uint8_t *p = end;
    int i;

    native_game_image.page.c4.vars.display_value = value;
    pack_display_value();
    bcd = native_game_image.page.c4.vars.u5B22.display_value_bcd;
    for (i = 0; i < count; i++) {
        *--p = (uint8_t)((bcd & 15) + '0');
        bcd >>= 4;
    }
    if (!keep_zeros) {
        uint8_t *q = p;
        for (i = 0; i < count - 1 && *q == '0'; i++) *q++ = ' ';
    }
    return p;
}

void print_number(uint8_t *field, int16_t offset, uint32_t value, int8_t width) {
    native_game_image.page.c4.vars.display_value = value;
    pack_display_value();
    /* Packed BCD printed as hex digits is the decimal number. */
    format_hex(field + (int32_t)offset, native_game_image.page.c4.vars.u5B22.display_value_bcd, width);
}

void unpack_display_value(void) {
    static const uint32_t place_value[8] = {10000000u, 1000000u, 100000u, 10000u,
                                            1000u, 100u, 10u, 1u};
    uint32_t value = 0;
    int i;
    for (i = 0; i < 8; i++) {
        uint8_t pair = (*(uint8_t *)((uint8_t *)&native_game_image.page.c4.vars.u5B22.s5B22.display_value_bcd_byte + (int32_t)(i / 2)));
        int digit = (i & 1) ? (pair & 15) : (pair >> 4);
        value += (uint32_t)digit * place_value[i];
    }
    native_game_image.page.c4.vars.display_value = value;
}

void format_date_line(void) {
    uint32_t seconds = *(const GameLong *)(game_image_ptr(native_game_image.page.c1.vars.mode_table) + 8);
    uint32_t q = seconds / 3600;
    int16_t days = (int16_t)(q > 0xFFFF ? seconds : q); /* DIVU overflow keeps the dividend */
    int16_t capped = days > 0x7F ? 0x7F : days, day;
    const uint8_t *name = GAME_PTR(uint8_t, MONTH_NAMES) + 9 * ((uint16_t)capped >> 5);
    int i;

    for (i = 0; i < 9; i++) (*(uint8_t *)((uint8_t *)&native_game_image.page.c3.vars.date_line_14 + -((int32_t)i))) = name[i];
    day = (int16_t)((days & 0x1F) + 1);
    if (day > 30) day = 30;
    print_number(GAME_PTR(uint8_t, DATE_LINE), 0x15, (uint32_t)(int32_t)day, 2);
}
