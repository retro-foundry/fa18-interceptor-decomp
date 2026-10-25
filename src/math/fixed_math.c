#include <string.h>
/* Fixed-point trigonometry. */
#include "math/fixed_math.h"
#include "math/integer.h"

#include "audio/sound.h"
#include "game/globals.h"
#include "game/memory.h"
#include "game/records.h"
#include "game/shapes.h"
#include "flight/record_layouts.h"
#include "game/game_vars.h"
#include "game/game_image.h"
#include "render/render_layouts.h"
#include "game/stream.h"

/* sin(i / 10 degrees) for i = 0..900, 2.14 fixed point. */
static Fixed14 quarter_sine(int16_t tenths) {
    return native_game_image.sine_table[tenths];
}

void sin_cos(Angle angle, Fixed14 *sine, Fixed14 *cosine) {
    if (angle < 900) {
        *sine = quarter_sine(angle);
        *cosine = quarter_sine((int16_t)(900 - angle));
    } else if (angle < 1800) {
        *sine = quarter_sine((int16_t)(1800 - angle));
        *cosine = (Fixed14)-quarter_sine((int16_t)(angle - 900));
    } else if (angle < 2700) {
        *sine = (Fixed14)-quarter_sine((int16_t)(angle - 1800));
        *cosine = (Fixed14)-quarter_sine((int16_t)(2700 - angle));
    } else {
        *sine = (Fixed14)-quarter_sine((int16_t)(3600 - angle));
        *cosine = quarter_sine((int16_t)(angle - 2700));
    }
}

int16_t attenuate_offset(int16_t x, int16_t y) {
    int16_t sum = (int16_t)(x + y);
    int16_t size = (int16_t)(sum < 0 ? -sum : sum);

    if (size > 4) sum = (int16_t)(sum >> 2);
    else if (size > 2) sum = (int16_t)(sum >> 1);
    return (int16_t)(sum - y);
}

int16_t rounded_divide(int32_t dividend, int16_t divisor) {
    if(!divisor) abort(); /* Original DIVS.W would trap. */
    int16_t half = (int16_t)((int16_t)(divisor < 0 ? -divisor : divisor) >> 1);
    const uint32_t packed=native_divs_word(dividend,divisor);
    int16_t quotient, remainder;

    quotient=(int16_t)packed;remainder=(int16_t)(packed>>16);
    if (remainder < 0) remainder = (int16_t)-remainder;
    if (half > remainder) return quotient;
    return (int16_t)(quotient < 0 ? quotient - 1 : quotient + 1);
}

void divide_rounded(void) {
    native_game_image.divide_quotient = rounded_divide(native_game_image.divide_numerator, native_game_image.divide_denominator);
}

void y_rotation_matrix(int16_t angle, Matrix3 *out) {
    Fixed14 s, c;
    int16_t words[9];
    int i;
    sin_cos((int16_t)(angle >> 3), &s, &c);
    words[0] = c; words[1] = 0; words[2] = s;
    words[3] = 0; words[4] = FIXED14_ONE; words[5] = 0;
    words[6] = (int16_t)-s; words[7] = 0; words[8] = c;
    for (i = 0; i < 9; i++) ((int16_t *)out->m)[i] = words[i];
}

/* Arithmetic right shift of a word by 0-63 places, as ASR.W does. */
static int16_t asr_word(int16_t v, int shift) {
    shift &= 63;
    if (shift >= 16) return (int16_t)(v < 0 ? -1 : 0);
    return (int16_t)(v >> shift);
}

void decay_toward_zero(int16_t *value, int16_t shift) {
    int16_t v = *value;
    if (v < -15) *value = (int16_t)(v + asr_word((int16_t)-v, shift));
    else if (v > 15) *value = (int16_t)(v - asr_word(v, shift));
    else if (v < 0) *value = (int16_t)(v + 1);
    else *value = (int16_t)(v - 1);
}

int16_t five_eighths(int16_t x) { return (int16_t)((x >> 1) + (x >> 3)); }

int32_t random_bit(void) {
    uint32_t seed = native_game_image.random_seed;
    int32_t bit = (int32_t)((seed ^ ((int32_t)seed >> 3)) & 1);
    seed = ((uint32_t)((int32_t)seed >> 1)) & 0x7FFFFFFFu;
    if (bit) seed += 0x80000000u;
    native_game_image.random_seed = seed;
    return bit;
}

