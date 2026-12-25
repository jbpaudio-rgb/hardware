// GrainMaster : moteur sonore, TAPE > GRAIN > RESON > BREAK > SPACE. Meme algorithme que simulateur/dsp.js.
// Aucune dependance materielle : compare au simulateur par tests/compare.js, .cpp et .py
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
namespace gu
{
enum { SPEED, START, LEN, SLICE, SHUF, STUT, WOW, MEM, SIZE, DENS, SPRAY, PITCH, STACK, BACK, WARP, MIX, NOTE, CHORD, DECAY, DAMP, DETUN, CUT, RESO, RWET,
       DRIVE, FOLD, CRUSH, RATE, RING, GATE, TILT, BWET, TIME, FBACK, SHIM, ROOM, TAIL, TONE, DUCK, SWET, NP };
constexpr int   kRate = 48000, kCt = 32, kVoices = 24, kBlk = 1024;
#ifndef GU_SECONDS
#define GU_SECONDS 150 // 2 min 30 en stereo, avec UNDO
#endif
constexpr int   kMax = kRate * GU_SECONDS / kBlk * kBlk;
constexpr int   kBlks = kMax / kBlk, kEcho = 62400;
constexpr float kTau = 6.28318530718f;
struct Fr { int16_t l, r; };
constexpr float kQ = 32000.f, kIQ = 1 / kQ;

static const float kDef[NP] = {.75f, 0, 1, .6f, 0, 0, 0, .95f, .6f, .62f, .12f, .5f, 0, 0, .5f, 0, .4f, .15f, .6f, .4f, .12f, .5f, .1f, 0,
                               0, 0, 0, 0, 0, 0, .5f, 1, .5f, .35f, 0, .4f, .5f, .6f, 0, .25f};
static const int kSlices[10] = {1, 2, 3, 4, 6, 8, 12, 16, 24, 32};

struct Params
{
    float v[NP], D[4][NP], mr[4], vol, touch;
    uint8_t ms[4], by[5], env, gch, gam, mon, mono, on, freeze, play, scat, stut;
};
enum Cmd : uint8_t { C_NONE, C_REC, C_UNDO, C_WIPE, C_EMPTY, C_LOADED, C_RESTORED }; // C_EMPTY : libere la memoire pour un son d'usine ; C_RESTORED : boucle relue telle quelle

inline float Cl(float x, float a = 0, float b = 1) { return x < a ? a : x > b ? b : x; }
inline float Th(float x) // tanh, precis a 0,0001
{
    if(x > 4.9f) return 1; if(x < -4.9f) return -1;
    const float q = x * x; return x * (135135 + q * (17325 + q * (378 + q))) / (135135 + q * (62370 + q * (3150 + q * 28)));
}
inline float Sn(float t) // sinus d'une phase en tours
{
    t -= (int)t; if(t < 0) t += 1; if(t > .5f) return -Sn(t - .5f); if(t > .25f) t = .5f - t;
    const float x = kTau * t, q = x * x; return x * (1 + q * (-.16666667f + q * (.0083333310f + q * (-.00019840874f + q * 2.7525562e-6f))));
}
struct Tables
{
    float w[4][514], c[258], s[258];
    void Init()
    {
        for(int i = 0; i < 514; i++)
        {
            const float t = fminf(1, i / 512.f), u = 1 - t;
            w[0][i] = .5f - .5f * cosf(kTau * t); w[1][i] = fminf(1, t * 40) * expf(-5 * t) * u * 1.5f; w[2][i] = fminf(1, u * 40) * expf(-5 * u) * t * 1.5f; w[3][i] = fminf(1, fminf(t * 16, u * 16)) * .7f;
        }
        for(int i = 0; i < 258; i++) { const float a = fminf(1, i / 256.f) * kTau / 4; c[i] = cosf(a); s[i] = sinf(a); }
    }
    static float At(const float *t, float x, int n) { x *= n; const int i = (int)x; return t[i] + (t[i + 1] - t[i]) * (x - i); }
};

struct Voice { uint8_t on; int x; float f, d, k, gl, gr, ph, dp; const float *w; float s, y; };

// Le son d'abord : cette partie est compilee pour la vitesse, le reste du programme pour la taille
#if defined(__arm__)
#define GU_SMALL __attribute__((optimize("Os"), noinline)) // appele une fois par bloc ou moins
#else
#define GU_SMALL
#endif
#pragma GCC push_options
#pragma GCC optimize("O2")
class Engine
{
  public:
    Params p;
    // lus par l'ecran
    volatile int   st = 0, len = 0, w = 0; // 0 vide, 1 premiere prise, 2 lecture, 3 couche
    volatile float lvl = 0; float e[NP], m[4] = {}; double r = 0; Voice v[kVoices];
    uint16_t       pk[kBlks + 1]; volatile bool empty = false; volatile uint32_t rev = 0; volatile int source = -1; // rev change avec la boucle ; source : son d'usine, ou -1
    int maxVoices = kVoices; uint32_t heals = 0;

