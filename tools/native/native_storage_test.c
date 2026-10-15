/* The same byte image must be visible through portable and native 68k access,
 * including odd addresses, mixed-width writes, boundary words and rebinding. */
#include "game/storage.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int check(NativeStorage *storage,uint32_t address) {
    uint8_t *p=native_storage_span(storage,address,4);
    p[0]=0x81;p[1]=0x23;p[2]=0x45;p[3]=0x67;
    if(native_data_read8(address)!=0x81 || native_data_read16(address)!=0x8123 ||
       native_data_read32(address)!=0x81234567u) return 0;
    native_data_write32(address,0xfedcba98u);
    if(memcmp(p,"\xfe\xdc\xba\x98",4)) return 0;
    native_data_write16(address+1,0x0123);
    native_data_write8(address+3,0xff);
    if(native_storage_load16(p)!=0xfe01 || native_storage_load16(p+1)!=0x0123) return 0;
    native_storage_store16(p+1,0xabcd);
    if(native_data_read32(address)!=0xfeabcdffu) return 0;
    if(native_storage_load32(p)!=0xfeabcdffu) return 0;
    native_storage_store32(p,0x81234567u);
    if(native_data_read32(address)!=0x81234567u) return 0;
    native_storage_store32(p,0xfeabcdffu);
    native_storage_store16(p+1,0x0123);
    return native_data_read32(address)==0xfe0123ffu &&
        native_data_read16(address+1)==0x0123 && !memcmp(p,"\xfe\x01\x23\xff",4);
}
int main(void) {
    NativeStorage *a=calloc(1,sizeof *a),*b=calloc(1,sizeof *b);
    if(!a || !b) return 20;
    const uint32_t base[2]={0,0xc00000};
    const uint32_t offsets[]={0,1,2,3,0x12345,0x7fffa,0x7fffb,0x7fffc};
    for(unsigned repeat=0;repeat<256;++repeat) {
        NativeStorage *storage=repeat&1?a:b;native_storage_bind(storage);
        for(unsigned bank=0;bank<2;++bank) for(unsigned i=0;i<sizeof offsets/sizeof offsets[0];++i)
            if(!check(storage,base[bank]+offsets[i])) return 20;
        native_data_write16(0xc7fffe,0x8765);
        if(native_data_read16(0xc7fffe)!=0x8765 || native_data_read8(0xc7ffff)!=0x65) return 20;
    }
    native_storage_bind(NULL);free(b);free(a);
    puts("Storage: 4096 mixed-width checks, odd addresses, bank endpoints and owner rebinding passed");
    return 0;
}
