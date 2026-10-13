/* Host-only authoring: floating point and colour searches never enter the game. */
#include "render/atmosphere.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
/* Flight palette at C084D0, checked against the loaded disk by the scene
 * regression. These sixteen colour definitions are asset metadata. */
static const unsigned flight_rgb4[16]={0x000,0x800,0x888,0x111,0x151,0x447,0x036,0x444,0x555,0xd92,0x666,0x030,0x333,0x777,0x777,0x333};
static double smooth(double t) {return t*t*(3-2*t);}
static unsigned byte(double v) {return v<0?0:v>255?255:(unsigned)floor(v+0.5);}
static void array(FILE *f,const char *type,const char *name,const char *shape,const unsigned *v,unsigned n) {
    fprintf(f,"const %s %s%s = {\n",type,name,shape);
    for(unsigned i=0;i<n;++i) fprintf(f,"%u%s%s",v[i],i+1==n?"":",",i%16==15?"\n":" ");
    fputs("\n};\n",f);
}
static unsigned slot(double angle,const double angles[64]) {
    unsigned s=0;while(s<63 && angle>(angles[s]+angles[s+1])*0.5) ++s;return s;
}
static unsigned fractional_slot(double angle,const double angles[64]) {
    unsigned s=0;while(s<63 && angle>=angles[s+1]) ++s;
    if(s==63) return 63*256;
    return s*256+(unsigned)floor(256*(angle-angles[s])/(angles[s+1]-angles[s])+0.5);
}
int main(int argc,char **argv) {
    if(argc<2 || argc>3) {fputs("gen_atmosphere OUTPUT.c [half_visibility_metres]\n",stderr);return 1;}
    const double half=argc==3?strtod(argv[2],NULL):15000;
    if(!(half>=1000 && half<=100000)) return 1;
    FILE *f=fopen(argv[1],"wb");if(!f) return 1;
    fputs("/* Generated artistic daytime profile, not original game data. */\n#include \"render/atmosphere.h\"\n",f);
    const double pi=acos(-1.0),horizon[3]={48,52,54},mid[3]={25,39,52},upper[3]={12,26,44};
    const double heights[6]={0,20000,35000,50000,70000,100000};
    const double bright[6]={256,205,145,90,24,3},widths[6]={90,55,35,18,9,5};
    double angles[64];for(unsigned s=0;s<64;++s) angles[s]=90*pow(s/63.0,1.55);
    unsigned sky[101*64*3],rgb[256]={0},fog[32*256],distance[4096],angle[721],density[160],sine[4097],inverse[1024];
    unsigned world[16*16],sun[257],horizon_sun[4097],sun_threshold[32*32],families[16],unique=0;
    for(unsigned a=0;a<101;++a) {
        unsigned k=0;const double h=a*1000;while(k<4 && h>heights[k+1]) ++k;
        const double t=(h-heights[k])/(heights[k+1]-heights[k]);
        const double b=bright[k]+t*(bright[k+1]-bright[k]),w=widths[k]+t*(widths[k+1]-widths[k]);
        for(unsigned s=0;s<64;++s) {
            const double e=angles[s],u=e<14?smooth(e/14):smooth(fmin(1,(e-14)/56));
            const double dim=1-(1-b/256)*smooth(fmin(1,e/w));
            for(unsigned c=0;c<3;++c) {
                const double base=e<14?horizon[c]+u*(mid[c]-horizon[c]):mid[c]+u*(upper[c]-mid[c]);
                sky[(a*64+s)*3+c]=byte(base*dim*255/63); /* AGA: eight-bit channels. */
            }
        }
    }
    for(unsigned i=0;i<16;++i) {
        const unsigned v=flight_rgb4[i];rgb[i]=(((v>>8)&15)*17u<<16)|(((v>>4)&15)*17u<<8)|((v&15)*17u);
    }
    rgb[ATM_WORLD_HAZE]=(byte(horizon[0]*255/63)<<16)|(byte(horizon[1]*255/63)<<8)|byte(horizon[2]*255/63);
    rgb[ATM_SUN_HAZE]=(255u<<16)|(230u<<8)|179u;
    /* The flight palette has fourteen distinct materials: share duplicate
     * families, leaving room for five interior colours in two sun banks. */
    for(unsigned base=0;base<16;++base) {
        unsigned earlier=0;while(earlier<base && rgb[earlier]!=rgb[base]) ++earlier;
        families[base]=earlier<base?families[earlier]:unique++;
    }
    if(ATM_WORLD_FIRST+unique*2*(ATM_FOG_STEPS-1)>ATM_WORLD_HAZE) {
        fprintf(stderr,"Atmosphere requires %u world colours; palette has room for %u\n",
            unique*2*(ATM_FOG_STEPS-1),ATM_WORLD_HAZE-ATM_WORLD_FIRST);
        fclose(f);return 1;
    }
    for(unsigned base=0;base<16;++base) for(unsigned bank=0;bank<2;++bank) {
        for(unsigned step=0;step<8;++step) {
            const unsigned code=step|(bank?ATM_SUN_BIT:0);
            unsigned index=base;
            if(step>=ATM_FOG_STEPS) index=bank?ATM_SUN_HAZE:ATM_WORLD_HAZE;
            else if(step) {
                index=ATM_WORLD_FIRST+(bank*unique+families[base])*(ATM_FOG_STEPS-1)+step-1;
                const double t=step/(double)ATM_FOG_STEPS;unsigned colour=0;
                for(unsigned c=0;c<3;++c) {
                    const unsigned shift=16-8*c;
                    const double start=(rgb[base]>>shift)&255,end=(rgb[bank?ATM_SUN_HAZE:ATM_WORLD_HAZE]>>shift)&255;
                    colour=(colour<<8)|byte(start+(end-start)*t);
                }
                rgb[index]=colour;
            }
            world[base*16+code]=index;
        }
    }
    for(unsigned level=0;level<32;++level) for(unsigned i=0;i<256;++i) {
        unsigned result=i;
        if(level && i<16) {
            if(level==31) result=ATM_WORLD_HAZE;
            else {
                double best=0;
                for(unsigned c=0;c<3;++c) {
                    const unsigned shift=16-8*c;
                    const double delta=(((rgb[ATM_WORLD_HAZE]>>shift)&255)-(double)((rgb[i]>>shift)&255))*level/31.0;
                    best+=delta*delta;
                }
                for(unsigned choice=1;choice<=ATM_FOG_STEPS;++choice) {
                    const unsigned candidate=world[i*16+choice];
                    double error=0;
                    for(unsigned c=0;c<3;++c) {
                        const unsigned shift=16-8*c;
                        const double start=(rgb[i]>>shift)&255,end=(rgb[ATM_WORLD_HAZE]>>shift)&255;
                        const double target=start+(end-start)*level/31.0;
                        const double delta=target-((rgb[candidate]>>shift)&255);error+=delta*delta;
                    }
                    if(error<best) {best=error;result=candidate;}
                }
            }
        }
        fog[level*256+i]=result;
    }
    for(unsigned i=0;i<4096;++i) distance[i]=(unsigned)floor(4096*(1-pow(2,-(double)i*64/half))+0.5);
    /* First optical metre producing each displayed fog level. Hardware fills
     * sine ranges at these six boundaries, avoiding 4096 per-altitude divides. */
    fprintf(f,"const uint32_t atm_ground_distance_threshold[ATM_FOG_STEPS]={");
    for(unsigned level=1;level<=ATM_FOG_STEPS;++level) {
        unsigned metres=0;
        for(;;++metres) {
            const unsigned bin=metres>>6,part=metres&63u;
            const unsigned value=bin>=4095?distance[4095]:
                (distance[bin]*(64-part)+distance[bin+1]*part+32)>>6;
            if(((value*ATM_FOG_STEPS+2048u)>>12)>=level) break;
        }
        fprintf(f,"%s%uu",level>1?",":"",metres);
    }
    fprintf(f,"};\n");
    for(unsigned i=0;i<721;++i) angle[i]=slot(i/8.0,angles);
    for(unsigned i=0;i<4097;++i) sine[i]=fractional_slot(asin(i/4096.0)*180/pi,angles);
    for(unsigned i=0;i<160;++i) density[i]=(unsigned)floor(256*exp(-(double)i*256/8000.0)+0.5);
    for(unsigned i=0;i<1024;++i) inverse[i]=i<256?65535:(unsigned)floor(65535*sqrt(256.0/i)+0.5);
    /* Quilez's directional fog lobe is authored offline, not evaluated with
     * pow()/normalise() in the renderer. C2EC90's fixed yellow circle provides
     * its world direction (-8192,14336,-8192); no simulation state is added. */
    const double length=sqrt(8192.0*8192*2+14336.0*14336);
    fprintf(f,"const int16_t atm_sun_direction[3]={%d,%d,%d};\n",
        (int)lround(-8192*256/length),(int)lround(14336*256/length),(int)lround(-8192*256/length));
    for(unsigned i=0;i<=256;++i) sun[i]=(unsigned)lround(256*pow(i/256.0,8));
    for(unsigned i=0;i<=4096;++i) {
        const double e=asin(i/4096.0)*180/pi,t=fmax(0,1-e/8);
        horizon_sun[i]=(unsigned)lround(256*t*t);
    }
    static const unsigned bayer[4][4]={{0,8,2,10},{12,4,14,6},{3,11,1,9},{15,7,13,5}};
    for(unsigned y=0;y<32;++y) for(unsigned x=0;x<32;++x) {
        const unsigned sx=(x+(x>>2))&7u,sy=(y+(y>>2))&7u;
        sun_threshold[y*32+x]=(bayer[sy>>1][sx>>1]*4+bayer[sy&1][sx&1]/4)*4+2;
    }
    array(f,"uint8_t","atm_sky_rgb","[101][64][3]",sky,101*64*3);
    array(f,"uint32_t","atm_fixed_rgb","[256]",rgb,256);
    array(f,"uint8_t","atm_fog_map","[32][256]",fog,32*256);
    array(f,"uint16_t","atm_distance_fog","[4096]",distance,4096);
    array(f,"uint8_t","atm_angle_slot","[721]",angle,721);
    array(f,"uint16_t","atm_sine_slot","[4097]",sine,4097);
    array(f,"uint16_t","atm_density","[160]",density,160);
    array(f,"uint16_t","atm_inverse_norm","[1024]",inverse,1024);
    array(f,"uint8_t","atm_world_colour","[16][16]",world,16*16);
    array(f,"uint16_t","atm_sun_strength","[257]",sun,257);
    array(f,"uint16_t","atm_horizon_sun","[4097]",horizon_sun,4097);
    array(f,"uint8_t","atm_sun_threshold","[32][32]",sun_threshold,32*32);
    return fclose(f)!=0;
}