    GU_SMALL void Init(Fr *a, Fr *b, float (*echo)[2], uint32_t seed)
    {
        bank_[0] = a; bank_[1] = b; ec_ = echo; sd_ = seed; tb_.Init(); memset(v, 0, sizeof v); memset(pk, 0, sizeof pk); memset(pk2_, 0, sizeof pk2_); memset(cur_, 0, sizeof cur_);
        for(int i = 0; i < kEcho; i++) ec_[i][0] = ec_[i][1] = 0;
        memcpy(e, kDef, sizeof e); memset(&p, 0, sizeof p); memcpy(p.v, kDef, sizeof p.v); p.vol = .5f; p.play = 1; p.touch = -1; static const float mr[4] = {.4f, .5f, .3f, .5f}; static const uint8_t ms[4] = {0, 3, 4, 6}; memcpy(p.mr, mr, sizeof mr); memcpy(p.ms, ms, 4);
        Heal(); heals = 0; ecClean_ = 0;
    }
    Fr      *Bank(int i) { return bank_[i]; }
    // La memoire d'usine est ecrite par la boucle principale dans la banque 0, puis annoncee par C_LOADED
    Fr       Frame(int i) const { return bank_[cur_[i >> 10]][i]; }
    void     Prepare(int n, int src = -1) { memset(cur_, 0, sizeof cur_); newLen_ = n; newSrc_ = src; memset(pk, 0, sizeof pk); for(int i = 0; i < n; i++) Peak(pk[i >> 10], bank_[0][i]); }
    bool     Busy() const { return pend_ != C_NONE; }
    void     Command(Cmd c) { if((c == C_UNDO || c == C_WIPE || c == C_EMPTY) && st > 1 && p.on) pend_ = c; else Exec(c); }
    uint32_t Random() { return sd_ = sd_ * 1664525u + 1013904223u; }

    void Process(const float *I, const float *J, float *OL, float *OR, int N)
    {
        float mx = 0; const uint8_t *by = p.by; const float gT = p.on ? p.vol * p.vol * 1.7f : 0;
        for(int k = 0; k < N; k++)
        {
            const float x = I ? I[k] : 0, x2 = p.mono || !J ? x : J[k]; g_ += (gT - g_) * .001f;
            if(!p.on && g_ < 1e-5f) { OL[k] = OR[k] = 0; continue; }
            if(--c_ <= 0) { c_ = kCt; Ctl(); }
            if(st) Record(x, x2);
            float l = 0, r_ = 0; const bool go = st > 1 && p.play && !pend_; fade_ += ((go ? 1.f : 0.f) - fade_) * (pend_ ? .012f : .002f);
            if(pend_ && (fade_ < .004f || st < 2)) { const Cmd c = pend_; pend_ = C_NONE; Exec(c); }
            if(st > 1) Tape(l, r_, go);
            const float ab = fmaxf(fabsf(l), fabsf(r_)); env_ += (ab - env_) * (ab > env_ ? .01f : .0003f);
            if(!by[2]) Reson(l, r_); if(!by[3]) Break(l, r_); if(!by[4]) Space(l, r_);
            dry_ += ((p.mon == 1 || ((st & 1) && p.mon != 2) ? .7f : 0.f) - dry_) * .002f;
            l = Th((l + x * dry_) * g_ * 1.15f); r_ = Th((r_ + x2 * dry_) * g_ * 1.15f); if(!(l == l && r_ == r_)) { l = r_ = 0; Heal(); }
            OL[k] = l; OR[k] = r_; mx = fmaxf(mx, fmaxf(fabsf(l), fabsf(r_)));
        }
        lvl = fmaxf(mx, lvl * dec_);
    }
    void SetBlock(int n) { dec_ = powf(.92f, n / 128.f); }

