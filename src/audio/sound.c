/* Sound output levels. */
#include "audio/sound.h"
#include "menu/menu_setup.h"

#include "math/fixed_math.h"

#include "game/globals.h"
#include "game/hardware.h"
#include "audio/audio_records.h"
#include "game/shapes.h"
#include "game/game_vars.h"
#ifdef FA18_NATIVE
#include "audio/mixer.h"
#include "game/game_image.h"
#endif

#define FIXED_UNIT 0x10000
#define MAX_VOLUME (63 * FIXED_UNIT)
#define FADE_STEP (FIXED_UNIT / 4)

VoiceOutput voice_output_levels(gaddr voice) {
    int16_t period = (int16_t)(GAME_REF(Voice, voice)->period >> 16);
    int16_t volume = (int16_t)((GAME_REF(Voice, voice)->volume >> 16) & 63);
    int16_t master = native_game_image.page.c4.vars.uFF26.master_volume_word;

    if (period < PAULA_MIN_PERIOD) period = PAULA_MIN_PERIOD;
    if (volume > master) volume = master;
    VoiceOutput output = {period, volume};
    return output;
}

static void publish_voice_registers(void *context, gaddr channel, VoiceOutput output) {
    (void)context;
    GAME_REF(Shape_w6_w8, channel)->w6 = output.period;
    GAME_REF(Shape_w6_w8, channel)->w8 = output.volume;
}

void set_voice_output(gaddr channel, gaddr voice) {
    publish_voice_registers(NULL, channel, voice_output_levels(voice));
}

VoiceSample request_voice_sample(unsigned channel) {
    gaddr record = rd_u32(GAME_ADDR(Vars_C4, Vars_C4_base, voice_table) + 4 * channel);
    gaddr slot = GAME_REF(ChannelRecord, record)->slot, voice = GAME_REF(Shape_l0, slot)->l0;
    VoiceSample sample = {0, 0, {PAULA_MIN_PERIOD, 0}, 0};
    if (!voice) return sample;
    sample.samples = GAME_REF(Voice, voice)->sample;
    /* ASR.L followed by a word write drops the shared-allocation flag and
     * any odd trailing byte. A zero length word denotes 65536 words. */
    uint16_t words = (uint16_t)(GAME_REF(Voice, voice)->length >> 1);
    sample.bytes = words ? 2u * words : 131072u;
    sample.output = voice_output_levels(voice);
    sample.active = 1;
    uint32_t repetitions = GAME_REF(Voice, voice)->repetitions;
    if (repetitions != 0xffffffffu) {
        repetitions -= 1;
        GAME_REF(Voice, voice)->repetitions = repetitions;
        if (repetitions & 0x80000000u) {
            GAME_REF(Shape_l0, slot)->l0 = GAME_REF(Voice, voice)->f20;
            GAME_REF(Voice, voice)->repetitions = GAME_REF(Voice, voice)->repetitions_reload;
        }
    }
    return sample;
}

void fade_master_volume(void) {
    int32_t target, level;

    if (!native_game_image.page.c4.vars.volume_fading) return;
    target = ((int32_t)native_game_image.page.c4.vars.master_volume_target);
    level = ((int32_t)native_game_image.page.c4.vars.uFF26.master_volume);
    if (level == target) return;
    if (level > target) {
        level -= FADE_STEP;
        if (level < 0) level = 0;
    } else {
        level += FADE_STEP;
        if (level > MAX_VOLUME) level = MAX_VOLUME;
    }
    native_game_image.page.c4.vars.uFF26.master_volume = level;
}

void clear_voice_interrupt(int channel) {
#ifdef FA18_NATIVE
    native_audio_request_channel(channel);
#else
    gaddr voice = rd_u32(GAME_ADDR(Vars_C4, Vars_C4_base, voice_table) + (gaddr)(int32_t)(int16_t)(channel * 4));
    custom_write(INTREQ, GAME_REF(ChannelRecord, voice)->interrupt);
#endif
}

void step_voice_program(gaddr voice, gaddr slot, int channel) {
    gaddr program, pc;

    if (GAME_REF(Voice, voice)->delay == 0) return;
    GAME_REF(Voice, voice)->delay = GAME_REF(Voice, voice)->delay - 1;
    if (GAME_REF(Voice, voice)->delay != 0) return;

    program = GAME_REF(Voice, voice)->program;
    pc = program + GAME_REF(Voice, voice)->position;
    for (;;) {
        int32_t field = ((int32_t)GAME_REF(Shape_l0_l4, pc)->l0);
        uint32_t value = GAME_REF(Shape_l0_l4, pc)->l4;
        pc += 8;
        if (field < VOICE_DELAY) {
            wr_u32(GAME_ADDR(Voice, voice, sample) + (gaddr)field, value);
            continue;
        }
        if (field == VOICE_DELAY) {
            GAME_REF(Voice, voice)->delay = value;
            GAME_REF(Voice, voice)->position = pc - program;
            if (value == 0) {
                GAME_REF(Shape_l0, slot)->l0 = 0;
                clear_voice_interrupt(channel);
            }
            return;
        }
        {
            gaddr counter = voice + VOICE_LOOP_COUNTERS + (gaddr)(int32_t)(int16_t)(field - 0x40);
            if (GAME_REF(Shape_l0, counter)->l0 != 0) {
                GAME_REF(Shape_l0, counter)->l0 = GAME_REF(Shape_l0, counter)->l0 - 1;
                if (GAME_REF(Shape_l0, counter)->l0 == 0) continue;
            }
            pc = program + value;
        }
    }
}

