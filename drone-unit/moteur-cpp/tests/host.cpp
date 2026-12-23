#include <cstdio>
#include <cstdlib>
#include "../nocturne.h"
#include "../mems.h"
static noc::Eng E; int main(int c,char**v){ int m=atoi(v[1]),sec=atoi(v[2]); FILE*f=fopen(v[3],"wb"); E.init(48000); E.all(MV[m]); static float l[48],r[48]; const float P3[3][2]={{.2f,.5f},{.5f,.7f},{.8f,.9f}};
 for(int b=0;b<sec*1000;b++){ if(b==sec*500)E.touch(P3,3); if(b==sec*750)E.touch(P3,0); E.process(l,r,48); for(int i=0;i<48;i++){float o[2]={l[i],r[i]};fwrite(o,4,2,f);} } fclose(f);} 
