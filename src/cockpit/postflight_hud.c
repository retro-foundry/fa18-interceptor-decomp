/* The postflight cockpit tapes and their projected target mark. */
#include "cockpit/postflight_hud.h"

#include "game/globals.h"
#include "cockpit/hud_marks.h"
#include "cockpit/hud_readouts.h"
#include "game/memory.h"
#include "cockpit/numbers.h"
#include "render/plot.h"
#include "render/chunky.h"
#include "render/canvas.h"
#include "render/projection.h"
#include "render/render_line.h"
#include "cockpit/text.h"
#include "cockpit/view_marks.h"
#include "flight/simulation_time.h"
#include "game/records.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include "game/game_image.h"
#include "math/integer.h"

#define LAYOUT_ALTITUDE_VALUE 0xC33270u
#define LAYOUT_ALTITUDE_LABEL 0xC3328Cu
#define LAYOUT_SPEED_VALUE    0xC33294u
#define LAYOUT_SPEED_LABEL    0xC332A8u
#define LAYOUT_ALTITUDE_TICK  0xC33258u
#define LAYOUT_SPEED_TICK     0xC33264u
#define LAYOUT_HEADING_TICK   ((uint8_t *)native_game_image.layout_heading_tick)

#define ALTITUDE_LABEL        native_game_image.altitude_label /* "FT" */
#define SPEED_LABEL           native_game_image.speed_label /* "KT" */
#define RANGE_RING            native_game_image.range_ring
#define RANGE_POINT           native_game_image.range_point

static int16_t word_abs(int16_t value) {
    return value < 0 ? (int16_t)-value : value;
}

/* ABCD/SBCD on the three low bytes of DISPLAY_VALUE_BCD.  ADDI.W #0 before
 * each original sequence clears X, so the first byte has no carry in. */
static uint8_t bcd_add_byte(uint8_t left, uint8_t right, int *carry) {
    int lo = (left & 15) + (right & 15) + *carry;
    int hi = (left >> 4) + (right >> 4);
    if (lo > 9) {
        lo -= 10;
        hi++;
    }
    if (hi > 9) {
        hi -= 10;
        *carry = 1;
    } else {
        *carry = 0;
    }
    return (uint8_t)((hi << 4) | lo);
}

static uint8_t bcd_sub_byte(uint8_t left, uint8_t right, int *borrow) {
    int lo = (left & 15) - (right & 15) - *borrow;
    int hi = (left >> 4) - (right >> 4);
    if (lo < 0) {
        lo += 10;
        hi--;
    }
    if (hi < 0) {
        hi += 10;
        *borrow = 1;
    } else {
        *borrow = 0;
    }
    return (uint8_t)((hi << 4) | lo);
}

static uint32_t adjust_tape_bcd_scalar(uint32_t value,uint32_t step,int add) {
    int carry = 0;
    for (unsigned i = 0; i < 3; i++) {
        const unsigned shift = 8u * i;
        const uint8_t destination = (uint8_t)(value >> shift);
        const uint8_t tick = (uint8_t)(step >> shift);
        const uint8_t result = add ? bcd_add_byte(destination,tick,&carry) :
                                     bcd_sub_byte(destination,tick,&carry);
        value = (value & ~(0xffu << shift)) | ((uint32_t)result << shift);
    }
    return value;
}
#if defined(FA18_AMIGA_RTG060) && defined(__GNUC__)
/* The tape increments are decimal five or ten. On valid six-digit BCD
 * values, bias each nibble by six and correct only those without a carry.
 * Retain the original byte owner for unusual source digits or tick values. */
