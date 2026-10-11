#include <stdio.h>
#include "platform/frame_pacer.h"
#include "platform/display_timing.h"
#define CHECK(x) do { if (!(x)) { fprintf(stderr, "line %d: %s\n", __LINE__, #x); return 1; } } while (0)
int main(void) {
    FA18FramePacer p;
    uint64_t now;
    unsigned i;
    fa18_frame_pacer_init(&p, 1000, 10000003);
    now = 1000;
    for (i = 0; i < 5000; ++i) now = fa18_frame_pacer_next(&p, now);
    CHECK(now == 1000 + UINT64_C(1000000300));
    fa18_frame_pacer_init(&p, 0, 1000000);
    CHECK(fa18_frame_pacer_next(&p, 3500) == 20000);
    CHECK(fa18_frame_pacer_next(&p, 41000) == 40000);
    CHECK(fa18_frame_pacer_next(&p, 45000) == 60000);
    CHECK(fa18_frame_pacer_next(&p, 250000) == 250000);
    CHECK(fa18_frame_pacer_next(&p, 253500) == 270000);
    CHECK(native_display_render_rate(120)==120);
    CHECK(native_display_render_rate(144)==144);
    CHECK(native_display_render_rate(0)==60);
    CHECK(native_display_render_rate(-1)==60);
    fa18_frame_pacer_init(&p,0,10000003);
    fa18_frame_pacer_retime(&p,0,native_display_render_rate(120));
    now=0;
    for(i=0;i<120;++i) now=fa18_frame_pacer_next(&p,now);
    CHECK(now==10000003);
    /* Same display must not keep resetting the next deadline. */
    uint64_t deadline=p.deadline;unsigned remainder=p.remainder;
    fa18_frame_pacer_retime(&p,now+99,120);
    CHECK(p.deadline==deadline && p.remainder==remainder);
    now=fa18_frame_pacer_next(&p,now);
    CHECK(p.remainder!=0);
    fa18_frame_pacer_retime(&p,now,144);
    CHECK(p.remainder==0 && p.deadline==now);
    deadline=now;
    for(i=0;i<144;++i) now=fa18_frame_pacer_next(&p,now);
    CHECK(now==deadline+10000003);
    fa18_frame_pacer_retime(&p,now,60);
    deadline=now;
    for(i=0;i<60;++i) now=fa18_frame_pacer_next(&p,now);
    CHECK(now==deadline+10000003);
    puts("Host pacing: fractional clock, ordinary lateness and stall recovery pass");
    return 0;
}
