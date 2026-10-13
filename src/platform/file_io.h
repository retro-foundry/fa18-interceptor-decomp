#ifndef FA18_FILE_IO_H
#define FA18_FILE_IO_H
#include <stdint.h>
#ifdef FA18_AMIGA
typedef int32_t NativeFileOffset;
#else
typedef int64_t NativeFileOffset;
#endif
/* Save overlay operations shared by the host and native AmigaOS backends.
 * seek returns the resulting offset; its mode is -1 begin, 0 current, 1 end. */
typedef struct { uint32_t size; int directory; } NativeFileInfo;
typedef int (*NativeFileEntry)(void *context,const char *name,const NativeFileInfo *info);
int native_file_mkdir(const char *path);
int native_file_missing(const char *path);
int native_file_info(const char *path,NativeFileInfo *info);
int native_file_enumerate(const char *path,NativeFileEntry entry,void *context);
intptr_t native_file_open(const char *path,int create);
int native_file_close(intptr_t file);
int32_t native_file_transfer(intptr_t file,void *bytes,int32_t length,int writing);
NativeFileOffset native_file_seek(intptr_t file,int32_t offset,int32_t mode);
#endif
