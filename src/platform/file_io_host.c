#include "platform/file_io.h"
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <errno.h>
#ifdef _WIN32
#include <windows.h>
#include <direct.h>
#else
#include <unistd.h>
#include <fcntl.h>
#include <dirent.h>
#endif
int native_file_missing(const char *path) {
#ifdef _WIN32
    if(GetFileAttributesA(path)!=INVALID_FILE_ATTRIBUTES) return 0;
    const DWORD error=GetLastError();return error==ERROR_FILE_NOT_FOUND || error==ERROR_PATH_NOT_FOUND;
#else
    struct stat info;return stat(path,&info)!=0 && errno==ENOENT;
#endif
}
int native_file_mkdir(const char *path) {
#ifdef _WIN32
    return !_mkdir(path) || errno==EEXIST;
#else
    return !mkdir(path,0777) || errno==EEXIST;
#endif
}
int native_file_info(const char *path,NativeFileInfo *info) {
    struct stat value;if(stat(path,&value)) return 0;
    if(info) *info=(NativeFileInfo){(uint32_t)value.st_size,(value.st_mode&S_IFDIR)!=0};
    return 1;
}
static int visit(const char *path,const char *name,NativeFileEntry entry,void *context) {
    if(!strcmp(name,".") || !strcmp(name,"..")) return 1;
    char full[1024];NativeFileInfo info;
    const int n=snprintf(full,sizeof full,"%s/%s",path,name);
    return n>=0 && (size_t)n<sizeof full && native_file_info(full,&info) && entry(context,name,&info);
}
int native_file_enumerate(const char *path,NativeFileEntry entry,void *context) {
    int ok=1;
#ifdef _WIN32
    char pattern[1024];WIN32_FIND_DATAA data;
    if(snprintf(pattern,sizeof pattern,"%s/*",path)>=(int)sizeof pattern) return 0;
    HANDLE handle=FindFirstFileA(pattern,&data);
    if(handle!=INVALID_HANDLE_VALUE) {
        do {if(!visit(path,data.cFileName,entry,context)) {ok=0;break;}} while(FindNextFileA(handle,&data));
        FindClose(handle);
    }
#else
    DIR *handle=opendir(path);
    if(handle) {
        struct dirent *item;
        while((item=readdir(handle))) if(!visit(path,item->d_name,entry,context)) {ok=0;break;}
        closedir(handle);
    }
#endif
    return ok;
}
intptr_t native_file_open(const char *path,int create) {
#ifdef _WIN32
    return (intptr_t)CreateFileA(path,GENERIC_READ|GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,
        NULL,create?CREATE_ALWAYS:OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
#else
    return open(path,O_RDWR|(create?O_CREAT|O_TRUNC:0),0666);
#endif
}
int native_file_close(intptr_t file) {
#ifdef _WIN32
    return CloseHandle((HANDLE)file)!=0;
#else
    return close((int)file)==0;
#endif
}
int32_t native_file_transfer(intptr_t file,void *bytes,int32_t length,int writing) {
#ifdef _WIN32
    DWORD done=0;const int ok=writing?WriteFile((HANDLE)file,bytes,(DWORD)length,&done,NULL):
        ReadFile((HANDLE)file,bytes,(DWORD)length,&done,NULL);
    return ok?(int32_t)done:-1;
#else
    ssize_t done=writing?write((int)file,bytes,(size_t)length):read((int)file,bytes,(size_t)length);
    return done<0?-1:(int32_t)done;
#endif
}
NativeFileOffset native_file_seek(intptr_t file,int32_t offset,int32_t mode) {
#ifdef _WIN32
    LARGE_INTEGER amount,result;amount.QuadPart=offset;
    return SetFilePointerEx((HANDLE)file,amount,&result,mode==-1?FILE_BEGIN:mode?FILE_END:FILE_CURRENT)?result.QuadPart:-1;
#else
    return lseek((int)file,offset,mode==-1?SEEK_SET:mode?SEEK_END:SEEK_CUR);
#endif
}
