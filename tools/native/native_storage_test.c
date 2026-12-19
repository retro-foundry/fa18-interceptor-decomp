/* The same byte image must be visible through portable and native 68k access,
 * including odd addresses, mixed-width writes, boundary words and rebinding. */
#include "game/storage.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#if defined(FA18_AMIGA) && defined(__GNUC__) && defined(__m68k__)
#include "render/m68k_memory.h"
#include "platform/cooperative.h"
#include "render/material_phase.h"
#include "render/widescreen.h"
#include "cockpit/numbers.h"
#include "game/game_image.h"
#include "render/view_transform.h"
#include "render/raster.h"
#include "world/map_packet_transform.h"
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

static int mask_edge_check(void) {
    enum { EXTENT=40*202 };
    uint8_t *plane=native_storage_buffers+0x20000u;
    uint8_t expected[EXTENT];
    uint32_t random=0x0517a79bu;
    for(unsigned trial=0;trial<2048;++trial) {
        random=random*1664525u+1013904223u;const int x0=(int)((random>>16)%320);
        random=random*1664525u+1013904223u;const int x1=(int)((random>>16)%320);
        random=random*1664525u+1013904223u;const int y0=(int)((random>>16)%198);
        random=random*1664525u+1013904223u;const int y1=(int)((random>>16)%198);
        const int last=(trial&1)?199:(int)((random&255u)%200);
        LineSetup line;
        if(!setup_line((int16_t)x0,(int16_t)y0,(int16_t)x1,(int16_t)y1,(int16_t)last,1,1,&line))continue;
        memset(expected,(int)(random&255u),sizeof expected);memcpy(plane,expected,sizeof expected);
        int x=line.x,y=line.row,marked=0,negative=!!(line.con1&0x40u);
        int16_t error=line.error;
        const int direction=(line.con1&(line.x_major?4u:8u))?-1:1;
        const unsigned dots=line.size>>6;
        for(unsigned i=0;i<dots;++i) {
            if(!marked) {
                const int at=40*y+(x>>3);
                if(at<0 || at>=EXTENT)return 0;
                expected[at]^=(uint8_t)(128u>>(x&7));
            }
            marked=1;
            error=(int16_t)(error+(negative?line.step_minor:line.step_both));
            if(line.x_major) {x+=direction;if(!negative) {++y;marked=0;}}
            else {if(!negative)x+=direction;++y;marked=0;}
            negative=error<0;
        }
        native_raster_line(plane,&line,PLANE_COMPLEMENT,1);
        if(memcmp(plane,expected,sizeof expected)) {
            printf("One-dot mask edge mismatch at trial %u\n",trial);return 0;
        }
    }
    puts("Mask raster: 2048 directed, clipped and horizontal one-dot edge cases passed");
    return 1;
}

