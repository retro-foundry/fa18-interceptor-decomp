#ifndef FA18_MODEL_CACHE_AUDIO_GUARD_H
#define FA18_MODEL_CACHE_AUDIO_GUARD_H
#include "audio/mixer.h"
#include "game/storage.h"
/* Only for the owned tick/advance + waveform-copy callback. Other callback
 * effects need their own contract. Nonzero program delays decline reuse. */
int mc_audio_eligible(const NativeAudio *,const NativeStorage *);
#endif
