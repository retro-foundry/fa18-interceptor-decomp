#ifdef NDEBUG
#undef NDEBUG
#endif
#include "game/frontend.h"
#include "game/globals.h"
#include "render/chunky.h"
#include "render/corner_view.h"
#include "game/records.h"
#include "game/game_vars.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game/game_image.h"
#include "tool_memory.h"

static void check(NativeChunky *o,unsigned mask,unsigned enabled,unsigned colour,int toggle,unsigned seed) {
    const unsigned page=seed&1u,rows=1+((seed>>1)&1u);
    const unsigned offset=(seed&4u)?7997-(rows-1)*40:37+(seed&7u);
    uint8_t materials[2][24],pixels[2][24],before[2][24];uint32_t planes[4];
    for(unsigned c=0;c<4;++c) planes[c]=o->components[page][c]+offset;
    for(unsigned row=0;row<rows;++row) for(unsigned x=0;x<24;++x) {
        const unsigned at=(offset+row*40)*8-4+x;
        materials[row][x]=o->materials[page][at]=(uint8_t)(x*37u+seed*19u+row);
        pixels[row][x]=before[row][x]=o->pages[page][at]=(seed&8u)?materials[row][x]:(uint8_t)(x*71u+seed*23u);
    }
    unsigned writes=0;
    /* Independent original component-order SET/CLEAR/XOR operations. */
    for(unsigned bit=0;bit<4;++bit) if(enabled&(1u<<bit))
        for(unsigned row=0;row<rows;++row) for(unsigned x=0;x<16;++x) if(mask&(0x8000u>>x)) {
            const unsigned at=4+x,component=1u<<bit;
            const uint8_t after=toggle?(uint8_t)(materials[row][at]^component):
                (uint8_t)((materials[row][at]&~component)|(colour&component));
            materials[row][at]=pixels[row][at]=after;++writes;
        }
    int changed=0;
    for(unsigned row=0;row<rows;++row) changed|=memcmp(pixels[row],before[row],24)!=0;
    const uint32_t revision=seed&16u?UINT32_MAX:UINT32_MAX-2;
    o->writes=7;o->revision[page]=revision;o->published_page=page;o->published_valid=1;
    assert(native_chunky_points(planes,(uint16_t)mask,rows,enabled,(uint8_t)colour,toggle));
    for(unsigned row=0;row<rows;++row) {
        const unsigned at=(offset+row*40)*8-4;
        assert(!memcmp(o->materials[page]+at,materials[row],24));
        assert(!memcmp(o->pages[page]+at,pixels[row],24));
    }
    assert(o->writes==writes+7 && o->revision[page]==revision+(unsigned)changed);
    assert(o->published_valid==!changed && !o->plane_accesses);
}
static void record_point_tail(NativeFrontend *g,NativeChunky *o) {
    /* The original point child leaves its last plane address in A0. Its
     * caller reads A0+38 and clears bit 9 there, rather than in the record. */
    memset(&g->storage,0,sizeof g->storage);native_storage_bind(&g->storage);
    for(unsigned page=0;page<2;++page) for(unsigned c=0;c<4;++c)
        wr_u32(GAME_ADDR(Vars_C4, Vars_C4_base, page0_plane_table) + 16*page + 4*c, 0x10000u+page*0x10000u+c*8000u);
    native_game_image.page.c4.vars.page_plane_table = PAGE0_PLANE_TABLE;
    for(unsigned i=0;i<16;++i) wr_u16(GAME_ADDR(Vars_C2, Vars_C2_base, pixel_masks) + 2*i, (uint16_t)(0x8000u>>i));
    for(unsigned i=0;i<9;++i) wr_u16(GAME_ADDR(Vars_C4, Vars_C4_base, view_angle_matrix) + 2*i, i%4==0?256:0);
    native_game_image.page.c4.vars.slot_table_08 = 1000u*256;native_game_image.page.c4.vars.line_last_row = 199;
    native_game_image.page.c4.vars.u5954.current_colour = 15;native_game_image.page.c4.vars.u56E6.s56E6.u56E6.s56E6.line_planes = 15;native_game_image.page.c4.vars.u56E6.s56E6.u56E8.line_colour = -1;
    native_chunky_attach(g,o,NULL,g);native_storage_bind(&g->storage);
    memset(o->materials,15,sizeof o->materials);memset(o->pages,15,sizeof o->pages);
    draw_control_record(0,CONTROL_RECORD_POINT);
    assert(GAME_REF(ScreenPair, PROJECTED_PAIR)->u00.s00.x==159 && GAME_REF(ScreenPair, PROJECTED_PAIR)->u00.s00.y==90);
    const unsigned offset=90*40+18+38;
    for(unsigned pixel=0;pixel<64000;++pixel) {
        const uint8_t expected=pixel==90*320+159?9:pixel==offset*8+6?14:15;
        if(o->materials[0][pixel]!=expected || o->pages[0][pixel]!=expected)
            fprintf(stderr,"point tail pixel %u: material %u image %u expected %u\n",pixel,o->materials[0][pixel],o->pages[0][pixel],expected);
        assert(o->materials[0][pixel]==expected && o->pages[0][pixel]==expected);
    }
    assert(!o->plane_accesses);
    native_chunky_detach(o);
}
int main(void) {
    NativeFrontend *g=calloc(1,sizeof *g);NativeChunky *o=calloc(1,sizeof *o);
    assert(g && o);native_storage_bind(&g->storage);
    for(unsigned page=0;page<2;++page) for(unsigned c=0;c<4;++c)
        wr_u32(GAME_ADDR(Vars_C4, Vars_C4_base, page0_plane_table) + 16*page + 4*c, 0x10000u+page*0x10000u+c*8000u);
    native_chunky_attach(g,o,NULL,g);native_storage_bind(&g->storage);
    unsigned cases=0;
#ifdef FA18_AMIGA
    const unsigned step=257;
#else
    const unsigned step=1;
#endif
    for(unsigned mask=0;mask<65536;mask+=step) {
        check(o,mask,mask&15u,(mask>>4)&15u,mask&1u,mask);++cases;
        check(o,mask,(mask>>8)&15u,(mask>>12)&15u,!(mask&1u),mask+19);++cases;
    }
    for(unsigned enabled=0;enabled<16;++enabled) for(unsigned colour=0;colour<16;++colour)
        for(unsigned bit=0;bit<16;++bit) {
            const unsigned single=0x8000u>>bit,pair=single|(single>>1);
            check(o,single,enabled,colour,0,bit+enabled);++cases;
            check(o,pair,enabled,colour,1,bit+colour+7);++cases;
        }
    NativeChunky *before=malloc(sizeof *before);assert(before);memcpy(before,o,sizeof *o);
    uint32_t planes[4];for(unsigned c=0;c<4;++c) planes[c]=o->components[0][c]+7998;
    assert(!native_chunky_points(planes,0xffff,2,15,7,0));
    ++planes[1];assert(!native_chunky_points(planes,0xffff,1,15,7,0));
    planes[0]=0xc00000u;assert(!native_chunky_points(planes,0xffff,1,15,7,0));
    assert(!memcmp(before,o,sizeof *o));
    for(unsigned c=0;c<4;++c) planes[c]=o->components[0][c]+37;
    o->semantic_only=1;memcpy(before,o,sizeof *o);
    assert(native_chunky_points(planes,0xffff,2,15,7,0));assert(!memcmp(before,o,sizeof *o));
    native_chunky_detach(o);
    /* Overlapping owner tables would make the scalar address resolver choose
     * an earlier component, even when all four supplied addresses match. */
    static const unsigned aliases[][3]={{0,1,0},{0,1,7999},{1,0,31999}};
    for(unsigned test=0;test<sizeof aliases/sizeof *aliases;++test) {
        for(unsigned page=0;page<2;++page) for(unsigned c=0;c<4;++c)
            wr_u32(GAME_ADDR(Vars_C4, Vars_C4_base, page0_plane_table) + 16*page + 4*c, 0x10000u+page*0x10000u+c*8000u);
        wr_u32(GAME_ADDR(Vars_C4, Vars_C4_base, page0_plane_table) + 16*aliases[test][0] + 4*aliases[test][1], 0x10000u+aliases[test][2]);
        native_chunky_attach(g,o,NULL,g);native_storage_bind(&g->storage);
        assert(!o->disjoint_components);
        for(unsigned c=0;c<4;++c) planes[c]=o->components[0][c]+37;
        memcpy(before,o,sizeof *o);
        assert(!native_chunky_points(planes,0xffff,1,15,7,0));
        assert(!memcmp(before,o,sizeof *o));native_chunky_detach(o);
    }
    record_point_tail(g,o);
    native_storage_bind(NULL);
    assert(!native_chunky_points(planes,0xffff,1,15,7,0));
    free(before);free(o);free(g);
    printf("Indexed points: %u scalar-oracle cases, publication/wrap, row guards, aliases and semantic-only checks passed\n",cases);
    return 0;
}