  private:
    Tables tb_; Fr *bank_[2]; float (*ec_)[2]; uint8_t cur_[kBlks + 1]; uint16_t pk2_[kBlks + 1]; uint32_t sd_ = 1; volatile Cmd pend_ = C_NONE; int newLen_ = 0, newSrc_ = -1;
    double u_ = 0; int uS_ = 0, uN_ = 0; float recG_ = 0, next_ = 0, fade_ = 0, g_ = 0, dry_ = 0, dec_ = .97f;
    double ro_ = 0; float xf_ = 0; int sl_ = -1, to_ = 0, rep_ = 1; bool sk_ = false; double so_ = 0; float sq_ = 0, sL_ = 0; int sn_ = 0; double spd_ = 0; float gm_ = 0;
    double mp_[4] = {0, .3, .6, .1}; float mh_[4] = {}, mt_[4] = {}, mx_[4] = {.3f, .41f, .52f, .63f}, env_ = 0, wp_ = 0, wn_ = 0, wt_ = 0; int c_ = 0;
    float cb_[6][4096], cd_[6] = {}, cl_[6] = {}, cf_[6] = {}, f_[4] = {}, rz_ = 0; int ci_ = 0;
    float hc_ = 1, hl_ = 0, hr_ = 0, rp_ = 0, gt_ = 0, go_ = 1, gs_ = 1, tl_[2] = {}; double et_ = 14400; int ei_ = 0, sh_ = 0; float el_ = 0, er_ = 0;
    float d0_[2473], d1_[3109], d2_[3677], d3_[4421], a0_[347], a1_[563]; int di_[4] = {}, ai_[2] = {}; float df_[4] = {};
    float semi_ = 0, sp_ = 1, wow_ = 1, size_ = 1000, gap_ = 1000, gG_ = 1, q0_ = 0, dmp_ = 0, ff_ = 0, fq_ = 1, lv_ = 1, hz_ = 1, rf_ = 0, eT_ = 0, fb_ = 0, tc_ = 0; bool hp_ = false;

    float Rnd() { return (Random() >> 8) * (1 / 16777216.f); }
    static void Peak(uint16_t &q, Fr a) { const int m = abs(a.l) > abs(a.r) ? abs(a.l) : abs(a.r); if(m > q) q = m; }
    static int  I16(float x) { return (int)lrintf(Cl(x, -1.02f, 1.02f) * kQ); }
    Fr         &At(int i) { return bank_[cur_[i >> 10]][i]; }
    static float Sat(float y) { const float a = fabsf(y); return a < .9f ? y : copysignf(.9f + .1f * Th((a - .9f) * 10), y); }
    static double Wrap(double x, double n) { x -= (double)(int)(x / n) * n; if(x < 0) x += n; return x >= n ? x - n : x; }

