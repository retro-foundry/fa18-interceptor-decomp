#include "cache.h"
#include "game/globals.h"
#include "render/model.h"
#include "render/canvas_span.h"
#include "game/game_vars.h"
#include <stddef.h>
#include <string.h>
#include "game/game_image.h"

typedef struct {uint32_t at,initial,final,mask;} McWord;
typedef struct {uint16_t at,count;uint8_t keep,flip,flags,pad;} McSpan;
typedef struct {
    unsigned width,height,suppressed,atmosphere;
    uint32_t components[2][4],first,end;
    int disjoint,semantic,presented,live;
    uint8_t *pixels,*materials;
    NativeWidescreen *canvas;NativeChunky *chunky;uint8_t *source;
} McKey;
typedef struct {
    unsigned valid,parameters,frame,record,nwords,nspans,prefix[5],counters[3];
    uint16_t deltas[3],retained_in,retained_out;
    int result,semantic_out;
    McKey key;
    McWord words[MC_WORDS];McSpan spans[MC_SPANS];
    uint8_t incoming[MC_PRIVATE],outgoing[MC_PRIVATE];
} McEntry;
static McEntry entries[MC_ENTRIES],*current;
static unsigned hand,rejected,learning;
static McStats stats;
static NativeCanvasScratch incoming_scratch;
static NativeWidescreen *canvas;
static NativeChunky *chunky;
static uint8_t *base;
unsigned model_capture_active,model_private_prefix_active,model_private_prefix[5];
uint8_t *model_capture_base,model_capture_seen[262144];
static const unsigned offsets[5]={offsetof(NativeCanvasScratch,input),offsetof(NativeCanvasScratch,clipped),offsetof(NativeCanvasScratch,screen),offsetof(NativeCanvasScratch,intersections),offsetof(NativeCanvasScratch,edges)};
static const unsigned sizes[5]={sizeof incoming_scratch.input,sizeof incoming_scratch.clipped,sizeof incoming_scratch.screen,sizeof incoming_scratch.intersections,sizeof incoming_scratch.edges};
static uint32_t get32(const uint8_t *p){return (uint32_t)p[0]<<24|(uint32_t)p[1]<<16|(uint32_t)p[2]<<8|p[3];}
static unsigned get16(const uint8_t *p){return (unsigned)p[0]<<8|p[1];}
static void put32(uint8_t *p,uint32_t x){p[0]=(uint8_t)(x>>24);p[1]=(uint8_t)(x>>16);p[2]=(uint8_t)(x>>8);p[3]=(uint8_t)x;}
static void put16(uint8_t *p,unsigned x){p[0]=(uint8_t)(x>>8);p[1]=(uint8_t)x;}
static unsigned counter(unsigned n){return n<2?0x80000u+current->frame-0x34u+2*n:LIST_COUNT-0xc00000u;}
/* The two frame counters occupy four consecutive bytes. A source word
 * can intersect only their first word, their optional tail, or LIST_COUNT.
 * Preserve all other bytes, including odd frame alignments on020+. */
