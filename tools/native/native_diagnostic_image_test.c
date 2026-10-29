#ifdef NDEBUG
#undef NDEBUG
#endif
#include "game/game_image.h"
#include "diagnostics/lockstep_dump.h"
#include "control_record_trace.h"
#include <assert.h>
#include <stdlib.h>

int main(void) {
    NativeStorage *storage=calloc(1,sizeof *storage);assert(storage);
    native_storage_bind(storage);
    ControlRecord *r=&native_game_image.control[0];
    r->head=0x1240;r->f02w=0x9180;r->state=0x52;r->kind=0x17;
    r->cell_x=0x1234;r->cell_z=0x5678;r->cell_square=0xab;r->region_square=0xcd;
    r->x_fraction=0x2345;r->position[0]=-123456789;r->pitch=28797;
    native_game_image.recorder_start=storage->buffers+0x20000;
    uint8_t bytes[164],pointer[4];
    assert(native_lockstep_copy_dump(bytes,CONTROL_RECORDS-0xc00000u,sizeof bytes));
    const uint8_t prefix[]={0x12,0x40,0x91,0x80,0x52,0x17,0x12,0x34,0x56,0x78,0xab,0xcd,0x23,0x45};
    if(memcmp(bytes,prefix,sizeof prefix)) {
        for(unsigned i=0;i<sizeof prefix;++i) fprintf(stderr,"%02x",bytes[i]);
        fputc('\n',stderr);
    }
    assert(!memcmp(bytes,prefix,sizeof prefix));
    assert(bytes[20]==0xf8 && bytes[21]==0xa4 && bytes[22]==0x32 && bytes[23]==0xeb);
    assert(bytes[102]==0x70 && bytes[103]==0x7d);
    assert(native_lockstep_copy_dump(pointer,RECORDER_START-0xc00000u,4));
    assert(!memcmp(pointer,"\0\2\0\0",4));
    uint8_t menu[12];
    const uint8_t selectors[]={0,'M',0,'N',0,'O',0,'P',0,'Q',4,0x24};
    assert(native_lockstep_copy_dump(menu,0x3ed00,sizeof menu));
    assert(!memcmp(menu,selectors,sizeof selectors));
    FILE *file=tmpfile();assert(file);control_record_trace_hex(file,r);rewind(file);
    assert(fgetc(file)=='"');
    for(unsigned i=0;i<sizeof bytes;++i) {unsigned value;assert(fscanf(file,"%2x",&value)==1 && value==bytes[i]);}
    assert(fgetc(file)=='"' && fgetc(file)==EOF);fclose(file);
    native_storage_bind(NULL);free(storage);
    puts("Typed overlays, signed fields and native pointers retain original diagnostic bytes");
    return 0;
}