void decay_outside_limit(int16_t *value, int16_t limit, int16_t shift) {
    int32_t v = *value, lim = limit;
    if (v > lim || v < -lim) {
        int16_t w = (int16_t)v;
        *value = (int16_t)(w - asr_word(w, shift));
    } else {
        *value = 0;
    }
}

void y_rotation_matrix8(int16_t angle, Matrix3 *out) {
    Fixed14 s, c;
    int16_t words[9];
    int i;
    sin_cos((int16_t)(angle >> 3), &s, &c);
    words[0] = (int16_t)(c >> 6); words[1] = 0; words[2] = (int16_t)(s >> 6);
    words[3] = 0; words[4] = 0x100; words[5] = 0;
    words[6] = (int16_t)-(s >> 6); words[7] = 0; words[8] = (int16_t)(c >> 6);
    for (i = 0; i < 9; i++) ((int16_t *)out->m)[i] = words[i];
}

int32_t cell_step(int16_t cells) { return (int32_t)((uint32_t)(uint16_t)cells << 16) >> 2; }

int32_t random_bits(int32_t count) {
    int32_t bits = 0;
    while (count-- > 0) bits = bits * 2 + random_bit();
    return bits;
}

/* DIVU.W quotient: on overflow the dividend's low word stays. */
static uint16_t divu_word(uint32_t dividend, uint16_t divisor) {
    return (uint16_t)native_divu_word(dividend,divisor);
}

static uint16_t newton_sqrt(uint32_t x) {
    uint16_t guess = (uint16_t)(divu_word(x, 200) + 2);
    for (;;) {
        uint16_t q;
        if (guess == 0) return 0; /* the original would take a divide-by-zero trap */
        q = divu_word(x, guess);
        int16_t diff = (int16_t)(q - guess);
        if (diff >= -1 && diff <= 1) return q;
        guess = (uint16_t)((uint16_t)(guess + q) >> 1);
    }
}

void square_root(void) {
    uint32_t x = native_game_image.sqrt_input;
    uint16_t root;
    if ((int32_t)x <= 0x63F000) root = newton_sqrt(x);
    else if ((int32_t)x <= 0x63F0000) root = (uint16_t)(newton_sqrt(x >> 4) << 2);
    else root = (uint16_t)(newton_sqrt(x >> 8) << 4);
    native_game_image.sqrt_result = root;
}

int32_t long_divide(int32_t dividend, int32_t divisor, int32_t *remainder) {
    uint32_t n, d, q, r;
    if (divisor == 0 || dividend == 0) {
        *remainder = 0;
        return 0;
    }
    n = dividend < 0 ? 0u - (uint32_t)dividend : (uint32_t)dividend;
    d = divisor < 0 ? 0u - (uint32_t)divisor : (uint32_t)divisor;
    q = n / d;
    r = n - q*d;
    if ((dividend ^ divisor) < 0) q = 0u - q;
    if (dividend < 0) r = 0u - r;
    *remainder = (int32_t)r;
    return (int32_t)q;
}

/* 68000 DIVU.W: quotient in the low word, remainder in the high word; on
 * overflow the dividend is left as it was. */
static uint32_t divu_w(uint32_t dividend, uint16_t divisor) {
    return native_divu_word(dividend,divisor);
}

/* sqrt(1 + (small/large)^2) from the table, for a table index made from the
 * ratio. */
static uint16_t magnitude_factor(int16_t index) {
    return native_game_image.magnitude_table[index];
}

