/* Native consumers for C1612C. C53F88 calls graphics.WaitBOVP (-402):
 * suspend until the next host PAL presentation boundary. Raster work is
 * synchronous, so C53F44 WaitBlit already has a completed host submission.
 * Amiga view/Copper objects are replaced by the selected host plane page;
 * the source owner still publishes its saved pair and swaps DRAW_PAGE. */
#include "render/display.h"
#include "game/globals.h"
#include "render/render_page.h"
#include "render/chunky.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include <stdlib.h>
#include "game/game_image.h"
#include "game/stream.h"

enum { PLANE_BYTES=40*256 };
static int is_wait(enum InputDisplayChild child) {
    switch(child) {
    case IDS_WAIT_PUBLICATION: case IDS_WAIT_ACTIVITY:
    case IDS_WAIT_STATIC_FIRST: case IDS_WAIT_STATIC_SECOND:
    case IDS_WAIT_DYNAMIC_FIRST: case IDS_WAIT_DYNAMIC_SECOND:
    case IDS_WAIT_CLEAR_PALETTE: return 1;
    default: return 0;
    }
}
static int await_child(void *context,enum InputDisplayChild child) {
    NativeFrontend *game=context;
    if(!is_wait(child) || game->simulation_time.rate || game->flight_cadence.external) return 1; /* lockstep: the original's iteration has already waited */
    if(!game->display_wait_pending) {
        game->display_wait_tick=game->ticks;
        game->display_wait_pending=1;
        return 0;
    }
    if(game->ticks==game->display_wait_tick) return 0;
    game->display_wait_pending=0;
    return 1;
}
static int32_t consume(void *context,enum InputDisplayChild child) {
    NativeFrontend *game=context;
    const WordTable *palette;
    if(is_wait(child) || child==IDS_WAIT_BLIT) return 0;
    switch(child) {
    case IDS_LOAD_VIEW:
        if(game->chunky && native_simulation_time_active() && !game->simulation_draw) return 0;
        game->displayed_page=game->display.page;
        if(game->displayed_page>1) abort();
        ++game->display_publications;
        return 0;
    case IDS_LOAD_STATIC_PALETTE: palette=((WordTable *)((uint8_t *)&native_game_image.at_C084D0.at[0])); break;
    case IDS_LOAD_DYNAMIC_PALETTE: case IDS_LOAD_CLEAR_PALETTE:
        palette=(const WordTable *)native_game_image.page.c4.vars.long_table; break;
    default: abort();
    }
    for(unsigned i=0;i<32;++i) game->palette[i]=(uint16_t)palette->w[i];
    return 0;
}
void native_display_begin_frame(NativeFrontend *game) {
    if(!game->display_drawing) {
        select_draw_page();
        game->display_drawing=1;
    }
}
void native_display_finish_frame(NativeFrontend *game) {
    if(!game->display_drawing || game->display_pending) abort();
    game->display_drawing=0;
    game->display_pending=1;
    game->display.phase=OUTER_WAIT_PUBLICATION;
    (void)native_display_resume(game);
}
int native_display_resume(NativeFrontend *game) {
    const InputDisplayHooks hooks={consume,game};
    if(!advance_outer_display(&hooks,&game->display,await_child)) {
        ++game->display_yields;
        return 0;
    }
    game->display_pending=0;
    return 1;
}
void native_display_read_pixels(NativeFrontend *game) {
    if(game->chunky) {
        if(!game->chunky->defer_publication) native_chunky_publish(game);
        return;
    }
    const NativePixelRegion full={0,0,320,256};
    native_display_read_region(game,&full);
}
void native_display_read_region(NativeFrontend *game,const NativePixelRegion *region) {
    if(region->x>320 || region->width>320-region->x ||
       region->y>256 || region->height>256-region->y) abort();
    if(game->chunky) {
        game->chunky->published_valid=0;
        for(unsigned y=region->y;y<region->y+region->height;++y)
            for(unsigned x=region->x;x<region->x+region->width;++x)
                game->indices[y*320+x]=y<200?game->chunky->pages[game->displayed_page][y*320+x]:0;
        return;
    }
    const PlaneTable *const table=((PlaneTable *)native_game_image.page.c4.vars.plane_table[game->displayed_page]);
    const uint8_t *planes[4];
    for(unsigned p=0;p<4;++p) {
        planes[p]=region->width && region->height && region->y<200?
            native_storage_span(&game->storage,(uint32_t)(uintptr_t)table->plane[p],40*200):NULL;
    }
    /* Expand a nibble into four byte lanes, preserving original plane order.
     * Range validation happens once per plane, rather than four times per
     * pixel. Numeric stores stay byte-safe on both endian/alignment models. */
    static const uint32_t spread[16]={
        0x00000000u,0x00000001u,0x00000100u,0x00000101u,
        0x00010000u,0x00010001u,0x00010100u,0x00010101u,
        0x01000000u,0x01000001u,0x01000100u,0x01000101u,
        0x01010000u,0x01010001u,0x01010100u,0x01010101u
    };
    const unsigned end=region->x+region->width;
    for(unsigned y=region->y;y<region->y+region->height;++y) {
        for(unsigned x=region->x;x<end;) {
            /* The source has 200 rows; PAL padding must not read into the
             * next stored plane, including partial-region diagnostics. */
            if(y>=200) {game->indices[y*320+x++]=0;continue;}
            const unsigned at=y*40+x/8,shift=(x&4)?0:4;
            const uint32_t lanes=(spread[(planes[0][at]>>shift)&15u]<<3)|
                (spread[(planes[1][at]>>shift)&15u]<<2)|
                (spread[(planes[2][at]>>shift)&15u]<<1)|spread[(planes[3][at]>>shift)&15u];
            const unsigned last=(x&~3u)+4<end?(x&~3u)+4:end;
            for(;x<last;++x) game->indices[y*320+x]=(uint8_t)(lanes>>(24-8*(x&3)));
        }
    }
}
