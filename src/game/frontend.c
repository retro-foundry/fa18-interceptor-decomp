/* Native intro/menu owner. Source startup C0E2E8 loads pix/splsh, C0F812 /
 * C11446 select credits message 15; C11478 acknowledges; C115BA-C1175A
 * handle tour/name; C0FBE0 queues the main menu. C32CEE is reused directly.
 * Executable hunks supply only original tables, fonts, strings and BSS. */
#include "game/player_log.h"
#include "game/frontend.h"
#include "platform/counter.h"
#include "game/memory.h"
#include "game/main_loop_control_messages.h"
#include "menu/menu_setup.h"
#include "game/stages.h"
#include "game/globals.h"
#include "input/player_input.h"
#include "menu/menu.h"
#include "flight/flight.h"
#include "render/model.h"
#include "menu/files.h"
#include "game/clock.h"
#include "render/display.h"
#include "input/input.h"
#include "cockpit/cockpit_assets.h"
#include "audio/audio_assets.h"
#include "render/viewport.h"
#include "audio/sound.h"
#include "cockpit/text.h"
#include "render/chunky.h"
#include "render/presentation.h"
#include "game/image_pointers.h"
#include "assets/placement.h"
#include "assets/media.h"
extern const uint32_t native_game_low_first,native_game_low_size;
extern const uint8_t native_game_low_init[];
#ifdef __EMSCRIPTEN__
#include "platform/browser.h"
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include "platform/file_io.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include "game/game_image.h"
#include "game/stream.h"
/* Keep the original immutable image hunk at $012988 outside display pages. */
enum { PLANE_TABLE=0x1000,PLAYER_LOG=0x2000,PLANE_FIRST=0x34000,PLANE_SECOND=0x40000,PLANE_BYTES=40*200 };
static int fail(char *error,size_t cap,const char *why) { if(cap) snprintf(error,cap,"Native startup: %s",why); return 0; }
static const char graphics_menu_label[]="9 ... GRAPHICS OPTIONS";
static void graphics_text(NativeFrontend *game,int x,int y,const char *text,uint16_t rgb) {
    uint8_t colour=0;
    for(unsigned i=1;i<16;++i) if(game->palette[i]==rgb) { colour=(uint8_t)i;break; }
    if(!colour) { fprintf(stderr,"Graphics menu colour %03X is absent from the original palette\n",rgb);abort(); }
    const uint8_t *const font=(const uint8_t *)native_game_image.large_glyphs;
    for(;*text;++text,x+=7) {
        const unsigned ch=(unsigned char)*text;
        if(ch<32 || ch>126) abort();
        const uint8_t *const glyph=font+(int32_t)*(const GameWord *)(font + (2*(ch-32)));
        for(int row=0;row<7;++row) {
            const uint8_t bits=glyph[row];
            for(int bit=0;bit<7;++bit)
                if((bits&(0x80u>>bit)) && x+bit<320 && y+row<200)
                {
                    const unsigned at=(y+row)*320+x+bit;
                    game->indices[at]=colour;
                    if(game->chunky) {
                        NativeChunky *o=game->chunky;const unsigned page=game->displayed_page;
                        if(o->pages[page][at]!=colour) native_chunky_changed(o,page);
                        o->pages[page][at]=o->materials[page][at]=colour;
                    }
                }
        }
    }
}
static void graphics_draw(NativeFrontend *game) {
    memset(game->indices,0,sizeof game->indices);
    if(game->chunky) {
        NativeChunky *o=game->chunky;const unsigned page=game->displayed_page;
        memset(o->pages[page],0,NATIVE_CHUNKY_BYTES);memset(o->materials[page],0,NATIVE_CHUNKY_BYTES);
        native_chunky_changed(o,page);
    }
    graphics_text(game,16,27,"GRAPHICS OPTIONS",0x55bu);
    graphics_text(game,16,61,"1 ... FOG OFF",0x282u);
    graphics_text(game,16,78,"2 ... FOG ON",0x282u);
    graphics_text(game,16,112,game->fog_enabled?"CURRENT: FOG ON":"CURRENT: FOG OFF",0x961u);
    graphics_text(game,16,165,"ESC ... RETURN TO MENU",0x555u);
}
static void graphics_menu_row(NativeFrontend *game) {
    if(!game->graphics_menu_chars) return;
    /* Returning from flight can publish the menu before its source palette.
     * Draw this host-only row once the menu colours are available. */
    int orange=0,grey=0;
    for(unsigned i=1;i<16;++i) {
        orange|=game->palette[i]==0x961u;
        grey|=game->palette[i]==0x555u;
    }
    if(!orange || !grey) return;
    char visible[sizeof graphics_menu_label];
    memcpy(visible,graphics_menu_label,game->graphics_menu_chars);
    visible[game->graphics_menu_chars]=0;
    graphics_text(game,16,154,visible,0x961u);
#ifdef __EMSCRIPTEN__
    if(game->graphics_menu_chars==sizeof graphics_menu_label-1) {
        /* Replace the two original help lines in the browser presentation.
         * They remain in the source bitmap for desktop and original parity. */
        memset(game->indices+165*320,0,19*320);
        graphics_text(game,16,174,"ESC ... RETURNS YOU TO THIS MENU",0x555u);
    }
#endif
}
int native_frontend_graphics_key(NativeFrontend *game,uint8_t raw) {
    if(!game->enhanced) return 0;
    if(game->screen==NATIVE_MENU && (raw&0x7fu)==9) {
        if(!(raw&0x80u)) {
            native_frontend_clear_text();reset_message_sequence();
            game->screen=NATIVE_GRAPHICS_OPTIONS;game->screen_ticks=0;
#ifndef FA18_AMIGA
            if(game->presentation) native_presentation_new_screen(game->presentation);
#endif
            graphics_draw(game);
        }
        return 1;
    }
    if(game->screen!=NATIVE_GRAPHICS_OPTIONS) return 0;
    if(raw&0x80u) return 1;
    if(raw==0x45u || raw==0x44u) native_frontend_start_menu(game);
    else if(raw==1u || raw==2u) {
        const int enabled=raw==2u;
        const char value=enabled?'1':'0';
        if(!amiga_host_write_file(game->graphics_path,&value,1,NULL,0)) {
            fprintf(stderr,"Cannot save graphics setting: %s\n",game->graphics_path);abort();
        }
        game->fog_enabled=enabled;
#ifdef __EMSCRIPTEN__
        native_browser_sync_saves();
#endif
        graphics_draw(game);
    }
    return 1;
}
void native_frontend_clear_text(void) {
    if(native_chunky_current()) {native_chunky_clear();return;}
    memset(native_storage_range(PLANE_FIRST,4*PLANE_BYTES),0,4*PLANE_BYTES);
    memset(native_storage_range(PLANE_SECOND,4*PLANE_BYTES),0,4*PLANE_BYTES);
}
static void select_screen(NativeFrontend *game,enum NativeScreen screen,uint16_t message,unsigned mode) {
    native_frontend_clear_text(); reset_message_sequence(); game->screen=screen; game->screen_ticks=0;
#ifndef FA18_AMIGA
    if(game->presentation) native_presentation_new_screen(game->presentation);
#endif
    native_game_image.message_queue[0] = message; native_game_image.message_state_c = (uint8_t)mode;
    for(unsigned i=0;i<32;++i) game->palette[i]=native_game_image.screen_palette[i];
}
#define MENU_UPDATES_PER_TICK 4
void native_frontend_start_menu(NativeFrontend *game) {
    select_screen(game,NATIVE_MENU,0,0);
    game->menu_updates = MENU_UPDATES_PER_TICK;
    game->graphics_menu_chars=0;
    native_menu_begin(&game->menu_setup,game->ticks);
    native_game_image.mode_select = 0;
}
void native_frontend_start_demo(NativeFrontend *game) {
    native_storage_bind(&game->storage);native_audio_bind(&game->audio);
    native_frontend_start_menu(game);
    /* Complete the menu's startup pause without advancing any game clock.
     * C1BC72's ordinary 1 key selects the disk-recorded demonstration. */
    native_menu_resume(&game->menu_setup,game->menu_setup.ready_tick);
    native_menu_key(game,'1',1);native_menu_key(game,'1',0);
    native_menu_tick(game);
    native_flight_start_demo(game);
}
void native_frontend_enlist(NativeFrontend *game) {
    native_frontend_refresh_log(game); /* C11478/C114D2 -> C162E4 */
    PlayerLog *const log = native_game_image.player_log;
    select_screen(game,NATIVE_ENLISTMENT,log->enlistments?2:1,0);
    if(log->enlistments) for(unsigned i=0;i<24 && log->callsign[i];++i)
        native_game_image.message_welcome_continuing.line0.text[8+i] = (char)log->callsign[i];   /* after "WELCOME " */
    game->name_finished=0;
    game->enlist_done = 0;
}
static MessageWorking child(void *context,enum MainControlChild which,MessageWorking w) {
    /* C330FE uses the glyph address without replacing it; C3316A saves D0-D7.
     * C25246 uses D0/D1 only. C1643A/C0EF08 use D0/D1 and OS calls which
     * preserve D4. These native children retain the message character value. */
    NativeFrontend *game=context;
    if(which>=MC_GLYPH_FIRST && which<=MC_GLYPH_FOURTH) {
        unsigned plane=(unsigned)(which-MC_GLYPH_FIRST);
        unsigned bits=(w.colour&(1u<<(3-plane))?0xbfa:0xb0a)|w.style;
        plot_glyph8(w.glyph,((uint8_t *)(uintptr_t)(w.planes[plane]+w.offset)),(bits>>12)&15,450>>6,(bits&0xf0)!=0);
#ifndef FA18_AMIGA
        if(!plane && game->presentation && native_flight_enabled(game))
            native_presentation_text(game->presentation,(const PlaneTable *)w.planes,w.offset,w.glyph,(bits>>12)&15,
                                     !w.colour && !(w.style&0xf0u));
#endif
        if(!plane && game->glyph_log_count<sizeof game->glyph_log/sizeof *game->glyph_log)
            { game->glyph_chars[game->glyph_log_count]=(uint8_t)w.character; game->glyph_log[game->glyph_log_count++]=w.offset; }
        ++game->glyphs;
        game->last_glyph_tick=game->ticks; return w;
    }
    if(which==MC_SEQUENCE_TONE || which==MC_SEQUENCE_RESTART_TONE) {
        play_tone(1,2); /* C3316A supplies kind 1 and D1 = 2. */
        return w;
    }
    if(which==MC_FINISH_SEQUENCE) {
        /* C1643A writes exactly the source's 78-byte flight log. Native saves
         * are an overlay; the supplied ADF is always read-only. */
        native_frontend_save_log(game);
        game->name_finished=1; return w;
    }
    if(which==MC_ACCEPT_TYPED_CODE) { /* Game protection: the answer to the countercode is not checked (the protection-passed flags are set at start),
         * as in the original with its protection call removed. */ return w; }
    fprintf(stderr,"native frontend child unavailable: %u\n",(unsigned)which); abort();
}
int native_frontend_open(NativeFrontend *game,const char *path,const char *save_dir,char *error,size_t cap) {
    return native_frontend_open_observed(game,path,save_dir,error,cap,NULL,NULL);
}
int native_frontend_open_observed(NativeFrontend *game,const char *path,const char *save_dir,
                                 char *error,size_t cap,NativeFrameObserver observer,void *context) {
    AmigaOfs disk={0}; AmigaHunks hunks={0}; FA18MediaInfo media;
    uint8_t *exe=NULL,*bytes=NULL; size_t size=0; int ok=0;
    memset(game,0,sizeof *game);
    game->enhanced=1;
    native_storage_bind(&game->storage);
    native_image_relocate();
    game->observe_frame=observer;game->frame_context=context;

    native_model_retain_result(0);
    native_audio_bind(&game->audio);
    native_clock_set(0);
    if(!save_dir || !*save_dir || snprintf(game->config_path,sizeof game->config_path,"%s/config",save_dir)>=(int)sizeof game->config_path)
        return fail(error,cap,"invalid save directory");
    if(snprintf(game->graphics_path,sizeof game->graphics_path,"%s/graphics",save_dir)>=(int)sizeof game->graphics_path)
        return fail(error,cap,"invalid graphics save path");
    if(!native_file_mkdir(save_dir)) return fail(error,cap,"cannot create save directory");
    FILE *graphics=fopen(game->graphics_path,"rb");
    if(graphics) {
        const int choice=fgetc(graphics),end=fgetc(graphics),closed=fclose(graphics);
        if((choice!='0' && choice!='1') || end!=EOF || closed) return fail(error,cap,"invalid saved graphics setting");
        game->fog_enabled=choice=='1';
    } else if(!native_file_missing(game->graphics_path)) return fail(error,cap,"cannot read saved graphics setting");
    if(!amiga_ofs_open(&disk,path)) return fail(error,cap,"cannot open OFS ADF");
    /* The game's data is initialised by src/data/game_data.c; only the disk's own resources are checked. */
    (void)media;
    if(!fa18_media_resources_match(&disk)) { fail(error,cap,"unsupported or damaged game resources"); goto done; }
    if(native_game_low_size) memcpy(native_storage_range(native_game_low_first,native_game_low_size),native_game_low_init,native_game_low_size);
    /* Disable the source protection check at C25273 and initialize its first
     * context request. CONTEXT_REQUEST is reused by flight transitions; the
     * native clearance adapter also handles later resets of that latch. */
    native_game_image.protection_check_off = 1; native_game_image.context_request = 1;
    
    bytes=amiga_ofs_read(&disk,"pix/splsh",&size);
    if(!bytes || !amiga_ilbm_decode(&game->splash,bytes,size,error,cap)) goto done;
    free(bytes); bytes=amiga_ofs_read(&disk,"config",&size);
    if(!bytes || size!=78) { fail(error,cap,"missing original 78-byte config"); goto done; }
    memcpy(native_storage_range(PLAYER_LOG,78),bytes,78);
    memcpy(game->original_config,bytes,sizeof game->original_config);
    FILE *saved=fopen(game->config_path,"rb");
    if(saved) {
        int valid=fread(native_storage_range(PLAYER_LOG,78),1,78,saved)==78 && fgetc(saved)==EOF;
        if(fclose(saved)) valid=0;
        if(!valid) { fail(error,cap,"invalid saved 78-byte config"); goto done; }
    } else if(!native_file_missing(game->config_path)) { fail(error,cap,"cannot read saved config"); goto done; }
    native_player_log_swap(native_storage_range(PLAYER_LOG,78));
    native_game_image.player_log = (PlayerLog *) ((uint8_t *)(native_storage_buffers + PLAYER_LOG)); native_game_image.page_plane_table = (const PlaneTable *)((uint8_t *)(native_storage_buffers + PLANE_TABLE));
    /* The original 320x200 bitmap stores table entries in descending
     * address order. C2F1C0 relies on their fixed $1F40 spacing. */
    for(unsigned i=0;i<4;++i) ((PlaneTable *)(native_storage_buffers + PLANE_TABLE))->plane[i] = native_storage_buffers + PLANE_FIRST+(3-i)*PLANE_BYTES;
    for(unsigned page=0;page<2;++page) for(unsigned i=0;i<4;++i)
        native_game_image.plane_table[page][i] = native_storage_buffers + (page?PLANE_SECOND:PLANE_FIRST)+(3-i)*PLANE_BYTES;
    /* C2FD08 clears source work buffers of 2000 longs. Bank B's fifth
     * entry is POLY_MASK_PLANE, assigned below. The other work buffers
     * are separate from the two pages and recording buffers. */
    for(unsigned bank=0;bank<2;++bank) for(unsigned i=0;i<5;++i)
        ((bank) ? ((void)(native_game_image.render_buffers_b[i] = native_storage_buffers+0x50000+(bank*5+i)*RENDER_BUFFER_LONGS*4)) : ((void)(native_game_image.render_buffers_a[i] = native_storage_buffers+0x50000+(bank*5+i)*RENDER_BUFFER_LONGS*4)));
    native_game_image.render_buffers_b[4] = native_storage_buffers+0x30000; /* Separate 40-byte rows, host-owned mask. */
    native_game_image.circle_spans_ptr = native_storage_buffers + 0x33000; /* 127-radius symmetric span workspace. */
    native_menu_initialize();
    native_model_prepare_ground_bounds(); /* Original C0F4D8 -> C2527C startup child. */
    /* C16518 reads the original flight-recorder byte and word buffers from
     * textply/textctl. Demonstration mode 3 consumes these through C1B27E;
     * they are disk assets, not RAM copied from a reference capture. Read's
     * requested lengths are capacity and four times capacity respectively. */
    for(unsigned buffer=0;buffer<2;++buffer) {
        free(bytes);bytes=amiga_ofs_read(&disk,buffer?"text/textctl":"text/textply",&size);
        if(!bytes) { fail(error,cap,"missing original flight-recorder data");goto done; }
        size_t limit=(size_t)native_game_image.recorder_size*(buffer?4u:1u);
        memcpy(((buffer) ? native_game_image.recorder_words : native_game_image.recorder_start),
            bytes,size<limit?size:limit);
#if GAME_LITTLE_ENDIAN
        /* textctl is a stream of big-endian words; the game reads them as 16-bit values of the target. */
        if(buffer) for(uint8_t *at=native_game_image.recorder_words,*end=at+(size<limit?size:limit)-1;at<end;at+=2) {const uint8_t high=at[0];at[0]=at[1];at[1]=high;}
#endif
    }
    if(!native_cockpit_load(&disk,error,cap)) goto done;
    if(!native_audio_load_resources(&disk,error,cap)) goto done;
    native_viewport_initialize(game);
    native_flight_initialize(game);
    /* The executable's data holds 2 for the scene limit ($C458A7, with its saved copy $C458A8: the failed-attempt count
     * that admits extra stream records), and the flight set-up above leaves it; the original has it at 0 from its
     * first frame, so the briefing scenes start without the second enemy that a limit of 2 adds. */
    native_game_image.scene_dispatch_limit = 0;
    native_game_image.scene_dispatch_limit_previous = 0;
    /* C0E3E6-C0E40C starts the disk music at full master volume before
     * the title/credits path. C17B96 owns its sample pair and sequencing. */
    native_game_image.master_volume = 0x3f0000u; native_game_image.master_volume_target = 0x3f0000u;
    start_menu_sound_pair(50);
    game->screen=NATIVE_SPLASH; memcpy(game->palette,game->splash.palette,sizeof game->palette);
    for(unsigned y=0;y<game->splash.height;++y) memcpy(game->indices+y*320,game->splash.indices+y*game->splash.width,game->splash.width);
    game->disk=disk;disk=(AmigaOfs){0};
    if(!native_files_open(game,save_dir)) {fail(error,cap,"cannot initialize config file services");goto done;}
    ok=1;
done:
    free(exe); free(bytes); amiga_hunks_free(&hunks); amiga_ofs_close(&disk);
    if(!ok) native_frontend_close(game);
    return ok;
}
void native_frontend_close(NativeFrontend *game) {
    if(!amiga_host_close(&game->files)) {fputs("cannot close native file services\n",stderr);abort();}
    amiga_ofs_close(&game->disk);amiga_ilbm_free(&game->splash);native_audio_bind(NULL);native_storage_bind(NULL);
}
void native_frontend_mouse(NativeFrontend *game,int dx,int dy) {
    game->mouse_x_counter=(uint8_t)((unsigned)game->mouse_x_counter+(unsigned)dx);
    game->mouse_y_counter=(uint8_t)((unsigned)game->mouse_y_counter+(unsigned)dy);
}
void native_frontend_button(NativeFrontend *game,unsigned button,int down) {
    if(button>1) {fputs("Unsupported native mouse button\n",stderr);abort();}
    const unsigned mask=button==0?MOUSE_LEFT:MOUSE_RIGHT;
    if(down) game->mouse_buttons|=(uint16_t)mask;
    else game->mouse_buttons&=(uint16_t)~mask;
}
const char *native_frontend_screen(const NativeFrontend *game) {
    static const char *names[]={"splash","credits","enlistment","callsign","menu","mode-intro","missions","pilot-log","scene-setup","graphics-options"}; return names[game->screen];
}
/* C32E1A's original ten-entry raw key ring, shared by host ASCII conversion
 * and physical Amiga keyboard delivery. C32CEE owns editing/Return timing. */
