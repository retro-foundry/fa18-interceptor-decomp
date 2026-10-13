#ifndef FA18_VIEW_MATRIX32_H
#define FA18_VIEW_MATRIX32_H
#include <stdint.h>

/* Rendering matrices use Q8 coefficients. Large zoom/shear matrices discard
 * a common power of two before cofactors, keeping the determinant within
 * signed 32 bits. Ordinary rotations retain every input bit. */
static inline int32_t native_view_cofactors32(const int16_t matrix[9],int32_t adj[9],unsigned *shift) {
    int32_t m[9];for(unsigned i=0;i<9;++i) m[i]=matrix[i];
    *shift=0;
    for(;;) {
        int large=0;for(unsigned i=0;i<9;++i) large|=m[i]>512 || m[i]<-512;
        if(!large) break;
        for(unsigned i=0;i<9;++i) m[i]/=2;++*shift;
    }
    adj[0]=m[4]*m[8]-m[5]*m[7];adj[1]=m[2]*m[7]-m[1]*m[8];adj[2]=m[1]*m[5]-m[2]*m[4];
    adj[3]=m[5]*m[6]-m[3]*m[8];adj[4]=m[0]*m[8]-m[2]*m[6];adj[5]=m[2]*m[3]-m[0]*m[5];
    adj[6]=m[3]*m[7]-m[4]*m[6];adj[7]=m[1]*m[6]-m[0]*m[7];adj[8]=m[0]*m[4]-m[1]*m[3];
    return m[0]*adj[0]+m[1]*adj[3]+m[2]*adj[6];
}
static inline void native_view_normal32(const int16_t matrix[9],int32_t normal[3]) {
    int32_t adj[9];unsigned shift;const int32_t det=native_view_cofactors32(matrix,adj,&shift);
    for(unsigned i=0;i<3;++i) normal[i]=det<0?-adj[3+i]:adj[3+i];
    for(;;) {
        int large=0;for(unsigned i=0;i<3;++i) large|=normal[i]>16384 || normal[i]<-16384;
        if(!large) break;
        for(unsigned i=0;i<3;++i) normal[i]/=2;
    }
}
#endif