static uint32_t adjust_tape_bcd_fast(uint32_t value,uint32_t step,int add) {
    const uint32_t digits=value&0x00ffffffu,bias=0x00666666u,carry_mask=0x01111110u;
    const uint32_t biased=digits+bias;
    if((step!=5 && step!=10) || ((biased^digits^bias)&carry_mask))
        return adjust_tape_bcd_scalar(value,step,add);
    const uint32_t increment=step==10?0x10u:5u;
    uint32_t result,correction;
    if(add) {
        result=biased+increment;
        correction=(~(biased^increment^result)&carry_mask)>>4;
    } else {
        result=digits-increment;
        correction=((digits^increment^result)&carry_mask)>>4;
    }
    result-=(correction<<1)|(correction<<2);
    return (value&0xff000000u)|(result&0x00ffffffu);
}
int native_postflight_bcd_check(void) {
    uint32_t random=0xa3cead51u;
    for(unsigned i=0;i<16384;++i) {
        random=random*1664525u+1013904223u;
        const uint32_t value=i&1?random:((random&0xff000000u)|to_packed_bcd(random%1000000u));
        const uint32_t step=i&2?5:10;
        for(unsigned add=0;add<2;++add)
            if(adjust_tape_bcd_fast(value,step,(int)add)!=adjust_tape_bcd_scalar(value,step,(int)add))return 0;
    }
    return 1;
}
#endif
static void adjust_tape_bcd(int add) {
#if defined(FA18_AMIGA_RTG060) && defined(__GNUC__)
    native_game_image.display_value_bcd=adjust_tape_bcd_fast(native_game_image.display_value_bcd,
        native_game_image.postflight_bcd_tick,add);
#else
    native_game_image.display_value_bcd=adjust_tape_bcd_scalar(native_game_image.display_value_bcd,
        native_game_image.postflight_bcd_tick,add);
#endif
}

static void draw_bcd_in_view(const GameWord *layout, uint32_t rows, int16_t origin, int digits, int keep_zeros) {
    Text line = text_line(digits, native_game_image.text_line, layout, rows, origin);
    print_bcd_in_view(native_game_image.text_line + digits, digits, keep_zeros, &line);
}

static void draw_altitude_tick(uint32_t rows) {
    draw_bcd_in_view(text_layout(native_game_image.layout_altitude_tick), rows, 0x1A, 3, 1);
}

static void draw_speed_tick(uint32_t rows) {
    draw_bcd_in_view(text_layout(native_game_image.layout_speed_tick), rows, 0xA, 3, 0);
}

