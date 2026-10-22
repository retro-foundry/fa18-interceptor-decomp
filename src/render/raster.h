#ifndef FA18_NATIVE_RASTER_H
#define FA18_NATIVE_RASTER_H
#include "game/memory.h"
#include "render/render_line.h"
#include "render/render_polygon.h"
/* Direct operations on host-owned planes, using the source's edge setup and
 * bounding boxes and panel row strides. No registers or event scheduling. */
void native_raster_line(uint8_t *plane,const LineSetup *line,PlaneOp op,int one_dot);
void native_raster_fill(uint8_t *end,uint16_t size);
void native_raster_composite(uint8_t *mask,uint8_t *dest,uint16_t size,PlaneOp op);
void native_raster_clear(uint8_t *end,uint16_t size);
void native_raster_copy_masked(uint8_t *mask,uint8_t *from,uint8_t *to,uint16_t size);
void native_raster_lane(uint8_t *mask,uint8_t *pattern,uint8_t *dest,uint16_t size,int16_t modulo,int set);
void native_raster_panel_copy(uint8_t *image,uint8_t *dest,uint16_t size,int16_t modulo);
void native_raster_panel_image(uint8_t *mask,uint8_t *image,uint8_t *dest,uint16_t size,int16_t source_modulo,int16_t dest_modulo);
void native_raster_bar(uint8_t *dest,uint16_t size,int16_t modulo,uint16_t first,uint16_t last,int set);
void native_raster_panel_inverted(uint8_t *mask,uint8_t *pattern,uint8_t *dest,uint16_t size,int16_t source_modulo,int16_t dest_modulo);
void native_raster_compass(uint8_t *image,uint8_t *dest,uint16_t size,int16_t source_modulo,int16_t dest_modulo,uint16_t first,uint16_t last,unsigned shift);
void native_raster_mark_clear(uint8_t *image,uint8_t *dest,uint16_t size,int16_t dest_modulo);
#endif
