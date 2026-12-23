// CHAOS SEED V1 : moteur sonore. Portage direct de dsp.js (simulateur web).
// Aucune dependance materielle : se compile aussi sur ordinateur pour les tests.
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>

namespace chaos
{
constexpr int   kSr    = 48000;
constexpr int   kDelay = kSr * 2; // 2 s par canal, en SDRAM
constexpr int   kGrain = kSr;     // 1 s
constexpr int   kModes = 6;
constexpr float kTau   = 6.2831853f;

//                              sin   tri   saw   sqr   drive fbMax lp    xmod  am    white digi  dust  glitch srr
static const float kMode[kModes][14] = {
    /* ORGANIC    */ {.60f, .40f, 0, 0, 1.6f, 1.02f, .45f, .35f, .25f, .60f, .10f, .30f, .04f, .3f},
    /* INDUSTRIAL */ {0, 0, .5f, .5f, 7.0f, 1.16f, .65f, .30f, .40f, .50f, .50f, .20f, .08f, .6f},
    /* GLITCH     */ {.1f, 0, .2f, .7f, 2.5f, 1.0f, .95f, .50f, .60f, .10f, .80f, .70f, .90f, 1},
    /* DRONE      */ {.35f, .25f, .40f, 0, 2.2f, 1.08f, .20f, .12f, .10f, .80f, 0, .15f, .02f, .15f},
    /* CHAOS      */ {.25f, .15f, .3f, .3f, 4.5f, 1.14f, .65f, 1.4f, .55f, .30f, .50f, .50f, .35f, .8f},
    /* CLEAN      */ {.65f, .35f, 0, 0, 1.0f, .98f, .45f, .15f, .10f, .60f, .10f, .30f, 0, .2f}};
static const float kDepth[8]      = {.45f, .8f, .6f, .5f, .7f, .8f, .65f, 0};
static const float kDepthClean[8] = {.22f, .5f, .4f, .3f, .45f, .5f, .35f, 0};

// sin(2 pi x), erreur < 2e-4, pour tout x raisonnable
inline float SinT(float x)
{
    x -= floorf(x + .5f); // -0,5 .. 0,5
    if(x > .25f) x = .5f - x;
    else if(x < -.25f) x = -.5f - x;
    const float z = x * x;
    return x * (6.2831853f + z * (-41.341702f + z * (81.605249f + z * (-76.70586f + z * 42.0587f))));
}
inline float SinR(float x) { return SinT(x * .15915494f); }
// tanh, erreur < 2e-4
inline float Tanh(float x)
{
    if(x > 4.9f) return .99989f;
    if(x < -4.9f) return -.99989f;
    const float z = x * x;
    return x * (135135.f + z * (17325.f + z * (378.f + z))) / (135135.f + z * (62370.f + z * (3150.f + z * 28.f)));
}

struct Params
{
    float    v[8] = {.4f, .2f, .1f, .4f, 0, .2f, .5f, .5f}; // OSC FM NOISE FEEDBACK CRUSH FOLD TIME CHAOS
    uint8_t  kick = 0;  // un bit par encodeur appuye
    uint8_t  mode = 0, type = 1;
    bool     freeze = false, on = false, mono = false;
    uint16_t destroy = 0; // un bit par eclat
    float    speed = .45f, slew = .2f, vol = .5f, wamt = .5f, mut = .3f;
    int      osc2 = 7, wire = 0;
};

class Engine
{
  public:
    Params p;
    // Lus par l'ecran
    float eff[8], x[8], lvl = 0, scope[128];
    volatile int sc = 0;
    int   wire = 0, pw = -1;
    int   resets = 0;

    void Init(float *dl, float *dr, float *gb, uint32_t seed)
    {
        dl_ = dl; dr_ = dr; gb_ = gb; seed_ = seed ? seed : 1;
        static const float x0[8] = {.31f, .47f, .62f, .23f, .71f, .55f, .39f, .83f};
        for(int i = 0; i < 8; i++) { s_[i] = eff[i] = p.v[i]; x[i] = x0[i]; y_[i] = kv_[i] = 0; }
        for(int i = 0; i < 9; i++) act_[i] = 0;
        for(int i = 0; i < 14; i++) m_[i] = kMode[p.mode][i];
        memset(scope, 0, sizeof scope);
        SetWire(p.wire); pw = p.wire;
        Reset(); resets = 0;
    }
    float (*rndHook)() = nullptr; // tests seulement
    float Rnd()
    {
        if(rndHook) return rndHook();
        seed_ ^= seed_ << 13; seed_ ^= seed_ >> 17; seed_ ^= seed_ << 5;
        return (seed_ >> 8) * (1.f / 16777216.f);
    }