/* $C33FB4: the two sweeps around HUD_CENTRE_X. */
static int draw_sweep_batch(int16_t shifted,int16_t offset,int16_t centre) {
    NativeChunky *chunky=native_chunky_current();
    if(!chunky || !chunky->hud_plane_table || native_canvas_current() || centre<=0x47 || centre>=0x70 ||
       shifted+offset<=0 || shifted+offset>=320)return 0;
    if(native_chunky_hud_hidden())return 1;
    const unsigned pair_x=(unsigned)(shifted+offset),bit=pair_x&15u;
    if(bit && native_game_image.pair_masks[bit]!=(0xc000u>>(bit-1)))return 0;
#if defined(FA18_AMIGA_RTG060) && defined(__GNUC__)
    if((unsigned)offset<=1u) {
        typedef struct {
            uint16_t positions[64],centre,count,extent;
        } SweepShape;
        static SweepShape shapes[2][4];
        SweepShape *shape=&shapes[offset][(unsigned)centre&3u];
        if(shape->centre!=(uint16_t)centre) {
            unsigned count=0;
            shape->positions[count++]=(uint16_t)(320u*(unsigned)centre+(unsigned)offset);
            shape->positions[count++]=(uint16_t)(320u*(unsigned)centre+(unsigned)offset+1u);
            for(int direction=-1;direction<=1;direction+=2) {
                int y=centre;
                for(unsigned index=0;;++index) {
                    y+=3*direction;
                    if(y<=0x47 || y>=0x70)break;
                    if(index==4 || index==9) {
                        shape->positions[count++]=(uint16_t)(320u*(unsigned)y+(unsigned)offset);
                        shape->positions[count++]=(uint16_t)(320u*(unsigned)y+(unsigned)offset+1u);
                    } else shape->positions[count++]=(uint16_t)(320u*(unsigned)y+1u);
                }
            }
            unsigned extent=0;
            for(unsigned i=0;i<count;++i)
                if(shape->positions[i]>=extent)extent=shape->positions[i]+1u;
            shape->centre=(uint16_t)centre;shape->count=(uint16_t)count;shape->extent=(uint16_t)extent;
        }
        const unsigned base=(unsigned)(shifted-1);
        const uint8_t colour=(uint8_t)native_game_image.current_colour;
        if(native_chunky_hud_shape(shape->positions,shape->count,base,shape->extent,colour))return 1;
        uint16_t positions[64];
        for(unsigned i=0;i<shape->count;++i)positions[i]=(uint16_t)(base+shape->positions[i]);
        if(native_chunky_hud_pixels(positions,shape->count,colour))return 1;
    }
#endif
    uint16_t positions[64];unsigned count=0;
    positions[count++]=(uint16_t)(320u*(unsigned)centre+pair_x-1u);
    positions[count++]=(uint16_t)(320u*(unsigned)centre+pair_x);
    for(int direction=-1;direction<=1;direction+=2) {
        int y=centre;
        for(unsigned index=0;;++index) {
            y+=3*direction;
            if(y<=0x47 || y>=0x70)break;
            if(index==4 || index==9) {
                positions[count++]=(uint16_t)(320u*(unsigned)y+pair_x-1u);
                positions[count++]=(uint16_t)(320u*(unsigned)y+pair_x);
            } else positions[count++]=(uint16_t)(320u*(unsigned)y+(unsigned)shifted);
        }
    }
    const uint8_t colour=(uint8_t)native_game_image.current_colour;
    if(native_chunky_hud_shape(positions,count,0,145u*320u,colour))return 1;
    return native_chunky_hud_pixels(positions,count,colour);
}
static void draw_postflight_sweep(int16_t x, int16_t offset) {
    int16_t shifted = (int16_t)(x + native_game_image.span_origin_y);
    int16_t y, index;

    if (shifted <= 0 || shifted >= 0x13F) return;
    if(draw_sweep_batch(shifted,offset,native_game_image.hud_centre_x))return;
    plot_pixel_pair((int16_t)(shifted + offset), native_game_image.hud_centre_x);

    y = native_game_image.hud_centre_x;
    for (index = 0;; index++) {
        y = (int16_t)(y - 3);
        if (y <= 0x47) break;
        if (index == 4 || index == 9) plot_pixel_pair((int16_t)(shifted + offset), y);
        else plot_pixel(shifted, y);
    }
    y = native_game_image.hud_centre_x;
    for (index = 0;; index++) {
        y = (int16_t)(y + 3);
        if (y >= 0x70) break;
        if (index == 4 || index == 9) plot_pixel_pair((int16_t)(shifted + offset), y);
        else plot_pixel(shifted, y);
    }
}

/* The byte-identical $C33AD6/$C33B06 entry bodies. */
static void draw_postflight_bound(int16_t x) {
    x = (int16_t)(x + native_game_image.span_origin_y);
    if (x >= 0x13B || (int16_t)(x + 4) <= 4) return;
    draw_line(x, (int16_t)(0x5A + native_game_image.redraw_state_word), (int16_t)(x + 4),
              (int16_t)(0x5A + native_game_image.redraw_state_word));
}

/* Put the selected BCD digits into the lower three bytes, preserving the
 * original high half in the same way as ANDI.W.  The returned value is the
 * decoded BCD used to place a tape's centre. */
