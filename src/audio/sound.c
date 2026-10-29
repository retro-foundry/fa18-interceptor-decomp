/* Sound output levels. */
#include "audio/sound.h"
#include "menu/menu_setup.h"

#include "math/fixed_math.h"

#include "game/globals.h"
#include "game/hardware.h"
#include "audio/audio_records.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#include "audio/mixer.h"
#include "game/game_image.h"
#include "game/stream.h"

#define FIXED_UNIT 0x10000
#define MAX_VOLUME (63 * FIXED_UNIT)
#define FADE_STEP (FIXED_UNIT / 4)

VoiceOutput voice_output_levels(Voice *voice) {
    int16_t period = (int16_t)(voice->period >> 16);
    int16_t volume = (int16_t)((voice->volume >> 16) & 63);
    int16_t master = (int16_t)(native_game_image.master_volume >> 16);

    if (period < PAULA_MIN_PERIOD) period = PAULA_MIN_PERIOD;
    if (volume > master) volume = master;
    VoiceOutput output = {period, volume};
    return output;
}

VoiceSample request_voice_sample(unsigned channel) {
    ChannelRecord *record = ((ChannelRecord *)native_game_image.voice_table[channel]);
    uint8_t **slot = record->slot;
    Voice *voice = (Voice *)*slot;
    VoiceSample sample = {0, 0, {PAULA_MIN_PERIOD, 0}, 0};
    if (!voice) return sample;
    /* ASR.L followed by a word write drops the shared-allocation flag and
     * any odd trailing byte. A zero length word denotes 65536 words. */
    uint16_t words = (uint16_t)(voice->length >> 1);
    sample.bytes = words ? 2u * words : 131072u;
    sample.samples = (const int8_t *)native_storage_range(native_address(voice->sample & ~1u), sample.bytes);
    sample.output = voice_output_levels(voice);
    sample.active = 1;
    uint32_t repetitions = voice->repetitions;
    if (repetitions != 0xffffffffu) {
        repetitions -= 1;
        voice->repetitions = repetitions;
        if (repetitions & 0x80000000u) {
            *slot = voice->next_voice;
            voice->repetitions = voice->repetitions_reload;
        }
    }
    return sample;
}

void fade_master_volume(void) {
    int32_t target, level;

    if (!native_game_image.volume_fading) return;
    target = ((int32_t)native_game_image.master_volume_target);
    level = ((int32_t)native_game_image.master_volume);
    if (level == target) return;
    if (level > target) {
        level -= FADE_STEP;
        if (level < 0) level = 0;
    } else {
        level += FADE_STEP;
        if (level > MAX_VOLUME) level = MAX_VOLUME;
    }
    native_game_image.master_volume = level;
}

void clear_voice_interrupt(int channel) {
    native_audio_request_channel(channel);
}


void step_voice_program(Voice *voice, uint8_t **slot, int channel) {
    const uint8_t *program;
    const uint8_t *pc;

    if (voice->delay == 0) return;
    voice->delay = voice->delay - 1;
    if (voice->delay != 0) return;

    program = (const uint8_t *)game_ptr_checked(voice->program);   /* program streams hold original addresses in their operands */
    pc = program + voice->position;
    for (;;) {
        const VoiceStep *step = (const VoiceStep *)pc;
        int32_t field = (int32_t)step->field;
        uint32_t value = step->value;
        pc += 8;
        if (field < VOICE_DELAY) {
            (*(GameLong *)((uint8_t *)&((Voice *)(voice))->sample + ((int32_t)field)) = (value));
            continue;
        }
        if (field == VOICE_DELAY) {
            voice->delay = value;
            voice->position = pc - program;
            if (value == 0) {
                *slot = 0;
                clear_voice_interrupt(channel);
            }
            return;
        }
        {
            uint32_t *counter = (uint32_t *)((uint8_t *)voice + VOICE_LOOP_COUNTERS + (int32_t)(int16_t)(field - 0x40));
            if (*counter != 0) {
                *counter = *counter - 1;
                if (*counter == 0) continue;
            }
            pc = program + value;
        }
    }
}