    // Un cablage = un numero. Chaque numero donne toujours la meme machine (la meme que dans le simulateur).
    void SetWire(int n)
    {
        wire = n;
        uint32_t a = (uint32_t)n * 2654435761u; if(!a) a = 1;
        auto R = [&a] { a ^= a << 13; a ^= a >> 17; a ^= a << 5; return (float)(a / 4294967296.0); };
        for(int i = 0; i < 64; i++) W_[i] = n && R() < .28f ? R() * 2 - 1 : 0;
        b1_ = n && R() < .4f; b2_ = n && R() < .5f; b3_ = n && R() < .4f;
    }

    void Process(const float *inL, const float *inR, float *L, float *R, int n)
    {
        constexpr int   N = kDelay, G = kGrain;
        constexpr float h = .5f / kSr;
        const float *m = m_, *A = act_;
        for(int i = 0; i < n; i++)
        {
            if((k_++ & 15) == 0) Control();
            xaP_ += xaI_;
            if(xaP_ >= 1) { xaP_ -= 1; const float a = xaR_ * xa_ * (1 - xa_); xa_ = a > .001f && a < .9999f ? a : .41f; }
            const float xs = (xa_ - .55f) * 2, self = b2_ ? fbS_ * wk_ * 5 : 0;
            float a = 0;
            for(int q = 0; q < 2; q++) // surechantillonnage 2x
            {
                p2_ += f2_ * (1 + m[7] * fmI_ * .35f * o1_) * h; p2_ -= floorf(p2_); o2_ = Wave(p2_);
                p1_ += f1_ * (1 + fmI_ * o2_ + xc_ * 5 * xs + self) * h; p1_ -= floorf(p1_); o1_ = Wave(p1_);
                float s = (o1_ * .62f + o2_ * .38f) * (1 - m[8] + m[8] * (.5f + o2_));
                if(fold_ > .005f) s += (SinT(fg_ * s * .25f) - s) * Min(1, fold_ * 4);
                a += s * .5f;
            }
            digP_ += dgI_; if(digP_ >= 1) { digP_ -= 1; dig_ = Rnd() < .5f ? -1 : 1; }
            if(Rnd() < nz_ * 90 / kSr) dust_ = Rnd() < .5f ? -2 : 2;
            dust_ *= .98f;
            const float ns = ((Rnd() * 2 - 1) * m[9] + dig_ * m[10] * .7f + dust_ * m[11]) * nz_ * nz_ * 1.5f;
            a = a * (1 - .92f * nz_) + ns * .6f;
            a += ((inL ? inL[i] : 0) + (inR ? inR[i] : 0)) * .8f;
            // 9 MARTEAU
            hP_ += hR_ / kSr; if(hP_ >= 1) { hP_ -= 1; hA_ = 0; }
            if(A[8] > .001f)
            {
                const float t = hP_ / hR_;
                hA_ += (38 + 2600 * expf(-t * 90)) / kSr; hA_ -= floorf(hA_);
                a = a * (1 - .8f * A[8]) + Tanh(SinT(hA_) * 6) * expf(-t * 14) * 1.3f * A[8];
            }
            // 6 LAMES
            if(A[5] > .001f) { rP_ += rI_; rP_ -= floorf(rP_); a *= 1 - A[5] + A[5] * (rP_ < .5f ? 1.6f : -1.6f); }
            // 1 BEGAIE et 7 ENVERS
            gb_[gw_] = a; if(++gw_ >= G) gw_ = 0;
            gMix_ += ((gOn_ ? 1 : 0) - gMix_) * .03f;
            if(gOn_) { gOn_--; gG_ = gb_[(gSt_ + gPos_) % G]; if(++gPos_ >= gLen_) gPos_ = 0; }
            if(gMix_ > .001f) a += (gG_ - a) * gMix_;
            if(A[6] > .001f) { rv_ -= rs_; if(rv_ < 0) rv_ += G; int j = (int)rv_; if(j >= G) j = G - 1; a += (gb_[j] * 1.4f - a) * A[6]; }
            else rv_ = gw_;
            // Reduction d'echantillonnage et de bits, 4 POURRI
            holdP_ += hInc_;
            if(holdP_ >= 1)
            {
                holdP_ -= 1; hold_ = crOn_ ? floorf(a * crQ_ + .5f) / crQ_ : a;
                if(A[3] > .01f)
                {
                    const int b = (int)(Clamp(a, -1, 1) * 127) + 128;
                    hold_ += (((b ^ (b >> 1) ^ rot_) & 255) / 127.f - 1 - hold_) * A[3];
                }
            }
            a = Tanh(hold_ * drv_) / (1 + (drv_ - 1) * .06f) * (1 - .6f * nz_) + ns * .6f;
            // 3 HURLE : filtre resonant qui se module lui-meme
            if(fx_ > .001f)
            {
                const float f = Clamp(cut_ * (1 + .6f * s1_), .01f, .9f), hp = a - s2_ - .12f * s1_;
                s1_ = Tanh(s1_ + f * hp); s2_ = Tanh((s2_ + f * s1_) * .9f) * 1.1f;
                a += (Tanh(s1_ * 2.5f) - a) * fx_;
            }
            float l, r; const int w = w_;
            if(fz_)
            {
                l = dl_[(w - fl_ + N) % N]; r = dr_[(w - fr_ + N) % N];
                dl_[w] = l; dr_[w] = r; l *= 1.1f; r *= 1.1f;
            }
            else
            {
                tm_ += (tT_ - tm_) * tmK_;
                const float td = Max(2, tm_ * (b3_ ? 1 + o2_ * .05f * wk_ : 1));
                l = Read(dl_, w, Min(N - 2, td)); r = Read(dr_, w, Min(N - 2, td * 1.063f));
                lpl_ += (l - lpl_) * lpc_; lpr_ += (r - lpr_) * lpc_;
                hl_ += (lpl_ - hl_) * .003f; hr_ += (lpr_ - hr_) * .003f;
                float fl = lpl_ - hl_, fr = lpr_ - hr_; const float c = fbk_;
                if(b1_ && cl_ < .5f) { fl += (SinR(fl * 5) - fl) * .5f; fr += (SinR(fr * 5.3f) - fr) * .5f; }
                dl_[w] = Tanh(a * .7f + (fl * .7f + fr * .3f) * c);
                dr_[w] = Tanh(a * .7f + (fr * .7f + fl * .3f) * c);
                const float o = Min(1, c * 1.6f); l = fl * o; r = fr * o;
            }
            if(++w_ >= N) w_ = 0;
            l = a * .6f + l * .8f; r = a * .6f + r * .8f; fbS_ = l;
            // 5 COUPURE
            chG_ += ((A[4] > .5f ? chop_ : 1) - chG_) * .03f; l *= chG_; r *= chG_;
            // Securite : anti-continu, garde NaN, limiteur de crete
            dcL_ = l - xl_ + .9985f * dcL_; xl_ = l; dcR_ = r - xr_ + .9985f * dcR_; xr_ = r; l = dcL_; r = dcR_;
            if(!(fabsf(l) + fabsf(r) < 50)) { Reset(); l = r = 0; }
            const float pk = Max(fabsf(l), fabsf(r)); env_ = pk > env_ ? pk : env_ * .9997f;
            const float g = env_ > .7f ? .7f / env_ : 1; l *= g; r *= g;
            lvl += (pk * g - lvl) * .002f;
            if(++scD_ >= 4) { scD_ = 0; if(sc < 128) { scope[sc] = l; sc = sc + 1; } }
            if(p.mono) l = r = (l + r) * .5f;
            L[i] = l * vol_; R[i] = r * vol_;
        }
    }

