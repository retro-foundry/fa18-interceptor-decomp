#ifndef FA18_MENU_TRANSITION_H
#define FA18_MENU_TRANSITION_H
#include "game/memory.h"

enum MenuTransitionCall {
    MENU_PHASE_RESET, MENU_POSITIVE_RESET, MENU_POSITIVE_CLEAR,
    MENU_NEGATIVE_RESET, MENU_NEGATIVE_CLEAR, MENU_OTHER_CLEAR, MENU_SUMMARY,
    MENU_STOP_ZERO, MENU_STOP_ONE, MENU_SOUND_PAIR, MENU_NOISE, MENU_SCRIPTED_NOISE,
    MENU_DELAY_RESET, MENU_DELAY_ROOT, MENU_DELAY_VIEWPORT,
    MENU_MODE_ONE_ROOT, MENU_MODE_TWO_ROOT, MENU_MODE_RESTORE,
    MENU_MODE_RESTORE_STATE, MENU_MODE_RESTORE_POSITION, MENU_MODE_RESTORE_ROOT,
    MENU_MODE_NINE_ROOT, MENU_MODE_NINE_POSITION, MENU_MODE_NINE_RESET,
    MENU_MODE_NINE_VIEW, MENU_REFRESH,
    MENU_PAIR_FIRST, MENU_PAIR_SECOND,
    MENU_FIELD_FIRST, MENU_FIELD_SECOND, MENU_FIELD_THIRD, MENU_FIELD_FOURTH,
    MENU_FIELD_FIFTH, MENU_FIELD_SIXTH, MENU_FIELD_SEVENTH, MENU_FIELD_EIGHTH,
    MENU_FIELD_HOURS, MENU_FIELD_MINUTES, MENU_FIELD_NINTH, MENU_FIELD_LAST
};
typedef struct { uint32_t value; uint8_t *record; } MenuTransitionResult;
typedef struct {
    /* A MENU_FIELD_* call also names the text field to print into and where: `text`, `offset` and `width`. */
    MenuTransitionResult (*consume)(void *context,enum MenuTransitionCall call,uint32_t value,
                                    uint8_t *text,unsigned offset,unsigned width);
    void *context;
} MenuTransitionHooks;

void follow_top_level_menu(const MenuTransitionHooks *hooks);
void advance_delayed_menu(const MenuTransitionHooks *hooks);
void start_menu_alert_pair(uint32_t argument,const MenuTransitionHooks *hooks);
void format_menu_summary(const MenuTransitionHooks *hooks);
#endif
