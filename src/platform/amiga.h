#ifndef FA18_AMIGA_H
#define FA18_AMIGA_H
#include <stdint.h>
#include "platform/counter.h"
#include <stddef.h>
#include "game/frontend.h"
#if defined(FA18_AMIGA_AGA040) || defined(FA18_AMIGA_RTG040) || \
    defined(FA18_AMIGA_AGA060) || defined(FA18_AMIGA_RTG060)
#define NATIVE_AMIGA_SIMULATION_HZ(service_hz) ((service_hz)/2)
#else
/* Legacy 020 RTG keeps its existing full service rate. */
#define NATIVE_AMIGA_SIMULATION_HZ(service_hz) (service_hz)
#endif
#ifdef FA18_AMIGA_AGA060
#define NATIVE_AMIGA_LABEL "AGA-060"
#define NATIVE_AMIGA_LOG "PROGDIR:fa18-aga060.log"
#define NATIVE_AMIGA_CPU "68060"
#define NATIVE_AMIGA_VIDEO_DESCRIPTION "Kalms C2P to double buffered AGA"
#elif defined(FA18_AMIGA_AGA040)
#define NATIVE_AMIGA_LABEL "AGA-040"
#define NATIVE_AMIGA_LOG "PROGDIR:fa18-aga040.log"
#define NATIVE_AMIGA_CPU "68040+"
#define NATIVE_AMIGA_VIDEO_DESCRIPTION "Kalms C2P to double buffered AGA"
#elif defined(FA18_AMIGA_RTG060)
#define NATIVE_AMIGA_LABEL "RTG-060"
#define NATIVE_AMIGA_LOG "PROGDIR:fa18-rtg060.log"
#define NATIVE_AMIGA_CPU "68060"
#define NATIVE_AMIGA_VIDEO_DESCRIPTION "direct indexed RTG"
#elif defined(FA18_AMIGA_RTG040)
#define NATIVE_AMIGA_LABEL "RTG-040"
#define NATIVE_AMIGA_LOG "PROGDIR:fa18-rtg040.log"
#define NATIVE_AMIGA_CPU "68040+"
#define NATIVE_AMIGA_VIDEO_DESCRIPTION "direct indexed RTG"
#else
#define NATIVE_AMIGA_LABEL "RTG"
#define NATIVE_AMIGA_LOG "PROGDIR:fa18-rtg.log"
#define NATIVE_AMIGA_CPU "68020+"
#define NATIVE_AMIGA_VIDEO_DESCRIPTION "direct indexed RTG"
#endif
enum { NATIVE_AMIGA_VIDEO_WIDTH=320,NATIVE_AMIGA_VIDEO_HEIGHT=200 };
struct Screen;struct Window;struct MsgPort;struct timerequest;struct IOAudio;
typedef struct {
    struct Screen *screen;
    struct Window *window;
    unsigned width,height,service_hz;
    uint32_t colours[256],packet[770];
    int palette_valid;
    unsigned transfers,palette_loads;
    void *backend; /* Owned by the selected display implementation. */
} NativeAmigaVideo;
typedef struct {
    struct MsgPort *port;
    struct timerequest *request;
    uint32_t frequency,us_per_tick_q12;
    int opened;
} NativeAmigaClock;
enum { NATIVE_AMIGA_AUDIO_RATE=48000,NATIVE_AMIGA_AUDIO_FRAMES=960 };
typedef struct {
    struct MsgPort *port;
    struct IOAudio *control,*request[4][2],*update[4];
    uint8_t *chip_pool;
    uint32_t lengths[4][2];
    unsigned next[4],last[4],period[4],volume[4],submissions;
    int opened,sent[4][2],update_sent[4],has_last[4],output_valid[4],failed;
} NativeAmigaAudio;
int native_amiga_video_open(NativeAmigaVideo *video,char *error,size_t capacity);
int native_amiga_video_events(NativeAmigaVideo *video,NativeFrontend *game);
/* NULL indices changes only the palette, without a transfer or AGA flip. */
int native_amiga_video_present(NativeAmigaVideo *video,const uint8_t *indices,const uint32_t colours[256],int extended_palette);
void native_amiga_video_close(NativeAmigaVideo *video);
int native_amiga_clock_open(NativeAmigaClock *clock);
NativeCounter native_amiga_clock_now(void);
/* Replace the EClock by a virtual one that an outside driver steps (see amiga_common.c). */
void native_amiga_clock_lockstep(const char *directory,uint32_t frequency);
/* Flight updates the driver has granted so far (the second number of <dir>/step). */
uint32_t native_amiga_clock_lockstep_grants(void);
/* The stage routine the original is in (the third number of <dir>/step). */
uint32_t native_amiga_clock_lockstep_stage(void);
/* The name of the screen the game is on, reported to the driver with every acknowledgement. */
void native_amiga_clock_lockstep_screen(const char *name);
/* Relative EClock ticks; returns consumed input/break signals from Wait(). */
uint32_t native_amiga_clock_wait(NativeAmigaClock *clock,uint32_t ticks,uint32_t wake_signals);
void native_amiga_clock_close(NativeAmigaClock *clock);
int native_amiga_audio_open(NativeAmigaAudio *audio,char *error,size_t capacity);
int native_amiga_audio_update(NativeAmigaAudio *audio,const NativeAudio *voices);
void native_amiga_audio_event(void *context,const NativeAudioEvent *event);
void native_amiga_audio_close(NativeAmigaAudio *audio);
#endif