DistanceResult magnitude3_result(int16_t x, int16_t y, int16_t z) {
    int16_t large = x, small = y, index = 0;
    int32_t planar, height, big, other, result;
    uint32_t planar_factor;

    if (small > large) {
        large = y;
        small = x;
    }
    planar_factor = (uint32_t)(int32_t)small;
    if (small != 0) {
        planar_factor <<= 8;
        planar_factor = large != 0 ? divu_w(planar_factor, (uint16_t)large) : 0;
        index = (int16_t)planar_factor;
    }
    planar_factor = (planar_factor & 0xFFFF0000u) | magnitude_factor(index);
    planar = (int32_t)((uint32_t)(uint16_t)large * (uint16_t)planar_factor);

    height = (int32_t)z << 14;
    big = planar;
    other = height;
    if (height > planar) {
        big = height;
        other = planar;
    }
    big >>= 14;
    index = 0;
    if ((int16_t)big != 0)
        index = (int16_t)((int16_t)divu_w((uint32_t)other, (uint16_t)big) >> 6);
    result = (int32_t)((uint32_t)magnitude_factor(index) * (uint16_t)big) >> 14;
    if (result > 0x7FFF) result = (int32_t)(((uint32_t)result & 0xFFFF0000u) | 0x7FFF);
    native_game_image.magnitude = (uint16_t)result;
    return (DistanceResult){result, planar_factor};
}

int32_t magnitude3(int16_t x, int16_t y, int16_t z) {
    return magnitude3_result(x, y, z).length;
}

/* NEG.W when negative: -32768 stays. */
static int16_t asr16(int16_t v, int count) {
    count &= 63;
    return count >= 16 ? (int16_t)(v < 0 ? -1 : 0) : (int16_t)(v >> count);
}

DistanceResult target_distance_result(int16_t x, int16_t y, int16_t z) {
    int shift = native_game_image.bound_shift & 63;
    int16_t dx = (int16_t)(x + asr16(native_game_image.projection_words.u00.s00.x, shift));
    int16_t dz = (int16_t)(z + asr16(native_game_image.projection_words.z, shift));
    int32_t dy;

    if (dx < 0) dx = (int16_t)-dx;
    if (native_game_image.position_valid) dy = native_game_image.position_level >> 8;
    else dy = (int32_t)((uint32_t)(int32_t)y + (uint32_t)(shift >= 32 ? (native_game_image.projection_y < 0 ? -1 : 0)
                                                                     : native_game_image.projection_y >> shift));
    if (dy < 0) dy = (int32_t)(0u - (uint32_t)dy);
    if (dy >= 0x7FFF0) {
        native_game_image.magnitude = 0x7FFF;
        return (DistanceResult){0x7FFF, (uint32_t)dy};
    }
    if (dz < 0) dz = (int16_t)-dz;
    return magnitude3_result((int16_t)(dx >> 4), (int16_t)(dy >> 4), (int16_t)(dz >> 4));
}

int32_t target_distance(int16_t x, int16_t y, int16_t z) {
    return target_distance_result(x, y, z).length;
}

static int16_t abs16(int16_t v) {
    return v < 0 ? (int16_t)-v : v;
}

void normalize_vector(int32_t scale, int32_t x, int32_t y, int32_t z) {
    int16_t size = (int16_t)scale, rx = 0, ry = 0, rz = 0;
    int32_t length = 0, factor;
    int shift;

    if (size != 0) length = magnitude3((int16_t)abs16((int16_t)x), (int16_t)abs16((int16_t)y), (int16_t)abs16((int16_t)z));
    if (size != 0 && (int16_t)length != 0) {
        if (size < 0) size = (int16_t)-size;
        /* A power-of-four multiple of the scale just above the length. */
        factor = size;
        shift = 8;
        while (factor <= length) {
            factor <<= 2;
            shift += 2;
        }
        do {
            factor >>= 2;
            shift -= 2;
        } while (shift > 1 && factor > length);
        factor <<= 2;
        shift += 2;
        factor = (int32_t)divu_w((uint32_t)factor << 8, (uint16_t)length);
        rx = (int16_t)(((int32_t)(int16_t)x * (int16_t)factor) >> shift);
        ry = (int16_t)(((int32_t)(int16_t)y * (int16_t)factor) >> shift);
        rz = (int16_t)(((int32_t)(int16_t)z * (int16_t)factor) >> shift);
        if ((int16_t)((uint32_t)scale >> 16) < 0) {
            rx = (int16_t)-rx;
            ry = (int16_t)-ry;
            rz = (int16_t)-rz;
        }
    }
    native_game_image.normalized.u00.s00.x = rx;
    native_game_image.normalized.u00.s00.y = ry;
    native_game_image.normalized.z = rz;
}

