/* Exhaustive check: the typed turn_rate_tables read equals the old byte-offset read for every table root and even offset.
 * gcc -m32 -std=gnu11 -w -DFA18_NATIVE -Itools/equiv/shim -Isrc tools/equiv/turn_rate_check.c -o /tmp/tr && EQUIV_IMAGE=build/gen/game_image.bin /tmp/tr */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game/game_image.h"
GameImage native_game_image; uint8_t eq_low[0x80000]; uint8_t *native_storage_buffers = eq_low;
uint8_t *native_data_scalar(uint32_t a, unsigned b){ (void)b; return (a-0xC00000u<0x80000u)?(uint8_t*)&native_game_image+(a-0xC00000u):eq_low+(a&0x7ffff);} 
void native_storage_bind(NativeStorage*s){(void)s;} uint8_t *native_storage_span(NativeStorage*s,uint32_t a,size_t b){(void)s;return native_data_scalar(a,b);} uint8_t *native_storage_range(uint32_t a,size_t b){return native_data_scalar(a,b);}
static gaddr indexed(gaddr base,uint32_t offset){ return base+(gaddr)(int32_t)(int16_t)offset; }
static uint32_t action_target_at(gaddr root,uint32_t offset){ const uint32_t *table=native_game_image.page.c2.vars.action_table+(root-0xc2baf8u)/4; return table[(int16_t)offset/4]; }
static int16_t turn_rate_at(gaddr root,uint32_t offset){ const int16_t *table=&native_game_image.page.c2.vars.turn_rate_tables[0][0]+(root-0xc2cc2au)/2; return table[(int16_t)offset/2]; }
int main(void){ FILE*f=fopen(getenv("EQUIV_IMAGE"),"rb"); fread(&native_game_image,1,0x80000,f); fclose(f);
 static const gaddr roots[]={0xc2cc2a,0xc2cc40,0xc2cc56,0xc2cc6c,0xc2cc82}; unsigned long n=0,bad=0;
 for(int r=0;r<5;++r) for(uint32_t off=0;off<0x10000;off+=2){ int16_t a=*(int16_t*)GAME_REF(Shape_b0_w0_l0, indexed(roots[r],off)); int16_t b=turn_rate_at(roots[r],off); ++n; if(a!=b) ++bad; }
 { unsigned long m=0,d=0; for(uint32_t off=0;off<0x10000;off+=4){ uint32_t a=*(uint32_t*)GAME_REF(Shape_b0_w0_l0, indexed(0xc2baf8,off)); uint32_t b=action_target_at(0xc2baf8,off); ++m; if(a!=b) ++d; } printf("action table: %lu compared, %lu differ\n",m,d); bad+=d; }
 { unsigned long m=0,d=0; for(uint32_t off=0;off<0x10000;off+=4){ uint32_t a=*(uint32_t*)GAME_REF(Shape_b0_w0_l0, indexed(0xc4d790,off)); uint32_t b=native_game_image.descriptor_pointers.at[(int16_t)off/4]; ++m; if(a!=b) ++d; } printf("descriptor pointers: %lu compared, %lu differ\n",m,d); bad+=d; }
 { unsigned long m=0,d=0; for(uint32_t off=0;off<0x10000;off+=1){ int16_t a=*(int16_t*)GAME_REF(Shape_b0_w0_l0, indexed(0xc295e0,off)); int16_t b=*(const GameWord *)((const uint8_t *)native_game_image.page.c2.vars.view_parameter_table + (int16_t)off); ++m; if(a!=b) ++d; } printf("view parameter table: %lu compared, %lu differ\n",m,d); bad+=d; }
 printf("%lu compared, %lu differ\n",n,bad); return bad!=0; }
