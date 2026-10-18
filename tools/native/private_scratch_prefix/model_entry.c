#include "platform/amiga.h"
#include "platform/amiga_memory.h"
#include "platform/runtime_memory.h"
#include "render/chunky.h"
#include "render/widescreen.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int native_capture_case(NativeFrontend *,NativeChunky *,NativeWidescreen *,const uint8_t *,const uint8_t *,unsigned,unsigned,unsigned,int);
static unsigned char *read_file(const char *root,unsigned which,const char *suffix,unsigned *bytes){char path[512];sprintf(path,"%s/case%u.%s",root,which,suffix);FILE *f=fopen(path,"rb");if(!f)return NULL;if(fseek(f,0,SEEK_END)){fclose(f);return NULL;}long n=ftell(f);rewind(f);if(n<=0 || n>2*1024*1024){fclose(f);return NULL;}unsigned char *p=malloc((size_t)n);if(!p || fread(p,1,(size_t)n,f)!=(size_t)n){free(p);fclose(f);return NULL;}fclose(f);*bytes=(unsigned)n;return p;}
static int probe_main(int argc,char **argv){
 if(argc!=4 && argc!=5)return 20;int result=20,opened=0,attached=0;NativeAmigaClock clock={0};char error[256];
 NativeFrontend *g=calloc(1,sizeof *g);NativeChunky *o=calloc(1,sizeof *o);NativeWidescreen *w=calloc(1,sizeof *w);
 if(!g||!o||!w||!native_amiga_clock_open(&clock))goto done;
 if(!native_frontend_open(g,argv[1],argv[2],error,sizeof error)){puts(error);goto done;}opened=1;native_chunky_attach(g,o,w,g);attached=1;o->defer_publication=1;native_frontend_start_demo(g);
 for(unsigned n=0;n<2;++n){unsigned nr=0,np=0;uint8_t *ram=read_file(argv[3],n,"ram",&nr),*packet=read_file(argv[3],n,"packet",&np);
  if(!ram||!packet||nr!=0x100000){free(ram);free(packet);goto done;}int status=native_capture_case(g,o,w,ram,packet,np,clock.frequency,n,argc==5?(!strcmp(argv[4],"SOURCE")?2:1):0);free(ram);free(packet);if(status)goto done;
 }
 result=0;
done:
 native_canvas_bind(NULL);if(attached)native_chunky_detach(o);if(opened)native_frontend_close(g);native_storage_bind(NULL);native_amiga_clock_close(&clock);free(w);free(o);free(g);return result;
}
long __stack=262144;
int main(int argc,char **argv){return native_amiga_fast_main(probe_main,argc,argv);}
