#ifndef FA18_AGA_VIDEO_H
#define FA18_AGA_VIDEO_H
#include <stdint.h>
#include <stddef.h>
typedef struct NativeAgaPlane {uint8_t *data;size_t bytes,row_stride;} NativeAgaPlane;
/* Caller supplies eight planes in Chip RAM on the eventual Amiga backend.
 * Plane 0 carries index bit 0; leftmost pixel is the byte's most significant bit. */
int native_aga_c2p(const uint8_t *chunky,size_t source_bytes,unsigned width,unsigned height,
    size_t source_stride,const NativeAgaPlane planes[8]);
/* Numeric ULONG packet for graphics.library/LoadRGB32 (V39), not VGA DAC I/O.
 * Output has 1 + 3*count + 1 uint32_t words and must be allocated beforehand. */
size_t native_aga_palette_packet(const uint32_t rgb[256],unsigned first,unsigned count,
    uint32_t *out,size_t capacity);
#endif
