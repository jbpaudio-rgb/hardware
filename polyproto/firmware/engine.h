// engine.h — moteur DSP du PolyProto (4 voix)
// 2 oscillateurs, chacun en mode HARD (SuperSaw -> Saw -> Square/PWM) ou SOFT (Square -> Triangle -> Sine),
// bruit, SVF passe-bas, passe-haut global, enveloppe A/D/S (release = decay), glide,
// 2 LFO à 10 destinations, modes Poly / Unison / Mono.
#pragma once
#pragma GCC push_options
#pragma GCC optimize("O2") // le moteur audio reste rapide même si le reste est compilé en -Os
#include <cmath>
#include <cstdint>

enum Param
{
    P_WFA, P_WFB, P_OCTA, P_TUNEB, P_MIX, P_NOISE,
    P_CUT, P_RES, P_FENV, P_HP,
    P_ATT, P_DEC, P_SUS, P_GLIDE,
    P_L1RATE, P_L1AMT, P_L2RATE, P_L2AMT,
    P_VOL,
    P_KNOB_COUNT, // 19 boutons rotatifs
    P_L1DST = P_KNOB_COUNT, P_L2DST, P_MODE, P_OSCA, P_OSCB,
    P_COUNT
};

enum Mode { MODE_POLY = 0, MODE_UNISON, MODE_MONO };
enum OscMode { OSC_HARD = 0, OSC_SOFT };
enum LfoDest
{
    DST_PITCH = 0, DST_PITCHB, DST_WAVEA, DST_WAVEB, DST_MIX,
    DST_NOISE, DST_CUTOFF, DST_RESO, DST_HPF, DST_AMP,
    DST_COUNT
};

static constexpr float kBT[11] = {-24, -17, -12, -5, 0, 0.08f, 0.2f, 7, 12, 19, 24};
static constexpr float kUD[4]  = {-.12f, .12f, -.05f, .05f};

static inline float Clamp01(float x) { return x < 0 ? 0 : x > 1 ? 1 : x; }

class Engine
{
  public:
    static constexpr int kVoices = 4;

    struct Voice
    {
        int      n = 60;
        float    pit = 60, tg = 60;
        bool     gate = false;
        float    env  = 0;
        int      st   = 0; // 0 libre, 1 attack, 2 decay/sustain, 4 release
        uint32_t ts   = 0;
        float    a[3] = {0, .3f, .6f}, b[3] = {0, .3f, .6f};
        float    ic1 = 0, ic2 = 0, a1 = 0, a2 = 0, a3 = 0;
        int      cnt = 0;
    };

    float p[P_COUNT] = {};
    float modWheel   = 0;  // 0..1
    float bend       = 0;  // -1..1
    float bendRange  = 2;  // demi-tons

    void Init(float sr)
    {
        sr_ = sr;
        for(auto &v : v_) v = Voice();
    }

    bool  VoiceActive(int i) const { return v_[i].st != 0; }
    float VoiceEnv(int i) const { return v_[i].env; }
    float LfoPhase(int j) const { return l_[j]; }

    void Panic()
    {
        heldN_ = 0;
        for(auto &v : v_) { v.gate = false; v.st = 0; v.env = 0; }
    }

    void NoteOn(int n)
    {
        RemoveHeld(n);
        if(heldN_ < 16) held_[heldN_++] = n;
        int m = Mode();
        if(m == MODE_POLY)
        {
            Voice *b = nullptr;
            for(auto &v : v_) if(v.n == n && v.st != 0) { b = &v; break; }
            if(!b) b = Oldest([](const Voice &v) { return v.st == 0; });
            if(!b) b = Oldest([](const Voice &v) { return !v.gate; });
            if(!b) b = Oldest([](const Voice &) { return true; });
            Start(*b, n, 0);
        }
        else
        {
            int c = m == MODE_UNISON ? 4 : 1;
            for(int i = 0; i < kVoices; i++)
            {
                Voice &v   = v_[i];
                float  det = m == MODE_UNISON ? kUD[i] : 0;
                if(i >= c) { v.gate = false; continue; }
                if(v.gate) { v.n = n; v.tg = n + det; } // legato
                else Start(v, n, det);
            }
        }
    }

    void NoteOff(int n)
    {
        RemoveHeld(n);
        int m = Mode();
        if(m == MODE_POLY)
        {
            for(auto &v : v_) if(v.n == n && v.gate) v.gate = false;
            return;
        }
        int c = m == MODE_UNISON ? 4 : 1;
        if(heldN_ > 0)
        {
            int last = held_[heldN_ - 1];
            for(int i = 0; i < c; i++)
            {
                v_[i].n  = last;
                v_[i].tg = last + (m == MODE_UNISON ? kUD[i] : 0);
            }
        }
        else
            for(int i = 0; i < c; i++) v_[i].gate = false;
    }

