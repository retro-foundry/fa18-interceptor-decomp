#include "platform/browser.h"
#include "assets/media.h"
#include "game/game_image.h"
#include <emscripten.h>
/* Read-only phase boundaries for browser qualification. Input still travels
 * through SDL and the original menu/flight consumers. */
EMSCRIPTEN_KEEPALIVE unsigned fa18_web_stage(void) {return native_game_image.stage_callback;}
EMSCRIPTEN_KEEPALIVE unsigned fa18_web_context_state(void) {return native_game_image.context_state;}
EMSCRIPTEN_KEEPALIVE unsigned fa18_web_selected_mode(void) {return native_game_image.mode_select;}
EMSCRIPTEN_KEEPALIVE unsigned fa18_web_flight_ready(void) {
    return native_game_image.stage_callback==STAGE_AFTER_EXPIRY && native_game_image.post_input_aux &&
        !native_game_image.post_input_event && !native_game_image.recorder_mode;
}

EM_ASYNC_JS(double,native_browser_wait_frame,(void),{
    let state = Module['fa18Visibility'];
    if (!state) {
        const context = Module['fa18AudioContext'];
        state = {pause: false, revision: 0,
                 transition: Promise.resolve(), wake: null, error: null};
        state.changed = () => {
            const hidden = document.hidden || Module['fa18ControlsOpen'], revision = ++state.revision;
            if (hidden) state.pause = true;
            // Serialize rapid tab switches: resume must finish after suspend.
            state.transition = state.transition.then(async () => {
                if (revision !== state.revision) return;
                if (hidden) await context.suspend();
                else await context.resume();
                if (revision === state.revision && !document.hidden && !Module['fa18ControlsOpen'] && state.pause) {
                    state.pause = false;
                    if (state.wake) state.wake();
                }
            }).catch(error => {
                state.error = error;
                if (state.wake) state.wake();
            });
        };
        Module['fa18Visibility'] = state;
        document.addEventListener('visibilitychange', state.changed);
        document.addEventListener('fa18controlschange', state.changed);
        if (document.hidden || Module['fa18ControlsOpen']) state.changed();
    }
    for (;;) {
        if (state.error) throw new Error('Cannot change browser suspension: ' + state.error.message);
        if (document.hidden || Module['fa18ControlsOpen'] || state.pause) {
            await new Promise(resolve => {state.wake = resolve;});
        } else {
            await new Promise(resolve => {
                const frame = requestAnimationFrame(resolve);
                // Resume service alongside audio even if a frame request was
                // already pending when hidden. Do not drain PCM for another
                // animation interval before servicing the resumed clock.
                state.wake = () => {cancelAnimationFrame(frame); resolve();};
            });
        }
        state.wake = null;
        if (state.error) continue;
        // A browser may deliver one last animation callback after hiding.
        if (!document.hidden && !Module['fa18ControlsOpen'] && !state.pause) {
            // Use the suspendable device clock for browser elapsed time. In
            // particular, resume can refill the hardware ahead of wall time
            // over several callbacks, especially when resampling at 44.1 kHz.
            // Following that clock preserves the fixed PCM lead without
            // dropping queued samples or accumulating drift over tab switches.
            return Module['fa18AudioContext'].currentTime;
        }
    }
});
EM_JS(double,native_browser_audio_time,(void),{
    return Module['fa18AudioContext'].currentTime;
});
EM_JS(void,native_browser_stop,(void),{
    const state = Module['fa18Visibility'];
    if (state) {
        document.removeEventListener('visibilitychange', state.changed);
        document.removeEventListener('fa18controlschange', state.changed);
    }
});
EM_JS(int,native_browser_take_input_reset,(void),{
    const reset=!!Module['fa18InputReset'];Module['fa18InputReset']=false;return reset;
});
EM_JS(void,browser_output_size,(int width,int height),{
    Module['fa18AspectWidth'] = width;
    Module['fa18AspectHeight'] = height;
    Module['fa18FitCanvas']();
});
int native_browser_prepare_window(SDL_Window *window,int width,int height) {
    /* Initialize the physical surface independently of source-raster rounding.
     * The shell owns automatic versus pinned display-aspect selection. */
    if(width<1 || height<1) {
        SDL_SetError("Browser render buffer size was not initialized");return -1;
    }
    browser_output_size(width,height);
    return native_browser_update_window(window);
}
EM_JS(int,browser_pixel_width,(void),{return Module['fa18CanvasWidth'];});
EM_JS(int,browser_pixel_height,(void),{return Module['fa18CanvasHeight'];});
EM_JS(int,native_browser_window_aspect,(unsigned *width,unsigned *height),{
    const aspect=Module['fa18WindowAspect'];
    if(!aspect) return 0;
    HEAPU32[width>>2]=aspect[0];HEAPU32[height>>2]=aspect[1];return 1;
});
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
