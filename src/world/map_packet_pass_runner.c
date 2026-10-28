#include "world/map_packet_pass_runner.h"

typedef struct {
    const FA18MapPacketPassRunnerInput *input;
    const FA18MapPacketPassSelectorResult *pass;
} ResolverContext;

static int resolve_record(void *context, uint8_t mode,
                          FA18MapPacketRecordStageInput *record) {
    ResolverContext *resolver = context;
    return resolver->input->resolve_record(resolver->input->context,
                                           resolver->pass, mode, record);
}

