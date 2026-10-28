#ifndef FA18_NATIVE_STORAGE_H
#define FA18_NATIVE_STORAGE_H
#include <stdint.h>
#include <string.h>
#include <stddef.h>
/* Source data addresses identify ordinary host buffers. No bus, CPU, MMIO,
 * instruction fetch, chipset state or event clock exists in this backend. */
#if 1
/* The source image is one object in BSS (game/game_image.h), not part of the
 * storage; `source` always points at it. */
typedef struct GameImage GameImage;
extern GameImage native_game_image;
#define NATIVE_GAME_IMAGE_BYTES ((uint8_t *)&native_game_image)
typedef struct { uint8_t *source; uint8_t buffers[0x80000]; } NativeStorage;
#else
typedef struct { uint8_t source[0x80000], buffers[0x80000]; } NativeStorage;
#endif
void native_storage_bind(NativeStorage *storage);
/* Original-numbered addresses only. Explicit owner for retained host views;
 * unaffected by later global binds. Convert native pointers once at callers. */
uint8_t *native_storage_span(NativeStorage *storage,uint32_t address,size_t bytes);
uint8_t *native_storage_range(uint32_t address,size_t bytes);
/* The active indexed owner reserves an envelope in the low buffer bank.
 * Ordinary CPU workspace outside it needs no component lookup. Overlaps,
 * including accesses crossing either boundary, retain the checked owner. */
extern uint8_t *native_storage_buffers;
extern uint32_t native_storage_screen_first,native_storage_screen_end;
#ifdef NATIVE_GAME_IMAGE_BYTES
/* Convert a native pointer into the image/low buffers to original numbering.
 * Never apply this to an original address: WASM can place the image below
 * 512 KiB, where native pointer values overlap original low-buffer numbers. */
static inline uint32_t native_address(uint32_t value) {
    const uint32_t image=(uint32_t)(uintptr_t)NATIVE_GAME_IMAGE_BYTES,low=(uint32_t)(uintptr_t)native_storage_buffers;
    if(value-image<0x80000u) return 0xC00000u+(value-image);
    if(low && value-low<0x80000u) return value-low;
    return value;
}
#else
static inline uint32_t native_address(uint32_t value) { return value; }
#endif
static inline uint8_t *native_storage_cpu_buffer(uint32_t address,unsigned bytes) {
    if(native_storage_buffers && bytes && bytes<=0x80000u && address<=0x80000u-bytes &&
       (address>=native_storage_screen_end ||
        (address<native_storage_screen_first && bytes<=native_storage_screen_first-address)))
        return native_storage_buffers+address;
    return NULL;
}
#if defined(FA18_AMIGA) && ((defined(__VBCC__) && defined(__M68K__)) || (defined(__GNUC__) && defined(__m68k__)))
#define FA18_NATIVE_STORAGE_INLINE 1
/* Native 68k is already big endian. Resolve known source addresses in the
 * caller and use the CPU's word/long accesses, including unaligned 020+ data.
 * Compiler-specific views retain odd-address access and byte-storage aliasing.
 * Indexed components and invalid addresses still use the checked owner. */
extern uint8_t *native_storage_source;
#if (defined(FA18_AMIGA_RTG040) || defined(FA18_AMIGA_FAST_CORE)) && defined(__GNUC__)
/* Keep the complete source-bank check in callers. The general buffer/owner
 * path stays outside their hot code and retains its original range checks. */