static uint32_t mask_for(unsigned at){
    const unsigned first_byte=0x80000u+current->frame-0x34u;
    const unsigned first_word=first_byte&~3u;
    const unsigned shift=(first_byte&3u)<<3;
    if(at==first_word)return ~(UINT32_MAX>>shift);
    if(at==first_word+4u)return UINT32_MAX>>shift;
    return at==((LIST_COUNT-0xc00000u)&~3u)?
        ~(UINT32_C(0xffff0000)>>(((LIST_COUNT-0xc00000u)&3u)<<3)):UINT32_MAX;
}
typedef char ListCountFitsOneWord[(LIST_COUNT&3u)!=3u?1:-1];
static int audio_word(unsigned at){
    return (at>=0x88000u && at<0x92000u) || at>=0xe8000u ||
        (at>=0x4fe28u && at<0x51000u) || (at>=0x55000u && at<0x7e000u);
}
void model_capture_first(unsigned at){
    if(rejected)return;
    if(audio_word(at) || current->nwords==MC_WORDS){rejected=1;return;}
    model_capture_seen[at>>2]=1;
    McWord *word=&current->words[current->nwords++];
    word->at=at;word->mask=mask_for(at);word->initial=get32(base+at)&word->mask;
}
/* Repeated complete source views avoid rescanning already captured words. */
typedef struct {unsigned first,last;} McRange;
static McRange ranges[16];static unsigned nranges,range_hand;
void model_capture_range(const void *p,size_t n){
    if(!model_capture_active || !n || rejected)return;
    uintptr_t off=(uintptr_t)p-(uintptr_t)base;
    if(off>=0x100000u || n>0x100000u-off)return;
    unsigned first=(unsigned)off>>2,last=((unsigned)off+(unsigned)n-1)>>2;
    for(unsigned i=0;i<nranges;++i)if(first>=ranges[i].first && last<=ranges[i].last)return;
    for(unsigned i=first;;++i){if(!model_capture_seen[i])model_capture_first(i<<2);if(i==last || rejected)break;}
    unsigned slot=nranges<16?nranges++:range_hand++&15u;ranges[slot]=(McRange){first,last};
}
void model_private_prefix_mark(unsigned part,unsigned bytes){
    if(!model_private_prefix_active || rejected)return;
    if(part>=5 || bytes>sizes[part] || (bytes&3)){rejected=1;return;}
    if(bytes>model_private_prefix[part])model_private_prefix[part]=bytes;
}
static void key(McKey *k){
    memset(k,0,sizeof *k);k->width=canvas->width;k->height=native_canvas_height(canvas);
    k->suppressed=canvas->raster_suppressed;k->atmosphere=canvas->atmosphere.active;
    memcpy(k->components,chunky->components,sizeof k->components);
    k->first=chunky->first_component;k->end=chunky->end_components;
    k->disjoint=chunky->disjoint_components;k->semantic=chunky->semantic_only;
    k->presented=chunky->presented;k->live=chunky->live;k->pixels=native_canvas_pixels(canvas);
    k->materials=native_canvas_materials(canvas);k->canvas=canvas;k->chunky=chunky;k->source=base;
}
static void append(uint8_t *p,unsigned count,unsigned keep,unsigned flip,unsigned cross){
    if(!learning || rejected || !count)return;
    unsigned plane=0;uintptr_t at=(uintptr_t)p-(uintptr_t)native_canvas_pixels(canvas);
    if(at>=64000 || count>64000-at){plane=1;at=(uintptr_t)p-(uintptr_t)native_canvas_materials(canvas);if(at>=64000 || count>64000-at){rejected=1;return;}}
    if(keep==255 && !flip && !cross)return;
    unsigned flags=plane|(cross?2u:0u);
    if(current->nspans){McSpan *s=&current->spans[current->nspans-1];if((unsigned)s->at+s->count==at && s->keep==keep && s->flip==flip && s->flags==flags && count<=65535u-s->count){s->count+=(uint16_t)count;return;}}
    if(current->nspans==MC_SPANS){rejected=1;return;}
    current->spans[current->nspans++]=(McSpan){(uint16_t)at,(uint16_t)count,(uint8_t)keep,(uint8_t)flip,(uint8_t)flags,0};
}
void mc_span(uint8_t *p,unsigned n,uint32_t keep,uint32_t flip,int cross){
    if(!learning || rejected)return;
    if(cross){append(p,n,11,0,1);return;}
    /* The material-bit helper uses scalar 13/2; normal spans use repeated bytes. */
    if(keep>255 && keep!=native_canvas_byte_lanes(keep&255)){rejected=1;return;}
    if(flip>255 && flip!=native_canvas_byte_lanes(flip&255)){rejected=1;return;}
    append(p,n,keep&255,flip&255,0);
}
void mc_pixel(uint8_t *p,const uint8_t colours[16]){
    if(!learning || rejected)return;
    unsigned flip=colours[0],keep=0,cross=(colours[8]^flip)&4;
    for(unsigned b=0;b<4;++b)keep|=(colours[1u<<b]^flip)&(1u<<b);
    for(unsigned x=0;x<16;++x)if(((x&keep)^flip^(cross?((x&8)>>1):0))!=colours[x]){rejected=1;return;}
    append(p,1,keep,flip,cross!=0);
}
void mc_line_pixel(uint8_t *p,int solid,uint8_t ink,const uint8_t colours[16]){if(solid)append(p,1,0,ink,0);else mc_pixel(p,colours);}
static int match(McEntry *e,const McKey *k){
    if(!e->valid || memcmp(&e->key,k,sizeof *k) || e->retained_in!=native_model_retained_result())return 0;
    for(unsigned n=0;n<e->nwords;++n){McWord *w=&e->words[n];if((get32(base+w->at)&w->mask)!=w->initial)return 0;}
    unsigned packed=0;for(unsigned n=0;n<5;++n){if(memcmp((uint8_t *)&canvas->scratch+offsets[n],e->incoming+packed,e->prefix[n]))return 0;packed+=e->prefix[n];}
    return 1;
}
static void replay(McEntry *e){
    for(unsigned n=0;n<e->nwords;++n){McWord *w=&e->words[n];put32(base+w->at,(get32(base+w->at)&~w->mask)|w->final);}
    for(unsigned n=0;n<3;++n){unsigned c=counter(n);put16(base+c,get16(base+c)+e->deltas[n]);}
    for(unsigned n=0;n<e->nspans;++n){McSpan *s=&e->spans[n];uint8_t *p=((s->flags&1)?native_canvas_materials(canvas):native_canvas_pixels(canvas))+s->at;
        /* Byte-affine replay also preserves operations on high input bits. */
        if(!s->keep && !(s->flags&2))native_canvas_fill_span(p,s->count,s->flip);
        else if(!(s->flags&2) || (s->keep==11 && !s->flip))native_canvas_map_span(p,s->count,native_canvas_byte_lanes(s->keep),native_canvas_byte_lanes(s->flip),(s->flags&2)!=0);
        else for(unsigned i=0;i<s->count;++i){unsigned x=p[i];p[i]=(uint8_t)((x&s->keep)^s->flip^((x&8)>>1));}
    }
    unsigned packed=0;for(unsigned n=0;n<5;++n){memcpy((uint8_t *)&canvas->scratch+offsets[n],e->outgoing+packed,e->prefix[n]);packed+=e->prefix[n];}
    canvas->polygons+=e->counters[0];canvas->segments+=e->counters[1];canvas->points+=e->counters[2];
    chunky->semantic_only=e->semantic_out;native_model_retain_result(e->retained_out);
}
void mc_reset(void){for(unsigned n=0;n<MC_ENTRIES;++n)entries[n].valid=0;hand=0;memset(&stats,0,sizeof stats);}
McStats mc_stats(void){return stats;}
/* Indexed arrays and their owners must be disjoint from recorded source.
 * Use subtraction after ordering to avoid pointer-end overflow. */
