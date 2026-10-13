#ifndef FA18_KALMS_C2P_H
#define FA18_KALMS_C2P_H
/* vbcc register ABI; upstream routines preserve d2-d7/a2-a6. */
void c2p1x1_5_c5_060_init(__reg("d0") unsigned width,__reg("d1") unsigned height,__reg("d3") unsigned y);
void c2p1x1_5_c5_060(__reg("a0") const void *chunky,__reg("a1") void *planes);
void c2p1x1_8_c5_040_init(__reg("d0") unsigned width,__reg("d1") unsigned height,__reg("d3") unsigned y,__reg("d5") unsigned plane_bytes);
void c2p1x1_8_c5_040(__reg("a0") const void *chunky,__reg("a1") void *planes);
#endif