static void callsign_raw(NativeFrontend *game,unsigned event) {
    (void)game;
    if((event<0x40 || event==0x41 || event==0x44) && native_game_image.key_count<10) {
        const unsigned at=(native_game_image.message_event_cursor+native_game_image.key_count)%10;
        native_game_image.key_raw[at] = (uint8_t)event;
        native_game_image.key_count = (uint8_t)(native_game_image.key_count+1);
    }
}
#define MENU_START_TICKS 35 /* from the finished enlistment text to the menu's first iteration */
#define CREDITS_CLEAR_TICKS 11 /* ticks from the key that leaves the credits to their text being cleared */
#define ENLISTMENT_START_TICKS 39 /* ... and to enlistment starting (its first glyph) */
#define SPLASH_AUTO_TICKS 755 /* ticks the title is shown before the original starts fading it out on its own */
#define SPLASH_FADE_TICKS 138 /* the credits start this many ticks after the title's fade begins (the original's first glyph shows at 135) */
/* The title palette `level` colour steps darker: every 4-bit channel loses `level`, to zero. */
static void fade_splash(NativeFrontend *game) {
    unsigned t=game->splash_fade-1,level=1+(t?t-1:0)/3; if(level>15) level=15; /* t: ticks since the key */
    for(unsigned i=0;i<32;++i) {
        unsigned c=game->splash.palette[i],out=0;
        for(unsigned shift=0;shift<12;shift+=4) { unsigned v=(c>>shift)&15; out|=(v>level?v-level:0)<<shift; }
        game->palette[i]=(uint16_t)out;
    }
}
/* The original's menu reads a key on the next pass of its main loop that polls
 * the keyboard, which on the emulated original is MENU_KEY_TICKS frames after
 * the key (measured: a key at frame 0 changes the stage at frame 5). */