  private:
    static float Min(float a, float b) { return a < b ? a : b; }
    static float Max(float a, float b) { return a > b ? a : b; }
    static float Clamp(float x, float a, float b) { return x < a ? a : x > b ? b : x; }
    float Wave(float ph) const
    {
        const float *m = m_;
        return SinT(ph) * m[0] + (1 - 4 * fabsf(ph - .5f)) * m[1] + (2 * ph - 1) * m[2] * .8f + (ph < .5f ? 1 : -1) * m[3] * .7f;
    }
    static float Read(const float *b, int w, float d)
    {
        // separe l'entier de la fraction avant d'enrouler : garde toute la precision d'un float
        const int di = (int)d; const float f = d - di;
        int j = w - di; if(j < 0) j += kDelay; if(j >= kDelay) j -= kDelay;
        int k = j - 1; if(k < 0) k += kDelay;
        return b[j] + (b[k] - b[j]) * f;
    }
    // Toutes les 16 trames (3 kHz)
    void Control()
    {
        constexpr float dt = 16.f / kSr;
        static const float sm = 1 - expf(-dt / .012f), mm = 1 - expf(-dt / .06f), am = 1 - expf(-dt / .0015f), vm = 1 - expf(-dt / .02f);
        float *A = act_;
        if(p.wire != pw) { pw = p.wire; SetWire(p.wire); }
        for(int i = 0; i < 8; i++) s_[i] += (p.v[i] - s_[i]) * sm;
        for(int i = 0; i < 14; i++) m_[i] += (kMode[p.mode][i] - m_[i]) * mm;
        cl_ += ((p.mode == 5 ? 1 : 0) - cl_) * mm; // 0 = moteur violent, 1 = CLEAN
        const float cl = cl_; auto mix = [cl](float a, float b) { return a + (b - a) * cl; };
        wk_ = p.wamt * (1 - cl);
        const float ch = s_[7], amt = p.type == 0 ? 0 : p.type == 1 ? ch : .5f + .5f * ch;
        // Les accidents ne partent que sous les doigts
        if((p.destroy & ~pds_) && Rnd() < p.mut) SetWire(1 + (int)(Rnd() * 998));
        if((p.destroy & 64) && !(pds_ & 64)) rv_ = gw_;
        pds_ = p.destroy;
        for(int i = 0; i < 9; i++) A[i] += ((p.destroy >> i & 1) - A[i]) * am;
        // Suites logistiques couplees : x = r.x.(1-x)
        const float r = 3.5f - .05f * cl + (.499f + .05f * cl) * Max(ch, p.type == 2 ? .6f : 0);
        clk_ += dt * mix(.5f, .25f) * powf(60, p.speed) * (p.destroy ? 3 : 1);
        if(clk_ >= 1)
        {
            clk_ -= floorf(clk_);
            for(int i = 0; i < 8; i++)
            {
                float a = x[i] + .02f * (x[(i + 1) & 7] - x[i]) + (Rnd() - .5f) * 1e-4f;
                a = r * a * (1 - a); x[i] = a > .001f && a < .9999f ? a : .37f;
            }
        }
        jt_ -= dt;
        if(jt_ <= 0)
        {
            jt_ = .02f + .11f * Rnd2(); tele_ = powf(2, floorf(Rnd() * 8) - 4); chop_ = Rnd() < .5f ? 0 : 1;
            rI_ = 40 * powf(80, Rnd()) / kSr; rot_ = (int)(Rnd() * 255); cutT_ = .04f + .7f * Rnd2();
            static const float rs[5] = {.5f, 1, 1, 2, 3}; rs_ = rs[(int)(Rnd() * 5) % 5]; hR_ = 5 + 28 * Rnd();
            for(int i = 0; i < 8; i++) kv_[i] = Rnd();
        }
        const float sl = 1 - expf(-dt / (.0008f + 1.2f * p.slew * p.slew));
        for(int i = 0; i < 8; i++) y_[i] += (x[i] * 2 - 1.1f - y_[i]) * sl;
        for(int i = 0; i < 8; i++)
        {
            float e = s_[i];
            if(i < 7)
            {
                // A zero un reglage est coupe, a fond il est a fond : le chaos ne peut pas le deplacer
                const float open = i == 0 || i == 6 ? 1 : Min(1, Min(s_[i] * 2.5f, (1 - s_[i]) * 3));
                float mo = amt * mix(kDepth[i], kDepthClean[i]) * y_[i], c = 0;
                for(int j = 0; j < 8; j++) c += W_[i * 8 + j] * (s_[j] - .5f + y_[j] * amt);
                mo += c * wk_ * .4f; e += mo * open; e += (kv_[i] - e) * A[7] * .8f;
                if(p.kick >> i & 1) e = kv_[i];
                if(cl > .5f) e = Clamp(e, 0, 1);
                e = fmodf(fabsf(e), 2); if(e > 1) e = 2 - e; // rebondit aux limites
            }
            eff[i] = e;
        }
        vol_ += ((p.on ? p.vol * p.vol * 1.2f : 0) - vol_) * vm;
        const float *e = eff, chx = p.kick >> 7 & 1 ? 1 : ch;
        fall_ = A[1] > .5f ? Max(.015f, fall_ * (1 - dt * 6)) : fall_ + (1 - fall_) * Min(1, dt * 25);
        f1_ = mix(18, 20) * powf(2, e[0] * mix(7.5f, 7)) * fall_ * (1 + A[7] * (tele_ - 1));
        f2_ = f1_ * powf(2, p.osc2 / 12.f) * 1.004f;
        const float fmO = Min(1, e[1] * 3);
        fmI_ = e[1] * e[1] * mix(14, 8) + chx * chx * 1.5f * (1 - cl) * fmO;
        fold_ = e[5]; fg_ = 1 + fold_ * mix(14, 8);
        const float cr = Min(1, e[4] + A[3] * .5f);
        crQ_ = powf(2, 13 - 12 * sqrtf(cr)); crOn_ = cr > .01f; hInc_ = 1 / (1 + cr * cr * 70 * m_[13]);
        drv_ = m_[4] * (1 + 1.5f * chx * (1 - cl)); fbk_ = e[3] * m_[5] * 1.08f + A[2] * .5f;
        tT_ = A[2] > .5f ? kSr * (.0015f + .006f * kv_[6]) : .002f * powf(600, e[6]) * kSr;
        tmK_ = A[2] > .5f ? .01f : .00015f + .0008f * chx * chx * (1 - cl);
        lpc_ = 1 - expf(-kTau * (300 + 14000 * m_[6]) / kSr);
        nz_ = e[2]; xc_ = chx * chx * mix(1, .6f) * fmO; xaI_ = (60 + 9000 * chx * chx) / kSr; xaR_ = 3.57f + .429f * chx;
        dgI_ = (400 + 12000 * e[2]) / kSr;
        fx_ = Min(1, A[2] + .4f * chx * amt * (1 - cl) * Min(1, e[3] * 2)); cut_ += (cutT_ - cut_) * .08f;
        if(!gOn_ && (A[0] > .5f || Rnd() < m_[12] * (.1f + e[4]) * 8 * dt))
        {
            gLen_ = (int)(kSr * (.002f + .1f * Rnd2())); gOn_ = gLen_ * (2 + (int)(Rnd() * 9));
            gSt_ = (gw_ - gLen_ + kGrain) % kGrain; gPos_ = 0;
        }
        if(p.freeze && !fz_) { fl_ = Max(64, tm_ + .5f); fr_ = Min(kDelay - 1, Max(64, tm_ * 1.063f + .5f)); }
        fz_ = p.freeze;
    }
    float Rnd2() { const float a = Rnd(); return a * Rnd(); }
    void Reset()
    {
        memset(dl_, 0, kDelay * sizeof(float)); memset(dr_, 0, kDelay * sizeof(float)); memset(gb_, 0, kGrain * sizeof(float));
        lpl_ = lpr_ = hl_ = hr_ = dcL_ = dcR_ = xl_ = xr_ = env_ = hold_ = gG_ = p1_ = p2_ = o1_ = o2_ = s1_ = s2_ = fbS_ = 0;
        tm_ = .3f * kSr; resets++;
    }

