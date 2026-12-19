#include "render/plane_bits.h"
#include "render/chunky.h"
#include "render/material_phase.h"
#include "render/m68k_memory.h"
#include "render/render_polygon.h"
#include "render/canvas_span.h"
#include "render/widescreen.h"
#include "game/frontend.h"
#include "game/globals.h"
#include "platform/runtime_memory.h"
#include "cockpit/cockpit_assets.h"
#include "game/game_vars.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include "game/game_image.h"

static NativeChunky *owners[5],*active;
static void changed_by(NativeChunky *o,unsigned page,unsigned count) {
    if(page>1) abort();
    if(!count) return;
    o->revision[page]+=count;
    /* Invalidate even if a 32-bit revision eventually wraps. */
    if(o->published_page==page) o->published_valid=0;
}
void native_chunky_changed(NativeChunky *o,unsigned page) {changed_by(o,page,1);}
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
    o->live=g==layout;
    o->first_component=UINT32_MAX;
    if(g!=layout) memcpy(g->storage.source+PAGE0_PLANE_TABLE-0xc00000u,
        layout->storage.source+PAGE0_PLANE_TABLE-0xc00000u,32);
    for(unsigned page=0;page<2;++page) for(unsigned component=0;component<4;++component) {
        const PlaneTable *planes=(const PlaneTable *)native_storage_span(&g->storage,PAGE0_PLANE_TABLE+16*page,16);
        const uint32_t base=native_address((uint32_t)(uintptr_t)planes->plane[component]);   /* the page's plane pointers (native) */
        if(base>sizeof g->storage.buffers-40*200) {
            fputs("Indexed screen component outside buffer storage\n",stderr);abort();
        }
        o->components[page][component]=base;
        if(base<o->first_component) o->first_component=base;
        if(base+40*200>o->end_components) o->end_components=base+40*200;
    }
    o->disjoint_components=1;
    for(unsigned i=0;i<8;++i) for(unsigned j=0;j<i;++j) {
        const uint32_t a=o->components[i/4][i%4],b=o->components[j/4][j%4];
        if(a<b+8000u && b<a+8000u) o->disjoint_components=0;
    }
    /* Most glyphs, HUD marks and lines repeatedly resolve these same eight
     * components. A block lookup identifies their candidate without walking
     * all eight ranges. A boundary shared by adjacent components is checked
     * against its precise extent, then falls back to the ordinary resolver. */
    if(o->disjoint_components) for(unsigned p=0;p<2;++p) for(unsigned c=0;c<4;++c) {
        const uint32_t base=o->components[p][c];
        const unsigned first=base>>NATIVE_CHUNKY_ADDRESS_SHIFT;
        const unsigned last=(base+7999u)>>NATIVE_CHUNKY_ADDRESS_SHIFT;
        for(unsigned i=first;i<=last;++i)o->component_lookup[i]=(uint8_t)(1+4*p+c);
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
/* Offset of a pointer inside the bound storage buffers, where the indexed screen
 * components live; UINT32_MAX for anything else (the source image, host memory). */
static uint32_t screen_offset(const void *pointer) {
    const uint8_t *buffers=native_storage_buffers,*bytes=pointer;
    if(!buffers || bytes<buffers || bytes>=buffers+0x80000u) return UINT32_MAX;
    return (uint32_t)(bytes-buffers);
}
static int resolve_offset(uint32_t address,unsigned *page,unsigned *component,unsigned *offset) {
    if(!active || address<active->first_component || address>=active->end_components) return 0;
    const unsigned match=active->component_lookup[address>>NATIVE_CHUNKY_ADDRESS_SHIFT];
    if(match) {
        const unsigned p=(match-1)>>2,c=(match-1)&3u;
        const uint32_t at=address-active->components[p][c];
        if(at<8000u) {*page=p;*component=8u>>c;*offset=at;return 1;}
    }
    for(unsigned p=0;p<2;++p) for(unsigned c=0;c<4;++c) {
        const uint32_t base=active->components[p][c];
        if(address>=base && address-base<40*200) {*page=p;*component=1u<<(3-c);*offset=address-base;return 1;}
    }
    return 0;
}
static int resolve(const void *pointer,unsigned *page,unsigned *component,unsigned *offset) {
    return resolve_offset(screen_offset(pointer),page,component,offset);
}
static int source_overlaps_image(const void *pointer,size_t bytes) {
    const uint32_t address=screen_offset(pointer);
    return address<active->end_components &&
        (address>=active->first_component || bytes>active->first_component-address);
}
enum { HUD_WORLD_ROWS=145 };
static inline int hidden_hud_span(unsigned page,unsigned offset,unsigned bytes) {
    return active->hud_skip_page==page+1 && offset<40u*HUD_WORLD_ROWS &&
        bytes<=40u*HUD_WORLD_ROWS-offset;
}
static inline int fresh_hud_pixels(unsigned page,unsigned end) {
    return active->hud_plane_table && active->hud_page==page && active->fresh_material_page==page+1 && active->live && active->presented &&
        end<=active->fresh_material_bytes;
}
static void hud_write_pixels(uint8_t *material,uint8_t *pixels,const uint16_t *positions,
    unsigned count,uint8_t colour) {
    if(!count)return;
#if defined(FA18_AMIGA) && defined(__GNUC__) && defined(__m68k__)
    uint32_t at;
    if(count>=16) {
        unsigned groups=(count>>2)-1;
        __asm__ volatile("moveq #0,%[at]\n\t1:\n\t.rept 4\n\t"
            "move.w (%[positions])+,%[at]\n\t"
            "move.b %[colour],(%[material],%[at].l)\n\t"
            "move.b %[colour],(%[pixels],%[at].l)\n\t.endr\n\tdbra %[groups],1b"
            : [positions] "+&a"(positions),[groups] "+&d"(groups),[at] "=&d"(at)
            : [material] "a"(material),[pixels] "a"(pixels),[colour] "d"(colour)
            : "cc","memory");
        count&=3u;
        if(!count)return;
    }
    --count;
    __asm__ volatile("moveq #0,%[at]\n\t"
        "1: move.w (%[positions])+,%[at]\n\t"
        "move.b %[colour],(%[material],%[at].l)\n\t"
        "move.b %[colour],(%[pixels],%[at].l)\n\t"
        "dbra %[count],1b"
        : [positions] "+&a"(positions),[count] "+&d"(count),[at] "=&d"(at)
        : [material] "a"(material),[pixels] "a"(pixels),[colour] "d"(colour)
        : "cc","memory");
#else
    for(unsigned i=0;i<count;++i)material[positions[i]]=pixels[positions[i]]=colour;
#endif
}
static void hud_copy_run(uint8_t *material,uint8_t *pixels,const uint8_t *source,unsigned bytes) {
#if defined(FA18_AMIGA) && defined(__GNUC__) && defined(__m68k__)
    while(bytes && ((uintptr_t)material&3u)) {*material++=*pixels++=*source++;--bytes;}
    unsigned longs=bytes>>2;
    if(longs>=8) {
        unsigned groups=(longs>>2)-1;uint32_t value;
        __asm__ volatile("1:\n\t.rept 4\n\tmove.l (%[source])+,%[value]\n\t"
            "move.l %[value],(%[material])+\n\tmove.l %[value],(%[pixels])+\n\t.endr\n\t"
            "dbra %[groups],1b"
            : [material] "+&a"(material),[pixels] "+&a"(pixels),[source] "+&a"(source),
              [groups] "+&d"(groups),[value] "=&d"(value) : : "cc","memory");
        longs&=3u;
    }
    if(longs) {
        uint32_t value;--longs;
        __asm__ volatile("1: move.l (%[source])+,%[value]\n\t"
            "move.l %[value],(%[material])+\n\tmove.l %[value],(%[pixels])+\n\t"
            "dbra %[longs],1b"
            : [material] "+&a"(material),[pixels] "+&a"(pixels),[source] "+&a"(source),
              [longs] "+&d"(longs),[value] "=&d"(value) : : "cc","memory");
    }
    for(unsigned tail=bytes&3u;tail;--tail)*material++=*pixels++=*source++;
#else
    memcpy(material,source,bytes);memcpy(pixels,source,bytes);
#endif
}
int native_chunky_hud_hidden(void) {
    return active && active->hud_plane_table && active->hud_plane_table==native_game_image.page_plane_table &&
        active->hud_skip_page==active->hud_page+1;
}
int native_chunky_hud_text_hidden(uint32_t rows,int x_origin) {
    /* A visible character starts within one plane row of text->rows. Its
     * five raster rows and four-byte word span must be wholly discarded. */
    return x_origin>=0 && x_origin<=40 && rows>=40 && rows<=40u*HUD_WORLD_ROWS-204u &&
        native_chunky_hud_hidden();
}
int native_chunky_hud_line_hidden(int x0,int y0,int x1,int y1) {
    const int bottom=y0>y1?y0:y1;
    return (unsigned)x0<320 && (unsigned)x1<320 && y0>=0 && y1>=0 &&
        bottom+(y0==y1)<HUD_WORLD_ROWS && native_chunky_hud_hidden();
}
void native_chunky_begin_hud(NativeChunky *o) {
    if(!o)return;
    o->hud_skip_page=0;
    o->hud_plane_table=NULL;
    /* HUD point primitives share the same draw-page table. Resolve its four
     * component addresses once, before the many single/pair/square marks. */
    const unsigned page=native_game_image.draw_page;
    if(o==active && o->disjoint_components && page<2) {
        const PlaneTable *table=(const PlaneTable *)native_game_image.page_plane_table;
        unsigned matches=0;
        for(unsigned c=0;c<4;++c)
            matches+=screen_offset(table->plane[c])==o->components[page][c];
        if(matches==4) {
            o->hud_plane_table=table;o->hud_page=page;o->hud_standard_pixel_masks=1;
            for(unsigned bit=0;bit<16;++bit)
                if(native_game_image.pixel_masks[bit]!=(0x8000u>>bit))o->hud_standard_pixel_masks=0;
        }
    }
    /* The stable cockpit's next fresh scene overwrites these rows. Never
     * suppress persistent panel cells or a changing cockpit viewport. */
    if(o->live && o->presented && o->canvas->raster_suppressed &&
       native_canvas_height(o->canvas)>=145 && !native_game_image.context_select &&
       !native_game_image.redraw_keep_state && !native_game_image.redraw_state_word &&
       !native_game_image.redraw_first)
        o->hud_skip_page=1u+native_game_image.draw_page;
}
void native_chunky_end_hud(NativeChunky *o) {
    if(o) {o->hud_skip_page=0;o->hud_plane_table=NULL;}
}
int native_chunky_screen_range(const void *pointer,size_t bytes) {
    const uint32_t address=screen_offset(pointer);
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
int native_chunky_skip_raster(const void *destination) {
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
#if defined(FA18_AMIGA) && ((defined(__VBCC__) && defined(__M68K__)) || (defined(__GNUC__) && defined(__m68k__)))
    return native_storage_load32(p);
#else
    return (uint32_t)p[0]<<24|(uint32_t)p[1]<<16|(uint32_t)p[2]<<8|p[3];
#endif
}
static inline void store_four(uint8_t *p,uint32_t value) {
#if defined(FA18_AMIGA) && ((defined(__VBCC__) && defined(__M68K__)) || (defined(__GNUC__) && defined(__m68k__)))
    native_storage_store32(p,value);
#else
    p[0]=(uint8_t)(value>>24);p[1]=(uint8_t)(value>>16);
    p[2]=(uint8_t)(value>>8);p[3]=(uint8_t)value;
#endif
}
static inline int publish_four(uint8_t *materials,uint8_t *pixels,uint32_t original,
    uint32_t material,uint32_t before,uint32_t after) {
    if(original!=material)store_four(materials,material);
    if(before==after)return 0;
    store_four(pixels,after);return 1;
}
static inline int span_four(uint8_t *materials,uint8_t *pixels,const uint32_t *bits,unsigned mask,unsigned value) {
    const uint32_t original=load_four(materials);
    const uint32_t material=(original&~bits[mask])|bits[value&mask];
    const uint32_t before=load_four(pixels),covered=spread_four[4][mask];
    /* Uncovered pixels can have distance shading different from materials.
     * Preserve those displayed bytes rather than publishing their materials. */
    const uint32_t after=(before&~covered)|(material&covered);
    return publish_four(materials,pixels,original,material,before,after);
}
int native_chunky_message_cells(const void *table,const uint8_t *const *glyphs,
    const uint16_t *positions,unsigned count,unsigned colour) {
    if(!active || !active->hud_plane_table || active->hud_plane_table!=table ||
       (colour!=1 && colour!=4 && colour!=8) || count>26)return 0;
    const unsigned page=active->hud_page;
    if((active->components[page][0]|active->components[page][1]|active->components[page][3])&1u)return 0;
    for(unsigned i=0;i<count;++i)
        if((positions[i]&3u) || positions[i]<145u*320u ||
           positions[i]>NATIVE_CHUNKY_BYTES-4u*320u-4u || source_overlaps_image(glyphs[i],5))return 0;
    if(active->semantic_only)return 1;
    const uint32_t *ink=spread_four[(colour>>1)-(colour>>3)];
    unsigned changed=0;
    for(unsigned i=0;i<count;++i) {
        uint8_t *m=active->materials[page]+positions[i],*p=active->pages[page]+positions[i];
        for(unsigned row=0;row<5;++row,m+=320,p+=320) {
            const uint32_t original=load_four(m),before=load_four(p);
            const uint32_t after=(original&~UINT32_C(0x0d0d0d00))|ink[glyphs[i][row]>>4&14u];
            const uint32_t shown=(before&255u)|(after&UINT32_C(0xffffff00));
            changed|=publish_four(m,p,original,after,before,shown);
        }
    }
    active->writes+=45u*count;changed_by(active,page,changed);return 1;
}
/* Sources are complete checked CPU views, disjoint from indexed pages.
 * Keep each word's change count while resolving the destination only once. */
int native_chunky_mask_rows(uint8_t *dest,const uint8_t *mask,const uint8_t *pattern,
    unsigned words,unsigned rows,int dest_row,int mask_row,int pattern_row,int word_step,int set) {
    unsigned page,component,offset;
    if(!resolve(dest,&page,&component,&offset) || !active->disjoint_components) return 0;
    if(active->semantic_only) return 1;
    if(dest_row < -65536 || dest_row > 65536 || !words || words>64 || !rows || rows>1024 || (word_step!=2 && word_step!=-2)) return 0;
    const int row=(int)(rows-1)*dest_row,word=(int)(words-1)*word_step;
    const int low=(row<0?row:0)+(word<0?word:0),high=(row>0?row:0)+(word>0?word:0)+2;
    if((int)offset+low<0 || (int)offset+high>8000) return 0;
    if(hidden_hud_span(page,(unsigned)((int)offset+low),(unsigned)(high-low)))return 1;
    const unsigned plane=component==8?3:component==4?2:component==2?1:0;
    const uint32_t *bits=spread_four[plane];
    NativeChunky *o=active;unsigned changed=0,writes=0;
    for(unsigned y=0;y<rows;++y) {
        const int to=(int)offset+(int)y*dest_row;
        uint8_t *m=o->materials[page]+8*to,*p=o->pages[page]+8*to;
        const uint8_t *a=mask+(int)y*mask_row,*b=pattern?pattern+(int)y*pattern_row:NULL;
        for(unsigned x=0;x<words;++x) {
            const int at=(int)x*word_step;
            unsigned value=plane_load(a+at);
            if(b) value&=plane_load(b+at);
            unsigned word_changed=0;
            for(unsigned g=0;g<4;++g) {
                const unsigned n=(value>>(12-4*g))&15u;
                if(n) {
                    word_changed|=span_four(m+8*at+4*g,p+8*at+4*g,bits,n,set?n:0);
                    writes+=nibble_pixels[n];
                }
            }
            changed+=word_changed;
        }
    }
    o->writes+=writes;changed_by(o,page,changed);return 1;
}
int native_chunky_bar(uint8_t *dest,unsigned words,unsigned rows,int stride,
    uint16_t first,uint16_t last,int set) {
    unsigned page,component,offset;
    if(!words || words>64 || !rows || rows>1024 || stride<0 ||
       !resolve(dest,&page,&component,&offset) || !active->disjoint_components ||
       (rows-1)*(unsigned)stride+2*words>8000u-offset)return 0;
    if(active->semantic_only || hidden_hud_span(page,offset,(rows-1)*(unsigned)stride+2*words))return 1;
    const uint32_t *bits=spread_four[(component>>1)-(component>>3)];
    /* Every row uses the same masks. Expand their covered four-pixel groups
     * once, including a shortened first/last word, and skip empty groups. */
    struct BarGroup {uint32_t keep,ink,coverage;unsigned offset;} groups[4*64];
    unsigned count=0,writes=0;
    for(unsigned x=0;x<words;++x) {
        unsigned mask=65535u;
        if(!x)mask&=first;
        if(x==words-1)mask&=last;
        for(unsigned g=0;g<4;++g) {
            const unsigned n=(mask>>(12-4*g))&15u;
            if(n) {
                groups[count++]=(struct BarGroup){~bits[n],set?bits[n]:0,spread_four[4][n],16*x+4*g};
                writes+=nibble_pixels[n];
            }
        }
    }
    unsigned changed=0;
    uint8_t *material=active->materials[page]+8*offset,*pixels=active->pages[page]+8*offset;
    for(unsigned y=0;y<rows;++y,material+=8*stride,pixels+=8*stride)for(unsigned g=0;g<count;++g) {
        const struct BarGroup *group=&groups[g];
        uint8_t *m=material+group->offset,*p=pixels+group->offset;
        const uint32_t original=load_four(m),after=(original&group->keep)|group->ink,before=load_four(p);
        const uint32_t shown=(before&~group->coverage)|(after&group->coverage);
        changed|=publish_four(m,p,original,after,before,shown);
    }
    active->writes+=writes*rows;changed_by(active,page,changed);return 1;
}
int native_chunky_span(uint8_t *address,uint32_t coverage,uint32_t ink,unsigned bytes) {
    unsigned page,component,offset;
    if(!resolve(address,&page,&component,&offset)) return 0;
    if(active->semantic_only) return 1;
    if(hidden_hud_span(page,offset,bytes))return 1;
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
#if (defined(FA18_AMIGA_RTG040) || defined(FA18_AMIGA_FAST_CORE)) && defined(__GNUC__)
/* Resolve the component once for the complete three-pixel glyph. Preserve
 * each original row's changed publication and every covered material byte. */
static int glyph3_at(const uint8_t *glyph,unsigned page,unsigned component,unsigned offset,int shift,int rows,int clear,int inverse) {
    const uint8_t *source=NULL;
    if(!clear) {
        if(source_overlaps_image(glyph,(unsigned)rows)) return 0;
        source=glyph;
    }
    if(active->semantic_only) return 1;
    if(hidden_hud_span(page,offset,(unsigned)(rows-1)*40+4))return 1;
    uint8_t *material=active->materials[page]+8*offset+shift;
    uint8_t *pixels=active->pages[page]+8*offset+shift;
    unsigned changes=0;
    /* A three-pixel glyph may finish exactly at the page boundary. Retain
     * the scalar path there rather than touching the next owner's byte. */
    if(8*offset+(unsigned)shift+320*(unsigned)(rows-1)+4<=64000u) {
        const uint32_t *bits=spread_four[(component>>1)-(component>>3)];
        const uint32_t cover=bits[14];
        for(int row=0;row<rows;++row) {
            unsigned ink=clear?0:source[row];if(inverse)ink^=0xe0u;
            uint8_t *m=material+320*row,*p=pixels+320*row;
            const uint32_t original=load_four(m),after=(original&~cover)|bits[(ink>>4)&14];
            const uint32_t before=load_four(p);
            const uint32_t shown=(before&0xffu)|(after&0xffffff00u);
            changes+=publish_four(m,p,original,after,before,shown);
        }
        active->writes+=3*(unsigned)rows;changed_by(active,page,changes);return 1;
    }
    for(int row=0;row<rows;++row) {
        unsigned ink=clear?0:source[row];if(inverse)ink^=0xe0u;
        uint8_t *m=material+320*row,*p=pixels+320*row;
        unsigned changed=0;
        for(unsigned dot=0;dot<3;++dot) {
            const uint8_t after=(uint8_t)((m[dot]&~component)|((ink&(0x80u>>dot))?component:0));
            changed|=p[dot]!=after;m[dot]=p[dot]=after;
        }
        changes+=changed;
    }
    active->writes+=3*(unsigned)rows;changed_by(active,page,changes);return 1;
}
int native_chunky_glyph3(const uint8_t *glyph,uint8_t *dest,int shift,int rows,int clear,int inverse) {
    unsigned page,component,offset;
    if(shift<0 || shift>29 || rows<=0 || rows>200 || !active || !active->disjoint_components ||
       !resolve(dest,&page,&component,&offset) || (unsigned)(rows-1)*40+4>8000-offset)return 0;
    return glyph3_at(glyph,page,component,offset,shift,rows,clear,inverse);
}
int native_chunky_hud_glyph3(const uint8_t *glyph,const void *table,unsigned plane,unsigned offset,
    int shift,int clear,int inverse) {
    if(!active || !active->hud_plane_table || active->hud_plane_table!=table ||
       plane>=4 || offset>8000u-164u || shift<0 || shift>15)return 0;
    return glyph3_at(glyph,active->hud_page,8u>>plane,offset,shift,5,clear,inverse);
}

/* Batch one checked component, retaining the original per-row publication.
 * Source glyph bits alone select the covered pixels, including clear mode. */
int native_chunky_glyph8(const uint8_t *glyph,uint8_t *dest,int shift,int rows,int draw) {
    unsigned page,component,offset;
    if(shift<0 || shift>24 || rows<=0 || rows>200 || !active || !active->disjoint_components ||
       !resolve(dest,&page,&component,&offset) || (unsigned)(rows-1)*40+4>8000-offset) return 0;
    if(source_overlaps_image(glyph,(unsigned)rows)) return 0;
    const uint8_t *source=glyph;
    if(active->semantic_only) return 1;
    if(hidden_hud_span(page,offset,(unsigned)(rows-1)*40+4))return 1;
    uint8_t *material=active->materials[page]+8*offset+shift;
    uint8_t *pixels=active->pages[page]+8*offset+shift;
    const uint32_t *bits=spread_four[(component>>1)-(component>>3)];
    unsigned changes=0,writes=0;
    for(int row=0;row<rows;++row) {
        const unsigned ink=source[row],high=ink>>4,low=ink&15u;
        uint8_t *m=material+320*row,*p=pixels+320*row;
        unsigned changed=0;
        if(high) changed|=span_four(m,p,bits,high,draw?high:0);
        if(low) changed|=span_four(m+4,p+4,bits,low,draw?low:0);
        changes+=changed;writes+=nibble_pixels[high]+nibble_pixels[low];
    }
    active->writes+=writes;changed_by(active,page,changes);return 1;
}
/* The source draws each component of the same glyph in turn. Compose those
 * four operations together, preserving high material bits and every
 * uncovered displayed pixel. This also leaves already-correct pixels alone. */
static inline int colour_glyph_group(uint8_t *m,uint8_t *p,unsigned bits,uint32_t ink) {
    const uint32_t cover=spread_four[4][bits],original=load_four(m),before=load_four(p);
    const uint32_t after=(original&~(cover&0x0f0f0f0fu))|(ink&cover);
    const uint32_t shown=(before&~cover)|(after&cover);
    return publish_four(m,p,original,after,before,shown);
}
static int colour_glyph_at(const uint8_t *glyph,unsigned page,unsigned offset,int shift,int rows,uint8_t colour) {
    if(active->semantic_only)return 1;
    if(hidden_hud_span(page,offset,(unsigned)(rows-1)*40+4))return 1;
    uint8_t *material=active->materials[page]+8*offset+shift;
    uint8_t *pixels=active->pages[page]+8*offset+shift;
    const uint32_t ink=0x01010101u*(colour&15u);
    unsigned changes=0,writes=0;
    for(int row=0;row<rows;++row) {
        const unsigned bits=glyph[row],high=bits>>4,low=bits&15u;
        uint8_t *m=material+320*row,*p=pixels+320*row;
        if(high)changes|=colour_glyph_group(m,p,high,ink);
        if(low)changes|=colour_glyph_group(m+4,p+4,low,ink);
        writes+=nibble_pixels[high]+nibble_pixels[low];
    }
    active->writes+=4*writes;changed_by(active,page,changes);return 1;
}
int native_chunky_glyph8_colour(const uint8_t *glyph,uint8_t *const destinations[4],
    int shift,int rows,uint8_t colour) {
    unsigned page,component,offset;
    if(shift<0 || shift>24 || rows<=0 || rows>200 || !active || !active->disjoint_components ||
       !resolve(destinations[0],&page,&component,&offset) || component!=8 ||
       (unsigned)(rows-1)*40+4>8000-offset || source_overlaps_image(glyph,(unsigned)rows))return 0;
    for(unsigned c=1;c<4;++c)
        if(screen_offset(destinations[c])!=active->components[page][c]+offset)return 0;
    return colour_glyph_at(glyph,page,offset,shift,rows,colour);
}
static inline NativeHudGlyph *cached_hud_glyph(const uint8_t *glyph,unsigned character) {
    /* Glyph masks have five immutable rows. Cache their exact covered
     * offsets and refresh the cache if the source bytes ever change. */
    NativeHudGlyph *cached=&active->hud_glyphs[character];
    const uint32_t pattern=load_four(glyph);
    if(cached->pattern!=pattern || cached->final_row!=glyph[4]) {
        unsigned count=0;
        for(unsigned row=0;row<5;++row)
            for(unsigned bit=0;bit<8;++bit)
                if(glyph[row]&(0x80u>>bit))cached->positions[count++]=(uint16_t)(320*row+bit);
        cached->pattern=pattern;cached->final_row=glyph[4];cached->count=(uint8_t)count;
    }
    return cached;
}
int native_chunky_hud_glyph8_colour(const uint8_t *glyph,unsigned character,const void *table,
    unsigned offset,int shift,uint8_t colour) {
    if(!active || !active->hud_plane_table || active->hud_plane_table!=table ||
       offset>8000u-164u || shift<0 || shift>15 || source_overlaps_image(glyph,5))return 0;
    const unsigned page=active->hud_page,start=8*offset+(unsigned)shift;
    if(active->semantic_only || hidden_hud_span(page,offset,164))return 1;
    if(character>=64 || !fresh_hud_pixels(page,start+4*320+8))
        return colour_glyph_at(glyph,page,offset,shift,5,colour);
    NativeHudGlyph *cached=cached_hud_glyph(glyph,character);
    hud_write_pixels(active->materials[page]+start,active->pages[page]+start,
        cached->positions,cached->count,colour&15u);
    active->writes+=4u*cached->count;return 1;
}

#if defined(FA18_AMIGA_RTG060)
enum { HUD_TEXT_RUNS=64,HUD_TEXT_RUN_PIXELS=120 };
typedef struct {
    const uint8_t *address;
    uint32_t pattern;
    uint8_t final_row,character;
} HudTextRunGlyph;
typedef struct {
    const NativeChunky *owner;
    const GameWord *layout;
    uint32_t key,rows,layout_words[3];
    int16_t column,x_origin;
    uint16_t count,extent;
    uint8_t valid,parity,ink,visible;
    HudTextRunGlyph glyphs[3];
    uint16_t positions[HUD_TEXT_RUN_PIXELS];
} HudTextRun;
static HudTextRun hud_text_runs[HUD_TEXT_RUNS];

/* The moving HUD tapes repeatedly show the same three digits at the same
 * positions. Retain their combined covered offsets only while the live
 * layout, glyph bytes, clipping, colour and page owner all still agree. */
static int hud_text_run_matches(const HudTextRun *run,const GameWord *layout,uint32_t key,
    uint32_t rows,int16_t column,int16_t origin,unsigned parity) {
    if(!run->valid || run->owner!=active || run->layout!=layout || run->key!=key ||
       run->rows!=rows || run->column!=column || run->x_origin!=origin || run->parity!=parity ||
       run->extent>active->fresh_material_bytes ||
       !native_m68k_equal_longs(run->layout_words,layout,3))return 0;
    for(unsigned i=0;i<run->visible;++i) {
        const HudTextRunGlyph *ref=&run->glyphs[i];
        const uint8_t *glyph=(const uint8_t *)native_game_image.small_glyphs+
            (int32_t)native_game_image.small_glyphs[ref->character];
        if(glyph!=ref->address || source_overlaps_image(glyph,5) ||
           load_four(glyph)!=ref->pattern || glyph[4]!=ref->final_row)return 0;
    }
    return 1;
}
int native_chunky_hud_text(const GameWord *layout,const uint8_t *chars,int count,
    int16_t column,int16_t x_origin,uint32_t rows,uint8_t colour) {
    if(!active || !active->hud_plane_table ||
       active->hud_plane_table!=native_game_image.page_plane_table ||
       !active->live || !active->presented ||
       active->fresh_material_page!=active->hud_page+1 || count<1 || count>6)return 0;
    const uintptr_t owner=(uintptr_t)active,array=(uintptr_t)layout,string=(uintptr_t)chars;
    if((array>=owner?array-owner<sizeof *active:owner-array<(unsigned)count*4u) ||
       (string>=owner?string-owner<sizeof *active:owner-string<(unsigned)count))return 0;
    const PlaneTable *table=(const PlaneTable *)active->hud_plane_table;
    const unsigned parity=(uintptr_t)table->plane[0]&1u;
    HudTextRun *run=NULL;uint32_t key=0;
    if(count==3) {
        key=(uint32_t)chars[0]<<24|(uint32_t)chars[1]<<16|(uint32_t)chars[2]<<8|colour;
        uint32_t hash=key^rows^(uint32_t)array^((uint32_t)(uint16_t)column<<16)^(uint16_t)x_origin;
        hash^=hash>>16;hash^=hash>>8;
        run=&hud_text_runs[hash&(HUD_TEXT_RUNS-1u)];
        if(hud_text_run_matches(run,layout,key,rows,column,x_origin,parity)) {
            if(!active->semantic_only) {
                const unsigned page=active->hud_page;
                hud_write_pixels(active->materials[page],active->pages[page],run->positions,run->count,run->ink);
                active->writes+=4u*run->count;
            }
            return 1;
        }
    }
    struct {uint16_t start;uint8_t character,colour;const uint8_t *glyph;} cells[6];
    unsigned visible=0;
    const int16_t across=(int16_t)(column*2);
    /* Resolve the live layout and original odd/clipped character policy
     * once, before publishing any fresh indexed glyph. */
    for(int i=0;i<count;++i) {
        const uint8_t ch=chars[i];
        const int16_t at=layout[2*i],left=(int16_t)(x_origin+across+at);
        if(ch==' ' || left<0 || left>=40)continue;
        const unsigned offset=rows+(uint32_t)(int32_t)(int16_t)(at+across);
        if(ch<0x20 || ch>=0x60 || offset>8000u-164u)return 0;
        if((uintptr_t)(table->plane[0]+offset)&1u)continue;
        const uint16_t mode=(uint16_t)layout[2*i+1];
        const unsigned start=8*offset+(mode>>12);
        if(start+4u*320u+8u>active->fresh_material_bytes)return 0;
        const uint8_t *glyph=(const uint8_t *)native_game_image.small_glyphs+
            (int32_t)native_game_image.small_glyphs[ch-0x20];
        if(source_overlaps_image(glyph,5))return 0;
        cells[visible].start=(uint16_t)start;
        cells[visible].character=(uint8_t)(ch-0x20);
        cells[visible].colour=mode&0xf0u?15u:colour&15u;
        cells[visible++].glyph=glyph;
    }
    if(active->semantic_only)return 1;
    const unsigned page=active->hud_page;
    uint8_t *material=active->materials[page],*pixels=active->pages[page];
    unsigned written=0;
    if(run) {
        const uint8_t ink=visible?cells[0].colour:colour&15u;
        unsigned compatible=1;
        for(unsigned i=0;i<visible;++i)if(cells[i].colour!=ink)compatible=0;
        if(compatible) {
            run->valid=0;run->owner=active;run->layout=layout;run->key=key;run->rows=rows;
            run->column=column;run->x_origin=x_origin;run->parity=(uint8_t)parity;
            run->ink=ink;run->visible=(uint8_t)visible;run->extent=0;
            memcpy(run->layout_words,layout,sizeof run->layout_words);
            for(unsigned i=0;i<visible;++i) {
                NativeHudGlyph *glyph=cached_hud_glyph(cells[i].glyph,cells[i].character);
                run->glyphs[i]=(HudTextRunGlyph){cells[i].glyph,glyph->pattern,glyph->final_row,cells[i].character};
                const unsigned extent=cells[i].start+4u*320u+8u;
                if(extent>run->extent)run->extent=(uint16_t)extent;
                for(unsigned k=0;k<glyph->count;++k)
                    run->positions[written++]=(uint16_t)(cells[i].start+glyph->positions[k]);
            }
            run->count=(uint16_t)written;run->valid=1;
            hud_write_pixels(material,pixels,run->positions,written,ink);
            active->writes+=4u*written;
            return 1;
        }
    }
    for(unsigned i=0;i<visible;++i) {
        NativeHudGlyph *glyph=cached_hud_glyph(cells[i].glyph,cells[i].character);
        hud_write_pixels(material+cells[i].start,pixels+cells[i].start,
            glyph->positions,glyph->count,cells[i].colour);
        written+=glyph->count;
    }
    active->writes+=4*written;return 1;
}
#endif

#endif

/* The indexed cache contains four-bit colours. Full mask words replace
 * every low nibble and publish the retained material high nibble too. */
#if defined(FA18_AMIGA) && defined(__VBCC__) && defined(__M68K__)
__regsused("d0/d1") static uint32_t panel_opaque(
    __reg("a0") uint8_t *material,__reg("a1") uint8_t *pixels,
    __reg("a2") const uint8_t *ink) =
    "\tmoveq\t#0,d1\n"
    "\tmove.l\t(0,a0),d0\n\tand.l\t#$f0f0f0f0,d0\n\tor.l\t(0,a2),d0\n"
    "\tcmp.l\t(0,a1),d0\n\tsne\td1\n\trol.l\t#8,d1\n"
    "\tmove.l\td0,(0,a0)\n\tmove.l\td0,(0,a1)\n"
    "\tmove.l\t(4,a0),d0\n\tand.l\t#$f0f0f0f0,d0\n\tor.l\t(4,a2),d0\n"
    "\tcmp.l\t(4,a1),d0\n\tsne\td1\n\trol.l\t#8,d1\n"
    "\tmove.l\td0,(4,a0)\n\tmove.l\td0,(4,a1)\n"
    "\tmove.l\t(8,a0),d0\n\tand.l\t#$f0f0f0f0,d0\n\tor.l\t(8,a2),d0\n"
    "\tcmp.l\t(8,a1),d0\n\tsne\td1\n\trol.l\t#8,d1\n"
    "\tmove.l\td0,(8,a0)\n\tmove.l\td0,(8,a1)\n"
    "\tmove.l\t(12,a0),d0\n\tand.l\t#$f0f0f0f0,d0\n\tor.l\t(12,a2),d0\n"
    "\tcmp.l\t(12,a1),d0\n\tsne\td1\n\trol.l\t#8,d1\n"
    "\tmove.l\td0,(12,a0)\n\tmove.l\td0,(12,a1)\n"
    "\tmove.l\td1,d0";
#else
static uint32_t panel_opaque_run(uint8_t *material,uint8_t *pixels,const uint8_t *ink,unsigned longs,int fresh) {
#if defined(FA18_AMIGA) && defined(__GNUC__) && defined(__m68k__)
    if(fresh) {
        /* All freshly painted material bytes are original colour indices.
         * The opaque panel replaces their complete four-bit colour. */
        uint32_t value;--longs;
        __asm__ volatile("1: move.l (%[ink])+,%[value]\n\t"
            "move.l %[value],(%[m])+\n\t"
            "move.l %[value],(%[p])+\n\t"
            "dbra %[longs],1b"
            : [m] "+&a"(material),[p] "+&a"(pixels),[ink] "+&a"(ink),
              [longs] "+&d"(longs),[value] "=&d"(value)
            : : "cc","memory");
        return 1;
    }
#else
    (void)fresh;
#endif
    unsigned changed=0;
    while(longs--) {
        const uint32_t prior=load_four(material),after=(prior&0xf0f0f0f0u)|load_four(ink);
        changed|=publish_four(material,pixels,prior,after,load_four(pixels),after);
        material+=4;pixels+=4;ink+=4;
    }
    return changed;
}
#endif
int native_chunky_panel_image(const uint8_t *mask,const uint8_t *const sources[4],uint8_t *const destinations[4],
    unsigned words,unsigned rows,int source_stride,int destination_stride) {
    unsigned page,component,offset;
    if(!resolve(destinations[0],&page,&component,&offset) || component!=8) return 0;
    for(unsigned c=1;c<4;++c) {
        if(active->disjoint_components) {
            if(screen_offset(destinations[c])!=active->components[page][c]+offset)return 0;
            continue;
        }
        unsigned p,bit,at;
        if(!resolve(destinations[c],&p,&bit,&at) || p!=page || bit!=(8u>>c) || at!=offset) return 0;
    }
    if(active->semantic_only) return 1;
    /* Rows must not overlap: the original walks each complete plane before
     * the next. Source aliases and unusual blits retain that scalar owner. */
    if(!words || !rows || words>64 || rows>1024 || source_stride<(int)(2*words) ||
       destination_stride<(int)(2*words)) return 0;
    const size_t source_bytes=(rows-1)*(unsigned)source_stride+2*words;
    if((rows-1)*(unsigned)destination_stride+2*words>8000u-offset ||
       source_overlaps_image(mask,source_bytes)) return 0;
    for(unsigned c=0;c<4;++c) if(source_overlaps_image(sources[c],source_bytes)) return 0;
    /* This static overlay lies inside the world viewport. A dropped world
     * does not dirty it, and a fresh world always paints its background. */
    if(active->hud_skip_page==page+1 &&
       offset+(rows-1)*(unsigned)destination_stride+2*words<=40u*native_canvas_height(active->canvas))return 1;
    const uint8_t *mask_data=mask,*image[4];
    for(unsigned c=0;c<4;++c) image[c]=sources[c];
    const uint8_t *indexed=NULL;const NativeFrameRun *runs;
    unsigned indexed_stride,indexed_offset,indexed_bytes;
    const int cached=native_cockpit_indexed_panel(sources,mask,&indexed,&runs,&indexed_stride,&indexed_offset,&indexed_bytes) &&
        (unsigned)source_stride==indexed_stride && source_bytes<=indexed_bytes-indexed_offset;
    const int fresh=fresh_hud_pixels(page,8*(offset+(rows-1)*(unsigned)destination_stride+2*words));
    if(cached && runs && fresh && indexed_stride==NATIVE_FRAME_WIDTH/8 &&
       indexed_offset%indexed_stride+2*words<=indexed_stride) {
        const unsigned source_left=8*(indexed_offset%indexed_stride),source_right=source_left+16*words;
        const unsigned source_row=indexed_offset/indexed_stride;
        unsigned written=0;
        for(unsigned y=0;y<rows;++y) {
            const NativeFrameRun run=runs[source_row+y];
            const unsigned left=run.left>source_left?run.left:source_left;
            const unsigned right=run.right<source_right?run.right:source_right;
            if(left>=right)continue;
            const unsigned at=8*(offset+y*(unsigned)destination_stride)+left-source_left;
            hud_copy_run(active->materials[page]+at,active->pages[page]+at,
                indexed+NATIVE_FRAME_WIDTH*(source_row+y)+left,right-left);
            written+=right-left;
        }
        active->writes+=4*written;return 1;
    }
    unsigned changes=0,writes=0;
    for(unsigned y=0;y<rows;++y) {
        const unsigned from=y*(unsigned)source_stride;
        uint8_t *materials=active->materials[page]+8*(offset+y*(unsigned)destination_stride);
        uint8_t *pixels=active->pages[page]+8*(offset+y*(unsigned)destination_stride);
        for(unsigned x=0;x<words;++x) {
            const unsigned at=from+2*x;
            const uint16_t a=(uint16_t)((unsigned)mask_data[at]<<8|mask_data[at+1]);
            if(cached) {
                if(!a) continue;
                if(a==65535u) {
#if defined(FA18_AMIGA) && defined(__VBCC__) && defined(__M68K__)
                    changes|=panel_opaque(materials+16*x,pixels+16*x,indexed+8*(indexed_offset+at))!=0;
                    writes+=64;continue;
#else
                    /* Most of the mask is a single opaque run per row.
                     * Walk its consecutive indexed longwords directly. */
                    unsigned run=1;
                    while(x+run<words && mask_data[at+2*run]==255u && mask_data[at+2*run+1]==255u)++run;
                    changes|=panel_opaque_run(materials+16*x,pixels+16*x,indexed+8*(indexed_offset+at),4*run,fresh)!=0;
                    writes+=64*run;x+=run-1;continue;
#endif
                }
                for(unsigned g=0;g<4;++g) {
                    const unsigned n=(a>>(12-4*g))&15u;
                    if(!n) continue;
                    uint8_t *m=materials+16*x+4*g,*p=pixels+16*x+4*g;
                    const uint32_t material=load_four(m),before=load_four(p);
                    const uint32_t ink=load_four(indexed+8*(indexed_offset+at)+4*g)&0x0f0f0f0fu;
                    const uint32_t cover=spread_four[4][n];
                    const uint32_t after=(material&~(cover&0x0f0f0f0fu))|(ink&cover);
                    const uint32_t shown=(before&~cover)|(after&cover);
                    changes|=publish_four(m,p,material,after,before,shown);
                    writes+=4*nibble_pixels[n];
                }
                continue;
            }
            uint16_t ink[4];unsigned any=a;
            for(unsigned c=0;c<4;++c) {
                ink[c]=(uint16_t)((unsigned)image[c][at]<<8|image[c][at+1]);any|=ink[c];
            }
            if(!any) continue;
            /* $0FCE: clear A in every component, then OR the four B planes.
             * The last covered plane publishes the final material byte. */
            for(unsigned g=0;g<4;++g) {
                const unsigned shift=12-4*g,n=(a>>shift)&15u;
                const unsigned i0=(ink[0]>>shift)&15u,i1=(ink[1]>>shift)&15u;
                const unsigned i2=(ink[2]>>shift)&15u,i3=(ink[3]>>shift)&15u;
                const unsigned coverage=n|i0|i1|i2|i3;
                if(!coverage) continue;
                uint8_t *m=materials+16*x+4*g,*p=pixels+16*x+4*g;
                const uint32_t material=load_four(m),before=load_four(p);
                const uint32_t colour=spread_four[3][i0]|spread_four[2][i1]|spread_four[1][i2]|spread_four[0][i3];
                const uint32_t after=(material&~(spread_four[4][n]&0x0f0f0f0fu))|colour;
                const uint32_t cover=spread_four[4][coverage],shown=(before&~cover)|(after&cover);
                changes|=publish_four(m,p,material,after,before,shown);
                writes+=nibble_pixels[n|i0]+nibble_pixels[n|i1]+nibble_pixels[n|i2]+nibble_pixels[n|i3];
            }
        }
    }
    active->writes+=writes;changed_by(active,page,changes);return 1;
}
#if defined(FA18_AMIGA_RTG060) && defined(__GNUC__) && defined(__m68k__)
static unsigned fill_panel_rectangle(uint8_t *material,uint8_t *display,unsigned words,
    unsigned rows,uint32_t ink) {
    const unsigned groups=words-1,skip=320u-16u*words;
    unsigned remaining,row_count=rows-1,original,after,changed=0;
    /* The panned cockpit side fills preserve source high nibbles. Keep
     * each small row in the CPU loop and publish only changed longs. */
    __asm__ volatile(
        "1: move.l %[groups],%[remaining]\n2:\n\t.rept 4\n\t"
        "move.l (%[material])+,%[original]\n\tmove.l %[original],%[after]\n\t"
        "andi.l #0xf0f0f0f0,%[after]\n\tor.l %[ink],%[after]\n\t"
        "cmp.l %[original],%[after]\n\tbeq.s 3f\n\tmove.l %[after],-4(%[material])\n3:\n\t"
        "cmp.l (%[display])+,%[after]\n\tbeq.s 4f\n\t"
        "move.l %[after],-4(%[display])\n\tmoveq #1,%[changed]\n4:\n\t"
        ".endr\n\tdbra %[remaining],2b\n\t"
        "adda.l %[skip],%[material]\n\tadda.l %[skip],%[display]\n\t"
        "dbra %[rows],1b"
        : [material] "+&a"(material),[display] "+&a"(display),[rows] "+&d"(row_count),
          [remaining] "=&d"(remaining),[original] "=&d"(original),[after] "=&d"(after),
          [changed] "+&d"(changed)
        : [groups] "d"(groups),[skip] "a"(skip),[ink] "d"(ink) : "cc","memory");
    return changed;
}
int native_panel_fill_check(void) {
    uint8_t material[3204],display[3204],expected_material[3204],expected_display[3204];
    uint32_t random=0x6b9be721u;
    for(unsigned trial=0;trial<512;++trial) {
        const unsigned words=1+trial%20u,rows=1+(trial/20u)%10u,offset=trial&3u;
        const unsigned colour=trial&15u;
        for(unsigned i=0;i<sizeof material;++i) {
            random=random*1664525u+1013904223u;material[i]=(uint8_t)(random>>16);
            random=random*1664525u+1013904223u;display[i]=trial&4u?(uint8_t)((material[i]&0xf0u)|colour):(uint8_t)(random>>16);
        }
        memcpy(expected_material,material,sizeof material);memcpy(expected_display,display,sizeof display);
        unsigned changed=0;
        for(unsigned y=0;y<rows;++y)for(unsigned x=0;x<words*16u;++x) {
            const unsigned at=offset+320u*y+x;
            const uint8_t value=(uint8_t)((material[at]&0xf0u)|colour);
            changed|=display[at]!=value;
            expected_material[at]=expected_display[at]=value;
        }
        if(fill_panel_rectangle(material+offset,display+offset,words,rows,native_canvas_byte_lanes(colour))!=changed ||
           memcmp(material,expected_material,sizeof material) || memcmp(display,expected_display,sizeof display))return 0;
    }
    return 1;
}
#endif
int native_chunky_panel_fill(uint8_t *const destinations[4],unsigned words,unsigned rows,uint8_t colour) {
    unsigned page,component,offset;
    if(!words || words>20 || !rows || rows>200 || !resolve(destinations[0],&page,&component,&offset) ||
       component!=8 || (rows-1)*40+words*2>8000u-offset || !active->disjoint_components) return 0;
    for(unsigned c=1;c<4;++c)
        if(screen_offset(destinations[c])!=active->components[page][c]+offset)return 0;
    if(active->semantic_only)return 1;
    const uint32_t ink=0x01010101u*(colour&15u);
    unsigned changes=0;
#if defined(FA18_AMIGA_RTG060) && defined(__GNUC__) && defined(__m68k__)
    changes=fill_panel_rectangle(active->materials[page]+8*offset,active->pages[page]+8*offset,words,rows,ink);
#else
    for(unsigned y=0;y<rows;++y) {
        uint8_t *m=active->materials[page]+8*offset+320*y;
        uint8_t *p=active->pages[page]+8*offset+320*y;
        for(unsigned g=0;g<4*words;++g,m+=4,p+=4) {
            const uint32_t material=load_four(m),after=(material&0xf0f0f0f0u)|ink;
            changes|=publish_four(m,p,material,after,load_four(p),after);
        }
    }
#endif
    active->writes+=64*words*rows;changed_by(active,page,changes);return 1;
}
int native_chunky_line(uint8_t *const planes[4],const LineSetup *line,unsigned enabled,uint8_t colour) {
    if(!active) return 0;
    enabled&=15u;
    if(active->semantic_only || !enabled) return 1;
    unsigned page=0,offset=0;
    for(unsigned c=0;c<4;++c) {
        unsigned p,bit,at;
        const uint32_t base=screen_offset(planes[c]);
        const uint32_t start=(base+(uint32_t)line->offset)&~1u;
        if(c && active->disjoint_components) {
            if(base==UINT32_MAX || start!=active->components[page][c]+offset)return 0;
            continue;
        }
        if(base==UINT32_MAX || !resolve_offset(start,&p,&bit,&at) || bit!=(8u>>c) || (c && (p!=page || at!=offset))) return 0;
        page=p;offset=at;
    }
    const int direction=(line->con1&(line->x_major?0x04u:0x08u))?-1:1;
    unsigned dots=line->size>>6;if(!dots) dots=1024;
    const int first=(int)(offset*8)+(line->x&15);
    /* The two long vertical HUD frame edges have a constant raster step. */
    if(!line->x_major && (line->con1&0x40u) && line->error<0 && !line->step_minor) {
        const unsigned last=(unsigned)first+(dots-1)*320u;
        if(first<0 || last>=NATIVE_CHUNKY_BYTES)return 0;
        if(active->hud_skip_page==page+1 && last<320u*HUD_WORLD_ROWS)return 1;
        uint8_t *m=active->materials[page]+first,*p=active->pages[page]+first;
        if(enabled==15u && fresh_hud_pixels(page,last+1u)) {
            const uint8_t ink=(uint8_t)(colour&15u);
#if defined(FA18_AMIGA) && defined(__GNUC__) && defined(__m68k__)
            unsigned remaining=dots-1;
            __asm__ volatile("1: move.b %[ink],(%[m])\n\t"
                "move.b %[ink],(%[p])\n\t"
                "lea 320(%[m]),%[m]\n\tlea 320(%[p]),%[p]\n\t"
                "dbra %[remaining],1b"
                : [m] "+&a"(m),[p] "+&a"(p),[remaining] "+&d"(remaining)
                : [ink] "d"(ink) : "cc","memory");
#else
            for(unsigned dot=0;dot<dots;++dot,m+=320,p+=320)*m=*p=ink;
#endif
            active->writes+=4*dots;return 1;
        }
        const uint8_t keep=(uint8_t)~enabled,ink=(uint8_t)(colour&enabled);
        unsigned changed=0;
        for(unsigned dot=0;dot<dots;++dot,m+=320,p+=320) {
            const uint8_t before=*m,after=(uint8_t)((before&keep)|ink);
            if(before!=after)*m=after;
            if(*p!=after) {*p=after;changed=1;}
        }
        active->writes+=dots*nibble_pixels[enabled];changed_by(active,page,changed);return 1;
    }
    /* A negative constant error on an x-major line never advances its row.
     * The original word walk is a contiguous indexed run in either direction. */
    if(line->x_major && (line->con1&0x40u) && line->error<0 && !line->step_minor) {
        const int low=first+(direction<0?-(int)(dots-1):0);
        if(low<0 || (unsigned)low>NATIVE_CHUNKY_BYTES-dots) return 0;
        if(active->hud_skip_page==page+1 && (unsigned)low+dots<=320u*HUD_WORLD_ROWS)return 1;
        uint8_t *m=active->materials[page]+low,*p=active->pages[page]+low;
        if(enabled==15u && fresh_hud_pixels(page,(unsigned)low+dots)) {
            const uint32_t ink=native_canvas_byte_lanes(colour&15u);
            native_canvas_fill_span(m,dots,ink);native_canvas_fill_span(p,dots,ink);
            active->writes+=4*dots;return 1;
        }
        unsigned remaining=dots,changes=0;
        const uint32_t mask=0x01010101u*enabled,ink=0x01010101u*(colour&enabled);
        while(remaining>=4) {
            const uint32_t after=(load_four(m)&~mask)|ink,before=load_four(p);
            changes|=before!=after;store_four(m,after);store_four(p,after);
            m+=4;p+=4;remaining-=4;
        }
        while(remaining--) {
            const uint8_t after=(uint8_t)((*m&~enabled)|(colour&enabled));
            changes|=*p!=after;*m++=*p++=after;
        }
        active->writes+=dots*nibble_pixels[enabled];changed_by(active,page,changes);return 1;
    }
    /* Every dot advances X by at most one and Y by at most one row. A
     * conservative interval proves ordinary walks before touching pixels;
     * only a possible page spill needs the exact scalar validation pass. */
    const int axis=line->x_major?direction:320,both=320+direction;
    int low=first+(direction<0?-(int)(dots-1):0);
    unsigned high=(unsigned)first+(dots-1)*(320u+(direction>0?1u:0u));
    if(low<0 || high>=NATIVE_CHUNKY_BYTES ||
       (active->hud_skip_page==page+1 && high>=320u*HUD_WORLD_ROWS) ||
       (enabled==15u && active->fresh_material_page==page+1 && high>=active->fresh_material_bytes)) {
        /* Ordinary setup_line has a bounded signed error and advances the
         * minor coordinate at most 'minor' times during all major steps.
         * This tighter bound avoids a complete validation walk for long
         * shallow cockpit lines. Retain validation for arbitrary setups. */
        const int major=line->x_major?line->dx:line->rows;
        const int minor=line->x_major?line->rows:line->dx;
        if(major>=0 && major<=320 && minor>=0 && minor<=major &&
           dots<=(unsigned)major+1u && line->step_minor==4*minor &&
           line->step_both==4*(minor-major) && line->error==4*minor-2*major &&
           ((line->con1&0x40u)!=0)==(line->error<0)) {
            const unsigned x_steps=line->x_major?dots-1u:(unsigned)minor;
            const unsigned y_steps=line->x_major?(unsigned)minor:dots-1u;
            low=first+(direction<0?-(int)x_steps:0);
            high=(unsigned)first+320u*y_steps+(direction>0?x_steps:0u);
        }
        if(low<0 || high>=NATIVE_CHUNKY_BYTES) {
            int at=first,negative=(line->con1&0x40u)!=0;
            int16_t error=line->error;
            for(unsigned dot=0;dot<dots;++dot) {
                if((unsigned)at>=NATIVE_CHUNKY_BYTES)return 0;
                at+=negative?axis:both;
                error=(int16_t)(error+(negative?line->step_minor:line->step_both));
                negative=error<0;
            }
        }
    }
    if(active->hud_skip_page==page+1 && low>=0 && high<320u*HUD_WORLD_ROWS)return 1;
    uint8_t *m=active->materials[page]+first,*p=active->pages[page]+first;
#if defined(FA18_AMIGA) && defined(__GNUC__) && defined(__m68k__)
    /* A fresh material page has four-bit indices. For a complete-colour
     * HUD stroke, the validated signed-error walk can publish both bytes
     * directly, including diagonal lines. */
    if(enabled==15u && low>=0 && high<NATIVE_CHUNKY_BYTES && fresh_hud_pixels(page,high+1u) &&
       ((line->con1&0x40u)!=0)==(line->error<0)) {
        unsigned remaining=dots-1;int error=line->error;
        const unsigned ink=colour&15u;
        __asm__ volatile("1: move.b %[ink],(%[m])\n\tmove.b %[ink],(%[p])\n\t"
            "tst.w %[error]\n\tbmi.s 2f\n\t"
            "adda.l %[both],%[m]\n\tadda.l %[both],%[p]\n\tadd.w %[step_both],%[error]\n\tbra.s 3f\n"
            "2: adda.l %[axis],%[m]\n\tadda.l %[axis],%[p]\n\tadd.w %[step_minor],%[error]\n"
            "3: dbra %[remaining],1b"
            : [m] "+&a"(m),[p] "+&a"(p),[error] "+&d"(error),[remaining] "+&d"(remaining)
            : [ink] "d"(ink),[axis] "d"(axis),[both] "d"(both),
              [step_minor] "d"((int)line->step_minor),[step_both] "d"((int)line->step_both)
            : "cc","memory");
        active->writes+=4*dots;return 1;
    }
#endif
    const uint8_t keep=(uint8_t)~enabled,ink=(uint8_t)(colour&enabled);
    unsigned changes=0;
    int negative=(line->con1&0x40u)!=0;
    int16_t error=line->error;
    for(unsigned dot=0;;++dot) {
        const uint8_t after=(uint8_t)((*m&keep)|ink);
        changes|=*p!=after;*m=*p=after;
        if(dot+1==dots)break;
        const int step=negative?axis:both;
        m+=step;p+=step;
        error=(int16_t)(error+(negative?line->step_minor:line->step_both));
        negative=error<0;
    }
    active->writes+=dots*nibble_pixels[enabled];changed_by(active,page,changes);
    return 1;
}
int native_chunky_read(const uint8_t *address,unsigned bytes,uint32_t *bits) {
    unsigned page,component,offset;
    if(!resolve(address,&page,&component,&offset)) return 0;
    native_material_sync();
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
    extern int native_exact_raster;
    o->presented=!native_exact_raster;
    o->fresh_material_bytes=0;o->fresh_material_page=0;
    w->width=320;w->target_indices=o->pages[native_game_image.draw_page];w->target_materials=o->materials[native_game_image.draw_page];
    /* The canvas raster writes these arrays directly, outside span()/bitmap(). */
    w->raster_suppressed=o->semantic_only ||
        (native_simulation_time_active() && !g->simulation_draw);
    if(!w->raster_suppressed) native_chunky_changed(o,native_game_image.draw_page);
    memcpy(w->palette,g->palette,sizeof w->palette);w->atmosphere.enabled=g->fog_enabled;
    w->atmosphere.occluded=NULL;if(!w->raster_suppressed) ++o->worlds;
}
static int copy_dirty_blocks(uint8_t *destination,const uint8_t *source,unsigned count) {
    unsigned first=0,end=0;
    int changed=0;
    /* Compare bounded blocks, then combine consecutive dirty blocks into
     * one Fast RAM copy. The artwork and indexed page owners are disjoint. */
    for(unsigned at=0;at<count;) {
        const unsigned bytes=count-at<256u?count-at:256u;
#if defined(FA18_AMIGA) && defined(__GNUC__) && defined(__m68k__)
        const int same=native_m68k_equal_longs(destination+at,source+at,bytes>>2);
#else
        const int same=!memcmp(destination+at,source+at,bytes);
#endif
        if(!same) {
            if(first==end)first=at;
            end=at+bytes;changed=1;
        } else if(first!=end) {
            amiga_runtime_copy(destination+first,source+first,end-first);first=end;
        }
        at+=bytes;
    }
    if(first!=end)amiga_runtime_copy(destination+first,source+first,end-first);
    return changed;
}
static int copy_bitmap_pixels(uint8_t *display,uint8_t *material,const uint8_t *source,unsigned count) {
    copy_dirty_blocks(material,source,count);
    return copy_dirty_blocks(display,source,count);
}
int native_chunky_bitmap(const uint8_t *const sources[4],uint8_t *destination,unsigned words,unsigned rows,int stride) {
    extern int native_exact_raster;
    unsigned page,component,offset,source_stride,source_offset,source_bytes;
    if(native_exact_raster) return 0; /* lockstep replays the original's panel blits */
    const uint8_t *pixels;
    if(!resolve(destination,&page,&component,&offset) || component!=8 ||
       !native_cockpit_indexed_image(sources,&pixels,&source_stride,&source_offset,&source_bytes) ||
       stride!=(int)source_stride || source_offset+(rows?rows-1:0)*source_stride+words*2>source_bytes) return 0;
    if(active->semantic_only) return 1;
    int changed=0;
    if(words*2==source_stride) {
        /* The complete, unpanned cockpit is one contiguous indexed image.
         * Update its displayed and material owners with one bulk copy each. */
        unsigned count=rows*words*16;
        if(count>320*200-offset*8) count=320*200-offset*8;
        changed=copy_bitmap_pixels(active->pages[page]+offset*8,active->materials[page]+offset*8,
            pixels+source_offset*8,count);
    } else for(unsigned y=0;y<rows;++y) {
        const unsigned dest=(offset+y*stride)*8;
        if(dest>=320*200) continue;
        unsigned count=words*16;
        if(count>320*200-dest) count=320*200-dest;
        const uint8_t *source=pixels+(source_offset+y*source_stride)*8;
        uint8_t *material=active->materials[page]+dest,*display=active->pages[page]+dest;
        /* Panned/cropped rectangles retain their original row stride. */
        changed|=copy_bitmap_pixels(display,material,source,count);
    }
    if(changed) native_chunky_changed(active,page);
    active->writes+=rows*words*16;return 1;
}

static int points_at(unsigned page,unsigned offset,uint16_t mask,unsigned rows,
    unsigned enabled,uint8_t colour,int toggle) {
    enabled&=15u;
    if(active->semantic_only || !enabled || !mask) return 1;
    if(hidden_hud_span(page,offset,(rows-1)*40+2))return 1;
    const int fresh=enabled==15u && !toggle && fresh_hud_pixels(page,8*(offset+(rows-1)*40+2));
    /* Locate only the covered bits; ordinary marks touch one or two pixels. */
#if !defined(__GNUC__) || !defined(__m68k__)
    static const uint8_t first_bit[16]={0,3,2,2,1,1,1,1,0,0,0,0,0,0,0,0};
#endif
    unsigned changed=0,writes=0;
    for(unsigned row=0;row<rows;++row) {
        uint8_t *m=active->materials[page]+(offset+40*row)*8,*p=active->pages[page]+(offset+40*row)*8;
        uint16_t pending=mask;
        while(pending) {
#if defined(__GNUC__) && defined(__m68k__)
            const unsigned bit=(unsigned)__builtin_clz((uint32_t)pending)-16u;
            pending=(uint16_t)(pending&~(0x8000u>>bit));
#else
            unsigned bit=0;uint16_t high=pending;
            if(!(high&0xff00u)) {high=(uint16_t)(high<<8);bit=8;}
            if(!(high&0xf000u)) {high=(uint16_t)(high<<4);bit+=4;}
            bit+=first_bit[high>>12];pending=(uint16_t)(pending&~(0x8000u>>bit));
#endif
            if(fresh)m[bit]=p[bit]=colour&15u;
            else {
                const uint8_t after=toggle?(uint8_t)(m[bit]^enabled):(uint8_t)((m[bit]&~enabled)|(colour&enabled));
                if(m[bit]!=after)m[bit]=after;
                if(p[bit]!=after) {p[bit]=after;changed=1;}
            }
            ++writes;
        }
    }
    active->writes+=writes*nibble_pixels[enabled];changed_by(active,page,changed);return 1;
}
int native_chunky_points(uint8_t *const planes[4],uint16_t mask,unsigned rows,unsigned enabled,uint8_t colour,int toggle) {
    if(!active || !active->disjoint_components || !rows || rows>2) return 0;
    unsigned page,component,offset;
    if(!resolve(planes[0],&page,&component,&offset) || component!=8 ||
       offset+(rows-1)*40+2>8000) return 0;
    for(unsigned c=1;c<4;++c) if(screen_offset(planes[c])!=active->components[page][c]+offset) return 0;
    return points_at(page,offset,mask,rows,enabled,colour,toggle);
}
int native_chunky_hud_points(const void *table,unsigned offset,uint16_t mask,unsigned rows,
    unsigned enabled,uint8_t colour,int toggle) {
    if(!active || !active->hud_plane_table || active->hud_plane_table!=table ||
       !rows || rows>2 || offset>8000u-2u-(rows-1)*40u) return 0;
    const unsigned page=active->hud_page;
    enabled&=15u;
    if(active->semantic_only || !enabled || !mask || hidden_hud_span(page,offset,(rows-1)*40+2))return 1;
#if defined(FA18_AMIGA) && defined(__GNUC__) && defined(__m68k__)
    if(!toggle) {
        const unsigned bit=(unsigned)__builtin_clz((uint32_t)mask)-16u;
        const unsigned single=0x8000u>>bit;
        const int pair=mask!=single && mask==(0xc000u>>bit);
        if(mask==single || pair) {
            /* These are the ordinary point, pair and square masks. Work
             * directly on their contiguous one- or two-pixel groups. */
            uint8_t *m=active->materials[page]+8*offset+bit,*p=active->pages[page]+8*offset+bit;
            const unsigned ink=colour&enabled;
            const int fresh=enabled==15u && fresh_hud_pixels(page,8*(offset+(rows-1)*40+2));
            unsigned changed=0;
            if(pair) {
                const uint16_t keep=(uint16_t)(0x0101u*(255u-enabled)),put=(uint16_t)(0x0101u*ink);
                for(unsigned row=0;row<rows;++row,m+=320,p+=320) {
                    if(fresh) {native_storage_store16(m,put);native_storage_store16(p,put);}
                    else {
                        const uint16_t before=native_storage_load16(m),after=(uint16_t)((before&keep)|put);
                        if(before!=after)native_storage_store16(m,after);
                        if(native_storage_load16(p)!=after) {native_storage_store16(p,after);changed=1;}
                    }
                }
            } else for(unsigned row=0;row<rows;++row,m+=320,p+=320) {
                if(fresh)*m=*p=(uint8_t)ink;
                else {
                    const uint8_t before=*m,after=(uint8_t)((before&~enabled)|ink);
                    if(before!=after)*m=after;
                    if(*p!=after) {*p=after;changed=1;}
                }
            }
            active->writes+=(pair?2u:1u)*rows*nibble_pixels[enabled];changed_by(active,page,changed);return 1;
        }
    }
#endif
    return points_at(page,offset,mask,rows,enabled,colour,toggle);
}
static int hud_full_colour_points(void) {
    return active && active->hud_plane_table && active->hud_plane_table==native_game_image.page_plane_table &&
        active->hud_standard_pixel_masks && native_game_image.line_style==0x000fffffu;
}
#if defined(FA18_AMIGA_RTG060) && defined(__GNUC__)
int native_chunky_hud_lights(int x,int y,const uint8_t colours[5]) {
    if(!hud_full_colour_points() || !active->presented || x<1 || x+12>=320 ||
       y<145 || y+4>=200 || (active->fresh_material_page==active->hud_page+1 &&
       active->fresh_material_bytes>320u*(unsigned)y))return 0;
    static const uint8_t columns[]={0,2,5,7,5,7,0,2,10,12};
    uint16_t offsets[10];uint8_t widths[10];
    /* Validate every original square mask before modifying either page.
     * A word-boundary mask may cover a different number of pixels. */
    for(unsigned i=0;i<10;++i) {
        const unsigned column=(unsigned)x+columns[i];
        const uint16_t mask=native_game_image.pair_masks[column&15u];
        if(!mask)return 0;
        const unsigned first=(unsigned)__builtin_clz((uint32_t)mask)-16u;
        if(mask==(0x8000u>>first))widths[i]=1;
        else if(first<15 && mask==(0xc000u>>first))widths[i]=2;
        else return 0;
        const unsigned row_x=(column&~15u)+first;
        if(row_x+widths[i]>320)return 0;
        offsets[i]=(uint16_t)(320u*(unsigned)(y+(i>=4?3:0))+row_x);
    }
    if(active->semantic_only)return 1;
    const unsigned page=active->hud_page;
    unsigned changed=0,writes=0;
    for(unsigned i=0;i<10;++i) {
        const uint8_t colour=colours[i>>1];
        const unsigned offset=offsets[i];
        unsigned width=widths[i];
        if(!(i&1u) && offsets[i+1]==offset+width && width+widths[i+1]==4) {
            width=4;++i;
        }
        uint8_t *m=active->materials[page]+offset,*p=active->pages[page]+offset;
        const uint32_t ink=native_canvas_byte_lanes(colour);
        for(unsigned row=0;row<2;++row,m+=320,p+=320) {
            if(width==4) {
                const uint32_t before=load_four(m),after=(before&0xf0f0f0f0u)|ink;
                changed|=publish_four(m,p,before,after,load_four(p),after);
            } else if(width==2) {
                const uint16_t before=native_storage_load16(m),after=(uint16_t)((before&0xf0f0u)|ink);
                if(before!=after)native_storage_store16(m,after);
                if(native_storage_load16(p)!=after) {native_storage_store16(p,after);changed=1;}
            } else {
                const uint8_t before=*m,after=(uint8_t)((before&0xf0u)|colour);
                if(before!=after)*m=after;
                if(*p!=after) {*p=after;changed=1;}
            }
        }
        writes+=8*width;
    }
    active->writes+=writes;changed_by(active,page,changed);return 1;
}
#endif
int native_chunky_hud_shape(const uint16_t *positions,unsigned count,unsigned base,unsigned extent,uint8_t colour) {
    if(!hud_full_colour_points() || base>NATIVE_CHUNKY_BYTES || extent>NATIVE_CHUNKY_BYTES-base)return 0;
    const unsigned page=active->hud_page;
    if(!fresh_hud_pixels(page,base+extent))return 0;
    if(active->semantic_only)return 1;
    hud_write_pixels(active->materials[page]+base,active->pages[page]+base,positions,count,colour&15u);
    active->writes+=4*count;return 1;
}
int native_chunky_hud_strokes(const uint16_t *positions,const NativeHudStroke *strokes,unsigned count,unsigned extent) {
    if(!hud_full_colour_points() || extent>NATIVE_CHUNKY_BYTES)return 0;
    const unsigned page=active->hud_page;
    if(active->semantic_only || (active->hud_skip_page==page+1 && extent<=320u*HUD_WORLD_ROWS))return 1;
    if(!fresh_hud_pixels(page,extent))return 0;
    unsigned written=0;
    for(unsigned i=0;i<count;++i) {
        const NativeHudStroke *stroke=&strokes[i];
        hud_write_pixels(active->materials[page],active->pages[page],positions+stroke->first,
            stroke->count,stroke->colour&15u);
        written+=stroke->count;
    }
    active->writes+=4*written;return 1;
}
int native_chunky_hud_pixels(const uint16_t *positions,unsigned count,uint8_t colour) {
    if(!hud_full_colour_points())return 0;
    unsigned end=0;
    for(unsigned i=0;i<count;++i) {
        if(positions[i]>=NATIVE_CHUNKY_BYTES)return 0;
        if(positions[i]>=end)end=positions[i]+1u;
    }
    const unsigned page=active->hud_page;
    if(active->semantic_only)return 1;
    if(fresh_hud_pixels(page,end)) {
        hud_write_pixels(active->materials[page],active->pages[page],positions,count,colour&15u);
        active->writes+=4*count;return 1;
    }
    const unsigned skip=active->hud_skip_page==page+1?HUD_WORLD_ROWS*320u:0;
    uint8_t *material=active->materials[page],*pixels=active->pages[page];
    unsigned changed=0,writes=0;
    for(unsigned i=0;i<count;++i) {
        const unsigned at=positions[i];
        if(at<skip)continue;
        const uint8_t before=material[at],after=(uint8_t)((before&0xf0u)|(colour&15u));
        if(before!=after)material[at]=after;
        if(pixels[at]!=after) {pixels[at]=after;changed=1;}
        ++writes;
    }
    active->writes+=4*writes;changed_by(active,page,changed);return 1;
}

enum { MARK_X=192,MARK_Y=162 };
static int mark_cpu_words(const uint8_t *end,unsigned back) {
    const uint32_t at=screen_offset(end);
    return at!=UINT32_MAX && at>=back && native_storage_cpu_buffer(at-back,back+2)!=NULL;
}
int native_chunky_mark_composite(const uint8_t *clear,const uint8_t *mask,const uint8_t *pattern,
    unsigned offset,unsigned words,unsigned rows,int pattern_stride) {
    const unsigned end_row=offset/40u,end_word=(offset%40u)/2u;
    if(!active || !active->hud_plane_table || !words || words>2 || !rows || rows>NATIVE_MARK_HEIGHT ||
       (offset&1u) || end_row<MARK_Y || rows>end_row-MARK_Y+1 || pattern_stride!=4)return 0;
    const unsigned page=active->hud_page;
    const NativeMarkCache *cache=&active->mark[page];
    const unsigned first_word=cache->x/16u;
    if(end_word<first_word || end_word>=first_word+2 || words>end_word-first_word+1)return 0;
    const uint32_t erase_at=screen_offset(clear);
    if(end_row>=MARK_Y+cache->rows || !mark_cpu_words(mask,40u*(rows-1)+2u*(words-1)) ||
       !mark_cpu_words(pattern,4u*(rows-1)+2u*(words-1)) || erase_at==UINT32_MAX ||
       !native_storage_cpu_buffer(erase_at,21*4))return 0;
    uint16_t covered[NATIVE_MARK_HEIGHT][2]={{0}},ink[NATIVE_MARK_HEIGHT][2]={{0}};
    for(unsigned y=0;y<21;++y)for(unsigned x=0;x<2;++x)
        covered[y+1][x]=plane_load(clear+4*y+2*x);
    for(unsigned y=0;y<rows;++y)for(unsigned x=0;x<words;++x) {
        const unsigned row=end_row-MARK_Y-y,col=end_word-first_word-x;
        const uint16_t value=(uint16_t)(plane_load(mask-40*y-2*x)&plane_load(pattern-4*y-2*x));
        covered[row][col]|=value;ink[row][col]=value;
    }
    unsigned changed=0,written=0;
    for(unsigned y=0;y<cache->rows;++y) {
        uint8_t *m=active->materials[page]+320*(MARK_Y+y)+cache->x;
        uint8_t *p=active->pages[page]+320*(MARK_Y+y)+cache->x;
        for(unsigned x=0;x<2;++x)for(unsigned g=0;g<4;++g,m+=4,p+=4) {
            const unsigned shift=12-4*g,n=(covered[y][x]>>shift)&15u;
            if(n) {changed|=span_four(m,p,spread_four[2],n,(ink[y][x]>>shift)&15u);written+=nibble_pixels[n];}
        }
    }
    active->writes+=written;changed_by(active,page,changed);return 1;
}
static int mark_pixels_equal(const uint8_t *page,const uint8_t *cache,unsigned x,unsigned rows) {
    page+=MARK_Y*320+x;
#if defined(FA18_AMIGA) && defined(__GNUC__) && defined(__m68k__)
    unsigned equal=1;--rows;
    __asm__ volatile("1:\n\t.rept 8\n\tcmpm.l (%[page])+,(%[cache])+\n\t"
        "bne 2f\n\t.endr\n\tlea 288(%[page]),%[page]\n\t"
        "dbra %[rows],1b\n\tbra 3f\n\t2: moveq #0,%[equal]\n\t3:"
        : [page] "+&a"(page),[cache] "+&a"(cache),[rows] "+&d"(rows),[equal] "+&d"(equal)
        : : "cc","memory");
    return equal;
#else
    for(unsigned y=0;y<rows;++y,page+=320,cache+=NATIVE_MARK_WIDTH) {
        if(memcmp(page,cache,NATIVE_MARK_WIDTH))return 0;
    }
    return 1;
#endif
}
static void mark_pixels_save(const uint8_t *page,uint8_t *cache,unsigned x,unsigned rows) {
    page+=MARK_Y*320+x;
    for(unsigned y=0;y<rows;++y,page+=320,cache+=NATIVE_MARK_WIDTH) {
#if defined(FA18_AMIGA) && defined(__GNUC__) && defined(__m68k__)
        native_m68k_copy_longs(cache,page,NATIVE_MARK_WIDTH/4);
#else
        memcpy(cache,page,NATIVE_MARK_WIDTH);
#endif
    }
}
int native_chunky_mark_begin(void) {
    if(!active || !active->hud_plane_table || !active->presented || !active->live || active->semantic_only ||
       native_game_image.context_select ||
       native_game_image.redraw_state_word || native_game_image.redraw_state_long || native_game_image.redraw_first ||
       native_game_image.redraw_keep_state)return 0;
    /* The ordinary span owner shifts the complete two-word instrument by
     * whole words. Retain it at any stable pan where none of it is clipped. */
    const int origin=(int16_t)native_game_image.span_origin,left=MARK_X+16*origin;
    if(origin>6 || left<0 || left+NATIVE_MARK_WIDTH>320 || native_game_image.span_origin_y!=16*origin)return 0;
    const unsigned page=active->hud_page;
    NativeMarkCache *cache=&active->mark[page];
    const int source_count=(int16_t)native_game_image.display_secondary_record;
    const unsigned count=source_count>0?(unsigned)source_count:0;
    if(count && (count<3 || count>NATIVE_MARK_POINTS || !scale_mark_polygon()))return 0;
    uint16_t points[2*NATIVE_MARK_POINTS];
    unsigned minx=320,miny=200,maxx=0,maxy=0;
    for(unsigned i=0;i<count;++i) {
        const unsigned x=(uint16_t)native_game_image.poly_vertex_words[1+2*i];
        const unsigned y=(uint16_t)native_game_image.poly_vertex_words[2+2*i];
        /* The filled polygon and the original fixed carets must fit in
         * the retained region, including the edge raster's next row. */
        if(x<=(unsigned)left || x>=(unsigned)left+NATIVE_MARK_WIDTH || y<MARK_Y || y>=MARK_Y+NATIVE_MARK_HEIGHT-1)return 0;
        points[2*i]=(uint16_t)x;points[2*i+1]=(uint16_t)y;
        if(x<minx)minx=x;if(x>maxx)maxx=x;
        if(y<miny)miny=y;if(y>maxy)maxy=y;
    }
    if(count) {
        const unsigned width=maxx-minx,height=maxy-miny;
        if(!(height>2?width>1:height==2?width>2:0))return 0;
    }
    /* The clear rectangle ends at row 183. Only a taller polygon extends
     * the mark beyond it; later message text must not dirty unrelated rows. */
    const unsigned rows=(maxy>183u?maxy:183u)-MARK_Y+1u;
    const int same=cache->valid && cache->x==(unsigned)left && count==cache->count && !memcmp(cache->points,points,count*4u);
    if(same && mark_pixels_equal(active->materials[page],cache->materials,(unsigned)left,rows) &&
       mark_pixels_equal(active->pages[page],cache->pixels,(unsigned)left,rows)) {
        /* The geometry preparation still owns the original game-image
         * fields. Only omit its mask/raster work if the scratch mask is
         * already clear, as it is after an ordinary mark draw. */
        int clear=1;
        if(count) {
            const uint8_t *mask=native_game_image.render_buffers_b[4];
            const unsigned first=(minx-1u)>>4,last=maxx>>4;
            for(unsigned y=miny;y<=maxy && clear;++y)
                for(unsigned word=first;word<=last;++word)
                    if(plane_load(mask+40*y+2*word)) {clear=0;break;}
        }
        if(clear) {++active->semantic_only;++active->mark_reuses;return 2;}
    }
    memcpy(cache->points,points,count*4u);cache->count=count;cache->x=(unsigned)left;cache->rows=rows;cache->valid=0;
    return 1;
}
void native_chunky_mark_end(int mode) {
    if(!mode)return;
    if(mode==2) {--active->semantic_only;return;}
    const unsigned page=active->hud_page;
    NativeMarkCache *cache=&active->mark[page];
    mark_pixels_save(active->materials[page],cache->materials,cache->x,cache->rows);
    mark_pixels_save(active->pages[page],cache->pixels,cache->x,cache->rows);
    cache->valid=1;++active->mark_updates;
}