void free_voice(int channel) {
    wr_u32(GAME_ADDR(Vars_C4, Vars_C4_base, voice_slots) + (gaddr)(channel * 4), 0);
    clear_voice_interrupt(channel);
}

void stop_channel_2(void) { free_voice(2); }

void play_sound(int sound, int channel, int32_t volume) {
    gaddr entry = SOUND_VOICES + (gaddr)(sound * 4);
    if (!GAME_REF(Shape_l0, entry)->l0) return;
    free_voice(channel);
    GAME_REF(Shape_lC, GAME_REF(Shape_l0, entry)->l0)->lC = (uint32_t)volume << 16;
    wr_u32(GAME_ADDR(Vars_C4, Vars_C4_base, voice_slots) + (gaddr)(channel * 4), GAME_REF(Shape_l0, entry)->l0);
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
    static const MenuSetupHooks hooks={menu_sound_child,NULL,NULL};
    select_menu_sound_pair((uint32_t)volume,&hooks);
}

void start_sound_6(int32_t period, int32_t ticks) {
    gaddr voice = native_game_image.page.c0.vars.alert_voice_04;
    int32_t remainder;
    if (!(native_game_image.page.c4.vars.u5B58.s5B58.command_gear_gate_02 & 1)) {
        native_game_image.page.c4.vars.fire_state = 0xFA;
        native_game_image.page.c4.vars.fire_alert_countdown = 2;
        return;
    }
    if (!voice) return;
    free_voice(2);
    native_game_image.page.c5.vars.program_4_values_60 = (uint32_t)period << 16;
    native_game_image.page.c5.vars.program_4_values_68 = long_divide((int32_t)(0u - ((uint32_t)period << 16)), ticks, &remainder);
    native_game_image.page.c5.vars.program_4_values_70 = ticks;
    GAME_REF(Voice, voice)->position = 0;
    GAME_REF(Voice, voice)->period = (uint32_t)(random_bits(11) * 4 + 0x231E) << 16;
    GAME_REF(Voice, voice)->delay = 1;
    play_sound(6, 2, 0);
}

void start_sound_12(int32_t period) {
    gaddr voice = native_game_image.page.c0.vars.alert_voice_1c;
    int32_t remainder;
    if (!(native_game_image.page.c4.vars.u5B58.s5B58.command_gear_gate_02 & 2) || !voice) return;
    free_voice(2);
    native_game_image.page.c5.vars.scripted_sound_program_4c = (uint32_t)period << 16;
    native_game_image.page.c5.vars.scripted_sound_program_54 = long_divide((int32_t)(0u - ((uint32_t)(period - 1) << 16)), 60, &remainder);
    GAME_REF(Voice, voice)->position = 0;
    GAME_REF(Voice, voice)->period = (uint32_t)(random_bits(3) + 0x8C) << 16;
    GAME_REF(Voice, voice)->delay = 1;
    play_sound(12, 2, 0);
}

void dispatch_event_sound(int16_t period, int16_t volume) {
    if (native_game_image.page.c4.vars.u5B58.s5B58.command_gear_gate_02 & 2) {
        start_sound_12(volume);
        native_game_image.page.c4.vars.fire_alert_countdown = 0;
    } else {
        play_engine((int32_t)period + 22, volume);
    }
}

void play_alert_tone(int32_t volume) {
    gaddr voice;
    if (!(native_game_image.page.c4.vars.u5B58.s5B58.sound_flags & 0x04)) return;
    if (native_game_image.page.c4.vars.script_record != ((uint16_t)native_game_image.page.c4.vars.view_record)) return;
    voice = rd_u32(GAME_ADDR(Vars_C0, Vars_C0_base, sound_voices) + 4 * SOUND_ALERT);
    if (!voice) return;
    GAME_REF(Voice, voice)->period = 0x1360000u; /* period 310 */
    GAME_REF(Voice, voice)->period_slide = 0xFFFE0000u;        /* pitch slide -2 per tick */
    GAME_REF(Voice, voice)->repetitions = 1;
    play_sound(SOUND_ALERT, 2, volume);
}