#define MENU_KEY_TICKS 5
static void delay_menu_key(NativeFrontend *game, int key, int down) {
    if (game->menu_key_count == sizeof game->menu_keys / sizeof *game->menu_keys)
        return;
    const unsigned index = game->menu_key_count++;
    game->menu_keys[index].key = key;
    game->menu_keys[index].down = down;
    /* Lockstep: the original's iterations are given, and its menu reads the key at the next one. */
    game->menu_keys[index].due = game->ticks + (game->flight_cadence.external ? 0u : MENU_KEY_TICKS);
}
static void deliver_menu_keys(NativeFrontend *game) {
    while (game->menu_key_count && game->ticks >= game->menu_keys[0].due &&
                  (game->screen == NATIVE_MENU || game->screen == NATIVE_MISSIONS ||
                    game->screen == NATIVE_PILOT_LOG)) {
        const int key = game->menu_keys[0].key, down = game->menu_keys[0].down;
        memmove(game->menu_keys, game->menu_keys + 1,
                        --game->menu_key_count * sizeof *game->menu_keys);
        native_menu_key(game, key, down);
    }
}
void native_frontend_key(NativeFrontend *game,int key) {
    native_storage_bind(&game->storage);
    if(key>='a' && key<='z') key-=32;
    if(game->menu_setup.pending) { native_input_enqueue(game,key,1);return; }
    if(native_flight_enabled(game)) {
        native_input_enqueue(game,key,1);return;
    }
    if(game->screen==NATIVE_SPLASH && game->splash_fade) return; /* The fade-out owns the title until it ends. */
    if(game->screen==NATIVE_CREDITS && game->credits_exit) return; /* The credits are already being left. */
    if(game->screen==NATIVE_SPLASH || game->screen==NATIVE_CREDITS) {
        /* C11478 ducks the existing music on the first key, before enlistment. */
        native_game_image.master_volume_target = 0x1f0000u; native_game_image.volume_fading = 1;
        /* The original fades the title's palette out before the credits (measured
         * on the emulated original: one level off every colour nibble on the first
         * tick and every third tick after, black from tick 43). The credits
         * (message 15) start from native_frontend_pal_tick when SPLASH_FADE_TICKS
         * have passed. */
        if(game->screen==NATIVE_SPLASH) { game->splash_fade=1; fade_splash(game); }
        else game->credits_exit = 1;
    } else if(game->screen==NATIVE_CALLSIGN) {
        /* C32E1A consumes raw Amiga key events. Keep the original ring and
         * C331CE translation table; C32CEE owns editing and Return handling. */
        unsigned event=key=='\r'?0x44:key=='\b'?0x41:0xff;
        if(event==0xff) for(unsigned i=0;i<0x40;++i) if(native_game_image.key_table[i]==(uint8_t)key) { event=i; break; }
        callsign_raw(game,event);
    } else if(game->screen==NATIVE_GRAPHICS_OPTIONS)
        native_frontend_graphics_key(game,(uint8_t)native_menu_raw_key(key,1));
    else if(game->screen==NATIVE_MENU || game->screen==NATIVE_MISSIONS || game->screen==NATIVE_PILOT_LOG)
        delay_menu_key(game,key,1);
    else if(game->screen==NATIVE_SCENE_SETUP || game->screen==NATIVE_MODE_INTRO)
        native_menu_key(game,key,1);
}
void native_frontend_event(NativeFrontend *game,int key,int down) {
    native_storage_bind(&game->storage);
    /* SDL1 replay codes; host maps SDL2 modifier keys at its input boundary. */
    if(key==303 || key==304) {
        unsigned mask=1u<<(key-303);
        if(down) game->shift_keys|=mask; else game->shift_keys&=~mask;
        /* The original latches the modifier on a Shift press and keeps it after the
         * release (measured: KEY_STATE stays 1 for 120+ frames) until the next
         * key's command publication clears it. A quick Shift tap with Escape still
         * down must therefore keep Shift+Escape's return to the menu. */
        if(down) native_game_image.key_state = 1;
        if(down && game->screen==NATIVE_SPLASH) native_frontend_key(game,key);
        return;
    }
    if(game->menu_setup.pending) { native_input_enqueue(game,key,down);return; }
    if(native_flight_enabled(game)) {
        native_input_enqueue(game,key,down);return;
    }
    if(down) native_frontend_key(game,key);
    else if(game->screen==NATIVE_GRAPHICS_OPTIONS)
        native_frontend_graphics_key(game,(uint8_t)native_menu_raw_key(key,0));
    else if(game->screen==NATIVE_MENU || game->screen==NATIVE_MISSIONS || game->screen==NATIVE_PILOT_LOG)
        delay_menu_key(game,key,0);
    else if(game->screen==NATIVE_SCENE_SETUP || game->screen==NATIVE_MODE_INTRO)
        native_menu_key(game,key,0);
}
void native_frontend_raw_event(NativeFrontend *game,uint8_t raw,int down) {
    native_storage_bind(&game->storage);
    raw=(uint8_t)((raw&0x7f)|(down?0:0x80));
    if(game->menu_setup.pending) { native_input_enqueue_raw(game,raw);return; }
    if(native_flight_enabled(game)) native_input_enqueue_raw(game,raw);
    else if(game->screen==NATIVE_MENU || game->screen==NATIVE_MISSIONS || game->screen==NATIVE_PILOT_LOG || game->screen==NATIVE_GRAPHICS_OPTIONS
        || game->screen==NATIVE_SCENE_SETUP || game->screen==NATIVE_MODE_INTRO)
        native_menu_dispatch_raw(game,raw);
    else if(game->screen==NATIVE_SPLASH || game->screen==NATIVE_CREDITS) {
        if(down) native_frontend_key(game,raw&0x7f);
    } else if(game->screen==NATIVE_CALLSIGN) {
        if(down) callsign_raw(game,raw&0x7f);
    } else if(game->screen==NATIVE_ENLISTMENT) return; /* Its source message is still typing. */
    else { fprintf(stderr,"native raw replay event outside connected menu/flight screen: %u\n",game->screen);abort(); }
}
int native_frontend_pal_tick(NativeFrontend *game) {
    native_storage_bind(&game->storage); ++game->ticks; ++game->screen_ticks;
    native_audio_bind(&game->audio);
    if(game->screen==NATIVE_CREDITS && game->credits_exit) {
        /* Measured on the emulated original after a key at emulator frame 3020: the
         * credits are cleared at +8 frames, the screen stays black and enlistment's
         * first glyph shows at +38. */
        ++game->credits_exit;
        if (game->credits_exit == CREDITS_CLEAR_TICKS + 1)
            native_frontend_clear_text();
        if (game->credits_exit > ENLISTMENT_START_TICKS) {
            game->credits_exit = 0;
            native_frontend_enlist(game);
        }
    }
    /* The original leaves the title by itself once its loading is done (the fade starts at a fixed time after the
     * title is drawn: 755 ticks in the lockstep, emulator frame 2475 against 1720); a key only gets there sooner. */
    if(game->screen==NATIVE_SPLASH && !game->splash_fade && game->screen_ticks>=SPLASH_AUTO_TICKS) native_frontend_key(game,' ');
    if(game->screen==NATIVE_SPLASH && game->splash_fade) {
        ++game->splash_fade; fade_splash(game);
        if(game->splash_fade>SPLASH_FADE_TICKS) { game->splash_fade=0; select_screen(game,NATIVE_CREDITS,15,0); } /* C0F812/C11446: credits message 15 */
    }
    native_clock_set(game->ticks);
    deliver_menu_keys(game);
    native_viewport_tick(game);
    if(!game->audio.external_service) native_audio_tick(&game->audio);
    return native_menu_resume(&game->menu_setup,game->ticks);
}
static int intro_family(enum NativeScreen screen);
static int scene_stage_paced(const NativeFrontend *game);
/* Lockstep: the stages that run inside one long update of the original (the flight itself, in the same screens, is
 * driven by the original's iterations like the rest). */
