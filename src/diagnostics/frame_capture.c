#include "diagnostics/frame_capture.h"
#include <stdio.h>
#include <stdlib.h>

static void write_data(const NativeFrontend *game,const NativeFrameCapture *capture,const char *suffix) {
    char path[4096];
    int length=capture->count==1
        ? snprintf(path,sizeof path,"%s.%s.dat",capture->prefix,suffix)
        : snprintf(path,sizeof path,"%s.%u.%s.dat",capture->prefix,
                   capture->iteration+capture->captured,suffix);
    if(length<0 || length>=(int)sizeof path) {
        fputs("Native frame capture path is too long\n",stderr);abort();
    }
    if(!amiga_host_write_file(path,game->storage.buffers,0x80000,game->storage.source,0x80000)) {
        fprintf(stderr,"Cannot write native frame capture: %s\n",path);abort();
    }
}
/* Consecutive captures need each body's own PAL interval; the runner's final
 * summary describes only the last one. Small sidecars let source comparisons
 * replay a bounded window without repeating the entire flight per body. */
static void write_timing(const NativeFrameCapture *capture) {
    if(capture->count==1) return;
    char path[4096];
    const unsigned iteration=capture->iteration+capture->captured;
    const int length=snprintf(path,sizeof path,"%s.%u.timing.json",capture->prefix,iteration);
    if(length<0 || length>=(int)sizeof path) {
        fputs("Native frame timing path is too long\n",stderr);abort();
    }
    char row[256];
    const int written=snprintf(row,sizeof row,
        "{\"iteration\":%u,\"before_tick\":%u,\"after_tick\":%u,\"saved_tick\":%u,\"owner_exit\":%s}\n",
        iteration,capture->before_tick,capture->after_tick,capture->saved_tick,
        capture->owner_exit?"true":"false");
    if(written<0 || written>=(int)sizeof row || !amiga_host_write_file(path,row,(size_t)written,NULL,0)) {
        fprintf(stderr,"Cannot write native frame timing: %s\n",path);abort();
    }
}
void native_frame_capture(NativeFrontend *game,enum NativeFrameBoundary boundary,
                          uint16_t saved_tick,void *context) {
    NativeFrameCapture *capture=context;
    if(capture->complete || capture->replay->iteration!=capture->iteration+capture->captured) return;
    if(boundary==NATIVE_FRAME_INPUT_BEGIN) {
        write_data(game,capture,"entry");
        if(capture->entry_only) capture->complete=++capture->captured==capture->count;
    } else if(capture->entry_only) {
        return;
    } else if(boundary==NATIVE_FRAME_BODY_BEGIN) {
        if(capture->begun) {fputs("Native frame body began twice\n",stderr);abort();}
        capture->begun=1;capture->before_tick=game->ticks;capture->saved_tick=saved_tick;
        write_data(game,capture,"before");
    } else if(capture->begun) {
        capture->owner_exit=boundary==NATIVE_FRAME_OWNER_EXIT;
        capture->after_tick=game->ticks;
        write_data(game,capture,"after");write_timing(capture);capture->begun=0;
        capture->complete=++capture->captured==capture->count;
    }
}
