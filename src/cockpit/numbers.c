/* Number formatting for the cockpit displays. */
#include "cockpit/numbers.h"

#include "game/globals.h"
#include "game/memory.h"
#include "cockpit/text.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include "game/game_image.h"
#include "game/stream.h"
#include "math/integer.h"

uint32_t to_packed_bcd(uint32_t value) {
    static const uint8_t pairs[100]={
    0x00,0x01,0x02,0x03,0x04,0x05,0x06,0x07,0x08,0x09,
    0x10,0x11,0x12,0x13,0x14,0x15,0x16,0x17,0x18,0x19,
    0x20,0x21,0x22,0x23,0x24,0x25,0x26,0x27,0x28,0x29,
    0x30,0x31,0x32,0x33,0x34,0x35,0x36,0x37,0x38,0x39,
    0x40,0x41,0x42,0x43,0x44,0x45,0x46,0x47,0x48,0x49,
    0x50,0x51,0x52,0x53,0x54,0x55,0x56,0x57,0x58,0x59,
    0x60,0x61,0x62,0x63,0x64,0x65,0x66,0x67,0x68,0x69,
    0x70,0x71,0x72,0x73,0x74,0x75,0x76,0x77,0x78,0x79,
    0x80,0x81,0x82,0x83,0x84,0x85,0x86,0x87,0x88,0x89,
    0x90,0x91,0x92,0x93,0x94,0x95,0x96,0x97,0x98,0x99,
    };
    uint32_t bcd=0;unsigned shift=0;
    /* The upper source digit can exceed nine, and wraps within its nibble.
     * Retain that behaviour for unsigned values beyond eight decimal digits. */
    if(value>=100000000u) {
        const uint32_t high=value/10000000u;
        bcd=high<<28;value-=high*10000000u;
    }
    while(value>=100u) {
        uint32_t quotient,remainder;
#if defined(FA18_AMIGA) && defined(__GNUC__) && defined(__m68k__)
        if(value<6553600u) {
            const uint32_t packed=native_divu_packed(value,100);
            quotient=(uint16_t)packed;remainder=packed>>16;
        } else
#endif
        {
            quotient=value/100u;remainder=value-100u*quotient;
        }
        bcd|=(uint32_t)pairs[remainder]<<shift;
        value=quotient;shift+=8;
    }
    return bcd|((uint32_t)pairs[value]<<shift);
}

void pack_display_value(void) { native_game_image.display_value_bcd = to_packed_bcd(native_game_image.display_value); }

uint8_t *format_decimal(uint8_t *end, uint32_t value, int count, int keep_zeros) {
    uint32_t bcd;
    uint8_t *p = end;
    int i;

    native_game_image.display_value = value;
    pack_display_value();
    bcd = native_game_image.display_value_bcd;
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
    native_game_image.display_value = value;
    pack_display_value();
    /* Packed BCD printed as hex digits is the decimal number. */
    format_hex(field + (int32_t)offset, native_game_image.display_value_bcd, width);
}

void unpack_display_value(void) {
    uint32_t value=0,bcd=native_game_image.display_value_bcd;
    /* Decode two nibbles at a time, including source values above nine. */
    for(unsigned i=0;i<4;++i,bcd<<=8)
        value=value*100u+10u*(bcd>>28)+((bcd>>24)&15u);
    native_game_image.display_value = value;
}

void format_date_line(void) {
    uint32_t seconds = native_game_image.player_log->flight_seconds;
    uint32_t q = seconds / 3600;
    int16_t days = (int16_t)(q > 0xFFFF ? seconds : q); /* DIVU overflow keeps the dividend */
    int16_t capped = days > 0x7F ? 0x7F : days, day;
    const uint8_t *name = MONTH_NAMES + 9 * ((uint16_t)capped >> 5);
    int i;

    for (i = 0; i < 9; i++) DATE_LINE[12 + 8 - i] = name[i];
    day = (int16_t)((days & 0x1F) + 1);
    if (day > 30) day = 30;
    print_number(DATE_LINE, 0x15, (uint32_t)(int32_t)day, 2);
}
