#include "platform/host_compat.h"
#include "assets/hunk_format.h"
#include "assets/abi_13.h"
#include <stdlib.h>
#include <string.h>
#include "platform/file_io.h"
static void word(uint8_t *p,uint16_t v) { p[0]=(uint8_t)(v>>8); p[1]=(uint8_t)v; }
static uint32_t aligned(uint32_t n) { return (n+7u)&~7u; }
static int add_free(AmigaHostCompat *c,AmigaHostRegion r) {
    if (!r.size) return 1;
    if (c->free_count==sizeof c->free/sizeof *c->free) return 0;
    size_t i=c->free_count++;
    while (i && c->free[i-1].base>r.base) { c->free[i]=c->free[i-1]; --i; }
    c->free[i]=r; return 1;
}
int amiga_host_init(AmigaHostCompat *c,const AmigaGuestMemory *m,const AmigaOfs *disk,
                    const char *save,const AmigaHostRegion *reserved,size_t count) {
    if (!c || !amiga_guest_memory_valid(m) || m->count>8 || !disk || !save ||
        strlen(save)>=sizeof c->save_directory || (!reserved && count)) return 0;
    memset(c,0,sizeof *c); memcpy(c->banks,m->banks,m->count*sizeof *m->banks);
    c->memory=(AmigaGuestMemory){c->banks,m->count}; c->disk=disk; strcpy(c->save_directory,save);
    for (size_t b=0;b<m->count;++b) {
        const AmigaGuestBank *bank=&m->banks[b];
        uint32_t start=aligned(bank->base),end=(bank->base+bank->size)&~7u;
        while (start<end) {
            uint32_t next=end,after=start;
            for (size_t i=0;i<count;++i) {
                if(reserved[i].base>0x1000000u || reserved[i].size>0x1000000u-reserved[i].base) return 0;
                const uint32_t re=reserved[i].base+reserved[i].size;
                uint32_t low=reserved[i].base&~7u;
                if (!reserved[i].size) continue;
                if (low<=start && re>start) { if (re>after) after=aligned((uint32_t)re); }
                else if (low>start && low<next) next=low;
            }
            if (after>start) { start=after; continue; }
            uint32_t attrs=1u|((bank->attributes&AMIGA_MEMORY_CHIP)?2u:4u);
            if (!add_free(c,(AmigaHostRegion){start,next-start,attrs})) return 0;
            start=next;
        }
    }
    return 1;
}
uint32_t amiga_host_alloc(AmigaHostCompat *c,uint32_t size,uint32_t flags) {
    if (!size || size>0xFFFFFFF8 || c->used_count==sizeof c->used/sizeof *c->used) return 0;
    uint32_t n=aligned(size),need=flags&6;
    for (unsigned pass=0;pass<2;++pass) for (size_t i=0;i<c->free_count;++i) {
        AmigaHostRegion *r=&c->free[i];
        if ((r->attributes&need)!=need || r->size<n || (!need && ((r->attributes&4)!=0)!=(pass==0))) continue;
        uint32_t address=r->base; c->used[c->used_count++]=(AmigaHostRegion){address,n,r->attributes};
        r->base+=n; r->size-=n;
        if (!r->size) { memmove(r,r+1,(c->free_count-i-1)*sizeof *r); --c->free_count; }
        if (flags&0x10000) memset(amiga_guest_range(&c->memory,address,n),0,n);
        return address;
    }
    c->error=103; return 0;
}
int amiga_host_free(AmigaHostCompat *c,uint32_t address,uint32_t size) {
    if (!address && !size) return 1;
    for (size_t i=0;i<c->used_count;++i) if (c->used[i].base==address && c->used[i].size==aligned(size)) {
        if (!add_free(c,c->used[i])) return 0;
        c->used[i]=c->used[--c->used_count];
        for (size_t j=1;j<c->free_count;) {
            AmigaHostRegion *left=&c->free[j-1],*right=&c->free[j];
            if (left->base+left->size==right->base && left->attributes==right->attributes) {
                left->size+=right->size; memmove(right,right+1,(c->free_count-j-1)*sizeof *right); --c->free_count;
            } else ++j;
        }
        return 1;
    }
    return 0;
}
static const char *library_names[]={"exec.library","dos.library","graphics.library","intuition.library",
    "potgo.resource","ciaa.resource","ciab.resource","timer.device","input.device","gameport.device",
    "keyboard.device","audio.device"};
/* One mounted volume and a writable overlay. Normalize ASCII names so Amiga
 * case-insensitive save lookups work on both Windows and GNU hosts. */
