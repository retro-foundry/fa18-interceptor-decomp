#include "input/command_publication.h"
#include "game/globals.h"
#include "game/game_vars.h"
#include "game/game_image.h"

static void observe(const CommandPublicationHooks *h,enum CommandPublicationPhase phase,
                    uint32_t value,gaddr address) {
    if(h && h->observe) h->observe(h->context,phase,value,address);
}
uint8_t publish_command_event(uint8_t raw,const CommandPublicationHooks *h) {
    return publish_command_event_result(raw,h).event;
}
CommandPublicationResult publish_command_event_result(uint8_t raw,const CommandPublicationHooks *h) {
    CommandPublicationResult result={.event=raw};
    uint8_t taken=native_game_image.page.c4.vars.key_taken,count;
    observe(h,COMMAND_PUBLICATION_TAKEN,taken,0);
    if(!taken) {
        observe(h,COMMAND_PUBLICATION_RELEASE,raw&0x80u,0);
        if(!(raw&0x80u)) {
            int8_t index;
            native_game_image.page.c4.vars.key_taken = 1; observe(h,COMMAND_PUBLICATION_CLAIM,1,0);
            count=native_game_image.page.c4.vars.key_count; observe(h,COMMAND_PUBLICATION_COUNT,count,0);
            if((int8_t)count<10) {
                index=((int8_t)native_game_image.page.c4.vars.key_write);
                observe(h,COMMAND_PUBLICATION_WRITE_INDEX,(uint8_t)index,0);
                if(index>=10) {
                    index=0; observe(h,COMMAND_PUBLICATION_RESET_INDEX,0,0);
                }
                wr_u8(GAME_ADDR(Vars_C4, Vars_C4_base, key_raw) + (gaddr)(int32_t)index, raw);
                observe(h,COMMAND_PUBLICATION_RAW,raw,KEY_RAW+(gaddr)(int32_t)index);
                result.event=rd_u8(GAME_ADDR(Vars_C3, Vars_C3_base, key_table) + raw);
                observe(h,COMMAND_PUBLICATION_TRANSLATED,result.event,0);
                observe(h,COMMAND_PUBLICATION_ADVANCE_INDEX,(uint8_t)index,0);
                native_game_image.page.c4.vars.key_write = (uint8_t)(index+1);
                /* The raw store can alias queue globals for a negative index. */
                count=native_game_image.page.c4.vars.key_count;
                native_game_image.page.c4.vars.key_count = (uint8_t)(count+1);
                observe(h,COMMAND_PUBLICATION_ADVANCE_COUNT,count,0);
                index=((int8_t)native_game_image.page.c4.vars.key_translated_write);
                observe(h,COMMAND_PUBLICATION_TRANSLATED_INDEX,(uint8_t)index,0);
                result.queued=1;result.translated_index=index;
                wr_u8(GAME_ADDR(Vars_C4, Vars_C4_base, key_translated) + (gaddr)(int32_t)index, result.event);
                observe(h,COMMAND_PUBLICATION_TRANSLATED_WRITE,result.event,0);
            }
        }
    }
    native_game_image.page.c4.vars.key_state = 0; observe(h,COMMAND_PUBLICATION_CLEAR,0,0);
    native_game_image.page.c4.vars.key_state_01 = 0; observe(h,COMMAND_PUBLICATION_CLEAR,0,0);
    native_game_image.page.c4.vars.key_state_02 = 0; observe(h,COMMAND_PUBLICATION_CLEAR,0,0);
    return result;
}
