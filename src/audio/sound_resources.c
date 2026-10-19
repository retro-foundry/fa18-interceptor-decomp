/* Source C17510/C1756A. Loading/descriptor services are explicit boundaries;
 * repetition counts, links and availability bits remain original game logic. */
#include "audio/sound_resources.h"
#include "game/globals.h"
#include "math/fixed_math.h"
#include "game/shapes.h"
#include "game/game_vars.h"
static gaddr voice(unsigned slot) { return GAME_VAR_GET_OFF(u32, Vars_C0, sound_voices, 4*slot); }
void load_intro_sound_resources(const SoundResourceHooks *h) {
    if(!h->load(h->context,"text/text201",35) || !h->duplicate(h->context,35,36)) return;
    GAME_SET(Shape_l8_l10_l14_l20, voice(35), l10, 0xffffffffu);GAME_SET(Shape_l8_l10_l14_l20, voice(36), l10, 0xffffffffu);
    GAME_SET(Shape_l8_l10_l14_l20, voice(35), l8, 0xb30000);GAME_SET(Shape_l8_l10_l14_l20, voice(36), l8, 0xb50000);
    GAME_VAR_SET(Vars_C4, command_gear_gate_02, GAME_VAR_GET(Vars_C4, command_gear_gate_02)|4u);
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
        GAME_SET(Shape_l8_l10_l14_l20, voice(slot), l10, 0);GAME_SET(Shape_l8_l10_l14_l20, voice(slot), l14, 0);
        GAME_SET(Shape_l8_l10_l14_l20, voice(slot), l20, voice(slot+2));
    }
    GAME_SET(Shape_l8_l10_l14_l20, voice(13), l10, 13);GAME_SET(Shape_l8_l10_l14_l20, voice(14), l10, 13);
    GAME_SET(Shape_l8_l10_l14_l20, voice(15), l10, 1);GAME_SET(Shape_l8_l10_l14_l20, voice(16), l10, 1);
    static const unsigned repeated[]={17,18,21,22,25,26,29,30};
    for(unsigned i=0;i<sizeof repeated/sizeof *repeated;++i) {
        GAME_SET(Shape_l8_l10_l14_l20, voice(repeated[i]), l10, 2);GAME_SET(Shape_l8_l10_l14_l20, voice(repeated[i]), l14, 2);
    }
    GAME_SET(Shape_l8_l10_l14_l20, voice(33), l10, 3);GAME_SET(Shape_l8_l10_l14_l20, voice(33), l14, 3);
    GAME_SET(Shape_l8_l10_l14_l20, voice(34), l10, 3);GAME_SET(Shape_l8_l10_l14_l20, voice(34), l14, 3);
    GAME_SET(Shape_l8_l10_l14_l20, voice(33), l20, voice(17));GAME_SET(Shape_l8_l10_l14_l20, voice(34), l20, voice(18));
    GAME_VAR_SET(Vars_C4, sound_flags, GAME_VAR_GET(Vars_C4, sound_flags)|0x80u);
}
void initialize_square_wave_samples(gaddr samples,int32_t bytes) {
    for(int32_t i=0;i<bytes/2;++i) GAME_SET(Shape_b0, samples++, b0, 0x7f);
    for(int32_t i=0;i<bytes/2;++i) GAME_SET(Shape_b0, samples++, b0, 0x82);
}
void initialize_noise_samples(gaddr samples,int32_t bytes) {
    for(int32_t i=0;i<bytes;++i) GAME_SET(Shape_b0, samples++, b0, (uint8_t)random_bits(8));
}