static int32_t prepare_tape_value(int32_t value, int16_t first_limit, int16_t second_limit,
                                  int16_t middle_adjust, int16_t high_adjust) {
    uint32_t bcd, low_digits, shown;
    int16_t adjust = 0;

    native_game_image.display_value = (uint32_t)value;
    pack_display_value();
    bcd = native_game_image.display_value_bcd;
    shown = bcd & 0xFFFF00FFu;
    low_digits = bcd & 0xFFFFFF0Fu;
    if ((int16_t)shown > first_limit) {
        if ((int16_t)shown <= second_limit) {
            low_digits |= 0x50u;
            adjust = middle_adjust;
        } else {
            adjust = high_adjust;
            native_game_image.display_value = (uint32_t)(value + 100);
            pack_display_value();
            low_digits = native_game_image.display_value_bcd & 0xFFFFFF00u;
        }
    }
    native_game_image.display_value_bcd = low_digits >> 4;
    bcd = native_game_image.display_value_bcd;
    native_game_image.display_value_bcd = shown;
#if defined(FA18_AMIGA_RTG060) && defined(__GNUC__)
    if(!(shown&0xffffff00u))
        native_game_image.display_value=(shown>>4)*10u+(shown&15u);
    else
#endif
    unpack_display_value();
    value = ((int32_t)native_game_image.display_value) + adjust;
    native_game_image.display_value_bcd = bcd;
    return value;
}

static void draw_altitude_tape(int32_t altitude) {
    int16_t centre, row;
    int16_t initial_row;
    int32_t rows, initial_rows;
    uint32_t bcd;

    altitude = (int16_t)native_divu_word((uint32_t)altitude, 10);
    centre = (int16_t)native_divs_word(prepare_tape_value(altitude, 0x20, 0x70, -50, -100), 3);
    row = (int16_t)(centre + 0x5B + native_game_image.redraw_state_word);
    native_game_image.hud_centre_x = row;
    row = (int16_t)(row + 2);
    {
        int16_t x = (int16_t)(0xDF + native_game_image.span_origin_y);
        if (x > 0 && x < 0x13F) plot_pixel(x, row);
    }
    initial_row = row;
    rows = 0xE02 + (int16_t)(centre * 40);
    initial_rows = rows;
    draw_altitude_tick(rows);
    native_game_image.postflight_bcd_tick = 5;

    bcd = native_game_image.display_value_bcd;
    for (rows -= 0x258u; rows >= 0xAF0u; rows -= 0x258u) {
        row = (int16_t)(row - 15);
        plot_pixel_in_view(0xDF, row);
        adjust_tape_bcd(1);
        draw_altitude_tick(rows);
    }
    native_game_image.display_value_bcd = bcd;
    if (!bcd) goto end;
    rows = initial_rows;
    row = initial_row;
    for (rows += 0x258u; rows <= 0x1130u && native_game_image.display_value_bcd; rows += 0x258u) {
        row = (int16_t)(row + 15);
        plot_pixel_in_view(0xDF, row);
        adjust_tape_bcd(0);
        draw_altitude_tick(rows);
    }
end:
    draw_postflight_sweep(0xD4, 1);
    draw_postflight_bound(0xCE);
}

