/* The game's own flight recorder. */
#include "flight/flight_recorder.h"

#include "game/globals.h"
#include "game/memory.h"
#include "input/player_input.h"
#include "flight/simulation_time.h"
#include "game/records.h"
#include "game/shapes.h"
#include "game/game_vars.h"

enum { RECORDING = 0, PLAYING = 1, FULL = 4 };

void record_flight_input(void) {
    uint8_t mode;
    gaddr cursor, words;

    if (!native_simulation_source_due() || !GAME_VAR_GET(Vars_C4, schedule_blocked) || !(GAME_VAR_GET(Vars_C4, cockpit_flags) & 0x40)) return;
    mode = GAME_VAR_GET(Vars_C4, recorder_mode);
    if (mode != RECORDING && mode != PLAYING) return;
    if (GAME_VAR_GET(Vars_C4, post_input_event)) return;
    if (mode == PLAYING) {
        GAME_SET(Shape_w2, GAME_VAR_GET(Vars_C4, playback_words), w2, GAME_VAR_GET(Vars_C4, record_word_b));
        return;
    }
    cursor = GAME_VAR_GET(Vars_C4, recorder_cursor);
    if ((int32_t)(GAME_VAR_GET(Vars_C4, recorder_start) + GAME_VAR_GET(Vars_C4, recorder_size)) <= (int32_t)cursor) {
        GAME_VAR_SET(Vars_C4, recorder_mode, FULL);
        GAME_VAR_SET(Vars_C4, post_input_event, 1);
        GAME_VAR_SET(Vars_C4, recorder_cursor, GAME_VAR_GET(Vars_C4, recorder_start));
        GAME_VAR_SET(Vars_C4, recorder_word_cursor, GAME_VAR_GET(Vars_C4, recorder_words));
        return;
    }
    GAME_SET(Shape_b0, cursor, b0, GAME_VAR_GET(Vars_C4, player_stick));
    GAME_VAR_SET(Vars_C4, recorder_cursor, cursor + 1);
    words = GAME_VAR_GET(Vars_C4, recorder_word_cursor);
    GAME_SET(Shape_w0_w2, words, w0, GAME_VAR_GET(Vars_C4, record_word_a));
    GAME_SET(Shape_w0_w2, words, w2, GAME_VAR_GET(Vars_C4, record_word_b));
    GAME_VAR_SET(Vars_C4, recorder_word_cursor, words + 4);
    GAME_VAR_SET(Vars_C4, record_word_a, 0);
    GAME_VAR_SET(Vars_C4, record_word_b, 0);
}

static int8_t ramp(int8_t old, uint8_t direction, uint8_t up, int step, int limit) {
    int value = old;
    if (!direction) return 0;
    if (direction == up) value = value < 0 ? step : value + step;
    else value = value > 0 ? -step : value - step;
    if (value > limit) value = limit;
    if (value < -limit) value = -limit;
    return (int8_t)value;
}