    // Forme d'onde sans anti-repliement, pour le dessin à l'écran (t = 0..1)
    static float Shape(int mode, float wf, float t)
    {
        if(mode == OSC_SOFT) return SoftMix(wf, t < .5f ? 1.f : -1.f, t);
        if(wf < .5f) return 2 * t - 1;
        float pw = .5f - (wf - .5f) * .9f;
        return t < pw ? .8f : -.8f;
    }

    void Render(float *out, size_t N)
    {
        const float sr = sr_;
        const float att = .001f + p[P_ATT] * p[P_ATT] * 4.f;
        const float dec = .005f + p[P_DEC] * p[P_DEC] * 6.f;
        const float sus = p[P_SUS];
        const float ai = 1.f / (att * sr), dc = expf(-4.6f / (dec * sr));
        const float gl = p[P_GLIDE];
        const float gc = gl < .01f ? 1.f : 1.f - expf(-1.f / (gl * gl * 1.2f * sr));
        const int   octA = (int)lrintf(p[P_OCTA] * 4) - 2;
        const float tB   = kBT[(int)lrintf(p[P_TUNEB] * 10)];
        const float fenv = p[P_FENV] * 84.f;
        const int   m    = Mode();
        const float gain = .45f * p[P_VOL] * p[P_VOL] * (m == MODE_UNISON ? .55f : 1.f);
        const float lr[2] = {.05f + p[P_L1RATE] * p[P_L1RATE] * 20.f, .05f + p[P_L2RATE] * p[P_L2RATE] * 20.f};
        const float la[2] = {p[P_L1AMT] * p[P_L1AMT], p[P_L2AMT] * p[P_L2AMT]};
        const int   ld[2] = {(int)lrintf(p[P_L1DST]), (int)lrintf(p[P_L2DST])};
        const int   modeA = (int)lrintf(p[P_OSCA]), modeB = (int)lrintf(p[P_OSCB]);
        const float bnd   = bend * bendRange;

        for(size_t i = 0; i < N; i++)
        {
            float mod[DST_COUNT] = {};
            float mAmp = 1;
            for(int j = 0; j < 2; j++)
            {
                float t = l_[j] + lr[j] / sr;
                if(t >= 1) t -= 1;
                l_[j] = t;
                float tri = t < .5f ? 4 * t - 1 : 3 - 4 * t;
                if(ld[j] == DST_AMP) mAmp *= 1 - la[j] * (.5f + .5f * tri);
                else mod[ld[j]] += la[j] * tri;
            }
            vib_ += 5.5f / sr;
            if(vib_ >= 1) vib_ -= 1;
            const float mP  = bnd + mod[DST_PITCH] * 12.f + modWheel * .6f * sinf(6.2831853f * vib_);
            const float mPB = mod[DST_PITCHB] * 12.f;
            const float wfA = Clamp01(p[P_WFA] + mod[DST_WAVEA] * .5f);
            const float wfB = Clamp01(p[P_WFB] + mod[DST_WAVEB] * .5f);
            const float mix = Clamp01(p[P_MIX] + mod[DST_MIX] * .5f);
            const float mA = cosf(mix * 1.5707963f), mB = sinf(mix * 1.5707963f);
            const float nzk = Clamp01(p[P_NOISE] + mod[DST_NOISE] * .5f), nz = nzk * nzk;
            const float mC  = mod[DST_CUTOFF] * 48.f;
            const float k   = 2.f - 1.94f * Clamp01(p[P_RES] + mod[DST_RESO] * .5f);
            if(hpCnt_-- <= 0)
            {
                hpCnt_ = 15;
                ha_    = 1.f - expf(-6.2831853f * (20.f * powf(100.f, Clamp01(p[P_HP] + mod[DST_HPF] * .5f))) / sr);
            }

            seed_ ^= seed_ << 13; seed_ ^= seed_ >> 17; seed_ ^= seed_ << 5;
            const float noise = (float)seed_ * 4.6566129e-10f - 1.f;

            float sum = 0;
            for(auto &v : v_)
            {
                if(v.st == 0) continue;
                if(!v.gate && v.st < 4) v.st = 4;
                if(v.st == 1) { v.env += ai; if(v.env >= 1) { v.env = 1; v.st = 2; } }
                else if(v.st == 2) v.env = sus + (v.env - sus) * dc;
                else { v.env *= dc; if(v.env < 1e-4f) { v.env = 0; v.st = 0; continue; } }

                v.pit += (v.tg - v.pit) * gc;
                float fa = Mtof(v.pit + octA * 12 + mP), fb = Mtof(v.pit + tB + mP + mPB);
                float sa = Osc(v.a, fa, wfA, modeA), sb = Osc(v.b, fb, wfB, modeB);

                if(v.cnt-- <= 0) // coefficients du filtre toutes les 4 frames
                {
                    v.cnt    = 3;
                    float fc = Mtof(20.f + p[P_CUT] * 115.f + fenv * v.env + (v.n - 60) * .5f + mC);
                    if(fc > sr * .42f) fc = sr * .42f;
                    if(fc < 20) fc = 20;
                    float g = tanf(3.14159265f * fc / sr);
                    v.a1 = 1 / (1 + g * (g + k)); v.a2 = g * v.a1; v.a3 = g * v.a2;
                }
                float x  = FastTanh((sa * mA + sb * mB + nz * noise) * .7f);
                float v3 = x - v.ic2, v1 = v.a1 * v.ic1 + v.a2 * v3, v2 = v.ic2 + v.a2 * v.ic1 + v.a3 * v3;
                v.ic1 = 2 * v1 - v.ic1;
                v.ic2 = 2 * v2 - v.ic2;
                sum += v2 * v.env * mAmp;
            }
            sum *= gain;
            hlp_ += ha_ * (sum - hlp_);
            out[i] = FastTanh((sum - hlp_) * 1.3f) * .85f;
        }
    }

