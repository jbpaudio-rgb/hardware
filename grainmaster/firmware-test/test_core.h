// GrainMaster : coeur du firmware de test. Aucune dependance materielle, essaye sur ordinateur par tests/core_test.cpp
#pragma once
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include "font5x7.h"
namespace gu
{
enum Page { BILAN, MIRE, SON, ENTREES, GRAINS, COMMANDES, TACTILE, PAGES };
constexpr int   kLoop = 48000 * 4, kGrains = 24;
constexpr float kTau = 6.2831853f;

// ------------------------------------------------ registres : 27 contacts des 9 encodeurs
// Ordre recu : pour chaque puce, D7 d'abord. Rend un mot ou le bit n est le contact n (A, B, bouton de l'encodeur n/3)
inline uint32_t Unshift(uint32_t stream) // bit k de stream = k-ieme bit lu
{
    uint32_t v = 0;
    for(int k = 0; k < 32; k++) if(stream >> k & 1) v |= 1u << (k / 8 * 8 + 7 - k % 8);
    return v;
}
// Les cinq dernieres entrees sont a la masse : sans la carte, la broche tiree vers le haut donne des 1
inline bool BoardOk(uint32_t v) { return (v >> 27) == 0 && v != 0; }

struct Encoders
{
    int      dir = 1, perDetent = 2; // EC11E18 : 18 impulsions, 36 crans
    int      pos[9] = {}; uint32_t sw = 0;
    void Start(uint32_t v) { for(int i = 0; i < 9; i++) { const uint8_t ab = v >> (i * 3) & 3; st_[i] = ab << 2 | ab; } }
    void Scan(uint32_t v)
    {
        static const int8_t q[16] = {0, -1, 1, 0, 1, 0, 0, -1, -1, 0, 0, 1, 0, 1, -1, 0};
        uint32_t s = 0;
        for(int i = 0; i < 9; i++)
        {
            st_[i] = (st_[i] << 2 | (v >> (i * 3) & 3)) & 15; acc_[i] += q[st_[i]] * dir;
            if(acc_[i] >= perDetent) { acc_[i] -= perDetent; pos[i]++; }
            if(acc_[i] <= -perDetent) { acc_[i] += perDetent; pos[i]--; }
            if(!(v >> (i * 3 + 2) & 1)) s |= 1u << i;
        }
        h_[n_] = s; n_ = (n_ + 1) % 3; const uint32_t a = h_[0] & h_[1] & h_[2], o = h_[0] | h_[1] | h_[2];
        sw = (sw | a) & o; // anti-rebond : trois lectures identiques
    }
  private:
    uint8_t st_[9] = {}; int acc_[9] = {}, n_ = 0; uint32_t h_[3] = {};
};

// ------------------------------------------------ son
struct Audio
{
    volatile int   page = BILAN, step = 3; // step : 0 gauche, 1 droite, 2 les deux, 3 silence
    volatile float vol = .5f, inL = 0, inR = 0;
    volatile bool  on = true;
    float scopeL[128] = {}, scopeR[128] = {};
    void Init(float *l, float *r) { l_ = l; r_ = r; }
    // Une boucle de notes pincees, ecrite en SDRAM, pour avoir quelque chose a decouper
    void MakeLoop()
    {
        static const float hz[8] = {220, 330, 440, 277.18f, 659.26f, 440, 554.37f, 329.63f};
        for(int i = 0; i < kLoop; i++) l_[i] = r_[i] = 0;
        for(int k = 0; k < 8; k++)
            for(int i = 0; i < 48000; i++)
            {
                const float t = i / 48000.f, e = expf(-t * 4) * fminf(1, i / 200.f) * fminf(1, (48000 - i) / 2000.f), p = kTau * hz[k] * t;
                const float x = e * .4f * (sinf(p) + .4f * sinf(2 * p) * expf(-t * 5) + .2f * sinf(3.01f * p) * expf(-t * 9)), pan = (k * 3 % 8) / 7.f;
                const int j = (k * kLoop / 8 + i) % kLoop; l_[j] += x * sqrtf(1 - pan); r_[j] += x * sqrtf(pan);
            }
        ready_ = true;
    }
    void Process(const float *a, const float *b, float *l, float *r, int n)
    {
        float pl = inL * .97f, pr = inR * .97f;
        for(int i = 0; i < n; i++)
        {
            const float x = a ? a[i] : 0, y = b ? b[i] : 0; pl = fmaxf(pl, fabsf(x)); pr = fmaxf(pr, fabsf(y));
            if(++div_ >= 4) { div_ = 0; scopeL[sc_] = x; scopeR[sc_] = y; sc_ = (sc_ + 1) & 127; }
            // fondus : jamais de clic en changeant de page
            const bool s = on && page == SON; const int st = step;
            tl_ += ((s && (st == 0 || st == 2) ? 1.f : 0.f) - tl_) * .0008f; tr_ += ((s && (st == 1 || st == 2) ? 1.f : 0.f) - tr_) * .0008f;
            gg_ += ((on && page == GRAINS ? 1.f : 0.f) - gg_) * .0004f; v_ += (vol - v_) * .002f;
            ph_ += 440 / 48000.f; if(ph_ >= 1) ph_ -= 1;
            const float t = sinf(kTau * ph_) * .5f; float gl = 0, gr = 0;
            if(gg_ > .0005f && ready_) Grains(gl, gr);
            l[i] = Clip((t * tl_ + gl * gg_) * v_); r[i] = Clip((t * tr_ + gr * gg_) * v_);
        }
        inL = pl; inR = pr;
    }
  private:
    struct Gr { bool on = false; float p = 0, d = 1, w = 0, dw = 0, l = 0, r = 0; } g_[kGrains];
    float *l_ = nullptr, *r_ = nullptr, tl_ = 0, tr_ = 0, gg_ = 0, v_ = 0, ph_ = 0, head_ = 0; int div_ = 0, sc_ = 0, wait_ = 0; uint32_t sd_ = 1; bool ready_ = false;
    float Rnd() { sd_ = sd_ * 1664525u + 1013904223u; return (sd_ >> 8) / 16777216.f; }
    static float Clip(float x) { return x > .9f ? .9f : x < -.9f ? -.9f : x; }
    void Grains(float &ol, float &orr)
    {
        head_ += .35f; if(head_ >= kLoop) head_ -= kLoop;
        if(--wait_ <= 0)
        {
            wait_ = 900 + (int)(Rnd() * 900);
            for(auto &g : g_)
            {
                if(g.on) continue;
                static const float d[5] = {1, 1, .5f, 2, 1.5f}; const float pan = Rnd();
                g.on = true; g.d = d[(int)(Rnd() * 4.999f)]; g.p = head_ + Rnd() * 6000; if(g.p >= kLoop) g.p -= kLoop;
                g.w = 0; g.dw = 1 / (4000 + Rnd() * 14000); g.l = sqrtf(1 - pan) * .45f; g.r = sqrtf(pan) * .45f; break;
            }
        }
        for(auto &g : g_) if(g.on)
        {
            const int i = (int)g.p, j = i + 1 >= kLoop ? 0 : i + 1; const float f = g.p - i, w = 4 * g.w * (1 - g.w), e = w * w;
            ol += (l_[i] + (l_[j] - l_[i]) * f) * e * g.l; orr += (r_[i] + (r_[j] - r_[i]) * f) * e * g.r;
            g.p += g.d; if(g.p >= kLoop) g.p -= kLoop; g.w += g.dw; if(g.w >= 1) g.on = false;
        }
    }
};

// ------------------------------------------------ ecran 128 x 64
struct State
{
    const char *daisy = "SEED"; int mem = -1; // Mo bons, -1 : pas encore teste
    int memPct = 0; bool board = false, touch[3] = {}, sleep = false; uint16_t pads[3] = {}; float vol = 0; int cpu = 0; int sd = 0; // sd : 0 pas de carte, 1 bonne, 2 erreur
   
};
struct Screen
{
    uint8_t fb[1024] = {}; // une page de 8 lignes a la fois, comme la puce
    void Clear() { memset(fb, 0, sizeof fb); }
    void Px(int x, int y, bool on = true) { if((unsigned)x > 127 || (unsigned)y > 63) return; uint8_t &b = fb[y / 8 * 128 + x], m = 1 << (y & 7); b = on ? b | m : b & ~m; }
    bool Get(int x, int y) const { return fb[y / 8 * 128 + x] >> (y & 7) & 1; }
    void Box(int x, int y, int w, int h, bool on = true) { for(int j = 0; j < h; j++) for(int i = 0; i < w; i++) Px(x + i, y + j, on); }
    void Frame(int x, int y, int w, int h) { for(int i = 0; i < w; i++) { Px(x + i, y); Px(x + i, y + h - 1); } for(int j = 0; j < h; j++) { Px(x, y + j); Px(x + w - 1, y + j); } }
    void Txt(const char *s, int x, int y, bool on = true, int z = 1)
    {
        for(; *s; s++, x += 6 * z) { const int c = *s < 32 || *s > 90 ? 0 : *s - 32; for(int i = 0; i < 5; i++) for(int j = 0; j < 7; j++) if(kFont[c][i] >> j & 1) Box(x + i * z, y + j * z, z, z, on); }
    }
    void Mid(const char *s, int y, int z = 1) { Txt(s, 64 - ((int)strlen(s) * 6 - 1) * z / 2, y, true, z); }
    void Title(const char *s, int page) { Box(0, 0, 128, 9); Txt(s, 2, 1, false); char t[8]; snprintf(t, sizeof t, "%d/%d", (page + 1) % 10, (int)PAGES); Txt(t, 108, 1, false); }

