#ifndef FA18_CONTROL_RECORD_TRACE_H
#define FA18_CONTROL_RECORD_TRACE_H
#include "game/game_image.h"
#include "diagnostics/lockstep_dump.h"
#include <stdio.h>
#include <string.h>

/* Diagnostic records keep the original 164-byte, big-endian trace format.
 * Generated integer leaves include the combined word/byte overlays, whose
 * host layout differs from their original byte offsets. Never raw-dump a
 * typed record and interpret it as the original format. */
static void control_record_trace_hex(FILE *out,const ControlRecord *record) {
    uint8_t bytes[164];native_record_copy_original_core(bytes,record);
    fputc('"',out);
    for(unsigned i=0;i<sizeof bytes;++i) fprintf(out,"%02x",bytes[i]);
    fputc('"',out);
}
#endif
