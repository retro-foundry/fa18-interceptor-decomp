#ifndef FA18_AUDIO_AUDIO_RECORDS_H
#define FA18_AUDIO_AUDIO_RECORDS_H

/* Layouts of the sound system's records (offsets named in audio/sound.h). */

#include "game/record.h"

/* A 64-byte voice: a sample, its length, 16.16 period and volume, repeat
 * counts, slides and the voice program that steps it (audio/sound.h names
 * the offsets). */
GAME_PACK_BEGIN
typedef struct GAME_PACKED Voice {
    uint32_t sample; /* +00 */
    uint32_t length; /* +04 */
    uint32_t period; /* +08 */
    uint32_t volume; /* +0C */
    uint32_t repetitions; /* +10 */
    uint32_t repetitions_reload; /* +14 */
    uint32_t period_slide; /* +18 */
    uint32_t volume_slide; /* +1C */
    uint8_t *next_voice; /* +20 */
    uint32_t loop_counters[2]; /* +24: the program's loop counters (VOICE_LOOP_COUNTERS) */
    uint32_t delay; /* +2C */
    uint32_t program; /* +30: native pointer, stored in a 32-bit cell */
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
GAME_FIELD_AT(Voice, next_voice, next_voice, 0x20);
GAME_FIELD_AT(Voice, delay, delay, 0x2C);
GAME_FIELD_AT(Voice, program, program, 0x30);
GAME_FIELD_AT(Voice, position, position, 0x34);
GAME_FIELD_AT(Voice, period_ticks, period_ticks, 0x38);
GAME_FIELD_AT(Voice, volume_ticks, volume_ticks, 0x3C);

/* The per-channel record VOICE_TABLE points at: the slot holding the
 * channel's voice, and the INTREQ bits that acknowledge its interrupt. */
/* One step of a voice program: a field offset (or the delay/loop command) and its operand. */
typedef struct GAME_PACKED VoiceStep { uint32_t field, value; } VoiceStep;

typedef struct GAME_PACKED ChannelRecord {
    uint32_t registers; /* +00: the Paula channel's register block address (a code-side id) */
    uint8_t **slot; /* +04: the VOICE_SLOTS entry of the channel */
    uint8_t *interrupt_node; /* +08: the exec Interrupt structure installed for the channel (SetIntVector) */
    uint32_t interrupt_number; /* +0C: the exec interrupt number (7 to 10, the AUD0 to AUD3 bits) */
    uint16_t dma_on; /* +10: the DMACON word that starts the channel (SET, DMAEN and its AUD bit) */
    uint16_t dma_off; /* +12: the DMACON word that stops it (its AUD bit) */
    uint16_t interrupt_set; /* +14: the INTENA/INTREQ word with SET and the channel's bit */
    uint16_t interrupt_bit; /* +16: the channel's interrupt bit alone */
    uint32_t saved_interrupt; /* +18: the previous vector SetIntVector returned, put back when the channel stops */
} ChannelRecord;
GAME_RECORD_SIZE(ChannelRecord, 0x1C);
GAME_FIELD_AT(ChannelRecord, registers, registers, 0x00);
GAME_FIELD_AT(ChannelRecord, slot, slot, 0x04);
GAME_FIELD_AT(ChannelRecord, interrupt_set, interrupt_set, 0x14);

GAME_PACK_END
#endif