extern const void *native_data_site;   /* the caller of the last slow-path lookup: reported when a range is invalid */
static __attribute__((noinline)) uint8_t *native_data_scalar_fallback(uint32_t address,unsigned bytes) {
    native_data_site=__builtin_return_address(0);
    if(native_storage_source && address-0xc00000u<=0x80000u-bytes) return native_storage_source+(address-0xc00000u);
    uint8_t *buffer=native_storage_cpu_buffer(address,bytes);
    return buffer?buffer:native_storage_range(address,bytes);
}
static inline __attribute__((always_inline)) uint8_t *native_data_scalar(uint32_t address,unsigned bytes) {
    uint8_t *source=native_storage_source;
    const uint32_t offset=address-0xc00000u;
    if(source && offset<=0x80000u-bytes) return source+offset;
    return native_data_scalar_fallback(address,bytes);
}
#else
static inline uint8_t *native_data_scalar(uint32_t address,unsigned bytes) {
    if(native_storage_source && address>=0xc00000u && address<=0xc80000u-bytes)
        return native_storage_source+(address-0xc00000u);
    uint8_t *buffer=native_storage_cpu_buffer(address,bytes);
    return buffer?buffer:native_storage_range(address,bytes);
}
#endif
#if defined(FA18_AMIGA_PACKED_STORAGE) || (defined(__GNUC__) && defined(__m68k__))
/* Packed views permit odd word/long addresses on our 020+ targets. The
 * hardware build disables alias assumptions; GCC also uses -mno-strict-align.
 * C accesses let the optimizer retain base pointers, fold addressing and
 * combine word updates while these views continue to alias byte storage. */
#pragma pack(push,1)
typedef struct {uint16_t value;} NativeStorageWord;
typedef struct {uint32_t value;} NativeStorageLong;
#pragma pack(pop)
typedef char NativeStorageViewAlignment[
    __alignof(NativeStorageWord)==1 && __alignof(NativeStorageLong)==1?1:-1];
static inline uint16_t native_storage_load16(const uint8_t *p) {
    return ((const NativeStorageWord *)p)->value;
}
static inline uint32_t native_storage_load32(const uint8_t *p) {
    return ((const NativeStorageLong *)p)->value;
}
static inline void native_storage_store16(uint8_t *p,uint16_t value) {
    ((NativeStorageWord *)p)->value=value;
}
static inline void native_storage_store32(uint8_t *p,uint32_t value) {
    ((NativeStorageLong *)p)->value=value;
}
#else
__regsused("d0") static uint16_t native_storage_load16(__reg("a0") const uint8_t *p) =
    "\tmove.w\t(a0),d0";
__regsused("d0") static uint32_t native_storage_load32(__reg("a0") const uint8_t *p) =
    "\tmove.l\t(a0),d0";
__regsused("") static void native_storage_store16(__reg("a0") uint8_t *p,__reg("d0") uint16_t v) =
    "\tmove.w\td0,(a0)";
__regsused("") static void native_storage_store32(__reg("a0") uint8_t *p,__reg("d0") uint32_t v) =
    "\tmove.l\td0,(a0)";
#endif
static inline uint8_t native_data_read8(uint32_t a) {return *native_data_scalar(a,1);}
static inline uint16_t native_data_read16(uint32_t a) {return native_storage_load16(native_data_scalar(a,2));}
static inline uint32_t native_data_read32(uint32_t a) {return native_storage_load32(native_data_scalar(a,4));}
static inline void native_data_write8(uint32_t a,uint8_t v) {*native_data_scalar(a,1)=v;}
static inline void native_data_write16(uint32_t a,uint16_t v) {native_storage_store16(native_data_scalar(a,2),v);}
static inline void native_data_write32(uint32_t a,uint32_t v) {native_storage_store32(native_data_scalar(a,4),v);}
#else
static inline uint8_t *native_data_scalar(uint32_t address,unsigned bytes) { return native_storage_range(address,bytes); }
/* Access a view already checked by native_storage_range/span. Keep byte
 * storage aliasing and odd word addresses valid on portable hosts too. */
/* The game's values are held in the target's byte order (its data is typed), so these are plain unaligned accesses. */
static inline uint16_t native_storage_load16(const uint8_t *p) {uint16_t v;memcpy(&v,p,sizeof v);return v;}
static inline uint32_t native_storage_load32(const uint8_t *p) {uint32_t v;memcpy(&v,p,sizeof v);return v;}
static inline void native_storage_store16(uint8_t *p,uint16_t value) {memcpy(p,&value,sizeof value);}
static inline void native_storage_store32(uint8_t *p,uint32_t value) {memcpy(p,&value,sizeof value);}
uint8_t native_data_read8(uint32_t address);
uint16_t native_data_read16(uint32_t address);
uint32_t native_data_read32(uint32_t address);
void native_data_write8(uint32_t address,uint8_t value);
void native_data_write16(uint32_t address,uint16_t value);
void native_data_write32(uint32_t address,uint32_t value);
#endif
#endif
