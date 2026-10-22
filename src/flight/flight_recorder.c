/* The game's own flight recorder. */
#include "flight/flight_recorder.h"

#include "game/globals.h"
#include "game/memory.h"
#include "input/player_input.h"
#include "flight/simulation_time.h"
#include "game/records.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include "game/game_image.h"
#include "game/stream.h"

enum { RECORDING = 0, PLAYING = 1, FULL = 4 };

void record_flight_input(void) {
    uint8_t mode;
    uint8_t *cursor;

    if (!native_simulation_source_due() || !native_game_image.page.c4.vars.schedule_blocked || !(native_game_image.page.c4.vars.u58CC.cockpit_flags & 0x40)) return;
    mode = native_game_image.page.c4.vars.recorder_mode;
    if (mode != RECORDING && mode != PLAYING) return;
    if (native_game_image.page.c4.vars.post_input_event) return;
    if (mode == PLAYING) {
        ((GameWord *)game_ptr_get(native_game_image.page.c4.vars.playback_words))[1] = (int16_t)native_game_image.page.c4.vars.record_word_b;
        return;
    }
    cursor = game_ptr_get(native_game_image.page.c4.vars.recorder_cursor);
    if (game_image_ptr(native_game_image.page.c4.vars.recorder_start.address + native_game_image.page.c4.vars.recorder_size) <= cursor) {
        native_game_image.page.c4.vars.recorder_mode = FULL;
        native_game_image.page.c4.vars.post_input_event = 1;
        native_game_image.page.c4.vars.recorder_cursor.address = native_game_image.page.c4.vars.recorder_start.address;
        native_game_image.page.c4.vars.recorder_word_cursor.address = native_game_image.page.c4.vars.recorder_words.address;
        return;
    }
    *cursor = native_game_image.page.c4.vars.player_stick;
    game_ptr_set(native_game_image.page.c4.vars.recorder_cursor, cursor + 1);
    GameWord *const recorded = (GameWord *)game_ptr_get(native_game_image.page.c4.vars.recorder_word_cursor);
    recorded[0] = (int16_t)native_game_image.page.c4.vars.record_word_a;
    recorded[1] = (int16_t)native_game_image.page.c4.vars.record_word_b;
    game_ptr_set(native_game_image.page.c4.vars.recorder_word_cursor, recorded + 2);
    native_game_image.page.c4.vars.record_word_a = 0;
    native_game_image.page.c4.vars.record_word_b = 0;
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

void update_flight_input(ControlRecord *player, uint32_t incoming_d0) {
    uint8_t mode = native_game_image.page.c4.vars.recorder_mode;
    uint8_t stick;

    if (native_simulation_source_due() && !native_game_image.page.c4.vars.script_record && mode > 0 && mode <= 3) {
        uint8_t *bytes = game_ptr_get(native_game_image.page.c4.vars.playback_bytes);
        uint8_t *words = game_ptr_get(native_game_image.page.c4.vars.playback_words);
        uint32_t word_end;
        uint32_t last_d0;
        int ended;
        native_game_image.page.c4.vars.player_stick = *bytes++;
        game_ptr_set(native_game_image.page.c4.vars.playback_bytes, bytes);
        const GameWord *const playback = (const GameWord *)words;
        native_game_image.page.c4.vars.record_word_a = (uint16_t)playback[0];
        if (mode != 1) native_game_image.page.c4.vars.record_word_b = (uint16_t)playback[1];
        words += 4;
        word_end = native_game_image.page.c4.vars.recorder_words.address + native_game_image.page.c4.vars.recorder_size * 4;
        if (game_image_ptr(word_end) <= words) words = game_ptr_get(native_game_image.page.c4.vars.recorder_words);
        game_ptr_set(native_game_image.page.c4.vars.playback_words, words);
        last_d0 = word_end;
        for (;;) {
            const uint8_t *scan = bytes;
            ended = scan[0] == 0xFF && scan[1] == 0xFF && scan[2] == 0xFF;
            if (ended || bytes == game_ptr_get(native_game_image.page.c4.vars.recorder_cursor)) break;
            last_d0 = native_game_image.page.c4.vars.recorder_start.address + native_game_image.page.c4.vars.recorder_size;
            if (game_image_ptr(last_d0) > bytes) break;
            bytes = game_ptr_get(native_game_image.page.c4.vars.recorder_start);
                native_game_image.page.c4.vars.playback_bytes.address = native_game_image.page.c4.vars.recorder_start.address;
            native_game_image.page.c4.vars.playback_words.address = native_game_image.page.c4.vars.recorder_words.address + 4;
        }
        if (ended || bytes == game_ptr_get(native_game_image.page.c4.vars.recorder_cursor)) {
            if (native_game_image.page.c4.vars.playback_bytes.address) {
                native_game_image.page.c4.vars.playback_bytes.address = native_game_image.page.c4.vars.recorder_start.address + 1;
                native_game_image.page.c4.vars.playback_words.address = native_game_image.page.c4.vars.recorder_words.address + 8;
                native_game_image.page.c4.vars.recorder_mode = 3;
                native_game_image.page.c4.vars.sequence_phase = 1;
            }
            incoming_d0 = last_d0;
            if (!native_game_image.page.c4.vars.key_taken && !(incoming_d0 & 0x80u)) {
                native_game_image.page.c4.vars.key_taken = 1;
                if (((int8_t)native_game_image.page.c4.vars.key_count) < 10) {
                    int8_t slot = ((int8_t)native_game_image.page.c4.vars.key_write);
                    if (slot >= 10) slot = 0;
                    native_game_image.page.c4.vars.key_raw[slot] = (uint8_t)incoming_d0;
                    native_game_image.page.c4.vars.key_write = (uint8_t)(slot + 1);
                    native_game_image.page.c4.vars.key_count = (uint8_t)(native_game_image.page.c4.vars.key_count + 1);
                    native_game_image.page.c4.vars.key_translated[(int8_t)native_game_image.page.c4.vars.key_translated_write] = (*(uint8_t *)((uint8_t *)&native_game_image.page.c3.vars.key_table + (uint8_t)incoming_d0));
                }
            }
            native_game_image.page.c4.vars.key_state = 0;
            native_game_image.page.c4.vars.key_state_01 = 0;
            native_game_image.page.c4.vars.key_state_02 = 0;
            return;
        }
    }

    if (!native_game_image.page.c4.vars.script_record) {
        if (player->f7C & 0x0F) return;
        if (!native_game_image.page.c4.vars.post_input_event) {
            int8_t function = ((int8_t)native_game_image.page.c4.vars.function_key_level);
            /* C1B35A tests the stored byte before C1B35E clamps negative
             * requests to zero. C1B36C skips mode 1, not mode 2. A stored
             * $FF must still release a matching zero throttle phase. */
            if (function && mode != 3 && mode != 1) {
                if (function < 0) function = 0;
                uint8_t trim = player->f39 & 0x0F;
                int8_t difference = (int8_t)(function - player->f2B);
                if (difference < 0) {
                    if (difference < -8 || trim < 2) set_throttle_input(2);
                    else set_throttle_input(0);
                } else if (difference > 0) {
                    if (difference > 8 || trim < 2) set_throttle_input(1);
                    else set_throttle_input(0);
                } else if (((int8_t)player->f2B) < 0x78 ||
                           (player->u00.s00.u02.s02.f03 & 8) || !(player->u00.s00.u02.s02.f02b & 0x20)) {
                    release_throttle_keys();
                }
            }
        }
        if (mode == 0 || mode == 1) record_flight_input();
    }

    if (player->u04.s04.u04.s04.state & 0x10) {
        if (((int16_t)player->f4C) >= 0) {
            player->f28 = 0;
            player->f29 = 0;
            player->f2A = 0;
            return;
        }
        player->u04.s04.u04.s04.state = player->u04.s04.u04.s04.state & (uint8_t)~0x10u;
    }
    stick = player->controls;
    /* These bytes are discrete input history, not angular displacement.
     * Playback supplies one sample per source quantum. Advancing a fraction
     * of the ramp after every repeated sample loses short stick pulses. The
     * held response is integrated by the matrix owner at every 50/60 Hz step. */
    if(!native_simulation_source_due()) return;
    const unsigned masks[3]={0x30,0xc0,0x0c},up[3]={0x10,0x40,4},steps[3]={1,1,3},limits[3]={20,20,60};
    uint8_t *const ramps[3]={&player->f28,&player->f29,&player->f2A};
    for(unsigned i=0;i<3;++i)
        *ramps[i]=(uint8_t)ramp((int8_t)*ramps[i],stick&masks[i],(uint8_t)up[i],(int)steps[i],(int)limits[i]);
}
