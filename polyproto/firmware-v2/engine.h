// engine.h — moteur DSP du PolyProto v2 (6 voix)
// 2 oscillateurs, chacun en mode HARD (SuperSaw 5 dents -> Saw -> Pulse/PWM) ou SOFT (Square -> Triangle -> Sine),
// bruit, filtre ladder 24 dB/oct façon Moog (4 étages saturés, suréchantillonné x2), passe-haut global,
// enveloppe A/D/S à courbes RC (release = decay) avec VCA adouci, glide, dérive analogique par voix,
// 2 LFO à 10 destinations, modes Poly / Unison / Mono.
#pragma once
#pragma GCC push_options
#pragma GCC optimize("O2")
#include <cmath>
#include <cstdint>
#include <cstring>

enum Param
{
    P_WFA, P_WFB, P_OCTA, P_TUNEB, P_MIX, P_NOISE,
    P_CUT, P_RES, P_FENV, P_HP,
    P_ATT, P_DEC, P_SUS, P_GLIDE,
    P_L1RATE, P_L1AMT, P_L2RATE, P_L2AMT,
    P_VOL,
    P_KNOB_COUNT, // 19 boutons rotatifs
    P_L1DST = P_KNOB_COUNT, P_L2DST, P_MODE, P_OSCA, P_OSCB, P_L1WAV, P_L2WAV, P_FTYPE,
    P_DRIVE, P_ECURVE, P_VEL, P_AGE, P_OUT, P_GLMODE, // réglages de caractère (pages des boutons, flèches)
    P_SRC,                // source affichée sur la page NOISE/OTHERS
    P_SP0,                // 8 sources x 3 réglages (0..1), le premier de chacune est toujours AMOUNT
    P_COUNT = P_SP0 + 24
};

// Page NOISE/OTHERS : haut / bas choisissent la source, gauche / droite le réglage, le bouton NOISE règle
enum Source { SR_NOISE = 0, SR_SUB, SR_RING, SR_FM, SR_FOLD, SR_CRUSH, SR_FEEDBACK, SR_GRAIN, SR_COUNT };
static constexpr int kSrcParams[SR_COUNT] = {2, 3, 3, 2, 2, 3, 2, 3};
static constexpr float kRatio[8] = {.5f, 1, 1.5f, 2, 3, 3.5f, 4, 7};
static inline int SrcIdx(int src, int k) { return P_SP0 + src * 3 + k; }
static inline int Step(float v, int n) { int i = (int)(v * n); return i < 0 ? 0 : i >= n ? n - 1 : i; }
#ifndef ENG_SDRAM
#define ENG_SDRAM
#endif
static constexpr int kGrainLen = 8192;
static float gGrain[6][kGrainLen] ENG_SDRAM; // GRANULAR : la mémoire de chaque voix (SDRAM sur la Seed)

enum Mode { MODE_POLY = 0, MODE_UNISON, MODE_MONO };
enum OscMode { OSC_HARD = 0, OSC_SOFT };
enum LfoDest
{
    DST_PITCH = 0, DST_PITCHB, DST_WAVEA, DST_WAVEB, DST_MIX,
    DST_NOISE, DST_CUTOFF, DST_RESO, DST_HPF, DST_AMP,
    DST_COUNT
};
enum Drive { DR_CLEAN = 0, DR_WARM, DR_HOT, DR_COUNT };
enum EnvCurve { EC_VINTAGE = 0, EC_PUNCH, EC_SLOW, EC_COUNT };
enum Velocity { VL_OFF = 0, VL_SOFT, VL_FULL, VL_COUNT };
enum Age { AG_NEW = 0, AG_USED, AG_OLD, AG_COUNT };
enum OutStage { OS_CLEAN = 0, OS_TAPE, OS_FUZZ, OS_LOFI, OS_COUNT };
enum GlideMode { GM_ALWAYS = 0, GM_LEGATO, GM_COUNT };
enum FilterType { FT_LADDER = 0, FT_SEM, FT_MS20, FT_DIODE, FT_COUNT };
enum LfoWave { LW_TRI = 0, LW_SINE, LW_SAWDN, LW_SAWUP, LW_SQUARE, LW_SH, LW_COUNT };

