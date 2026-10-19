#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "render/widescreen.h"
#include "render/extended.h"
#include "render/display.h"
#include "render/projection.h"
#include "render/view_transform.h"
#include "render/display_records.h"
#include "game/globals.h"
#include "platform/sdl_memory.h"
#include "platform/runtime_memory.h"
#include "game/records.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include "game/game_image.h"

static void identity(void) {
    const gaddr matrices[]={VIEW_ANGLE_MATRIX,DISPLAY_CANDIDATE_MATRIX_WIDE,CAMERA_MATRIX};
    for(unsigned m=0;m<3;++m) for(unsigned k=0;k<9;++k)
        wr_s16(GAME_ADDR(Shape_w0, matrices[m], w0) + 2*k, k%4==0?256:0);
}
static void banked_background(void) {
    /* Original C0D720 ground-plane corners. A 90-degree bank puts sky to
     * the left and ground to the right, despite an unchanged pitch word. */
    static const int16_t corners[]={10240,-9216,-11008,-9728,-10240,9216,9728,11008};
    for(unsigned i=0;i<8;++i) wr_s16(GAME_ADDR(Vars_C0, Vars_C0_base, display_candidate_inputs) + 2*i, corners[i]);
    native_game_image.page.c4.vars.u5A66.position_bias = -32768;
    native_game_image.page.c4.vars.context_select = 0;native_game_image.page.c4.vars.status_ca = 2;
    native_game_image.page.c4.vars.u5A88.s5A88.display_mode_zero_threshold = 0;native_game_image.page.c4.vars.u5A90.s5A90.display_selection_threshold = 0;
    for(int roll=-1;roll<=1;roll+=2) for(int offset=-640;offset<=640;offset+=320) {
        if(!offset) continue;
        identity();
        for(unsigned i=0;i<9;++i) wr_s16(GAME_ADDR(Matrix3, VIEW_ANGLE_MATRIX, m00) + 2*i, 0);
        GAME_REF(Matrix3, VIEW_ANGLE_MATRIX)->m01 = (int16_t)(roll*168);
        GAME_REF(Matrix3, VIEW_ANGLE_MATRIX)->m10 = (int16_t)(-roll*252);
        GAME_REF(Matrix3, VIEW_ANGLE_MATRIX)->m22 = 128;
        native_widescreen_shift_view(offset);
        assert(prepare_display_records_tile(0)==(roll*offset>0));
        assert(native_game_image.page.c4.vars.display_selection_flag==(roll*offset<0));
    }
}
static void bounded_decode(NativeFrontend *game) {
    uint8_t full[320*256];
    for(unsigned p=0;p<4;++p) {
        const gaddr plane=0xc60000u+p*0x2000u;
        wr_u32(GAME_ADDR(Vars_C4, Vars_C4_base, page0_plane_table) + 4*p, plane);
        for(unsigned y=0;y<200;++y) for(unsigned x=0;x<40;++x)
            wr_u8(GAME_ADDR(Shape_b0, plane, b0) + y*40 + x, (uint8_t)(y+3*x+17*p));
    }
    native_display_read_pixels(game);memcpy(full,game->indices,sizeof full);
    for(unsigned y=0;y<256;++y) for(unsigned x=0;x<320;++x) {
        unsigned expected=0;
        if(y<200) for(unsigned p=0;p<4;++p)
            expected|=(((uint8_t)(y+3*(x/8)+17*p)>>(7-(x&7)))&1u)<<(3-p);
        assert(full[y*320+x]==expected);
    }
    const NativePixelRegion regions[]={{13,34,90,57},{0,199,320,57},{319,179,1,1}};
    for(unsigned i=0;i<sizeof regions/sizeof *regions;++i) {
        const NativePixelRegion *r=&regions[i];
        memset(game->indices,0xcc,sizeof game->indices);
        native_display_read_region(game,r);
        for(unsigned y=0;y<256;++y) for(unsigned x=0;x<320;++x)
            assert(game->indices[y*320+x]==(x>=r->x && x<r->x+r->width &&
                y>=r->y && y<r->y+r->height?full[y*320+x]:0xcc));
    }
}
int main(void) {
    assert(amiga_sdl_memory_install());
    NativeFrontend *game=calloc(1,sizeof *game);
    NativeWidescreen *wide=calloc(1,sizeof *wide);assert(game && wide);
    native_storage_bind(&game->storage);native_game_image.page.c4.vars.line_last_row = 179;
    SDL_SetMainReady();assert(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_EVENTS));
    SDL_Window *window=SDL_CreateWindow("widescreen allocation check",960,768,SDL_WINDOW_HIDDEN|SDL_WINDOW_RESIZABLE);assert(window);
    SDL_Renderer *renderer=SDL_CreateRenderer(window,SDL_SOFTWARE_RENDERER);assert(renderer);
    SDL_Texture *texture=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,NATIVE_WIDE_MAX_WIDTH,256);assert(texture);
    assert(SDL_UpdateTexture(texture,NULL,wide->pixels,NATIVE_WIDE_MAX_WIDTH*4));
    assert(SDL_RenderTexture(renderer,texture,NULL,NULL));assert(SDL_FlushRenderer(renderer));SDL_PollEvent(NULL);
    amiga_runtime_memory_lock(1);
    bounded_decode(game);
    assert(native_extended_width(16,9,10,11)==500);
    assert(native_extended_width(32,9,10,11)==1002);
    assert(native_extended_width(4,1,10,11)==1126);
    assert(!native_extended_width(16,9,0,11));
    banked_background();
    for(int y=-90;y<=90;y+=90) for(int x=-320;x<=320;x+=320) {
        identity();native_widescreen_shift_view_2d(x,y);
        const int16_t point[]={(int16_t)(-x/160*256+64),(int16_t)(-y/90*256+64),256};
        int32_t view[3];rotate_by_view_matrix(point,view);
        assert(view[0]==64 && view[1]==64 && view[2]==256);
        assert(project_view_point((int16_t)view[0],(int16_t)view[1],(int16_t)view[2]));
        assert(abs(GAME_REF(ScreenPair, PROJECTED_PAIR)->u00.s00.x+x-(159-160*point[0]/point[2]))<=1);
        assert(abs(GAME_REF(ScreenPair, PROJECTED_PAIR)->u00.s00.y+y-(90-90*point[1]/point[2]))<=1);
    }
    for(int offset=-640;offset<=640;offset+=320) {
        identity();native_widescreen_shift_view(offset);
        for(int local=-200;local<=200;local+=50) {
            const int16_t point[]={ (int16_t)(-offset/160*256+local),64,256 };
            int32_t view[3];rotate_by_view_matrix(point,view);
            assert(view[0]==local && view[1]==64 && view[2]==256);
            assert(project_view_point((int16_t)view[0],(int16_t)view[1],(int16_t)view[2]));
            /* A point outside the original centre frustum is genuinely drawn
             * in the added view. Same focal length and common image plane. */
            /* Source DIVS truncates toward zero. Moving the sign boundary
             * between tiles can change quantization by one original pixel. */
            assert(abs(GAME_REF(ScreenPair, PROJECTED_PAIR)->u00.s00.x+offset-(159-160*point[0]/point[2]))<=1);
            assert(GAME_REF(ScreenPair, PROJECTED_PAIR)->u00.s00.y==68);
        }
    }
    static const unsigned ratios[][2]={{16,10},{16,9},{21,9},{43,18},{64,27},{32,10},{32,9},{4,1},{5,4}};
    for(unsigned pass=0;pass<3;++pass) for(unsigned i=0;i<sizeof ratios/sizeof *ratios;++i) {
        const unsigned width=native_widescreen_width(ratios[i][0],ratios[i][1]);assert(width>=320 && width<=1024);
        SDL_SetWindowSize(window,(int)width*2,512);
        int actual_w,actual_h;assert(SDL_GetRenderOutputSize(renderer,&actual_w,&actual_h));
        assert(native_widescreen_width((unsigned)actual_w,(unsigned)actual_h)==width);
        native_widescreen_draw(wide,NULL,game,game,0,width);
        assert(!wide->tiles);
        const SDL_Rect source={0,0,(int)width,256};
        const SDL_FRect source_f={0,0,(float)width,256};
        assert(SDL_SetRenderLogicalPresentation(renderer,(int)width,256,SDL_LOGICAL_PRESENTATION_LETTERBOX));
        assert(SDL_UpdateTexture(texture,&source,wide->pixels,(int)width*4));
        assert(SDL_RenderClear(renderer));assert(SDL_RenderTexture(renderer,texture,&source_f,NULL));SDL_RenderPresent(renderer);
        SDL_Event event;while(SDL_PollEvent(&event)) {}
        assert(!amiga_runtime_memory_violations() && !amiga_sdl_memory_stats().failures);
        /* The host changes pixel shape without altering the source raster.
         * Check the actual SDL viewport, with the bitmap using the full height. */
        const unsigned full_width=native_extended_width(ratios[i][0],ratios[i][1],10,11);
        SDL_SetWindowSize(window,(int)full_width*2,256*11/5);
        assert(SDL_SetRenderLogicalPresentation(renderer,(int)full_width*10,256*11,SDL_LOGICAL_PRESENTATION_LETTERBOX));
        int logical_w,logical_h;SDL_GetRenderLogicalPresentation(renderer,&logical_w,&logical_h,NULL);
        assert(logical_w==(int)full_width*10 && logical_h==256*11);
        SDL_FRect presented;assert(SDL_GetRenderLogicalPresentationRect(renderer,&presented));
        assert(abs((int)(presented.h+0.5f)-256*11/5)<=1);
        const SDL_Rect full={0,0,(int)full_width,256};
        const SDL_FRect full_f={0,0,(float)full_width,256};
        assert(SDL_UpdateTexture(texture,&full,wide->pixels,(int)full_width*4));
        assert(SDL_RenderTexture(renderer,texture,&full_f,NULL));SDL_RenderPresent(renderer);
        assert(!amiga_runtime_memory_violations() && !amiga_sdl_memory_stats().failures);
    }
    amiga_runtime_memory_lock(0);
    SDL_DestroyTexture(texture);SDL_DestroyRenderer(renderer);SDL_DestroyWindow(window);SDL_Quit();
    free(wide);free(game);
    puts("Off-axis rays retain focal length/depth; both bank directions classify side sky/ground correctly; all aspect resizes use startup buffers, zero heap violations");
    return 0;
}