static int path_name(AmigaHostCompat *c,const char *input,char *out) {
    const char *colon=strchr(input,':');
    if (colon) input=colon+1;
    char joined[512]; const char *directory="";
    if (!colon && c->current_directory) {
        unsigned i=c->current_directory-1;
        if (i>=64 || !c->locks[i].active) { c->error=205; return 0; }
        directory=c->locks[i].path;
    }
    int n=snprintf(joined,sizeof joined,"%s%s%s",directory,*directory?"/":"",input);
    if (n<0 || n>=256 || *joined=='/' || *joined=='\\') { c->error=205; return 0; }
    size_t component=0;
    for (int i=0;i<=n;++i) {
        unsigned char ch=(unsigned char)joined[i];
        if (ch=='\\' || ch==':') { c->error=205; return 0; }
        if (ch=='/' || !ch) {
            size_t length=(size_t)i-component;
            if ((length==2 && joined[component]=='.' && joined[component+1]=='.') ||
                (length==1 && joined[component]=='.') || (!length && ch)) { c->error=205; return 0; }
            component=(size_t)i+1;
        }
        out[i]=(char)(ch>='A' && ch<='Z'?ch+32:ch);
    }
    return 1;
}
static int host_path(AmigaHostCompat *c,const char *name,char *out,size_t size) {
    int n=snprintf(out,size,"%s/%s",c->save_directory,name); return n>=0 && (size_t)n<size;
}
static int directories(char *path) {
    for (size_t i=1;path[i];++i) if (path[i]=='/' || path[i]=='\\') {
        char ch=path[i]; path[i]=0; native_file_mkdir(path); path[i]=ch;
    }
    return 1;
}
static AmigaHostFile *file_handle(AmigaHostCompat *c,uint32_t handle) {
    if (!handle || handle>64 || !c->files[handle-1].active) { c->error=209; return NULL; }
    return &c->files[handle-1];
}
static int materialize(AmigaHostFile *f) {
    f->os_file=native_file_open(f->overlay_path,1);
    if(f->os_file==-1) return 0;
    if(f->size>INT32_MAX || native_file_transfer(f->os_file,f->data,(int32_t)f->size,1)!=(int32_t)f->size ||
       f->position>INT32_MAX || native_file_seek(f->os_file,(int32_t)f->position,-1)<0) {
        native_file_close(f->os_file);f->os_file=-1;return 0;
    }
    f->data=NULL;return 1;
}
int amiga_host_write_file(const char *path,const void *first,size_t first_size,
                          const void *second,size_t second_size) {
    if(first_size>INT32_MAX || second_size>INT32_MAX || (!first && first_size) || (!second && second_size)) return 0;
    intptr_t file=native_file_open(path,1);if(file==-1) return 0;
    int ok=native_file_transfer(file,(void *)first,(int32_t)first_size,1)==(int32_t)first_size;
    if(ok && second_size) ok=native_file_transfer(file,(void *)second,(int32_t)second_size,1)==(int32_t)second_size;
    if(!native_file_close(file)) ok=0;return ok;
}
uint32_t amiga_host_open_preallocated(AmigaHostCompat *c,const char *input,int32_t mode,
                                    const char *binding,const uint8_t *original,size_t size) {
    char name[256],host[1024];
    if(!original || size>INT32_MAX || !path_name(c,input,name) || strcmp(name,binding) ||
       !host_path(c,name,host,sizeof host)) {c->error=205;return 0;}
    if(mode!=1004 && mode!=1005 && mode!=1006) {c->error=115;return 0;}
    unsigned index;for(index=0;index<64 && c->files[index].active;++index) {}
    if(index==64) {c->error=103;return 0;}
    AmigaHostFile *f=&c->files[index];memset(f,0,sizeof *f);
    f->preallocated=1;strcpy(f->overlay_path,host);
    f->os_file=native_file_open(host,mode==1006);
    if(f->os_file==-1) {
        /* Match MODE_OLDFILE's existing ADF lookup; creation happens only on
         * the original write path, never merely because a pilot starts. */
        if(mode==1006) {c->error=205;return 0;}
        f->data=(uint8_t *)original;f->size=size;
        if(mode==1004 && !materialize(f)) {c->error=205;return 0;}
    }
    f->active=1;c->error=0;return index+1;
}
int amiga_host_file_close(AmigaHostCompat *c,uint32_t handle) {
    AmigaHostFile *f=file_handle(c,handle); if (!f) return 0;
    if(f->preallocated) {
        int ok=f->os_file==-1 || native_file_close(f->os_file);
        memset(f,0,sizeof *f);c->error=ok?0:209;return ok;
    }
    int ok=!f->file || fclose(f->file)==0; free(f->data); memset(f,0,sizeof *f); c->error=ok?0:209; return ok;
}
int32_t amiga_host_read(AmigaHostCompat *c,uint32_t h,void *buffer,int32_t length) {
    AmigaHostFile *f=file_handle(c,h); if (!f || length<0) { c->error=115; return -1; }
    if(f->preallocated && f->os_file!=-1) {
        int32_t n=native_file_transfer(f->os_file,buffer,length,0);if(n<0) c->error=209;return n;
    }
    if (f->file) { size_t n=fread(buffer,1,(size_t)length,f->file); if (ferror(f->file)) { c->error=209; return -1; } return (int32_t)n; }
    size_t n=(size_t)length; if (n>f->size-f->position) n=f->size-f->position;
    if (n) memcpy(buffer,f->data+f->position,n);
    f->position+=n; return (int32_t)n;
}
int32_t amiga_host_write(AmigaHostCompat *c,uint32_t h,const void *buffer,int32_t length) {
    AmigaHostFile *f=file_handle(c,h); if (!f || length<0) { c->error=209; return -1; }
    if (!length) return 0;
    if (f->read_only) { c->error=223; return -1; }
    if(f->preallocated) {
        if(f->os_file==-1 && !materialize(f)) {c->error=209;return -1;}
        int32_t n=native_file_transfer(f->os_file,(void *)buffer,length,1);if(n<0) c->error=209;return n;
    }
    /* MODE_OLDFILE means an existing file, not a read-only handle. The game
     * opens its log with 1005 and writes it in place. Materialize ADF bytes
     * only at the first write, keeping reads and the original disk untouched. */
    if (!f->file && f->data) {
        directories(f->overlay_path);
        FILE *overlay=fopen(f->overlay_path,"wb+");
        if (!overlay || fwrite(f->data,1,f->size,overlay)!=f->size ||
            fseek(overlay,(long)f->position,SEEK_SET)) {
            if (overlay) fclose(overlay);
            c->error=209; return -1;
        }
        f->file=overlay; free(f->data); f->data=NULL;
    }
    if (!f->file || fseek(f->file,0,SEEK_CUR)) { c->error=209; return -1; }
    size_t n=fwrite(buffer,1,(size_t)length,f->file); if (ferror(f->file)) { c->error=209; return -1; } return (int32_t)n;
}
uint32_t amiga_host_lock(AmigaHostCompat *c,const char *input) {
    char name[256],host[1024]; AmigaOfsEntry entry; NativeFileInfo info;
    if (!path_name(c,input,name) || !host_path(c,name,host,sizeof host)) return 0;
    if (!native_file_info(host,&info) && !amiga_ofs_find(c->disk,name,&entry)) { c->error=205; return 0; }
    for (unsigned i=0;i<64;++i) if (!c->locks[i].active) {
        c->locks[i].active=1; strcpy(c->locks[i].path,name); c->error=0; return i+1;
    }
    c->error=103; return 0;
}
int amiga_host_unlock(AmigaHostCompat *c,uint32_t lock) {
    if (!lock) return 1;
    if (lock>64 || !c->locks[lock-1].active) { c->error=205; return 0; }
    free(c->locks[lock-1].entries); memset(&c->locks[lock-1],0,sizeof c->locks[lock-1]); return 1;
}
static void fill_fib(uint8_t *fib,const AmigaOfsEntry *entry) {
    memset(fib,0,260);
    amiga_store_be32(fib,entry->block); amiga_store_be32(fib+4,(uint32_t)entry->type);
    snprintf((char *)fib+8,108,"%s",entry->name);
    amiga_store_be32(fib+116,entry->protection); amiga_store_be32(fib+120,(uint32_t)entry->type);
    amiga_store_be32(fib+124,entry->size); amiga_store_be32(fib+128,(entry->size+487)/488);
    amiga_store_be32(fib+132,entry->days); amiga_store_be32(fib+136,entry->minutes);
    amiga_store_be32(fib+140,entry->ticks); snprintf((char *)fib+144,80,"%s",entry->comment);
}
int amiga_host_info(AmigaHostCompat *c,uint32_t lock,uint8_t *info,size_t size) {
    if (!info || (lock && (lock>64 || !c->locks[lock-1].active)) || size<36) { c->error=205; return 0; }
    uint32_t blocks=(uint32_t)(c->disk->size/512),used=blocks;
    if (blocks>=4) {
        const uint8_t *root=c->disk->image+(blocks/2)*512;
        uint32_t bitmap=amiga_be32(root+316);
        if (bitmap<blocks && blocks<=4066 && bitmap) {
            const uint8_t *bits=c->disk->image+bitmap*512;
            for (uint32_t block=2;block<blocks;++block)
                if (amiga_be32(bits+4+((block-2)/32)*4)&(1u<<((block-2)%32))) --used;
        }
    }
    memset(info,0,36);
    amiga_store_be32(info+8,82); /* Validated volume with a writable host overlay. */
    amiga_store_be32(info+12,blocks); amiga_store_be32(info+16,used);
    amiga_store_be32(info+20,512); amiga_store_be32(info+24,amiga_be32(c->disk->image));
    amiga_store_be32(info+32,1); c->error=0; return 1;
}
int amiga_host_close(AmigaHostCompat *c) {
    if (!c) return 1;
    int ok=1;
    for (unsigned i=0;i<64;++i) if (c->files[i].active && !amiga_host_file_close(c,i+1)) ok=0;
    for (unsigned i=0;i<64;++i) if (c->locks[i].active) amiga_host_unlock(c,i+1);
    memset(c,0,sizeof *c);
    return ok;
}
