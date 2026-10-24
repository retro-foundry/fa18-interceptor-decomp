#ifndef FA18_DIAGNOSTICS_LOCKSTEP_DUMP_H
#define FA18_DIAGNOSTICS_LOCKSTEP_DUMP_H
#include <stdint.h>

/* Write `length` bytes of the game image from `offset` to `path` as the original's memory holds them: big-endian
 * integers and original addresses, so a driver can compare it with the emulator's. */
int native_lockstep_write_dump(const char *path, uint32_t offset, uint32_t length);

#endif
