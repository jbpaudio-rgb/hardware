// Les 4 boucles d'usine (MENU, SONS), calculees au moment de les charger. Memes recettes que le simulateur.
#pragma once
#include "engine.h"
namespace gu
{
constexpr int kFactory = kRate * 8;
static const char *const kSons[4] = {"BOITE MUSIQUE", "VOIX", "GUITARE", "TAMBOURS"};
class Factory
{
  public:
    // m : memoire de travail, 2 x kFactory float. out : la boucle, en 16 bits
    void Make(int n, float *m, Fr *out, uint32_t seed)
    {
        m_ = m; sd_ = seed | 1; pn_ = 0; for(int i = 0; i < 2 * kFactory; i++) m[i] = 0;
        if(n == 0) Box(); else if(n == 1) Choir(); else if(n == 2) Guitar(); else Drums();
        float k = .001f; for(int i = 0; i < 2 * kFactory; i++) k = fmaxf(k, fabsf(m[i])); k = .8f * kQ / k; for(int i = 0; i < kFactory; i++) out[i] = {(int16_t)lrintf(m[2 * i] * k), (int16_t)lrintf(m[2 * i + 1] * k)};
    }
  private:
    float *m_ = nullptr; uint32_t sd_ = 1; int pn_ = 0; float gl_ = 1, gr_ = 1; int o_ = 0;
    float N() { sd_ = sd_ * 1664525u + 1013904223u; return (int32_t)sd_ * (1 / 2147483648.f); }
    static float Hz(float m) { return 440 * powf(2, (m - 69) / 12); }
    void At(float t, bool mid = false) { static const float P[6] = {.5f, -.5f, .2f, -.7f, .7f, -.2f}; const float p = mid ? 0 : P[pn_++ % 6]; gl_ = fminf(1, 1 - p); gr_ = fminf(1, 1 + p); o_ = (int)(t * kRate); }
    void Put(int i, float y) { int j = o_ + i; while(j >= kFactory) j -= kFactory; m_[2 * j] += y * gl_; m_[2 * j + 1] += y * gr_; }
    void Ping(float hz, float amp, float dec, int n) // sinus amorti, par rotation
    {
        const float w = kTau * hz / kRate, rho = expf(-dec / kRate), c = cosf(w) * rho, s = sinf(w) * rho; float x = amp, y = 0;
        for(int i = 0; i < n; i++) { Put(i, y * fminf(1, i * (400.f / kRate))); const float t = x * c - y * s; y = x * s + y * c; x = t; }
    }
    void Box()
    {
        static const uint8_t k[16] = {76, 83, 79, 86, 88, 83, 81, 74, 76, 79, 83, 91, 88, 86, 79, 81}; const int n = (int)(2.6f * kRate);
        for(int i = 0; i < 16; i++) { At(i * .5f + (i % 3 == 2 ? .03f : 0)); const float f = Hz(k[i]); Ping(f, .2f, 2.2f, n); Ping(f * 2.76f, .09f, 6, n / 2); Ping(f * 5.4f, .04f, 14, n / 5); }
    }
    void Choir()
    {
        static const uint8_t c[4][3] = {{50, 57, 62}, {53, 60, 65}, {48, 55, 64}, {50, 57, 65}}; static const uint16_t V[4][3] = {{700, 1150, 2600}, {320, 850, 2400}, {420, 2000, 2700}, {600, 1000, 2500}}; static const float a[3] = {1, .6f, .3f};
        for(int i = 0; i < 4; i++)
        {
            At(i * 2.f); float f[3], c1[3], c2[3], g[3], z[3][2] = {}; for(int q = 0; q < 3; q++) { f[q] = Hz(c[i][q]); const float r = expf(-kTau / 2 * (70 + q * 35) / kRate); c1[q] = 2 * r * cosf(kTau * V[i][q] / kRate); c2[q] = r * r; g[q] = (1 - r) * .9f; }
            for(int k = 0; k < (int)(2.3f * kRate); k++)
            {
                const float t = k / (float)kRate; float s = 0, o = 0; for(int q = 0; q < 3; q++) { const float p = f[q] * (1 + .004f * Sn((t * 33 + q) / kTau)) * t + q * .3f; s += (p - (int)p) * 2 - 1; }
                for(int q = 0; q < 3; q++) { const float v = s * g[q] + c1[q] * z[q][0] - c2[q] * z[q][1]; z[q][1] = z[q][0]; z[q][0] = v; o += v * a[q]; }
                Put(k, o * .13f * fminf(1, fminf(t * 5, (2.3f - t) * 3.4f)));
            }
        }
    }
    void Guitar()
    {
        static const uint8_t k[16] = {40, 52, 59, 64, 67, 64, 59, 52, 45, 52, 57, 60, 64, 60, 57, 52}; static float q[640];
        for(int i = 0; i < 16; i++)
        {
            const int n = (int)(kRate / Hz(k[i]) + .5f); float lp = 0; for(int j = 0; j < n; j++) { lp += (N() - lp) * .45f; q[j] = lp; }
            At(i * .5f); int j = 0; for(int t = 0; t < (int)(2.4f * kRate); t++) { const float o = q[j]; const int z = j + 1 >= n ? 0 : j + 1; q[j] = (q[j] + q[z]) * .4985f; j = z; Put(t, o * .55f); }
        }
    }
    void Drums()
    {
        for(int i = 0; i < 32; i++)
        {
            const float T = i * .25f; const int b = i % 16; At(T, true);
            if(b == 0 || b == 3 || b == 6 || b == 10) for(int k = 0; k < (int)(.6f * kRate); k++) { const float t = k / (float)kRate; Put(k, .75f * Sn(48 * t + 9 * (1 - expf(-28 * t))) * expf(-7 * t)); }
            if(i % 8 == 4) for(int k = 0; k < (int)(.4f * kRate); k++) { const float t = k / (float)kRate; Put(k, .3f * (N() * expf(-15 * t) + Sn(1180 / kTau * t) * expf(-22 * t))); }
            float z = 0; const float d = i % 4 == 2 ? 14 : 55; for(int k = 0; k < (int)(.35f * kRate); k++) { const float x = N(), o = x - z; z = x; Put(k, o * .1f * expf(-d * k / kRate)); }
        }
    }
};
}
