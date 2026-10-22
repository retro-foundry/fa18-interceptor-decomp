#ifndef FA18_GAME_TEMPLATE_PLACEMENTS_H
#define FA18_GAME_TEMPLATE_PLACEMENTS_H

#include "flight/control_records.h"

/* What the caller's sort needs from the placement walk: the cell's signed translation (before each cell is
 * emitted), the point just before a band is expanded, and the planar factor of a band origin or of a retained
 * placement. Any may be NULL. */
typedef struct {
    void (*cell)(void *context, int32_t translation);
    void (*expand)(void *context);
    void (*factor)(void *context, int32_t planar);
    void *context;
} TemplatePlacementHooks;

/* Complete $C1D10C: select static template bands, expand their workspace,
 * build the chosen placement cache, and publish linked descriptor packets
 * and the active control-record list. */
void refresh_template_placements(void);
void refresh_template_placements_hooked(const TemplatePlacementHooks *hooks);

/* Isolated extended canvas: include the retained prefix of all three packs. */
void retain_complete_placement_packs(void);

#endif