    GU_SMALL void Exec(Cmd c)
    {
        rev = rev + 1; if(c == C_LOADED || c == C_RESTORED) source = newSrc_; else source = -1;
        if(c == C_REC)
        {
            if(st == 0) { len = 0; w = 0; memset(pk, 0, sizeof pk); uN_ = 0; st = 1; }
            else if(st == 1) Close();
            else if(st == 2) { uS_ = w; uN_ = 0; st = 3; }
            else st = 2;
        }
        else if(c == C_UNDO) Undo();
        else if(c == C_WIPE) Wipe();
        else if(c == C_EMPTY) { Wipe(); empty = true; }
        else if(c == C_LOADED || c == C_RESTORED) { len = newLen_; w = 0; u_ = r = 0; uN_ = 0; recG_ = 0; if(c == C_LOADED) Seam(); empty = false; st = 2; }
    }
    void Wipe() { st = 0; len = 0; w = 0; u_ = r = 0; uN_ = 0; recG_ = 0; memset(pk, 0, sizeof pk); for(auto &q : v) q.on = 0; }
    void Close() { len = w; if(len < kRate * .08f) { Wipe(); return; } w = 0; u_ = r = 0; recG_ = 0; Seam(); st = 2; }
    void Seam()
    {
        const int n = len / 4 < 240 ? len / 4 : 240;
        for(int i = 0; i < n; i++) { Fr &a = At(i), &b = At(len - 1 - i); a.l = a.l * i / n; a.r = a.r * i / n; b.l = b.l * i / n; b.r = b.r * i / n; }
    }
    // UNDO sans tout recopier : un bloc entierement couvert change de banque, seuls les deux bouts sont echanges
    GU_SMALL void Undo()
    {
        if(st == 1) { Wipe(); return; } if(st == 3) st = 2; recG_ = 0; int n = uN_ < len ? uN_ : len; if(n <= 0) return;
        if(n >= len) { const int b = (len + kBlk - 1) / kBlk; for(int i = 0; i < b; i++) Flip(i); return; }
        int j = uS_;
        while(n > 0)
        {
            const int blk = j >> 10, end = (blk + 1) * kBlk < len ? (blk + 1) * kBlk : len, room = end - j;
            if((j & 1023) == 0 && n >= room) { Flip(blk); n -= room; j = end; }
            else { const int q = n < room ? n : room; Fr *a = bank_[cur_[blk]] + j, *b = bank_[cur_[blk] ^ 1] + j; for(int i = 0; i < q; i++) { const Fr t = a[i]; a[i] = b[i]; b[i] = t; } const uint16_t t = pk[blk]; pk[blk] = pk2_[blk]; pk2_[blk] = t; n -= q; j += q; }
            if(j >= len) j = 0;
        }
    }
    void Flip(int i) { cur_[i] ^= 1; const uint16_t t = pk[i]; pk[i] = pk2_[i]; pk2_[i] = t; }
    void Heal()
    {
        memset(cb_, 0, sizeof cb_); memset(d0_, 0, sizeof d0_); memset(d1_, 0, sizeof d1_); memset(d2_, 0, sizeof d2_); memset(d3_, 0, sizeof d3_); memset(a0_, 0, sizeof a0_); memset(a1_, 0, sizeof a1_);
        memset(cl_, 0, sizeof cl_); memset(f_, 0, sizeof f_); memset(df_, 0, sizeof df_); memset(tl_, 0, sizeof tl_); el_ = er_ = env_ = 0; ecClean_ = kEcho; heals++;
    }
    int ecClean_ = 0; // l'echo est efface petit a petit : l'effacer d'un coup serait trop long

    void Record(float x, float x2)
    {
        if(st == 1)
        {
            recG_ += (1 - recG_) * .004f; const Fr a = {(int16_t)I16(x * recG_), (int16_t)I16(x2 * recG_)}; At(w) = a; Peak(pk[w >> 10], a); w = w + 1; if(w >= kMax) { Close(); rev = rev + 1; } return;
        }
        recG_ += ((st == 3 ? 1.f : 0.f) - recG_) * .004f; const int i = w;
        if(recG_ > 1e-3f)
        {
            const int b = i >> 10; Fr &a = At(i);
            if(uN_ < len) { if(!(i & 1023) || !uN_) pk2_[b] = pk[b]; bank_[cur_[b] ^ 1][i] = a; uN_++; }
            const float kp = 1 - (1 - e[MEM]) * recG_; a.l = I16(Sat(a.l * kIQ * kp + x * recG_)); a.r = I16(Sat(a.r * kIQ * kp + x2 * recG_));
            if(!(i & 1023)) pk[b] = 0; Peak(pk[b], a);
        }
        w = i + 1 >= len ? 0 : i + 1;
    }

