#include "platform/browser.h"
#include "assets/media.h"
#include <emscripten.h>

EM_ASYNC_JS(void,native_browser_wait_frame,(void),{
    await new Promise(resolve => requestAnimationFrame(resolve));
});
EM_JS(int,browser_initial_size,(int *width,int *height),{
    const fittedWidth = Module['fa18CanvasWidth'] | 0;
    const fittedHeight = Module['fa18CanvasHeight'] | 0;
    if (fittedWidth < 1 || fittedHeight < 1) return -1;
    HEAP32[width >> 2] = fittedWidth;
    HEAP32[height >> 2] = fittedHeight;
    return 0;
});
int native_browser_prepare_window(SDL_Window *window) {
    int width,height;
    if(browser_initial_size(&width,&height)<0) return SDL_SetError("Browser canvas size was not initialized");
    SDL_SetWindowSize(window,width,height);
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