static gaddr sound_voice(int sound) {
    return rd_u32(GAME_ADDR(Vars_C0, Vars_C0_base, sound_voices) + (gaddr)(4 * sound));
}

void play_engine(int32_t period, int32_t volume) {
    gaddr low, high;
    if (!(native_game_image.page.c4.vars.u5B58.s5B58.sound_flags & 0x02) || !sound_voice(SOUND_ENGINE_HIGH)) return;
    low = sound_voice(SOUND_ENGINE_LOW);
    high = sound_voice(SOUND_ENGINE_HIGH);
    GAME_REF(Voice, high)->volume_slide = 0;
    GAME_REF(Voice, low)->volume_slide = 0;
    GAME_REF(Voice, high)->period_slide = 0;
    GAME_REF(Voice, low)->period_slide = 0;
    GAME_REF(Voice, low)->period = (uint32_t)period << 16;
    GAME_REF(Voice, high)->period = (uint32_t)(period + 2) << 16;
    play_sound(SOUND_ENGINE_LOW, 0, volume);
    play_sound(SOUND_ENGINE_HIGH, 1, volume);
}

void slide_engine(int32_t period, int32_t volume, int32_t ticks) {
    gaddr high, low;
    int32_t remainder, step;
    if (!(native_game_image.page.c4.vars.u5B58.s5B58.sound_flags & 0x02) || !native_game_image.page.c4.vars.voice_slots_04) return;
    high = native_game_image.page.c4.vars.voice_slots_04;
    low = native_game_image.page.c4.vars.voice_slots;
    step = long_divide((int32_t)((uint32_t)period << 16) - ((int32_t)GAME_REF(Voice, low)->period), ticks, &remainder);
    GAME_REF(Voice, high)->period_slide = step;
    GAME_REF(Voice, low)->period_slide = step;
    GAME_REF(Voice, high)->period_ticks = ticks;
    GAME_REF(Voice, low)->period_ticks = ticks;
    step = long_divide((int32_t)((uint32_t)volume << 16) - ((int32_t)GAME_REF(Voice, low)->volume), ticks, &remainder);
    GAME_REF(Voice, high)->volume_slide = step;
    GAME_REF(Voice, low)->volume_slide = step;
    GAME_REF(Voice, high)->volume_ticks = ticks;
    GAME_REF(Voice, low)->volume_ticks = ticks;
}

void play_noise(int32_t volume) {
    if (!(native_game_image.page.c4.vars.u5B58.s5B58.sound_flags & 0x10)) {
        free_voice(0);
        free_voice(1);
        return;
    }
    if (!sound_voice(SOUND_NOISE_HIGH)) return;
    GAME_REF(Shape_l8, sound_voice(SOUND_NOISE_LOW))->l8 = (uint32_t)(random_bits(6) + 0x168) << 16;
    GAME_REF(Shape_l8, sound_voice(SOUND_NOISE_HIGH))->l8 = (uint32_t)(random_bits(6) + 0x168) << 16;
    play_sound(SOUND_NOISE_LOW, 0, volume);
    play_sound(SOUND_NOISE_HIGH, 1, volume);
}

void play_programmed_sound(const int32_t a[9]) {
    gaddr voice = sound_voice(SOUND_PROGRAMMED);
    if (!voice) return;
    free_voice(3);
    native_game_image.page.c5.vars.program_4_values = a[7];
    native_game_image.page.c5.vars.program_4_values_08 = a[6];
    native_game_image.page.c5.vars.program_4_values_10 = (uint32_t)a[0] << 16;
    native_game_image.page.c5.vars.program_4_values_18 = (uint32_t)a[1] << 16;
    native_game_image.page.c5.vars.program_4_values_20 = a[2];
    native_game_image.page.c5.vars.program_4_values_28 = (uint32_t)a[3] << 16;
    native_game_image.page.c5.vars.program_4_values_30 = (uint32_t)a[4] << 16;
    native_game_image.page.c5.vars.program_4_values_38 = a[5];
    native_game_image.page.c5.vars.program_4_values_48 = a[8];
    voice = sound_voice(SOUND_PROGRAMMED);
    GAME_REF(Voice, voice)->position = 0;
    GAME_REF(Voice, voice)->delay = 1;
    play_sound(SOUND_PROGRAMMED, 3, 0);
}

