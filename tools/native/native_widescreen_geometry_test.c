#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
#include "render/widescreen.h"
#include "render/projection.h"
#include "render/view_transform.h"
#include "render/display_records.h"
#include "game/globals.h"
#include "platform/sdl_memory.h"
#include "platform/runtime_memory.h"
#include <SDL.h>

static void identity(void) {
    const gaddr matrices[]={VIEW_ANGLE_MATRIX,DISPLAY_CANDIDATE_MATRIX_WIDE,CAMERA_MATRIX};
    for(unsigned m=0;m<3;++m) for(unsigned k=0;k<9;++k)
        wr_s16(matrices[m]+2*k,k%4==0?256:0);
}
static void banked_background(void) {
    /* Original C0D720 ground-plane corners. A 90-degree bank puts sky to
     * the left and ground to the right, despite an unchanged pitch word. */
    static const int16_t corners[]={10240,-9216,-11008,-9728,-10240,9216,9728,11008};
    for(unsigned i=0;i<8;++i) wr_s16(DISPLAY_CANDIDATE_INPUTS+2*i,corners[i]);
    wr_s32(POSITION_BIAS,-32768);
    wr_u8(CONTEXT_SELECT,0);wr_u16(STATUS_CA,2);
    wr_u16(DISPLAY_MODE_ZERO_THRESHOLD,0);wr_u16(DISPLAY_SELECTION_THRESHOLD,0);
    for(int roll=-1;roll<=1;roll+=2) for(int offset=-640;offset<=640;offset+=320) {
        if(!offset) continue;
        identity();
        for(unsigned i=0;i<9;++i) wr_s16(VIEW_ANGLE_MATRIX+2*i,0);
        wr_s16(VIEW_ANGLE_MATRIX+2,(int16_t)(roll*168));
        wr_s16(VIEW_ANGLE_MATRIX+6,(int16_t)(-roll*252));
        wr_s16(VIEW_ANGLE_MATRIX+16,128);
        native_widescreen_shift_view(offset);
        assert(prepare_display_records_tile(0)==(roll*offset>0));
        assert(rd_u8(DISPLAY_SELECTION_FLAG)==(roll*offset<0));
    }
}
int main(void) {
    assert(amiga_sdl_memory_install());
    NativeFrontend *game=calloc(1,sizeof *game);
    NativeWidescreen *wide=calloc(1,sizeof *wide);assert(game && wide);
    native_storage_bind(&game->storage);wr_s16(LINE_LAST_ROW,179);
    SDL_SetMainReady();assert(!SDL_Init(SDL_INIT_VIDEO|SDL_INIT_EVENTS));
    SDL_Window *window=SDL_CreateWindow("widescreen allocation check",0,0,960,768,SDL_WINDOW_HIDDEN|SDL_WINDOW_RESIZABLE);assert(window);
    SDL_Renderer *renderer=SDL_CreateRenderer(window,-1,SDL_RENDERER_SOFTWARE);assert(renderer);
    SDL_Texture *texture=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,NATIVE_WIDE_MAX_WIDTH,256);assert(texture);
    assert(!SDL_UpdateTexture(texture,NULL,wide->pixels,NATIVE_WIDE_MAX_WIDTH*4));
    assert(!SDL_RenderCopy(renderer,texture,NULL,NULL));assert(!SDL_RenderFlush(renderer));SDL_PollEvent(NULL);
    amiga_runtime_memory_lock(1);
    banked_background();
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
            assert(abs(rd_s16(PROJECTED_PAIR)+offset-(159-160*point[0]/point[2]))<=1);
            assert(rd_s16(PROJECTED_PAIR+2)==68);
        }
    }
    static const unsigned ratios[][2]={{16,10},{16,9},{21,9},{43,18},{64,27},{32,10},{32,9},{4,1},{5,4}};
    for(unsigned pass=0;pass<3;++pass) for(unsigned i=0;i<sizeof ratios/sizeof *ratios;++i) {
        const unsigned width=native_widescreen_width(ratios[i][0],ratios[i][1]);assert(width>=320 && width<=1024);
        SDL_SetWindowSize(window,(int)width*2,512);
        int actual_w,actual_h;assert(!SDL_GetRendererOutputSize(renderer,&actual_w,&actual_h));
        assert(native_widescreen_width((unsigned)actual_w,(unsigned)actual_h)==width);
        native_widescreen_draw(wide,NULL,game,game,0,width);
        assert(!wide->tiles);
        const SDL_Rect source={0,0,(int)width,256};
        assert(!SDL_RenderSetLogicalSize(renderer,(int)width,256));
        assert(!SDL_UpdateTexture(texture,&source,wide->pixels,(int)width*4));
        assert(!SDL_RenderClear(renderer));assert(!SDL_RenderCopy(renderer,texture,&source,NULL));SDL_RenderPresent(renderer);
        SDL_Event event;while(SDL_PollEvent(&event)) {}
        assert(!amiga_runtime_memory_violations() && !amiga_sdl_memory_stats().failures);
    }
    amiga_runtime_memory_lock(0);
    SDL_DestroyTexture(texture);SDL_DestroyRenderer(renderer);SDL_DestroyWindow(window);SDL_Quit();
    free(wide);free(game);
    puts("Off-axis rays retain focal length/depth; both bank directions classify side sky/ground correctly; all aspect resizes use startup buffers, zero heap violations");
    return 0;
}
