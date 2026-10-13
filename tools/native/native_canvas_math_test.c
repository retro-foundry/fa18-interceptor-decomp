/* Same raster inputs compile against host-wide and actual Amiga-32 math.
 * Compare hashes externally; this does not duplicate the raster algorithm. */
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "render/canvas.h"
#include "render/widescreen.h"
#include "game/storage.h"
#include "game/globals.h"
#include "assets/sha256.h"
#include <stdio.h>
#include <string.h>
#include <assert.h>
static NativeStorage storage;
static NativeWidescreen canvas;
static void setup(void) {
    memset(canvas.indices,0,sizeof canvas.indices);memset(canvas.terrain,0,sizeof canvas.terrain);
    canvas.width=320;canvas.atmosphere.active=0;
    wr_u16(LINE_COLOUR,4);wr_u8(LINE_PLANES,15);wr_u16(POLY_COMPLEMENT,0);wr_u16(POLY_MASK_BLIT,0);
}
static void report(unsigned test) {
    char digest[65];amiga_sha256_hex(canvas.indices,sizeof canvas.indices,digest);
    printf("%u %s\n",test,digest);
}
int main(void) {
    native_storage_bind(&storage);native_canvas_bind(&canvas);
    const int16_t vertices[][9]={
        {-160,-90,256,160,-90,256,0,90,256},
        {-32768,-32768,1,32767,32767,1,16384,0,1},
        {-32768,32767,1,32767,-32768,1,-16384,0,1},
        {-300,-200,-100,300,-200,256,0,200,256},
        {-200,-100,0,200,100,1,-200,100,1},
        {-32000,-31000,2,32000,-31000,3,0,31000,1},
        {-1,-1,-32768,32767,1,1,1,-32768,32767}};
    unsigned test=0;
    for(unsigned i=0;i<sizeof vertices/sizeof *vertices;++i) for(unsigned subpixel=0;subpixel<2;++subpixel) {
        setup();wr_u16(CLIP_INPUT,0);wr_u16(CLIP_INPUT+2,3);
        for(unsigned k=0;k<9;++k) wr_u16(CLIP_INPUT+4+2*k,(uint16_t)vertices[i][k]);
        if(subpixel) native_canvas_terrain_input(&canvas,canvas.indices);
        else native_canvas_input(&canvas,canvas.indices);
        report(test++);
    }
    const int32_t lines[][4]={{-5242720,-2949030,5242720,2949030},
        {-5242720,89,5242720,91},{159,-2949030,160,2949030},{-300,500,600,-200},
        {-32768,-32768,32767,32767},{320,201,-1,-1},{0,89,319,89}};
    for(unsigned i=0;i<sizeof lines/sizeof *lines;++i) {
        setup();native_canvas_line(lines[i][0],lines[i][1],lines[i][2],lines[i][3]);report(test++);
    }
    const int16_t views[][9]={{256,0,0,0,256,0,0,0,256},
        {180,0,180,0,256,0,-180,0,180},{256,0,0,0,180,-180,0,180,180},
        {1024,0,0,0,1024,0,0,0,1024}};
    const int32_t heights[]={0,100000,6000000};
    for(unsigned i=0;i<sizeof views/sizeof *views;++i) for(unsigned h=0;h<sizeof heights/sizeof *heights;++h) {
        setup();canvas.atmosphere.enabled=1;
        assert(native_atmosphere_view(&canvas.atmosphere,320,200,320,159,89,views[i],heights[h],canvas.palette));
        assert(native_atmosphere_sky(&canvas.atmosphere,canvas.indices,NULL,0));report(test++);
    }
    return 0;
}
