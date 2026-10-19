/* The cockpit message line. */
#include "game/messages.h"

#include "game/globals.h"
#include "game/memory.h"
#include "game/shapes.h"
#include "game/game_vars.h"

#define FLASH   0x8000u
#define TIMED   0x4000u
#define SLOW    0x1000u
#define ENTRY   0xFFu

#define ENTRY_SIZE   28
#define ENTRY_SOUND  27

/* COCKPIT_FLAGS bits. */
#define POSTED_HELD   0x01u
#define KEEP_MESSAGE  0x04u
#define THREAT_SHOWN  0x80u

/* MESSAGE_STATE bits. */
#define TIMING        0x2000u
#define SECOND_PHASE  0x0020u

static void set_bits(gaddr a, uint16_t bits) { GAME_SET(Shape_w0, a, w0, (uint16_t)(GAME_GET(Shape_w0, a, w0) | bits)); }
static void clear_bits(gaddr a, uint16_t bits) { GAME_SET(Shape_w0, a, w0, (uint16_t)(GAME_GET(Shape_w0, a, w0) & ~bits)); }

/* The threat or warning to show, in priority order; `code` when none. */
static uint16_t threat_message(uint16_t code) {
    uint8_t threats = GAME_VAR_GET(Vars_C4, threat_events), causes = (uint8_t)GAME_VAR_GET(Vars_C4, warning_causes);

    set_bits(COCKPIT_FLAGS, THREAT_SHOWN);
    if (threats & 0x10) return 0x8010;     /* ALERT: IR MISSILE, flashing */
    if (threats & 0x20) return 0x8012;     /* ALERT: RH MISSILE */
    if (causes & 0x40) return 0xC004;      /* FUEL EXHAUSTED, flashing off */
    if (causes & 0x80) return 0xC001;      /* STALL */
    if (causes & 0x02) return 0x8002;      /* LOW FUEL - CRITICAL */
    if (threats & 0x08) { clear_bits(COCKPIT_FLAGS, THREAT_SHOWN); return 0x8024; } /* CRUISE MISSILE */
    if (threats & 0x04) { clear_bits(COCKPIT_FLAGS, THREAT_SHOWN); return 0x800E; } /* ENEMY IN VICINITY */
    if (causes & 0x01) return 0x0C09;      /* LOW FUEL */
    if (threats & 0x02) { clear_bits(COCKPIT_FLAGS, THREAT_SHOWN); return 0x400D; } /* FRIENDLY IN VICINITY */
    return code;
}

static uint16_t wanted_message(void) {
    uint16_t code = GAME_VAR_GET(Vars_C4, message_code);

    if (GAME_VAR_GET(Vars_C4, cockpit_flags) & POSTED_HELD) {
        if (!GAME_VAR_GET(Vars_C4, message_code)) {
            clear_bits(COCKPIT_FLAGS, POSTED_HELD);
            code = 0;
        }
        return code;
    }
    if (GAME_VAR_GET(Vars_C4, crash_flags) & 0x8000) return 0x9C06;      /* CRASH IMMINENT */
    if (GAME_VAR_GET(Vars_C4, posted_flags) & 0x20) return TIMED;
    if (GAME_VAR_GET(Vars_C4, warning_causes) || GAME_VAR_GET(Vars_C4, threat_events)) return threat_message(code);
    if (!(GAME_VAR_GET(Vars_C4, cockpit_flags) & KEEP_MESSAGE)) code = 0;
    clear_bits(COCKPIT_FLAGS, THREAT_SHOWN);
    return code;
}

/* Load a new entry's flags, sound and time. */
static void load_message(uint16_t code) {
    gaddr entry = MESSAGE_TABLE + (gaddr)((code & ENTRY) * ENTRY_SIZE);

    GAME_VAR_SET(Vars_C4, message_code, code);
    GAME_VAR_SET(Vars_C4, message_loaded, code);
    clear_bits(MESSAGE_STATE, TIMING);
    clear_bits(COCKPIT_FLAGS, KEEP_MESSAGE);
    GAME_SET(Shape_b0, MESSAGE_FLAGS, b0, GAME_GET(Shape_b0_b1B, entry, b0));
    GAME_VAR_SET(Vars_C4, message_sound, GAME_GET(Shape_b0_b1B, entry, b1B));
    GAME_VAR_SET(Vars_C4, message_time, (uint8_t)(GAME_GET(Shape_b0, MESSAGE_FLAGS, b0) & 0x3F));
}

static void start_timing(void) {
    set_bits(MESSAGE_STATE, TIMING);
    GAME_VAR_SET(Vars_C4, message_countdown, (((GAME_VAR_GET(Vars_C4, posted_flags) & 0x20)) ? GAME_VAR_GET(Vars_C4, posted_time) : GAME_VAR_GET(Vars_C4, message_time)));
}

