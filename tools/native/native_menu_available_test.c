/* C1017E's observed selector words and conditional queue ordering. */
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "game/game_image.h"
#include "menu/menu_cold.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static void clear(void *context,enum MenuColdChild child) {
    assert(child==MENU_COLD_CLEAR_QUEUE);++*(unsigned *)context;
}
int main(void) {
    PlayerLog pilot={0};native_game_image.player_log=&pilot;
    /* The sixth word is the source's adjacent C3ED0A directory entry,
     * rather than a sixth optional label: F1 belongs to selector 0x40. */
    const uint16_t expected[]={0x004d,0x004e,0x004f,0x0050,0x0051,0x0424};
    assert((uint16_t)native_game_image.message_directory[0]==expected[5]);
    for(unsigned mask=0;mask<64;++mask) {
        memset(&pilot,0,sizeof pilot);
        for(unsigned bit=0;bit<6;++bit) pilot.mode_attempts[3+bit]=(mask&(1u<<bit))?1:0;
        const PlayerLog before=pilot;
        for(unsigned i=0;i<21;++i) native_game_image.message_queue[i]=0xaaaa;
        unsigned cleared=0;const MenuColdHooks hooks={clear,&cleared};
        queue_available_menu_modes(&hooks);
        assert(cleared==1 && native_game_image.stage_callback==STAGE_C0FCB4);
        unsigned count=0;assert(native_game_image.message_queue[count++]==0x40);
        unsigned code=0;
        for(unsigned bit=0;bit<6;++bit) if(mask&(1u<<bit))
            assert(native_game_image.message_queue[count++]==expected[code++]);
        assert(native_game_image.message_queue[count++]==0x806e);
        assert(native_game_image.message_queue[count++]==0);
        assert(native_game_image.message_queue[count]==0xaaaa);
        assert(!memcmp(&pilot,&before,sizeof pilot));
    }
    puts("Mission menu: 64 availability masks preserve source selector words, ordering, terminator and pilot state");
    return 0;
}
