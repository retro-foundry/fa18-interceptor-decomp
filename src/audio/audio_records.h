#ifndef FA18_AUDIO_AUDIO_RECORDS_H
#define FA18_AUDIO_AUDIO_RECORDS_H

/* Layouts of the sound system's records (offsets named in audio/sound.h). */

#include "game/record.h"

/* A 64-byte voice: a sample, its length, 16.16 period and volume, repeat
 * counts, slides and the voice program that steps it (audio/sound.h names
 * the offsets). */
typedef struct GAME_PACKED Voice {
    uint32_t sample; /* +00 */
    uint32_t length; /* +04 */
    uint32_t period; /* +08 */
    uint32_t volume; /* +0C */
    uint32_t repetitions; /* +10 */
    uint32_t repetitions_reload; /* +14 */
    uint32_t period_slide; /* +18 */
    uint32_t volume_slide; /* +1C */
    uint32_t f20; /* +20 */
    uint8_t unknown_24[8];
    uint32_t delay; /* +2C */
    uint32_t program; /* +30 */
    uint32_t position; /* +34 */
    uint32_t period_ticks; /* +38 */
    uint32_t volume_ticks; /* +3C */
} Voice;
GAME_RECORD_SIZE(Voice, 0x40);
GAME_FIELD_AT(Voice, sample, sample, 0x00);
GAME_FIELD_AT(Voice, length, length, 0x04);
GAME_FIELD_AT(Voice, period, period, 0x08);
GAME_FIELD_AT(Voice, volume, volume, 0x0C);
GAME_FIELD_AT(Voice, repetitions, repetitions, 0x10);
GAME_FIELD_AT(Voice, repetitions_reload, repetitions_reload, 0x14);
GAME_FIELD_AT(Voice, period_slide, period_slide, 0x18);
GAME_FIELD_AT(Voice, volume_slide, volume_slide, 0x1C);
GAME_FIELD_AT(Voice, f20, f20, 0x20);
GAME_FIELD_AT(Voice, delay, delay, 0x2C);
GAME_FIELD_AT(Voice, program, program, 0x30);
GAME_FIELD_AT(Voice, position, position, 0x34);
GAME_FIELD_AT(Voice, period_ticks, period_ticks, 0x38);
GAME_FIELD_AT(Voice, volume_ticks, volume_ticks, 0x3C);
#define Voice_at_sample(b) ((gaddr)(b))
#define Voice_get_sample(b) rd_u32(Voice_at_sample(b))
#define Voice_set_sample(b, ...) wr_u32(Voice_at_sample(b), __VA_ARGS__)
#define Voice_at_length(b) ((gaddr)(b) + 0x04u)
#define Voice_get_length(b) rd_u32(Voice_at_length(b))
#define Voice_set_length(b, ...) wr_u32(Voice_at_length(b), __VA_ARGS__)
#define Voice_at_period(b) ((gaddr)(b) + 0x08u)
#define Voice_get_period(b) rd_u32(Voice_at_period(b))
#define Voice_set_period(b, ...) wr_u32(Voice_at_period(b), __VA_ARGS__)
#define Voice_at_volume(b) ((gaddr)(b) + 0x0Cu)
#define Voice_get_volume(b) rd_u32(Voice_at_volume(b))
#define Voice_set_volume(b, ...) wr_u32(Voice_at_volume(b), __VA_ARGS__)
#define Voice_at_repetitions(b) ((gaddr)(b) + 0x10u)
#define Voice_get_repetitions(b) rd_u32(Voice_at_repetitions(b))
#define Voice_set_repetitions(b, ...) wr_u32(Voice_at_repetitions(b), __VA_ARGS__)
#define Voice_at_repetitions_reload(b) ((gaddr)(b) + 0x14u)
#define Voice_get_repetitions_reload(b) rd_u32(Voice_at_repetitions_reload(b))
#define Voice_set_repetitions_reload(b, ...) wr_u32(Voice_at_repetitions_reload(b), __VA_ARGS__)
#define Voice_at_period_slide(b) ((gaddr)(b) + 0x18u)
#define Voice_get_period_slide(b) rd_u32(Voice_at_period_slide(b))
#define Voice_set_period_slide(b, ...) wr_u32(Voice_at_period_slide(b), __VA_ARGS__)
#define Voice_at_volume_slide(b) ((gaddr)(b) + 0x1Cu)
#define Voice_get_volume_slide(b) rd_u32(Voice_at_volume_slide(b))
#define Voice_set_volume_slide(b, ...) wr_u32(Voice_at_volume_slide(b), __VA_ARGS__)
#define Voice_at_f20(b) ((gaddr)(b) + 0x20u)
#define Voice_get_f20(b) rd_u32(Voice_at_f20(b))
#define Voice_set_f20(b, ...) wr_u32(Voice_at_f20(b), __VA_ARGS__)
#define Voice_at_delay(b) ((gaddr)(b) + 0x2Cu)
#define Voice_get_delay(b) rd_u32(Voice_at_delay(b))
#define Voice_set_delay(b, ...) wr_u32(Voice_at_delay(b), __VA_ARGS__)
#define Voice_at_program(b) ((gaddr)(b) + 0x30u)
#define Voice_get_program(b) rd_u32(Voice_at_program(b))
#define Voice_set_program(b, ...) wr_u32(Voice_at_program(b), __VA_ARGS__)
#define Voice_at_position(b) ((gaddr)(b) + 0x34u)
#define Voice_get_position(b) rd_u32(Voice_at_position(b))
#define Voice_set_position(b, ...) wr_u32(Voice_at_position(b), __VA_ARGS__)
#define Voice_at_period_ticks(b) ((gaddr)(b) + 0x38u)
#define Voice_get_period_ticks(b) rd_u32(Voice_at_period_ticks(b))
#define Voice_set_period_ticks(b, ...) wr_u32(Voice_at_period_ticks(b), __VA_ARGS__)
#define Voice_at_volume_ticks(b) ((gaddr)(b) + 0x3Cu)
#define Voice_get_volume_ticks(b) rd_u32(Voice_at_volume_ticks(b))
#define Voice_set_volume_ticks(b, ...) wr_u32(Voice_at_volume_ticks(b), __VA_ARGS__)