    GU_SMALL void Ctl()
    {
        for(int i = 0; i < 4; i++)
        {
            double z = mp_[i] + (double)(.02f * powf(1500, p.mr[i])) * kCt / kRate; float y; bool nw = false; if(z >= 1) { z -= 1; nw = true; } mp_[i] = z; const float q = (float)z;
            if(nw) { mh_[i] = mt_[i]; mt_[i] = Rnd() * 2 - 1; mx_[i] = 3.93f * mx_[i] * (1 - mx_[i]); }
            switch(p.ms[i])
            {
                case 0: y = Sn(q); break; case 1: y = 1 - 2 * q; break; case 2: y = q < .5f ? 1 : -1; break; case 3: y = mt_[i]; break;
                case 4: y = mh_[i] + (mt_[i] - mh_[i]) * (.5f - .5f * cosf(kTau / 2 * q)); break; case 5: y = mx_[i] * 2 - 1; break; default: y = fminf(1, env_ * 3.2f);
            }
            m[i] = y;
        }
        for(int k = 0; k < NP; k++) { float t = p.v[k]; for(int i = 0; i < 4; i++) t += p.D[i][k] * m[i] * .6f; e[k] += (Cl(t) - e[k]) * .3f; }
        float s = (e[PITCH] - .5f) * 48; const int gm = p.gam;
        if(gm == 0) s = floorf(s + .5f); else if(gm == 1) { const float o = floorf(s / 12) * 12, z = s - o; s = o + (z < 3.5f ? 0 : z < 9.5f ? 7 : 12); } else if(gm == 2) s = floorf(s / 12 + .5f) * 12;
        semi_ = s; const float d = (e[SPEED] - .5f) * 4; sp_ = fabsf(d - 1) < .05f ? 1 : fabsf(d + 1) < .05f ? -1 : fabsf(d) < .05f ? 0 : d;
        wt_ += (wn_ - wt_) * .02f; if(Rnd() < .01f) wn_ = Rnd() * 2 - 1; wp_ += kCt * 5.3f / kRate; if(wp_ >= 1) wp_ -= 1; const float ww = e[WOW] * e[WOW]; wow_ = 1 + ww * (.35f * wt_ + .06f * Sn(wp_));
        size_ = kRate * .006f * powf(110, e[SIZE]); const float ov = .12f * powf(100, e[DENS]); gap_ = size_ / ov; if(p.scat) gap_ = fminf(gap_, kRate * .012f); gG_ = p.scat ? .6f : ov < 2 ? 1 : powf(2 / ov, .6f);
        static const int8_t ch[10][6] = {{0, 0, 12, 12, -12, 24}, {0, 7, 12, 19, -12, 24}, {0, 3, 7, 12, 15, -12}, {0, 4, 7, 12, 16, -12}, {0, 5, 7, 12, 17, -5}, {0, 3, 7, 10, 14, -12}, {0, 4, 7, 11, 14, -12}, {0, 2, 7, 9, 14, -12}, {0, 1, 6, 7, 13, -12}, {0, 6, 11, 17, 22, -13}};
        const float n = 24 + floorf(e[NOTE] * 48 + .5f); const int8_t *C = ch[(int)fminf(9, e[CHORD] * 10)]; const float ld = -6.9077553f / (.6f + e[DECAY] * e[DECAY] * 40); q0_ = .25f + .4f * (1 - expf(ld));
        for(int j = 0; j < 6; j++)
        {
            const float f = 440 * powf(2, (n + 12 + C[j] - 69 + (j & 1 ? 1 : -1) * e[DETUN] * e[DETUN] * (.2f + j * .12f)) / 12);
            cd_[j] += (Cl(kRate / f, 8, 4000) - cd_[j]) * (cd_[j] ? .25f : 1); cf_[j] = expf(ld * cd_[j] / 600);
        }
        dmp_ = .04f + .9f * powf(1 - e[DAMP], 1.5f); const float cu = e[CUT] - .5f; hp_ = cu > .02f;
        ff_ = 2 * sinf(kTau / 2 * fminf(.16f, (cu > 0 ? 20 * powf(300, cu * 2) : fabsf(cu) < .02f ? 9000 : 9000 * powf(.008f, -cu * 2)) / kRate));
        fq_ = 1 - .93f * e[RESO]; lv_ = powf(2, 1 + 15 * powf(1 - e[CRUSH], 1.6f)); hz_ = 1 + e[RATE] * e[RATE] * 60; rf_ = e[RING] < .01f ? 0 : 12 * powf(300, e[RING]) / kRate;
        if((gt_ -= kCt) <= 0) { gt_ = kRate * (.03f + Rnd() * .12f); go_ = Rnd() < e[GATE] * .85f ? 0 : 1; }
        eT_ = kRate * .008f * powf(150, e[TIME]); fb_ = .55f + .44f * e[TAIL]; tc_ = 1 - expf(-kTau * (250 * powf(60, e[TONE])) / kRate);
        for(int i = 0; i < 1024 && ecClean_ > 0; i++) { ecClean_--; ec_[ecClean_][0] = ec_[ecClean_][1] = 0; }
    }

