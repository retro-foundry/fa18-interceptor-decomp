#ifndef FA18_NATIVE_STORAGE_H
#define FA18_NATIVE_STORAGE_H
/* Host stand-in for game/storage.h, for the old-versus-new equivalence tests.
 * The image is plain host memory; structs are read in host byte order, which
 * is consistent between the old and the new code under test. Every address
 * maps into the image or the low buffer, so fuzzed pointers never fault. */
#include <stdint.h>
#include <stddef.h>
typedef struct { uint8_t source[0x80000], buffers[0x80000]; } NativeStorage;
extern uint8_t equiv_low[0x80000];
typedef union GameImage GameImage;
extern GameImage native_game_image;
extern uint8_t *native_storage_buffers;
uint8_t *native_data_scalar(uint32_t address, unsigned bytes);
#define NATIVE_GAME_IMAGE_BYTES ((uint8_t *)&native_game_image)
static inline uint8_t native_data_read8(uint32_t a) { return *native_data_scalar(a, 1); }
static inline uint16_t native_data_read16(uint32_t a) { return *(uint16_t *)native_data_scalar(a, 2); }
static inline uint32_t native_data_read32(uint32_t a) { return *(uint32_t *)native_data_scalar(a, 4); }
static inline void native_data_write8(uint32_t a, uint8_t v) { *native_data_scalar(a, 1) = v; }
static inline void native_data_write16(uint32_t a, uint16_t v) { *(uint16_t *)native_data_scalar(a, 2) = v; }
static inline void native_data_write32(uint32_t a, uint32_t v) { *(uint32_t *)native_data_scalar(a, 4) = v; }
static inline uint16_t native_storage_load16(const uint8_t *p) { return *(const uint16_t *)p; }
static inline uint32_t native_storage_load32(const uint8_t *p) { return *(const uint32_t *)p; }
static inline void native_storage_store16(uint8_t *p, uint16_t v) { *(uint16_t *)p = v; }
static inline void native_storage_store32(uint8_t *p, uint32_t v) { *(uint32_t *)p = v; }
void native_storage_bind(NativeStorage *storage);
uint8_t *native_storage_span(NativeStorage *storage, uint32_t address, size_t bytes);
uint8_t *native_storage_range(uint32_t address, size_t bytes);
#endif
