#include "platform/browser.h"
#include "assets/media.h"
#include <emscripten.h>

EM_ASYNC_JS(void,native_browser_wait_frame,(void),{
    await new Promise(resolve => requestAnimationFrame(resolve));
});
EM_JS(void,browser_output_size,(int width,int height),{
    Module['fa18CanvasWidth'] = width;
    Module['fa18CanvasHeight'] = height;
    Module['fa18FitCanvas']();
});
int native_browser_prepare_window(SDL_Window *window,int width,int height) {
    /* SDL owns the fixed native render surface. Report it to CSS, never
     * derive its dimensions or the field of view from the tab's size. */
    if(width<1 || height<1) {
        SDL_SetError("Browser render buffer size was not initialized");return -1;
    }
    /* SDL3 detects the launcher's CSS sizing during CreateWindow and adopts
     * that visible size. Restore the requested backing buffer explicitly;
     * subsequent tab resizing remains exclusively with the CSS compositor. */
    if(!SDL_SetWindowSize(window,width,height)) return -1;
    browser_output_size(width,height);
    return 0;
}
/* Use the native OFS reader and executable hash gate before enabling Start. */
EMSCRIPTEN_KEEPALIVE int fa18_web_validate_adf(void) {
    FA18MediaInfo info;
    return fa18_media_probe("/data/fa18.adf",&info) && info.ofs && info.supported;
}
EM_JS(void,native_browser_sync_saves,(void),{
    Module['fa18SyncSaves']();
});