void free_voice(int channel) {
    native_game_image.voice_slots[channel] = 0;
    clear_voice_interrupt(channel);
}

void stop_channel_2(void) { free_voice(2); }

void play_sound(int sound, int channel, int32_t volume) {
    uint8_t *const entry = native_game_image.sound_voices[sound];
    if (!entry) return;
    free_voice(channel);
    ((Voice *)entry)->volume = (uint32_t)volume << 16;
    native_game_image.voice_slots[channel] = entry;
    clear_voice_interrupt(channel);
}

static void menu_sound_child(void *context,enum MenuSetupCall call,uint32_t value) {
    (void)context;
    switch(call) {
    case MENU_SOUND_FREE_BEFORE: case MENU_SOUND_FREE_OTHER: free_all_voices(); break;
    case MENU_SOUND_FIXED_FIRST: play_sound(13,0,(int32_t)value); break;
    case MENU_SOUND_FIXED_SECOND: play_sound(14,1,(int32_t)value); break;
    case MENU_SOUND_ARGUMENT_FIRST: play_sound(35,0,(int32_t)value); break;
    case MENU_SOUND_ARGUMENT_SECOND: play_sound(36,1,(int32_t)value); break;
    default: break;
    }
}
void start_menu_sound_pair(int32_t volume) {
    static const MenuSetupHooks hooks={.consume=menu_sound_child};
    select_menu_sound_pair((uint32_t)volume,&hooks);
}

void start_sound_6(int32_t period, int32_t ticks) {
    Voice *voice = ((Voice *)native_game_image.sound_voices[6]);
    int32_t remainder;
    if (!(((uint8_t)(native_game_image.command_gear_gate>>8)) & 1)) {
        native_game_image.fire_state = 0xFA;
        native_game_image.fire_alert_countdown = 2;
        return;
    }
    if (!voice) return;
    free_voice(2);
    native_game_image.sound_programs[12].value = (uint32_t)period << 16;
    native_game_image.sound_programs[13].value = long_divide((int32_t)(0u - ((uint32_t)period << 16)), ticks, &remainder);
    native_game_image.sound_programs[14].value = ticks;
    voice->position = 0;
    voice->period = (uint32_t)(random_bits(11) * 4 + 0x231E) << 16;
    voice->delay = 1;
    play_sound(6, 2, 0);
}

void start_sound_12(int32_t period) {
    Voice *voice = ((Voice *)native_game_image.sound_voices[12]);
    int32_t remainder;
    if (!(((uint8_t)(native_game_image.command_gear_gate>>8)) & 2) || !voice) return;
    free_voice(2);
    native_game_image.sound_programs[26].value = (uint32_t)period << 16;
    native_game_image.sound_programs[27].value = long_divide((int32_t)(0u - ((uint32_t)(period - 1) << 16)), 60, &remainder);
    voice->position = 0;
    voice->period = (uint32_t)(random_bits(3) + 0x8C) << 16;
    voice->delay = 1;
    play_sound(12, 2, 0);
}

void dispatch_event_sound(int16_t period, int16_t volume) {
    if (((uint8_t)(native_game_image.command_gear_gate>>8)) & 2) {
        start_sound_12(volume);
        native_game_image.fire_alert_countdown = 0;
    } else {
        play_engine((int32_t)period + 22, volume);
    }
}

void play_alert_tone(int32_t volume) {
    Voice *voice;
    if (!(((uint8_t)native_game_image.command_gear_gate) & 0x04)) return;
    if (native_game_image.script_record != ((uint16_t)native_game_image.view_record)) return;
    voice = ((Voice *)native_game_image.sound_voices[SOUND_ALERT]);
    if (!voice) return;
    voice->period = 0x1360000u; /* period 310 */
    voice->period_slide = 0xFFFE0000u;        /* pitch slide -2 per tick */
    voice->repetitions = 1;
    play_sound(SOUND_ALERT, 2, volume);
}

