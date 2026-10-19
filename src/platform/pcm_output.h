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
    /* Zero preserves every frame. Browser playback bounds presentation age;
     * captured WAV and the game-owned sequencer always retain every frame. */
    unsigned latency_frames,discarded_frames;
    /* A bounded browser stream waits for its prefill before starting or
     * recovering from an underrun; subsequent callbacks consume normally. */
    int playback_primed;
    unsigned startup_frames;
    const char *error;
} AmigaPcmOutput;
/* Stereo signed 16-bit PCM. Headless callers may capture without a device. */
int amiga_pcm_open(AmigaPcmOutput *output,unsigned rate,int audible,const char *wave,
                   char *error,size_t capacity);
int amiga_pcm_write(AmigaPcmOutput *output,const int16_t *samples,unsigned frames);
/* Capacity probe for fixed-step catch-up. The main thread is the sole
 * producer, so a successful probe stays valid. Bounded playback accepts
 * complete blocks up to its limit and retires stale PCM at publication. */
int amiga_pcm_can_write(AmigaPcmOutput *output,unsigned frames);
int amiga_pcm_close(AmigaPcmOutput *output);
/* Stream callback consumer; caller owns the audio-stream lock. Empty output
 * is silence, as with SDL's former queue. Unbounded full writes fail; bounded
 * playback discards the oldest queued frames before publishing current PCM. */
void amiga_pcm_consume(AmigaPcmOutput *output,int16_t *samples,unsigned frames);
#endif
