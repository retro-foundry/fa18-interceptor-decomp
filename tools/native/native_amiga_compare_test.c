/* Compile the actual comparison body with portable big-endian loads. Native
 * checks additionally call the linked memcmp through a volatile pointer. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#ifdef COMPARE_NATIVE
#include "platform/runtime_memory.h"
#include "platform/amiga_memory.h"
static int (*volatile compare_function)(const void *,const void *,size_t)=memcmp;
#else
#include "platform/amiga_memory.c"
#define compare_function amiga_compare_bytes
#endif
static int sign(int x){return (x>0)-(x<0);}
static int oracle(const volatile uint8_t *a,const volatile uint8_t *b,size_t n){
    for(size_t i=0;i<n;++i)if(a[i]!=b[i])return a[i]<b[i]?-1:1;return 0;
}
static uint8_t a[1056],b[1056];
static int check(void){
    const unsigned lengths[]={0,1,2,3,4,5,7,8,15,16,31,32,33,63,64,65,127,128,129,255,256,257,1023,1024,1025};unsigned cases=0;
    for(unsigned x=0;x<8;++x)for(unsigned y=0;y<8;++y)for(unsigned k=0;k<sizeof lengths/sizeof *lengths;++k){
        unsigned n=lengths[k];for(unsigned i=0;i<sizeof a;++i){a[i]=(uint8_t)(i*37u+0x80u);b[i]=0xa5;}
        for(unsigned i=0;i<n;++i)b[y+i]=a[x+i];
        if(compare_function(a+x,b+y,n) || compare_function(a+x,a+x,n))return 20;++cases;
        for(unsigned at=0;at<n;++at){
            if(n>16 && at!=0 && at!=n/2 && at!=n-1)continue;
            uint8_t saved=b[y+at];b[y+at]^=0x80;
            if(sign(compare_function(a+x,b+y,n))!=oracle(a+x,b+y,n) || sign(compare_function(b+y,a+x,n))!=oracle(b+y,a+x,n))return 20;
            b[y+at]=saved;cases+=2;
        }
        for(unsigned i=0;i<sizeof a;++i)if(a[i]!=(uint8_t)(i*37u+0x80u))return 20;
        for(unsigned i=0;i<y;++i)if(b[i]!=0xa5)return 20;
        for(unsigned i=y+n;i<sizeof b;++i)if(b[i]!=0xa5)return 20;
    }
    printf("%u byte comparisons: equal/self, alignments, tails, first/middle/last differences, unsigned order and guards passed\n",cases);return 0;
}
#ifdef COMPARE_NATIVE
static int entry(int argc,char **argv){(void)argc;(void)argv;return check();}
long __stack=262144;
int main(int argc,char **argv){return native_amiga_fast_main(entry,argc,argv);}
#else
int main(void){return check();}
#endif