/* Lockstep: whether this build is already past the stage the original is in. The intro stages (mode intro, scene
 * setup, briefing) are paced by measurements of another run of the original and get ahead of it; in lockstep this build
 * waits (on any screen) while the original is in a stage this build has left, so it starts the flight with it. */
static int lockstep_ahead(NativeFrontend *game) {
    const uint32_t stage=native_game_image.stage_callback;
    if(stage!=game->lockstep_seen) {
        memmove(game->lockstep_history+1,game->lockstep_history,sizeof game->lockstep_history-sizeof *game->lockstep_history);
        game->lockstep_history[0]=game->lockstep_seen;game->lockstep_seen=stage;
    }
    if(!game->lockstep_stage || game->lockstep_stage==stage) return 0;
    for(unsigned i=0;i<8;++i) if(game->lockstep_history[i]==game->lockstep_stage) return 1;
    return 0;
}
void native_lockstep_draw_op(void);
static void update(NativeFrontend *game) {
    native_storage_bind(&game->storage);native_audio_bind(&game->audio);
    native_clock_set(game->ticks);
    if(game->menu_setup.pending) return;
    if(game->display_pending && !native_display_resume(game)) {
        native_display_read_pixels(game); return;
    }
    /* Requested title hold: audio continues, and only a key enters the
     * existing pilot/menu flow. Elapsed host ticks never dismiss the title. */
    if(game->screen==NATIVE_SPLASH) return;
    /* One C0EFD4 entry. Its clock poll and C1612C display continuation keep
     * the same iteration; replay input must never advance while suspended. */
    if(!game->flight_timer_pending) {
        /* C0F920 publishes C0FBE0 for the following update. Re-enter the
         * existing native menu owner after its last flight display returns. */
        if(game->screen==NATIVE_SCENE_SETUP && native_game_image.stage_callback==STAGE_C0FBE0)
            native_frontend_start_menu(game);
        if(game->menu_setup.pending) return;
        /* Fixed presentation budgets the complete source update, including
         * input, recorder, AI and weapons. PAL audio/viewport and suspended
         * timer/display owners above still run at their original rate. */
        /* Lockstep grants every update on every screen: one iteration of the original is one update here, whatever
         * stage it runs, so the stages need no measured pacing. */
        if(game->flight_cadence.external && lockstep_ahead(game)) return;
        if(!native_simulation_time_active() &&
           !native_flight_cadence_due(&game->flight_cadence,game->ticks,
                                    native_flight_enabled(game) && native_game_image.post_input_aux)) return;
        ++game->update_iterations;
        if(game->begin_update) game->begin_update(game,game->update_context);
    }
    /* Keyboard events received during C0E78A wait for the next source input
     * poll. Menu publication must not overwrite a selection made mid-pause. */
    if(game->input_count && !native_flight_enabled(game)) native_input_process(game);
    if(game->screen==NATIVE_GRAPHICS_OPTIONS) {graphics_draw(game);return;}
    MainControlHooks hooks={0}; hooks.context=game; hooks.consume_values=child;
    const int flight=native_flight_enabled(game);
    if(!flight) game->completed_input_return.owner=NATIVE_INPUT_RETURN_UNKNOWN;
    const int menu=game->screen==NATIVE_MENU || game->screen==NATIVE_MISSIONS || game->screen==NATIVE_PILOT_LOG;
    if(!flight && !menu) advance_main_loop_message_sequence((MessageWorking){0},&hooks);
    if(game->screen==NATIVE_ENLISTMENT && (int8_t)native_game_image.message_state_c<0) {
        if(!native_game_image.player_log->enlistments) {
            select_screen(game,NATIVE_CALLSIGN,3,2); native_game_image.message_buffer_space = 20; native_game_image.message_state_c = 2;
        } else {
            /* The original blanks the screen when the text is done and starts the
             * menu 35 frames later. */
            if (!game->enlist_done) {
                game->enlist_done = game->ticks;
                native_frontend_clear_text();
            }
            if (game->ticks - game->enlist_done < MENU_START_TICKS) {
                native_display_read_pixels(game);
                return;
            }
            game->enlist_done = 0; native_frontend_start_menu(game);
        }
        ++native_game_image.player_log->enlistments;
    } else if(game->screen==NATIVE_CALLSIGN && game->name_finished) native_frontend_start_menu(game);
    if(game->menu_setup.pending) return;
    native_menu_tick(game);
    if(game->menu_setup.pending) return;
    /* The C0FECE countdown draws nothing (the emulated original runs it 5.55
     * times per frame), so it does not wait for a display frame. */
    /* Lockstep: the original's main loop selects the draw page, runs the iteration and publishes (swapping the page) for every
     * iteration, whatever the stage: typed text then lands on both pages. */
    if(native_flight_enabled(game) && (game->flight_cadence.external || (native_game_image.stage_callback != STAGE_ADVANCE_DELAYED_MENU &&
            native_game_image.stage_callback != STAGE_FINISH_MENU_CONTEXT_MESSAGE &&
            native_game_image.stage_callback != ROUTINE_CONTEXT_STAGE &&
            native_game_image.stage_callback != ROUTINE_AWAIT_VIEWPORT &&
            native_game_image.stage_callback != STAGE_LEAVE_DELAYED_MENU_MESSAGE &&
            native_game_image.stage_callback != ROUTINE_QUEUE_MESSAGE_FOUR &&
            native_game_image.stage_callback != STAGE_FOLLOW_MENU_RETURN_MESSAGE &&
            native_game_image.stage_callback != STAGE_RESTART_MENU_SMOOTHING &&
            native_game_image.stage_callback != STAGE_LEAVE_MENU_RETURN_ON_KEY &&
            native_game_image.stage_callback != ROUTINE_LEAVE_ON_KEY &&
            native_game_image.stage_callback != STAGE_FOLLOW_MENU_SMOOTHING &&
            native_game_image.stage_callback != ROUTINE_START_OUTCOME &&
            native_game_image.stage_callback != ROUTINE_OUTCOME)))
        native_display_begin_frame(game);
    /* C0FCB4 can select flight here. C0F5F8 dispatches one stage per update:
     * continue this frame without ticking its newly published C0FECE. */
    native_lockstep_draw_op();   /* the page before this iteration's flight work */
    NativeAnalogFlight *previous_input=native_analog_flight_bind(&game->analog_flight);
    const int complete=native_flight_tick(game,!flight);
    native_analog_flight_bind(previous_input);
    native_lockstep_draw_op();   /* after it, before the message sequence */
    /* C32CEE is C0EFD4's final child, after the flight/HUD work. */
    if(complete==NATIVE_FLIGHT_OWNER_EXIT)
        game->completed_input_return.owner=NATIVE_INPUT_RETURN_UNKNOWN;
    if((flight || menu) && complete==NATIVE_FLIGHT_COMPLETE) {
        /* The source queue puts option 8 at cursor 18 and the help text at
         * cursor 20. Insert the native-only row between those messages, one
         * character per update, rather than showing it before the source
         * menu has drawn. Resume the original help message afterward. */
        if(game->enhanced && game->screen==NATIVE_MENU && !game->flight_cadence.external && native_game_image.message_state_a==20 &&
           game->graphics_menu_chars<sizeof graphics_menu_label-1)
            ++game->graphics_menu_chars;
        else {
            const MessageSequenceResult message=advance_main_loop_message_sequence((MessageWorking){0},&hooks);
            if(message.assigned)
                game->completed_input_return=(NativeInputReturn){message.input_byte,NATIVE_INPUT_RETURN_MESSAGE};
        }
    }
    if(complete && game->observe_frame)
        game->observe_frame(game,complete==NATIVE_FLIGHT_OWNER_EXIT?NATIVE_FRAME_OWNER_EXIT:NATIVE_FRAME_BODY_END,
                            0,game->frame_context);
    if(game->display_drawing && complete) native_display_finish_frame(game);
    native_display_read_pixels(game);
    if(game->enhanced && game->screen==NATIVE_MENU && !game->flight_cadence.external) graphics_menu_row(game);
}
static int scene_stage_paced(const NativeFrontend *game);
void native_frontend_update(NativeFrontend *game) {
    native_storage_bind(&game->storage);
    const int timed=game->simulation_time.rate && native_flight_enabled(game) && native_game_image.post_input_aux && !scene_stage_paced(game);
    NativeSimulationTime *previous=native_simulation_time_bind(timed?&game->simulation_time:NULL);
    if(timed) native_simulation_time_step(&game->simulation_time);
    NativeCarrierSub *previous_sub=native_carrier_sub_bind(game->enhanced && !game->flight_cadence.external?&game->carrier_sub:NULL);
    if(native_game_image.mode_select!=8) native_carrier_sub_reset();
    update(game);
    native_carrier_sub_bind(previous_sub);
    native_simulation_time_bind(previous);
}
/* Original main-loop iterations per PAL tick. C0EFD4 is not frame-locked
 * outside flight: it is CPU-bound, so the iterations per frame depend on what
 * each one does. Typing credits, the message sequencer's calls per frame on the
 * emulated original are 6 counting a delay, 4 at pace 4 and 3 at pace 2 (4.6 on
 * average); a fixed whole number per tick is the simplest rate: 5 types the
 * credits about 19 frames sooner than the original and differs from it on about
 * a tenth of the frames; 4 finishes about 30 frames late with the same error.
 * Enlistment (3 calls per frame typing, about 6 waiting) and the menu get 4
 * each: the screens then end on the original's frames (the menu's last glyph at
 * emulator frame 3298). Other screens keep one iteration per tick until
 * measured. */