static Voice *sound_voice(int sound) {
    return (Voice *)native_game_image.sound_voices[sound];
}

void play_engine(int32_t period, int32_t volume) {
    Voice *low;
    Voice *high;
    if (!(((uint8_t)native_game_image.command_gear_gate) & 0x02) || !sound_voice(SOUND_ENGINE_HIGH)) return;
    low = sound_voice(SOUND_ENGINE_LOW);
    high = sound_voice(SOUND_ENGINE_HIGH);
    high->volume_slide = 0;
    low->volume_slide = 0;
    high->period_slide = 0;
    low->period_slide = 0;
    low->period = (uint32_t)period << 16;
    high->period = (uint32_t)(period + 2) << 16;
    play_sound(SOUND_ENGINE_LOW, 0, volume);
    play_sound(SOUND_ENGINE_HIGH, 1, volume);
}

void slide_engine(int32_t period, int32_t volume, int32_t ticks) {
    Voice *high;
    Voice *low;
    int32_t remainder, step;
    if (!(((uint8_t)native_game_image.command_gear_gate) & 0x02) || !native_game_image.voice_slots[1]) return;
    high = ((Voice *)native_game_image.voice_slots[1]);
    low = ((Voice *)native_game_image.voice_slots[0]);
    step = long_divide((int32_t)((uint32_t)period << 16) - ((int32_t)low->period), ticks, &remainder);
    high->period_slide = step;
    low->period_slide = step;
    high->period_ticks = ticks;
    low->period_ticks = ticks;
    step = long_divide((int32_t)((uint32_t)volume << 16) - ((int32_t)low->volume), ticks, &remainder);
    high->volume_slide = step;
    low->volume_slide = step;
    high->volume_ticks = ticks;
    low->volume_ticks = ticks;
}

void play_noise(int32_t volume) {
    if (!(((uint8_t)native_game_image.command_gear_gate) & 0x10)) {
        free_voice(0);
        free_voice(1);
        return;
    }
    if (!sound_voice(SOUND_NOISE_HIGH)) return;
    *(GameLong *)((uint8_t *)sound_voice(SOUND_NOISE_LOW) + 8) = (uint32_t)((uint32_t)(random_bits(6) + 0x168) << 16);
    *(GameLong *)((uint8_t *)sound_voice(SOUND_NOISE_HIGH) + 8) = (uint32_t)((uint32_t)(random_bits(6) + 0x168) << 16);
    play_sound(SOUND_NOISE_LOW, 0, volume);
    play_sound(SOUND_NOISE_HIGH, 1, volume);
}

void play_programmed_sound(const int32_t a[9]) {
    Voice *voice = sound_voice(SOUND_PROGRAMMED);
    if (!voice) return;
    free_voice(3);
    native_game_image.sound_programs[0].value = a[7];
    native_game_image.sound_programs[1].value = a[6];
    native_game_image.sound_programs[2].value = (uint32_t)a[0] << 16;
    native_game_image.sound_programs[3].value = (uint32_t)a[1] << 16;
    native_game_image.sound_programs[4].value = a[2];
    native_game_image.sound_programs[5].value = (uint32_t)a[3] << 16;
    native_game_image.sound_programs[6].value = (uint32_t)a[4] << 16;
    native_game_image.sound_programs[7].value = a[5];
    native_game_image.sound_programs[9].value = a[8];
    voice = sound_voice(SOUND_PROGRAMMED);
    voice->position = 0;
    voice->delay = 1;
    play_sound(SOUND_PROGRAMMED, 3, 0);
}