void play_scripted_sound(int32_t volume) {
    gaddr voice;
    if (!(native_game_image.page.c4.vars.u5B58.s5B58.sound_flags & 0x40)) return;
    if (native_game_image.page.c4.vars.script_record != ((uint16_t)native_game_image.page.c4.vars.view_record)) return;
    if (!sound_voice(SOUND_SCRIPTED)) return;
    free_voice(2);
    voice = sound_voice(SOUND_SCRIPTED);
    GAME_REF(Voice, voice)->delay = 0;
    GAME_REF(Voice, voice)->program = SCRIPTED_SOUND_PROGRAM;
    GAME_REF(Voice, voice)->position = 0;
    GAME_REF(Voice, voice)->delay = 1;
    play_sound(SOUND_SCRIPTED, 2, volume);
}

void play_main_engine(int32_t period, int32_t volume) {
    gaddr low, high;
    if (!(native_game_image.page.c4.vars.u5B58.s5B58.sound_flags & 0x01)) {
        play_engine(period, volume >> 2);
        return;
    }
    if (!sound_voice(1)) return;
    high = sound_voice(1);
    low = sound_voice(0);
    GAME_REF(Voice, high)->volume_slide = 0;
    GAME_REF(Voice, low)->volume_slide = 0;
    GAME_REF(Voice, high)->period_slide = 0;
    GAME_REF(Voice, low)->period_slide = 0;
    GAME_REF(Voice, low)->period = (uint32_t)period << 16;
    GAME_REF(Voice, high)->period = (uint32_t)(period + 2) << 16;
    play_sound(0, 0, volume);
    play_sound(1, 1, volume);
}

void slide_main_engine(int32_t period, int32_t volume, int32_t ticks) {
    slide_engine(period, (native_game_image.page.c4.vars.u5B58.s5B58.sound_flags & 0x01) ? volume : volume >> 2, ticks);
}

void play_tone(int32_t kind, int32_t pitch) {
    int32_t args[9] = {0x12C, 0, 1, 0x12C, 0, 1, 1, 0, 0};
    if ((int8_t)native_game_image.page.c4.vars.tone_mute > 0) return;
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
    if (!native_game_image.page.c4.vars.context_select) play_programmed_sound(args);
}

void play_status_tone(void) {
    play_tone(2, native_game_image.page.c4.vars.volume_fading ? 2 : 4);
}

void play_status_tone_outside_context(void) {
    if (!native_game_image.page.c4.vars.context_select) play_status_tone();
}

/* Add a slide to its value (each tick). */
static void apply_slide(gaddr voice, int value, int slide) {
    wr_u32(GAME_ADDR(Shape_l0, voice, l0) + (gaddr)value, rd_u32(GAME_ADDR(Shape_l0, voice, l0) + (gaddr)value) + rd_u32(GAME_ADDR(Shape_l0, voice, l0) + (gaddr)slide));
}

void advance_voice_channels(VoiceOutputSink publish, void *context) {
    int channel;
    for (channel = 0; channel < 4; channel++) {
        gaddr record = rd_u32(GAME_ADDR(Vars_C4, Vars_C4_base, voice_table) + (gaddr)(4 * channel));
        gaddr slot = GAME_REF(ChannelRecord, record)->slot;
        gaddr voice = GAME_REF(Shape_l0, slot)->l0;
        if (!voice) continue;
        step_voice_program(voice, slot, channel);
        publish(context, GAME_REF(ChannelRecord, record)->f00, voice_output_levels(voice));
        apply_slide(voice, VOICE_PERIOD, VOICE_PERIOD_SLIDE);
        apply_slide(voice, VOICE_VOLUME, VOICE_VOLUME_SLIDE);
        if (GAME_REF(Voice, voice)->period_ticks) {
            GAME_REF(Voice, voice)->period_ticks = GAME_REF(Voice, voice)->period_ticks - 1;
            if (!GAME_REF(Voice, voice)->period_ticks) GAME_REF(Voice, voice)->period_slide = 0;
        }
        if (GAME_REF(Voice, voice)->volume_ticks) {
            GAME_REF(Voice, voice)->volume_ticks = GAME_REF(Voice, voice)->volume_ticks - 1;
            if (!GAME_REF(Voice, voice)->volume_ticks) GAME_REF(Voice, voice)->volume_slide = 0;
        }
    }
}

void update_voices(void) {
    advance_voice_channels(publish_voice_registers, NULL);
}

void free_all_voices(void) {
    int channel;
    for (channel = 0; channel < 4; channel++) free_voice(channel);
}

void sound_chosen_record_alert(int32_t volume) {
    gaddr voice = native_game_image.page.c0.vars.alert_voice;
    if (!(native_game_image.page.c4.vars.u5B58.s5B58.sound_flags & 4) || native_game_image.page.c4.vars.script_record != ((uint16_t)native_game_image.page.c4.vars.view_record) || !voice) return;
    GAME_REF(Voice, voice)->period = 0x1360000;
    GAME_REF(Voice, voice)->period_slide = 0xFFFE0000u;
    GAME_REF(Voice, voice)->repetitions = 1;
    play_sound(5, 2, volume);
}