#define CREDITS_UPDATES_PER_TICK 5
#define ENLISTMENT_UPDATES_PER_TICK 4
static int menu_family(enum NativeScreen screen) {
    return screen == NATIVE_MENU || screen == NATIVE_MISSIONS ||
                  screen == NATIVE_PILOT_LOG;
}
static int intro_family(enum NativeScreen screen) {
    return screen == NATIVE_MODE_INTRO || screen == NATIVE_SCENE_SETUP;
}
/* The stages the original runs from its main loop at its own pace while a scene is being set up, briefed or left (the
 * ones intro_updates times against the PAL ticks). They are not flight: the simulation-rate clock and the extra
 * simulation-rate updates of a flying aircraft (the window's fixed timing) must not run in them, or the briefing would
 * pace itself differently from the original's and from lockstep. */
static int scene_stage_paced(const NativeFrontend *game) {
    if (!intro_family(game->screen)) return 0;
    switch (native_game_image.stage_callback) {
    case STAGE_FINISH_POST_INPUT_FOLLOWUP: case ROUTINE_POST_INPUT_MATCH: case ROUTINE_COMPLETE_POST_INPUT: case ROUTINE_AWAIT_VIEWPORT: case ROUTINE_VIEWPORT_READY: case ROUTINE_AFTER_VIEWPORT: case STAGE_CHOOSE_MENU_EXIT_AFTER_COUNTDOWN:
    case ROUTINE_LEAVE_ON_KEY: case STAGE_ADVANCE_DELAYED_MENU: case STAGE_RESET_MENU_VIEWPORT_AFTER_COUNTDOWN: case ROUTINE_ENTER_MODE_FOUR: case STAGE_LEAVE_MENU_AFTER_COUNTDOWN_C10272: case STAGE_POLL_MENU_VIEWPORT_C1029E: case STAGE_SELECT_MENU_RETURN_MESSAGE:
    case STAGE_LEAVE_MENU_RETURN_ON_KEY: case STAGE_LEAVE_MENU_AFTER_COUNTDOWN_C103E4: case STAGE_POLL_MENU_VIEWPORT_C10418: case STAGE_FOLLOW_MENU_KEY_OR_COUNTDOWN: case STAGE_SELECT_DELAYED_MENU_MESSAGE: case STAGE_LEAVE_DELAYED_MENU_MESSAGE: case STAGE_PAUSE_MENU_AFTER_COUNTDOWN:
    case STAGE_START_MENU_CONTEXT_AFTER_COUNTDOWN: case STAGE_FINISH_MENU_CONTEXT_THREE: case ROUTINE_MODE_FOUR: case ROUTINE_QUEUE_MESSAGE_FOUR: case ROUTINE_START_OUTCOME: case ROUTINE_OUTCOME: case STAGE_FOLLOW_MENU_RETURN_MESSAGE:
    case STAGE_START_MENU_SMOOTHING: case STAGE_FOLLOW_MENU_RETURN_CONTEXT: case STAGE_COMPLETE_MENU_RETURN_AFTER_COUNTDOWN: case STAGE_FOLLOW_MENU_SMOOTHING: case STAGE_QUEUE_MENU_SMOOTHING_MESSAGE: case STAGE_RESTART_MENU_SMOOTHING:
    /* C10B1E -> C10B90 replaces the player from the selected location, then
     * runs its original initialization update. Its raw template angles are
     * not a fine-step rotation interval (secret location 0 includes $E800). */
    case STAGE_RESET_MENU_SMOOTHING_VIEW: case ROUTINE_AFTER_POST_INPUT:
    case ROUTINE_CONTEXT_STAGE: case STAGE_FINISH_MENU_CONTEXT_MESSAGE:
        return 1;
    }
    return 0;
}
/* Leaving the menu for a flight scene, measured on the emulated original
 * (main-loop runs per frame by stage routine): C0FECE counts down 5.55 per
 * frame for 38 frames; C0FA04 is one heavy pass that takes about 97 frames;
 * C0FA4C (waiting for the viewport) runs 2 per frame. */
