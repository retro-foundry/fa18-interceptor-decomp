#ifdef NDEBUG
#undef NDEBUG
#endif
#include "game/frontend.h"
#include "game/globals.h"
#include "game/clock.h"
#include "render/chunky.h"
#include "render/extended.h"
#include "render/model.h"
#include "platform/runtime_memory.h"
#include "platform/file_io.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void image(const char *directory,const char *name,const uint8_t *pixels,const uint32_t palette[256]) {
    char path[1024];assert(snprintf(path,sizeof path,"%s/%s.ppm",directory,name)<(int)sizeof path);
    FILE *f=fopen(path,"wb");assert(f);fprintf(f,"P6\n320 200\n255\n");
    for(unsigned at=0;at<320*200;++at) {
        const uint32_t c=palette[pixels[at]];const uint8_t rgb[3]={(uint8_t)(c>>16),(uint8_t)(c>>8),(uint8_t)c};
        assert(fwrite(rgb,1,3,f)==3);
    }
    assert(!fclose(f));
}
static void menus(NativeFrontend *g,NativeChunky *owner,NativeWidescreen *w,uint8_t *expected,
                  const char *adf,const char *directory) {
    static const unsigned checkpoints[]={1600,2350,2650,2950,3050,3150,3350,4800,5250,6750,7150};
    static const char *screens[]={"splash","callsign","callsign","menu","graphics-options","graphics-options",
        "menu","missions","menu","pilot-log","menu"};
    static const unsigned events[][2]={{1800,32},{2400,112},{2440,105},{2480,108},{2520,111},
        {2560,120},{2600,8},{2640,116},{2680,13},{3000,57},{3100,50},{3200,27},
        {3400,54},{5000,27},{5400,56},{6900,27}};
    uint16_t palettes[11][32];char path[1024],graphics[1024],error[256];
    uint8_t previous[2][NATIVE_CHUNKY_BYTES];uint32_t revisions[2];
    assert(native_file_mkdir(directory));
    assert(snprintf(path,sizeof path,"%s/config",directory)<(int)sizeof path);
    assert(snprintf(graphics,sizeof graphics,"%s/graphics",directory)<(int)sizeof graphics);
    for(unsigned direct=0;direct<3;++direct) {
        FILE *f=fopen(path,"wb");assert(f);const uint8_t empty[78]={0};
        assert(fwrite(empty,1,sizeof empty,f)==sizeof empty && !fclose(f));
        f=fopen(graphics,"wb");assert(f);assert(fwrite("0",1,1,f)==1 && !fclose(f));
        assert(native_frontend_open(g,adf,directory,error,sizeof error));
        if(direct) {
            native_chunky_attach(g,owner,w,g);owner->defer_publication=direct==2;
            /* The Amiga entry seeds the already-decoded startup title. */
            if(direct==2) {
                memcpy(owner->pages[g->displayed_page],g->indices,NATIVE_CHUNKY_BYTES);
                memcpy(owner->materials[g->displayed_page],g->indices,NATIVE_CHUNKY_BYTES);
                native_chunky_changed(owner,g->displayed_page);
            }
        }
        unsigned checkpoint=0;
        for(unsigned tick=0;tick<=7150;++tick) {
            if(direct) {memcpy(previous,owner->pages,sizeof previous);memcpy(revisions,owner->revision,sizeof revisions);}
            for(unsigned e=0;e<sizeof events/sizeof events[0];++e) {
                if(tick==events[e][0]) native_frontend_event(g,(int)events[e][1],1);
                if(tick==events[e][0]+2) native_frontend_event(g,(int)events[e][1],0);
            }
            native_frontend_tick(g);
            if(direct) {
                for(unsigned page=0;page<2;++page)
                    if(revisions[page]==owner->revision[page])
                        assert(!memcmp(previous[page],owner->pages[page],NATIVE_CHUNKY_BYTES));
                if(owner->published_valid && owner->published_page==g->displayed_page) {
                    assert(!memcmp(g->indices,owner->pages[g->displayed_page],NATIVE_CHUNKY_BYTES));
                    const unsigned published=owner->publishes;
                    native_chunky_publish(g);assert(owner->publishes==published);
                }
            }
            if(checkpoint>=11 || tick!=checkpoints[checkpoint]) continue;
            assert(!strcmp(native_frontend_screen(g),screens[checkpoint]));
            if(!direct) {
                memcpy(expected+checkpoint*NATIVE_CHUNKY_BYTES,g->indices,NATIVE_CHUNKY_BYTES);
                memcpy(palettes[checkpoint],g->palette,sizeof g->palette);
            } else {
                const uint8_t *pixels=direct==2?owner->pages[g->displayed_page]:g->indices;
                if(memcmp(expected+checkpoint*NATIVE_CHUNKY_BYTES,pixels,NATIVE_CHUNKY_BYTES)) {
                    fprintf(stderr,"indexed menu %u (%s) differs\n",checkpoint,screens[checkpoint]);
                    uint32_t rgb[256]={0};
                    for(unsigned i=0;i<32;++i) {
                        const uint16_t c=palettes[checkpoint][i];
                        rgb[i]=(((c>>8)&15)*17u<<16)|(((c>>4)&15)*17u<<8)|((c&15)*17u);
                    }
                    image(directory,"menu-expected",expected+checkpoint*NATIVE_CHUNKY_BYTES,rgb);
                    for(unsigned i=0;i<32;++i) {
                        const uint16_t c=g->palette[i];
                        rgb[i]=(((c>>8)&15)*17u<<16)|(((c>>4)&15)*17u<<8)|((c&15)*17u);
                    }
                    image(directory,"menu-indexed",pixels,rgb);
                }
                assert(!memcmp(expected+checkpoint*NATIVE_CHUNKY_BYTES,pixels,NATIVE_CHUNKY_BYTES));
                assert(!memcmp(palettes[checkpoint],g->palette,sizeof g->palette));
            }
            ++checkpoint;
        }
        assert(checkpoint==11);
        f=fopen(path,"rb");assert(f);uint8_t log[78];
        assert(fread(log,1,sizeof log,f)==sizeof log && !fclose(f));
        assert(!memcmp(log+30,"PILOT\0",6));
        native_frontend_close(g);
        if(direct) {
            assert(!owner->plane_accesses);
            if(direct==2) assert(!owner->publishes);
            native_chunky_detach(owner);
        }
    }
    assert(!remove(path));
    assert(!remove(graphics));
    printf("Indexed menus: 11 matching images with publication and 11 direct images without diagnostic copies\n");
}
int main(int argc,char **argv) {
    assert(argc==3 && NATIVE_WIDE_HEIGHT==200 && NATIVE_WIDE_MAX_WIDTH==320);
    NativeFrontend *g=calloc(1,sizeof *g),*saved=calloc(1,sizeof *saved);
    NativePresentation *p=calloc(1,sizeof *p);NativeWidescreen *w=calloc(1,sizeof *w);
    NativeChunky *owners[4];for(unsigned i=0;i<4;++i) {owners[i]=calloc(1,sizeof *owners[i]);assert(owners[i]);}
    uint8_t *expected=malloc(18*320*200);uint32_t colours[18][256];
    uint8_t poses[6][16][60];assert(g && saved && p && w && expected);
    menus(g,owners[0],w,expected,argv[1],argv[2]);
    static const unsigned ticks[]={80,700,3000,6000,8830,11030};
    unsigned failures=0,checked=0;
    for(unsigned direct=0;direct<2;++direct) {
        char error[256];assert(native_frontend_open(g,argv[1],argv[2],error,sizeof error));
        native_presentation_init(p);g->presentation=p;g->flight_cadence.enabled=1;g->fog_enabled=1;
        memset(w,0,sizeof *w);
        if(direct) {
            NativeFrontend *frames[4]={g,&p->snapshots[0],&p->snapshots[1],&p->work};
            for(unsigned i=0;i<4;++i) native_chunky_attach(frames[i],owners[i],w,g);
        }
        native_clock_set_source(NULL,NULL);native_frontend_start_demo(g);
        unsigned pose=0;
        amiga_runtime_memory_lock(1);
        for(unsigned tick=0;tick<11200 && pose<6;++tick) {
            native_frontend_tick(g);
            if(tick<ticks[pose] || p->captures<2) continue;
            for(unsigned r=0;r<16;++r) {
                const uint8_t *record=g->storage.source+CONTROL_RECORDS-0xc00000u+512*r;
                if(!direct) {memcpy(poses[pose][r],record+20,54);memcpy(poses[pose][r]+54,record+0x66,6);}
                else assert(!memcmp(poses[pose][r],record+20,54) && !memcmp(poses[pose][r]+54,record+0x66,6));
            }
            for(unsigned fraction=0;fraction<3;++fraction) {
                const unsigned frame=pose*3+fraction;
                const uint64_t time=p->current_us+(p->current_us-p->previous_us)*fraction/2;
                memcpy(saved,g,sizeof *g);const NativeClockStats clock=native_clock_stats();
                const uint16_t retained=native_model_retained_result();
                const NativeFrontend *view=native_presentation_draw(p,g,time);assert(view!=g);
                const uint8_t *pixels=direct?view->chunky->pages[view->displayed_page]:native_bitmap_draw(w,p,g,view,time);
                if(!direct) {memcpy(expected+frame*320*200,pixels,320*200);memcpy(colours[frame],w->atmosphere.palette,sizeof colours[frame]);}
                else {
                    unsigned differences=0;for(unsigned at=0;at<320*200;++at) differences+=pixels[at]!=expected[frame*320*200+at];
                    if(differences) {
                        fprintf(stderr,"indexed pose %u fraction %u: %u pixel differences\n",pose,fraction,differences);
                        amiga_runtime_memory_lock(0);
                        char name[80];snprintf(name,sizeof name,"expected-%u-%u",pose,fraction);image(argv[2],name,expected+frame*320*200,colours[frame]);
                        snprintf(name,sizeof name,"indexed-%u-%u",pose,fraction);image(argv[2],name,pixels,w->atmosphere.palette);
                        amiga_runtime_memory_lock(1);++failures;
                    }
                    ++checked;
                }
                assert(!memcmp(saved,g,sizeof *g));
                const NativeClockStats after=native_clock_stats();assert(!memcmp(&clock,&after,sizeof clock));
                assert(retained==native_model_retained_result() && !amiga_runtime_memory_violations());
            }
            ++pose;
        }
        amiga_runtime_memory_lock(0);assert(pose==6);
        native_frontend_close(g);
        if(direct) for(unsigned i=0;i<4;++i) {assert(!owners[i]->plane_accesses);native_chunky_detach(owners[i]);}
    }
    assert(checked==18 && !failures);
    printf("Direct indexed RTG: 18 original world/HUD images, matching aircraft positions/velocities/orientations, no screen bitplane access or live-state changes\n");
    for(unsigned i=0;i<4;++i) free(owners[i]);free(expected);free(w);free(p);free(saved);free(g);return 0;
}
