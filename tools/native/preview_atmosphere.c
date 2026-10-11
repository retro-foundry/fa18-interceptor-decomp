#include "render/atmosphere.h"
#include <stdio.h>
#include <math.h>
#include <time.h>
static NativeAtmosphere a;
static uint8_t pixels[320*200],fog[320*200];
static int write_image(const char *directory,const char *name) {
    char path[1024];if(snprintf(path,sizeof path,"%s/%s.ppm",directory,name)>=(int)sizeof path) return 0;
    FILE *f=fopen(path,"wb");if(!f) return 0;
    fprintf(f,"P6\n320 200\n255\n");
    for(unsigned i=0;i<sizeof pixels;++i) {
        const uint32_t c=a.palette[pixels[i]];const uint8_t rgb[3]={(uint8_t)(c>>16),(uint8_t)(c>>8),(uint8_t)c};
        if(fwrite(rgb,1,3,f)!=3) {fclose(f);return 0;}
    }
    return fclose(f)==0;
}
int main(int argc,char **argv) {
    if(argc!=2) {fputs("preview_atmosphere EXISTING_OUTPUT_DIRECTORY\n",stderr);return 1;}
    const int heights[10]={0,20000,35000,50000,70000,100000,35000,70000,35000,35000};
    const char *names[10]={"sky_00000ft_level","sky_20000ft_level","sky_35000ft_level","sky_50000ft_level",
        "sky_70000ft_level","sky_100000ft_level","sky_35000ft_roll45","sky_70000ft_roll45",
        "sky_35000ft_pitchup30","sky_35000ft_pitchdown30"};
    const uint16_t original[32]={0x000,0x800,0x888,0x111,0x151,0x447,0x036,0x444,0x555,0xd92,0x666,0x030,0x333,0x777,0x777,0x333};
    a.enabled=1;
    for(unsigned i=0;i<10;++i) {
        const double roll=(i==6 || i==7)?acos(-1.0)/4:0;
        const double pitch=i==8?-acos(-1.0)/6:i==9?acos(-1.0)/6:0;
        const double c=cos(roll),s=sin(roll),cp=cos(pitch),sp=sin(pitch);
        const int16_t m[9]={(int16_t)lround(256*c),(int16_t)lround(256*s*cp),(int16_t)lround(-256*s*sp),
            (int16_t)lround(-256*s),(int16_t)lround(256*c*cp),(int16_t)lround(-256*c*sp),0,(int16_t)lround(256*sp),(int16_t)lround(256*cp)};
        if(!native_atmosphere_view(&a,320,200,320,160,100,m,heights[i]*1024/5,original)) return 1;
        native_atmosphere_sky(&a,pixels,fog,1);
        for(unsigned p=0;p<sizeof pixels;++p) if(pixels[p]==ATM_WORLD_HAZE || pixels[p]==ATM_SUN_HAZE)
            pixels[p]=native_atmosphere_ground_colour(6,fog[p]);
        if(!write_image(argv[1],names[i])) return 1;
    }
    for(unsigned high=0;high<2;++high) {
        for(unsigned y=0;y<200;++y) for(unsigned x=0;x<320;++x) {
            const uint16_t fog_q12=native_atmosphere_fog_q12(x*40000/319,high?20000:0,0);
            pixels[y*320+x]=native_atmosphere_fog_colour(y/50==0?4:y/50==1?6:y/50==2?7:1,
                fog_q12,(int)x-160,(int)y-100);
        }
        if(!write_image(argv[1],high?"fog_high_altitude_looking_down":"fog_ground_to_40km")) return 1;
    }
    for(int runs=0;runs<2;++runs) {
        clock_t start=clock();for(unsigned i=0;i<500;++i) native_atmosphere_sky(&a,pixels,fog,runs);
        printf("320x200 sky %s: %.3f ms/frame (host CPU clock), state %zu, constant tables %zu bytes\n",
            runs?"runs":"reference",(double)(clock()-start)*1000/CLOCKS_PER_SEC/500,sizeof a,
            sizeof atm_sky_rgb+sizeof atm_fixed_rgb+sizeof atm_fog_map+sizeof atm_distance_fog+
            sizeof atm_angle_slot+sizeof atm_sine_slot+sizeof atm_density+sizeof atm_inverse_norm+
            sizeof atm_sun_direction+sizeof atm_sun_strength+sizeof atm_horizon_sun+
            sizeof atm_world_colour+sizeof atm_sun_threshold);
    }
    const char *directions[4]={"fog_towards_sun","fog_sideways_to_sun","fog_away_from_sun","fog_towards_sun_roll45"};
    for(unsigned direction=0;direction<4;++direction) {
        double forward[3]={atm_sun_direction[0],atm_sun_direction[1],atm_sun_direction[2]};
        if(direction==1) {forward[0]=atm_sun_direction[2];forward[1]=0;forward[2]=-atm_sun_direction[0];}
        if(direction==2) for(unsigned k=0;k<3;++k) forward[k]=-forward[k];
        double length=sqrt(forward[0]*forward[0]+forward[1]*forward[1]+forward[2]*forward[2]);
        for(unsigned k=0;k<3;++k) forward[k]/=length;
        const double horizontal=sqrt(forward[0]*forward[0]+forward[2]*forward[2]);
        const double right[3]={forward[2]/horizontal,0,-forward[0]/horizontal};
        const double up[3]={forward[1]*right[2],forward[2]*right[0]-forward[0]*right[2],-forward[1]*right[0]};
        const double c=direction==3?sqrt(0.5):1,s=direction==3?sqrt(0.5):0;
        int16_t m[9];
        for(unsigned k=0;k<3;++k) {
            m[k]=(int16_t)lround(256*(c*right[k]+s*up[k]));
            m[3+k]=(int16_t)lround(256*(-s*right[k]+c*up[k]));
            m[6+k]=(int16_t)lround(256*forward[k]);
        }
        if(!native_atmosphere_view(&a,320,200,320,160,100,m,1000*1024/5,original)) return 1;
        native_atmosphere_sky(&a,pixels,fog,0);
        for(unsigned y=90;y<200;++y) for(unsigned x=0;x<320;++x) {
            const uint8_t material=y<118?4:y<145?6:y<173?7:1;
            pixels[y*320+x]=native_atmosphere_model_colour(material,
                native_atmosphere_fog_q12(x*100000/319,0,0),fog[y*320+x],(int)x-160,(int)y-100);
        }
        if(!write_image(argv[1],directions[direction])) return 1;
    }
    return 0;
}
