/* Source C17510/C1756A. Loading/descriptor services are explicit boundaries;
 * repetition counts, links and availability bits remain original game logic. */
#include "audio/sound_resources.h"
#include "game/globals.h"
#include "math/fixed_math.h"
#include "audio/audio_records.h"
#include "game/game_vars.h"
#include "game/game_image.h"
static Voice *voice(unsigned slot) { return GAME_PTR(Voice, native_game_image.page.c0.vars.sound_voices[slot]); }
void load_intro_sound_resources(const SoundResourceHooks *h) {
    if(!h->load(h->context,"text/text201",35) || !h->duplicate(h->context,35,36)) return;
    voice(35)->repetitions = 0xffffffffu;voice(36)->repetitions = 0xffffffffu;
    voice(35)->period = 0xb30000;voice(36)->period = 0xb50000;
    native_game_image.page.c4.vars.u5B58.s5B58.command_gear_gate_02 = native_game_image.page.c4.vars.u5B58.s5B58.command_gear_gate_02|4u;
}
void load_menu_sound_resources(const SoundResourceHooks *h) {
    h->load(h->context,"text/texti0a",13);h->duplicate(h->context,13,14);
    h->load(h->context,"text/texti0b",15);h->duplicate(h->context,15,16);
    h->load(h->context,"text/texti1",17);h->duplicate(h->context,17,18);
    h->load(h->context,"text/texti2",19);h->duplicate(h->context,19,20);
    h->duplicate(h->context,17,21);h->duplicate(h->context,17,22);
    h->duplicate(h->context,19,23);h->duplicate(h->context,19,24);
    h->load(h->context,"text/texti3",25);h->duplicate(h->context,25,26);
    h->load(h->context,"text/texti4",27);h->duplicate(h->context,27,28);
    h->duplicate(h->context,25,29);h->duplicate(h->context,25,30);
    h->duplicate(h->context,27,31);h->duplicate(h->context,27,32);
    h->load(h->context,"text/texti5",33);h->duplicate(h->context,33,34);
    for(unsigned slot=13;slot<35;++slot) if(!voice(slot)) {
        for(unsigned release=13;release<35;++release) h->release(h->context,release);
        return;
    }
    for(unsigned slot=13;slot<35;++slot) {
        voice(slot)->repetitions = 0;voice(slot)->repetitions_reload = 0;
        voice(slot)->f20 = GAME_ADDR_OF(voice(slot+2));
    }
    voice(13)->repetitions = 13;voice(14)->repetitions = 13;
    voice(15)->repetitions = 1;voice(16)->repetitions = 1;
    static const unsigned repeated[]={17,18,21,22,25,26,29,30};
    for(unsigned i=0;i<sizeof repeated/sizeof *repeated;++i) {
        voice(repeated[i])->repetitions = 2;voice(repeated[i])->repetitions_reload = 2;
    }
    voice(33)->repetitions = 3;voice(33)->repetitions_reload = 3;
    voice(34)->repetitions = 3;voice(34)->repetitions_reload = 3;
    voice(33)->f20 = GAME_ADDR_OF(voice(17));voice(34)->f20 = GAME_ADDR_OF(voice(18));
    native_game_image.page.c4.vars.u5B58.s5B58.sound_flags = native_game_image.page.c4.vars.u5B58.s5B58.sound_flags|0x80u;
}
void initialize_square_wave_samples(gaddr samples,int32_t bytes) {
    for(int32_t i=0;i<bytes/2;++i) *GAME_PTR(uint8_t, samples++) = 0x7f;
    for(int32_t i=0;i<bytes/2;++i) *GAME_PTR(uint8_t, samples++) = 0x82;
}
void initialize_noise_samples(gaddr samples,int32_t bytes) {
    for(int32_t i=0;i<bytes;++i) *GAME_PTR(uint8_t, samples++) = (uint8_t)random_bits(8);
}