/* The per-channel record VOICE_TABLE points at: the slot holding the
 * channel's voice, and the INTREQ bits that acknowledge its interrupt. */
typedef struct GAME_PACKED ChannelRecord {
    uint32_t f00; /* +00 */
    uint32_t slot; /* +04 */
    uint8_t unknown_08[12];
    uint16_t interrupt; /* +14 */
} ChannelRecord;
GAME_RECORD_SIZE(ChannelRecord, 0x16);
GAME_FIELD_AT(ChannelRecord, f00, f00, 0x00);
GAME_FIELD_AT(ChannelRecord, slot, slot, 0x04);
GAME_FIELD_AT(ChannelRecord, interrupt, interrupt, 0x14);
#define ChannelRecord_at_f00(b) ((gaddr)(b))
#define ChannelRecord_get_f00(b) rd_u32(ChannelRecord_at_f00(b))
#define ChannelRecord_set_f00(b, ...) wr_u32(ChannelRecord_at_f00(b), __VA_ARGS__)
#define ChannelRecord_at_slot(b) ((gaddr)(b) + 0x04u)
#define ChannelRecord_get_slot(b) rd_u32(ChannelRecord_at_slot(b))
#define ChannelRecord_set_slot(b, ...) wr_u32(ChannelRecord_at_slot(b), __VA_ARGS__)
#define ChannelRecord_at_interrupt(b) ((gaddr)(b) + 0x14u)
#define ChannelRecord_get_interrupt(b) rd_u16(ChannelRecord_at_interrupt(b))
#define ChannelRecord_set_interrupt(b, ...) wr_u16(ChannelRecord_at_interrupt(b), __VA_ARGS__)

#endif
