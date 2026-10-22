/* Same raster inputs compile against host-wide and actual Amiga-32 math.
 * Compare hashes externally; this does not duplicate the raster algorithm. */
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "render/canvas.h"
#include "render/widescreen.h"
#include "render/terrain.h"
#include "game/storage.h"
#include "game/globals.h"
#include "assets/sha256.h"
#include "game/records.h"
#include "game/game_vars.h"
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include "game/game_image.h"
#include "tool_memory.h"
static NativeStorage storage;
static NativeWidescreen canvas;
static int coverage;
static void setup(void) {
    memset(canvas.indices,0,sizeof canvas.indices);memset(canvas.terrain,0,sizeof canvas.terrain);
    canvas.width=320;canvas.atmosphere.active=0;canvas.raster_suppressed=0;coverage=-1;
    native_game_image.page.c4.vars.u56E6.s56E6.u56E8.line_colour = 4;native_game_image.page.c4.vars.u56E6.s56E6.u56E6.s56E6.line_planes = 15;native_game_image.page.c4.vars.u56EA.s56EA.u56EA.poly_complement_word = 0;native_game_image.page.c4.vars.u56EA.s56EA.poly_mask_blit = 0;
}
static void report(unsigned test) {
    char digest[65],materials[65];amiga_sha256_hex(canvas.indices,sizeof canvas.indices,digest);
    amiga_sha256_hex(canvas.terrain,sizeof canvas.terrain,materials);
    printf("%u %s %s %d\n",test,digest,materials,coverage);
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
        setup();GAME_REF(ClipInput, CLIP_INPUT)->u00.s00.shift = 0;GAME_REF(ClipInput, CLIP_INPUT)->u00.s00.count = 3;
        for(unsigned k=0;k<9;++k) wr_u16(GAME_ADDR(ClipInput, CLIP_INPUT, u00.s00.shift) + 4 + 2*k, (uint16_t)vertices[i][k]);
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
    /* Exercise the live sea/sky classification as well as atmosphere alone.
     * Unsigned span widths must not turn negative world-up heights positive
     * on the 32-bit hardware path. Both bank directions cross inside a row. */
    const int16_t backgrounds[][9]={{256,0,0,0,256,0,0,0,256},
        {256,0,0,0,180,-180,0,180,180},{256,0,0,0,180,180,0,-180,180},
        {180,-180,0,180,180,0,0,0,256},{180,180,0,-180,180,0,0,0,256},
        {0,-256,0,256,0,0,0,0,256},{-256,0,0,0,-256,0,0,0,256}};
    for(unsigned view=0;view<7;++view) for(unsigned h=0;h<3;++h)
        for(unsigned ground=0;ground<2;++ground) for(unsigned fog=0;fog<2;++fog) {
            setup();canvas.atmosphere.enabled=(int)fog;
            native_game_image.page.c4.vars.context_select = 0;native_game_image.page.c4.vars.condition_met_a = (uint8_t)ground;
            GAME_REF(Point3L, PROJECTION_ORIGIN)->y = (uint32_t)heights[h];
            for(unsigned k=0;k<9;++k) wr_u16(GAME_ADDR(Matrix3, VIEW_ANGLE_MATRIX, m00) + 2*k, (uint16_t)backgrounds[view][k]);
            native_terrain_background(&canvas);report(test++);
        }
    for(unsigned v=0;v<7;++v) for(unsigned ground=0;ground<2;++ground)
        for(unsigned masked=0;masked<2;++masked) for(unsigned occluded=0;occluded<2;++occluded) {
            setup();canvas.atmosphere.enabled=1;
            assert(native_atmosphere_view(&canvas.atmosphere,320,200,320,159,89,views[0],1000000,canvas.palette));
            assert(native_atmosphere_sky(&canvas.atmosphere,canvas.indices,canvas.ground_fog,0));
            for(unsigned at=0;at<320*200;++at) {
                canvas.terrain[at]=(uint8_t)(at&15u);canvas.hud[0][at]=(uint8_t)(at%3==0);
            }
            /* Isolate span composition from the hardware model-distance
             * approximation; this primitive already has its fog amount. */
            canvas.atmosphere.ground_mode=(int)ground;canvas.atmosphere.object_fog_only=1;
            canvas.atmosphere.primitive_fog_q12=1700;
            canvas.atmosphere.occluded=occluded?canvas.hud[0]:NULL;canvas.atmosphere.occlusion_top=0;
            native_game_image.page.c4.vars.u56E6.s56E6.u56E6.s56E6.line_planes = masked?5:15;native_game_image.page.c4.vars.u56EA.s56EA.u56EA.poly_complement_word = (uint16_t)(masked?3:0);
            GAME_REF(ClipInput, CLIP_INPUT)->u00.s00.shift = 0;GAME_REF(ClipInput, CLIP_INPUT)->u00.s00.count = 3;
            for(unsigned k=0;k<9;++k) wr_u16(GAME_ADDR(ClipInput, CLIP_INPUT, u00.s00.shift) + 4 + 2*k, (uint16_t)vertices[v][k]);
            native_canvas_input(&canvas,canvas.indices);report(test++);
            canvas.atmosphere.occluded=NULL;
        }
    /* Polygons just outside or touching each image edge, including terrain
     * sample-centre ties, collapsed faces and suppressed raster returns. */
    const int positions[]={-2,-1,0,1,318,319,320,321},sizes[]={0,1,6};
    for(unsigned axis=0;axis<2;++axis) for(unsigned p=0;p<8;++p)
        for(unsigned shape=0;shape<3;++shape) for(unsigned jitter=0;jitter<4;++jitter)
            for(unsigned subpixel=0;subpixel<2;++subpixel) for(unsigned suppress=0;suppress<2;++suppress) {
                setup();canvas.raster_suppressed=(int)suppress;
                const int edge=positions[p]-(axis && p>=4?120:0),size=sizes[shape];
                const int half=axis?64:36,delta=jitter<2?(int)jitter:half+(int)jitter-2;
                const int x=axis?150:edge,y=axis?edge:80;
                GAME_REF(ClipInput, CLIP_INPUT)->u00.s00.shift = 0;GAME_REF(ClipInput, CLIP_INPUT)->u00.s00.count = 3;
                for(unsigned k=0;k<3;++k) {
                    const int px=x+(k==1?size:0),py=y+(k==2?size:0);
                    wr_s16(GAME_ADDR(ClipInput, CLIP_INPUT, u00.s00.shift) + 4 + 6*k, (int16_t)((159-px)*72+(axis?0:delta)));
                    wr_s16(GAME_ADDR(ClipInput, CLIP_INPUT, u00.s00.count) + 4 + 6*k, (int16_t)((89-py)*128+(axis?delta:0)));
                    wr_s16(GAME_ADDR(ClipInput, CLIP_INPUT, u00.s00.shift) + 8 + 6*k, 11520);
                }
                coverage=subpixel?native_canvas_terrain_input(&canvas,canvas.indices):
                    native_canvas_input(&canvas,canvas.indices);
                report(test++);
            }
    uint32_t random=0x23874391u;
    for(unsigned line=0;line<512;++line) {
        int32_t endpoints[4];
        for(unsigned i=0;i<4;++i) {
            random=random*1664525u+1013904223u;endpoints[i]=(int32_t)(random%8192u)-4096;
        }
        setup();native_game_image.page.c4.vars.u56E6.s56E6.u56E6.s56E6.line_planes = (uint8_t)(line&15u);
        canvas.raster_suppressed=line%4==0;
        coverage=native_canvas_line(endpoints[0],endpoints[1],endpoints[2],endpoints[3]);
        report(test++);
    }

    static const int16_t shapes[][25]={
        {4,20,20,300,20,300,180,20,180},
        {8,20,20,300,20,300,180,200,180,200,80,120,80,120,180,20,180},
        {10,160,10,190,65,300,70,220,110,250,190,160,140,70,190,100,110,20,70,130,65},
        {4,20,20,300,180,300,20,20,180},
        {12,20,20,300,20,300,70,240,70,240,120,180,120,180,180,120,180,120,120,60,120,60,70,20,70},
        {6,10,30,100,30,100,30,200,30,300,30,10,30},
        {8,-1000,-1000,1000,-1000,1000,1000,200,1000,200,80,120,80,120,1000,-1000,1000},
        {4,0,0,319,0,319,199,0,199}
    };
    static const int shifts[][2]={{0,0},{-159,-89},{159,89},{-321,201}};
    for(unsigned shape=0;shape<8;++shape) for(unsigned reverse=0;reverse<2;++reverse)
        for(unsigned shift=0;shift<4;++shift) for(unsigned mask=0;mask<16;++mask) for(unsigned suppress=0;suppress<2;++suppress) {
            setup();canvas.raster_suppressed=(int)suppress;
            native_game_image.page.c4.vars.u56E6.s56E6.u56E6.s56E6.line_planes = (uint8_t)mask;native_game_image.page.c4.vars.u56EA.s56EA.u56EA.poly_complement_word = (uint16_t)(mask&3u);
            native_game_image.page.c4.vars.u56EA.s56EA.poly_mask_blit = (uint16_t)(mask&4u);
            for(unsigned at=0;at<320*200;++at) canvas.indices[at]=(uint8_t)(at*37u+shape);
            const unsigned count=(unsigned)shapes[shape][0];native_game_image.page.c4.vars.uB390.sB390.poly_vertices_word = (uint16_t)count;
            for(unsigned i=0;i<count;++i) {
                const unsigned index=reverse?count-1-i:i;
                wr_s16(GAME_ADDR(Vars_C4, Vars_C4_base, uB390.sB390.uB392.sB392.poly_vertices_02_word) + 4*i, (int16_t)(shapes[shape][1+2*index]+shifts[shift][0]));
                wr_s16(GAME_ADDR(Vars_C4, Vars_C4_base, uB390.sB390.uB392.sB392.uB394.sB394.poly_vertices_04_word) + 4*i, (int16_t)(shapes[shape][2+2*index]+shifts[shift][1]));
            }
            native_canvas_polygon();report(test++);
        }
    return 0;
}
