/* Display-record candidate preparation and pair selection ($C0D74A/$C0D752). */
#include "render/display_records.h"

#include "render/clip.h"
#include "game/globals.h"
#include "game/memory.h"
#include "render/atmosphere.h"
#include "math/view_matrix32.h"

static int16_t rounded_product(int16_t x, int16_t y, int16_t z, gaddr row) {
    uint32_t sum = (uint32_t)((int32_t)x * rd_s16(row));
    sum += (uint32_t)((int32_t)y * rd_s16(row + 2));
    sum += (uint32_t)((int32_t)z * rd_s16(row + 4));
    return (int16_t)((int32_t)sum >> 8) + (int16_t)((sum & 0x80u) != 0);
}

static void prepare_candidates(gaddr matrix) {
    int16_t y = (int16_t)(rd_s16(POSITION_BIAS) >> 2);
    int i, row;
    for (i = 0; i < 4; ++i) {
        gaddr input = DISPLAY_CANDIDATE_INPUTS + (gaddr)(i * 4);
        gaddr out = CORNER_RECORDS + (gaddr)(i * 0x20);
        int16_t x = rd_s16(input), z = rd_s16(input + 2);
        for (row = 0; row < 3; ++row)
            wr_s16(out + (gaddr)(row * 2),
                   rounded_product(x, y, z, matrix + (gaddr)(row * 6)));
    }
    for (i = 0; i < 4; ++i) wr_u32(CROSSING_COUNTS + (gaddr)(i * 4), 0);
}

static void output_pair(gaddr *at, int16_t x, int16_t y) {
    wr_s16(*at, x);
    wr_s16(*at + 2, y);
    *at += 4;
}

static void relative_pairs(gaddr *at, int16_t first, int16_t second) {
    gaddr a = CORNER_SCREEN + (gaddr)(int32_t)(int16_t)(first * 8);
    gaddr b = CORNER_SCREEN + (gaddr)(int32_t)(int16_t)(second * 8);
    output_pair(at, (int16_t)(319 - rd_s16(a)), (int16_t)(179 - rd_s16(a + 2)));
    output_pair(at, (int16_t)(319 - rd_s16(b)), (int16_t)(179 - rd_s16(b + 2)));
}

static int finish_selection(int accepted) {
    if(accepted) {
        wr_u16(DISPLAY_SELECTION_WORD_A,1);
        wr_u16(DISPLAY_SELECTION_WORD_B,1);
        wr_u32(DISPLAY_SELECTION_LONG,0);
    }
    wr_u8(DISPLAY_SELECTION_FLAG,(uint8_t)accepted);
    return !accepted;
}
static int full_selection(int sky) {
    gaddr at=CORNER_RECORDS+2;
    wr_u16(CORNER_RECORDS,4);
    output_pair(&at,0,0); output_pair(&at,319,0);
    output_pair(&at,319,179); output_pair(&at,0,179);
    return finish_selection(sky);
}
int prepare_full_display_selection(void) {
    return full_selection(rd_s16(rd_u8(CONTEXT_SELECT)?VIEW_PAN:DISPLAY_MODE_ZERO_THRESHOLD)>0x3840);
}

/* Inverse-matrix row for world Y, without dividing. Side tiles shear view X;
 * pitch alone cannot say which half-space their forward ray belongs to. */
static void sky_normal(gaddr matrix,NativeAtmosphereValue normal[3]) {
#ifdef FA18_AMIGA
    int16_t m[9];for(unsigned i=0;i<9;++i) m[i]=rd_s16(matrix+2*i);
    native_view_normal32(m,normal);
#else
    int64_t m[9];
    for(unsigned i=0;i<9;++i) m[i]=rd_s16(matrix+2*i);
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
    uint16_t flags = rd_u16(STATUS_CA);
    int branch, i;
    gaddr at;

    for (i = 0; i < 8; ++i) s[i] = rd_s16(CROSSING_COUNTS + (gaddr)(2 * i));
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
    wr_u16(CORNER_RECORDS, (uint16_t)((branch == 1 || branch == 5) ? 4 : 5));
    relative_pairs(&at, first, second);
    switch (branch) {
    case 1:
        output_pair(&at, 319, 179);
        output_pair(&at, 0, 179);
        if (rd_u8(CONTEXT_SELECT) || !(flags & 2u)) {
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
            wr_u16(CORNER_RECORDS, 3);
            at = CORNER_RECORDS + 10;
            output_pair(&at, 0, 0);
        }
        break;
    case 3:
        output_pair(&at, 319, 179);
        output_pair(&at, 319, 0);
        output_pair(&at, 0, 0);
        if (flags & 2u) {
            wr_u16(CORNER_RECORDS, 3);
            at = CORNER_RECORDS + 10;
            output_pair(&at, 0, 179);
        }
        break;
    case 4:
        output_pair(&at, 319, 179);
        output_pair(&at, 0, 179);
        output_pair(&at, 0, 0);
        if (!(flags & 2u)) {
            wr_u16(CORNER_RECORDS, 3);
            at = CORNER_RECORDS + 10;
            output_pair(&at, 319, 0);
        }
        break;
    case 5:
        output_pair(&at, 0, 179);
        output_pair(&at, 0, 0);
        if (rd_s16(DISPLAY_SELECTION_THRESHOLD) < 0x3840) {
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
            wr_u16(CORNER_RECORDS, 3);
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
