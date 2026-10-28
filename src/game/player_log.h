#ifndef FA18_PLAYER_LOG_H
#define FA18_PLAYER_LOG_H
#include <stdint.h>
#include "game/record.h"
/* The 78-byte pilot log is a disk record in the Amiga's byte order. Its words
 * (the three at +0, the long at +8, the word at +16 and the twelve at +54) are held in the
 * host's order while the game runs; the swap is its own inverse, applied when
 * the record is read from and written to a file. Bytes are unaffected. */
/* The 78-byte pilot log, as the game works on it (word and long fields in host order; see below). */
GAME_PACK_BEGIN
typedef struct GAME_PACKED PlayerLog {
    uint16_t started;                 /* +00: set to 1 when a flight is recorded; zero for a fresh log */
    uint16_t grade;                   /* +02: the grade of the last flight (refresh_postflight_grade) */
    uint16_t enlistments;             /* +04: zero until the first enlistment is finished */
    uint8_t last_mode;                /* +06: the mode of the last flight */
    uint8_t last_attempts;            /* +07: its attempt count (0 to 3) */
    uint32_t flight_seconds;          /* +08: accumulated flight time */
    uint8_t unused_0C[4];                /* +0C: read by no routine that takes the log pointer */
    uint16_t counter_10;              /* +10: counted up when a context ends (menu_context_finish) */
    uint8_t mode_attempts[12];        /* +12 (hex): per mode, the attempts so far (0 to 3; also the enabled flags the menu reads) */
    uint8_t callsign[24];             /* +1E: the pilot name */
    uint16_t missions_started;        /* +36: "TOTAL MISSIONS STARTED" (the original's log screen prints $36 there) */
    uint16_t missions_completed;      /* +38: "MISSIONS SUCCESSFULLY COMPLETED" (printed from $38) */
    uint16_t cannon_fired;            /* +3A: M61 rounds fired (3 per burst) */
    uint16_t cannon_hits;             /* +3C: M61 hits */
    uint16_t amraams_fired;           /* +3E: AIM-120 fired (released weapon class 48) */
    uint16_t amraam_hits;             /* +40 */
    uint16_t sidewinders_fired;       /* +42: AIM-9L fired */
    uint16_t sidewinder_hits;         /* +44 */
    uint16_t crashes;                 /* +46: "CRASHES" */
    uint16_t missile_hits_taken;      /* +48: "HITS FROM MISSILES" */
    uint16_t unused_4A[2];            /* +4A: likewise */
} PlayerLog;
GAME_RECORD_SIZE(PlayerLog, 0x4E);
GAME_FIELD_AT(PlayerLog, started, started, 0x00);
GAME_FIELD_AT(PlayerLog, grade, grade, 0x02);
GAME_FIELD_AT(PlayerLog, enlistments, enlistments, 0x04);
GAME_FIELD_AT(PlayerLog, last_mode, last_mode, 0x06);
GAME_FIELD_AT(PlayerLog, flight_seconds, flight_seconds, 0x08);
GAME_FIELD_AT(PlayerLog, counter_10, counter_10, 0x10);
GAME_FIELD_AT(PlayerLog, mode_attempts, mode_attempts, 0x12);
GAME_FIELD_AT(PlayerLog, callsign, callsign, 0x1E);
GAME_FIELD_AT(PlayerLog, missions_started, missions_started, 0x36);
GAME_FIELD_AT(PlayerLog, crashes, crashes, 0x46);
GAME_FIELD_AT(PlayerLog, unused_4A, unused_4A, 0x4A);

static inline void native_player_log_swap(uint8_t *log) {
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
    unsigned i;
    uint8_t t;
    for(i=0;i<6;i+=2) { t=log[i]; log[i]=log[i+1]; log[i+1]=t; }
    t=log[8]; log[8]=log[11]; log[11]=t;
    t=log[9]; log[9]=log[10]; log[10]=t;
    t=log[16]; log[16]=log[17]; log[17]=t;
    for(i=54;i<78;i+=2) { t=log[i]; log[i]=log[i+1]; log[i+1]=t; }
#else
    (void)log;
#endif
}
GAME_PACK_END
#endif