static constexpr float kBT[11] = {-24, -17, -12, -5, 0, 0.08f, 0.2f, 7, 12, 19, 24};
static constexpr float kUD[6]  = {-.12f, .12f, -.05f, .05f, -.2f, .2f}; // désaccord de l'unison (demi-tons)
static constexpr float kVO[6]  = {.02f, -.015f, .01f, -.025f, .015f, -.01f}; // petits écarts d'accord fixes entre voix (demi-tons)
static constexpr float kVC[6]  = {0, .4f, -.3f, .2f, -.15f, .3f}; // écarts de cutoff entre voix (demi-tons)
static constexpr float kSS[5]  = {0, .12f, -.12f, .42f, -.42f}; // SuperSaw : désaccord des 5 dents à fond (demi-tons)

static inline float Clamp01(float x) { return x < 0 ? 0 : x > 1 ? 1 : x; }

class Engine
{
  public:
    static constexpr int kVoices = 6;

    struct Voice
    {
        int      n = 60;
        float    va = 1, vf = 1;          // vélocité : volume, ouverture du filtre
        float    nd = 0;                  // OLD : chaque note tombe un peu à côté
        float    pit = 60, tg = 60;
        bool     gate = false;
        float    env  = 0;
        int      st   = 0; // 0 libre, 1 attack, 2 decay/sustain, 4 release
        uint32_t ts   = 0;
        float    ea   = 0;               // enveloppe vue par le VCA (adoucie)
        float    a[5] = {0, .3f, .6f, .1f, .8f}, b[5] = {0, .3f, .6f, .1f, .8f};
        float    s[4] = {}, t[3] = {}, d4 = 0, d5 = 0; // ladder
        float    dr = 0, dt = 0;          // dérive d'accord
        float    tu = 0, rq = 0, fh = 0;  // coefficients du filtre
        int      cnt = 0;
        float    sp = 0, fmp = 0, rmp = 0;   // phases : SUB OSC, modulateur FM, modulateur RING
        float    bh = 0, fbl = 0;            // BITCRUSH (valeur tenue), FEEDBACK (sortie filtrée)
        int      bc = 0, gw = 0;
        float    gp[2] = {}, gr[2] = {1, 1}; // GRANULAR : 2 têtes de lecture
        int      gl[2] = {}, gL[2] = {1, 1}, gt[2] = {};
    };

    float p[P_COUNT] = {};
    float modWheel   = 0;  // 0..1
    float bend       = 0;  // -1..1
    float bendRange  = 2;  // demi-tons

    void Init(float sr)
    {
        sr_ = sr;
        for(auto &v : v_) v = Voice();
        memset(gGrain, 0, sizeof(gGrain));
    }

    bool  VoiceActive(int i) const { return v_[i].st != 0; }
    float VoiceEnv(int i) const { return v_[i].ea; }
    float    LfoPhase(int j) const { return l_[j]; }
    uint32_t LfoCycle(int j) const { return cyc_[j]; }

    // Courbe d'un LFO (t = 0..1) ; S&H : valeur tirée au début de chaque cycle
    static float LfoShape(int w, float t, float sh)
    {
        switch(w)
        {
            case LW_SINE: return sinf(6.2831853f * t);
            case LW_SAWDN: return 1 - 2 * t;
            case LW_SAWUP: return 2 * t - 1;
            case LW_SQUARE: return t < .5f ? 1.f : -1.f;
            case LW_SH: return sh;
            default: return t < .5f ? 4 * t - 1 : 3 - 4 * t;
        }
    }

    void Panic()
    {
        heldN_ = 0;
        for(auto &v : v_) { v.gate = false; v.st = 0; v.env = 0; v.ea = 0; }
    }

    void NoteOn(int n, float vel = 1)
    {
        vel_ = vel;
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
            int c = m == MODE_UNISON ? kVoices : 1;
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
        int c = m == MODE_UNISON ? kVoices : 1;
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
        float saw = 2 * t - 1;
        if(wf < .44f) return saw;
        float pw = wf < .5f ? .5f : .5f - (wf - .5f) * .9f, pu = t < pw ? .8f : -.8f;
        if(wf < .56f) { float x = (wf - .44f) / .12f; return saw * (1 - x) + pu * x; }
        return pu;
    }

