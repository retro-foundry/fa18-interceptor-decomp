/* Exercise the scene's deferred material contract against ordered eager byte
 * operations, including source reads that must synchronize pending pixels. */
#include "render/material_phase.h"
#include "render/widescreen.h"
#include "render/chunky.h"
#include "game/frontend.h"
#include "game/globals.h"
#include "platform/cooperative.h"
#include "game/records.h"
#include "game/game_vars.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game/game_image.h"
#include "tool_memory.h"
#if !defined(FA18_AMIGA_RTG040) || !defined(__GNUC__)
#error This diagnostic requires the GCC RTG-040 material implementation.
#endif
static NativeFrontend game;
static NativeWidescreen wide;
static NativeChunky chunky;
static uint8_t expected[64000];
static unsigned state=0x04002550u,polls,pixel_service;
static unsigned random32(void) {state^=state<<13;state^=state>>17;return state^=state<<5;}
static void require(int value,const char *why) {if(!value){printf("material failure: %s\n",why);exit(20);}}
static void service(void *context) {
    (void)context;
    if(pixel_service) {
        unsigned at=(polls*811u)%64000u;
        chunky.materials[0][at]^=0x92;expected[at]^=0x92;
    }
    ++polls;
}
static void reset(unsigned height,unsigned mode) {
    native_material_sync();native_canvas_bind(NULL);
    wide.width=320;wide.raster_height=height;wide.raster_suppressed=0;
    memset(&wide.atmosphere,0,sizeof wide.atmosphere);
    wide.target_materials=chunky.materials[0];wide.target_indices=chunky.pages[0];
    memset(chunky.materials,0xa5,sizeof chunky.materials);memset(chunky.pages,0x5a,sizeof chunky.pages);
    memset(expected,0xa5,sizeof expected);polls=0;pixel_service=mode>=2;
    if(!mode)native_cooperative_set(NULL,NULL);
    else if(mode==1)native_cooperative_set_nonrendering(service,NULL);
    else if(mode==2)native_cooperative_set_geometry_stable(service,NULL);
    else native_cooperative_set(service,NULL);
}
static void background(unsigned at,unsigned n,unsigned colour) {
    if(!n)return;
    if(!native_material_background(chunky.materials[0]+at,n,colour))
        memset(chunky.materials[0]+at,(int)colour,n);
    memset(expected+at,(int)colour,n);
}
static void map(unsigned at,unsigned n) {
    if(!native_material_map(chunky.materials[0]+at,n))
        for(unsigned i=0;i<n;++i)chunky.materials[0][at+i]|=2;
    for(unsigned i=0;i<n;++i)expected[at+i]|=2;
}
static void equal(void) {
    require(!memcmp(expected,chunky.materials[0],64000),"complete material bytes");
    for(unsigned i=0;i<64000;++i)require(chunky.materials[1][i]==0xa5,"next material page sentinel");
}
int main(void) {
    native_storage_bind(&game.storage);
    for(unsigned i=0;i<8;++i)wr_u32(GAME_ADDR(Vars_C4, Vars_C4_base, page0_plane_table) + 4*i, 0x10000u+8000u*i);
    native_chunky_attach(&game,&chunky,&wide,&game);native_storage_bind(&game.storage);
    unsigned cases=0;const unsigned heights[5]={1,2,145,168,200};
    for(unsigned sample=0;sample<80;++sample)for(unsigned mode=0;mode<4;++mode) {
        unsigned height=heights[sample%5];reset(height,mode);
        require(native_material_begin(&wide)==(mode<2),"callback admission");
        for(unsigned y=0;y<height;++y) {
            unsigned split=sample==4?160:(sample+y)%3?random32()%321:160;
            background(320*y,split,sample&15);background(320*y+split,320-split,(sample+1)&15);
            if(!(y&15u))native_cooperative_poll();
        }
        unsigned operations=sample%7?128:0;
        for(unsigned i=0;i<operations;++i) {
            unsigned y=random32()%height,x=random32()%320,n=1+random32()%(320-x);
            if(i==0){y=0;x=3;n=4;}if(i==1){y=0;x=31;n=33;}
            if(i==2 && sample&1){y=0;x=0;n=320;}
            map(320*y+x,n);
            if(i==7 && sample%3==0) {
                uint32_t bits=0;unsigned wanted=0;
                for(unsigned bit=0;bit<8;++bit)if(expected[bit]&2)wanted|=0x80u>>bit;
                require(native_chunky_read(chunky.components[0][2],1,&bits),"screen component read");
                require(bits==wanted && !native_material_owner,"read synchronized");equal();
            }
            if(i==9 && sample%3==1) {
                GAME_REF(ClipInput, CLIP_INPUT)->u00.s00.shift = 0;GAME_REF(ClipInput, CLIP_INPUT)->u00.s00.count = 3;native_game_image.page.c4.vars.u56E6.s56E6.u56E6.s56E6.line_planes = 15;
                native_game_image.page.c4.vars.u56E6.s56E6.u56E8.line_colour = 0xffff;native_game_image.page.c4.vars.u5954.current_colour = 9;native_game_image.page.c4.vars.u56EA.s56EA.u56EA.poly_complement_word = 0;native_game_image.page.c4.vars.u56EA.s56EA.poly_mask_blit = 0;
                for(unsigned k=0;k<3;++k){wr_s16(GAME_ADDR(ClipInput, CLIP_INPUT, u00.s00.shift) + 4 + 6*k, 0);wr_s16(GAME_ADDR(ClipInput, CLIP_INPUT, u00.s00.count) + 4 + 6*k, 0);wr_s16(GAME_ADDR(ClipInput, CLIP_INPUT, u00.s00.shift) + 8 + 6*k, -1);}
                require(!native_canvas_terrain_input_prepared(&wide,chunky.materials[0]),"unsupported rejected polygon");
                require(!native_material_owner,"unsupported colour synchronized");equal();
            }
        }
        native_material_sync();require(!native_material_owner,"phase finished");equal();++cases;
    }
    reset(200,0);require(native_material_begin(&wide),"partial background begin");
    background(0,160,3);background(200,10,4);require(!native_material_owner,"unordered background synchronized");equal();++cases;
    reset(200,0);require(native_material_begin(&wide),"incomplete background begin");
    background(0,160,3);map(12,13);require(!native_material_owner,"early map synchronized");equal();++cases;
    reset(200,0);require(native_material_begin(&wide),"cross-row begin");
    background(0,64000,4);map(319,2);require(!native_material_owner,"cross-row map synchronized");equal();++cases;
    reset(200,0);require(native_material_begin(&wide),"capacity begin");
    for(unsigned i=0;i<401;++i)background(i,1,i&1);
    require(!native_material_owner,"background capacity synchronized");equal();++cases;
    reset(200,0);wide.target_materials=game.storage.source+65536;
    require(!native_material_begin(&wide),"source alias declined");++cases;
    reset(200,0);wide.target_indices=chunky.materials[0]+1;
    require(!native_material_begin(&wide),"partial output overlap declined");++cases;
    reset(200,0);wide.raster_suppressed=1;require(!native_material_begin(&wide),"suppression declined");++cases;
    reset(200,0);wide.atmosphere.enabled=1;require(!native_material_begin(&wide),"fog declined");++cases;
    reset(201,0);require(!native_material_begin(&wide),"oversized height declined");++cases;
    reset(200,0);wide.width=640;require(!native_material_begin(&wide),"wide viewport declined");++cases;
    native_material_sync();native_cooperative_set(NULL,NULL);native_chunky_detach(&chunky);native_storage_bind(NULL);
    printf("material exact cases=%u heights=1,2,145,168,200 callbacks=4 reads=1 unsupported=1 aliases=1 partial_bg=1\n",cases);
    return 0;
}
