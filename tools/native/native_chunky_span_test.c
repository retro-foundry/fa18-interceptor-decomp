/* Independent scalar oracle for the indexed bitplane adapter, including
 * displayed fog bytes which differ from their underlying material bytes. */
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "game/frontend.h"
#include "game/globals.h"
#include "render/chunky.h"
#include "render/raster.h"
#include "render/widescreen.h"
#include "cockpit/cockpit_assets.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game/game_image.h"
#include "tool_memory.h"

/* The component oracle retains pixel semantics; fused operations publish only
 * their final image change, rather than counting intermediate plane writes. */
static void dirty_token(NativeChunky *oracle,const NativeChunky *before,unsigned page) {
    const int changed=memcmp(oracle->pages[page],before->pages[page],NATIVE_CHUNKY_BYTES)!=0;
    oracle->revision[page]=before->revision[page]+(unsigned)changed;
    oracle->published_valid=before->published_valid && !changed;
}

static void check(NativeChunky *o,unsigned page,unsigned plane,unsigned mask,unsigned value,unsigned bytes) {
    const unsigned component=1u<<(3-plane);
    const unsigned offset=(mask&1u)?7999u-((mask^value)&3u):37u;
    const unsigned first=offset*8-4,last=offset*8+bytes*8+4<64000?offset*8+bytes*8+4:64000;
    uint8_t expected_material[40],expected_pixels[40];
    for(unsigned i=first;i<last;++i) {
        const unsigned at=i-first;
        expected_material[at]=o->materials[page][i]=(uint8_t)(at*37u+mask+value);
        expected_pixels[at]=o->pages[page][i]=(uint8_t)(at*19u+mask+value+0x58u);
    }
    uint32_t coverage=0,ink=0;
    for(unsigned i=0;i<bytes;++i) {
        coverage=(coverage<<8)|(uint8_t)(mask^(i*0x55u));
        ink=(ink<<8)|(uint8_t)(value^(i*0x73u));
    }
    unsigned writes=0;int changed=0;
    for(unsigned byte=0;byte<bytes && offset+byte<8000;++byte) {
        const unsigned shift=8*(bytes-1-byte);
        const uint8_t covered=(uint8_t)(coverage>>shift),bits=(uint8_t)(ink>>shift);
        for(unsigned bit=0;bit<8;++bit) if(covered&(0x80u>>bit)) {
            const unsigned at=4+byte*8+bit;
            const uint8_t colour=(uint8_t)((expected_material[at]&~component)|((bits&(0x80u>>bit))?component:0));
            changed|=expected_pixels[at]!=colour;
            expected_material[at]=expected_pixels[at]=colour;++writes;
        }
    }
    const uint32_t revision=mask<2?UINT32_MAX:0;
    o->writes=0;o->revision[page]=revision;o->published_page=page;o->published_valid=1;
    assert(native_chunky_span(o->components[page][plane]+offset,coverage,ink,bytes));
    assert(!memcmp(o->materials[page]+first,expected_material,last-first));
    assert(!memcmp(o->pages[page]+first,expected_pixels,last-first));
    assert(o->writes==writes && o->revision[page]==revision+(unsigned)changed);
    assert(o->published_valid==!changed && !o->plane_accesses);
}
static void panels(NativeChunky *o) {
    NativeChunky *before=malloc(sizeof *before),*expected=malloc(sizeof *expected);
    assert(before && expected);
    const uint32_t mask=0x50001u,sources[4]={0x51001u,0x52001u,0x53001u,0x54001u};
    const unsigned widths[4]={1,3,18,20},heights[4]={1,3,12,55};
    for(unsigned test=0;test<64;++test) {
        const unsigned words=widths[test&3u],rows=heights[(test>>2)&3u],page=(test>>4)&1u;
        const int source_stride=2*(int)words+2*(int)(test&1u),dest_stride=40;
        const unsigned extent=(rows-1)*dest_stride+2*words,offset=test&1u?8000-extent:183;
        uint32_t destinations[4];
        for(unsigned c=0;c<4;++c) destinations[c]=o->components[page][c]+offset;
        for(unsigned at=0;at<64000;++at) {
            o->materials[page][at]=(uint8_t)(at*37u+test);
            o->pages[page][at]=(test&8u)?o->materials[page][at]:(uint8_t)(at*19u+test+0x58u);
        }
        const unsigned source_bytes=(rows-1)*source_stride+2*words;
        for(unsigned at=0;at<source_bytes;++at) {
            wr_u8(GAME_ADDR(Shape_b0, mask, b0) + at, test&2u?(uint8_t)(at*73u+test):0);
            for(unsigned c=0;c<4;++c)
                wr_u8(GAME_ADDR(Shape_b0, sources[c], b0) + at, test&4u?(uint8_t)(at*31u+c*57u+test):0);
        }
        o->writes=0;o->revision[page]=UINT32_MAX-2;o->published_page=page;o->published_valid=1;
        memcpy(before,o,sizeof *o);
        for(unsigned c=0;c<4;++c)
            native_raster_panel_image(mask,sources[c],destinations[c],(uint16_t)((rows<<6)|words),
                (int16_t)(source_stride-2*words),(int16_t)(dest_stride-2*words));
        memcpy(expected,o,sizeof *o);memcpy(o,before,sizeof *o);
        dirty_token(expected,before,page);
        assert(native_chunky_panel_image(mask,sources,destinations,words,rows,source_stride,dest_stride));
        assert(!memcmp(o->pages,expected->pages,sizeof o->pages));
        assert(!memcmp(o->materials,expected->materials,sizeof o->materials));
        assert(o->writes==expected->writes && !memcmp(o->revision,expected->revision,sizeof o->revision));
        assert(o->published_valid==expected->published_valid && !o->plane_accesses);
        memcpy(before,o,sizeof *o);
        assert(!native_chunky_panel_image(destinations[0],sources,destinations,words,rows,source_stride,dest_stride));
        assert(!native_chunky_panel_image(mask,sources,destinations,words,rows,source_stride,2*(int)words-2));
        destinations[1]=o->components[page^1][1]+offset;
        assert(!native_chunky_panel_image(mask,sources,destinations,words,rows,source_stride,dest_stride));
        assert(!memcmp(o,before,sizeof *o));
    }
    free(expected);free(before);
}
static void fills(void) {
    const gaddr end=0x55002u;
    for(unsigned carry=0;carry<2;++carry) for(unsigned word=0;word<65536;++word) {
        unsigned inside=carry,expected=word;
        for(unsigned bit=0;bit<16;++bit) {
            if(inside) expected|=1u<<bit;
            if(word&(1u<<bit)) inside^=1;
        }
        GAME_REF(Shape_wn2_w0, (end) - 2u)->w0 = (uint16_t)carry;GAME_REF(Shape_wn2_w0, (end) - 2u)->wn2 = (uint16_t)word;
        native_raster_fill(end,0x42);
        assert(GAME_REF(Shape_wn2_w0, (end) - 2u)->w0==(carry?0xffffu:0u));
        assert(GAME_REF(Shape_wn2_w0, (end) - 2u)->wn2==expected);
    }
}
static void cached_panels(NativeChunky *o,const char *adf) {
    AmigaOfs disk={0};char error[256];
    assert(amiga_ofs_open(&disk,adf));assert(native_cockpit_load(&disk,error,sizeof error));
    amiga_ofs_close(&disk);
    NativeChunky *before=malloc(sizeof *before),*expected=malloc(sizeof *expected);
    assert(before && expected);
    for(unsigned test=0;test<64;++test) {
        const unsigned words=test%3==0?18:test%3==1?3:1,rows=(test&1u)?12:3,page=(test>>1)&1u;
        const unsigned skip=words==18?0:2*(test%8),offset=(test&4u)?8000-40*(rows-1)-2*words:105;
        const gaddr mask=native_game_image.page.c1.vars.panel_mask+skip,object=native_game_image.page.c1.vars.frame_object;
        gaddr sources[4],destinations[4];
        for(unsigned c=0;c<4;++c) {
            sources[c]=rd_u32(GAME_ADDR(Shape_l8, object, l8) + 4*(3-c))+skip;
            destinations[c]=o->components[page][c]+offset;
        }
        const uint8_t *pixels;unsigned stride,delta,bytes;
        assert(native_cockpit_indexed_panel(sources,mask,&pixels,&stride,&delta,&bytes));
        for(unsigned at=0;at<64000;++at) {
            o->materials[page][at]=(uint8_t)(at*37u+test);
            o->pages[page][at]=(test&8u)?o->materials[page][at]:(uint8_t)(at*19u+test+0x58u);
        }
        o->writes=0;o->revision[page]=UINT32_MAX-2;o->published_page=page;o->published_valid=1;
        memcpy(before,o,sizeof *o);
        for(unsigned c=0;c<4;++c)
            native_raster_panel_image(mask,sources[c],destinations[c],(uint16_t)((rows<<6)|words),
                (int16_t)(36-2*words),(int16_t)(40-2*words));
        memcpy(expected,o,sizeof *o);memcpy(o,before,sizeof *o);
        dirty_token(expected,before,page);
        assert(native_chunky_panel_image(mask,sources,destinations,words,rows,36,40));
        assert(!memcmp(o->pages,expected->pages,sizeof o->pages));
        assert(!memcmp(o->materials,expected->materials,sizeof o->materials));
        assert(o->writes==expected->writes && !memcmp(o->revision,expected->revision,sizeof o->revision));
        assert(o->published_valid==expected->published_valid && !o->plane_accesses);
    }
    free(expected);free(before);
}
static unsigned cached_bitmaps(NativeChunky *o) {
    NativeChunky *before=malloc(sizeof *before),*expected=malloc(sizeof *expected);
    assert(before && expected);unsigned cases=0;
    for(unsigned asset=0;asset<2;++asset) {
        const gaddr object=((asset) ? native_game_image.page.c1.vars.frame_object : native_game_image.page.c1.vars.instrument_object);
        gaddr sources[4];for(unsigned c=0;c<4;++c) sources[c]=rd_u32(GAME_ADDR(Shape_l8, object, l8) + 4*(3-c));
        const uint8_t *pixels;unsigned stride,delta,bytes;
        assert(native_cockpit_indexed_image(sources,&pixels,&stride,&delta,&bytes));
        /* Independent source-plane oracle for the masked cache, retaining
         * the original fifth plane in storage while omitting it from blits. */
        for(unsigned i=0;i<bytes*8;++i) {
            unsigned colour=0;
            for(unsigned p=0;p<4;++p)
                colour|=((rd_u8(GAME_ADDR(Shape_b0, rd_u32(GAME_ADDR(Shape_l8, object, l8) + 4*p), b0) + i/8)>>(7-(i&7)))&1u)<<p;
            assert(pixels[i]==colour);
        }
    }
    for(unsigned asset=0;asset<2;++asset) for(unsigned test=0;test<128;++test) {
        const gaddr object=((asset) ? native_game_image.page.c1.vars.frame_object : native_game_image.page.c1.vars.instrument_object);
        const unsigned stride=asset?36:40,page=(test>>1)&1u;
        const unsigned words=test%4==0?1:test%4==1?3:test%4==2?stride/2-1:stride/2;
        const unsigned skip=words==stride/2?0:test&1u;
        const unsigned rows=test%3==0?1:test%3==1?3:asset?12:55;
        const unsigned offset=test%4==0?7999:test%4==1?8000-2*words:
            test%4==2?8000-(rows-1)*stride-2*words:107;
        gaddr sources[4];for(unsigned c=0;c<4;++c) sources[c]=rd_u32(GAME_ADDR(Shape_l8, object, l8) + 4*(3-c))+skip;
        const uint8_t *pixels;unsigned actual_stride,delta,bytes;
        assert(native_cockpit_indexed_image(sources,&pixels,&actual_stride,&delta,&bytes));
        assert(stride==actual_stride && delta==skip);
        for(unsigned at=0;at<64000;++at) {
            o->materials[page][at]=(uint8_t)(at*37u+test);
            o->pages[page][at]=(uint8_t)(at*19u+test+0x58u);
        }
        o->writes=7;o->revision[page]=UINT32_MAX;o->published_page=page;o->published_valid=1;
        memcpy(before,o,sizeof *o);memcpy(expected,o,sizeof *o);int changed=0;
        /* Legacy byte-copy oracle: includes high-bit removal, fog/material
         * differences, row spill, clipped final words and off-page rows. */
        for(unsigned y=0;y<rows;++y) for(unsigned x=0;x<words*16;++x) {
            const unsigned at=(offset+y*stride)*8+x;if(at>=64000) continue;
            const uint8_t colour=pixels[(skip+y*stride)*8+x]&15u;
            changed|=expected->pages[page][at]!=colour;
            expected->materials[page][at]=expected->pages[page][at]=colour;
        }
        expected->writes+=rows*words*16;
        if(changed) {++expected->revision[page];expected->published_valid=0;}
        const gaddr destination=o->components[page][0]+offset;
        assert(native_chunky_bitmap(sources,destination,words,rows,stride));
        assert(!memcmp(o,expected,sizeof *o));++cases;
        /* A repeated draw must keep the publication and revision, even if
         * material bytes must be repaired while displayed pixels are equal. */
        memset(o->materials[page],0xff,64000);
        memcpy(expected->materials[page],o->materials[page],64000);
        o->published_valid=expected->published_valid=1;
        assert(native_chunky_bitmap(sources,destination,words,rows,stride));
        expected->writes+=rows*words*16;
        for(unsigned y=0;y<rows;++y) for(unsigned x=0;x<words*16;++x) {
            const unsigned at=(offset+y*stride)*8+x;
            if(at<64000) expected->materials[page][at]=pixels[(skip+y*stride)*8+x]&15u;
        }
        assert(!memcmp(o,expected,sizeof *o));++cases;
        o->semantic_only=1;memcpy(expected,o,sizeof *o);
        assert(native_chunky_bitmap(sources,destination,words,rows,stride));
        assert(!memcmp(o,expected,sizeof *o));o->semantic_only=0;
        memcpy(before,o,sizeof *o);
        assert(!native_chunky_bitmap(sources,destination,words,rows,stride+2));
        ++sources[1];assert(!native_chunky_bitmap(sources,destination,words,rows,stride));
        assert(!memcmp(o,before,sizeof *o));
    }
    free(expected);free(before);return cases;
}
static unsigned lines(NativeChunky *o) {
    NativeChunky *before=malloc(sizeof *before),*expected=malloc(sizeof *expected);
    assert(before && expected);
    static const int16_t ends[][5]={
        {20,30,250,30,199},{250,30,20,30,199},{40,10,40,190,199},
        {40,190,40,10,199},{20,20,290,90,199},{290,90,20,20,199},
        {290,20,20,90,199},{20,90,290,20,199},{80,10,120,190,199},
        {120,190,80,10,199},{120,10,80,190,199},{80,190,120,10,199},
        {15,0,15,0,199},{16,198,16,198,199},{0,0,319,198,199},
        {319,0,0,198,199},{20,10,290,150,90},{290,10,20,150,90},
        {0,50,1023,50,199},{319,50,-500,50,199},{-1,10,30,50,199},
        {0,198,1023,198,199},{319,198,0,400,400},{0,199,319,199,200}
    };
    unsigned cases=0,rejected=0;
    for(unsigned test=0;test<sizeof ends/sizeof *ends;++test)
        for(unsigned page=0;page<2;++page) for(unsigned enabled=0;enabled<16;++enabled) {
            LineSetup line;
            const int16_t *e=ends[test];
            assert(setup_line(e[0],e[1],e[2],e[3],e[4],1,0,&line));
            uint32_t planes[4];
            for(unsigned c=0;c<4;++c) planes[c]=o->components[page][c];
            const uint8_t colour=(uint8_t)(test*3u+enabled*7u);
            for(unsigned at=0;at<64000;++at) {
                o->materials[page][at]=(uint8_t)(at*37u+test);
                o->pages[page][at]=(test&1u)?o->materials[page][at]:(uint8_t)(at*19u+test+0x58u);
            }
            o->writes=0;o->revision[page]=UINT32_MAX-2;o->published_page=page;o->published_valid=1;
            memcpy(before,o,sizeof *o);
            if(!native_chunky_line(planes,&line,enabled,colour)) {
                assert(!memcmp(o,before,sizeof *o));++rejected;continue;
            }
            memcpy(expected,o,sizeof *o);memcpy(o,before,sizeof *o);
            for(unsigned bit=0;bit<4;++bit) if(enabled&(1u<<bit))
                native_raster_line(planes[3-bit],&line,colour&(1u<<bit)?PLANE_SET:PLANE_CLEAR,0);
            dirty_token(o,before,page);
            assert(!memcmp(o->pages,expected->pages,sizeof o->pages));
            assert(!memcmp(o->materials,expected->materials,sizeof o->materials));
            assert(o->writes==expected->writes && !memcmp(o->revision,expected->revision,sizeof o->revision));
            assert(o->published_valid==expected->published_valid && !o->plane_accesses);
            ++cases;
        }
    assert(cases>500 && rejected>0);
    free(expected);free(before);return cases;
}
int main(int argc,char **argv) {
    assert(argc==2 || (argc==3 && !strcmp(argv[2],"--panels")));
    NativeFrontend *game=calloc(1,sizeof *game);
    NativeChunky *owner=calloc(1,sizeof *owner);
    NativeWidescreen *canvas=calloc(1,sizeof *canvas);
    assert(game && owner && canvas);
    native_storage_bind(&game->storage);
    for(unsigned page=0;page<2;++page) for(unsigned p=0;p<4;++p)
        wr_u32(GAME_ADDR(Vars_C4, Vars_C4_base, page0_plane_table) + 16*page + 4*p, 0x10000u+0x10000u*page+8000u*p);
    native_chunky_attach(game,owner,canvas,game);native_storage_bind(&game->storage);
    if(argc==3) {
        panels(owner);cached_panels(owner,argv[1]);
        puts("Indexed panels: 128 scalar-oracle cases; pixels, materials, writes, revisions, guards and publication passed");
        goto done;
    }
    unsigned cases=0;
    for(unsigned page=0;page<2;++page) for(unsigned plane=0;plane<4;++plane)
        for(unsigned mask=0;mask<256;++mask) for(unsigned ink=0;ink<256;++ink)
            for(unsigned bytes=1;bytes<=4;bytes*=2) {check(owner,page,plane,mask,ink,bytes);++cases;}
    panels(owner);
    const unsigned line_cases=lines(owner);
    fills();
    cached_panels(owner,argv[1]);
    const unsigned bitmap_cases=cached_bitmaps(owner);
    assert(!native_chunky_span(0xc00000u,UINT32_MAX,0,4));
    owner->semantic_only=1;owner->writes=0;
    assert(native_chunky_span(owner->components[0][0],UINT32_MAX,UINT32_MAX,4) && !owner->writes);
    printf("Indexed spans: %u scalar-oracle cases, 128 panel, %u opaque bitmap, %u line and 131072 inclusive-fill comparisons passed\n",cases,bitmap_cases,line_cases);
done:
    native_chunky_detach(owner);native_storage_bind(NULL);
    free(canvas);free(owner);free(game);
    return 0;
}