static int render_word_kernels(void) {
    uint8_t source[272],target[272],expected[272];
    for(unsigned i=0;i<sizeof source;++i)source[i]=(uint8_t)(i*71u+19u);
    for(unsigned a=0;a<4;++a)for(unsigned b=0;b<4;++b)for(unsigned n=0;n<=64;++n) {
        memset(target,0xa5,sizeof target);memcpy(expected,target,sizeof target);
        memcpy(expected+b,source+a,4*n);
        native_m68k_copy_longs(target+b,source+a,n);
        if(memcmp(target,expected,sizeof target) || !native_m68k_equal_longs(source+a,target+b,n))return 0;
        if(n) {target[b+4*n-1]^=1;if(native_m68k_equal_longs(source+a,target+b,n))return 0;}
    }
    uint32_t random=0x9e3779b9u;
#define NEXT_WORD() ((int16_t)(random=random*1664525u+1013904223u))
    for(unsigned trial=0;trial<512;++trial) {
        FA18MapPacketTransform transform={0};Matrix3 matrix;
        GroundPoint points[7];FA18MapPacketPair pairs[7];GameWord rotated[21],xyz[21];
        Point3 full[7];
        FA18MapPacketProjectionRecord projected[7];FA18MapPacketTransformRegisters registers;
        int16_t ox=NEXT_WORD(),oz=NEXT_WORD();
        const int16_t origin[3]={ox,NEXT_WORD(),oz};
        transform.packed_seed=((uint32_t)(uint16_t)ox<<16)|(uint16_t)oz;
        for(unsigned row=0;row<3;++row) {
            transform.output_base[row]=NEXT_WORD();
            for(unsigned col=0;col<3;++col) {
                matrix.m[row][col]=NEXT_WORD();transform.matrix.value[row*3+col]=matrix.m[row][col];
            }
        }
        for(unsigned i=0;i<7;++i) {
            points[i].x=pairs[i].value[0]=NEXT_WORD();points[i].z=pairs[i].value[1]=NEXT_WORD();
            full[i]=(Point3){points[i].x,NEXT_WORD(),points[i].z};
        }
        unsigned shift=trial&63u;transform.detail_shift=(uint16_t)shift;
        native_transform_xz_points(points,7,shift,ox,oz,&matrix,transform.output_base,rotated);
        native_transform_xyz_points(full,7,shift,origin,&matrix,xyz);
        uint16_t count;
        if(fa18_transform_map_packet_pairs(&transform,pairs,7,7,projected,7,&count,&registers) || count!=7)return 0;
#if defined(FA18_AMIGA_RTG060)
        uint8_t raw[sizeof pairs+2];
        uint8_t *stream=raw+(trial&1u);
        FA18MapPacketProjectionRecord direct[7];
        memcpy(stream,pairs,sizeof pairs);
        if(!fa18_transform_map_packet_stream(&transform,stream,direct,7) ||
           memcmp(direct,projected,sizeof direct) ||
           fa18_transform_map_packet_stream(&transform,stream,(FA18MapPacketProjectionRecord *)stream,7) ||
           memcmp(stream,pairs,sizeof pairs))return 0;
#endif
        uint32_t expected_y=0;
        for(unsigned i=0;i<7;++i) {
            int16_t x=(int16_t)((shift>=16?(points[i].x<0?-1:0):points[i].x>>shift)+ox);
            int16_t z=(int16_t)((shift>=16?(points[i].z<0?-1:0):points[i].z>>shift)+oz);
            int16_t y=(int16_t)((shift>=16?(full[i].y<0?-1:0):full[i].y>>shift)+origin[1]);
            const int16_t map_x=(int16_t)(pairs[i].value[0]+ox),map_z=(int16_t)(pairs[i].value[1]+oz);
            for(unsigned row=0;row<3;++row) {
                int32_t sum=(int32_t)((uint32_t)(x*matrix.m[row][0])+(uint32_t)(z*matrix.m[row][2]));
                if(rotated[3*i+row]!=(int16_t)((sum>>8)+transform.output_base[row]))return 0;
                sum=(int32_t)((uint32_t)(x*matrix.m[row][0])+(uint32_t)(y*matrix.m[row][1])+(uint32_t)(z*matrix.m[row][2]));
                if(xyz[3*i+row]!=(int16_t)(sum>>8))return 0;
                sum=(int32_t)((uint32_t)(map_x*matrix.m[row][0])+(uint32_t)(map_z*matrix.m[row][2]));
                const uint32_t value=(uint32_t)(sum>>8);
                const uint16_t word=(uint16_t)((int16_t)value+transform.output_base[row]);
                const uint16_t result=shift>=16?0:(uint16_t)((uint32_t)word<<shift);
                if((uint16_t)projected[i].value[row]!=result)return 0;
                if(row==1)expected_y=(value&0xffff0000u)|result;
            }
        }
        if(registers.last_y_register!=expected_y)return 0;
    }
#undef NEXT_WORD
    return 1;
}
#endif
#if (defined(FA18_AMIGA_RTG040) || defined(FA18_AMIGA_FAST_CORE)) && defined(__GNUC__)
static void timer_gate_service(void *context) {
    ++*(unsigned *)context;
}
static int timer_gate_check(void) {
    unsigned calls=0;int armed=1;
    uint32_t sentinel=0,reply=0;
    struct Node *tail=(struct Node *)&sentinel;
    struct Node *volatile head=tail;
    native_cooperative_set_nonrendering_timer(timer_gate_service,&calls,&armed,&head,tail);
    native_cooperative_service();
    if(calls || !native_cooperative_nonrendering())goto fail;
    head=(struct Node *)&reply;
    native_cooperative_service();
    if(calls!=1)goto fail;
    head=tail;armed=0;
    native_cooperative_service();
    if(calls!=2)goto fail;
    armed=1;
    native_cooperative_set_nonrendering(timer_gate_service,&calls);
    native_cooperative_service();
    if(calls!=3)goto fail;
    native_cooperative_set(NULL,NULL);
    native_cooperative_service();
    return calls==3;
fail:
    native_cooperative_set(NULL,NULL);return 0;
}
static int material_check(void) {
    const unsigned height=145,bytes=320*height;
    NativeWidescreen *w=calloc(1,sizeof *w);
    uint8_t *expected=malloc(bytes),*unaligned=malloc(bytes+4);
    if(!w || !expected || !unaligned)return 0;
    int passed=0;
#define CHECK_MATERIAL(condition) do {if(!(condition)) {printf("Deferred material failure at line %u\n",(unsigned)__LINE__);goto done;}}while(0)
    w->width=320;w->raster_height=height;
    w->raster_suppressed=w->atmosphere.enabled=w->atmosphere.active=0;
    w->target_materials=w->terrain;
    uint32_t random=23;
    for(unsigned trial=0;trial<12;++trial) {
        uint8_t *materials=w->target_materials;
        w->target_indices=trial%4==2?materials:trial%4==3?unaligned+1:w->indices;
        uint8_t *display=w->target_indices;
        memset(materials,0x8a,bytes+1);memset(display,0x95,bytes+1);
        CHECK_MATERIAL(native_material_begin(w));
        for(unsigned at=0;at<bytes;) {
            unsigned count=173+(at&63u);
            if(count>bytes-at)count=bytes-at;
            const unsigned colour=(at>>7)&(trial?15u:13u);
            CHECK_MATERIAL(native_material_background(materials+at,count,colour));
            memset(expected+at,(int)colour,count);at+=count;
        }
        for(unsigned row=0;row<height;++row) {
            for(unsigned n=0;n<1+(row+trial)%9;++n) {
                random=random*1664525u+1013904223u;
                const unsigned first=(random>>16)%320;
                random=random*1664525u+1013904223u;
                unsigned last=first+1+(random>>16)%90;
                if(last>320)last=320;
                native_material_map_row(row,first,last);
                for(unsigned x=first;x<last;++x)expected[row*320+x]|=2;
            }
        }
        int32_t left[145],right[145];
        int drawn=0;
        for(unsigned row=0;row<height;++row) {
            random=random*1664525u+1013904223u;
            left[row]=(int32_t)(random>>16)*2-20000;
            random=random*1664525u+1013904223u;
            right[row]=(int32_t)(random>>16)*2-20000;
            const int32_t lo=left[row]<right[row]?left[row]:right[row];
            const int32_t hi=left[row]<right[row]?right[row]:left[row];
            for(unsigned x=0;x<320;++x) {
                const int32_t centre=(int32_t)(256*x+128);
                if(lo<=centre && hi>=centre) {
                    expected[row*320+x]|=2;drawn=1;
                }
            }
        }
        CHECK_MATERIAL(native_material_map_edges(left,right,0,height-1)==drawn);
        /* Restart within each 16-row poll block and exercise success,
         * empty spans, complete coverage and complex merge fallbacks. */
        for(unsigned pass=0;pass<24;++pass) {
            const unsigned first_y=pass*5u%height,last_y=first_y+(pass%19u);
            if(last_y>=height)continue;
            drawn=0;
            for(unsigned y=first_y;y<=last_y;++y) {
                random=random*1664525u+1013904223u;
                left[y]=(int32_t)(random>>16)*2-24000;
                random=random*1664525u+1013904223u;
                right[y]=(pass%3u==0)?left[y]-1:(int32_t)(random>>16)*2-24000;
                const int32_t lo=left[y]<right[y]?left[y]:right[y];
                const int32_t hi=left[y]<right[y]?right[y]:left[y];
                for(unsigned x=0;x<320;++x) {
                    const int32_t centre=(int32_t)(256*x+128);
                    if(lo<=centre && hi>=centre) {expected[y*320+x]|=2;drawn=1;}
                }
            }
            CHECK_MATERIAL(native_material_map_edges(left,right,first_y,last_y)==drawn);
        }
        native_material_map_full_rows(30,48);
        for(unsigned at=30*320;at<48*320;++at)expected[at]|=2;
        CHECK_MATERIAL(native_material_contains_rect(30,47,0,320));
        if(!trial)for(unsigned n=0;n<512;++n) {
            random=random*1664525u+1013904223u;
            const unsigned first_y=(random>>16)%height,last_y=first_y+(random&7u);
            if(last_y>=height)continue;
            random=random*1664525u+1013904223u;
            const unsigned first=(random>>16)%320,last=first+1+(random&31u);
            if(last>320)continue;
            if(native_material_contains_rect(first_y,last_y,first,last))
                for(unsigned y=first_y;y<=last_y;++y)for(unsigned x=first;x<last;++x)
                    CHECK_MATERIAL(expected[320*y+x]&2u);
        }
        if(trial%4==1) {
            native_material_sync();
            CHECK_MATERIAL(!native_material_publish(w));
            for(unsigned at=0;at<bytes;++at)CHECK_MATERIAL(display[at]==0x95);
        } else {
            CHECK_MATERIAL(native_material_publish(w));
            CHECK_MATERIAL(!memcmp(display,expected,bytes));
        }
        CHECK_MATERIAL(!memcmp(materials,expected,bytes));
        CHECK_MATERIAL(materials[bytes]==(display==materials?0x95:0x8a));
        CHECK_MATERIAL(display[bytes]==0x95);
    }
    /* Force the masked-row owner, then exercise every coverage byte on
     * aligned runs and across every possible background transition. */
    for(unsigned mode=0;mode<3;++mode)for(unsigned bank=0;bank<2;++bank) {
        uint8_t *materials=w->target_materials;
        w->target_indices=mode==2?materials:mode==1?unaligned+1:w->indices;
        uint8_t *display=w->target_indices;
        memset(materials,0x8a,bytes+1);memset(display,0x95,bytes+1);
        CHECK_MATERIAL(native_material_begin(w));
        for(unsigned row=0;row<height;++row) {
            const unsigned pattern=(bank*128+row)%256;
            const unsigned split=128+(pattern&7u),base=pattern&15u,other=(base+5)&15u;
            const unsigned at=row*320;
            CHECK_MATERIAL(native_material_background(materials+at,split,base));
            CHECK_MATERIAL(native_material_background(materials+at+split,320-split,other));
            memset(expected+at,base,split);memset(expected+at+split,other,320-split);
            for(unsigned x=0;x<30;x+=10) {
                native_material_map_row(row,x,x+1);expected[at+x]|=2;
            }
            for(unsigned bit=0;bit<8;++bit)if(pattern&(128u>>bit)) {
                native_material_map_row(row,64+bit,65+bit);expected[at+64+bit]|=2;
                native_material_map_row(row,128+bit,129+bit);expected[at+128+bit]|=2;
            }
            native_material_map_row(row,159,225);
            for(unsigned x=159;x<225;++x)expected[at+x]|=2;
            CHECK_MATERIAL(native_material_contains_rect(row,row,159,225));
            CHECK_MATERIAL(native_material_contains_rect(row,row,158,225)==!!(expected[at+158]&2u));
            CHECK_MATERIAL(native_material_contains_rect(row,row,159,226)==!!(expected[at+225]&2u));
            for(unsigned bit=0;bit<8;++bit)
                CHECK_MATERIAL(native_material_contains_rect(row,row,64+bit,65+bit)==!!(expected[at+64+bit]&2u));
        }
        int first_y=0,last_y=(int)height-1;
        CHECK_MATERIAL(!native_material_uncovered_rows(&first_y,&last_y,159,225));
        for(unsigned bit=0;bit<8;++bit) {
            first_y=0;last_y=(int)height-1;
            int top=first_y,bottom=last_y;
            while(top<=bottom && (expected[320u*(unsigned)top+64u+bit]&2u))++top;
            while(bottom>top && (expected[320u*(unsigned)bottom+64u+bit]&2u))--bottom;
            int found=native_material_uncovered_rows(&first_y,&last_y,64+bit,65+bit);
            CHECK_MATERIAL(found==(top<=bottom));
            if(found)CHECK_MATERIAL(first_y==top && last_y==bottom);
        }
        if(mode==0) {native_material_sync();CHECK_MATERIAL(display[0]==0x95);}
        else {CHECK_MATERIAL(native_material_publish(w));CHECK_MATERIAL(!memcmp(display,expected,bytes));}
        CHECK_MATERIAL(!memcmp(materials,expected,bytes));
        CHECK_MATERIAL(materials[bytes]==(display==materials?0x95:0x8a));
        CHECK_MATERIAL(display[bytes]==0x95);
    }
    /* A mask formed by three disjoint intervals can later become one
     * continuous span or a full row. Other rows retain mixed words. */
    w->target_indices=w->indices;
    CHECK_MATERIAL(native_material_begin(w));
    CHECK_MATERIAL(native_material_background(w->target_materials,bytes,4));
    memset(expected,4,bytes);
    for(unsigned y=0;y<3;++y) {
        const unsigned start=y*16u,end=320-y*16u;
        native_material_map_row(y,start,start+32);
        native_material_map_row(y,start+64,start+96);
        native_material_map_row(y,start+128,start+160);
        for(unsigned k=0;k<3;++k)memset(expected+320*y+start+k*64,6,32);
        if(y<2) {
            native_material_map_row(y,start+32,start+64);
            native_material_map_row(y,start+96,start+128);
            native_material_map_row(y,start+160,end);
            memset(expected+320*y+start,6,end-start);
        } else {
            native_material_map_row(y,173,189);
            memset(expected+320*y+173,6,16);
        }
    }
    CHECK_MATERIAL(native_material_publish(w));
    CHECK_MATERIAL(!memcmp(w->target_materials,expected,bytes));
    CHECK_MATERIAL(!memcmp(w->target_indices,expected,bytes));
    CHECK_MATERIAL(native_material_begin(w));
    memset(w->target_materials,0x7f,bytes);
    CHECK_MATERIAL(native_material_background(w->target_materials,223,4));
    CHECK_MATERIAL(!native_material_publish(w));
    native_material_sync();
    for(unsigned at=0;at<bytes;++at)CHECK_MATERIAL(w->target_materials[at]==(at<223?4:0x7f));
    passed=1;
done:
    native_material_sync();
    free(unaligned);free(expected);free(w);
#undef CHECK_MATERIAL
    if(passed)printf("Deferred terrain: material/pixel publication, disjoint and overlapping spans, alias and early synchronization passed\n");
    return passed;
}
static int bcd_check(void) {
    static const uint32_t places[]={10000000u,1000000u,100000u,10000u,1000u,100u,10u,1u};
    uint32_t random=0x92f34611u;
    for(unsigned trial=0;trial<8192;++trial) {
        random=random*1664525u+1013904223u;
        uint32_t value=trial<4096?trial:random;
        const uint32_t input=value;
        uint32_t packed=0;
        for(unsigned i=0;i<8;++i)while(value>=places[i]) {
            value-=places[i];packed+=1u<<(28-4*i);
        }
        if(to_packed_bcd(input)!=packed)return 0;
        uint32_t decoded=0;
        for(unsigned i=0;i<8;++i)decoded+=((random>>(28-4*i))&15u)*places[i];
        native_game_image.display_value_bcd=random;unpack_display_value();
        if(native_game_image.display_value!=decoded)return 0;
    }
    puts("Cockpit BCD: 8192 packed and unpacked values passed");
    return 1;
}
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
    if(!render_word_kernels()) {puts("Storage: render word kernel mismatch");return 20;}
    puts("Storage: 1040 varied-length copy/equality checks and 512 ground/map/XYZ transform cases passed");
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
#if (defined(FA18_AMIGA_RTG040) || defined(FA18_AMIGA_FAST_CORE)) && defined(__GNUC__)
    if(!timer_gate_check()) {puts("Cooperative timer gate mismatch");return 20;}
    puts("Cooperative timer: empty, ready, overdue and rebinding cases passed");
    if(!material_check() || !bcd_check() || !mask_edge_check())return 20;
    extern int native_canvas_general_scan_check(void);
    if(!native_canvas_general_scan_check()) {puts("General material edge mismatch");return 20;}
    puts("General material edges: 1024 directed row sets and unchanged overflow fallbacks passed");
