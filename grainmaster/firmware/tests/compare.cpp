// Rejoue le scenario de compare.js avec le moteur du firmware
#include "../engine.h"
#include <cstdio>
#include <string>
#include <vector>
using namespace gu;
static std::vector<float> Load(std::string f) { FILE *h = fopen(f.c_str(), "rb"); fseek(h, 0, 2); std::vector<float> v(ftell(h) / 4); rewind(h); if(fread(v.data(), 4, v.size(), h) != v.size()) abort(); fclose(h); return v; }
static Fr A[kMax], B[kMax]; static float ec[kEcho][2]; static Engine E;
int main(int, char **a)
{
    const std::string d = a[1]; auto src = Load(d + "/src.f32"), par = Load(d + "/par.f32"); FILE *o = fopen((d + "/cpp.f32").c_str(), "wb"); double ph = 0; float I[48], J[48], l[48], r[48];
    for(size_t k = 0; k + 1 < par.size();)
    {
        auto f = [&] { return par[k++]; }; Params p; for(auto &x : p.v) x = f(); for(auto &q : p.D) for(auto &x : q) x = f(); for(auto &x : p.mr) x = f(); p.vol = f(); p.touch = f(); for(auto &x : p.ms) x = f(); for(auto &x : p.by) x = f();
        p.env = f(); p.gch = f(); p.gam = f(); p.mon = f(); p.mono = f(); p.on = f(); p.freeze = f(); p.play = f(); p.scat = f(); p.stut = f(); const int fresh = f(), sec = f(), c = f();
        if(fresh) { E.~Engine(); new(&E) Engine; E.Init(A, B, ec, 1); E.SetBlock(48); const int n = src.size() / 2; for(int i = 0; i < n; i++) A[i] = {(int16_t)lrintf(src[2 * i] * kQ), (int16_t)lrintf(src[2 * i + 1] * kQ)}; E.Prepare(n); E.Command(C_LOADED); }
        E.p = p; if(c) E.Command((Cmd)c);
        for(int q = 0; q < sec * 1000; q++) { for(int i = 0; i < 48; i++) { ph += 330 / 48000.; I[i] = .3 * sin(6.2831853 * ph); J[i] = .2 * sin(6.2831853 * ph * 1.5); } E.Process(I, J, l, r, 48); for(int i = 0; i < 48; i++) { fwrite(l + i, 4, 1, o); fwrite(r + i, 4, 1, o); } }
    }
    fclose(o); printf("reparations %u\n", E.heals);
}