static uint32_t normalized_word(uint32_t old,uint32_t word) {
    return (old&0xffff0000u)|(uint16_t)word;
}

NormalizedVectorState normalize_record_vector(NormalizedVectorState s) {
    int16_t scale=(int16_t)s.scale;
    uint32_t large,small,height,product;
    s.rounding_valid=0;
    if(scale) {
        s.scale=normalized_word(s.scale,(uint16_t)abs16(scale));
        large=normalized_word(s.shift,(uint16_t)abs16((int16_t)s.x));
        small=normalized_word(s.planar_factor,(uint16_t)abs16((int16_t)s.y));
        height=normalized_word(s.height_ratio,(uint16_t)abs16((int16_t)s.z));
        /* Preserve both table lookup leftovers, used by the original caller.
         * This is the same two-stage magnitude calculation as magnitude3. */
        s.length=(uint32_t)magnitude3((int16_t)large,(int16_t)small,(int16_t)height);
        if((int16_t)small>(int16_t)large) { uint32_t swap=large; large=small; small=swap; }
        small=(uint32_t)(int32_t)(int16_t)small;
        if(small) {
            small<<=8;
            if(!(uint16_t)large) small=0;
            else { small=divu_w(small,(uint16_t)large); small=normalized_word(small,small*2); }
        }
        s.planar_factor=normalized_word(small,native_game_image.magnitude_table[((int32_t)(int16_t)small) / 2]);
        large=(uint16_t)s.planar_factor*(uint32_t)(uint16_t)large;
        height=(uint32_t)(int32_t)(int16_t)height<<14;
        if((int32_t)height>(int32_t)large) { uint32_t swap=large; large=height; height=swap; }
        s.shift=(uint32_t)((int32_t)large>>14);
        if(!(uint16_t)s.shift) height=0;
        else {
            height=divu_w(height,(uint16_t)s.shift);
            height=normalized_word(height,(uint16_t)((int16_t)height>>6));
            height=normalized_word(height,height*2);
        }
        s.height_ratio=height;
        product=native_game_image.magnitude_table[((int32_t)(int16_t)height) / 2]*(uint32_t)(uint16_t)s.shift;
        s.rounding_bit=(product>>13)&1u; s.rounding_valid=1;
        if((uint16_t)s.length) {
            int32_t factor=(int16_t)s.scale;
            s.shift=8;
            while(factor<=(int32_t)s.length) {
                factor=(int32_t)((uint32_t)factor<<2);
                s.shift=normalized_word(s.shift,s.shift+2);
            }
            do {
                factor>>=2; s.shift=normalized_word(s.shift,s.shift-2);
            } while((int16_t)s.shift>1 && factor>(int32_t)s.length);
            factor=(int32_t)((uint32_t)factor<<2); s.shift=normalized_word(s.shift,s.shift+2);
            s.scale=divu_w((uint32_t)factor<<8,(uint16_t)s.length);
            {
                unsigned count=s.shift&63u;
                uint32_t px=(uint32_t)((int16_t)s.x*(int32_t)(int16_t)s.scale);
                uint32_t py=(uint32_t)((int16_t)s.y*(int32_t)(int16_t)s.scale);
                uint32_t pz=(uint32_t)((int16_t)s.z*(int32_t)(int16_t)s.scale);
                s.x=count>=32?(uint32_t)((int32_t)px<0?-1:0):(uint32_t)((int32_t)px>>count);
                s.y=count>=32?(uint32_t)((int32_t)py<0?-1:0):(uint32_t)((int32_t)py>>count);
                s.z=count>=32?(uint32_t)((int32_t)pz<0?-1:0):(uint32_t)((int32_t)pz>>count);
                if(count) s.rounding_bit=count>=32?pz>>31:(pz>>(count-1))&1u;
            }
            if(scale<0) {
                s.x=normalized_word(s.x,0u-(uint16_t)s.x);
                s.y=normalized_word(s.y,0u-(uint16_t)s.y);
                s.rounding_bit=(uint16_t)s.z!=0;
                s.z=normalized_word(s.z,0u-(uint16_t)s.z);
            }
        } else s.x=s.y=s.z=0;
    } else s.x=s.y=s.z=0;
    native_game_image.normalized.u00.s00.x = (uint16_t)s.x; native_game_image.normalized.u00.s00.y = (uint16_t)s.y; native_game_image.normalized.z = (uint16_t)s.z;
    s.x=(uint32_t)(int32_t)(int16_t)s.x; s.y=(uint32_t)(int32_t)(int16_t)s.y; s.z=(uint32_t)(int32_t)(int16_t)s.z;
    return s;
}