static void draw_speed_tape(ControlRecord *record) {
    int16_t speed = 0, centre, row;
    int32_t rows, initial_rows;
    uint32_t bcd;

    if (!(((uint8_t)(record->head >> 8)) & 0x80)) {
        speed = ((int16_t)record->speed);
        if (speed < 0) speed = (int16_t)-speed;
    }
    speed = (int16_t)native_divu_word((uint32_t)(int32_t)speed, 12);
    if (record->object_type != 0x10) {
        native_game_image.display_value = (uint32_t)(int32_t)speed;
        pack_display_value();
        draw_bcd_in_view(text_layout(((uint8_t *)native_game_image.layout_speed_value)), 0xD2Au, 0xA, 4, 0);
        {
            Text label = text_line(2, SPEED_LABEL, text_layout(((uint8_t *)native_game_image.layout_speed_label)), 0xE44u, 0xC);
            draw_text_in_view(&label);
        }
    } else {
        centre = (int16_t)native_divs_word(prepare_tape_value(speed, 0x20, 0x70, -50, -100), 3);
        row = (int16_t)(centre + 0x5B + native_game_image.redraw_state_word);
        native_game_image.hud_centre_x = row;
        rows = 0xDF2 + (int16_t)(centre * 40);
        initial_rows = rows;
        draw_speed_tick(rows);
        native_game_image.postflight_bcd_tick = 5;

        bcd = native_game_image.display_value_bcd;
        for (rows -= 0x258u; rows >= 0xAF0u; rows -= 0x258u) {
            adjust_tape_bcd(1);
            draw_speed_tick(rows);
        }
        native_game_image.display_value_bcd = bcd;
        if (bcd) {
            rows = initial_rows;
            for (rows += 0x258u; rows <= 0x1130u && native_game_image.display_value_bcd; rows += 0x258u) {
                adjust_tape_bcd(0);
                draw_speed_tick(rows);
            }
        }
        draw_postflight_sweep(0x69, 0);
        draw_postflight_bound(0x6B);

        {
            int16_t x = (int16_t)(0x6E + native_game_image.span_origin_y);
            if (x > 5 && x < 0x13B) {
                int16_t y = (int16_t)(0x56 + native_game_image.redraw_state_word);
                plot_pixel_pair(x, y);
                plot_pixel_in_view(0x6C, 0x57);
                plot_pixel((int16_t)(0x6C + native_game_image.span_origin_y),
                           (int16_t)(0x58 + native_game_image.redraw_state_word));
                plot_pixel_pair(x, (int16_t)(0x59 + native_game_image.redraw_state_word));
            }
        }
    }

    {
        int16_t x = (int16_t)(0x9F + native_game_image.span_origin_y);
        int16_t y = (int16_t)(0x3F + native_game_image.redraw_state_word);
        if (x >= 0 && x < 0x140) {
            plot_pixel(x, y);
            plot_pixel(x, (int16_t)(y + 1));
            plot_pixel(x, (int16_t)(y + 2));
        }
    }
}

static void draw_heading_tape(ControlRecord *record) {
    int16_t heading, centre, offset, initial_offset;
    uint32_t bcd;

    heading = (int16_t)(((int16_t)record->heading) >> 3);
    centre = (int16_t)-(int16_t)native_divs_word(prepare_tape_value(heading, 0x40, 0x40, 0, -100), 5);
    if (((int32_t)native_game_image.display_value_bcd) >= 0x360) native_game_image.display_value_bcd = 0;
    native_game_image.hud_centre_x = (int16_t)(centre + 0x9F);
    offset = (int16_t)(centre << 3);
    initial_offset = offset;
    draw_three_digits((const GameWord *)(LAYOUT_HEADING_TICK + (int32_t)offset), 0x858u);
    native_game_image.postflight_bcd_tick = 10;

    bcd = native_game_image.display_value_bcd;
    for (;;) {
        offset = (int16_t)(offset + 0xA0);
        if (offset > 0xB0) break;
        adjust_tape_bcd(1);
        if (((int32_t)native_game_image.display_value_bcd) >= 0x360) native_game_image.display_value_bcd = 0;
        draw_three_digits((const GameWord *)(LAYOUT_HEADING_TICK + (int32_t)offset), 0x858u);
    }
    native_game_image.display_value_bcd = bcd;
    offset = initial_offset;
    for (;;) {
        if (((int32_t)native_game_image.display_value_bcd) <= 0) native_game_image.display_value_bcd = 0x360;
        offset = (int16_t)(offset - 0xA0);
        if (offset < -0xB0) break;
        adjust_tape_bcd(0);
        draw_three_digits((const GameWord *)(LAYOUT_HEADING_TICK + (int32_t)offset), 0x858u);
    }
    draw_tick_row((int16_t)(0x3D + native_game_image.redraw_state_word));
}

