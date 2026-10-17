#include "platform/amiga.h"
#include "platform/amiga_memory.h"
#include <string.h>
int prefix_worker(unsigned,int);
static int probe_main(int argc,char **argv){NativeAmigaClock c={0};if(argc>2 || !native_amiga_clock_open(&c))return 20;int result=prefix_worker(c.frequency,argc==2 && !strcmp(argv[1],"bad"));native_amiga_clock_close(&c);return result;}
long __stack=262144;
int main(int argc,char **argv){return native_amiga_fast_main(probe_main,argc,argv);}
