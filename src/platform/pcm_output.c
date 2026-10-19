#include "platform/pcm_output.h"
#include <SDL3/SDL.h>
#include <string.h>
#include <errno.h>
#include <stdlib.h>

enum { PCM_CALLBACK_FRAMES=1024,PCM_WARM_FRAMES=6*PCM_CALLBACK_FRAMES };
void amiga_pcm_consume(AmigaPcmOutput *output,int16_t *samples,unsigned frames) {
    /* PAL production arrives in 20 ms blocks on a 60 Hz browser loop, so
     * adjacent publications can be 33 ms apart. Prime bounded playback with
     * its bounded cushion once, rather than alternating data and silence
     * with a small device callback. An underrun starts a fresh prime. */
    if(output->latency_frames && !output->playback_primed) {
        if(output->queued_frames<output->latency_frames) {
            memset(samples,0,4*frames);return;
        }
        output->playback_primed=1;
    }
    unsigned count=frames<output->queued_frames?frames:output->queued_frames;
    unsigned first=AMIGA_PCM_RING_FRAMES-output->read_frame;
    if(first>count) first=count;
    if(first) memcpy(samples,output->ring+2*output->read_frame,4*first);
    if(count>first) memcpy(samples+2*first,output->ring,4*(count-first));
    if(frames>count) {
        memset(samples+2*count,0,4*(frames-count));
        output->playback_primed=0;
    }
    output->read_frame=(output->read_frame+count)%AMIGA_PCM_RING_FRAMES;
    output->queued_frames-=count;
}
static void SDLCALL consume(void *context,SDL_AudioStream *stream,int additional,int total) {
    /* SDL runs this callback with the stream locked, serialized with
     * SDL_LockAudioStream. Only copied PCM crosses threads; the callback
     * never executes game/sample sequencing. */
    int16_t samples[2*PCM_CALLBACK_FRAMES];
    (void)total;
    AmigaPcmOutput *output=context;
    while(additional>0) {
        unsigned frames=(unsigned)additional/4;
        if(!frames) break;
        if(frames>PCM_CALLBACK_FRAMES) frames=PCM_CALLBACK_FRAMES;
        amiga_pcm_consume(output,samples,frames);
        if(!SDL_PutAudioStreamData(stream,samples,(int)(4*frames))) break;
        if(output->startup_frames<PCM_WARM_FRAMES) output->startup_frames+=frames;
        additional-=(int)(4*frames);
    }
}

