#ifndef FA18_DIAGNOSTICS_LOCKSTEP_DUMP_H
#define FA18_DIAGNOSTICS_LOCKSTEP_DUMP_H
#include <stdint.h>
#include "game/records.h"

/* Write `length` bytes of the game image from `offset` to `path` as the original's memory holds them: big-endian
 * integers and original addresses, so a driver can compare it with the emulator's. */
int native_lockstep_write_dump(const char *path, uint32_t offset, uint32_t length);
/* The same canonical image in caller-owned storage, without file I/O or heap. */
int native_lockstep_copy_dump(uint8_t *copy, uint32_t offset, uint32_t length);
void native_record_copy_original_core(uint8_t copy[164],const ControlRecord *record);

/* Copy `length` bytes of the original's memory (big-endian, original numbering) to the game image at `offset`,
 * converting integers to the target's byte order and addresses to native pointers. */
void native_lockstep_inject(uint32_t offset, const uint8_t *bytes, uint32_t length);

#endif