#if defined(FA18_AMIGA_RTG060)
    extern int native_panel_fill_check(void);
    if(!native_panel_fill_check()) {puts("Dirty panned cockpit fill mismatch");return 20;}
    puts("Cockpit side fills: 512 colour, alignment and independent page cases passed");
    extern int native_terrain_horizon_repair_check(void);
    if(!native_terrain_horizon_repair_check()) {puts("Sea horizon fringe mismatch");return 20;}
    puts("Sea horizon fringe: fourteen level, banked and inverted material/display comparisons passed");
    extern int native_record_local_rotation_check(void);
    if(!native_record_local_rotation_check()) {puts("Local rotation reuse mismatch");return 20;}
    puts("Local rotation: 256 exact cached, changed-camera and invalidation cases passed");
    extern int native_clip_compact_projection_check(void);
    if(!native_clip_compact_projection_check()) {puts("Compact reused projection mismatch");return 20;}
    extern int native_postflight_bcd_check(void);
    if(!native_postflight_bcd_check()) {puts("Tape BCD adjustment mismatch");return 20;}
    puts("Tape BCD: 32768 packed add/subtract cases passed");
    extern int native_clip_stream_check(void);
    if(!native_clip_stream_check())return 20;
    extern int native_clip_uniform_check(void);
    if(!native_clip_uniform_check()) {puts("Unshifted clip classification mismatch");return 20;}
    puts("Unshifted clip classification: 4096 exact directed and wrapped cases passed");
    extern int native_clip_uniform_publication_check(void);
    if(!native_clip_uniform_publication_check()) {puts("Uniform clip state publication mismatch");return 20;}
    puts("Uniform clip state publication: 1024 exact state/gap cases passed");
    puts("Compact reused projection: 4096 exact whole/fractional vertices passed");
#endif
#endif
    native_storage_bind(NULL);free(b);free(a);
    puts("Storage: 4096 mixed-width checks, odd addresses, bank endpoints and owner rebinding passed");
    return 0;
}
