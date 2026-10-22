/* Scalar address/word oracle for C2FAB2/C2FAD8 lines and C302E6's mask
 * rectangle walks. Deliberately retains indexed-owner checks at each word;
 * the implementation under test may resolve a whole ordinary CPU bitmap. */
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "game/frontend.h"
#include "game/globals.h"
#include "render/chunky.h"
#include "render/raster.h"
#include "render/widescreen.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "tool_memory.h"

static unsigned width(uint16_t size) {return size&63u?size&63u:64;}
static unsigned height(uint16_t size) {return size>>6?size>>6:1024;}
static uint16_t read_word(gaddr at) {
    uint32_t value;
    return native_chunky_read(at,2,&value)?(uint16_t)value:GAME_REF(Shape_w0, at)->w0;
}
static void write_word(gaddr at,uint16_t mask,uint16_t value) {
    if(!native_chunky_span(at,mask,value,2))
        GAME_REF(Shape_w0, at)->w0 = (uint16_t)((GAME_REF(Shape_w0, at)->w0&~mask)|(value&mask));
}
static int suppressed(void) {
    NativeChunky *o=native_chunky_current();return o && o->semantic_only;
}
static void reference_line(gaddr base,const LineSetup *line,PlaneOp op,int one_dot) {
    if(suppressed()) return;
    int x=line->x,y=line->row,marked=0,negative=(line->con1&0x40)!=0;
    const int direction=line->con1&(line->x_major?4:8)?-1:1;
    int16_t error=line->error;
    const gaddr start=(base+(gaddr)line->offset)&~1u;
    const unsigned dots=line->size>>6?line->size>>6:1024;
    for(unsigned i=0;i<dots;++i) {
        if(!one_dot || !marked) {
            const gaddr at=start+(gaddr)(40*(y-line->row)+2*((x>>4)-(line->x>>4)));
            const uint16_t bit=(uint16_t)(0x8000u>>(x&15));
            write_word(at,bit,op==PLANE_SET?bit:op==PLANE_CLEAR?0:(uint16_t)(read_word(at)^bit));
        }
        marked=1;
        error=(int16_t)(error+(negative?line->step_minor:line->step_both));
        if(line->x_major) {
            x+=direction;
            if(!negative) {++y;marked=0;}
        } else {
            if(!negative) x+=direction;
            ++y;marked=0;
        }
        negative=error<0;
    }
}
static void reference(unsigned kind,gaddr a,gaddr b,gaddr dest,uint16_t size,int16_t modulo,int set) {
    if(kind==3?native_chunky_skip_raster(dest):suppressed()) return;
    const unsigned words=width(size),rows=height(size);
    const int stride=2*(int)words+(int16_t)((uint16_t)modulo&0xfffeu);
    for(unsigned row=0;row<rows;++row) {
        unsigned inside=0;
        for(unsigned word=0;word<words;++word) {
            const unsigned offset=40*row+2*word;
            const gaddr at=dest-offset;
            if(kind==0) {
                const uint16_t original=read_word(at);uint16_t filled=original;
                for(unsigned bit=0;bit<16;++bit) {
                    if(inside) filled|=(uint16_t)(1u<<bit);
                    if(original&(1u<<bit)) inside^=1;
                }
                write_word(at,0xffff,filled);
            } else if(kind==1) write_word(at,0xffff,0);
            else if(kind==2) {
                const uint16_t mask=(uint16_t)(read_word(a-offset)&read_word(b-(gaddr)((int)row*stride+2*(int)word)));
                write_word(at,mask,set?mask:0);
            } else write_word(dest+row*stride+2*word,read_word(a+row*2*words+2*word),0);
        }
    }
}
static void compare(NativeFrontend **g,NativeChunky **o,unsigned mode,unsigned test,unsigned kind) {
    if(memcmp(&g[0]->storage,&g[1]->storage,sizeof g[0]->storage) ||
       memcmp(o[0]->pages,o[1]->pages,sizeof o[0]->pages) ||
       memcmp(o[0]->materials,o[1]->materials,sizeof o[0]->materials) ||
       memcmp(o[0]->revision,o[1]->revision,sizeof o[0]->revision) ||
       o[0]->writes!=o[1]->writes || o[0]->plane_accesses!=o[1]->plane_accesses ||
       o[0]->published_valid!=o[1]->published_valid) {
        fprintf(stderr,"CPU raster differs: owner mode %u case %u operation %u\n",mode,test,kind);abort();
    }
}
int main(void) {
    NativeFrontend *g[2];NativeChunky *o[2];NativeWidescreen *canvas[2];
    for(unsigned i=0;i<2;++i) {
        g[i]=calloc(1,sizeof *g[i]);o[i]=calloc(1,sizeof *o[i]);canvas[i]=calloc(1,sizeof *canvas[i]);
        assert(g[i] && o[i] && canvas[i]);
    }
#ifdef NATIVE_QUICK
    const unsigned tests=16;
#else
    const unsigned tests=512;
#endif
    unsigned cases=0;
    for(unsigned mode=0;mode<5;++mode) {
        for(unsigned i=0;i<2;++i) {
            for(unsigned at=0;at<0x80000;++at) {
                g[i]->storage.buffers[at]=(uint8_t)(at*37u+(at>>8)*19u+mode);
                g[i]->storage.source[at]=(uint8_t)(at*73u+(at>>8)*31u+mode);
            }
            native_storage_bind(&g[i]->storage);
            for(unsigned page=0;page<2;++page) for(unsigned c=0;c<4;++c)
                wr_u32(GAME_ADDR(Vars_C4, Vars_C4_base, page0_plane_table) + 16*page + 4*c, 0x34000u+0xc000u*page+(mode==4?4000u*c:8000u*(mode==3?c/2:c)));
            if(mode) {
                native_chunky_attach(g[i],o[i],canvas[i],g[i]);
                o[i]->semantic_only=mode==2;
                o[i]->published_valid=1;o[i]->revision[0]=UINT32_MAX-2;
                for(unsigned at=0;at<64000;++at) for(unsigned page=0;page<2;++page) {
                    o[i]->materials[page][at]=(uint8_t)(at*7u+page);
                    o[i]->pages[page][at]=(uint8_t)(at*11u+page+0x50u);
                }
            }
        }
        for(unsigned test=0;test<tests;++test) {
            /* CPU bank, source bank, indexed components, envelope gap,
             * rectangle crossing a component boundary and odd addresses. */
            const gaddr bases[]={0x2e000u,0xc28000u,0x35001u,0x3f000u,0x34002u,0x47d02u,0x7c000u,0x2001u};
            const gaddr base=mode==4 && (test&7u)==2?0x36001u:bases[test&7u];
            LineSetup line={0};
            line.x=(int16_t)(test&1u?-(int)(test*31u&32767u):(int)(test*47u&32767u));
            line.row=(int16_t)(test*97u);line.x_major=(test>>1)&1u;
            line.con1=(uint16_t)(((test&4u)?12:0)|((test&8u)?0x40:0));
            line.error=(int16_t)(test*4051u+32761u);
            line.step_minor=(int16_t)(test*193u+12u);line.step_both=(int16_t)(test*227u-31u);
            line.offset=(int32_t)(test&1u);
            unsigned dots=1+(test*17u%127u);
            if(test==8) dots=1024; /* BLTSIZE zero-height encoding. */
            line.size=(uint16_t)((dots<<6)|2);
            const PlaneOp op=(PlaneOp)(test%3u);const int one_dot=(test>>2)&1u;
            native_storage_bind(&g[0]->storage);reference_line(base,&line,op,one_dot);
            native_storage_bind(&g[1]->storage);native_raster_line(base,&line,op,one_dot);
            compare(g,o,mode,test,4);++cases;
            unsigned words=1+(test*7u%64u),rows=1+(test*5u%31u);
            if(test==8) {words=1;rows=1024;}
            const uint16_t size=(uint16_t)((rows<<6)|(words&63u));
            const int16_t mods[]={0,1,-2,-41,38,-128,126,-32768};
            /* Very large signed row strides would leave the storage bank;
             * exercise that case with one row, preserving modulo decoding. */
            const int16_t modulo=mods[test&7u];
            const uint16_t lane_size=test%8==7?(uint16_t)(64|(words&63u)):size;
            for(unsigned kind=0;kind<4;++kind) {
                const uint16_t selected=kind>=2?lane_size:size;
                const gaddr a=mode==4?0x2a001u:kind==3?base-0x1000u:base+0x2000u;
                const gaddr b=mode==4?0x2c001u:base; /* Live alias or independent CPU source. */
                for(unsigned i=0;i<2;++i) {
                    native_storage_bind(&g[i]->storage);
                    if(!i) reference(kind,a,b,base,selected,modulo,test&1u);
                    else if(kind==0) native_raster_fill(base,selected);
                    else if(kind==1) native_raster_clear(base,selected);
                    else if(kind==2) native_raster_lane(a,b,base,selected,modulo,test&1u);
                    else native_raster_mark_clear(a,base,selected,modulo);
                }
                compare(g,o,mode,test,kind);++cases;
            }
        }
        if(mode) for(unsigned i=0;i<2;++i) native_chunky_detach(o[i]);
    }
    native_storage_bind(NULL);
    for(unsigned i=0;i<2;++i) {free(canvas[i]);free(o[i]);free(g[i]);}
    printf("CPU raster: %u complete storage/indexed-owner comparisons passed\n",cases);
    return 0;
}
