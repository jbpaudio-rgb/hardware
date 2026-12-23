#define BIGMEM __attribute__((section(".big")))
#define MIDMEM __attribute__((section(".big")))
#include "../nocturne.h"
#include "../mems.h"
#include <stdio.h>
extern "C" { extern uint32_t _sd,_ed,_ld,_sb,_eb,_st; int main(); void rst(); 
static int sh(int op,const void*a){register int r0 asm("r0")=op;register const void*r1 asm("r1")=a;asm volatile("bkpt 0xAB":"+r"(r0):"r"(r1):"memory");return r0;}
void hf(){sh(4,"FAULT\n");sh(0x18,(void*)0x20026);for(;;);} }
__attribute__((section(".vec"),used)) void* const vec[16]={&_st,(void*)rst,(void*)hf,(void*)hf,(void*)hf,(void*)hf,(void*)hf};
extern "C" void rst(){ *(volatile uint32_t*)0xE000ED88|=0xF<<20; asm("dsb;isb"); uint32_t*s=&_ld,*d=&_sd;while(d<&_ed)*d++=*s++;for(d=&_sb;d<&_eb;)*d++=0; main(); sh(0x18,(void*)0x20026);}
extern "C" { void* _sbrk(int n){static char*h=(char*)0x20200000;char*p=h;h+=n;return p;} int _write(int,char*,int){return 0;} int _read(int,char*,int){return 0;} int _close(int){return 0;} int _lseek(int,int,int){return 0;} int _fstat(int,void*){return 0;} int _isatty(int){return 1;} void _exit(int){for(;;);} int _kill(int,int){return 0;} int _getpid(){return 1;} void _fini(){} void _init(){} void*__dso_handle; }
#define ST ((volatile uint32_t*)0xE000E010)
static noc::Eng E; __attribute__((noinline)) void bloc(float*l,float*r){E.process(l,r,48);}
int main(){ static float l[48],r[48]; char b[200]; const float P3[3][2]={{.2f,.5f},{.5f,.7f},{.8f,.9f}}; ST[1]=0xFFFFFF;ST[2]=0;ST[0]=5;
#ifdef TRACE
 E.init(48000);E.all(MV[TRACE]);E.touch(P3,3);for(int i=0;i<TRB;i++)bloc(l,r); return 0;
#else
 for(int m=0;m<NM;m++){ noc::rng=0x12345678; E.init(48000);E.all(MV[m]); double sum[2]={0,0};uint32_t mx[2]={0,0};int n[2]={0,0};
  for(int k=0;k<9000;k++){ if(k==5000){E.touch(P3,3);} int j=k>=5000; uint32_t a=ST[2];bloc(l,r);uint32_t c=(a-ST[2])&0xFFFFFF; if(k%5000<1000)continue; sum[j]+=c;n[j]++;if(c>mx[j])mx[j]=c;}
  snprintf(b,200,"%-12s instr/ech moyen %5d pire bloc %5d | 3 doigts %5d pire %5d\n",MN[m],(int)(sum[0]/n[0]*40/48),(int)(mx[0]*40/48),(int)(sum[1]/n[1]*40/48),(int)(mx[1]*40/48)); sh(4,b);} 
#endif
}
