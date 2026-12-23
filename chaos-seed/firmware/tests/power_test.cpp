// g++ -O2 -o t tests/power_test.cpp && ./t
#include "../power.h"
#include <cstdio>
#include <cstdlib>
using namespace chaos;
static int bad = 0;
#define OK(c) do { if(!(c)) { printf("ECHEC ligne %d : %s\n", __LINE__, #c); bad++; } } while(0)
int main()
{
    { Power p; p.Boot(false); uint32_t t = 0; for(; t < 2000; t++) { p.Tick(false, t); OK(!p.open); } for(; t < 2010; t++) p.Tick(false, t); OK(p.open && p.on && !p.asleep);
      const uint32_t o = t; int off = 0; for(; t < o + 600; t++) { off += p.Tick(true, t) == -1; if(p.asleep) OK(!p.open); if(t < o + 270) OK(p.open); } OK(off == 1 && p.asleep && !p.open && !p.on);
      const uint32_t w = t; int up = 0; for(; t < w + 200; t++) { up += p.Tick(false, t) == 1; if(t < w + 80) OK(!p.open); } OK(up == 1 && p.open && p.on && !p.asleep); }
    { Power p; p.Boot(true); uint32_t t = 0; for(; t < 5000; t++) { p.Tick(true, t); OK(!p.open && p.asleep && !p.on); } for(; t < 5200; t++) p.Tick(false, t); OK(p.open && p.on); }
    { Power p; p.Boot(true); uint32_t t = 0; for(; t < 500; t++) p.Tick(true, t); for(; t < 2000; t++) { p.Tick(false, t); OK(!p.open); } for(; t < 2010; t++) p.Tick(false, t); OK(p.open); }
    { Power p; p.Boot(false); uint32_t t = 0; for(; t < 3000; t++) p.Tick(false, t); for(int k = 0; k < 400; k++, t++) { OK(p.Tick(k / 7 & 1, t) == 0); OK(p.on && p.open); } } // rebonds
    // au hasard, et passage de l'horloge par zero : jamais ouvert en veille, et l'etat finit par suivre la switch
    srand(1); Power p; p.Boot(false); uint32_t t = 0; for(; t < 3000; t++) p.Tick(false, t); 
    for(int k = 0; k < 20000; k++) { const bool c = rand() & 1; const int n = rand() % 500; for(int i = 0; i < n; i++, t++) { p.Tick(c, t); if(p.asleep) OK(!p.open && !p.on); } for(int i = 0; i < 400; i++, t++) p.Tick(c, t); OK(p.on == !c && p.asleep == c && p.open == !c); }
    { Power q; q.Boot(false); uint32_t u = 0; for(; u < 3000; u++) q.Tick(false, u); u = 0xFFFFFF00u; q.Tick(false, u); for(int i = 0; i < 1000; i++, u++) q.Tick(true, u); OK(q.asleep); for(int i = 0; i < 1000; i++, u++) q.Tick(false, u); OK(q.open); }
    printf("power : %d echec\n", bad); return bad != 0;
}