  private:
    float    sr_ = 48000;
    Voice    v_[kVoices];
    uint32_t ts_ = 0, seed_ = 22222;
    int      held_[16], heldN_ = 0, hpCnt_ = 0;
    float    l_[2] = {0, 0}, vib_ = 0, hlp_ = 0, ha_ = 0;

    int Mode() const { return (int)lrintf(p[P_MODE]); }

    float Rand() { seed_ ^= seed_ << 13; seed_ ^= seed_ >> 17; seed_ ^= seed_ << 5; return (seed_ >> 8) * (1.f / 16777216.f); }

    void RemoveHeld(int n)
    {
        int j = 0;
        for(int i = 0; i < heldN_; i++) if(held_[i] != n) held_[j++] = held_[i];
        heldN_ = j;
    }

    template <typename F>
    Voice *Oldest(F ok)
    {
        Voice *b = nullptr;
        for(auto &v : v_) if(ok(v) && (!b || v.ts < b->ts)) b = &v;
        return b;
    }

    void Start(Voice &v, int n, float det)
    {
        if(v.st == 0)
        {
            v.a[0] = 0; v.a[1] = Rand(); v.a[2] = Rand();
            v.b[0] = 0; v.b[1] = Rand(); v.b[2] = Rand();
            v.ic1 = v.ic2 = 0;
            if(p[P_GLIDE] < .01f) v.pit = n + det;
        }
        v.n = n; v.tg = n + det; v.gate = true; v.st = 1; v.cnt = 0; v.ts = ++ts_;
    }

    static inline float Mtof(float m) { return 440.f * exp2f((m - 69.f) * (1.f / 12.f)); }

    static inline float FastTanh(float x)
    {
        if(x > 3.f) return 1.f;
        if(x < -3.f) return -1.f;
        float x2 = x * x;
        return x * (27.f + x2) / (27.f + 9.f * x2);
    }

    static inline float Blep(float t, float dt)
    {
        if(t < dt) { t /= dt; return t + t - t * t - 1; }
        if(t > 1 - dt) { t = (t - 1) / dt; return t * t + t + t + 1; }
        return 0;
    }

    // SOFT : 0 = carré, .5 = triangle, 1 = sinus (fondus entre les deux)
    static inline float SoftMix(float wf, float sq, float t)
    {
        float tri = t < .5f ? 4 * t - 1 : 3 - 4 * t;
        if(wf < .5f)
        {
            float x = wf * 2;
            return sq * .8f * (1 - x) + tri * x;
        }
        float x = (wf - .5f) * 2, sn = -cosf(6.2831853f * t);
        return tri * (1 - x) + sn * x;
    }

    inline float Osc(float *ph, float f, float wf, int mode)
    {
        float dt = f / sr_;
        if(dt > .45f) dt = .45f;
        if(mode == OSC_SOFT)
        {
            float t = ph[0], q = t + dt;
            ph[0]   = q >= 1 ? q - 1 : q;
            float sq = 0;
            if(wf < .5f)
            {
                float u = t + .5f;
                if(u >= 1) u -= 1;
                sq = (t < .5f ? 1.f : -1.f) + Blep(t, dt) - Blep(u, dt);
            }
            return SoftMix(wf, sq, t);
        }
        if(wf < .34f) // HARD SuperSaw : 3 dents de scie, le désaccord diminue en tournant
        {
            float d = (.34f - wf) / .34f, r = exp2f(.3f * d / 12.f);
            float ds[3] = {dt, dt * r, dt / r}, s = 0;
            for(int k = 0; k < 3; k++)
            {
                float t = ph[k], g = k == 0 ? 1 : d;
                s += g * (2 * t - 1 - Blep(t, ds[k]));
                float q = t + ds[k];
                ph[k]   = q >= 1 ? q - 1 : q;
            }
            return s / (1 + d * 1.2f);
        }
        float t = ph[0], q = t + dt;
        ph[0] = q >= 1 ? q - 1 : q;
        if(wf < .5f) return 2 * t - 1 - Blep(t, dt);
        float pw = .5f - (wf - .5f) * .9f;
        float s  = t < pw ? 1.f : -1.f;
        s += Blep(t, dt);
        float u = t - pw;
        if(u < 0) u += 1;
        s -= Blep(u, dt);
        return s * .8f;
    }
};
#pragma GCC pop_options
