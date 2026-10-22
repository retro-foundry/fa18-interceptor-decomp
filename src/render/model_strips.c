#include "render/model_strips.h"
#include "game/game_image.h"
#include "game/globals.h"
#include "game/records.h"
#include "game/shapes.h"
#include "game/game_vars.h"

enum { STRIP_POINTS=0xC4AD90u };
static int16_t next_word(const uint8_t **input) {
    int16_t value=*(const GameWord *)*input; *input+=2; return value;
}
static int16_t vertex_shift(int16_t value,int shift) {
    unsigned bits=(unsigned)shift&63u;
    return bits>=16?(value<0?-1:0):(int16_t)(value>>bits);
}
static void transform_point(const uint8_t **input,LongTable *target,const int16_t origin[3],int shift) {
    int16_t point[3];
    for(int k=0;k<3;++k)
        point[k]=(int16_t)(vertex_shift(next_word(input),shift)+origin[k]);
    for(int row=0;row<3;++row) {
        uint32_t sum=0;
        for(int k=0;k<3;++k)
            sum+=(uint32_t)((int32_t)point[k]*native_game_image.view_angle_matrix.value.m[row][k]);
        target->l[row] = sum;
    }
}
static void store_point(uint8_t *output,const LongTable *point) {
    for(int k=0;k<3;++k) ((WordTable *)output)->w[k] = (int16_t)((int32_t)point->l[k]>>8);
}
static int32_t divide_step(int32_t delta,int16_t divisions) {
    int32_t quotient=delta/divisions;
    /* DIVS overflow leaves the dividend intact; the following EXT.L uses
     * its low word in that case. A positive division count cannot be zero. */
    if(quotient<-32768 || quotient>32767) return (int16_t)delta;
    return quotient;
}
void transform_model_strips(const uint8_t *input,uint8_t *output,const int16_t origin[3],int shift) {
    for(;;) {
        int16_t segments=next_word(&input),stride=12;
        uint8_t *next_lane=output;
        LongTable *const points=((LongTable *)&native_game_image.page.c4.vars.strip_points);
        if(segments<0) return;
        transform_point(&input,points,origin,shift);
        store_point(output,points); output+=12;
        for(;;) {
            do {
                transform_point(&input,(LongTable *)((uint8_t *)points+12),origin,shift);
                int16_t divisions=next_word(&input);
                if(divisions>1) {
                    int32_t position[3],step[3];
                    for(int k=0;k<3;++k) {
                        position[k]=((int32_t)native_game_image.page.c4.vars.strip_points[k])>>4;
                        int32_t end=((int32_t)native_game_image.page.c4.vars.strip_points_0c[k])>>4;
                        step[k]=divide_step((int32_t)((uint32_t)end-(uint32_t)position[k]),divisions);
                    }
                    for(int i=1;i<divisions;++i) {
                        for(int k=0;k<3;++k) {
                            position[k]=(int32_t)((uint32_t)position[k]+(uint32_t)step[k]);
                            ((WordTable *)output)->w[k] = (int16_t)(position[k]>>4);
                        }
                        output+=stride;
                    }
                }
                for(int k=0;k<3;++k) native_game_image.page.c4.vars.strip_points[k] = (*(uint32_t *)((uint8_t *)&native_game_image.page.c4.vars.strip_points_0c + 4*k));
                store_point(output,points);
                output+=stride;
                segments=(int16_t)(segments-1);
            } while(segments>0);
            if(stride<0) break;
            stride=-12; next_lane=output;
            uint16_t reverse=(uint16_t)next_word(&input);
            if(!reverse) break;
            output-=reverse&0x8000u?6u:18u;
            segments=(int16_t)(reverse&0x7fffu);
        }
        if(*(const GameWord *)input<=0) return;
        output=next_lane;
    }
}
