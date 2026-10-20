/* Display-record candidate preparation and pair selection ($C0D74A/$C0D752). */
#include "render/display_records.h"

#include "render/clip.h"
#include "game/globals.h"
#include "game/memory.h"
#include "render/atmosphere.h"
#include "math/view_matrix32.h"
#include "game/records.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include "game/game_image.h"
#include "game/stream.h"

static int16_t rounded_product(int16_t x, int16_t y, int16_t z, MatrixRow *row) {
    uint32_t sum = (uint32_t)((int32_t)x * row->x);
    sum += (uint32_t)((int32_t)y * row->y);
    sum += (uint32_t)((int32_t)z * row->z);
    return (int16_t)((int32_t)sum >> 8) + (int16_t)((sum & 0x80u) != 0);
}

static void prepare_candidates(gaddr matrix) {
    int16_t y = (int16_t)(native_game_image.page.c4.vars.u5A66.position_bias_word >> 2);
    int i, row;
    for (i = 0; i < 4; ++i) {
        Shape_w0_w2 *input = (((Shape_w0_w2 *)(GAME_IMAGE_AT(DISPLAY_CANDIDATE_INPUTS) + ((i * 4)))));
        gaddr out = CORNER_RECORDS + (gaddr)(i * 0x20);
        Shape_w0_w2 *input_ref = input;
        int16_t x = input_ref->w0, z = input_ref->w2;
        for (row = 0; row < 3; ++row)
            wr_s16(GAME_ADDR(Shape_w0, out, w0) + (gaddr)(row * 2), rounded_product(x, y, z, GAME_PTR(MatrixRow, matrix + (gaddr)(row * 6))));
    }
    for (i = 0; i < 4; ++i) wr_u32(GAME_ADDR(Vars_C4, Vars_C4_base, uE854.crossing_counts) + (gaddr)(i * 4), 0);
}

static void output_pair(gaddr *at, int16_t x, int16_t y) {
    const gaddr at_ref_addr = *at;
stream_store_word(at_ref_addr, (uint16_t)(x));
    stream_store_word((at_ref_addr) + 2u, (uint16_t)(y));
    *at += 4;
}

static void relative_pairs(gaddr *at, int16_t first, int16_t second) {
    uint8_t *a = (GAME_IMAGE_AT(CORNER_SCREEN) + (int32_t)(int16_t)(first * 8));
    uint8_t *b = (GAME_IMAGE_AT(CORNER_SCREEN) + (int32_t)(int16_t)(second * 8));
    output_pair(at, (int16_t)(319 - ((Shape_w0_w2 *)a)->w0), (int16_t)(179 - ((Shape_w0_w2 *)a)->w2));
    output_pair(at, (int16_t)(319 - ((Shape_w0_w2 *)b)->w0), (int16_t)(179 - ((Shape_w0_w2 *)b)->w2));
}

static int finish_selection(int accepted) {
    if(accepted) {
        native_game_image.page.c4.vars.u56E6.s56E6.u56E6.line_style_word = 1;
        native_game_image.page.c4.vars.u56E6.s56E6.u56E8.line_colour = 1;
        native_game_image.page.c4.vars.u56EA.poly_complement = 0;
    }
    native_game_image.page.c4.vars.display_selection_flag = (uint8_t)accepted;
    return !accepted;
}
static int full_selection(int sky) {
    gaddr at=CORNER_RECORDS+2;
    native_game_image.page.c4.vars.uB390.sB390.poly_vertices_word = 4;
    output_pair(&at,0,0); output_pair(&at,319,0);
    output_pair(&at,319,179); output_pair(&at,0,179);
    return finish_selection(sky);
}
int prepare_full_display_selection(void) {
    return full_selection(((native_game_image.page.c4.vars.context_select) ? ((int16_t)native_game_image.page.c4.vars.view_pan) : ((int16_t)native_game_image.page.c4.vars.u5A88.s5A88.display_mode_zero_threshold))>0x3840);
}

/* Inverse-matrix row for world Y, without dividing. Side tiles shear view X;
 * pitch alone cannot say which half-space their forward ray belongs to. */
static void sky_normal(gaddr matrix,NativeAtmosphereValue normal[3]) {
#ifdef FA18_AMIGA
    int16_t m[9];for(unsigned i=0;i<9;++i) m[i]=rd_s16(GAME_ADDR(Shape_w0, matrix, w0) + 2*i);
    native_view_normal32(m,normal);
#else
    int64_t m[9];
    for(unsigned i=0;i<9;++i) m[i]=rd_s16(GAME_ADDR(Shape_w0, matrix, w0) + 2*i);
    normal[0]=m[5]*m[6]-m[3]*m[8];
    normal[1]=m[0]*m[8]-m[2]*m[6];
    normal[2]=m[2]*m[3]-m[0]*m[5];
    const int64_t determinant=m[0]*(m[4]*m[8]-m[5]*m[7])-
        m[1]*(m[3]*m[8]-m[5]*m[6])+m[2]*(m[3]*m[7]-m[4]*m[6]);
    if(determinant<0) for(unsigned i=0;i<3;++i) normal[i]=-normal[i];
#endif
}

