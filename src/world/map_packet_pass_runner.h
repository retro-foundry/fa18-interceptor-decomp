#ifndef FA18_MAP_PACKET_PASS_RUNNER_H
#define FA18_MAP_PACKET_PASS_RUNNER_H

#include "world/map_packet_control_walker.h"
#include "world/map_packet_pass_selector.h"

typedef int (*FA18MapPacketControlStreamResolver)(void *context,
                                                   uint32_t address,
                                                   const uint8_t **stream,
                                                   size_t *stream_size);
typedef int (*FA18MapPacketPassRecordResolver)(void *context,
    const FA18MapPacketPassSelectorResult *pass, uint8_t mode,
    FA18MapPacketRecordStageInput *record);

typedef struct {
    FA18MapPacketPassSelectorInput selector;
    FA18MapPacketControlStreamResolver resolve_control_stream;
    FA18MapPacketPassRecordResolver resolve_record;
    void *context;
} FA18MapPacketPassRunnerInput;

#endif
