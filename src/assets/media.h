#ifndef FA18_ROMFREE_MEDIA_H
#define FA18_ROMFREE_MEDIA_H
#include "assets/ofs.h"
typedef struct {
    char disk_sha256[65],executable_sha256[65];
    const char *version;
    int ofs,supported;
} FA18MediaInfo;
void fa18_media_inspect(const AmigaOfs *,const void *executable,size_t size,FA18MediaInfo *);
/* The disk's config and game resources are the verified ones (no executable needed). */
int fa18_media_resources_match(const AmigaOfs *);
uint8_t *fa18_media_read_executable(const AmigaOfs *,size_t *size);
int fa18_media_probe(const char *path,FA18MediaInfo *);
#endif
