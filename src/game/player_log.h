#ifndef FA18_PLAYER_LOG_H
#define FA18_PLAYER_LOG_H
#include <stdint.h>
/* The 78-byte pilot log is a disk record in the Amiga's byte order. Its words
 * (the three at +0, the long at +8 and the twelve at +54) are held in the
 * host's order while the game runs; the swap is its own inverse, applied when
 * the record is read from and written to a file. Bytes are unaffected. */
static inline void native_player_log_swap(uint8_t *log) {
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
    unsigned i;
    uint8_t t;
    for(i=0;i<6;i+=2) { t=log[i]; log[i]=log[i+1]; log[i+1]=t; }
    t=log[8]; log[8]=log[11]; log[11]=t;
    t=log[9]; log[9]=log[10]; log[10]=t;
    for(i=54;i<78;i+=2) { t=log[i]; log[i]=log[i+1]; log[i+1]=t; }
#else
    (void)log;
#endif
}
#endif
