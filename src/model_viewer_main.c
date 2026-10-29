/* fa18_model_viewer: draws one model descriptor of the game with its own renderer (docs/MODEL_DATA.md).
 * No scene, demo or game loop runs: the game data is loaded, the renderer's state is set up directly
 * (diagnostics/model_viewer.c) and a frame is the draw page cleared and the model drawn on it. */
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "diagnostics/model_viewer.h"
#include "game/frontend.h"
#include "game/game_image.h"
#include "render/display.h"
#include "render/render_page.h"
#include "world/scene.h"

enum {WIDTH=320,HEIGHT=256,FRAME_MS=20};

static void draw_frame(NativeFrontend *game) {
    native_storage_bind(&game->storage);
    native_model_viewer_prepare(game);
    select_draw_page();
    native_scene_draw_viewer(game);
    game->displayed_page=native_game_image.draw_page?1:0;
    native_display_read_pixels(game);
}
static uint32_t rgb(const NativeFrontend *game,unsigned i) {
    const uint16_t c=game->palette[game->indices[i]];
    return 0xff000000u|(((c>>8)&15)*17u<<16)|(((c>>4)&15)*17u<<8)|((c&15)*17u);
}
static int write_ppm(const NativeFrontend *game,const char *path) {
    FILE *file=fopen(path,"wb");
    if(!file) return 0;
    fprintf(file,"P6\n%d %d\n255\n",WIDTH,HEIGHT);
    for(unsigned i=0;i<WIDTH*HEIGHT;++i) {
        const uint32_t c=rgb(game,i);
        const uint8_t bytes[3]={(uint8_t)(c>>16),(uint8_t)(c>>8),(uint8_t)c};
        fwrite(bytes,1,3,file);
    }
    return !ferror(file) & !fclose(file);
}
/* Picture pixels for each window pixel: the picture is letterboxed into the window at 16:15 pixels. */
static float picture_per_pixel(SDL_Window *window) {
    int w=0,h=0;
    SDL_GetWindowSize(window,&w,&h);
    const float scale=fminf((float)w/(WIDTH*16),(float)h/(HEIGHT*15));
    return scale>0?1.0f/(16*scale):1.0f;
}
static int window_loop(NativeFrontend *game) {
    SDL_Window *window=NULL;SDL_Renderer *renderer=NULL;SDL_Texture *texture=NULL;
    static uint32_t pixels[WIDTH*HEIGHT];
    char title[240];
    int running=1,result=0,redraw=1;
    if(!SDL_Init(SDL_INIT_VIDEO)) goto error;
    window=SDL_CreateWindow("F/A-18 model viewer",960,720,SDL_WINDOW_RESIZABLE);
    renderer=window?SDL_CreateRenderer(window,NULL):NULL;
    texture=renderer?SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,WIDTH,HEIGHT):NULL;
    if(!texture) goto error;
    SDL_SetTextureScaleMode(texture,SDL_SCALEMODE_NEAREST);
    /* 320x256 raster on a 4:3 screen: pixel aspect 16:15. */
    SDL_SetRenderLogicalPresentation(renderer,WIDTH*16,HEIGHT*15,SDL_LOGICAL_PRESENTATION_LETTERBOX);
    while(running) {
        SDL_Event event;
        while(SDL_PollEvent(&event)) {
            if(event.type==SDL_EVENT_QUIT) running=0;
            else if(event.type==SDL_EVENT_KEY_DOWN) {
                if(event.key.key==SDLK_ESCAPE || event.key.key==SDLK_Q) running=0;
                else if(native_model_viewer_key(event.key.key,event.key.mod)) redraw=1;
            } else if(event.type==SDL_EVENT_MOUSE_MOTION) {
                if(native_model_viewer_drag(event.motion.xrel,event.motion.yrel,event.motion.state,SDL_GetModState(),picture_per_pixel(window))) redraw=1;
            } else if(event.type==SDL_EVENT_MOUSE_WHEEL) {
                if(native_model_viewer_wheel(event.wheel.y,SDL_GetModState())) redraw=1;
            }
        }
        if(redraw) {
            redraw=0;
            draw_frame(game);
            for(unsigned i=0;i<WIDTH*HEIGHT;++i) pixels[i]=rgb(game,i);
            native_model_viewer_title(title,sizeof title);SDL_SetWindowTitle(window,title);
            if(!SDL_UpdateTexture(texture,NULL,pixels,WIDTH*(int)sizeof *pixels)) goto error;
        }
        if(!SDL_RenderClear(renderer) || !SDL_RenderTexture(renderer,texture,NULL,NULL) || !SDL_RenderPresent(renderer)) goto error;
        SDL_Delay(FRAME_MS);
    }
    goto done;
error:
    fprintf(stderr,"SDL: %s\n",SDL_GetError());result=1;
done:
    SDL_DestroyTexture(texture);SDL_DestroyRenderer(renderer);SDL_DestroyWindow(window);SDL_Quit();
    return result;
}
int main(int argc,char **argv) {
    const char *adf="local/media/fa18.adf",*save_dir="saves-native",*ppm=NULL,*spec=NULL;
    char error[256];
    NativeFrontend *game;
    int result;
    for(int i=1;i<argc;++i) {
        if(i+1<argc && !strcmp(argv[i],"--adf")) adf=argv[++i];
        else if(i+1<argc && !strcmp(argv[i],"--save-dir")) save_dir=argv[++i];
        else if(i+1<argc && !strcmp(argv[i],"--ppm")) ppm=argv[++i];
        else if(argv[i][0]!='-' && !spec) spec=argv[i];
        else {
            puts("fa18_model_viewer [--adf PATH] [--save-dir PATH] [--ppm PATH (no window: write the frame and exit)] [INDEX[,DISTANCE[,SHIFT[,YAW,PITCH,ROLL[,PANX,PANY]]]]]\n"
                 "INDEX 0-133 (-1: background only), PANX,PANY in view units.\n"
                 "mouse as Blender (the left button also works): middle button orbit, +Shift pan, +Ctrl zoom, wheel zoom (Ctrl/Shift+wheel pan);\n"
                 "numpad 1/3/7 front/right/top (+Ctrl opposite), 4/6/8/2 orbit (+Ctrl pan), 9 flip, +/- zoom; [ ] or PageUp/PageDown model, , . roll, S shift, Home frame, Esc quit");
            return !strcmp(argv[i],"--help")?0:1;
        }
    }
    if(!native_model_viewer_parse(spec?spec:"0")) {fputs("Model viewer needs INDEX[,DISTANCE[,SHIFT[,YAW,PITCH,ROLL]]], index 0-133\n",stderr);return 1;}
    game=calloc(1,sizeof *game);
    if(!game || !native_frontend_open(game,adf,save_dir,error,sizeof error)) {fprintf(stderr,"%s\n",game?error:"Allocation failed");free(game);return 1;}
    if(ppm) {draw_frame(game);result=!write_ppm(game,ppm);}
    else result=window_loop(game);
    native_frontend_close(game);free(game);
    return result;
}
