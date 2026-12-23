// Son + interface ensemble : 10 minutes de gestes au hasard, avec un signal en entree.
#include "../ui.h"
#include <chrono>
using namespace chaos;
static float a[kDelay], b[kDelay], g[kGrain];
int main()
{
    static Engine e; static Ui u; u.Init(7); e.Init(a, b, g, 11); srand(5); u.Volume(1, 0, false);
    float il[48], ir[48], l[48], r[48], pk = 0; int nan = 0; double worst = 0; auto t0 = std::chrono::steady_clock::now(); double dsp = 0;
    for(uint32_t t = 0; t < 600000; t++)
    {
        if(t % 40 == 0) switch(rand() % 8) { case 0: case 1: u.Turn(rand() % 8, rand() % 11 - 5, t); break; case 2: u.Touch(1 << (rand() % 12), t); break; case 3: u.Touch(0, t); break; case 4: u.MenuTurn(rand() % 5 - 2, t); break; case 5: u.MenuPress(t); break; case 6: u.Push(rand() % 8, rand() & 1, t); break; default: u.MenuBack(); }
        for(int i = 0; i < 48; i++) il[i] = ir[i] = (rand() % 2000 - 1000) / 1000.f;
        u.Follow(e); e.p = u.p; const auto q = std::chrono::steady_clock::now(); e.Process(il, ir, l, r, 48); const double d = std::chrono::duration<double>(std::chrono::steady_clock::now() - q).count(); dsp += d; (void)worst;
        for(int i = 0; i < 48; i++) { for(float x : {l[i], r[i]}) { if(!(x == x)) nan++; if(fabsf(x) > pk) pk = fabsf(x); } }
    }
    (void)t0; printf("10 min : NaN %d, crete %.3f, redemarrages %d, calcul %.2f %% d'un coeur de ce serveur\n", nan, pk, e.resets, dsp / 6);
    return nan || pk > 1.0f;
}
