#ifndef FA18_PLANE_BITS_H
#define FA18_PLANE_BITS_H
#include <stdint.h>
/* Bitplane rows are bytes, the leftmost eight pixels first: a 16-pixel word is its two bytes, high byte first. */
static inline uint16_t plane_load(const uint8_t *p) { return (uint16_t)(p[0] << 8 | p[1]); }
static inline void plane_store(uint8_t *p, uint16_t value) { p[0] = (uint8_t)(value >> 8); p[1] = (uint8_t)value; }
#endif