static int select_pairs(gaddr matrix) {
    int16_t s[8], first = 0, second = 0;
    uint16_t flags = native_game_image.page.c4.vars.status_ca;
    int branch, i;
    gaddr at;

    for (i = 0; i < 8; ++i) s[i] = rd_s16(GAME_ADDR(Vars_C4, Vars_C4_base, uE854.crossing_counts_word) + (gaddr)(2 * i));
    if (s[1]) {
        if (s[3]) { first = s[5]; second = s[7]; branch = 1; }
        else if (s[0]) { first = s[5]; second = s[4]; branch = 2; }
        else if (s[2]) { first = s[5]; second = s[6]; branch = 3; }
        else goto reject;
    } else if (s[0]) {
        if (s[3]) { first = s[4]; second = s[7]; branch = 4; }
        else if (s[2]) { first = s[4]; second = s[6]; branch = 5; }
        else goto reject;
    } else if (s[2]) {
        if (s[3]) { first = s[6]; second = s[7]; branch = 6; }
        else goto reject;
    } else branch = 7;

    if(branch==7) {
        if(!matrix) return prepare_full_display_selection();
        NativeAtmosphereValue normal[3];sky_normal(matrix,normal);
        return full_selection(normal[2]>0);
    }
    at = CORNER_RECORDS + 2;
    native_game_image.page.c4.vars.uB390.sB390.poly_vertices_word = (uint16_t)((branch == 1 || branch == 5) ? 4 : 5);
    relative_pairs(&at, first, second);
    switch (branch) {
    case 1:
        output_pair(&at, 319, 179);
        output_pair(&at, 0, 179);
        if (native_game_image.page.c4.vars.context_select || !(flags & 2u)) {
            at = CORNER_RECORDS + 10;
            output_pair(&at, 319, 0);
            output_pair(&at, 0, 0);
        }
        break;
    case 2:
        output_pair(&at, 319, 0);
        output_pair(&at, 319, 179);
        output_pair(&at, 0, 179);
        if (!(flags & 2u)) {
            native_game_image.page.c4.vars.uB390.sB390.poly_vertices_word = 3;
            at = CORNER_RECORDS + 10;
            output_pair(&at, 0, 0);
        }
        break;
    case 3:
        output_pair(&at, 319, 179);
        output_pair(&at, 319, 0);
        output_pair(&at, 0, 0);
        if (flags & 2u) {
            native_game_image.page.c4.vars.uB390.sB390.poly_vertices_word = 3;
            at = CORNER_RECORDS + 10;
            output_pair(&at, 0, 179);
        }
        break;
    case 4:
        output_pair(&at, 319, 179);
        output_pair(&at, 0, 179);
        output_pair(&at, 0, 0);
        if (!(flags & 2u)) {
            native_game_image.page.c4.vars.uB390.sB390.poly_vertices_word = 3;
            at = CORNER_RECORDS + 10;
            output_pair(&at, 319, 0);
        }
        break;
    case 5:
        output_pair(&at, 0, 179);
        output_pair(&at, 0, 0);
        if (((int16_t)native_game_image.page.c4.vars.u5A90.s5A90.display_selection_threshold) < 0x3840) {
            at = CORNER_RECORDS + 10;
            output_pair(&at, 319, 179);
            output_pair(&at, 319, 0);
        }
        break;
    case 6:
        output_pair(&at, 319, 0);
        output_pair(&at, 0, 0);
        output_pair(&at, 0, 179);
        if (flags & 2u) {
            native_game_image.page.c4.vars.uB390.sB390.poly_vertices_word = 3;
            at = CORNER_RECORDS + 10;
            output_pair(&at, 319, 179);
        }
        break;
    }
    return finish_selection(1);
reject:
    return finish_selection(0);
}

int prepare_display_records(int wide, const DisplayRecordHooks *hooks) {
    prepare_candidates(wide ? DISPLAY_CANDIDATE_MATRIX_WIDE : DISPLAY_CANDIDATE_MATRIX);
    if (hooks && hooks->project_edges) hooks->project_edges(hooks->context);
    else project_corner_edges();
    return select_pairs(0);
}

int prepare_display_records_tile(int wide) {
    const gaddr matrix=wide?DISPLAY_CANDIDATE_MATRIX_WIDE:DISPLAY_CANDIDATE_MATRIX;
    NativeAtmosphereValue normal[3];sky_normal(matrix,normal);
    int sky=1,ground=1;
    for(int x=-1;x<=1;x+=2) for(int y=-1;y<=1;y+=2) {
        const NativeAtmosphereValue height=x*normal[0]+y*normal[1]+normal[2];
        if(height<=0) sky=0;
        if(height>=0) ground=0;
    }
    if(sky || ground) return full_selection(sky);
    prepare_candidates(matrix);
    project_corner_edges();
    return select_pairs(matrix);
}
