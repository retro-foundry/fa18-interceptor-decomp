/* The cockpit message line. */
#include "game/messages.h"

#include "game/globals.h"
#include "game/memory.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include "game/game_image.h"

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

static void set_bits(uint16_t *a, uint16_t bits) { *a = (uint16_t)(*a | bits); }
static void clear_bits(uint16_t *a, uint16_t bits) { *a = (uint16_t)(*a & ~bits); }

/* The threat or warning to show, in priority order; `code` when none. */
static uint16_t threat_message(uint16_t code) {
    uint8_t threats = native_game_image.page.c4.vars.threat_events, causes = (uint8_t)native_game_image.page.c4.vars.u5B50.warning_causes;

    set_bits(GAME_PTR(uint16_t,COCKPIT_FLAGS), THREAT_SHOWN);
    if (threats & 0x10) return 0x8010;     /* ALERT: IR MISSILE, flashing */
    if (threats & 0x20) return 0x8012;     /* ALERT: RH MISSILE */
    if (causes & 0x40) return 0xC004;      /* FUEL EXHAUSTED, flashing off */
    if (causes & 0x80) return 0xC001;      /* STALL */
    if (causes & 0x02) return 0x8002;      /* LOW FUEL - CRITICAL */
    if (threats & 0x08) { clear_bits(GAME_PTR(uint16_t,COCKPIT_FLAGS), THREAT_SHOWN); return 0x8024; } /* CRUISE MISSILE */
    if (threats & 0x04) { clear_bits(GAME_PTR(uint16_t,COCKPIT_FLAGS), THREAT_SHOWN); return 0x800E; } /* ENEMY IN VICINITY */
    if (causes & 0x01) return 0x0C09;      /* LOW FUEL */
    if (threats & 0x02) { clear_bits(GAME_PTR(uint16_t,COCKPIT_FLAGS), THREAT_SHOWN); return 0x400D; } /* FRIENDLY IN VICINITY */
    return code;
}

static uint16_t wanted_message(void) {
    uint16_t code = native_game_image.page.c4.vars.message_code;

    if (native_game_image.page.c4.vars.u58CC.cockpit_flags & POSTED_HELD) {
        if (!native_game_image.page.c4.vars.message_code) {
            clear_bits(GAME_PTR(uint16_t,COCKPIT_FLAGS), POSTED_HELD);
            code = 0;
        }
        return code;
    }
    if (native_game_image.page.c4.vars.crash_flags & 0x8000) return 0x9C06;      /* CRASH IMMINENT */
    if (native_game_image.page.c4.vars.posted_flags & 0x20) return TIMED;
    if (native_game_image.page.c4.vars.u5B50.warning_causes || native_game_image.page.c4.vars.threat_events) return threat_message(code);
    if (!(native_game_image.page.c4.vars.u58CC.cockpit_flags & KEEP_MESSAGE)) code = 0;
    clear_bits(GAME_PTR(uint16_t,COCKPIT_FLAGS), THREAT_SHOWN);
    return code;
}

/* Load a new entry's flags, sound and time. */
static void load_message(uint16_t code) {
    uint8_t *entry = (GAME_IMAGE_AT(MESSAGE_TABLE) + ((code & ENTRY) * ENTRY_SIZE));

    native_game_image.page.c4.vars.message_code = code;
    native_game_image.page.c4.vars.message_loaded = code;
    clear_bits(((uint16_t *)&native_game_image.page.c4.vars.message_state), TIMING);
    clear_bits(GAME_PTR(uint16_t,COCKPIT_FLAGS), KEEP_MESSAGE);
    Shape_b0_b1B *entry_ref = ((Shape_b0_b1B *)entry);
    native_game_image.page.c4.vars.message_flags_5862 = entry_ref->b0;
    native_game_image.page.c4.vars.message_sound = entry_ref->b1B;
    native_game_image.page.c4.vars.mission_flags_b[7] = (uint8_t)(native_game_image.page.c4.vars.message_flags_5862 & 0x3F);
}

static void start_timing(void) {
    set_bits(((uint16_t *)&native_game_image.page.c4.vars.message_state), TIMING);
    native_game_image.page.c4.vars.mission_flags_b[6] = (((native_game_image.page.c4.vars.posted_flags & 0x20)) ? native_game_image.page.c4.vars.posted_time : native_game_image.page.c4.vars.mission_flags_b[7]);
}

