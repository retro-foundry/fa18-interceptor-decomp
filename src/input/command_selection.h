#ifndef FA18_COMMAND_SELECTION_H
#define FA18_COMMAND_SELECTION_H
#include "game/memory.h"
#include "input/command_types.h"

/* Dispatch policy component of the complete C1AC28/C1AD74 owners.
 * Selecting an action is separate from executing its shared command tail.
 * This component alone is not a completed/registered original routine. */
CommandRequest select_keyboard_command(uint32_t raw_event);
CommandRequest select_pending_command(void);
#endif
