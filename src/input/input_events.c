#include "input/input_events.h"
#include "game/globals.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include <stdlib.h>
#include "game/game_image.h"

static void observe(const InputEventHooks *h, enum InputEventPhase phase,
                    uint32_t value, gaddr address) {
    if (h->observe) h->observe(h->context, phase, value, address);
}
static uint32_t consume(const InputEventHooks *h, enum InputEventChild child) {
    if (!h->consume) abort();
    return h->consume(h->context, child);
}
static void argument(const InputEventHooks *h, gaddr slot) {
    observe(h, INPUT_ARGUMENT, GAME_REF(Shape_l0, slot)->l0, 0);
}

/* C16EAE: absent events clear the latch; present events consume their word,
 * release the descriptor, then both paths refresh the directional input. */
void consume_external_input_event(const InputEventHooks *h) {
    uint32_t result;
    observe(h, INPUT_FRAME_BEGIN, 6, 0);
    argument(h, EXTERNAL_INPUT_HANDLE);
    result=consume(h, INPUT_EXTERNAL_READ);
    observe(h, INPUT_ARGUMENT_DROP, 0, 0);
    observe(h, INPUT_SOURCE_RESULT, result, 0);
    if (!result) {
        native_game_image.page.c4.vars.external_input_latch = 0;
        observe(h, INPUT_EXTERNAL_EMPTY, 0, 0);
    } else {
        gaddr descriptor=native_game_image.page.c1.vars.external_input_descriptor;
        uint16_t code=GAME_REF(Shape_w6, descriptor)->w6;
        observe(h, INPUT_CODE_LOAD, code, descriptor);
        observe(h, INPUT_CODE_SAVE, code, 0);
        observe(h, INPUT_CODE_TEST, code, 0);
        if (code) {
            observe(h, INPUT_CODE_COMPARE_68, code, 0);
            if (code==0x68) consume(h, INPUT_CODE_68);
            else {
                observe(h, INPUT_CODE_COMPARE_E8, code, 0);
                if (code==0xe8) consume(h, INPUT_CODE_E8);
            }
        }
        /* The dispatcher may replace the descriptor. Reload before clearing. */
        descriptor=native_game_image.page.c1.vars.external_input_descriptor;
        GAME_REF(Shape_w6, descriptor)->w6 = 0;
        observe(h, INPUT_CODE_CLEAR, 0, descriptor);
        argument(h, EXTERNAL_INPUT_RELEASE_HANDLE);
        consume(h, INPUT_EXTERNAL_RELEASE);
        observe(h, INPUT_ARGUMENT_DROP, 0, 0);
    }
    consume(h, INPUT_DIRECTION_REFRESH);
    observe(h, INPUT_FRAME_END, 0, 0);
}

/* C16BF2: the low byte is restored after release; the CPU adapter preserves
 * the other bytes produced by that child rather than returning a clean long. */
uint8_t read_keyboard_event_source(const InputEventHooks *h) {
    uint8_t key=0;
    uint32_t result;
    observe(h, INPUT_FRAME_BEGIN, 6, 0);
    argument(h, KEYBOARD_INPUT_HANDLE);
    result=consume(h, INPUT_KEYBOARD_READ);
    observe(h, INPUT_ARGUMENT_DROP, 0, 0);
    observe(h, INPUT_SOURCE_RESULT, result, 0);
    if (!result) observe(h, INPUT_KEY_EMPTY, 0, 0);
    else {
        gaddr descriptor=native_game_image.page.c1.vars.keyboard_input_descriptor;
        uint16_t code=GAME_REF(Shape_w6, descriptor)->w6;
        key=(uint8_t)code;
        observe(h, INPUT_CODE_LOAD, code, descriptor);
        GAME_REF(Shape_w6, descriptor)->w6 = 0;
        observe(h, INPUT_CODE_CLEAR, 0, descriptor);
        argument(h, KEYBOARD_RELEASE_HANDLE);
        observe(h, INPUT_KEY_SAVE, key, 0);
        consume(h, INPUT_KEYBOARD_RELEASE);
        observe(h, INPUT_ARGUMENT_DROP, 0, 0);
        observe(h, INPUT_KEY_RESTORE, key, 0);
    }
    observe(h, INPUT_FRAME_END, 0, 0);
    return key;
}

/* C16C56: a latched word bypasses decoding. Empty/filtered input returns
 * positive $00FF, while accepted release bytes are sign extended to a word. */
uint16_t poll_raw_keyboard_event(const InputEventHooks *h) {
    uint16_t result, latch=native_game_image.page.c0.vars.raw_key_latch;
    observe(h, INPUT_FRAME_BEGIN, 4, 0);
    observe(h, INPUT_LATCH_TEST, latch, 0);
    if (latch) {
        native_game_image.page.c0.vars.raw_key_latch = 0;
        observe(h, INPUT_LATCH_CLEAR, 0, 0);
        result=native_game_image.page.c1.vars.raw_key_word;
        observe(h, INPUT_LATCH_VALUE, result, 0);
    } else {
        uint8_t raw=(uint8_t)consume(h, INPUT_RAW_SOURCE);
        observe(h, INPUT_RAW_SAVE, raw, 0);
        if (!raw) {
            result=0xff;
            observe(h, INPUT_RAW_EMPTY, result, 0);
        } else {
            uint8_t base=raw&0x7f;
            observe(h, INPUT_RAW_BASE, base, 0);
            observe(h, INPUT_RAW_FILTER, base&0x70, 0);
            if ((base&0x70)==0x70) {
                result=0xff;
                observe(h, INPUT_RAW_EMPTY, result, 0);
            } else {
                observe(h, INPUT_RAW_PRESS, raw&0x80, 0);
                if (raw&0x80) {
                    observe(h, INPUT_RAW_RELEASE, base, 0);
                    base+=0x80;
                }
                result=(uint16_t)(int16_t)(int8_t)base;
                observe(h, INPUT_RAW_RETURN, base, 0);
            }
        }
    }
    observe(h, INPUT_FRAME_END, 0, 0);
    return result;
}

/* C13D34: both button bits consume the mirror only after both readiness
 * gates. Command $77 takes priority; signed values $78..$7F select $79. */
void consume_changed_buttons(const InputEventHooks *h) {
    uint32_t metric=((uint32_t)native_game_image.page.c4.vars.matrix_side_metric);
    uint16_t buttons, flags;
    uint8_t ready, level;
    observe(h, INPUT_BUTTON_METRIC, metric, 0);
    if (!metric) return;
    ready=native_game_image.page.c4.vars.player_ready;
    observe(h, INPUT_BUTTON_READY, ready, 0);
    if (!ready) return;
    buttons=native_game_image.page.c4.vars.input_state_mirror;
    observe(h, INPUT_BUTTON_MASK, buttons, 0);
    if ((buttons&3)!=3) return;
    flags=native_game_image.page.c4.vars.button_command_flags;
    observe(h, INPUT_BUTTON_FLAGS, flags, 0);
    if (flags&8) {
        native_game_image.page.c4.vars.function_key_level = 0x77;
        observe(h, INPUT_BUTTON_COMMAND, 0x77, 0);
    } else {
        level=native_game_image.page.c4.vars.button_command_level;
        observe(h, INPUT_BUTTON_LEVEL, level, 0);
        if ((int8_t)level>=0x78) {
            native_game_image.page.c4.vars.function_key_level = 0x79;
            observe(h, INPUT_BUTTON_COMMAND, 0x79, 0);
        }
    }
    native_game_image.page.c4.vars.input_state_mirror = 0;
    observe(h, INPUT_BUTTON_CLEAR, 0, 0);
}
