#ifndef FA18_NATIVE_DISPLAY_TIMING_H
#define FA18_NATIVE_DISPLAY_TIMING_H
/* SDL reports zero when refresh is unknown (including its dummy driver).
 * Presentation policy only; the original game/service clocks are separate. */
static unsigned native_display_render_rate(int refresh_hz) {
    return refresh_hz>0?(unsigned)refresh_hz:60u;
}
#endif