void play_scripted_sound(int32_t volume) {
    Voice *voice;
    if (!(((uint8_t)native_game_image.command_gear_gate) & 0x40)) return;
    if (native_game_image.script_record != ((uint16_t)native_game_image.view_record)) return;
    if (!sound_voice(SOUND_SCRIPTED)) return;
    free_voice(2);
    voice = sound_voice(SOUND_SCRIPTED);
    voice->delay = 0;
    /* Match the native program pointers installed by the other sound
     * owners. A numeric $C50C00 can overlap the host image under ASLR. */
    voice->program = (uint32_t)(uintptr_t)&native_game_image.sound_programs[17];
    voice->position = 0;
    voice->delay = 1;
    play_sound(SOUND_SCRIPTED, 2, volume);
}

void play_main_engine(int32_t period, int32_t volume) {
    Voice *low;
    Voice *high;
    if (!(((uint8_t)native_game_image.command_gear_gate) & 0x01)) {
        play_engine(period, volume >> 2);
        return;
    }
    if (!sound_voice(1)) return;
    high = sound_voice(1);
    low = sound_voice(0);
    high->volume_slide = 0;
    low->volume_slide = 0;
    high->period_slide = 0;
    low->period_slide = 0;
    low->period = (uint32_t)period << 16;
    high->period = (uint32_t)(period + 2) << 16;
    play_sound(0, 0, volume);
    play_sound(1, 1, volume);
}

void slide_main_engine(int32_t period, int32_t volume, int32_t ticks) {
    slide_engine(period, (((uint8_t)native_game_image.command_gear_gate) & 0x01) ? volume : volume >> 2, ticks);
}

void play_tone(int32_t kind, int32_t pitch) {
    int32_t args[9] = {0x12C, 0, 1, 0x12C, 0, 1, 1, 0, 0};
    if ((int8_t)native_game_image.tone_mute > 0) return;
    args[1] = pitch;
    args[4] = pitch;
    args[7] = kind;
    args[8] = kind;
    play_programmed_sound(args);
}

void play_tone_2(void) {
    play_tone(2, 2);
}

void play_context_tone_4(int16_t kind) {
    int32_t args[9] = {0x12C, 4, 1, 0x12C, 4, 1, 1, kind, kind};
    if (!native_game_image.context_select) play_programmed_sound(args);
}

void play_status_tone(void) {
    play_tone(2, native_game_image.volume_fading ? 2 : 4);
}

void play_status_tone_outside_context(void) {
    if (!native_game_image.context_select) play_status_tone();
}

/* Add a slide to its value (each tick). */
static void apply_slide(uint8_t *voice, int value, int slide) {
    *(GameLong *)(voice + value) += *(GameLong *)(voice + slide);
}

void advance_voice_channels(VoiceOutputSink publish, void *context) {
    int channel;
    for (channel = 0; channel < 4; channel++) {
        ChannelRecord *record = ((ChannelRecord *)native_game_image.voice_table[channel]);
        uint8_t **slot = record->slot;
        Voice *voice = (Voice *)*slot;
        if (!voice) continue;
        step_voice_program(voice, slot, channel);
        publish(context, record->registers, voice_output_levels(voice));
        apply_slide((uint8_t *)voice, VOICE_PERIOD, VOICE_PERIOD_SLIDE);
        apply_slide((uint8_t *)voice, VOICE_VOLUME, VOICE_VOLUME_SLIDE);
        if (voice->period_ticks) {
            voice->period_ticks = voice->period_ticks - 1;
            if (!voice->period_ticks) voice->period_slide = 0;
        }
        if (voice->volume_ticks) {
            voice->volume_ticks = voice->volume_ticks - 1;
            if (!voice->volume_ticks) voice->volume_slide = 0;
        }
    }
}

void free_all_voices(void) {
    int channel;
    for (channel = 0; channel < 4; channel++) free_voice(channel);
}

void sound_chosen_record_alert(int32_t volume) {
    Voice *voice = ((Voice *)native_game_image.sound_voices[5]);
    if (!(((uint8_t)native_game_image.command_gear_gate) & 4) || native_game_image.script_record != ((uint16_t)native_game_image.view_record) || !voice) return;
    voice->period = 0x1360000;
    voice->period_slide = 0xFFFE0000u;
    voice->repetitions = 1;
    play_sound(5, 2, volume);
}