/* |a - b| >> 8, components of two long positions. */
static int16_t distance_part(int32_t a, int32_t b) {
    int32_t d = a - b;
    if (d < 0) d = -d;
    return (int16_t)(d >> 8);
}

int flagged_slot_in_range(void) {
    int i;
    for (i = SLOT_COUNT - 1; i >= 0; i--) {
        RecordSlot *slot = (((RecordSlot *)(((uint8_t *)&native_game_image.slot_table) + ((SLOT_SIZE * i)))));
        ControlRecord *record;
        Observer *observer = (&native_game_image.observer);
        int16_t near, far;
        if (!(slot->flags & 0x0001)) continue;
        if (!(slot->flags & 0x2000) && !native_game_image.context_select) return 0;
        record = control_record_at((int32_t)(int16_t)(slot->record << 9));
        near = (int16_t)magnitude3(distance_part(((int32_t)record->u14.position_x), observer->position_x),
                                   distance_part(record->position_y, observer->position_y),
                                   distance_part(((int32_t)record->position_z), observer->position_z));
        far = (int16_t)magnitude3(
            distance_part(slot->x + (int32_t)((uint32_t)(int32_t)slot->cell_x << 22), observer->position_x),
            distance_part(slot->y, observer->position_y),
            distance_part(slot->z + (int32_t)((uint32_t)(int32_t)slot->cell_z << 22), observer->position_z));
        return near > far ? 0 : 1;
    }
    return 0;
}

void update_target_point(void) {
    ControlRecord *record;
    Observer *observer = (&native_game_image.observer);
    int32_t d[3];
    int16_t length, beyond;
    int negative[3], i;

    if (!native_game_image.target_enabled) {
        for (i = 0; i < 3; i++) native_game_image.target_point.l[i] = ((int32_t)*(GameLong *)((uint8_t *)&((Observer *)(observer))->offset_x + ((int32_t)(4 * i))));
        return;
    }
    record = control_record_at((int32_t)native_game_image.view_record);
    d[0] = (((int32_t)record->u14.position_x) & 0x3FFFFF) + observer->offset_x;
    d[1] = record->position_y + observer->offset_y;
    d[2] = (((int32_t)record->position_z) & 0x3FFFFF) + observer->offset_z;
    for (i = 0; i < 3; i++) {
        negative[i] = d[i] < 0;
        if (negative[i]) d[i] = -d[i];
        d[i] >>= 8;
    }
    length = (int16_t)magnitude3((int16_t)d[0], (int16_t)d[1], (int16_t)d[2]);
    beyond = (int16_t)(length - 0x200);
    if (beyond <= 0) {
        for (i = 0; i < 3; i++) d[i] = 0;
    } else if (beyond < (int16_t)(length >> 1)) {
        uint16_t ratio = (uint16_t)divu_w((uint32_t)((int32_t)beyond << 8), (uint16_t)length);
        for (i = 0; i < 3; i++) {
            d[i] = (int32_t)((uint32_t)ratio * (uint16_t)d[i]);
            if (!negative[i]) d[i] = -d[i];
        }
    } else {
        int32_t near = (int32_t)(int16_t)(length - beyond);
        uint16_t ratio = (uint16_t)divu_w((uint32_t)near << 16 | ((uint32_t)near >> 16), (uint16_t)length);
        for (i = 0; i < 3; i++) {
            uint32_t scaled = (uint32_t)ratio * (uint16_t)d[i];
            d[i] = ((int32_t)scaled >> 8) + (int32_t)((scaled >> 7) & 1); /* ASR.L, rounded */
            if (negative[i]) d[i] = -d[i];
        }
        d[0] -= ((int32_t)record->u14.position_x) & 0x3FFFFF;
        d[1] -= record->position_y;
        d[2] -= ((int32_t)record->position_z) & 0x3FFFFF;
        for (i = 0; i < 3; i++) native_game_image.target_point.l[i] = d[i];
        return;
    }
    for (i = 0; i < 3; i++) native_game_image.target_point.l[i] = d[i] + ((int32_t)*(GameLong *)((uint8_t *)&((Observer *)(observer))->offset_x + ((int32_t)(4 * i))));
}