void draw_postflight_tape(void) {
    ControlRecord *record = viewed_control_record();
    int32_t altitude;

    native_game_image.current_colour = 13;
    if (native_game_image.fixed_readouts) {
        altitude = native_game_image.fixed_altitude;
        if (altitude > 99999) altitude = 99999;
    } else {
        altitude = (record->position[1] >> 10) * 5;
    }
    if (record->object_type != 0x10) {
        native_game_image.display_value = (uint32_t)altitude;
        pack_display_value();
        draw_bcd_in_view(text_layout(((uint8_t *)native_game_image.layout_altitude_value)), 0xD38u, 0x18, 6, 0);
        {
            Text label = text_line(2, ALTITUDE_LABEL, text_layout(((uint8_t *)native_game_image.layout_altitude_label)), 0xE52u, 0x1A);
            draw_text_in_view(&label);
        }
    } else {
        draw_altitude_tape(altitude);
    }
    draw_speed_tape(record);
    draw_heading_tape(record);
}

static int16_t matrix_dot(int16_t x, int16_t y, int16_t z, MatrixRow *matrix) {
    uint32_t sum = (uint32_t)((int32_t)x * matrix->x);
    sum += (uint32_t)((int32_t)y * matrix->y);
    sum += (uint32_t)((int32_t)z * matrix->z);
    return (int16_t)((int32_t)sum >> 8);
}

void transform_postflight_record(void) {
    ControlRecord *record = viewed_control_record();
    int16_t x, y, z;
    int32_t current[3];

    x = (int16_t)((int32_t)(((uint32_t)native_game_image.postflight_vector_previous.l[0]) - record->position[0]) >> 8);
    y = (int16_t)((int32_t)(((uint32_t)native_game_image.postflight_vector_previous.l[1]) - ((uint32_t)record->position[1])) >> 8);
    z = (int16_t)((int32_t)(native_game_image.postflight_vector_previous.l[2] - record->position[2]) >> 8);
    {
        int16_t px = matrix_dot(x, y, z, ((MatrixRow *)&native_game_image.view_angle_matrix)), py = matrix_dot(x, y, z, ((MatrixRow *)native_game_image.view_angle_matrix.m[1]));
        int16_t depth = matrix_dot(x, y, z, ((MatrixRow *)native_game_image.view_angle_matrix.m[2]));
        if (project_view_point(px, py, depth)) {
            native_game_image.postflight_mark = native_game_image.projected_pair;
        } else {
            /* The projector's leftovers: x 0, y as given or, when only the
             * row limit rejected it, the screen row. */
            int16_t row = py;
            if (px < depth && py < depth && (int16_t)-px < depth && (int16_t)-py < depth && depth > 0) {
                row = (int16_t)((int32_t)py * 90 / depth + 90);
                if (row < 0) row = 0;
                else if (row >= 180) row = 179;
                row = (int16_t)(180 - row);
            }
            native_game_image.postflight_mark.x = 0;
            native_game_image.postflight_mark.y = (uint16_t)row;
        }
    }

    current[0] = ((int32_t)0x600 * ((int16_t)record->inverse.m[0][1]) + (int32_t)0x4000 * record->inverse.m[0][2]) >> 6;
    current[1] = ((int32_t)0x600 * ((int16_t)record->inverse.m[1][1]) + (int32_t)0x4000 * record->inverse.m[1][2]) >> 6;
    current[2] = ((int32_t)0x600 * ((int16_t)record->inverse.m[2][1]) + (int32_t)0x4000 * record->inverse.m[2][2]) >> 6;
    current[0] = (int32_t)((uint32_t)current[0] + record->position[0]);
    current[1] = (int32_t)((uint32_t)current[1] + ((uint32_t)record->position[1]));
    current[2] = (int32_t)((uint32_t)current[2] + record->position[2]);
    native_game_image.postflight_vector_previous.l[0] = ((uint32_t)native_game_image.postflight_vector_current.l[0]);
    native_game_image.postflight_vector_previous.l[1] = ((uint32_t)native_game_image.postflight_vector_current.l[1]);
    native_game_image.postflight_vector_previous.l[2] = native_game_image.postflight_vector_current.l[2];
    native_game_image.postflight_vector_current.l[0] = (uint32_t)current[0];
    native_game_image.postflight_vector_current.l[1] = (uint32_t)current[1];
    native_game_image.postflight_vector_current.l[2] = (uint32_t)current[2];
}

