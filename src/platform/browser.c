#include "platform/browser.h"
#include "assets/media.h"
#include <emscripten.h>

EM_ASYNC_JS(void,native_browser_wait_frame,(void),{
    await new Promise(resolve => requestAnimationFrame(resolve));
});
EM_JS(void,browser_output_size,(int width,int height),{
    Module['fa18AspectWidth'] = width;
    Module['fa18AspectHeight'] = height;
    Module['fa18FitCanvas']();
});
int native_browser_prepare_window(SDL_Window *window,int width,int height) {
    /* The game view retains its screen-selected aspect and source raster.
     * Only the final display surface follows physical viewport pixels. */
    if(width<1 || height<1) {
        SDL_SetError("Browser render buffer size was not initialized");return -1;
    }
    browser_output_size(width,height);
    return native_browser_update_window(window);
}
EM_JS(int,browser_pixel_width,(void),{return Module['fa18CanvasWidth'];});
EM_JS(int,browser_pixel_height,(void),{return Module['fa18CanvasHeight'];});
int native_browser_update_window(SDL_Window *window) {
    int current_width,current_height;
    const int width=browser_pixel_width(),height=browser_pixel_height();
    if(width<1 || height<1) {SDL_SetError("Browser display pixel size is invalid");return -1;}
    if(!SDL_GetWindowSize(window,&current_width,&current_height)) return -1;
    if(width==current_width && height==current_height) return 0;
    return SDL_SetWindowSize(window,width,height)?0:-1;
}
/* Use the native OFS reader and executable hash gate before enabling Start. */
EMSCRIPTEN_KEEPALIVE int fa18_web_validate_adf(void) {
    FA18MediaInfo info;
    return fa18_media_probe("/data/fa18.adf",&info) && info.ofs && info.supported;
}
EM_JS(void,native_browser_sync_saves,(void),{
    Module['fa18SyncSaves']();
});
