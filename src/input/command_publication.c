#include "input/command_publication.h"
#include "game/globals.h"
#include "game/game_vars.h"
#include "game/game_image.h"

uint8_t publish_command_event(uint8_t raw,const CommandPublicationHooks *h) {
    return publish_command_event_result(raw,h).event;
}
CommandPublicationResult publish_command_event_result(uint8_t raw,const CommandPublicationHooks *h) {
    CommandPublicationResult result={.event=raw};
    uint8_t taken=native_game_image.page.c4.vars.key_taken,count;

    if(!taken) {

        if(!(raw&0x80u)) {
            int8_t index;
            native_game_image.page.c4.vars.key_taken = 1;
            count=native_game_image.page.c4.vars.key_count;
            if((int8_t)count<10) {
                index=((int8_t)native_game_image.page.c4.vars.key_write);

                if(index>=10) {
                    index=0;
                }
                native_game_image.page.c4.vars.key_raw[index] = raw;

                result.event=native_game_image.page.c3.vars.key_table[raw];


                native_game_image.page.c4.vars.key_write = (uint8_t)(index+1);
                /* The raw store can alias queue globals for a negative index. */
                count=native_game_image.page.c4.vars.key_count;
                native_game_image.page.c4.vars.key_count = (uint8_t)(count+1);

                index=((int8_t)native_game_image.page.c4.vars.key_translated_write);

                result.queued=1;result.translated_index=index;
                native_game_image.page.c4.vars.key_translated[index] = result.event;

            }
        }
    }
    native_game_image.page.c4.vars.key_state = 0;
    native_game_image.page.c4.vars.key_state_01 = 0;
    native_game_image.page.c4.vars.key_state_02 = 0;
    return result;
}