    void Draw(int page, uint32_t ms, const State &s, const Audio &a, const Encoders &e)
    {
        Clear(); char t[40];
        if(page == BILAN)
        {
            Title("GRAINMASTER", page); snprintf(t, sizeof t, "DAISY    %s", s.daisy); Txt(t, 2, 13);
            if(s.mem < 0) snprintf(t, sizeof t, "MEMOIRE  %d%%", s.memPct); else snprintf(t, sizeof t, s.mem >= 64 ? "MEMOIRE  64 MB OK" : "MEMOIRE  ERREUR %d", s.mem); Txt(t, 2, 23);
            snprintf(t, sizeof t, "CARTE    %s", s.board ? "OK" : "ABSENTE"); Txt(t, 2, 33);
            Txt("TACTILE", 2, 43); for(int i = 0; i < 3; i++) { static const char *n[3] = {"5A", "5B", "5C"}; const int x = 56 + i * 18; if(s.touch[i]) { Box(x - 2, 42, 15, 9); Txt(n[i], x, 43, false); } else Txt("--", x, 43); }
            snprintf(t, sizeof t, "MICRO SD %s", s.sd == 1 ? "OK" : s.sd ? "ERREUR" : "--"); Txt(t, 2, 54); snprintf(t, sizeof t, "%d%%", s.cpu); Txt(t, 126 - (int)strlen(t) * 6, 54);
        }
        if(page == MIRE)
        {
            Frame(0, 0, 128, 64); Txt("HAUT", 52, 3); Txt("BAS", 55, 54); Txt("G", 4, 28); Txt("D", 119, 28);
            for(int i = 0; i < 6; i++) { Px(1 + i, 1 + i); Px(126 - i, 1 + i); Px(1 + i, 62 - i); Px(126 - i, 62 - i); }
            for(int y = 0; y < 24; y++) for(int x = 0; x < 24; x++) if((x + y) & 1) Px(20 + x, 20 + y);
            for(int k = 0; k < 360; k += 3) Px(64 + (int)lroundf(15 * cosf(k * kTau / 360)), 32 + (int)lroundf(15 * sinf(k * kTau / 360)));
            for(int x = 0; x < 24; x += 4) Box(84 + x, 20, 2, 24); Box(ms / 20 % 124 + 2, 61, 2, 1);
        }
        if(page == SON)
        {
            Title("SON", page); static const char *n[4] = {"GAUCHE", "DROITE", "LES DEUX", "SILENCE"}; const int st = a.step; Mid(n[st], 17, 2);
            const float A = st == 3 ? 0 : 6; for(int x = 0; x < 128; x++) { const int y = 44 + (int)lroundf(sinf(x * .2f + ms * .01f) * A); if(st == 3 || (st == 0 && x < 62) || (st == 1 && x > 65) || st == 2) Px(x, y); }
            snprintf(t, sizeof t, "VOLUME %d%%", (int)(s.vol * 100 + .5f)); Txt(t, 2, 56);
        }
        if(page == ENTREES)
        {
            Title("ENTREES", page); Meter("L", 13, a.inL); Meter("R", 23, a.inR);
            for(int x = 0; x < 128; x++) { Px(x, 41 - Lim(a.scopeL[x] * 8, 7)); Px(x, 56 - Lim(a.scopeR[x] * 8, 7)); }
        }
        if(page == GRAINS)
        {
            Title("GRAINS", page); Mid("ECOUTE...", 14);
            for(int i = 0; i < 26; i++) { const float p = ms * .0004f + i * .37f; const int x = (int)(64 + 58 * sinf(p * 1.7f + i)), y = (int)(42 + 17 * sinf(p * 2.3f + i * 2)); const int z = 1 + i % 3; Box(x, y, z, z); }
        }
        if(page == COMMANDES)
        {
            Title("COMMANDES", page);
            for(int i = 0; i < 9; i++)
            {
                const int x = (i == 8 ? 4 : i % 4) * 25 + 2, y = 12 + (i == 8 ? 0 : i / 4) * 20; const bool p = e.sw >> i & 1; if(p) Box(x, y, 23, 18); else Frame(x, y, 23, 18);
                if(i < 8) snprintf(t, sizeof t, "E%d", i + 1); else snprintf(t, sizeof t, "MEN"); Txt(t, x + 3, y + 1 + (p ? 0 : 1), !p); snprintf(t, sizeof t, "%d", e.pos[i] % 100); Txt(t, x + 3, y + 10, !p);
            }
            Txt("VOL", 2, 55); Frame(24, 54, 70, 9); Box(26, 56, (int)(66 * s.vol), 5); snprintf(t, sizeof t, "%d", (int)(s.vol * 100 + .5f)); Txt(t, 100, 55);
        }
        if(page == TACTILE)
        {
            Title("TACTILE", page); static const char *n[3] = {"A", "T", "B"}; static const int c[3] = {12, 8, 7}; // anneau, touches rondes, blocs
            for(int k = 0; k < 3; k++) { Txt(n[k], 2, 15 + k * 16); if(!s.touch[k]) { Txt("PUCE ABSENTE", 16, 15 + k * 16); continue; } for(int i = 0; i < c[k]; i++) { const int x = 14 + i * 9; if(s.pads[k] >> i & 1) Box(x, 13 + k * 16, 8, 11); else Frame(x, 13 + k * 16, 8, 11); } }
        }
    }
    int Lit() const { int n = 0; for(uint8_t b : fb) n += __builtin_popcount(b); return n; }
  private:
    static int Lim(float v, int m) { const int i = (int)lroundf(v); return i > m ? m : i < -m ? -m : i; }
    void Meter(const char *n, int y, float v)
    {
        char t[12]; const float db = v > .00001f ? 20 * log10f(v) : -99; Txt(n, 2, y); Frame(12, y, 82, 7);
        const int w = (int)((db + 60) / 60 * 78); if(w > 0) Box(14, y + 2, w > 78 ? 78 : w, 3);
        if(db > -90) snprintf(t, sizeof t, "%d", (int)lroundf(db)); else snprintf(t, sizeof t, "--"); Txt(t, 98, y);
    }
};
}
