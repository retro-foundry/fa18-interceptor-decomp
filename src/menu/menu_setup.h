#ifndef FA18_MENU_SETUP_H
#define FA18_MENU_SETUP_H
#include "game/memory.h"
enum MenuSetupCall {
    MENU_SETUP_SOUND, MENU_SETUP_CLEAR, MENU_SETUP_RESET, MENU_SETUP_DELAY, MENU_SETUP_SCRIPT,
    MENU_SOUND_FREE_BEFORE, MENU_SOUND_FIXED_FIRST, MENU_SOUND_FIXED_SECOND,
    MENU_SOUND_ARGUMENT_FIRST, MENU_SOUND_ARGUMENT_SECOND, MENU_SOUND_FREE_OTHER
};
typedef struct {
    void (*consume)(void *context,enum MenuSetupCall call,uint32_t value);
    void *context;
} MenuSetupHooks;
/* C0FBE0 split at C0E78A's busy delay for a yielding host frontend. */
void begin_top_level_menu(const MenuSetupHooks *hooks);
void finish_top_level_menu(const MenuSetupHooks *hooks);
/* Shared C0FBE0 message publication, also used by the native frontend. */
void queue_top_level_menu_messages(const MenuSetupHooks *hooks);
void select_menu_sound_pair(uint32_t volume,const MenuSetupHooks *hooks);
void begin_menu_countdown(const MenuSetupHooks *hooks);
uint16_t filter_cockpit_message(uint16_t code,const MenuSetupHooks *hooks);
void queue_indexed_menu_message(uint32_t mode,uint32_t position,uint32_t row,const MenuSetupHooks *hooks);
#endif
