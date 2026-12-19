#ifndef FA18_GAME_MAP_PACKET_H
#define FA18_GAME_MAP_PACKET_H

#include "game/memory.h"
#include "world/map_packet_pass_selector.h"
#include "world/map_packet_depth_stage.h"

/* Observations of the packet walk, in source order. The optional observer
 * belongs to the translated-caller bridge; the game never receives CPU state.
 * draw_polygon consumes CLIP_INPUT once at the $C246A0 child boundary. */
typedef struct {
    void *context;
    int (*draw_polygon)(void *context, int16_t origin_x);
    void (*begin)(void *context, const void *component,
                  const FA18MapPacketPassSelectorResult *pass);
    void (*control)(void *context, uint8_t mode, const int8_t pair[2]);
    void (*cursor)(void *context, const uint8_t *next_word, int16_t last_word,
                   uint8_t detail_cutoff);
    void (*packet)(void *context, uint32_t packet);
    void (*seed)(void *context, uint32_t packed_seed);
    void (*transform)(void *context, uint32_t last_y);
    void (*visibility_limit)(void *context, uint32_t limit);
    void (*detail)(void *context, uint8_t detail, uint16_t visibility);
    void (*end)(void *context, uint32_t next_control, int terminated);
    /* The polygon callback keeps camera position, matrix, zoom and the
     * visibility table stable. CLIP_INPUT and model carry remain live. */
    int stable_view;
} MapPacketHooks;

/* One normal ($C2AB5A) or wide ($C2AB34) map packet pass. `metric` is the projection-depth metric
 * the parent carried in its frame at -$28 (prepare_map_packet_depth's result). */
int run_map_packet_pass(int32_t metric, int wide, const MapPacketHooks *hooks);

/* $C2AA9C: publish the renderer defaults and return the source-selected depth metric and the
 * normal/wide pass selection. */
FA18MapPacketDepthStageResult prepare_map_packet_depth(void);

#endif