#define INTRO_COUNTDOWN_UPDATES 6
#define INTRO_COUNTDOWN_START_TICKS 3 /* the countdown's message appears 3 frames after the stage changes */
#define INTRO_TEXT_LINGER_TICKS 3
#define INTRO_HEAVY_TICKS 91
/* Escape: C0F946 counts down 32 frames, C0F974 takes 2, C0F992 19 and C0FA04 9; the updates take a few ticks of display
 * waits on top of these holds. */
#define INTRO_RESTART_PREPARE_TICKS 18
#define INTRO_RESTART_TICKS 7
#define INTRO_VIEWPORT_UPDATES 2
#define INTRO_BRIEFING_PERIOD 14
#define INTRO_BRIEFING_TEXT_UPDATES 4
#define INTRO_SCENE_WAIT_TICKS 6 /* C10C68 runs once per 6 frames while the scene waits (6 runs in 30 frames) */
#define INTRO_SCENE_TEXT_UPDATES 3 /* C10CFE types the scene text: the original runs it 3 times per frame; 3 per tick fits its glyph pace best (2 lags) */
/* The text stages type at a fitted pace; once no glyph has been written for INTRO_QUIET_TICKS the stage is only counting
 * out its closing delay, which the original does in about half the runs per frame fewer than the fitted pace implies. */
