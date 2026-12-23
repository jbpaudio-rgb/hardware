#include "../chaos_dsp.h"
#include <cstdio>
#include <cstdlib>
#include <vector>
static uint32_t sd = 12345;
static float R() { sd ^= sd << 13; sd ^= sd >> 17; sd ^= sd << 5; return (sd >> 8) / 16777216.f; }
int main(int c, char **a)
{
    using namespace chaos; static float dl[kDelay], dr[kDelay], gb[kGrain]; static Engine e; Params &p = e.p; int k = 1, n = atoi(a[k++]);
    int mode = atoi(a[k++]); p.type = atoi(a[k++]); p.speed = atof(a[k++]); p.slew = atof(a[k++]); p.osc2 = atoi(a[k++]); int wire = atoi(a[k++]); p.wamt = atof(a[k++]); p.mut = atof(a[k++]); p.destroy = atoi(a[k++]);
    p.vol = .8f; p.on = true; e.rndHook = R; e.Init(dl, dr, gb, 1); p.mode = mode; p.wire = wire; e.pw = -1; for(int i = 0; i < 8; i++) p.v[i] = atof(a[k++]);
    std::vector<float> o(n * 2); float L[48], Q[48];
    for(int i = 0; i + 48 <= n; i += 48) { e.Process(nullptr, nullptr, L, Q, 48); for(int j = 0; j < 48; j++) { o[(i + j) * 2] = L[j]; o[(i + j) * 2 + 1] = Q[j]; } }
    fwrite(o.data(), 4, o.size(), stdout);
}
