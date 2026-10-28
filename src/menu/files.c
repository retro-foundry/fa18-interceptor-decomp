/* C11478/C114D2 -> C162E4 startup refresh and C1643A config writes.
 * Game decisions stay in existing domain owners. DOS/Exec file services reuse
 * port/amiga's host overlay; neither the source ADF nor a CPU is written/run. */
#include "game/player_log.h"
#include "menu/files.h"
#include "game/globals.h"
#include "menu/menu_followup.h"
#include "menu/postflight_file_callers.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#ifdef __EMSCRIPTEN__
#include "platform/browser.h"
#endif
#include <stdio.h>
#include <stdlib.h>
#include "game/game_image.h"

typedef struct { NativeFrontend *game;uint32_t handle,lock; } FileCalls;
static uint32_t close_save(AmigaHostCompat *host,uint32_t handle) {
    if(!amiga_host_file_close(host,handle)) return 0;
#ifdef __EMSCRIPTEN__
    native_browser_sync_saves();
#endif
    return 0xffffffffu;
}
static void filename(const uint8_t *name,char path[256]) {
    for(unsigned i=0;i<256;++i) {
        path[i]=(char)name[i];if(!path[i]) return;
    }
    fputs("native file name is unterminated\n",stderr);abort();
}
static uint32_t open_file(FileCalls *calls,const uint8_t *address,int32_t mode) {
    char path[256];filename(address,path);
    return amiga_host_open_preallocated(&calls->game->files,path,mode,"config",
        calls->game->original_config,sizeof calls->game->original_config);
}
static int32_t file_child(void *context,enum PostflightFileChild child) {
    FileCalls *calls=context;AmigaHostCompat *host=&calls->game->files;
    const PostflightFileHooks hooks={file_child,calls};
    switch(child) {
    case PFF_ALLOCATE_CHECK: return (int32_t)amiga_host_alloc(host,40,0x10001);
    case PFF_LOCK_CHECK: {
        char path[256];filename(((uint8_t *)&native_game_image.volume_name),path);
        calls->lock=amiga_host_lock(host,path);return (int32_t)calls->lock;
    }
    case PFF_INFO_CHECK:
    {
        uint8_t *const info=native_storage_range((uint32_t)(uintptr_t)native_game_image.mode_file_info_pointer,36);
        const int filled=amiga_host_info(host,calls->lock,info,36);
        /* The InfoData longs are the host layer's big-endian bytes; the game reads them as longs. */
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
        if(filled) for(unsigned i=0;i<36;i+=4) {uint8_t t=info[i];info[i]=info[i+3];info[i+3]=t;t=info[i+1];info[i+1]=info[i+2];info[i+2]=t;}
#endif
        return filled?-1:0;
    }
    case PFF_UNLOCK_CHECK: return amiga_host_unlock(host,calls->lock)?-1:0;
    case PFF_FREE_CHECK: return amiga_host_free(host,(uint32_t)(uintptr_t)native_game_image.mode_file_info_pointer,40)?-1:0;
    case PFF_RELEASE_TABLE: case PFF_OWN_TABLE: return 0; /* Host raster ownership. */
    case PFF_CHECK_TABLE: return (int32_t)check_postflight_volume(&hooks);
    case PFF_LOAD_TABLE: return (int32_t)load_postflight_mode_file(&hooks);
    case PFF_SAVE_TABLE: return (int32_t)create_postflight_mode_file(&hooks);
    case PFF_OPEN_SAVE: calls->handle=open_file(calls,((uint8_t *)&native_game_image.config_save_name),1006);return (int32_t)calls->handle;
    case PFF_OPEN_LOAD: calls->handle=open_file(calls,((uint8_t *)&native_game_image.config_load_name),1005);return (int32_t)calls->handle;
    case PFF_WRITE_SAVE: {
        int32_t written;
        native_player_log_swap((uint8_t *)native_game_image.player_log);
        written=amiga_host_write(host,calls->handle,(uint8_t *)native_game_image.player_log,78);
        native_player_log_swap((uint8_t *)native_game_image.player_log);
        return written;
    }
    case PFF_READ_LOAD: {
        int32_t count=amiga_host_read(host,calls->handle,(uint8_t *)native_game_image.player_log,78);
        native_player_log_swap((uint8_t *)native_game_image.player_log);
        return count;
    }
    case PFF_CLOSE_SAVE: return (int32_t)close_save(host,calls->handle);
    case PFF_CLOSE_LOAD:
        return amiga_host_file_close(host,calls->handle)?-1:0;
    }
    abort();
}
static uint32_t write_child(void *context,enum MenuFollowupChild child,uint32_t value,uint8_t *address) {
    FileCalls *calls=context;AmigaHostCompat *host=&calls->game->files;
    switch(child) {
    case MF_FILE_RELEASE: case MF_FILE_OWN:
    case MF_FILE_YIELD_BEFORE_OPEN: case MF_FILE_YIELD_AFTER_OPEN:
    case MF_FILE_YIELD_AFTER_WRITE: case MF_FILE_YIELD_AFTER_CLOSE:
        return 0; /* Source Delay(0), and host raster ownership. */
    case MF_FILE_CHECK: {
        const PostflightFileHooks hooks={file_child,calls};
        return check_postflight_volume(&hooks);
    }
    case MF_FILE_OPEN: return open_file(calls,address,(int32_t)value);
    case MF_FILE_WRITE: {
        int32_t written;
        native_player_log_swap(address);
        written=amiga_host_write(host,value,address,78);
        native_player_log_swap(address);
        return (uint32_t)written;
    }
    case MF_FILE_CLOSE: return close_save(host,value);
    default: fprintf(stderr,"native config child unavailable: %u\n",(unsigned)child);abort();
    }
}
int native_files_open(NativeFrontend *game,const char *save_directory) {
    AmigaGuestBank bank={NATIVE_FILE_INFO,NATIVE_FILE_INFO_BYTES,AMIGA_MEMORY_CHIP,
        native_storage_range(NATIVE_FILE_INFO,NATIVE_FILE_INFO_BYTES)};
    const AmigaGuestMemory memory={&bank,1};
    return amiga_host_init(&game->files,&memory,&game->disk,save_directory,NULL,0);
}
void native_frontend_refresh_log(NativeFrontend *game) {
    FileCalls calls={game,0,0};const PostflightFileHooks hooks={file_child,&calls};
    refresh_postflight_mode_file(&hooks);
}
void native_frontend_save_log(NativeFrontend *game) {
    FileCalls calls={game,0,0};const MenuFollowupHooks hooks={write_child,&calls};
    write_menu_mode_file(&hooks);
}
