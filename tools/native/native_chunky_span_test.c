/* Independent scalar oracle for the indexed bitplane adapter, including
 * displayed fog bytes which differ from their underlying material bytes. */
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "game/frontend.h"
#include "game/globals.h"
#include "render/chunky.h"
#include "render/widescreen.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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
int main(void) {
    NativeFrontend *game=calloc(1,sizeof *game);
    NativeChunky *owner=calloc(1,sizeof *owner);
    NativeWidescreen *canvas=calloc(1,sizeof *canvas);
    assert(game && owner && canvas);
    native_storage_bind(&game->storage);
    for(unsigned page=0;page<2;++page) for(unsigned p=0;p<4;++p)
        wr_u32(PAGE0_PLANE_TABLE+16*page+4*p,0x10000u+0x10000u*page+8000u*p);
    native_chunky_attach(game,owner,canvas,game);native_storage_bind(&game->storage);
    unsigned cases=0;
    for(unsigned page=0;page<2;++page) for(unsigned plane=0;plane<4;++plane)
        for(unsigned mask=0;mask<256;++mask) for(unsigned ink=0;ink<256;++ink)
            for(unsigned bytes=1;bytes<=4;bytes*=2) {check(owner,page,plane,mask,ink,bytes);++cases;}
    assert(!native_chunky_span(0xc00000u,UINT32_MAX,0,4));
    owner->semantic_only=1;owner->writes=0;
    assert(native_chunky_span(owner->components[0][0],UINT32_MAX,UINT32_MAX,4) && !owner->writes);
    native_chunky_detach(owner);native_storage_bind(NULL);
    free(canvas);free(owner);free(game);
    printf("Indexed spans: %u scalar-oracle cases, fog/material separation, clipping, counters and revision wrap passed\n",cases);
    return 0;
}