    void Render(float *out, size_t N)
    {
        const float sr = sr_;
        const float att = .002f + p[P_ATT] * p[P_ATT] * 4.f;
        const float dec = .01f + p[P_DEC] * p[P_DEC] * 6.f;
        const float sus = p[P_SUS];
        // courbes : VINTAGE (RC), PUNCH (attaque plus droite, decay plus vif), SLOW (tout plus mou)
        const int   ec  = (int)lrintf(p[P_ECURVE]);
        const float at  = ec == EC_PUNCH ? 2.f : ec == EC_SLOW ? 1.05f : 1.25f;
        const float ac  = 1.f - expf(-logf(at / (at - 1)) / (att * sr));
        const float dc  = expf(-4.6f / (dec * (ec == EC_PUNCH ? .55f : ec == EC_SLOW ? 1.6f : 1.f) * sr));
        const int   age = (int)lrintf(p[P_AGE]);
        const float ag  = age == AG_NEW ? .1f : age == AG_OLD ? 4.f : 1.f; // dérive et écarts entre voix
        const int   drv = (int)lrintf(p[P_DRIVE]);
        const float dg  = drv == DR_CLEAN ? .5f : drv == DR_HOT ? 2.2f : 1.f, dco = drv == DR_CLEAN ? 1.6f : drv == DR_HOT ? .62f : 1.f;
        const int   os  = (int)lrintf(p[P_OUT]);
        const float olp = 1.f - expf(-6.2831853f * (os == OS_FUZZ ? 4000.f : 7000.f) / sr);
        const float hbk = 1.f - expf(-6.2831853f * 150.f / sr), lk2 = 1.f - expf(-1.f / (.3f * sr)); // TAPE : bosse de grave de la tête de lecture
        const float vs = 1.f - expf(-1.f / (.0007f * sr)); // VCA adouci : pas de clic, même sur les enveloppes les plus courtes
        const float ks = 1.f - expf(-1.f / (.005f * sr));  // lissage des réglages (5 ms)
        if(!smInit_) { for(int i = 0; i < P_COUNT; i++) sm_[i] = p[i]; smInit_ = true; }
        // NOISE/OTHERS : réglages en escalier lus une fois par bloc
        const int   src   = Step((p[P_SRC] + .5f) / SR_COUNT, SR_COUNT);
        const int   ncol  = Step(p[SrcIdx(SR_NOISE, 1)], 4);
        const int   subO  = Step(p[SrcIdx(SR_SUB, 1)], 2), subW = Step(p[SrcIdx(SR_SUB, 2)], 3);
        const int   rSrc  = Step(p[SrcIdx(SR_RING, 1)], 3);
        const float rRat  = kRatio[Step(p[SrcIdx(SR_RING, 2)], 8)], fRat = kRatio[Step(p[SrcIdx(SR_FM, 1)], 8)];
        const float bq    = exp2f((float)(1 + Step(p[SrcIdx(SR_CRUSH, 1)], 12) - 1)); // 1..12 bits
        const int   bHold = 1 + (int)((1 - p[SrcIdx(SR_CRUSH, 2)]) * (1 - p[SrcIdx(SR_CRUSH, 2)]) * 47);
        const float fbk   = 1.f - expf(-6.2831853f * 120.f * powf(80.f, p[SrcIdx(SR_FEEDBACK, 1)]) / sr);
        const int   gLen  = 480 + (int)(p[SrcIdx(SR_GRAIN, 1)] * 2400);
        const int   gGap  = 1 + (int)(gLen * (1 - p[SrcIdx(SR_GRAIN, 2)]) * 2.f);
        const float gl = p[P_GLIDE];
        const float gc = gl < .01f ? 1.f : 1.f - expf(-1.f / (gl * gl * 1.2f * sr));
        const int   octA = (int)lrintf(p[P_OCTA] * 4) - 2;
        const float tB   = kBT[(int)lrintf(p[P_TUNEB] * 10)];
        const int   m    = Mode();
        const float lr[2] = {.05f + p[P_L1RATE] * p[P_L1RATE] * 20.f, .05f + p[P_L2RATE] * p[P_L2RATE] * 20.f};
        const float la[2] = {p[P_L1AMT] * p[P_L1AMT], p[P_L2AMT] * p[P_L2AMT]};
        const int   ld[2] = {(int)lrintf(p[P_L1DST]), (int)lrintf(p[P_L2DST])};
        const int   lw[2] = {(int)lrintf(p[P_L1WAV]), (int)lrintf(p[P_L2WAV])};
        const float lk    = 1.f - expf(-1.f / (.002f * sr)); // 2 ms : carré et S&H sans clic
        const int   modeA = (int)lrintf(p[P_OSCA]), modeB = (int)lrintf(p[P_OSCB]);
        const int   ft    = (int)lrintf(p[P_FTYPE]);
        if(ft != ft_) // nouveau type de filtre : on repart d'un état propre
        {
            ft_ = ft;
            for(auto &v : v_) { for(auto &x : v.s) x = 0; for(auto &x : v.t) x = 0; v.d4 = v.d5 = 0; }
        }
        const float bnd   = bend * bendRange;

        for(size_t i = 0; i < N; i++)
        {
            float mod[DST_COUNT] = {};
            float mAmp = 1;
            for(int j = 0; j < 2; j++)
            {
                float t = l_[j] + lr[j] / sr;
                if(t >= 1) { t -= 1; sh_[j] = Rand() * 2 - 1; cyc_[j]++; }
                l_[j] = t;
                lo_[j] += (LfoShape(lw[j], t, sh_[j]) - lo_[j]) * lk;
                float w = lo_[j];
                if(ld[j] == DST_AMP) mAmp *= 1 - la[j] * (.5f + .5f * w);
                else mod[ld[j]] += la[j] * w;
            }
            vib_ += 5.5f / sr;
            if(vib_ >= 1) vib_ -= 1;
            const float mP  = bnd + mod[DST_PITCH] * 12.f + modWheel * .6f * sinf(6.2831853f * vib_);
            static constexpr int kSm[9] = {P_WFA, P_WFB, P_MIX, P_NOISE, P_CUT, P_RES, P_FENV, P_HP, P_VOL};
            for(int j : kSm) sm_[j] += (p[j] - sm_[j]) * ks;
            for(int j = P_SP0; j < P_COUNT; j++) sm_[j] += (p[j] - sm_[j]) * ks;
            float am[SR_COUNT];
            for(int k = 0; k < SR_COUNT; k++) am[k] = sm_[SrcIdx(k, 0)];
            am[src] = Clamp01(am[src] + mod[DST_NOISE] * .5f); // LFO -> SOURCE : l'AMOUNT de la source affichée
            const float aSub = am[SR_SUB], aRing = am[SR_RING], aFm = am[SR_FM] * am[SR_FM] * 4.f, aFold = am[SR_FOLD];
            const float aCr = am[SR_CRUSH], aFb = am[SR_FEEDBACK], aGr = am[SR_GRAIN];
            const float fBias = (sm_[SrcIdx(SR_FOLD, 1)] - .5f) * 1.6f;
            const float mPB = mod[DST_PITCHB] * 12.f;
            float wow = 0; // OLD : le pleurage d'une vieille machine, lent et commun à toutes les voix
            if(age == AG_OLD) { wow_ += .55f / sr; if(wow_ >= 1) wow_ -= 1; wow = .07f * sinf(6.2831853f * wow_) + .025f * sinf(6.2831853f * wow_ * 3.7f); }
            const float wfA = Clamp01(sm_[P_WFA] + mod[DST_WAVEA] * .5f);
            const float wfB = Clamp01(sm_[P_WFB] + mod[DST_WAVEB] * .5f);
            const float mix = Clamp01(sm_[P_MIX] + mod[DST_MIX] * .5f);
            const float mA = cosf(mix * 1.5707963f), mB = sinf(mix * 1.5707963f);
            const float nz = am[SR_NOISE] * am[SR_NOISE];
            const float mC  = mod[DST_CUTOFF] * 48.f;
            const float res = Clamp01(sm_[P_RES] + mod[DST_RESO] * .5f);
            const float cut = 20.f + sm_[P_CUT] * 115.f + mC, fenv = sm_[P_FENV] * 84.f;
            float ssA[5], ssB[5];
            SsRatios(ssA, wfA);
            SsRatios(ssB, wfB);
            const float gain = .6f * sm_[P_VOL] * sm_[P_VOL] * (m == MODE_UNISON ? .6f : 1.f);
            if(hpCnt_-- <= 0)
            {
                hpCnt_ = 15;
                ha_    = 1.f - expf(-6.2831853f * (20.f * powf(100.f, Clamp01(sm_[P_HP] + mod[DST_HPF] * .5f))) / sr);
            }

            seed_ ^= seed_ << 13; seed_ ^= seed_ >> 17; seed_ ^= seed_ << 5;
            const float white = (float)seed_ * 4.6566129e-10f - 1.f;
            float noise = white;
            if(nz > 0) switch(ncol) // couleurs de bruit, toutes au même volume
            {
                case 1: // PINK (filtre de Kellet)
                    pk_[0] = .99765f * pk_[0] + white * .099046f;
                    pk_[1] = .963f * pk_[1] + white * .2965164f;
                    pk_[2] = .57f * pk_[2] + white * 1.0526913f;
                    noise = (pk_[0] + pk_[1] + pk_[2] + white * .1848f) * .33f;
                    break;
                case 2: brn_ = brn_ * .995f + white * .1f; noise = brn_; break; // BROWN : grave, grondant
                case 3: // DIGITAL : registre à décalage court façon console 8 bits, métallique
                    if(++lfc_ >= 12) { lfc_ = 0; int b = ((lfsr_ >> 0) ^ (lfsr_ >> 6)) & 1; lfsr_ = (lfsr_ >> 1) | (b << 14); }
                    noise = (lfsr_ & 1) ? .58f : -.58f;
                    break;
                default: break;
            }

            float sum = 0;
            for(int vi = 0; vi < kVoices; vi++)
            {
                Voice &v = v_[vi];
                if(v.st == 0) continue;
                if(!v.gate && v.st < 4) v.st = 4;
                if(v.st == 1) { v.env += (at - v.env) * ac; if(v.env >= 1) { v.env = 1; v.st = 2; } } // charge RC
                else if(v.st == 2) v.env = sus + (v.env - sus) * dc;
                else v.env *= dc;
                v.ea += (v.env - v.ea) * vs;
                if(v.st == 4 && v.env < 1e-4f && v.ea < 1e-4f) { v.env = v.ea = 0; v.st = 0; continue; }

                if(--v.cnt <= 0) { v.cnt = 2048; v.dt = (Rand() * 2 - 1) * .05f * ag; } // dérive lente, ±5 cents (x AGE)
                v.dr += (v.dt - v.dr) * .0004f;
                v.pit += (v.tg - v.pit) * gc;
                float base = v.pit + mP + kVO[vi] * ag + v.dr + v.nd + wow;
                float fm = 1, f0 = 0;
                if(aFm > .0005f || aRing > .001f) f0 = Mtof(base);
                if(aFm > .0005f) // FM : un sinus module (exponentiellement, comme un vrai analogique) les 2 oscillateurs
                {
                    v.fmp += f0 * fRat / sr; if(v.fmp >= 1) v.fmp -= 1;
                    fm = exp2f(aFm * sinf(6.2831853f * v.fmp));
                }
                float sa = Osc(v.a, Mtof(base + octA * 12) * fm, wfA, modeA, ssA);
                float sb = Osc(v.b, Mtof(base + tB + mPB - v.dr * .7f) * fm, wfB, modeB, ssB);
                float rm = 0;
                if(aRing > .001f) // RING MOD : multiplié par un sinus accordé sur la note (RATIO)
                {
                    v.rmp += f0 * rRat / sr; if(v.rmp >= 1) v.rmp -= 1;
                    rm = sinf(6.2831853f * v.rmp) * 1.4f;
                    if(rSrc == 0) sa += aRing * (sa * rm - sa);
                    else if(rSrc == 1) sb += aRing * (sb * rm - sb);
                }
                float s = sa * mA + sb * mB;
                if(aRing > .001f && rSrc == 2) s += aRing * (s * rm - s);
                if(aSub > .001f) s += Sub(v, Mtof(base + octA * 12 - 12 * (subO + 1)), subW) * aSub * .9f;
                if(aFold > .001f) // FOLD : repliement d'onde façon West Coast
                {
                    float fo = sinf(1.5707963f * (s * (1 + aFold * 7) + fBias * aFold));
                    float w  = aFold * 4 > 1 ? 1 : aFold * 4;
                    s += w * (fo * .8f - s);
                }
                float x = (s + nz * noise) * .75f;
                if(aCr > .001f) // BITCRUSH : moins de bits, moins d'échantillons
                {
                    if(++v.bc >= bHold) { v.bc = 0; v.bh = floorf(x * bq + .5f) / bq; }
                    x += aCr * (v.bh - x);
                }
                if(aGr > .001f) x += aGr * (Grain(v, vi, x, gLen, gGap) - x);
                if(aFb > .001f) x += FastTanh(v.fbl * aFb * 3.f) * .45f; // FEEDBACK : la sortie du filtre revient à son entrée
                else v.fbl = 0;

                if(!(i & 1)) // coefficients du filtre un échantillon sur deux
                {
                    float fc = Mtof(cut + fenv * v.vf * v.env + (v.n - 60) * .5f + kVC[vi] * ag);
                    if(fc > sr * .45f) fc = sr * .45f;
                    if(fc < 15) fc = 15;
                    float f = fc / sr, f2 = f * f;
                    if(ft == FT_LADDER || ft == FT_DIODE)
                    {
                        float fcr = 1.873f * f2 * f + .4955f * f2 - .649f * f + .9988f;
                        v.tu = 1 - expf(-3.14159265f * f * fcr); // 2 pi (f/2) : suréchantillonné
                        v.rq = ft == FT_LADDER ? 4.f * res * 1.02f * (-3.9364f * f2 + 1.8409f * f + .9968f) : 12.5f * res;
                    }
                    else
                    {
                        float g = tanf(1.5707963f * f), R = ft == FT_SEM ? 1 - .97f * res : 1.05f - 1.7f * res;
                        v.tu = g; v.rq = R; v.fh = 1 / (1 + 2 * R * g + g * g);
                    }
                }
                float y;
                switch(ft)
                {
                    case FT_SEM: y = Svf(v, x * dg, false); break;
                    case FT_MS20: y = Svf(v, x * dg, true); break;
                    case FT_DIODE: y = Diode(v, x * .9f * dg); break;
                    default: y = Ladder(v, x * .8f * dg); // gras : les étages saturent dès que ça joue fort
                }
                if(aFb > .001f) v.fbl += fbk * (y - v.fbl);
                sum += y * dco * v.va * v.ea * mAmp;
            }
            sum *= gain;
            hlp_ += ha_ * (sum - hlp_);
            float o = sum - hlp_, in = o;
            if(os == OS_TAPE) // bande : saturation poussée et asymétrique, grave gonflé, aigus arrondis
            {
                o = FastTanh(o * 3.5f + .12f) - .1194f;
                hb_ += hbk * (o - hb_);
                o += hb_ * .7f;
                olp_ += olp * (o - olp_);
                o = olp_ * .45f;
            }
            else if(os == OS_FUZZ) // fuzz : écrêtage très dur et asymétrique, avec une octave au-dessus (redressement)
            {
                o *= 14.f;
                o = o > 0 ? o / (1 + o) : o / (1 - .6f * o);
                float a = fabsf(o);
                oct_ += .002f * (a - oct_);
                o += .45f * (a - oct_);
                olp_ += olp * (o - olp_);
                o = olp_ * .45f;
            }
            else if(os == OS_LOFI) // lo-fi : 12 kHz et 6 bits, façon vieil échantillonneur
            {
                if(++crc_ >= 4) { crc_ = 0; crh_ = floorf(FastTanh(o * 1.6f) * 32.f + .5f) * (1.f / 32.f); }
                o = crh_ * .75f;
            }
            else o = FastTanh(o * 1.3f) * .85f; // sortie propre, juste un peu saturée tout en haut
            if(os != OS_CLEAN) // TAPE, FUZZ, LO-FI : même volume perçu que CLEAN, pour comparer à l'oreille sans se faire tromper
            {
                lin_ += lk2 * (in * in - lin_);
                lout_ += lk2 * (o * o - lout_);
                float g = sqrtf((lin_ * 1.2f + 1e-9f) / (lout_ + 1e-9f));
                g = g < .1f ? .1f : g > 2.f ? 2.f : g;
                ag_ += .0005f * (g - ag_);
                o *= ag_;
            }
            out[i] = o;
        }
    }

