#include "input/input_events.h"
#include "game/globals.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include <stdlib.h>
#include "game/game_image.h"
#include "game/stream.h"

static uint32_t consume(const InputEventHooks *h, enum InputEventChild child) {
    if (!h->consume) abort();
    return h->consume(h->context, child);
}
static void argument(const InputEventHooks *h, gaddr slot) {

}

/* C16EAE: absent events clear the latch; present events consume their word,
 * release the descriptor, then both paths refresh the directional input. */
void consume_external_input_event(const InputEventHooks *h) {
    uint32_t result;

    argument(h, EXTERNAL_INPUT_HANDLE);
    result=consume(h, INPUT_EXTERNAL_READ);


    if (!result) {
        native_game_image.page.c4.vars.external_input_latch = 0;

    } else {
        uint8_t *descriptor = game_image_ptr(native_game_image.page.c1.vars.external_input_descriptor);
        uint16_t code=(uint16_t)*(GameWord *)(descriptor + 6);



        if (code) {

            if (code==0x68) consume(h, INPUT_CODE_68);
            else {

                if (code==0xe8) consume(h, INPUT_CODE_E8);
            }
        }
        /* The dispatcher may replace the descriptor. Reload before clearing. */
        descriptor = game_image_ptr(native_game_image.page.c1.vars.external_input_descriptor);
        *(GameWord *)(descriptor + 6) = 0;

        argument(h, EXTERNAL_INPUT_RELEASE_HANDLE);
        consume(h, INPUT_EXTERNAL_RELEASE);

    }
    consume(h, INPUT_DIRECTION_REFRESH);

}

/* C16BF2: the low byte is restored after release; the CPU adapter preserves
 * the other bytes produced by that child rather than returning a clean long. */
uint8_t read_keyboard_event_source(const InputEventHooks *h) {
    uint8_t key=0;
    uint32_t result;

    argument(h, KEYBOARD_INPUT_HANDLE);
    result=consume(h, INPUT_KEYBOARD_READ);


    if (!result) ((void)0);
    else {
        uint8_t *descriptor = game_image_ptr(native_game_image.page.c1.vars.keyboard_input_descriptor);
        uint16_t code=(uint16_t)*(GameWord *)(descriptor + 6);
        key=(uint8_t)code;

        *(GameWord *)(descriptor + 6) = 0;

        argument(h, KEYBOARD_RELEASE_HANDLE);

        consume(h, INPUT_KEYBOARD_RELEASE);


    }

    return key;
}

/* C16C56: a latched word bypasses decoding. Empty/filtered input returns
 * positive $00FF, while accepted release bytes are sign extended to a word. */
uint16_t poll_raw_keyboard_event(const InputEventHooks *h) {
    uint16_t result, latch=native_game_image.page.c0.vars.raw_key_latch;


    if (latch) {
        native_game_image.page.c0.vars.raw_key_latch = 0;

        result=native_game_image.page.c1.vars.raw_key_word;

    } else {
        uint8_t raw=(uint8_t)consume(h, INPUT_RAW_SOURCE);

        if (!raw) {
            result=0xff;

        } else {
            uint8_t base=raw&0x7f;


            if ((base&0x70)==0x70) {
                result=0xff;

            } else {

                if (raw&0x80) {

                    base+=0x80;
                }
                result=(uint16_t)(int16_t)(int8_t)base;

            }
        }
    }

    return result;
}

/* C13D34: both button bits consume the mirror only after both readiness
 * gates. Command $77 takes priority; signed values $78..$7F select $79. */
void consume_changed_buttons(const InputEventHooks *h) {
    uint32_t metric=((uint32_t)native_game_image.page.c4.vars.matrix_side_metric);
    uint16_t buttons, flags;
    uint8_t ready, level;

    if (!metric) return;
    ready=native_game_image.page.c4.vars.player_ready;

    if (!ready) return;
    buttons=native_game_image.page.c4.vars.input_state_mirror;

    if ((buttons&3)!=3) return;
    flags=native_game_image.page.c4.vars.button_command_flags;

    if (flags&8) {
        native_game_image.page.c4.vars.function_key_level = 0x77;

    } else {
        level=native_game_image.page.c4.vars.button_command_level;

        if ((int8_t)level>=0x78) {
            native_game_image.page.c4.vars.function_key_level = 0x79;

        }
    }
    native_game_image.page.c4.vars.input_state_mirror = 0;

}
