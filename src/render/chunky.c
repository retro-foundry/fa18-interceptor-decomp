#include "render/chunky.h"
#include "render/widescreen.h"
#include "game/frontend.h"
#include "game/globals.h"
#include "platform/runtime_memory.h"
#include "cockpit/cockpit_assets.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

static NativeChunky *owners[5],*active;
void native_chunky_changed(NativeChunky *o,unsigned page) {
    if(page>1) abort();
    ++o->revision[page];
    /* Invalidate even if a 32-bit revision eventually wraps. */
    if(o->published_page==page) o->published_valid=0;
}
NativeChunky *native_chunky_current(void) {return active;}
void native_chunky_storage_bind(NativeStorage *storage) {
    active=NULL;
    for(unsigned i=0;i<5;++i) if(owners[i] && owners[i]->storage==storage) {active=owners[i];break;}
}
static uint32_t be32(const uint8_t *p) {return (uint32_t)p[0]<<24|(uint32_t)p[1]<<16|(uint32_t)p[2]<<8|p[3];}
void native_chunky_attach(NativeFrontend *g,NativeChunky *o,NativeWidescreen *canvas,const NativeFrontend *layout) {
    unsigned height=NATIVE_WIDE_HEIGHT,width=NATIVE_WIDE_MAX_WIDTH;
    if(height!=NATIVE_CHUNKY_HEIGHT || width!=NATIVE_CHUNKY_WIDTH) {
        fputs("Indexed RTG requires the compact 320x200 canvas\n",stderr);abort();
    }
    memset(o,0,sizeof *o);o->storage=&g->storage;o->canvas=canvas;
    o->live=g==layout && !g->presentation;
    o->first_component=UINT32_MAX;
    if(g!=layout) memcpy(g->storage.source+PAGE0_PLANE_TABLE-0xc00000u,
        layout->storage.source+PAGE0_PLANE_TABLE-0xc00000u,32);
    for(unsigned page=0;page<2;++page) for(unsigned component=0;component<4;++component) {
        const uint32_t base=be32(native_storage_span(&g->storage,PAGE0_PLANE_TABLE+16*page+4*component,4));
        if(base>sizeof g->storage.buffers-40*200) {
            fputs("Indexed screen component outside buffer storage\n",stderr);abort();
        }
        o->components[page][component]=base;
        if(base<o->first_component) o->first_component=base;
        if(base+40*200>o->end_components) o->end_components=base+40*200;
    }
    for(unsigned i=0;i<5;++i) if(!owners[i]) {owners[i]=o;g->chunky=o;return;}
    fputs("Too many indexed graphics owners\n",stderr);abort();
}
void native_chunky_detach(NativeChunky *o) {
    for(unsigned i=0;i<5;++i) if(owners[i]==o) owners[i]=NULL;
    if(active==o) active=NULL;
}
void native_chunky_copy(NativeChunky *to,const NativeChunky *from) {
    if(!to || !from) {fputs("Indexed presentation owner is missing\n",stderr);abort();}
    amiga_runtime_copy(to->pages,from->pages,sizeof to->pages);
    amiga_runtime_copy(to->materials,from->materials,sizeof to->materials);
    native_chunky_changed(to,0);native_chunky_changed(to,1);
}
static int resolve(uint32_t address,unsigned *page,unsigned *component,unsigned *offset) {
    if(!active || address<active->first_component || address>=active->end_components) return 0;
    for(unsigned p=0;p<2;++p) for(unsigned c=0;c<4;++c) {
        const uint32_t base=active->components[p][c];
        if(address>=base && address-base<40*200) {*page=p;*component=1u<<(3-c);*offset=address-base;return 1;}
    }
    return 0;
}
int native_chunky_screen_range(uint32_t address,size_t bytes) {
    if(!active || !bytes) return 0;
    if(address>=active->end_components || (address<active->first_component && bytes<=active->first_component-address)) return 0;
    for(unsigned p=0;p<2;++p) for(unsigned c=0;c<4;++c) {
        const uint32_t base=active->components[p][c];
        if((address>=base || bytes>base-address) && (address<base || address-base<40*200)) {
            ++active->plane_accesses;return 1;
        }
    }
    return 0;
}
int native_chunky_skip_raster(uint32_t destination) {
    unsigned page,component,offset;
    return active && active->semantic_only && resolve(destination,&page,&component,&offset);
}
/* Expand a source nibble to four big-endian indexed pixel lanes. These are
 * arithmetic masks, not art: the original blitter/CPU bit writes still choose
 * every changed component. Process four pixels without a per-pixel branch. */
#define SPREAD_FOUR(c) {0,0x00000001u*(c),0x00000100u*(c),0x00000101u*(c), \
    0x00010000u*(c),0x00010001u*(c),0x00010100u*(c),0x00010101u*(c), \
    0x01000000u*(c),0x01000001u*(c),0x01000100u*(c),0x01000101u*(c), \
    0x01010000u*(c),0x01010001u*(c),0x01010100u*(c),0x01010101u*(c)}
static const uint32_t spread_four[5][16]={SPREAD_FOUR(1u),SPREAD_FOUR(2u),
    SPREAD_FOUR(4u),SPREAD_FOUR(8u),SPREAD_FOUR(255u)};
