#ifndef FA18_PLAYER_LOG_H
#define FA18_PLAYER_LOG_H
#include <stdint.h>
#include "game/record.h"
/* The 78-byte pilot log is a disk record in the Amiga's byte order. Its words
 * (the three at +0, the long at +8 and the twelve at +54) are held in the
 * host's order while the game runs; the swap is its own inverse, applied when
 * the record is read from and written to a file. Bytes are unaffected. */
/* The 78-byte pilot log, as the game works on it (word and long fields in host order; see below). */
typedef struct GAME_PACKED PlayerLog {
    uint16_t started;                 /* +00: set to 1 when a flight is recorded; zero for a fresh log */
    uint16_t grade;                   /* +02: the grade of the last flight (refresh_postflight_grade) */
    uint16_t enlistments;             /* +04: zero until the first enlistment is finished */
    uint8_t last_mode;                /* +06: the mode of the last flight */
    uint8_t last_attempts;            /* +07: its attempt count (0 to 3) */
    uint32_t flight_seconds;          /* +08: accumulated flight time */
    uint8_t unknown_0C[4];
    uint16_t counter_10;              /* +10 (not byte-swapped by the file swap): counted up when a context ends (menu_context_finish) */
    uint8_t mode_attempts[12];        /* +12 (hex): per mode, the attempts so far (0 to 3; also the enabled flags the menu reads) */
    uint8_t callsign[24];             /* +1E: the pilot name */
    uint16_t training_outcomes;       /* +36: counted for the outcome of modes 3 to 8 */
    uint16_t flights;                 /* +38: counted at every recorded flight */
    uint16_t cannon_rounds;           /* +3A: the cannon takes 3 per burst */
    uint16_t cannon_hits;             /* +3C: counted in the scene motion hit test */
    uint16_t released_class_48;       /* +3E: counted when the released weapon is of class 48 */
    uint16_t candidates_type_1;       /* +40: counted by the candidate scan (object type 1) */
    uint16_t released_other;          /* +42: counted when the released weapon is of another class */
    uint16_t candidates_type_0;       /* +44: counted by the candidate scan (object type 0) */
    uint16_t crashes;                 /* +46: counted at a crash */
    uint16_t statistics_48;           /* +48: counted by the candidate scan */
    uint16_t statistics_4A[2];        /* +4A */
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
GAME_FIELD_AT(PlayerLog, training_outcomes, training_outcomes, 0x36);
GAME_FIELD_AT(PlayerLog, crashes, crashes, 0x46);
GAME_FIELD_AT(PlayerLog, statistics_4A, statistics_4A, 0x4A);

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
