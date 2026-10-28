#ifdef NDEBUG
#undef NDEBUG
#endif
#include "game/game_image.h"
#include "menu/menu_context_finish.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static unsigned commands;
static int32_t child(void *context,enum MenuContextChild which) {
    (void)context;assert(which==MC_STAGE_COMMAND);++commands;return 0;
}
int main(void) {
    PlayerLog log={0};native_game_image.player_log=&log;
    ControlRecord *record=player_record();
    /* C10DAE's bit-nine route acknowledges HEAD. The typed little-endian
     * prefix places the separate F02 word at byte zero; it must survive. */
    native_game_image.context_select=1;native_game_image.menu_context_flag=1;
    record->head=0x1240;record->f02w=0xa780;record->command_flags=0;
    native_game_image.status_ca=0x1234;native_game_image.cockpit_flags=0x137f;
    update_menu_context(NULL);
    assert(record->head==0x1040 && record->f02w==0xa780);
    assert(native_game_image.stage_callback==STAGE_ADVANCE_POSTFLIGHT_COMPLETION);
    assert(log.counter_10==1);
    native_game_image.menu_context_flag=0;record->head|=0x200;
    const MenuContextHooks hooks={.consume=child};update_menu_context(&hooks);
    assert(commands==1 && record->head==0x1040 && record->f02w==0xa780);
    /* C10DAE reads/writes a word at log+$10. A save must preserve its
     * original big-endian bytes, including a carry on the next load. */
    log.counter_10=0x12ff;
    uint8_t disk[sizeof log];memcpy(disk,&log,sizeof log);
    native_player_log_swap(disk);
    assert(disk[16]==0x12 && disk[17]==0xff);
    native_player_log_swap(disk);memcpy(&log,disk,sizeof log);
    ++log.counter_10;memcpy(disk,&log,sizeof log);native_player_log_swap(disk);
    assert(disk[16]==0x13 && disk[17]==0);
    puts("C10DAE acknowledges the original HEAD without touching F02");return 0;
}
