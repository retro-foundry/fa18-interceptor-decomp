#ifndef FA18_AMIGA_AUDIO_BUFFERS_H
#define FA18_AMIGA_AUDIO_BUFFERS_H
#include "game/storage.h"
/* Paula buffers have an even byte count. Native loads retain byte-storage
 * aliasing and 020+ word alignment rules; no source-identity assumption is
 * made, so edits to a reused sample buffer are still detected. */
static inline uint32_t native_amiga_audio_word(const uint8_t *p) {
#if defined(FA18_AMIGA) && defined(__VBCC__) && defined(__M68K__)
    return native_storage_load32(p);
#else
    return (uint32_t)p[0]<<24|(uint32_t)p[1]<<16|(uint32_t)p[2]<<8|p[3];
#endif
}
static inline int native_amiga_audio_equal(const void *left,const void *right,unsigned bytes) {
    const uint8_t *a=left,*b=right;
    for(;bytes>=4;bytes-=4,a+=4,b+=4)
        if(native_amiga_audio_word(a)!=native_amiga_audio_word(b)) return 0;
    return !bytes || native_storage_load16(a)==native_storage_load16(b);
}
#endif
