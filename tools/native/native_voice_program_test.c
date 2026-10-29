#ifdef NDEBUG
#undef NDEBUG
#endif
#include "audio/sound.h"
#include "audio/audio_records.h"
#include "audio/mixer.h"
#include "game/game_image.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc,char **argv) {
    assert(argc==1 || (argc==2 && !strcmp(argv[1],"expect-overlap")));
    if(argc==2) {
        const uintptr_t image=(uintptr_t)&native_game_image;
        assert(image>=0xc00000u && image<0xc80000u);
    }
    NativeStorage *storage=calloc(1,sizeof *storage);assert(storage);
    native_storage_bind(storage);
    NativeAudio audio={0};native_audio_bind(&audio);
    Voice voice={0};
    native_game_image.sound_voices[SOUND_SCRIPTED]=(uint8_t *)&voice;
    native_game_image.command_gear_gate=0x40;
    native_game_image.script_record=native_game_image.view_record=0;
    play_scripted_sound(17);
    /* Every other voice program owner stores a native pointer. A numeric
     * $C50C00 aliases unrelated data when ASLR places this image there. */
    assert(voice.program==(uint32_t)(uintptr_t)&native_game_image.sound_programs[17]);
    assert(native_game_image.voice_slots[2]==(uint8_t *)&voice);
    assert(voice.delay==1 && !voice.position && voice.volume==(17u<<16));
    step_voice_program(&voice,&native_game_image.voice_slots[2],2);
    assert(voice.period==(700u<<16) && voice.period_slide==0xfff90000u);
    assert(voice.delay==15 && voice.position==24);
    for(unsigned i=0;i<15;++i)step_voice_program(&voice,&native_game_image.voice_slots[2],2);
    assert(!voice.period_slide && voice.delay==0xffffffffu && voice.position==40);
    assert(native_game_image.voice_slots[2]==(uint8_t *)&voice);
    native_audio_bind(NULL);native_storage_bind(NULL);free(storage);
    puts("Scripted voice: native program pointer, initial pitch/slide and both waits pass");
    return 0;
}
