#include <cstdio>
#include <cstdint>
void tch(const void*); 
#define TOUCHMEM(p) tch(p);
#include "../nocturne.h"
#include "../mems.h"
static uint32_t tag[128][4];static uint32_t ag[128][4];static uint32_t T;static long ms,ma,ac; static bool in(const void*p,const void*b,size_t n){return (char*)p>=(char*)b&&(char*)p<(char*)b+n;}
void tch(const void*p){ uint32_t A; bool sd=true; using namespace noc; auto off=[&](const void*b){return (uint32_t)((char*)p-(char*)b);};
 if(in(p,gl_,sizeof gl_))A=0xC0000000+off(gl_);else if(in(p,gr_,sizeof gr_))A=0xC0100000+off(gr_);else if(in(p,al_,sizeof al_))A=0xC0200000+off(al_);else if(in(p,ar_,sizeof ar_))A=0xC0220000+off(ar_);else if(in(p,fd_,sizeof fd_)){A=0x24000000+off(fd_);sd=false;}else return; ac++;
 uint32_t l=A>>5,s=l&127;int v=0;for(int i=0;i<4;i++){if(tag[s][i]==l){ag[s][i]=++T;return;}if(ag[s][i]<ag[s][v])v=i;} tag[s][v]=l;ag[s][v]=++T;(sd?ms:ma)++; }
static noc::Eng E; int main(){ static float l[48],r[48];const float P3[3][2]={{.2f,.5f},{.5f,.7f},{.8f,.9f}};
 for(int m=0;m<NM;m++)for(int t=0;t<2;t++){noc::rng=0x12345678;E.init(48000);E.all(MV[m]);if(t)E.touch(P3,3);long w1=0,w2=0;double s1=0,s2=0;for(int k=0;k<6000;k++){ms=ma=0;E.process(l,r,48);if(k>2000){s1+=ms;s2+=ma;if(ms>w1)w1=ms;if(ma>w2)w2=ma;}} printf("%-10s %d doigts  defauts/ech SDRAM moy %.1f pire %.1f  SRAM moy %.1f pire %.1f\n",MN[m],t*3,s1/4000/48,w1/48.,s2/4000/48,w2/48.);}}