    float *dl_ = nullptr, *dr_ = nullptr, *gb_ = nullptr;
    uint32_t seed_ = 1, k_ = 0;
    float s_[8], y_[8], kv_[8], act_[9], m_[14], W_[64];
    bool  b1_ = false, b2_ = false, b3_ = false, crOn_ = false, fz_ = false;
    uint16_t pds_ = 0;
    float cl_ = 0, wk_ = 0, xa_ = .4f, xaP_ = 0, xaI_ = 0, xaR_ = 3.6f, clk_ = 0, jt_ = 0, p1_ = 0, p2_ = 0, o1_ = 0, o2_ = 0, fall_ = 1, tele_ = 1;
    float dig_ = 0, digP_ = 0, dust_ = 0, hold_ = 0, holdP_ = 1, tm_ = 0, lpl_ = 0, lpr_ = 0, hl_ = 0, hr_ = 0, gMix_ = 0, gG_ = 0, rv_ = 0, rs_ = 1;
    float s1_ = 0, s2_ = 0, cut_ = .1f, cutT_ = .1f, chop_ = 1, chG_ = 1, rP_ = 0, rI_ = .01f, hP_ = 1, hR_ = 12, hA_ = 0, vol_ = 0, env_ = 0;
    float dcL_ = 0, dcR_ = 0, xl_ = 0, xr_ = 0, fbS_ = 0, f1_ = 0, f2_ = 0, fmI_ = 0, fold_ = 0, fg_ = 1, crQ_ = 1, hInc_ = 1, drv_ = 1, fbk_ = 0;
    float tT_ = 0, tmK_ = 0, lpc_ = 0, nz_ = 0, xc_ = 0, dgI_ = 0, fx_ = 0;
    int   w_ = 0, fl_ = 64, fr_ = 64, gw_ = 0, gOn_ = 0, gLen_ = 1, gPos_ = 0, gSt_ = 0, rot_ = 0x55, scD_ = 0;
};
} // namespace chaos
