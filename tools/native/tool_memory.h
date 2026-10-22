#ifndef FA18_TOOL_MEMORY_H
#define FA18_TOOL_MEMORY_H

/* Address-based access to the active game storage for the desktop test tools. They replay against rebound or scratch
 * storage, so they name game memory by its original address; the game source itself uses typed pointers. */
#include "game/memory.h"
#include "game/storage.h"

static inline uint8_t rd_u8(gaddr a) { return native_data_read8(a); }
static inline int8_t rd_s8(gaddr a) { return (int8_t)native_data_read8(a); }
static inline uint16_t rd_u16(gaddr a) { return native_data_read16(a); }
static inline int16_t rd_s16(gaddr a) { return (int16_t)native_data_read16(a); }
static inline uint32_t rd_u32(gaddr a) { return native_data_read32(a); }
static inline int32_t rd_s32(gaddr a) { return (int32_t)native_data_read32(a); }

static inline void wr_u8(gaddr a, uint8_t v) { native_data_write8(a, v); }
static inline void wr_u16(gaddr a, uint16_t v) { native_data_write16(a, v); }
static inline void wr_s16(gaddr a, int16_t v) { native_data_write16(a, (uint16_t)v); }
static inline void wr_u32(gaddr a, uint32_t v) { native_data_write32(a, v); }
static inline void wr_s32(gaddr a, int32_t v) { native_data_write32(a, (uint32_t)v); }

#endif