/* |record's cell coordinate - the other's, as 16.16 / 4 + fine offset|. */
static int32_t cell_distance(int16_t cell, int16_t fine, int16_t coarse, int16_t detail) {
    /* EXT.L, SUB.W, SWAP: the sign-extension word lands in the low half. */
    uint32_t swapped = (uint32_t)(uint16_t)(coarse - cell) << 16 | (coarse < 0 ? 0xFFFFu : 0);
    int32_t d = (int32_t)swapped >> 2;
    d += (int16_t)(detail - fine);
    return d < 0 ? -d : d;
}

static void classify_record_range_point(ControlRecord *r, int16_t band_x, int16_t band_z, int16_t fine_x, int16_t fine_z, int32_t height) {
    int16_t distance;
    int32_t dx, dy, dz;

    dx = cell_distance(r->u04.s04.u06.s06.u06.cell_x, r->u0A.s0A.x_fraction, band_x, fine_x);
    dz = cell_distance(r->u04.s04.u06.s06.u08.cell_z, r->z_fraction, band_z, fine_z);
    dy = height - r->height;
    if (dy < 0) dy = -dy;
    if (dx > 0x7F00 || dy > 0x7F00 || dz > 0x7F00) {
        r->range = 0x7FFF;
        if (native_game_image.script_record) r->f63 = (uint8_t)(r->f63 | 0xF0);
        return;
    }
    distance = (int16_t)magnitude3((int16_t)dx, (int16_t)dy, (int16_t)dz);
    r->range = distance;
    r->u04.s04.u04.s04.state = (uint8_t)(r->u04.s04.u04.s04.state | 0x01);
    if (distance > 0x36C0) {
        if (native_game_image.script_record) r->f63 = (uint8_t)(r->f63 | 0xF0);
        return;
    }
    if (distance > 0x1E00) {
        if (r->region_state == 4) r->region_state = 3;
    } else if (r->region_state == 3) {
        r->region_state = 4;
    }
    if (!native_game_image.script_record) return;
    if (distance > 0x1800) {
        r->range = 0x7FFF;
        r->f63 = (uint8_t)(r->f63 | 0xF0);
        return;
    }
    if (distance > 0x300) {
        uint8_t band = distance > 0xC00 ? 0x30 : 0x20;
        r->f63 = (uint8_t)((r->f63 & 0x0F) | band);
        return;
    }
    r->f63 = (uint8_t)((r->f63 & 0x0F) | 0x10);
}

void classify_record_range(ControlRecord *r) {
    int16_t band_x;
    r->f39 = (uint8_t)(r->f39 + 0x10);
    if (r->range >= 0x480) {
        int8_t period = r->range >= 0x900 ? 0x50 : 0x20;
        if (period >= (int8_t)(r->f39 & 0xF0)) return;
    }
    r->f39 = (uint8_t)(r->f39 & 0x0F);
    band_x = ((int16_t)r->u2C.s2C.view_a);
    if (band_x < 0) return;
    classify_record_range_point(r, band_x, ((int16_t)r->u2C.s2C.view_b), ((int16_t)r->u30.s30.view_c), ((int16_t)r->u30.s30.view_d), ((int32_t)r->view_e));
}

void classify_selected_record_range(ControlRecord *r) {
    int16_t selected;
    if (((int16_t)r->target_speed) >= 0x1200 && !(r->f7C & 0x70)) {
        if (!native_game_image.bar_redraws_f) {
            native_game_image.bar_redraws_f = 1;
            play_context_tone_4(4);
        }
    } else {
        native_game_image.bar_redraws_f = 0;
    }
    selected = native_game_image.selected_record;
    if (selected <= 0) return;
    r->f39 = (uint8_t)(r->f39 + 0x10);
    if (r->range >= 0x480) {
        int8_t period = r->range >= 0x900 ? 0x50 : 0x20;
        if (period >= (int8_t)(r->f39 & 0xF0)) return;
    }
    r->f39 = (uint8_t)(r->f39 & 0x0F);
    {
        ControlRecord *source = control_record_at((int32_t)selected);
        classify_record_range_point(r, ((int16_t)source->u04.s04.u06.s06.u06.cell_x), ((int16_t)source->u04.s04.u06.s06.u08.cell_z), source->u0A.s0A.x_fraction, source->z_fraction, source->height);
    }
}

