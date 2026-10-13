#include "platform/file_io.h"
#include "platform/amiga_os.h"
#include <dos/dos.h>
#include <dos/dosextens.h>
#include <proto/dos.h>
int native_file_mkdir(const char *path) {
    BPTR lock=CreateDir((STRPTR)path);
    if(lock) {UnLock(lock);return 1;}
    return IoErr()==ERROR_OBJECT_EXISTS;
}
int native_file_missing(const char *path) {
    BPTR lock=Lock((STRPTR)path,ACCESS_READ);
    if(lock) {UnLock(lock);return 0;}
    return IoErr()==ERROR_OBJECT_NOT_FOUND;
}
int native_file_info(const char *path,NativeFileInfo *info) {
    BPTR lock=Lock((STRPTR)path,ACCESS_READ);if(!lock) return 0;
    struct FileInfoBlock *fib=AllocDosObject(DOS_FIB,NULL);int ok=0;
    if(fib) {
        ok=Examine(lock,fib)!=0;
        if(ok && info) *info=(NativeFileInfo){(uint32_t)fib->fib_Size,fib->fib_DirEntryType>0};
        FreeDosObject(DOS_FIB,fib);
    }
    UnLock(lock);return ok;
}
int native_file_enumerate(const char *path,NativeFileEntry entry,void *context) {
    BPTR lock=Lock((STRPTR)path,ACCESS_READ);if(!lock) return 1;
    struct FileInfoBlock *fib=AllocDosObject(DOS_FIB,NULL);int ok=0;
    if(fib && Examine(lock,fib)) {
        ok=1;
        if(fib->fib_DirEntryType>0) {
            while(ExNext(lock,fib)) {
                const NativeFileInfo info={(uint32_t)fib->fib_Size,fib->fib_DirEntryType>0};
                if(!entry(context,fib->fib_FileName,&info)) {ok=0;break;}
            }
            if(ok && IoErr()!=ERROR_NO_MORE_ENTRIES) ok=0;
        }
    }
    if(fib) FreeDosObject(DOS_FIB,fib);UnLock(lock);return ok;
}
intptr_t native_file_open(const char *path,int create) {
    BPTR file=Open((STRPTR)path,create?MODE_NEWFILE:MODE_OLDFILE);
    return file?(intptr_t)file:-1;
}
int native_file_close(intptr_t file) {return Close((BPTR)file)!=0;}
int32_t native_file_transfer(intptr_t file,void *bytes,int32_t length,int writing) {
    return writing?Write((BPTR)file,bytes,length):Read((BPTR)file,bytes,length);
}
NativeFileOffset native_file_seek(intptr_t file,int32_t offset,int32_t mode) {
    if(Seek((BPTR)file,offset,mode==-1?OFFSET_BEGINNING:mode?OFFSET_END:OFFSET_CURRENT)<0) return -1;
    return Seek((BPTR)file,0,OFFSET_CURRENT);
}
