#ifndef FA18_KALMS_C2P_H
#define FA18_KALMS_C2P_H
/* vbcc register ABI; upstream routines preserve d2-d7/a2-a6. */
/* Four-plane converter is selected only after checking every indexed byte. */
void c2p1x1_4_c5_gen_init(__reg("d0") unsigned width,__reg("d1") unsigned height,__reg("d3") unsigned y);
void c2p1x1_4_c5_gen(__reg("a0") const void *chunky,__reg("a1") void *planes);
void c2p1x1_5_c5_060_init(__reg("d0") unsigned width,__reg("d1") unsigned height,__reg("d3") unsigned y);
void c2p1x1_5_c5_060(__reg("a0") const void *chunky,__reg("a1") void *planes);
/* Unlike the other init routines, the six-plane init also clobbers d5.
 * The adapter below uses a stack ABI wrapper to preserve that register. */
void native_amiga_c2p_040_init(unsigned width,unsigned height,unsigned plane_bytes);
void c2p1x1_6_c5_040(__reg("a0") const void *chunky,__reg("a1") void *planes);
void c2p1x1_8_c5_040_init(__reg("d0") unsigned width,__reg("d1") unsigned height,__reg("d3") unsigned y,__reg("d5") unsigned plane_bytes);
void c2p1x1_8_c5_040(__reg("a0") const void *chunky,__reg("a1") void *planes);
#ifdef FA18_AMIGA_AGA040
#define NATIVE_AMIGA_C2P_ORIGINAL_PLANES 6
#define native_amiga_c2p_original_init(w,h,b) native_amiga_c2p_040_init((w),(h),(b))
#define native_amiga_c2p_original c2p1x1_6_c5_040
#else
#define NATIVE_AMIGA_C2P_ORIGINAL_PLANES 5
#define native_amiga_c2p_original_init(w,h,b) c2p1x1_5_c5_060_init((w),(h),0)
#define native_amiga_c2p_original c2p1x1_5_c5_060
#endif
#endif