void seed_projection(void) {
    int32_t d[3];
    int i;

    if (native_game_image.context_select) {
        update_target_point();
        for (i = 0; i < 3; i++) native_game_image.projection_origin.l[i] = ((int32_t)*(GameLong *)((uint8_t *)&(&native_game_image.observer)->position_x + ((int32_t)(4 * i))));
        for (i = 0; i < 3; i++) d[i] = native_game_image.target_point.l[i];
    } else {
        ControlRecord *r = control_record_at((int32_t)native_game_image.view_record);
        int16_t eye[3] = {0, 4, 18};
        uint8_t type = r->object_type;
        if (type == 0x30) { eye[1] = 1; eye[2] = -5; }
        else if (type == 0x11) { eye[1] = 5; eye[2] = 20; }
        for (i = 0; i < 3; i++) {
            const MatrixRow *m = (const MatrixRow *)&r->matrix[3 * i];
            int32_t sum = (int32_t)eye[0] * m->x + (int32_t)eye[1] * m->y + (int32_t)eye[2] * m->z;
            d[i] = sum >> 6;
            native_game_image.projection_origin.l[i] = r->position[i] + d[i];
        }
        d[0] = -(d[0] + (((int32_t)r->u14.position_x) & 0x3FFFFF));
        d[1] = -(d[1] + r->position_y);
        d[2] = -(d[2] + (((int32_t)r->position_z) & 0x3FFFFF));
        for (i = 0; i < 3; i++) native_game_image.target_point.l[i] = d[i];
    }
    for (i = 0; i < 3; i++) native_game_image.projection_words.w[i] = (int16_t)(d[i] >> 8);
    native_game_image.projection_y = d[1] >> 8;
}

/* Look `key` up in the -1-terminated word list at `list`, followed by a
 * table of word offsets from `base`; 0 when it is absent. */
static const uint8_t *keyed_entry(const uint8_t *list, const uint8_t *base, int16_t key) {
    const uint8_t *p = list;
    int16_t index = -2, value;
    do {
        index = (int16_t)(index + 2);
        value = *(const GameWord *)p;
        p += 2;
        if (value < 0) return NULL;
    } while (value != key);
    while (*(const GameWord *)p >= 0) p += 2;
    p += 2;
    return base + (int32_t)*(const GameWord *)(p + index);
}

/* The condition tables are stored as the original's big-endian bytes (header words, entry words and longs
 * between byte lists). Convert each table's words and longs to native order once, walking the same structure
 * condition_table_scan reads; entries shared by several offsets are converted once. */
