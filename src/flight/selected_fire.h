#ifndef FA18_GAME_SELECTED_FIRE_H
#define FA18_GAME_SELECTED_FIRE_H
#include "game/records.h"

#include "game/memory.h"

/* $C2374C: consume the selected-fire request into a destination record. */
void consume_selected_fire_request(ControlRecord *destination, ControlRecord *selected);

#endif