#undef SPREAD_FOUR
static const uint8_t nibble_pixels[16]={0,1,1,2,1,2,2,3,1,2,2,3,2,3,3,4};
static inline uint32_t load_four(const uint8_t *p) {
#if defined(FA18_AMIGA) && defined(__VBCC__) && defined(__M68K__)
    return native_storage_load32(p);
#else
    return (uint32_t)p[0]<<24|(uint32_t)p[1]<<16|(uint32_t)p[2]<<8|p[3];
#endif
}
static inline void store_four(uint8_t *p,uint32_t value) {
#if defined(FA18_AMIGA) && defined(__VBCC__) && defined(__M68K__)
    native_storage_store32(p,value);
#else
    p[0]=(uint8_t)(value>>24);p[1]=(uint8_t)(value>>16);
    p[2]=(uint8_t)(value>>8);p[3]=(uint8_t)value;
#endif
}
static inline int span_four(uint8_t *materials,uint8_t *pixels,const uint32_t *bits,unsigned mask,unsigned value) {
    const uint32_t material=(load_four(materials)&~bits[mask])|bits[value&mask];
    const uint32_t before=load_four(pixels),covered=spread_four[4][mask];
    /* Uncovered pixels can have distance shading different from materials.
     * Preserve those displayed bytes rather than publishing their materials. */
    const uint32_t after=(before&~covered)|(material&covered);
    store_four(materials,material);store_four(pixels,after);
    return before!=after;
}
int native_chunky_span(uint32_t address,uint32_t coverage,uint32_t ink,unsigned bytes) {
    unsigned page,component,offset;
    if(!resolve(address,&page,&component,&offset)) return 0;
    if(active->semantic_only) return 1;
    int changed=0;
    const unsigned plane=component==8?3:component==4?2:component==2?1:0;
    const uint32_t *bits=spread_four[plane];
    uint8_t *materials=active->materials[page]+offset*8,*pixels=active->pages[page]+offset*8;
    for(unsigned byte=0;byte<bytes && offset+byte<40*200;++byte) {
        const unsigned shift=8*(bytes-1-byte);
        const uint8_t mask=(uint8_t)(coverage>>shift),value=(uint8_t)(ink>>shift);
        if(mask&0xf0u) changed|=span_four(materials,pixels,bits,mask>>4,value>>4);
        if(mask&15u) changed|=span_four(materials+4,pixels+4,bits,mask&15u,value&15u);
        active->writes+=nibble_pixels[mask>>4]+nibble_pixels[mask&15u];
        materials+=8;pixels+=8;
    }
    if(changed) native_chunky_changed(active,page);
    return 1;
}
int native_chunky_read(uint32_t address,unsigned bytes,uint32_t *bits) {
    unsigned page,component,offset;
    if(!resolve(address,&page,&component,&offset)) return 0;
    uint32_t value=0;
    for(unsigned byte=0;byte<bytes;++byte) {
        uint8_t v=0;
        if(offset+byte<40*200) for(unsigned bit=0;bit<8;++bit)
            if(active->materials[page][(offset+byte)*8+bit]&component) v|=(uint8_t)(0x80u>>bit);
        value=(value<<8)|v;
    }
    *bits=value;return 1;
}
void native_chunky_clear(void) {
    if(!active) return;
    memset(active->pages,0,sizeof active->pages);memset(active->materials,0,sizeof active->materials);
    native_chunky_changed(active,0);native_chunky_changed(active,1);
}
void native_chunky_publish(NativeFrontend *g) {
    if(!g->chunky || g->displayed_page>1) abort();
    NativeChunky *o=g->chunky;const unsigned page=g->displayed_page;
    if(o->published_valid && o->published_page==page && o->published_revision==o->revision[page]) return;
    amiga_runtime_copy(g->indices,o->pages[page],NATIVE_CHUNKY_BYTES);
    memset(g->indices+NATIVE_CHUNKY_BYTES,0,sizeof g->indices-NATIVE_CHUNKY_BYTES);
    o->published_valid=1;o->published_page=page;o->published_revision=o->revision[page];++o->publishes;
}
void native_chunky_world_target(NativeFrontend *g) {
    NativeChunky *o=g->chunky;NativeWidescreen *w=o->canvas;
    o->presented=g->presentation==NULL;
    w->width=320;w->target_indices=o->pages[rd_u16(DRAW_PAGE)];w->target_materials=o->materials[rd_u16(DRAW_PAGE)];
    /* The canvas raster writes these arrays directly, outside span()/bitmap(). */
    w->raster_suppressed=o->semantic_only ||
        (native_simulation_time_active() && !g->simulation_draw);
    if(!w->raster_suppressed) native_chunky_changed(o,rd_u16(DRAW_PAGE));
    memcpy(w->palette,g->palette,sizeof w->palette);w->atmosphere.enabled=g->fog_enabled;
    w->atmosphere.occluded=NULL;if(!w->raster_suppressed) ++o->worlds;
}
int native_chunky_bitmap(const uint32_t sources[4],uint32_t destination,unsigned words,unsigned rows,int stride) {
    unsigned page,component,offset,source_stride,source_offset,source_bytes;
    const uint8_t *pixels;
    if(!resolve(destination,&page,&component,&offset) || component!=8 ||
       !native_cockpit_indexed_image(sources,&pixels,&source_stride,&source_offset,&source_bytes) ||
       stride!=(int)source_stride || source_offset+(rows?rows-1:0)*source_stride+words*2>source_bytes) return 0;
    if(active->semantic_only) return 1;
    int changed=0;
    for(unsigned y=0;y<rows;++y) for(unsigned x=0;x<words*16;++x) {
        const unsigned dest=(offset+y*stride)*8+x;
        if(dest>=320*200) continue;
        const uint8_t colour=pixels[(source_offset+y*source_stride)*8+x]&15u;
        changed|=active->pages[page][dest]!=colour;
        active->materials[page][dest]=colour;active->pages[page][dest]=colour;
    }
    if(changed) native_chunky_changed(active,page);
    active->writes+=rows*words*16;return 1;
}
