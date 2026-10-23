#include "render/widescreen.h"
#include "game/globals.h"
#include "game/shapes.h"
#include "game/game_image.h"
#include <string.h>

#ifndef FA18_AMIGA
unsigned native_widescreen_width(unsigned n,unsigned d) {
    if(!n || !d || (uint64_t)n*256<(uint64_t)d*320 || (uint64_t)n>4u*(uint64_t)d) return 0;
    /* Even width keeps the original centre exactly on the same pixel pair. */
    return (unsigned)(((uint64_t)256*n+d)/(2u*(uint64_t)d))*2;
}
#endif
void native_widescreen_shift_view(int offset) {
    native_widescreen_shift_view_2d(offset,0);
}
void native_widescreen_shift_view_2d(int x,int y) {
    /* Mirrored projection is 159 - 160*x/z. A tile whose centre is
     * offset pixels to the right sees x' = x + offset*z/160. Integer
     * coefficients preserve zoom, eye position, Y and depth. */
    GameWord *const matrices[]={((GameWord *)&native_game_image.page.c4.vars.view_angle_matrix),((GameWord *)&native_game_image.display_candidate_matrix_wide.value),((GameWord *)&native_game_image.camera_matrix.value)};
    for(unsigned m=0;m<3;++m) for(unsigned k=0;k<3;++k) {
        GameWord *const matrix=matrices[m];
        matrix[k]=(int16_t)(matrix[k]+x/160*matrix[6+k]);
        /* C2EC90/C246A0 mirror Y with a 90-pixel focal length. */
        matrix[3+k]=(int16_t)(matrix[3+k]+y/90*matrix[6+k]);
    }
}