    void Grain()
    {
        Voice *q = nullptr; for(int i = 0; i < maxVoices; i++) if(!v[i].on) { q = v + i; break; } if(!q) return;
        const float L = len; float s = semi_, spr = powf(e[SPRAY], 2.5f) * L * .5f, pan = (Rnd() * 2 - 1) * Cl(e[SPRAY] * 1.6f + e[STACK] * .5f), n = size_ * (1 + (Rnd() - .5f) * e[SPRAY]), d = Rnd() < e[BACK] ? -1 : 1, wr = (e[WARP] - .5f) * 2;
        if(Rnd() < e[STACK] * .85f) { static const int8_t c[5][3] = {{12, -12, 0}, {7, 12, -5}, {4, 7, 12}, {3, 7, 12}, {5, 7, 12}}; s += c[p.gch][(int)(Rnd() * (p.gch ? 3 : 2))]; }
        if(p.freeze || p.touch >= 0 || fabsf(sp_) < .25f) spr = fmaxf(spr, kRate * .012f);
        if(p.scat) { static const int8_t j[8] = {0, 0, 12, -12, 7, 24, -24, 31}; spr = L * .5f; pan = Rnd() * 2 - 1; n *= .1f + Rnd(); s += j[(int)(Rnd() * 8)]; if(Rnd() < .45f) d = -d; wr += (Rnd() - .5f) * 1.4f; }
        if(fabsf(wr) < .04f) wr = 0; n = floorf(fmaxf(48, n));
        const double x = Wrap(r + (Rnd() * 2 - 1) * spr, len); q->x = (int)x; if(q->x >= len) q->x = 0; q->f = (float)(x - (int)x);
        const float a = (pan + 1) * kTau / 8; q->d = d * powf(2, s / 12); q->k = wr == 0 ? 1 : powf(2, wr * 2.5f / n); q->ph = 0; q->dp = 1 / n; q->gl = cosf(a) * 1.414f; q->gr = sinf(a) * 1.414f; q->s = s; q->w = tb_.w[p.env]; q->y = Rnd(); q->on = 1;
    }
    // lecture interpolee, stereo
    inline void Rd(int a, float f, float &l, float &r_)
    {
        const Fr *q = bank_[cur_[a >> 10]] + a; const Fr x = *q; const Fr y = (a & 1023) != 1023 && a + 1 < len ? q[1] : At(a + 1 >= len ? 0 : a + 1);
        l = (x.l + (y.l - x.l) * f) * kIQ; r_ = (x.r + (y.r - x.r) * f) * kIQ;
    }
    inline void RdD(double x, float &l, float &r_) { if(x < 0 || x >= len) x = Wrap(x, len); int a = (int)x; if(a >= len) a = 0; Rd(a, (float)(x - a), l, r_); }

    void Tape(float &l, float &r_, bool go)
    {
        const uint8_t *by = p.by; const int L = len; const float wL = fmaxf(256, (.002f + .998f * e[LEN] * e[LEN]) * L); const double wA = e[START] * .999 * L;
        spd_ += ((p.freeze || !p.play ? 0 : by[0] ? 1 : sp_ * wow_) - spd_) * .0012; double nr;
        if(p.touch >= 0) { nr = r + (p.touch * (double)L - r) * .0012; u_ = Wrap(Wrap(nr - wA, L), wL); sl_ = -1; sk_ = false; }
        else
        {
            u_ += spd_; if(u_ >= wL || u_ < 0) u_ = Wrap(u_, wL);
            const int n = by[0] ? 1 : kSlices[(int)fminf(9, e[SLICE] * 10)]; const float z = wL / n; int s = (int)((float)u_ / z); if(s > n - 1) s = n - 1;
            if(s != sl_) { static const uint8_t rp[5] = {2, 3, 4, 8, 16}; sl_ = s; to_ = Rnd() < e[SHUF] && !by[0] ? (int)(Rnd() * n) - s : 0; rep_ = Rnd() < e[STUT] && !by[0] ? rp[(int)(Rnd() * 5)] : 1; }
            double q = u_ - (double)s * z; if(rep_ > 1) { const float zz = z / rep_; q -= (int)(q / zz) * (double)zz; if(q < 0) q = 0; }
            nr = wA + (s + to_) * (double)z + q;
            if(p.stut)
            {
                if(!sk_) { sk_ = true; so_ = r; sq_ = 0; sn_ = 0; sL_ = fmaxf(kRate * .03f, fminf(kRate * .5f, wL / 8)); }
                nr = so_ + sq_; sq_ += spd_ < 0 ? -1 : 1; if(fabsf(sq_) >= sL_) { sq_ = 0; if(++sn_ % 4 == 0) sL_ = fmaxf(kRate * .012f, sL_ / 2); }
            }
            else sk_ = false;
            if(fabs(nr - r - spd_) > 48) { ro_ = r; xf_ = 1; }
        }
        r = nr; float t, t2; RdD(nr, t, t2);
        if(xf_ > 0) { ro_ += spd_; float z, z2; RdD(ro_, z, z2); t = t * (1 - xf_) + z * xf_; t2 = t2 * (1 - xf_) + z2 * xf_; xf_ -= 1 / 200.f; }
        if(p.touch < 0) { const float mo = fminf(1, fabsf((float)spd_) * 6); t *= mo; t2 *= mo; }
        // GRAIN
        float gl = 0, gr = 0; const float gw = by[1] && !p.scat ? 0 : p.scat ? 1 : fmaxf(e[MIX], p.freeze || p.touch >= 0 || fabsf(sp_) < .1f ? .85f : 0); gm_ += (gw - gm_) * .002f;
        if(go && --next_ <= 0) { if(gm_ > .002f || gw > 0) Grain(); next_ = gap_ * (1 + (Rnd() - .5f) * fminf(1.6f, e[SPRAY] * 2.4f + (p.scat ? 1.4f : 0))); }
        for(auto &q : v)
        {
            if(!q.on) continue;
            const float a = Tables::At(q.w, q.ph, 512); float x, y; if(q.x >= L) q.x %= L; Rd(q.x, q.f, x, y); gl += x * a * q.gl; gr += y * a * q.gr;
            q.f += q.d; if(q.f >= 1 || q.f < 0) { const int i = (int)floorf(q.f); q.f -= i; q.x += i; if(q.x >= L) q.x -= L; else if(q.x < 0) q.x += L; if(q.f >= 1) q.f = 0; if((unsigned)q.x >= (unsigned)L) q.x = 0; }
            if(q.k != 1) q.d *= q.k; q.ph += q.dp; if(q.ph >= 1) q.on = 0;
        }
        const float a = Tables::At(tb_.c, gm_, 256), b = Tables::At(tb_.s, gm_, 256) * gG_; l = (t * a + gl * b) * fade_; r_ = (t2 * a + gr * b) * fade_;
    }

