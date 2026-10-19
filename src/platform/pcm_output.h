#ifndef AMIGA_PCM_OUTPUT_H
#define AMIGA_PCM_OUTPUT_H
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
enum { AMIGA_PCM_RING_FRAMES=131072 };
typedef struct {
    void *stream;   /* SDL_AudioStream bound to the playback device; NULL when silent */
    uint32_t bytes;
    unsigned rate;
    FILE *wave;
    char wave_buffer[4096];
    int16_t *ring;
    unsigned read_frame,queued_frames;
#ifdef __EMSCRIPTEN__
    int browser_active; /* Timestamped AudioWorklet transport, separate from SDL. */
#endif
    unsigned startup_frames;
    const char *error;
} AmigaPcmOutput;
static inline int amiga_pcm_active(const AmigaPcmOutput *output) {
#ifdef __EMSCRIPTEN__
    return output->browser_active;
#else
    return output->stream!=NULL;
#endif
}
/* Stereo signed 16-bit PCM. Headless callers may capture without a device. */
int amiga_pcm_open(AmigaPcmOutput *output,unsigned rate,int audible,const char *wave,
                   char *error,size_t capacity);
int amiga_pcm_write(AmigaPcmOutput *output,const int16_t *samples,unsigned frames);
/* Anchor browser playback to the gameplay clock, before the first PAL tick. */
void amiga_pcm_start(AmigaPcmOutput *output);
/* Capacity probe for fixed-step catch-up. The main thread is the sole
 * producer, so a successful probe stays valid. */
int amiga_pcm_can_write(AmigaPcmOutput *output,unsigned frames);
int amiga_pcm_close(AmigaPcmOutput *output);
/* Stream callback consumer; caller owns the audio-stream lock. Empty output
 * is silence, as with SDL's former queue; full writes fail without dropping PCM. */
void amiga_pcm_consume(AmigaPcmOutput *output,int16_t *samples,unsigned frames);
#endif