  private:
    float    sr_ = 48000;
    Voice    v_[kVoices];
    uint32_t ts_ = 0, seed_ = 22222;
    int      held_[16], heldN_ = 0, hpCnt_ = 0;
    float    l_[2] = {0, 0}, vib_ = 0, hlp_ = 0, ha_ = 0;
    float    sm_[P_COUNT] = {};
    float    pk_[3] = {}, brn_ = 0;
    int      lfc_ = 0, lfsr_ = 1;
    float    sh_[2] = {}, lo_[2] = {};
    uint32_t cyc_[2] = {};
    int      ft_ = -1;
    float    vel_ = 1, olp_ = 0, hb_ = 0, oct_ = 0, crh_ = 0, wow_ = 0, lin_ = 0, lout_ = 0, ag_ = 1;
    int      crc_ = 0;
    bool     smInit_ = false;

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
            for(int k = 0; k < 5; k++) { v.a[k] = Rand(); v.b[k] = Rand(); }
            for(auto &x : v.s) x = 0;
            for(auto &x : v.t) x = 0;
            v.d4 = v.d5 = 0;
            v.sp = v.fmp = v.rmp = v.bh = v.fbl = 0;
            v.gl[0] = v.gl[1] = 0;
            v.gt[0] = 0; v.gt[1] = 240;
            if(p[P_GLIDE] < .01f) v.pit = n + det;
        }
        if((int)lrintf(p[P_GLMODE]) == GM_LEGATO && heldN_ <= 1) v.pit = n + det; // LEGATO : glisse seulement si une autre touche est tenue
        v.nd = (int)lrintf(p[P_AGE]) == AG_OLD ? (Rand() * 2 - 1) * .09f : 0;
        int vm = (int)lrintf(p[P_VEL]);
        v.va = vm == VL_FULL ? .15f + .85f * vel_ : vm == VL_SOFT ? .6f + .4f * vel_ : 1;
        v.vf = vm == VL_FULL ? .3f + .7f * vel_ : vm == VL_SOFT ? .7f + .3f * vel_ : 1;
        v.n = n; v.tg = n + det; v.gate = true; v.st = 1; v.cnt = 0; v.ts = ++ts_;
    }

    // SUB OSC : carré, sinus ou dent de scie, une ou deux octaves sous l'oscillateur A
    inline float Sub(Voice &v, float f, int w)
    {
        float dt = f / sr_, t = v.sp, q = t + dt;
        v.sp = q >= 1 ? q - 1 : q;
        if(w == 1) return sinf(6.2831853f * t);
        if(w == 2) return (2 * t - 1 - Blep(t, dt)) * .8f;
        float u = t + .5f;
        if(u >= 1) u -= 1;
        return ((t < .5f ? 1.f : -1.f) + Blep(t, dt) - Blep(u, dt)) * .8f;
    }

    // GRANULAR : la voix s'enregistre en continu, 2 têtes rejouent des grains (normal, octave en dessous ou au-dessus)
    __attribute__((noinline)) float Grain(Voice &v, int vi, float x, int len, int gap)
    {
        float *b = gGrain[vi];
        b[v.gw]  = x;
        v.gw     = (v.gw + 1) & (kGrainLen - 1);
        float o  = 0;
        for(int h = 0; h < 2; h++)
        {
            if(v.gl[h] > 0)
            {
                float ph = 1.f - (float)v.gl[h] / v.gL[h], w = 4 * ph * (1 - ph);
                int   i0 = (int)v.gp[h];
                float fr = v.gp[h] - i0;
                float a = b[i0 & (kGrainLen - 1)], c = b[(i0 + 1) & (kGrainLen - 1)];
                o += w * (a + fr * (c - a));
                v.gp[h] += v.gr[h];
                if(v.gp[h] >= kGrainLen) v.gp[h] -= kGrainLen;
                v.gl[h]--;
            }
            else if(--v.gt[h] <= 0)
            {
                float r = Rand();
                v.gr[h]  = r < .5f ? 1.f : r < .75f ? .5f : 2.f;
                float bk = (v.gr[h] > 1 ? len * 1.1f : 2.f) + Rand() * 2400.f;
                float st = v.gw - bk;
                v.gp[h]  = st < 0 ? st + kGrainLen : st;
                v.gl[h] = v.gL[h] = len;
                v.gt[h] = gap;
            }
        }
        return o * 1.2f;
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

    inline float Osc(float *ph, float f, float wf, int mode, const float *ssr)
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
        if(wf < .34f) // HARD SuperSaw : 5 dents de scie, plus on tourne vers la gauche, plus elles s'écartent
        {
            float d = (.34f - wf) / .34f;
            float gc = 1 - .3f * d, gs = .9f * d, s = 0;
            for(int k = 0; k < 5; k++)
            {
                float dk = dt * ssr[k];
                if(dk > .45f) dk = .45f;
                float t = ph[k], q = t + dk;
                s += (k ? gs : gc) * (2 * t - 1 - Blep(t, dk));
                ph[k] = q >= 1 ? q - 1 : q;
            }
            return s / sqrtf(gc * gc + 4 * gs * gs) * .8f;
        }
        float t = ph[0], q = t + dt;
        ph[0] = q >= 1 ? q - 1 : q;
        float saw = 2 * t - 1 - Blep(t, dt);
        if(wf < .44f) return saw;
        // Saw -> Pulse en fondu enchaîné (plus de clic), puis largeur d'impulsion
        float pw = wf < .5f ? .5f : .5f - (wf - .5f) * .9f;
        float pu = t < pw ? 1.f : -1.f;
        pu += Blep(t, dt);
        float u = t - pw;
        if(u < 0) u += 1;
        pu -= Blep(u, dt);
        pu *= .8f;
        if(wf < .56f) { float x = (wf - .44f) / .12f; return saw * (1 - x) + pu * x; }
        return pu;
    }

    // Rapports de fréquence des 5 dents du SuperSaw (communs aux 4 voix)
    static inline void SsRatios(float *r, float wf)
    {
        r[0] = 1;
        if(wf >= .34f) return;
        float d = (.34f - wf) / .34f, dd = d * (.35f + .65f * d);
        float a = exp2f(kSS[1] * dd * (1.f / 12.f)), b = exp2f(kSS[3] * dd * (1.f / 12.f));
        r[1] = a; r[2] = 1 / a; r[3] = b; r[4] = 1 / b;
    }

    // Ladder 4 pôles façon Moog (modèle de Huovilainen), chaque étage sature, suréchantillonné x2
    __attribute__((noinline)) static float Ladder(Voice &v, float in)
    {
        const float tune = v.tu, rq = v.rq;
        for(int j = 0; j < 2; j++)
        {
            v.s[0] += tune * (FastTanh(in - rq * v.d5) - v.t[0]);
            v.t[0] = FastTanh(v.s[0]);
            v.s[1] += tune * (v.t[0] - v.t[1]);
            v.t[1] = FastTanh(v.s[1]);
            v.s[2] += tune * (v.t[1] - v.t[2]);
            v.t[2] = FastTanh(v.s[2]);
            v.s[3] += tune * (v.t[2] - FastTanh(v.s[3]));
            v.d5 = (v.s[3] + v.d4) * .5f;
            v.d4 = v.s[3];
        }
        return v.d5 * (1 + .5f * rq) * 1.5f; // le grave baisse quand la résonance monte, comme sur un vrai Moog
    }

    // Diode ladder 3 pôles (18 dB/oct) façon TB-303 : rétroaction asymétrique, grave qui se creuse avec la résonance
    __attribute__((noinline)) static float Diode(Voice &v, float in)
    {
        const float tune = v.tu, rq = v.rq;
        for(int j = 0; j < 2; j++)
        {
            float fb = FastTanh(v.d5 * 1.3f + .45f) - .4219f; // diodes : très asymétrique, harmoniques paires, son « squelchy »
            v.s[0] += tune * (FastTanh(in - rq * fb) - v.t[0]);
            v.t[0] = FastTanh(v.s[0]);
            v.s[1] += tune * (v.t[0] - v.t[1]);
            v.t[1] = FastTanh(v.s[1]);
            v.s[2] += tune * (v.t[1] - FastTanh(v.s[2]));
            v.d5 = (v.s[2] + v.d4) * .5f;
            v.d4 = v.s[2];
        }
        return v.d5 * (1 + .3f * rq) * 1.15f; // le grave se creuse franchement avec la résonance, comme une 303
    }

    // SVF 12 dB/oct à 2 fois la fréquence (TPT) avec un étage saturé dans la boucle :
    // SEM (OTA, rond et doux) ou MS-20 (entrée poussée, écrêtage à diodes asymétrique, peut hurler)
    __attribute__((noinline)) static float Svf(Voice &v, float in, bool ms)
    {
        const float g = v.tu, R = v.rq, h = v.fh;
        float lp = 0;
        if(ms) in = FastTanh(in * 3.f); // MS-20 : entrée poussée
        for(int j = 0; j < 2; j++)
        {
            float hp = (in - (2 * R + g) * v.s[0] - v.s[1]) * h;
            float v1 = g * hp, bp = v1 + v.s[0];
            bp = ms ? (bp > 0 ? bp / (1 + .6f * bp) : bp / (1 - .45f * bp)) : FastTanh(bp * .35f) * 2.857f; // diodes dures et asymétriques / OTA très propre
            v.s[0] = bp + v1;
            float v2 = g * bp;
            lp = v2 + v.s[1];
            v.s[1] = lp + v2;
        }
        return ms ? lp * .75f : lp * 1.05f;
    }
};
#pragma GCC pop_options