    void Reson(float &l, float &r_)
    {
        const float wt = e[RWET]; float a = 0, b = 0;
        if(wt > .003f || rz_ > 1e-5f)
        {
            const float ml = l * q0_ * wt, mr = r_ * q0_ * wt; const int i = ci_; float mxr = 0;
            for(int j = 0; j < 6; j++)
            {
                float *C = cb_[j]; const float q = i - cd_[j] + 8192; const int z = (int)q; const float f = q - z, c0 = C[z & 4095], y = c0 + (C[(z + 1) & 4095] - c0) * f;
                cl_[j] += (y - cl_[j]) * dmp_; C[i] = (j & 1 ? mr : ml) + cl_[j] * cf_[j] + 1e-20f; if(j & 1) b += y; else a += y; mxr += fabsf(y);
            }
            rz_ = mxr; ci_ = (i + 1) & 4095;
        }
        if(wt > 0) { l = l * (1 - wt * .85f) + Th(a * 1.3f) * wt; r_ = r_ * (1 - wt * .85f) + Th(b * 1.3f) * wt; }
        if(fabsf(e[CUT] - .5f) > .02f || e[RESO] > .12f)
            for(int h = 0; h < 2; h++)
            {
                f_[0] += ff_ * f_[1]; const float hi = l - f_[0] - fq_ * f_[1]; f_[1] = Cl(f_[1] + ff_ * hi, -3, 3);
                const float hr = r_ - f_[2] - fq_ * f_[3]; f_[2] += ff_ * f_[3]; f_[3] = Cl(f_[3] + ff_ * hr, -3, 3); if(h) { l = hp_ ? hi : f_[0]; r_ = hp_ ? hr : f_[2]; }
            }
    }

