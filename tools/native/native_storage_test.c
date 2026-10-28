/* The same byte image must be visible through portable and native 68k access,
 * including odd addresses, mixed-width writes, boundary words and rebinding. */
#include "game/storage.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#if defined(FA18_AMIGA) && defined(__GNUC__) && defined(__m68k__)
/* Typed native views must alias ordinary word/long objects, including odd
 * offsets. Indirect calls keep IPA from replacing this aliasing contract
 * with knowledge of a particular caller's equal pointers. */
static __attribute__((noinline,noclone)) uint32_t alias_word(uint32_t *ordinary,uint8_t *bytes) {
    *ordinary=0x12345678u;
    native_storage_store16(bytes+1,0xabcd);
    return *ordinary;
}
static __attribute__((noinline,noclone)) uint16_t alias_long(uint16_t *ordinary,uint8_t *bytes) {
    *ordinary=0x1234;
    native_storage_store32(bytes,0x81234567u);
    return *ordinary;
}
static uint32_t (*volatile alias_word_call)(uint32_t *,uint8_t *)=alias_word;
static uint16_t (*volatile alias_long_call)(uint16_t *,uint8_t *)=alias_long;
#endif
/* Words and longs are viewed in the host's value order (storage.h), so the expected bytes are the host's own encoding. */
static uint16_t host16(const uint8_t *b) {uint16_t v;memcpy(&v,b,sizeof v);return v;}
static uint32_t host32(const uint8_t *b) {uint32_t v;memcpy(&v,b,sizeof v);return v;}
static void put16(uint8_t *b,uint16_t v) {memcpy(b,&v,sizeof v);}
static void put32(uint8_t *b,uint32_t v) {memcpy(b,&v,sizeof v);}
static int check(NativeStorage *storage,uint32_t address) {
    uint8_t *p=native_storage_span(storage,address,4),model[4]={0x81,0x23,0x45,0x67};
    memcpy(p,model,4);
    if(native_data_read8(address)!=0x81 || native_data_read16(address)!=host16(model) ||
       native_data_read32(address)!=host32(model)) return 0;
    native_data_write32(address,0xfedcba98u);put32(model,0xfedcba98u);
    if(memcmp(p,model,4)) return 0;
    native_data_write16(address+1,0x0123);put16(model+1,0x0123);
    native_data_write8(address+3,0xff);model[3]=0xff;
    if(native_storage_load16(p)!=host16(model) || native_storage_load16(p+1)!=0x0123) return 0;
    native_storage_store16(p+1,0xabcd);put16(model+1,0xabcd);
    if(native_data_read32(address)!=host32(model)) return 0;
    if(native_storage_load32(p)!=host32(model)) return 0;
    native_storage_store32(p,0x81234567u);put32(model,0x81234567u);
    if(native_data_read32(address)!=0x81234567u) return 0;
    native_storage_store32(p,host32(model));
    put32(model,0xfeabcdffu);native_storage_store32(p,0xfeabcdffu);
    native_storage_store16(p+1,0x0123);put16(model+1,0x0123);
    return native_data_read32(address)==host32(model) &&
        native_data_read16(address+1)==0x0123 && !memcmp(p,model,4);
}
int main(void) {
#if defined(FA18_AMIGA) && defined(__GNUC__) && defined(__m68k__)
    uint32_t ordinary_long=0;uint16_t ordinary_words[2]={0,0};
    if(alias_word_call(&ordinary_long,(uint8_t *)&ordinary_long)!=0x12abcd78u ||
       ordinary_long!=0x12abcd78u ||
       alias_long_call(ordinary_words,(uint8_t *)ordinary_words)!=0x8123 ||
       ordinary_words[0]!=0x8123 || ordinary_words[1]!=0x4567) {
        puts("Storage: typed-view alias mismatch");return 20;
    }
    puts("Storage: typed-view alias probes passed");
#endif
    NativeStorage *a=calloc(1,sizeof *a),*b=calloc(1,sizeof *b);
    if(!a || !b) return 20;
    const uint32_t base[2]={0,0xc00000};
    const uint32_t offsets[]={0,1,2,3,0x12345,0x7fffa,0x7fffb,0x7fffc};
    for(unsigned repeat=0;repeat<256;++repeat) {
        NativeStorage *storage=repeat&1?a:b;native_storage_bind(storage);
        for(unsigned bank=0;bank<2;++bank) for(unsigned i=0;i<sizeof offsets/sizeof offsets[0];++i)
            if(!check(storage,base[bank]+offsets[i])) return 20;
        native_data_write16(0xc7fffe,0x8765);
        {uint8_t w[2];put16(w,0x8765);if(native_data_read16(0xc7fffe)!=0x8765 || native_data_read8(0xc7ffff)!=w[1]) return 20;}
    }
    native_storage_bind(NULL);free(b);free(a);
    puts("Storage: 4096 mixed-width checks, odd addresses, bank endpoints and owner rebinding passed");
    return 0;
}
