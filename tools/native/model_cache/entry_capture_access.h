#ifndef FA18_MODEL_CAPTURE_PLAIN_H
#define FA18_MODEL_CAPTURE_PLAIN_H
#include "game/storage.h"
/* Same range/owner resolution as production, without recorder side effects. */
static __attribute__((noinline)) uint8_t *mc_plain_scalar_other(uint32_t a,unsigned n){
 uint8_t *p=native_storage_cpu_buffer(a,n);return p?p:native_storage_range(a,n);
}
static inline __attribute__((always_inline)) uint8_t *mc_plain_scalar(uint32_t a,unsigned n){
 uint32_t off=a-0xc00000u;
 if(native_storage_source && off<=0x80000u-n)return native_storage_source+off;
 return mc_plain_scalar_other(a,n);
}
static inline uint8_t *mc_plain_view(uint32_t a,size_t n){
 if(n && n<=0x80000u && native_storage_source && a-0xc00000u<=0x80000u-n)return native_storage_source+(a-0xc00000u);
 uint8_t *p=n<=0x80000u?native_storage_cpu_buffer(a,(unsigned)n):NULL;
 return p?p:native_storage_range(a,n);
}
static inline uint8_t mc_plain_load8(const uint8_t *p){return *p;}
static inline void mc_plain_store8(uint8_t *p,uint8_t v){*p=v;}
#if defined(__m68k__) && defined(FA18_AMIGA_PACKED_STORAGE)
static inline uint16_t mc_plain_load16(const uint8_t *p){return ((const NativeStorageWord *)p)->value;}
static inline uint32_t mc_plain_load32(const uint8_t *p){return ((const NativeStorageLong *)p)->value;}
static inline void mc_plain_store16(uint8_t *p,uint16_t v){((NativeStorageWord *)p)->value=v;}
static inline void mc_plain_store32(uint8_t *p,uint32_t v){((NativeStorageLong *)p)->value=v;}
#else
static inline uint16_t mc_plain_load16(const uint8_t *p){return (uint16_t)((unsigned)p[0]<<8|p[1]);}
static inline uint32_t mc_plain_load32(const uint8_t *p){return (uint32_t)p[0]<<24|(uint32_t)p[1]<<16|(uint32_t)p[2]<<8|p[3];}
static inline void mc_plain_store16(uint8_t *p,uint16_t v){p[0]=(uint8_t)(v>>8);p[1]=(uint8_t)v;}
static inline void mc_plain_store32(uint8_t *p,uint32_t v){p[0]=(uint8_t)(v>>24);p[1]=(uint8_t)(v>>16);p[2]=(uint8_t)(v>>8);p[3]=(uint8_t)v;}
#endif
static inline uint8_t mc_plain_read8(uint32_t a){return mc_plain_load8(mc_plain_scalar(a,1));}
static inline uint16_t mc_plain_read16(uint32_t a){return mc_plain_load16(mc_plain_scalar(a,2));}
static inline uint32_t mc_plain_read32(uint32_t a){return mc_plain_load32(mc_plain_scalar(a,4));}
static inline void mc_plain_write8(uint32_t a,uint8_t v){mc_plain_store8(mc_plain_scalar(a,1),v);}
static inline void mc_plain_write16(uint32_t a,uint16_t v){mc_plain_store16(mc_plain_scalar(a,2),v);}
static inline void mc_plain_write32(uint32_t a,uint32_t v){mc_plain_store32(mc_plain_scalar(a,4),v);}
static inline int8_t mc_plain_rd_s8(uint32_t a){return (int8_t)mc_plain_read8(a);}
static inline int16_t mc_plain_rd_s16(uint32_t a){return (int16_t)mc_plain_read16(a);}
static inline int32_t mc_plain_rd_s32(uint32_t a){return (int32_t)mc_plain_read32(a);}
#endif