    void Break(float &l, float &r_)
    {
        float a = l, b = r_; const float dr = e[DRIVE], fo = e[FOLD];
        if(dr > .005f) { const float g = 1 + dr * dr * 45, n = dr / (1 + dr * 1.6f) + 1 - dr; a = Th(a * g) * n; b = Th(b * g) * n; }
        if(fo > .005f) { const float g = (1 + fo * fo * 14) * 1.57f / kTau, z = fminf(1, fo * 4); a += (Sn(a * g) * .7f - a) * z; b += (Sn(b * g) * .7f - b) * z; }
        if(rf_ > 0) { rp_ += rf_; if(rp_ > 1) rp_ -= 1; const float q = fminf(1, e[RING] * 8), s = 1 - q + q * Sn(rp_) * 1.3f; a *= s; b *= s; }
        if(--hc_ <= 0) { hc_ += hz_; hl_ = a; hr_ = b; } if(hz_ > 1.02f) { a = hl_; b = hr_; }
        if(e[CRUSH] > .01f) { a = floorf(a * lv_ + .5f) / lv_; b = floorf(b * lv_ + .5f) / lv_; }
        gs_ += (go_ - gs_) * .01f; a *= gs_; b *= gs_; tl_[0] += (a - tl_[0]) * .09f; tl_[1] += (b - tl_[1]) * .09f;
        const float t = (e[TILT] - .5f) * 2; if(fabsf(t) > .03f) { const float lo = t < 0 ? 1 : 1 - t, hi = t > 0 ? 1 + t * .8f : 1 + t; a = tl_[0] * lo + (a - tl_[0]) * hi; b = tl_[1] * lo + (b - tl_[1]) * hi; }
        const float w_ = e[BWET]; l += (a - l) * w_; r_ += (b - r_) * w_;
    }

    inline float Ec(int c, float d) { float q = ei_ - d; if(q < 0) q += kEcho; if(q < 0) q += kEcho; int z = (int)q; if(z >= kEcho) z = 0; const float f = q - z, a = ec_[z][c]; return a + (ec_[z + 1 >= kEcho ? 0 : z + 1][c] - a) * f; }
    static inline float Ap(float *A, int n, int &i, float x) { const float o = A[i], z = x + o * .6f; A[i] = z; if(++i >= n) i = 0; return o - z * .6f; }
    void Space(float &l, float &r_)
    {
        et_ += (eT_ - et_) * .00015; const float et = (float)et_, sm = e[SHIM], w_ = e[SWET]; const int i = ei_;
        float a = Ec(0, et), b = Ec(1, fminf(kEcho - 3, et * 1.02f + 7));
        if(sm > .01f)
        {
            constexpr int W = 2400; sh_ = (sh_ + 1) % W; const float h1 = sh_ / (float)W, h2 = h1 < .5f ? h1 + .5f : h1 - .5f, g1 = Tables::At(tb_.w[0], h1, 512), o = fminf(et, kEcho - W - 9), dd = o + W * (1 - h1) + 2, de = o + W * (1 - h2) + 2;
            a += (Ec(0, dd) * g1 + Ec(0, de) * (1 - g1) - a) * sm; b += (Ec(1, dd) * g1 + Ec(1, de) * (1 - g1) - b) * sm;
        }
        el_ += (a - el_) * tc_; er_ += (b - er_) * tc_; a = el_; b = er_;
        const float fb = e[FBACK] * 1.06f; ec_[i][0] = Th(l + b * fb) + 1e-20f; ec_[i][1] = Th(r_ * .8f + a * fb) + 1e-20f; if(++ei_ >= kEcho) ei_ = 0;
        const float ro = e[ROOM], q = Ap(a1_, 563, ai_[1], Ap(a0_, 347, ai_[0], (l + r_ + a + b) * .35f)), a0 = d0_[di_[0]], a1 = d1_[di_[1]], a2 = d2_[di_[2]], a3 = d3_[di_[3]], s = a0 + a1, u = a0 - a1, c = a2 + a3, d = a2 - a3, tk = fminf(.9f, tc_ * 1.3f), hf = .5f * fb_;
        df_[0] += ((s + c) * hf - df_[0]) * tk; df_[1] += ((u + d) * hf - df_[1]) * tk; df_[2] += ((s - c) * hf - df_[2]) * tk; df_[3] += ((u - d) * hf - df_[3]) * tk;
        const float in = q * .6f + 1e-20f; d0_[di_[0]] = df_[0] + in; d1_[di_[1]] = df_[1] + in; d2_[di_[2]] = df_[2] + in; d3_[di_[3]] = df_[3] + in;
        if(++di_[0] >= 2473) di_[0] = 0; if(++di_[1] >= 3109) di_[1] = 0; if(++di_[2] >= 3677) di_[2] = 0; if(++di_[3] >= 4421) di_[3] = 0;
        const float dk = (1 - e[DUCK] * fminf(1, env_ * 5)) * w_, dq = 1 - w_ * w_ * .8f; l = l * dq + (a * (1 - ro * .7f) + (a0 + a2 * .7f) * ro) * dk; r_ = r_ * dq + (b * (1 - ro * .7f) + (a1 + a3 * .7f) * ro) * dk;
    }
};
#pragma GCC pop_options
}