#define INTRO_QUIET_TICKS 8
#define INTRO_TAIL_UPDATES 5
static unsigned typing_updates(const NativeFrontend *game, unsigned typing) {
    return game->ticks - game->last_glyph_tick >= INTRO_QUIET_TICKS ? INTRO_TAIL_UPDATES : typing;
}
static unsigned intro_updates(NativeFrontend *game) {
    const uint32_t stage=native_game_image.stage_callback;
    if(stage!=game->stage_seen) { game->stage_prev=game->stage_seen; game->stage_seen=stage; game->stage_since=game->ticks; }
    const unsigned age=game->ticks-game->stage_since;
    switch(stage) {
    case STAGE_ADVANCE_DELAYED_MENU:
        if(age<(native_game_image.mode_select==127?INTRO_COUNTDOWN_START_TICKS:1u)) return 0;
        /* The countdown's text stays up for INTRO_TEXT_LINGER_TICKS frames after it reaches zero (only the demo's
         * countdown shows text). */
        if(((int16_t)native_game_image.post_input_countdown)<=0 && native_game_image.mode_select==127) {
            if(!game->intro_linger) game->intro_linger=game->ticks;
            if(game->ticks-game->intro_linger<INTRO_TEXT_LINGER_TICKS) return 0;
            game->intro_linger=0;
        }
        return INTRO_COUNTDOWN_UPDATES;
    case STAGE_FINISH_POST_INPUT_FOLLOWUP: /* restarting a scene (Escape in flight) reuses what the first start built: 9 frames, not 97 */
        return age>=(game->stage_prev==STAGE_ADVANCE_DELAYED_MENU?INTRO_HEAVY_TICKS:INTRO_RESTART_TICKS)?1u:0u;
    case ROUTINE_AFTER_VIEWPORT: return age>=INTRO_RESTART_PREPARE_TICKS?1u:0u;
    case ROUTINE_AWAIT_VIEWPORT: return INTRO_COUNTDOWN_UPDATES; /* Escape: the same countdown, 183 runs in 32 frames */
    case ROUTINE_POST_INPUT_MATCH: return INTRO_VIEWPORT_UPDATES;
    case ROUTINE_CONTEXT_STAGE: return age%INTRO_SCENE_WAIT_TICKS?0u:1u;
    case STAGE_FINISH_MENU_CONTEXT_MESSAGE: return INTRO_SCENE_TEXT_UPDATES;
    /* The briefing's stages, measured on the emulated original: the text stages type at about 3.1-3.3 runs per frame,
     * the stages between them wait. Their holds are the original's frames less what their runs take here. */
    case STAGE_LEAVE_DELAYED_MENU_MESSAGE: return typing_updates(game,game->ticks%8==7?4u:3u); /* fitted to the original's glyph pace */
    case ROUTINE_QUEUE_MESSAGE_FOUR: return typing_updates(game,3u);
    case STAGE_FOLLOW_MENU_RETURN_MESSAGE: return typing_updates(game,game->ticks%4==3?4u:3u);
    /* Mission modes 3-5 type at 3.5 runs per frame in C10362 and C0FBB6, and C10A24 (a blinking prompt) runs once per
     * 3.5 frames. */
    case STAGE_LEAVE_MENU_RETURN_ON_KEY: case ROUTINE_LEAVE_ON_KEY: return game->ticks%2?4u:3u;
    case STAGE_FOLLOW_MENU_SMOOTHING: return age%3?0u:1u;
    /* C1075A/C1078A run 5-6 times in one frame and draw nothing: the page must not flip (the typed text sits on the
     * page being shown). */
    case ROUTINE_START_OUTCOME: case ROUTINE_OUTCOME: return 6u;
    case STAGE_RESTART_MENU_SMOOTHING: return 4u; /* aircraft selection text: the original idles at 5.64 runs per frame, types it with about 4 */
    case STAGE_PAUSE_MENU_AFTER_COUNTDOWN: return age>=8?1u:0u;
    case STAGE_START_MENU_CONTEXT_AFTER_COUNTDOWN: return age>=30?1u:0u;
    case STAGE_FINISH_MENU_CONTEXT_THREE: return age>=14?1u:0u;
    case ROUTINE_MODE_FOUR: return age>=44?1u:0u;
    case STAGE_START_MENU_SMOOTHING: return age>=47?1u:0u;
    case STAGE_FOLLOW_MENU_RETURN_CONTEXT: return age>=14?1u:0u;
    case STAGE_COMPLETE_MENU_RETURN_AFTER_COUNTDOWN: return age>=43?1u:0u;
    case STAGE_QUEUE_MENU_SMOOTHING_MESSAGE: return age>=39?1u:0u;
    /* Mission briefing (F1): C103E4 runs 5 times in 83 frames, C10458 10 times in 170 (it blinks its prompt on each
     * run) and C104C2 twice in 31: one run about every 14 frames. */
    case STAGE_LEAVE_MENU_AFTER_COUNTDOWN_C103E4: case STAGE_FOLLOW_MENU_KEY_OR_COUNTDOWN: return age%INTRO_BRIEFING_PERIOD?0u:1u;
    case STAGE_SELECT_DELAYED_MENU_MESSAGE: return age%(INTRO_BRIEFING_PERIOD+1)?0u:1u;
    }
    return 1;
}
uint8_t native_lockstep_shown[320*200];int native_lockstep_shown_valid;unsigned native_lockstep_latency;
/* The page being drawn, after each polygon of the last iteration: the original draws straight onto a page it shows, so a long iteration is on show part way
 * (main.c matches them against the original's frames when asked to). */
enum { SNAP_MAX=2600 };
uint8_t (*native_lockstep_snaps)[320*200];unsigned native_lockstep_snap_count;static NativeFrontend *snap_game;
int native_lockstep_capture_open(size_t budget) {
    const size_t bytes=(size_t)SNAP_MAX*320*200;
    if(bytes>budget || native_lockstep_snaps) return 0;
    native_lockstep_snaps=malloc(bytes);
    return native_lockstep_snaps!=NULL;
}
void native_lockstep_capture_close(void) {
    free(native_lockstep_snaps);native_lockstep_snaps=NULL;native_lockstep_snap_count=0;
}
void native_lockstep_draw_op(void) {
    NativeFrontend *game=snap_game;
    if(!game || !game->flight_cadence.external || !native_lockstep_snaps || native_lockstep_snap_count>=SNAP_MAX) return;
    if(game->chunky) {memcpy(native_lockstep_snaps[native_lockstep_snap_count++],game->chunky->pages[native_game_image.draw_page&1u],320*200);return;}
    const unsigned shown=game->displayed_page;
    game->displayed_page=(unsigned)(native_game_image.draw_page&1u);
    native_display_read_pixels(game);memcpy(native_lockstep_snaps[native_lockstep_snap_count++],game->indices,320*200);
    game->displayed_page=shown;
}
extern int native_lockstep_hold;
#ifndef FA18_AMIGA
int native_lockstep_hold;   /* the first frames of the lockstep are held until the driver releases them */
uint8_t native_lockstep_pages[64000];int native_lockstep_pages_pending;   /* the original's two bitmap pages (planar), when the driver sends them */
uint16_t native_lockstep_palette[32];int native_lockstep_palette_pending;   /* the original's colour registers */

