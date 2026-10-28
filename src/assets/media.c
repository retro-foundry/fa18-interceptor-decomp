#include "assets/media.h"
#include "assets/sha256.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#ifdef _WIN32
#include <windows.h>
#elif defined(FA18_AMIGA)
#include "platform/file_io.h"
#else
#include <dirent.h>
#include <unistd.h>
#ifdef __APPLE__
#include <mach-o/dyld.h>
#endif
#endif
typedef struct { const char *sha256,*name; } DiskVersion;
static const DiskVersion versions[]={
#include "assets/adf_versions.inc"
};
typedef struct { const char *path; size_t size; const char *sha256; } GameResource;
static const GameResource game_resources[]={
#include "assets/media_resources.inc"
};
uint8_t *fa18_media_read_executable(const AmigaOfs *disk,size_t *size) {
    static const char *const names[]={"F-18 Interceptor","interceptor","snail","x1"};
    for(size_t i=0;i<sizeof names/sizeof names[0];++i) {
        uint8_t *exe=amiga_ofs_read(disk,names[i],size);
        if(exe) return exe;
    }
    if(size) *size=0;
    return NULL;
}
int fa18_media_resources_match(const AmigaOfs *disk) {
    size_t size=0; uint8_t *config=amiga_ofs_read(disk,"config",&size);
    int match=config && size==78;
    free(config);
    if(!match) return 0;
    for(size_t i=0;i<sizeof game_resources/sizeof game_resources[0];++i) {
        const GameResource *resource=&game_resources[i];
        uint8_t *bytes=amiga_ofs_read(disk,resource->path,&size);
        if(!bytes || size!=resource->size) match=0;
        else {
            char hash[65]; amiga_sha256_hex(bytes,size,hash);
            match=!strcmp(hash,resource->sha256);
        }
        free(bytes);
        if(!match) return 0;
    }
    return 1;
}
void fa18_media_inspect(const AmigaOfs *disk,const void *executable,size_t size,FA18MediaInfo *info) {
    memset(info,0,sizeof *info); info->ofs=1; info->version="unlisted disk image";
    amiga_sha256_hex(disk->image,disk->size,info->disk_sha256);
    if (executable) amiga_sha256_hex(executable,size,info->executable_sha256);
    /* These are the verified standard-layout executables. The native port
     * loads their data but does not execute their differing 68000 instructions. */
    info->supported=executable && size==331232 &&
        (!strcmp(info->executable_sha256,"d7301e20958548f9b5f1ba744f8ff91fef476306c220eb886e7c90bac2802ffa") ||
         !strcmp(info->executable_sha256,"6615cc0f124da8479917e862450cc3adf61ead68594bb6496060e539e4421d68") ||
         !strcmp(info->executable_sha256,"a9ffea29a917b6042b9474d5256dbc385705cbe7124cc34f44c42bcdebc76889") ||
         !strcmp(info->executable_sha256,"34c79e005eedbf07289ed66a22b8269d1efa4bbff4dd57a6d96bb3e8cec796b9") ||
         !strcmp(info->executable_sha256,"0c3cb1b81efde14150878930cb1242c24aec132322704c3ab51934c909b64a0f") ||
         !strcmp(info->executable_sha256,"38b6e1f331460aa4939690173d95c38b105d1d089226359a4c8655052ea29ab5") ||
         !strcmp(info->executable_sha256,"e34cba0e0b7a21712807f4f63ffa9a32cf53b4cd87f3cdf55c7e93e66f0dc59c"));
    if(info->supported) info->supported=fa18_media_resources_match(disk);
    for (size_t i=0;i<sizeof versions/sizeof versions[0];++i)
        if (!strcmp(info->disk_sha256,versions[i].sha256)) { info->version=versions[i].name; break; }
}
int fa18_media_probe(const char *path,FA18MediaInfo *info) {
    AmigaOfs disk={0};
    if (amiga_ofs_open(&disk,path)) {
        size_t size=0; uint8_t *exe=fa18_media_read_executable(&disk,&size);
        fa18_media_inspect(&disk,exe,size,info); free(exe); amiga_ofs_close(&disk); return 1;
    }
    /* Retain identity for recognized images that this OFS reader cannot open. */
    FILE *f=fopen(path,"rb"); if (!f) return 0;
    long size; uint8_t *data=NULL; int ok=0;
    if (!fseek(f,0,SEEK_END) && (size=ftell(f))>=0 && size<=16*1024*1024 &&
        !fseek(f,0,SEEK_SET) && (data=malloc((size_t)size+1)) && fread(data,1,(size_t)size,f)==(size_t)size) {
        AmigaOfs raw={data,(size_t)size}; fa18_media_inspect(&raw,NULL,0,info); info->ofs=0; ok=1;
    }
    free(data); if (fclose(f)) ok=0; return ok;
}
#ifdef FA18_AMIGA
typedef struct { const char *directory;char *path;size_t capacity;char *hash; } MediaScan;
#endif