void update_flight_input(uint32_t player, uint32_t incoming_d0) {
    uint8_t mode = GAME_VAR_GET(Vars_C4, recorder_mode);
    uint8_t stick;

    if (native_simulation_source_due() && !GAME_VAR_GET(Vars_C4, script_record) && mode > 0 && mode <= 3) {
        gaddr bytes = GAME_VAR_GET(Vars_C4, playback_bytes);
        gaddr words = GAME_VAR_GET(Vars_C4, playback_words);
        uint32_t word_end;
        uint32_t last_d0;
        int ended;
        GAME_VAR_SET(Vars_C4, player_stick, GAME_GET(Shape_b0, bytes++, b0));
        GAME_VAR_SET(Vars_C4, playback_bytes, bytes);
        GAME_VAR_SET(Vars_C4, record_word_a, GAME_GET_AS(u16, Shape_w0_w2, words, w0));
        if (mode != 1) GAME_VAR_SET(Vars_C4, record_word_b, GAME_GET_AS(u16, Shape_w0_w2, words, w2));
        words += 4;
        word_end = GAME_VAR_GET(Vars_C4, recorder_words) + GAME_VAR_GET(Vars_C4, recorder_size) * 4;
        if ((int32_t)word_end <= (int32_t)words) words = GAME_VAR_GET(Vars_C4, recorder_words);
        GAME_VAR_SET(Vars_C4, playback_words, words);
        last_d0 = word_end;
        for (;;) {
            gaddr scan = bytes;
            ended = GAME_GET(Shape_b0, scan++, b0) == 0xFF && GAME_GET(Shape_b0, scan++, b0) == 0xFF && GAME_GET(Shape_b0, scan++, b0) == 0xFF;
            if (ended || bytes == GAME_VAR_GET(Vars_C4, recorder_cursor)) break;
            last_d0 = GAME_VAR_GET(Vars_C4, recorder_start) + GAME_VAR_GET(Vars_C4, recorder_size);
            if ((int32_t)last_d0 > (int32_t)bytes) break;
            bytes = GAME_VAR_GET(Vars_C4, recorder_start);
                GAME_VAR_SET(Vars_C4, playback_bytes, bytes);
            GAME_VAR_SET(Vars_C4, playback_words, GAME_VAR_GET(Vars_C4, recorder_words) + 4);
        }
        if (ended || bytes == GAME_VAR_GET(Vars_C4, recorder_cursor)) {
            if (GAME_VAR_GET(Vars_C4, playback_bytes)) {
                GAME_VAR_SET(Vars_C4, playback_bytes, GAME_VAR_GET(Vars_C4, recorder_start) + 1);
                GAME_VAR_SET(Vars_C4, playback_words, GAME_VAR_GET(Vars_C4, recorder_words) + 8);
                GAME_VAR_SET(Vars_C4, recorder_mode, 3);
                GAME_VAR_SET(Vars_C4, sequence_phase, 1);
            }
            incoming_d0 = last_d0;
            if (!GAME_VAR_GET(Vars_C4, key_taken) && !(incoming_d0 & 0x80u)) {
                GAME_VAR_SET(Vars_C4, key_taken, 1);
                if (GAME_VAR_GET_AS(s8, Vars_C4, key_count) < 10) {
                    int8_t slot = GAME_VAR_GET_AS(s8, Vars_C4, key_write);
                    if (slot >= 10) slot = 0;
                    GAME_VAR_SET_OFF(u8, Vars_C4, key_raw, (gaddr)(int32_t)slot, (uint8_t)incoming_d0);
                    GAME_VAR_SET(Vars_C4, key_write, (uint8_t)(slot + 1));
                    GAME_VAR_SET(Vars_C4, key_count, (uint8_t)(GAME_VAR_GET(Vars_C4, key_count) + 1));
                    GAME_VAR_SET_OFF(u8, Vars_C4, key_translated, (gaddr)(int32_t)GAME_VAR_GET_AS(s8, Vars_C4, key_translated_write), GAME_VAR_GET_OFF(u8, Vars_C3, key_table, (uint8_t)incoming_d0));
                }
            }
            GAME_VAR_SET(Vars_C4, key_state, 0);
            GAME_VAR_SET(Vars_C4, key_state_01, 0);
            GAME_VAR_SET(Vars_C4, key_state_02, 0);
            return;
        }
    }

    if (!GAME_VAR_GET(Vars_C4, script_record)) {
        if (GAME_GET(ControlRecord, player, f7C) & 0x0F) return;
        if (!GAME_VAR_GET(Vars_C4, post_input_event)) {
            int8_t function = GAME_VAR_GET_AS(s8, Vars_C4, function_key_level);
            /* C1B35A tests the stored byte before C1B35E clamps negative
             * requests to zero. C1B36C skips mode 1, not mode 2. A stored
             * $FF must still release a matching zero throttle phase. */
            if (function && mode != 3 && mode != 1) {
                if (function < 0) function = 0;
                uint8_t trim = GAME_GET(ControlRecord, player, f39) & 0x0F;
                int8_t difference = (int8_t)(function - GAME_GET(ControlRecord, player, f2B));
                if (difference < 0) {
                    if (difference < -8 || trim < 2) set_throttle_input(2);
                    else set_throttle_input(0);
                } else if (difference > 0) {
                    if (difference > 8 || trim < 2) set_throttle_input(1);
                    else set_throttle_input(0);
                } else if (GAME_GET_AS(s8, ControlRecord, player, f2B) < 0x78 ||
                           (GAME_GET(ControlRecord, player, f03) & 8) || !(GAME_GET(ControlRecord, player, f02b) & 0x20)) {
                    release_throttle_keys();
                }
            }
        }
        if (mode == 0 || mode == 1) record_flight_input();
    }

    if (GAME_GET(ControlRecord, player, state) & 0x10) {
        if (GAME_GET_AS(s16, ControlRecord, player, f4C) >= 0) {
            GAME_SET(ControlRecord, player, f28, 0);
            GAME_SET(ControlRecord, player, f29, 0);
            GAME_SET(ControlRecord, player, f2A, 0);
            return;
        }
        GAME_SET(ControlRecord, player, state, GAME_GET(ControlRecord, player, state) & (uint8_t)~0x10u);
    }
    stick = GAME_GET(ControlRecord, player, controls);
    /* These bytes are discrete input history, not angular displacement.
     * Playback supplies one sample per source quantum. Advancing a fraction
     * of the ramp after every repeated sample loses short stick pulses. The
     * held response is integrated by the matrix owner at every 50/60 Hz step. */
    if(!native_simulation_source_due()) return;
    const unsigned masks[3]={0x30,0xc0,0x0c},up[3]={0x10,0x40,4},steps[3]={1,1,3},limits[3]={20,20,60};
    for(unsigned i=0;i<3;++i) {
        const gaddr at=player+0x28+i;const uint8_t old=GAME_GET(Shape_b0, at, b0);
        const uint8_t target=(uint8_t)ramp((int8_t)old,stick&masks[i],(uint8_t)up[i],(int)steps[i],(int)limits[i]);
        GAME_SET(Shape_b0, at, b0, target);
    }
}
