/* CPU scalar access must never bypass the indexed bitplane owner. */
#include "game/frontend.h"
#include "game/globals.h"
#include "render/chunky.h"
#include "game/game_vars.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "tool_memory.h"
static int overlaps(const NativeChunky *owner,uint32_t address,unsigned bytes) {
    for(unsigned page=0;page<2;++page) for(unsigned component=0;component<4;++component) {
        const uint32_t first=owner->components[page][component];
        if(address<first+8000u && address+bytes>first) return 1;
    }
    return 0;
}
static int scalar(NativeStorage *storage,uint32_t address) {
    uint8_t *p=native_storage_span(storage,address,4);
    p[0]=0x81;p[1]=0x23;p[2]=0x45;p[3]=0x67;
    if(native_data_read8(address)!=0x81 || native_data_read16(address)!=0x8123 ||
       native_data_read32(address)!=0x81234567u) return 0;
    native_data_write32(address,0xfedcba98u);native_data_write16(address+1,0x0123);
    native_data_write8(address+3,0xff);
    return !memcmp(p,"\xfe\x01\x23\xff",4) && native_data_read32(address)==0xfe0123ffu;
}
int main(int argc,char **argv) {
#ifdef _MSC_VER
    _set_abort_behavior(0,_WRITE_ABORT_MSG|_CALL_REPORTFAULT);
#endif
    NativeFrontend *game[2]={0};NativeChunky *owner[2]={0};int attached[2]={0},result=20;
    unsigned cases=0;
    for(unsigned i=0;i<2;++i) {
        game[i]=calloc(1,sizeof *game[i]);owner[i]=calloc(1,sizeof *owner[i]);
        if(!game[i] || !owner[i]) goto done;
        native_storage_bind(&game[i]->storage);
        for(unsigned page=0;page<2;++page) for(unsigned component=0;component<4;++component)
            wr_u32(GAME_ADDR(Vars_C4, Vars_C4_base, page0_plane_table) + 16*page + 4*component, 0x10000u+0x10000u*i+0x20000u*page+8000u*component);
        native_chunky_attach(game[i],owner[i],NULL,game[i]);attached[i]=1;
    }
    if(argc==3 && !strcmp(argv[1],"--guard")) {
        char *end;const unsigned which=(unsigned)strtoul(argv[2],&end,10);
        if(*end || which>=12) goto done;
        const unsigned id=which/6,kind=which%6;
        native_storage_bind(&game[id]->storage);
        const uint32_t first=owner[id]->first_component,last=owner[id]->end_components-1;
        if(kind==0) (void)native_data_read8(first);
        if(kind==1) (void)native_data_read16(first-1);
        if(kind==2) (void)native_data_read32(first-3);
        if(kind==3) native_data_write8(last,0);
        if(kind==4) native_data_write16(last,0);
        if(kind==5) native_data_write32(last-2,0);
        puts("FAIL: indexed access returned without the owner guard");goto done;
    }
    if(argc!=1) goto done;
    for(unsigned repeat=0;repeat<32;++repeat) {
        const unsigned id=repeat&1;NativeStorage *storage=&game[id]->storage;
        NativeChunky *o=owner[id];native_storage_bind(storage);
        if(native_storage_buffers!=storage->buffers || native_storage_screen_first!=o->first_component ||
           native_storage_screen_end!=o->end_components) goto done;
        const uint32_t cpu[]={0,1,0x4000,0x4401,o->first_component-4,o->end_components,
            o->end_components+1,0x7fffc};
        for(unsigned i=0;i<sizeof cpu/sizeof *cpu;++i) {
            if(native_storage_cpu_buffer(cpu[i],4)!=storage->buffers+cpu[i] || !scalar(storage,cpu[i])) goto done;
            ++cases;
        }
        /* A hole between the pages remains checked and is still readable. */
        const uint32_t hole=o->components[0][3]+8001;
        if(native_storage_cpu_buffer(hole,4) || !scalar(storage,hole)) goto done;
        ++cases;
        for(unsigned page=0;page<2;++page) for(unsigned component=0;component<4;++component)
            for(unsigned edge=0;edge<2;++edge) for(int offset=-4;offset<=4;++offset)
                for(unsigned bytes=1;bytes<=4;bytes*=2) {
                    const uint32_t address=o->components[page][component]+(edge?8000:0)+offset;
                    uint8_t *p=native_storage_cpu_buffer(address,bytes);
                    const int hit=overlaps(o,address,bytes);
                    if(p && (hit || p!=storage->buffers+address)) goto done;
                    const unsigned before=o->plane_accesses;
                    if(native_chunky_screen_range(address,bytes)!=hit || o->plane_accesses!=before+(unsigned)hit) goto done;
                    ++cases;
                }
        if(native_storage_cpu_buffer(0x7ffff,2) || native_storage_cpu_buffer(0x80000,1) ||
           native_storage_cpu_buffer(UINT32_MAX,4) || native_storage_cpu_buffer(0,0) ||
           native_storage_cpu_buffer(0,0x80001)) goto done;
    }
    native_storage_bind(NULL);
    if(native_storage_buffers || native_storage_screen_first || native_storage_screen_end ||
       native_storage_cpu_buffer(0x4000,4)) goto done;
    result=0;
done:
    native_storage_bind(NULL);
    for(unsigned i=0;i<2;++i) {
        if(attached[i]) native_chunky_detach(owner[i]);free(owner[i]);free(game[i]);
    }
    printf("Storage owners: %u CPU/plane boundary and rebinding checks; result=%d\n",cases,result);return result;
}
