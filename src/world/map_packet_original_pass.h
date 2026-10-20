#ifndef FA18_MAP_PACKET_ORIGINAL_PASS_H
#define FA18_MAP_PACKET_ORIGINAL_PASS_H

#include "world/map_packet_pass_runner.h"
#include "world/map_packet_static_data.h"

typedef struct {
    const FA18MapPacketStaticData *static_data;
    FA18MapPacketPassSelectorInput selector;
    /* Live state prepared by the parent; this adapter supplies only original
     * static directory/control/packet bytes. */
    FA18MapPacketRecordStageInput record;
    uint8_t allow_negative_packet;
} FA18MapPacketOriginalPassInput;

/* Bind one selected mode to its original directory and packet payload. The
 * caller can then supply the live per-record state before running the stage. */
int fa18_prepare_original_map_packet_record(
    const FA18MapPacketOriginalPassInput *input,
    const FA18MapPacketPassSelectorResult *pass, uint8_t mode,
    FA18MapPacketRecordStageInput *record);

#endif