static void little32(uint8_t *p,uint32_t n) {
    for(unsigned i=0;i<4;++i) p[i]=(uint8_t)(n>>(8*i));
}
static int header(AmigaPcmOutput *output) {
    uint8_t bytes[44]={0};
    memcpy(bytes,"RIFF",4);little32(bytes+4,36+output->bytes);
    memcpy(bytes+8,"WAVEfmt ",8);little32(bytes+16,16);
    bytes[20]=1;bytes[22]=2;little32(bytes+24,output->rate);
    little32(bytes+28,output->rate*4);bytes[32]=4;bytes[34]=16;
    memcpy(bytes+36,"data",4);little32(bytes+40,output->bytes);
    return fwrite(bytes,1,sizeof bytes,output->wave)==sizeof bytes;
}
int amiga_pcm_open(AmigaPcmOutput *output,unsigned rate,int audible,const char *wave,
                   char *error,size_t capacity) {
    memset(output,0,sizeof *output);output->rate=rate;
    if(wave) {
        output->wave=fopen(wave,"wb");
        if(!output->wave || setvbuf(output->wave,output->wave_buffer,_IOFBF,sizeof output->wave_buffer) || !header(output)) {
            if(capacity) snprintf(error,capacity,"Cannot create PCM capture %s: %s",wave,strerror(errno));
            amiga_pcm_close(output);return 0;
        }
    }
    if(audible) {
        output->ring=calloc(AMIGA_PCM_RING_FRAMES,4);
        if(!output->ring) {
            if(capacity) snprintf(error,capacity,"Cannot allocate fixed PCM ring");
            amiga_pcm_close(output);return 0;
        }
        const SDL_AudioSpec spec={SDL_AUDIO_S16,2,(int)rate};
#ifdef __EMSCRIPTEN__
        /* Asyncify/rAF stalls can leave seconds of catch-up PCM queued even
         * after simulation has caught up. Reserve 6 ms of a 60 ms delivery
         * budget for the device, and prime the remaining 54 ms ring before
         * playback. A partially filled start leaves recurring gaps when the
         * 60 Hz producer publishes adjacent PAL blocks 33 ms apart.
         * SDL doubles the browser hint to a 256-frame callback (~6 ms),
         * rather than the desktop's doubled 1024-frame hint (~43 ms).
         * Only audible presentation skips stale frames; WAV is lossless. */
        output->latency_frames=rate*54/1000;
        SDL_SetHint(SDL_HINT_AUDIO_DEVICE_SAMPLE_FRAMES,"128");
#else
        SDL_SetHint(SDL_HINT_AUDIO_DEVICE_SAMPLE_FRAMES,"1024");
#endif
        if(SDL_InitSubSystem(SDL_INIT_AUDIO))
            output->stream=SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK,&spec,consume,output);
        if(!output->stream) {
            if(capacity) snprintf(error,capacity,"Cannot open PCM audio: %s",SDL_GetError());
            amiga_pcm_close(output);return 0;
        }
        if(!SDL_ResumeAudioStreamDevice(output->stream)) {
            if(capacity) snprintf(error,capacity,"Cannot start PCM audio: %s",SDL_GetError());
            amiga_pcm_close(output);return 0;
        }
        /* The audio thread feeds the stream through SDL's chunk queue, which
         * allocates chunks as its write cursor advances. Feed the same frame
         * volume at either callback size to fill its reusable pool before
         * gameplay; six small browser callbacks do not fill one chunk. No
         * game/sample sequencing or captured WAV samples run on this
         * startup handshake. */
        const Uint64 deadline=SDL_GetTicks()+5000;
        for(;;) {
            SDL_LockAudioStream(output->stream);
            const unsigned frames=output->startup_frames;
            SDL_UnlockAudioStream(output->stream);
            if(frames>=PCM_WARM_FRAMES) break;
            if(SDL_AudioStreamDevicePaused(output->stream) || SDL_GetTicks()>=deadline) {
                if(capacity) snprintf(error,capacity,"Cannot initialize PCM device callback buffers");
                amiga_pcm_close(output);return 0;
            }
            SDL_Delay(1);
        }
    }
    return 1;
}
int amiga_pcm_can_write(AmigaPcmOutput *output,unsigned frames) {
    if(!output->stream) return 1;
    SDL_LockAudioStream(output->stream);
    const int room=output->latency_frames?frames<=output->latency_frames:
        frames<=AMIGA_PCM_RING_FRAMES-output->queued_frames;
    SDL_UnlockAudioStream(output->stream);
    return room;
}
int amiga_pcm_write(AmigaPcmOutput *output,const int16_t *samples,unsigned frames) {
    output->error=NULL;
    if(frames>UINT32_MAX/4 || (output->wave && output->bytes>UINT32_MAX-36-4*frames)) return 0;
    if(output->stream) {
        SDL_LockAudioStream(output->stream);
        if(output->latency_frames?frames>output->latency_frames:
           frames>AMIGA_PCM_RING_FRAMES-output->queued_frames) {
            SDL_UnlockAudioStream(output->stream);
            output->error=output->latency_frames?"PCM block exceeds playback latency budget":
                "Fixed PCM ring exhausted; queued PCM was preserved";
            return 0;
        }
        if(output->latency_frames && output->queued_frames+frames>output->latency_frames) {
            const unsigned stale=output->queued_frames+frames-output->latency_frames;
            output->read_frame=(output->read_frame+stale)%AMIGA_PCM_RING_FRAMES;
            output->queued_frames-=stale;
            output->discarded_frames+=stale;
        }
        const unsigned write=(output->read_frame+output->queued_frames)%AMIGA_PCM_RING_FRAMES;
        unsigned first=AMIGA_PCM_RING_FRAMES-write;
        if(first>frames) first=frames;
        if(first) memcpy(output->ring+2*write,samples,4*first);
        if(frames>first) memcpy(output->ring,samples+2*first,4*(frames-first));
        output->queued_frames+=frames;
        SDL_UnlockAudioStream(output->stream);
    }
    if(output->wave) {
        uint8_t bytes[4096];
        unsigned remaining=frames*2;
        while(remaining) {
            unsigned count=remaining>sizeof bytes/2?sizeof bytes/2:remaining;
            for(unsigned i=0;i<count;++i) {
                uint16_t n=(uint16_t)*samples++;
                bytes[2*i]=(uint8_t)n;bytes[2*i+1]=(uint8_t)(n>>8);
            }
            if(fwrite(bytes,2,count,output->wave)!=count) return 0;
            remaining-=count;
        }
    }
    if(output->wave) output->bytes+=4*frames;
    return 1;
}
int amiga_pcm_close(AmigaPcmOutput *output) {
    int result=1;
    if(output->stream) SDL_DestroyAudioStream(output->stream);
    free(output->ring);
    if(output->wave) {
        if(fseek(output->wave,0,SEEK_SET) || !header(output)) result=0;
        if(fclose(output->wave)) result=0;
    }
    memset(output,0,sizeof *output);return result;
}
