#ifndef FA18_MISSION_OBSERVATION_H
#define FA18_MISSION_OBSERVATION_H
#include "game/frontend.h"
#include <stdint.h>
typedef uint32_t OriginalAddress;
/* Read-only diagnostic view for the retained keyboard pilot. Its observations
 * keep original numbering/byte order; it has no write API or runtime role. */
void pilot_observe(const NativeFrontend *game);
uint8_t pilot_read_u8(OriginalAddress address);
uint16_t pilot_read_u16(OriginalAddress address);
uint32_t pilot_read_u32(OriginalAddress address);
static inline int8_t pilot_read_s8(OriginalAddress a) {return (int8_t)pilot_read_u8(a);}
static inline int16_t pilot_read_s16(OriginalAddress a) {return (int16_t)pilot_read_u16(a);}
static inline int32_t pilot_read_s32(OriginalAddress a) {return (int32_t)pilot_read_u32(a);}
#endif
