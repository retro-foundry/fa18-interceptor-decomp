#ifndef FA18_NATIVE_COCKPIT_ASSETS_H
#define FA18_NATIVE_COCKPIT_ASSETS_H
#include "assets/ofs.h"
#include "game/memory.h"
int native_cockpit_load(const AmigaOfs *disk,char *error,size_t capacity);
/* Original pix/inst5 BMHD xAspect/yAspect, already loaded at startup. */
int native_cockpit_pixel_aspect(unsigned *x,unsigned *y);
/* C16982 caches the loaded planes and creates C16AD4's four-plane union. */
void native_cockpit_prepare(gaddr workspace,gaddr mask);
#endif