/* One step off the countdown; true when it has run out. */
static int count_down(void) {
    uint8_t left = (uint8_t)(native_game_image.page.c4.vars.mission_flags_b[6] - 1);
    native_game_image.page.c4.vars.mission_flags_b[6] = left;
    return (int8_t)left < 0;
}

/* A flash that has run out settles on its entry; a timed message on none,
 * leaving MESSAGE_LOADED. */
static void end_message(uint16_t code, int settle) {
    native_game_image.page.c4.vars.message_shown = code;
    if (settle) native_game_image.page.c4.vars.message_loaded = code;
    native_game_image.page.c4.vars.message_code = code;
    clear_bits(((uint16_t *)&native_game_image.page.c4.vars.message_state), TIMING);
    clear_bits(((uint16_t *)&native_game_image.page.c4.vars.posted_flags), 0x20);
    clear_bits(GAME_PTR(uint16_t,COCKPIT_FLAGS), POSTED_HELD);
}

static void flash_message(uint16_t code) {
    if (!(native_game_image.page.c4.vars.message_state & TIMING)) start_timing();
    if (!(native_game_image.page.c4.vars.mission_flags_b[2] & ((code & SLOW) ? 4 : 2))) return;
    if ((native_game_image.page.c4.vars.message_state & SECOND_PHASE) && !native_game_image.page.c4.vars.post_input_event) {
        /* Second phase: the next entry, or none for a timed flash. */
        clear_bits(((uint16_t *)&native_game_image.page.c4.vars.message_state), SECOND_PHASE);
        native_game_image.page.c4.vars.message_shown = (code & (FLASH | TIMED)) == (FLASH | TIMED) ? 0 : (uint16_t)(code + 1);
        if (native_game_image.page.c4.vars.message_sound) native_game_image.page.c4.vars.u5B54.s5B54.matrix_side_event_status = (uint8_t)(native_game_image.page.c4.vars.u5B54.s5B54.matrix_side_event_status | 0x08);
        return;
    }
    set_bits(((uint16_t *)&native_game_image.page.c4.vars.message_state), SECOND_PHASE);
    native_game_image.page.c4.vars.message_shown = code;
    if (native_game_image.page.c4.vars.message_sound) native_game_image.page.c4.vars.u5B54.s5B54.matrix_side_event_status = (uint8_t)(native_game_image.page.c4.vars.u5B54.s5B54.matrix_side_event_status | 0x04);
    if (native_game_image.page.c4.vars.mission_flags_b[7] && count_down()) end_message(native_game_image.page.c4.vars.message_shown & ENTRY, 1);
}

static void time_message(uint16_t code) {
    if (!(native_game_image.page.c4.vars.message_state & TIMING)) {
        start_timing();
        native_game_image.page.c4.vars.message_shown = code;
    }
    if ((native_game_image.page.c4.vars.mission_flags_b[2] & 2) && count_down()) end_message(0, 0);
}

void update_message(void) {
    uint16_t code = wanted_message();
    uint8_t kind;

    if ((native_game_image.page.c4.vars.message_loaded & ENTRY) != (code & ENTRY)) load_message(code);
    code = native_game_image.page.c4.vars.message_code;
    if (code & FLASH) flash_message(code);
    else if (code & TIMED) time_message(code);
    else native_game_image.page.c4.vars.message_shown = code;

    kind = (uint8_t)(native_game_image.page.c4.vars.message_flags_5862 & 0xC0);
    native_game_image.page.c4.vars.message_flags_5862 = kind;
    if (native_game_image.page.c4.vars.message_kind != kind) {
        native_game_image.page.c4.vars.message_kind = kind;
        native_game_image.page.c4.vars.message_redraws = 2;
    }
    native_game_image.page.c4.vars.mission_flags_b[2] = 0;
}

void post_message(uint16_t code) {
    uint16_t kind = (uint16_t)(code & 0xFF00);
    native_game_image.page.c4.vars.message_code = code;
    set_bits(GAME_PTR(uint16_t,COCKPIT_FLAGS), POSTED_HELD);
    if (kind & 0x2000) {
        clear_bits(((uint16_t *)&native_game_image.page.c4.vars.message_state), 0x8000);
        set_bits(((uint16_t *)&native_game_image.page.c4.vars.message_state), TIMING);
    } else if (kind == 0x4000 || kind == 0x4800) {
        clear_bits(((uint16_t *)&native_game_image.page.c4.vars.message_state), TIMING);
    }
}
