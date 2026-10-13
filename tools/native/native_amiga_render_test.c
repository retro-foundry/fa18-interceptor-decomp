/* Bounded before/after oracle for the actual compact live rendering path. */
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "game/frontend.h"
#include "game/clock.h"
#include "render/chunky.h"
#include "render/widescreen.h"
#include "assets/sha256.h"
#include "platform/runtime_memory.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(int argc,char **argv) {
    assert(argc==3 && NATIVE_WIDE_MAX_WIDTH==320);
    NativeFrontend *g=calloc(1,sizeof *g);NativeChunky *o=calloc(1,sizeof *o);
    NativeWidescreen *w=calloc(1,sizeof *w);char error[256];assert(g && o && w);
    assert(native_frontend_open(g,argv[1],argv[2],error,sizeof error));
    native_chunky_attach(g,o,w,g);g->flight_cadence.enabled=1;
    memcpy(o->pages[g->displayed_page],g->indices,NATIVE_CHUNKY_BYTES);
    memcpy(o->materials[g->displayed_page],g->indices,NATIVE_CHUNKY_BYTES);
    native_chunky_changed(o,g->displayed_page);
    native_clock_set_source(NULL,NULL);native_frontend_start_demo(g);
    amiga_runtime_memory_lock(1);unsigned worlds=0;
    for(unsigned tick=0;tick<4000;++tick) {
        native_frontend_tick(g);native_audio_advance(&g->audio,960,48000);
        if(o->worlds==worlds && tick!=3999) continue;
        char ram[65],pixels[65];amiga_sha256_hex(&g->storage,sizeof g->storage,ram);
        amiga_sha256_hex(o->pages,sizeof o->pages,pixels);
        printf("%u %u %s %s\n",g->ticks,o->worlds,ram,pixels);worlds=o->worlds;
    }
    assert(!amiga_runtime_memory_violations() && !o->plane_accesses);
    amiga_runtime_memory_lock(0);native_frontend_close(g);native_chunky_detach(o);
    free(w);free(o);free(g);return 0;
}