void draw_postflight_variant(void) {
    ControlRecord *record;
    int16_t x, y;

    if (((int16_t)native_game_image.zoom_scale) != 0x80) return;
    record = viewed_control_record();
    if ((record->weapon_state & 0xF0) != 0x10) {
        if (native_game_image.selected_record < 0) goto transform;
        if (native_game_image.selection_marker.x <= 0) {native_game_image.postflight_mark.x = 0x9F; native_game_image.postflight_mark.y = 0x5B;}
        goto display;
    }

    if (native_game_image.selection_marker.x > 0
        && word_abs((int16_t)(native_game_image.selection_marker.x - native_game_image.postflight_mark.x)) <= 8
        && word_abs((int16_t)(((int16_t)native_game_image.selection_marker.y) - native_game_image.postflight_mark.y)) <= 8
        && record->range <= 0x900) {
        if (!native_game_image.shoot_cue) {
            if (native_game_image.selected_record < 0) goto clear_cue;
            native_game_image.event_bits = native_game_image.event_bits | 4;
            native_game_image.shoot_cue = 1;
        }
        draw_shoot_cue();
        goto dot;
    }
clear_cue:
    if (native_game_image.shoot_cue) {
        native_game_image.shoot_cue = 0;
        native_game_image.event_bits = native_game_image.event_bits | 8;
    }
dot:
    x = native_game_image.postflight_mark.x;
    y = native_game_image.postflight_mark.y;
    if (x > 0) plot_pixel_in_view(x, y);
display:
    x = native_game_image.postflight_mark.x;
    y = native_game_image.postflight_mark.y;
    if (x <= 0) goto transform;
    y = (int16_t)(y + native_game_image.redraw_state_word);
    native_game_image.current_colour = 10;
    plot_ring(x, y, 0x50, RANGE_RING);
    if (native_game_image.selected_record < 0) goto transform;
    native_game_image.current_colour = 13;
    plot_ring_point(x, y, (int16_t)(((uint32_t)((uint16_t)record->range) * 0x4Cu) / 0x8CA0u), RANGE_POINT);
    if (record->range > 0x7F00) goto transform;
    if (native_game_image.post_input_event) {
        draw_signed_readout(native_game_image.range_rate);
    } else if (!(record->state & 1) || !native_simulation_source_due()) {
        draw_signed_readout(native_game_image.range_rate);
    } else {
        /* C33B38's closing-speed thresholds are in range per original
         * quantum, not per fine frame. Sample the live range at the original
         * elapsed cadence; keep the readout/cue units without dividing or
         * running another model. Projection and seeker movement remain fine. */
        int16_t range = record->range;
        record->state = (uint8_t)(record->state & ~1u);
        int16_t rate = (int16_t)(range - native_game_image.postflight_range_last);
        rate=native_simulation_range_rate(((uint8_t *)&native_game_image.postflight_range_last),rate);
        native_game_image.range_rate = rate;
        native_game_image.postflight_range_last = range;
        draw_signed_readout(rate);
    }
transform:
    if (!native_game_image.post_input_event) transform_postflight_record();
}

void draw_postflight_hud(void) {
    native_game_image.line_style = 0xFFFFFu;
    if (native_game_image.context_select) {
        native_game_image.shoot_cue = 0;
        return;
    }
    draw_view_marker();
    draw_hud_marks();
    draw_target_box();
    update_missile_cue();
    draw_weapon_readout();
    if (!native_game_image.post_input_expired) return;
    draw_load_readout();
    draw_postflight_tape();
    draw_postflight_variant();
}
