/* Compile the actual Amiga byte-boundary branch next to the host PCM oracle.
 * Only exported mixer names change; no Amiga playback code is copied here. */
#define FA18_HARDWARE_AUDIO_TEST
#define native_pcm_filter_begin native_pcm_filter_begin_clock32
#define native_pcm_filter_process native_pcm_filter_process_clock32
#define native_audio_bind native_audio_bind_clock32
#define native_audio_request_channel native_audio_request_channel_clock32
#define native_audio_tick native_audio_tick_clock32
#define native_audio_render native_audio_render_clock32
#define native_audio_advance native_audio_advance_clock32
#include "audio/mixer.c"