static uint16_t swap_word(uint8_t *p) {
    const uint16_t value=(uint16_t)(p[0]<<8|p[1]);
    memcpy(p,&value,sizeof value);return value;
}
static void swap_long(uint8_t *p) {
    const uint32_t value=(uint32_t)p[0]<<24|(uint32_t)p[1]<<16|(uint32_t)p[2]<<8|p[3];
    memcpy(p,&value,sizeof value);
}
static void convert_condition_entries(uint8_t *table,uint8_t *visited,unsigned offset) {
    uint8_t *p=table+offset;
    if(visited[offset]) return;
    for(;;) {
        visited[p-table]=1;
        const int16_t mode=(int16_t)swap_word(p);
        if(mode<0) return;
        swap_long(p+2);
        uint8_t *list=p+6;
        for(;;) {
            const int8_t b=(int8_t)*list++;
            if(b<0) break;
            while((int8_t)*list++>=0) {}
        }
        p=list;
        if((uintptr_t)(p-table)&1) ++p;
    }
}
static void convert_condition_table(uint8_t *table) {
    uint8_t visited[1024]={0};
    uint8_t *p=table;
    unsigned keys=0;
    uint8_t *tops[16];
    /* top list: keys ended by -1, then one offset word per key */
    while((int16_t)swap_word(p)>=0) {p+=2;++keys;}
    p+=2;
    for(unsigned i=0;i<keys;++i,p+=2) {tops[i]=table+swap_word(p);}
    for(unsigned i=0;i<keys;++i) {
        uint8_t *q=tops[i];unsigned n=0;
        if(visited[q-table]) continue;
        visited[q-table]=1;
        while((int16_t)swap_word(q)>=0) {q+=2;++n;}
        q+=2;
        for(unsigned k=0;k<n;++k,q+=2) {
            convert_condition_entries(table,visited,swap_word(q));
        }
    }
}
int condition_table_scan(const uint8_t *table, int *last_byte) {
    const uint8_t *p = keyed_entry(table, table, native_game_image.condition_key_b);
    int32_t value;
    int8_t want;
    *last_byte = -1;
    if (!p) return 0;
    p = keyed_entry(p, table, native_game_image.condition_key_a);
    if (!p) return 0;
    value = -native_game_image.projection_y;
    for (;;) {
    int16_t mode = *(const GameWord *)p;
        int32_t threshold;
        if (mode < 0) return 0;
        threshold = (int32_t)*(const GameLong *)(p + 2);
        p += 6;
        if (mode == 0 ? value > threshold : value < threshold) return 0;
        want = (int8_t)((uint8_t)native_game_image.condition_byte_a);
        *last_byte = (uint8_t)want;
        /* (byte, byte list) pairs, each list ended by a negative byte. A
         * matched first byte switches the comparison to CONDITION_BYTE_B
         * for the rest of the entry, as the original leaves it. */
        const uint8_t *list = p;
        for (;;) {
            int8_t b = (int8_t)*list++;
            if (b < 0) break;
            if (b == want) {
                want = (int8_t)native_game_image.view_octant;
                *last_byte = (uint8_t)want;
                for (;;) {
                    int8_t c = (int8_t)*list++;
                    if (c < 0) break;
                    if (c == want) return 1;
                }
            } else {
                while ((int8_t)*list++ >= 0) {}
            }
        }
        p = list;
        if ((uintptr_t)p & 1) p++;
    }
}

int condition_table_matches(const uint8_t *table) {
    int last_byte;
    return condition_table_scan(table, &last_byte);
}

/* The component and bound $C1FC42 compares; 1 when bound < component. */
static int bound_less(uint16_t selector, int16_t offset) {
    ModelBound *r = ((ModelBound *)native_game_image.bound_record);
    int shift = r->detail_levels & 15;
    switch ((selector & 0x0C00) >> 10) {
    case 1:
        return -native_game_image.projection_y < (int32_t)(int16_t)(*(const int16_t *)((const uint8_t *)r + (int32_t)offset + 0x0C) >> shift);
    case 2: {
        int16_t c = (int16_t)((*(const int16_t *)((const uint8_t *)r + (int32_t)offset + 0x0A) >> shift) +
                              (int16_t)(native_game_image.bound_offset_x[0] << (((uint16_t)native_game_image.bound_shift) & 63)));
        return (int16_t)-native_game_image.projection_words.u00.s00.x < c;
    }
    default: {
        int16_t c = (int16_t)((*(const int16_t *)((const uint8_t *)r + (int32_t)offset + 0x0E) >> shift) +
                              (int16_t)(((int16_t)((uint16_t)native_game_image.bound_offset_x[2])) << (((uint16_t)native_game_image.bound_shift) & 63)));
        return (int16_t)-native_game_image.projection_words.z < c;
    }
    }
}

int component_beyond_bound(uint16_t selector, int16_t offset) {
    return bound_less(selector, offset) != ((selector & 0x1000) != 0);
}

void update_condition_a(void) {
    static int converted;
    if(!converted) {convert_condition_table(CONDITIONS_A);converted=1;}
    native_game_image.condition_met_a = (uint8_t)condition_table_matches(CONDITIONS_A);
}

void update_condition_b(void) {
    static int converted;
    if(!converted) {convert_condition_table(CONDITIONS_B);converted=1;}
    native_game_image.condition_met_b = (uint8_t)condition_table_matches(CONDITIONS_B);
}
