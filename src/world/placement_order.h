#ifndef FA18_GAME_PLACEMENT_ORDER_H
#define FA18_GAME_PLACEMENT_ORDER_H
#include "game/records.h"

#include "game/memory.h"

typedef struct { int32_t x, y, z; } PlacementOrderPoint;

/* $C1E540-$C1EBAE: classify the selected placement-cache suffix against its
 * last eligible reference, then partition using the renderer workspace.
 * Includes both plane lists and indexed polygon/triangle lists. */
void order_placement_cache(void);

#endif