/* One step off the countdown; true when it has run out. */
static int count_down(void) {
    uint8_t left = (uint8_t)(GAME_VAR_GET(Vars_C4, message_countdown) - 1);
    GAME_VAR_SET(Vars_C4, message_countdown, left);
    return (int8_t)left < 0;
}

/* A flash that has run out settles on its entry; a timed message on none,
 * leaving MESSAGE_LOADED. */
static void end_message(uint16_t code, int settle) {
    GAME_VAR_SET(Vars_C4, message_shown, code);
    if (settle) GAME_VAR_SET(Vars_C4, message_loaded, code);
    GAME_VAR_SET(Vars_C4, message_code, code);
    clear_bits(MESSAGE_STATE, TIMING);
    clear_bits(POSTED_FLAGS, 0x20);
    clear_bits(COCKPIT_FLAGS, POSTED_HELD);
}

static void flash_message(uint16_t code) {
    if (!(GAME_VAR_GET(Vars_C4, message_state) & TIMING)) start_timing();
    if (!(GAME_VAR_GET(Vars_C4, notify_code) & ((code & SLOW) ? 4 : 2))) return;
    if ((GAME_VAR_GET(Vars_C4, message_state) & SECOND_PHASE) && !GAME_VAR_GET(Vars_C4, post_input_event)) {
        /* Second phase: the next entry, or none for a timed flash. */
        clear_bits(MESSAGE_STATE, SECOND_PHASE);
        GAME_VAR_SET(Vars_C4, message_shown, (code & (FLASH | TIMED)) == (FLASH | TIMED) ? 0 : (uint16_t)(code + 1));
        if (GAME_VAR_GET(Vars_C4, message_sound)) GAME_VAR_SET(Vars_C4, matrix_side_event_status, (uint8_t)(GAME_VAR_GET(Vars_C4, matrix_side_event_status) | 0x08));
        return;
    }
    set_bits(MESSAGE_STATE, SECOND_PHASE);
    GAME_VAR_SET(Vars_C4, message_shown, code);
    if (GAME_VAR_GET(Vars_C4, message_sound)) GAME_VAR_SET(Vars_C4, matrix_side_event_status, (uint8_t)(GAME_VAR_GET(Vars_C4, matrix_side_event_status) | 0x04));
    if (GAME_VAR_GET(Vars_C4, message_time) && count_down()) end_message(GAME_VAR_GET(Vars_C4, message_shown) & ENTRY, 1);
}

static void time_message(uint16_t code) {
    if (!(GAME_VAR_GET(Vars_C4, message_state) & TIMING)) {
        start_timing();
        GAME_VAR_SET(Vars_C4, message_shown, code);
    }
    if ((GAME_VAR_GET(Vars_C4, notify_code) & 2) && count_down()) end_message(0, 0);
}

void update_message(void) {
    uint16_t code = wanted_message();
    uint8_t kind;

    if ((GAME_VAR_GET(Vars_C4, message_loaded) & ENTRY) != (code & ENTRY)) load_message(code);
    code = GAME_VAR_GET(Vars_C4, message_code);
    if (code & FLASH) flash_message(code);
    else if (code & TIMED) time_message(code);
    else GAME_VAR_SET(Vars_C4, message_shown, code);

    kind = (uint8_t)(GAME_GET(Shape_b0, MESSAGE_FLAGS, b0) & 0xC0);
    GAME_SET(Shape_b0, MESSAGE_FLAGS, b0, kind);
    if (GAME_VAR_GET(Vars_C4, message_kind) != kind) {
        GAME_VAR_SET(Vars_C4, message_kind, kind);
        GAME_VAR_SET(Vars_C4, message_redraws, 2);
    }
    GAME_VAR_SET(Vars_C4, notify_code, 0);
}

void take_warning_events(void) {
    if (!(GAME_VAR_GET(Vars_C4, warning_causes) & 0x4200)) return;
    GAME_VAR_SET(Vars_C4, warning_causes, GAME_VAR_GET(Vars_C4, warning_causes) & ~0x4200u);
    GAME_VAR_SET(Vars_C4, event_bits, GAME_VAR_GET(Vars_C4, event_bits) | 8);
}

void post_message(uint16_t code) {
    uint16_t kind = (uint16_t)(code & 0xFF00);
    GAME_VAR_SET(Vars_C4, message_code, code);
    set_bits(COCKPIT_FLAGS, POSTED_HELD);
    if (kind & 0x2000) {
        clear_bits(MESSAGE_STATE, 0x8000);
        set_bits(MESSAGE_STATE, TIMING);
    } else if (kind == 0x4000 || kind == 0x4800) {
        clear_bits(MESSAGE_STATE, TIMING);
    }
}