static int output_overlaps_source(const void *p,size_t bytes){
    uintptr_t at=(uintptr_t)p,first=(uintptr_t)native_storage_source;
    return at>=first?at-first<0x100000u:first-at<bytes;
}
int mc_control(unsigned parameters,unsigned frame,int (*body)(unsigned,unsigned),int eligible){
    if(!eligible || learning)return body(parameters,frame);
    canvas=native_canvas_current();chunky=native_chunky_current();base=native_storage_source;
    if(!canvas || !chunky || !base || native_storage_buffers!=base+0x80000 ||
       canvas->width!=320 || native_canvas_height(canvas)>200 || canvas->atmosphere.active ||
       canvas->raster_suppressed || chunky->semantic_only || frame<0x34 || frame>0x80000)return body(parameters,frame);
    if(output_overlaps_source(canvas,sizeof *canvas) ||
       output_overlaps_source(chunky,sizeof *chunky) ||
       output_overlaps_source(native_canvas_pixels(canvas),64000) ||
       output_overlaps_source(native_canvas_materials(canvas),64000))return body(parameters,frame);
    if(native_canvas_pixels(canvas)==native_canvas_materials(canvas))return body(parameters,frame);
    McKey k;key(&k);unsigned record=native_game_image.page.c4.vars.script_record,slot=MC_ENTRIES;
    for(unsigned n=0;n<MC_ENTRIES;++n)if(entries[n].valid && entries[n].parameters==parameters && entries[n].frame==frame && entries[n].record==record && entries[n].key.pixels==k.pixels){slot=n;break;}
    ++stats.jobs;
    if(slot<MC_ENTRIES && match(&entries[slot],&k)){current=&entries[slot];++stats.hits;replay(current);return current->result;}
    if(slot==MC_ENTRIES)slot=hand++&(MC_ENTRIES-1);
    current=&entries[slot];current->valid=0;current->parameters=parameters;current->frame=frame;current->record=record;
    current->key=k;current->nwords=current->nspans=0;current->retained_in=native_model_retained_result();
    unsigned counters[3]={canvas->polygons,canvas->segments,canvas->points},source_counters[3];
    for(unsigned n=0;n<3;++n)source_counters[n]=get16(base+counter(n));
    incoming_scratch=canvas->scratch;memset(model_private_prefix,0,sizeof model_private_prefix);
    nranges=range_hand=0;rejected=0;model_capture_base=base;learning=model_capture_active=model_private_prefix_active=1;
    ++stats.misses;int result=body(parameters,frame);
    learning=model_capture_active=model_private_prefix_active=0;
    for(unsigned n=0;n<current->nwords;++n){McWord *w=&current->words[n];model_capture_seen[w->at>>2]=0;w->final=get32(base+w->at)&w->mask;}
    unsigned packed=0;for(unsigned n=0;n<5;++n){unsigned bytes=model_private_prefix[n];current->prefix[n]=bytes;if(bytes>MC_PRIVATE-packed){rejected=1;break;}memcpy(current->incoming+packed,(uint8_t *)&incoming_scratch+offsets[n],bytes);memcpy(current->outgoing+packed,(uint8_t *)&canvas->scratch+offsets[n],bytes);packed+=bytes;}
    current->counters[0]=canvas->polygons-counters[0];current->counters[1]=canvas->segments-counters[1];current->counters[2]=canvas->points-counters[2];
    for(unsigned n=0;n<3;++n)current->deltas[n]=(uint16_t)(get16(base+counter(n))-source_counters[n]);
    current->result=result;current->retained_out=native_model_retained_result();current->semantic_out=chunky->semantic_only;
    McKey after;key(&after);/* semantic_only is the one owned non-scratch private output. */after.semantic=k.semantic;
    if(memcmp(&after,&k,sizeof k))rejected=1;
    current->valid=!rejected;stats.rejected+=rejected!=0;
    if(current->nwords>stats.words)stats.words=current->nwords;if(current->nspans>stats.spans)stats.spans=current->nspans;if(packed>stats.prefix)stats.prefix=packed;
    return result;
}
