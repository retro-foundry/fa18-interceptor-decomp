#ifdef NDEBUG
#undef NDEBUG
#endif
#include "game/frontend.h"
#include "game/globals.h"
#include "game/clock.h"
#include "render/extended.h"
#include "render/model.h"
#include "platform/runtime_memory.h"
#include "platform/aga_video.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
static void ppm(FILE *f,const NativeWidescreen *w) {
    fprintf(f,"P6\n%u 256\n255\n",w->width);
    for(unsigned i=0;i<w->width*256;++i) {
        uint32_t c=native_widescreen_rgb(w,w->indices[i]);
        uint8_t rgb[3]={(uint8_t)(c>>16),(uint8_t)(c>>8),(uint8_t)c};assert(fwrite(rgb,1,3,f)==3);
    }
}
int main(int argc,char **argv) {
    assert(argc==3);
    NativeFrontend *g=calloc(1,sizeof *g),*saved=calloc(1,sizeof *saved);
    NativePresentation *p=calloc(1,sizeof *p);
    NativeWidescreen *classic=calloc(1,sizeof *classic),*w=calloc(1,sizeof *w);
    uint8_t *image=calloc(1152*256,1),*planes_data=calloc(8*144*256,1);
    assert(g && saved && p && classic && w && image && planes_data);
    char error[256];assert(native_frontend_open(g,argv[1],argv[2],error,sizeof error));
    native_presentation_init(p);g->presentation=p;g->flight_cadence.enabled=1;
    native_clock_set_source(NULL,NULL);native_frontend_start_demo(g);
    native_extended_prepare(classic);native_extended_prepare(w);w->atmosphere.enabled=1;
    static const unsigned ticks[]={80,700,3000,6000,8830,11030},widths[]={320,500,658,1002,1126};
    FILE *images[6];char image_buffers[6][4096];
    for(unsigned i=0;i<6;++i) {
        char path[1024];assert(snprintf(path,sizeof path,"%s/demo_%05u.ppm",argv[2],ticks[i])<(int)sizeof path);
        images[i]=fopen(path,"wb");assert(images[i]);
        assert(!setvbuf(images[i],image_buffers[i],_IOFBF,sizeof image_buffers[i]));
    }
    unsigned checked=0,changes=0,hud=0,banked=0,warm=0;
    amiga_runtime_memory_lock(1);
    for(unsigned tick=0;tick<11200 && checked<6;++tick) {
        native_frontend_tick(g);
        if(tick<ticks[checked] || p->captures<2) continue;
        memcpy(saved,g,sizeof *g);
        const NativeClockStats before=native_clock_stats();const uint16_t retained=native_model_retained_result();
        const uint64_t t=p->current_us+(p->current_us-p->previous_us)/2;
        native_presentation_draw(p,g,t);
        if(!p->hud_valid) continue;
        for(unsigned wi=0;wi<5;++wi) {
            classic->width=widths[wi];
            assert(native_presentation_canvas(p,g,t,classic)!=g);
            memcpy(image,classic->indices,widths[wi]*256);
            const NativeFrontend *centre=native_presentation_draw(p,g,t);
            native_extended_draw(classic,p,g,centre,t,widths[wi]);
            centre=native_presentation_draw(p,g,t);
            native_extended_draw(w,p,g,centre,t,widths[wi]);
            assert(w->atmosphere.active && w->world_passes==1);
            for(unsigned i=0;i<16;++i) {
                const uint16_t v=w->palette[i];
                const uint32_t rgb=(((v>>8)&15)*17u<<16)|(((v>>4)&15)*17u<<8)|((v&15)*17u);
                if(rgb!=atm_fixed_rgb[i]) fprintf(stderr,"palette[%u] expected %03x got %03x\n",i,
                    (unsigned)(((atm_fixed_rgb[i]>>16)/17<<8)|(((atm_fixed_rgb[i]>>8)&255)/17<<4)|(atm_fixed_rgb[i]&255)/17),v);
                assert(rgb==atm_fixed_rgb[i]);
            }
            assert(!memcmp(g,saved,sizeof *g));
            const NativeClockStats after=native_clock_stats();assert(!memcmp(&before,&after,sizeof before));
            assert(retained==native_model_retained_result());
            assert(!memcmp(image,w->terrain,widths[wi]*256));
            for(unsigned y=0;y<256;++y) for(unsigned x=0;x<widths[wi];++x) {
                const unsigned at=y*widths[wi]+x;
                const uint8_t index=w->indices[at];
                assert(index<16 || (index>=ATM_SKY_FIRST && index<236) || index==ATM_WORLD_HAZE || index==ATM_SUN_HAZE);
                warm+=(index>=166 && index<236) || index==ATM_SUN_HAZE;
                if(index<16) {assert(index==classic->indices[at]);++hud;}
                if(index!=classic->indices[at]) ++changes;
            }
            memcpy(image,w->indices,widths[wi]*256);
            centre=native_presentation_draw(p,g,t);native_extended_draw(w,p,g,centre,t,widths[wi]);
            assert(!memcmp(image,w->indices,widths[wi]*256));
            if(wi==3) {
                ppm(images[checked],w);
                const size_t stride=(((size_t)w->width+15)/16)*2;
                NativeAgaPlane planes[8];
                for(unsigned plane=0;plane<8;++plane) planes[plane]=(NativeAgaPlane){planes_data+plane*144*256,144*256,stride};
                assert(native_aga_c2p(w->indices,w->width*256,w->width,256,w->width,planes));
                for(unsigned y=0;y<256;++y) for(unsigned x=0;x<w->width;++x) {
                    unsigned index=0;
                    for(unsigned plane=0;plane<8;++plane) index|=((planes[plane].data[y*stride+x/8]>>(7-x%8))&1u)<<plane;
                    assert(index==w->indices[y*w->width+x]);
                }
            }
            banked+=w->atmosphere.inverse_q16[3]!=0;
        }
        ++checked;
    }
    assert(checked==6 && changes && hud && banked);
    if(ATM_DIRECTIONAL_FOG) assert(warm);else assert(!warm);
    assert(!amiga_runtime_memory_violations());
    amiga_runtime_memory_lock(0);native_frontend_close(g);
    for(unsigned i=0;i<6;++i) assert(!fclose(images[i]));
    printf("Atmosphere demo: %u poses at five widths; unchanged RAM/clock/materials/HUD, deterministic output, C2P round trips, zero gameplay allocations; wide %zu bytes\n",checked,sizeof *w);
    free(planes_data);free(image);free(w);free(classic);free(p);free(saved);free(g);return 0;
}