#endif
static void run_updates(NativeFrontend *game) {
    /* A key leaves the credits at once, as in the original (measured: typing stops within 4-5 frames of the key and
     * the text is cleared by +8): once the text is cleared the credits message must not go on typing it. */
    unsigned n=game->screen==NATIVE_CREDITS?(game->credits_exit>CREDITS_CLEAR_TICKS?0u:CREDITS_UPDATES_PER_TICK):
               game->screen==NATIVE_ENLISTMENT?ENLISTMENT_UPDATES_PER_TICK:
               menu_family(game->screen)?game->menu_updates:
               intro_family(game->screen)?intro_updates(game):1u;
    /* Lockstep: the original's own iterations, as many as it made since the last tick. */
    const int credits_cleared=game->screen==NATIVE_CREDITS && game->credits_exit>CREDITS_CLEAR_TICKS;
    if(game->flight_cadence.external && !credits_cleared) n=game->flight_cadence.granted-game->flight_cadence.consumed;
    const enum NativeScreen screen=game->screen;
    const unsigned n_total=n;
    if(screen==NATIVE_CREDITS && !n && (credits_cleared || !game->flight_cadence.external)) native_display_read_pixels(game); /* show the cleared text */
    /* The menu is wiped as soon as the key is read, but the countdown's message shows only
     * INTRO_COUNTDOWN_START_TICKS frames later: until then the screen is black. */
    if(intro_family(screen) && !n && native_game_image.stage_callback==STAGE_ADVANCE_DELAYED_MENU && game->ticks-game->stage_since<INTRO_COUNTDOWN_START_TICKS) {
        native_display_read_pixels(game); memset(game->indices,0,320*256);
    }
    /* The menu publishes its missions and pilot-log pages without leaving the same sequencer, so they keep the
     * menu's rate; any other screen change ends the tick's iterations. */
    for(;n && (game->screen==screen || (menu_family(screen) && menu_family(game->screen)) ||
               (intro_family(screen) && intro_family(game->screen)));--n) {
        /* Lockstep: the original shows an update's picture after the next iteration has run, so the picture on
         * show is the one as it stood before the update that is about to run. */
        if(game->flight_cadence.external && !native_lockstep_hold) {
            /* The pictures as they stood before the last updates: the original sometimes shows one that is a further
             * iteration old ("latency N" from the driver). */
            static uint8_t history[3][320*200];static unsigned history_count;
            memmove(history[1],history[0],sizeof history[0]*2);
            if(game->chunky) memcpy(history[0],game->chunky->pages[game->displayed_page],sizeof history[0]);
            else {native_display_read_pixels(game);memcpy(history[0],game->indices,sizeof history[0]);}   /* no indexed pages: read the bitplanes */
            if(history_count<3) ++history_count;
            { unsigned L=native_lockstep_latency; if(n==1 && n_total>=2) ++L;   /* several iterations in one frame: the original shows the one before the last (its newest publication waits for the next vblank) */ if(L>=history_count) L=history_count-1;
              /* a latency past the three kept pictures holds the one already on show */
              if(L<3) memcpy(native_lockstep_shown,history[L<history_count?L:history_count-1],sizeof native_lockstep_shown); }
            native_lockstep_shown_valid=1;
        }
        snap_game=game;native_lockstep_snap_count=0;
        native_frontend_update(game);
        native_lockstep_draw_op();
        if(intro_family(game->screen) && !game->flight_cadence.external) { const unsigned next=intro_updates(game); if(next<n-1) n=next+1; }
    }
    /* Lockstep: the iteration that reads the key is long (about four frames) and the original wipes the menu inside it, band by band:
     * the menu stays on show, then its top part is cleared (rows 0-123), then the screen is black for two frames, and then the
     * countdown message appears (measured on the options 3-5 recordings and the F-keys: 153 menu, 154 half, 155-156 black, 157 message). */
    static unsigned idle_steps,black_left;
    if(game->flight_cadence.external && intro_family(screen) && native_game_image.stage_callback==STAGE_ADVANCE_DELAYED_MENU && native_lockstep_shown_valid) {
        if(n) idle_steps=0; else ++idle_steps;
        if(idle_steps==2) {memset(native_lockstep_shown,0,320*124);black_left=3;}
        else if(black_left) {
            if(--black_left) memset(native_lockstep_shown,0,sizeof native_lockstep_shown);
            else if(game->chunky) memcpy(native_lockstep_shown,game->chunky->pages[game->displayed_page],320*200);
            else {native_display_read_pixels(game);memcpy(native_lockstep_shown,game->indices,320*200);}
        }
    } else {idle_steps=0;black_left=0;}
    /* Iterations the original made that this screen has no update for (the title) are not banked. */
    if(game->flight_cadence.external) game->flight_cadence.consumed=game->flight_cadence.granted;
    /* C0FA04 shows nothing; the update that handed over to it would otherwise show the last page drawn. */
    if(intro_family(game->screen) && (native_game_image.stage_callback==STAGE_FINISH_POST_INPUT_FOLLOWUP || native_game_image.stage_callback==STAGE_LEAVE_MENU_AFTER_COUNTDOWN_C103E4))
        memset(game->indices,0,sizeof game->indices);
}
void native_frontend_tick(NativeFrontend *game) {
    if(native_frontend_pal_tick(game)) run_updates(game);
    else if(game->menu_setup.pending) native_display_read_pixels(game); /* the cleared screen shows during the pause */
}
void native_frontend_service(NativeFrontend *game,int pal_due,int simulation_due,NativeCounter microseconds) {
    game->simulation_us=microseconds;
    native_storage_bind(&game->storage);
    /* Lockstep: the original's iterations of a frame run before the vblank that ends it. */
    if(game->flight_cadence.external && pal_due) {run_updates(game);native_frontend_pal_tick(game);return;}
    const int ready=!pal_due || native_frontend_pal_tick(game);
    if(!ready && game->menu_setup.pending) native_display_read_pixels(game);
    const int flight=game->simulation_time.rate && native_flight_enabled(game) && native_game_image.post_input_aux && !scene_stage_paced(game);
    /* PAL menu/viewport/audio work above remains due between 30 Hz flight
     * steps. Running the complete flight owner on those PAL services would
     * apply 30 Hz motion increments fifty or sixty times each second. */
    if(flight && !simulation_due) return;
    if(ready && (pal_due || flight)) { if(pal_due) run_updates(game); else native_frontend_update(game); }
}
void native_frontend_step(NativeFrontend *game,int pal_due,NativeCounter microseconds) {
    native_frontend_service(game,pal_due,1,microseconds);
}
