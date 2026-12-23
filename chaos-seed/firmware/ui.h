// CHAOS SEED V1 : reglages, presets, menu et dessins de l'ecran. Aucune dependance materielle.
#pragma once
#include "chaos_dsp.h"
#include "font5x7.h"
#include <cstdio>
#include <cstdlib>
#include <initializer_list>

namespace chaos
{
enum Page { PG_MAIN, PG_CHAOS, PG_ROUTING, PG_PRESETS, PG_SYSTEM, PG_COUNT };
constexpr int kPresets = 8, kVolume = 8, kFreeze = 0, kRandom = 1, kModeKey = 2; // touches 3 a 11 = DESTROY 1 a 9

struct Preset
{
    char    name[16];
    float   v[8];
    uint8_t mode, type;
    float   speed, slew;
    int16_t osc2, wire;
    float   wamt, mut;
};
// Ce qui survit a l'extinction
struct Bank
{
    uint32_t version;
    Preset   pre[kPresets];
    uint8_t  cur, mono, fzLatch, dsLatch;
    bool operator!=(const Bank &o) const { return memcmp(this, &o, sizeof(Bank)) != 0; }
};
constexpr uint32_t kBankVersion = 0xC4A05001;

static const Preset kFactory[kPresets] = {
    //                 OSC   FM    NOISE FBK   CRUSH FOLD  TIME  CHAOS  mode type speed slew  osc2 wire wamt mut
    {"DISJONCTE",     {.3f, .4f, .25f, .6f, .2f, .35f, .4f, .7f}, 4, 1, .55f, .12f, 7, 214, .6f, .35f},
    {"ABATTOIR",      {.12f, .35f, .35f, .75f, .3f, .6f, .2f, .6f}, 1, 1, .5f, .1f, -12, 77, .7f, .2f},
    {"INSECTES",      {.72f, .6f, .3f, .55f, .6f, .2f, .08f, .8f}, 2, 2, .75f, .03f, 13, 431, .5f, .5f},
    {"MESSE NOIRE",   {.16f, .12f, .15f, .88f, 0, .35f, .9f, .35f}, 3, 1, .15f, .7f, 6, 12, .4f, .1f},
    {"COURT CIRCUIT", {.45f, .8f, .5f, .5f, .8f, .5f, .02f, .95f}, 4, 2, .85f, 0, 1, 666, .9f, .8f},
    {"POSSEDE",       {.38f, .5f, .05f, .92f, .05f, .25f, .55f, .55f}, 0, 1, .4f, .35f, 11, 305, .8f, .3f},
    {"CONCASSEUR",    {.05f, .2f, .7f, .8f, .5f, .9f, .04f, .5f}, 1, 2, .35f, .05f, 0, 858, .6f, .3f},
    {"CLEAN",         {.36f, .18f, .12f, .55f, 0, .12f, .72f, .25f}, 5, 1, .2f, .75f, 7, 0, .3f, 0}};

static const char *const kKnob[9]   = {"OSC", "FM", "NOISE", "FEEDBACK", "CRUSH", "FOLD", "TIME", "CHAOS", "VOLUME"};
static const char *const kModeN[6]  = {"ORGANIC", "INDUSTRIAL", "GLITCH", "DRONE", "CHAOS", "CLEAN"};
static const char *const kTypeN[3]  = {"MANUAL", "HYBRID", "AUTO"};
static const char *const kPageN[5]  = {"MAIN", "CHAOS", "ROUTING", "PRESETS", "SYSTEM"};
static const char *const kAccN[9]   = {"BEGAIE", "CHUTE", "HURLE", "POURRI", "COUPURE", "LAMES", "ENVERS", "AILLEURS", "MARTEAU"};

class Ui
{
  public:
    Params  p;      // envoye au moteur
    Bank    bank;
    bool    wantSave = false; // a ecrire en memoire par la boucle principale
    uint8_t fb[128 * 64];     // image, un octet par pixel
    int     lit = 0;          // pixels allumes, pour limiter le courant de l'ecran

    void Init(uint32_t seed)
    {
        seed_ = seed ? seed : 1;
        Factory(bank); Load(0, 0); p.on = true;
    }
    static void Factory(Bank &b)
    {
        memset(&b, 0, sizeof b); b.version = kBankVersion; b.fzLatch = 1;
        for(int i = 0; i < kPresets; i++)
        {
            Preset &d = b.pre[i]; const Preset &s = kFactory[i]; // champ par champ : pas d'octets de remplissage aleatoires
            strncpy(d.name, s.name, 15); for(int k = 0; k < 8; k++) d.v[k] = s.v[k];
            d.mode = s.mode; d.type = s.type; d.speed = s.speed; d.slew = s.slew; d.osc2 = s.osc2; d.wire = s.wire; d.wamt = s.wamt; d.mut = s.mut;
        }
    }
    // Refuse une memoire vide, ancienne ou abimee
    static bool Valid(const Bank &b)
    {
        if(b.version != kBankVersion || b.cur >= kPresets || b.mono > 1 || b.fzLatch > 1 || b.dsLatch > 1) return false;
        for(const Preset &q : b.pre)
        {
            if(q.name[15] || q.mode >= kModes || q.type > 2 || q.osc2 < -24 || q.osc2 > 24 || q.wire < 0 || q.wire > 999) return false;
            for(float f : q.v) if(!(f >= 0 && f <= 1)) return false;
            for(float f : {q.speed, q.slew, q.wamt, q.mut}) if(!(f >= 0 && f <= 1)) return false;
        }
        return true;
    }
    void SetBank(const Bank &b, uint32_t now) { bank = b; p.mono = b.mono; Load(b.cur, now); }

    // --- commandes
    void Turn(int k, int d, uint32_t now) // d en crans, signe = sens
    {
        const int a = d < 0 ? -d : d; // plus on tourne vite, plus ca avance
        const float st = a >= 4 ? .05f : a >= 2 ? .03f : .015f;
        p.v[k] = Cl(p.v[k] + d * st); Show(k, now);
    }
    void Push(int k, bool down, uint32_t now)
    {
        if(down) { p.kick |= 1 << k; Show(k, now); } else p.kick &= ~(1 << k);
    }
    void Volume(float v, uint32_t now, bool show) { p.vol = Cl(v); if(show) Show(kVolume, now); }
    void Touch(uint16_t now12, uint32_t now) // les 12 zones, un bit chacune
    {
        const uint16_t dn = now12 & ~touch_, up = touch_ & ~now12; touch_ = now12;
        if(dn >> kFreeze & 1) p.freeze = bank.fzLatch ? !p.freeze : true;
        if((up >> kFreeze & 1) && !bank.fzLatch) p.freeze = false;
        if(dn >> kModeKey & 1) { p.mode = (p.mode + 1) % kModes; Say(kModeN[p.mode], now); }
        if(dn >> kRandom & 1) RandomMachine(now);
        if(bank.dsLatch) p.destroy ^= dn >> 3; else p.destroy = now12 >> 3;
    }
    void MenuTurn(int d, uint32_t now)
    {
        tI_ = -1;
        for(; d; d -= d > 0 ? 1 : -1)
        {
            const int q = d > 0 ? 1 : -1;
            if(!in_) page_ = (page_ + q + PG_COUNT) % PG_COUNT;
            else if(edit_) Change(q);
            else row_ = Ci(row_ + q, 0, Rows() - 1);
        }
        (void)now;
    }
    void MenuPress(uint32_t now)
    {
        tI_ = -1;
        if(!in_) { if(Rows()) { in_ = true; row_ = 0; edit_ = false; } return; }
        if(page_ == PG_PRESETS)
        {
            if(row_ == 0) saving_ = !saving_;
            else if(saving_) Store(row_ - 1, now);
            else Load(row_ - 1, now);
        }
        else if(page_ == PG_SYSTEM && row_ == 4) { const Bank o = bank; Factory(bank); bank.mono = o.mono; bank.fzLatch = o.fzLatch; bank.dsLatch = o.dsLatch; Load(0, now); wantSave = true; }
        else { if(edit_ && page_ == PG_SYSTEM && row_ != 1) wantSave = true; edit_ = !edit_; }
    }
    void MenuBack() { if(edit_) { if(page_ == PG_SYSTEM && row_ != 1) wantSave = true; edit_ = false; } else in_ = saving_ = false; }
    void Load(int i, uint32_t now)
    {
        const Preset &q = bank.pre[i];
        for(int k = 0; k < 8; k++) p.v[k] = q.v[k];
        p.mode = q.mode; p.type = q.type; p.speed = q.speed; p.slew = q.slew; p.osc2 = q.osc2; p.wire = q.wire; p.wamt = q.wamt; p.mut = q.mut;
        bank.cur = i; Say(q.name, now);
    }
    void Store(int i, uint32_t now)
    {
        Preset &q = bank.pre[i];
        if(i != bank.cur) { memset(q.name, 0, sizeof q.name); snprintf(q.name, sizeof q.name, "PERSO %d", i + 1); }
        for(int k = 0; k < 8; k++) q.v[k] = p.v[k];
        q.mode = p.mode; q.type = p.type; q.speed = p.speed; q.slew = p.slew; q.osc2 = p.osc2; q.wire = p.wire; q.wamt = p.wamt; q.mut = p.mut;
        bank.cur = i; saving_ = false; wantSave = true; char t[16]; snprintf(t, sizeof t, "SAUVE %d", i + 1); Say(t, now);
    }
    void RandomMachine(uint32_t now)
    {
        const float a = R();
        p.v[0] = .05f + .8f * R(); p.v[1] = a * R(); p.v[2] = R() * R(); p.v[3] = .25f + .72f * R(); p.v[4] = R() < .35f ? 0 : R();
        p.v[5] = R(); p.v[6] = R(); p.v[7] = .3f + .69f * R(); p.wire = 1 + (int)(R() * 998); p.osc2 = (int)(R() * 37) - 12; p.speed = .15f + .8f * R(); p.slew = R() * R();
        char t[16]; snprintf(t, sizeof t, "MACHINE %d", p.wire); Say(t, now);
    }
    void Say(const char *t, uint32_t now) { strncpy(note_, t, sizeof note_ - 1); noteT_ = now; noted_ = true; }
    // Un eclat peut avoir recable la machine : l'ecran et les presets suivent
    void Follow(const Engine &e) { if(e.pw == p.wire && e.wire != p.wire) p.wire = e.wire; }
    int  Page() const { return page_; }

    // --- ecran, environ 30 images par seconde
    void Draw(uint32_t now, const float *scope, const float *x, float lvl)
    {
        memset(fb, 0, sizeof fb); sc_ = scope; x_ = x; lvl_ = lvl;
        int cz = -1; for(int i = 8; i >= 0 && cz < 0; i--) if(p.destroy >> i & 1) cz = i;
        bool inv = false;
        if(now < 700) { Txt("CHAOS", 34, 16, 1, 2); Txt("SEED", 52, 38); }
        else if(tI_ >= 0 && now - tT_ < 1100) Gesture(tI_, tI_ == kVolume ? p.vol : p.v[tI_], now);
        else if(!in_ && page_ == PG_MAIN)
        {
            Eye(now, cz);
            if(p.freeze) Txt("FREEZE", 2, 55);
            if(cz >= 0) { inv = cz % 2; Box(0, 24, 128, 17, 0); Txt(kAccN[cz], 64 - 6 * (int)strlen(kAccN[cz]), 26, 1, 2); }
        }
        else Menu();
        if(noted_ && now >= 700 && now - noteT_ < 900)
        {
            const int w = Ci((int)strlen(note_) * 6 + 10, 0, 128); Box(64 - w / 2, 22, w, 19, 0); Box(65 - w / 2, 23, w - 2, 17); Txt(note_, 69 - w / 2, 28, 0);
        }
        // l'image se dechire pendant un accident ; l'inversion ne change jamais plus de 2 fois par seconde
        if(cz >= 0 && page_ == PG_MAIN) { if(R() < .35f) for(auto &t : tear_) { t[0] = R() * 60; t[1] = 2 + (int)(R() * 9); t[2] = (int)(R() * 50) - 25; } }
        else for(auto &t : tear_) t[1] = 0;
        if(inv != inv_ && now - invT_ > 450) { inv_ = inv; invT_ = now; }
        lit = 0;
        for(int y = 0; y < 64; y++)
        {
            int sh = 0; for(auto &t : tear_) if(y >= t[0] && y < t[0] + t[1]) sh = t[2];
            uint8_t row[128]; memcpy(row, fb + y * 128, 128);
            for(int i = 0; i < 128; i++) { const uint8_t v = row[(i + sh + 128) & 127] ^ (inv_ ? 1 : 0); fb[y * 128 + i] = v; lit += v; }
        }
    }

  private:
    static float Cl(float x) { return x < 0 ? 0 : x > 1 ? 1 : x; }
    static int   Ci(int x, int a, int b) { return x < a ? a : x > b ? b : x; }
    float R() { seed_ ^= seed_ << 13; seed_ ^= seed_ >> 17; seed_ ^= seed_ << 5; return (seed_ >> 8) * (1.f / 16777216.f); }
    void  Show(int k, uint32_t now) { tI_ = k; tT_ = now; }
    int   Rows() const { static const int n[5] = {0, 3, 3, 9, 5}; return n[page_]; }
    static void Add(float &f, int d) { f = Cl(roundf((f + d * .05f) * 20) / 20); }
    void  Change(int d)
    {
        const int k = page_ * 10 + row_;
        switch(k)
        {
            case 10: p.type = (p.type + d + 3) % 3; break;
            case 11: Add(p.speed, d); break;
            case 12: Add(p.slew, d); break;
            case 20: p.wire = (p.wire + d + 1000) % 1000; break;
            case 21: Add(p.wamt, d); break;
            case 22: Add(p.mut, d); break;
            case 40: bank.mono ^= 1; p.mono = bank.mono; break;
            case 41: p.osc2 = Ci(p.osc2 + d, -24, 24); break;
            case 42: bank.fzLatch ^= 1; p.freeze = false; break;
            case 43: bank.dsLatch ^= 1; p.destroy = 0; break;
        }
    }
    void Item(int r, char *a, char *b) const
    {
        const size_t n = 20; b[0] = 0;
        auto pc = [&](const char *t, float f) { snprintf(a, n, "%s", t); snprintf(b, n, "%d%%", (int)(f * 100 + .5f)); };
        auto tx = [&](const char *t, const char *v) { snprintf(a, n, "%s", t); snprintf(b, n, "%s", v); };
        switch(page_ * 10 + r)
        {
            case 10: tx("TYPE", kTypeN[p.type]); break;
            case 11: pc("SPEED", p.speed); break;
            case 12: pc("SLEW", p.slew); break;
            case 20: snprintf(a, n, "CABLAGE"); if(p.wire) snprintf(b, n, "N.%d", p.wire); else snprintf(b, n, "AUCUN"); break;
            case 21: pc("FORCE", p.wamt); break;
            case 22: pc("MUTATION", p.mut); break;
            case 30: tx("ACTION", saving_ ? "SAVE" : "LOAD"); break;
            case 40: tx("SORTIE", bank.mono ? "MONO" : "STEREO"); break;
            case 41: snprintf(a, n, "OSC 2"); snprintf(b, n, "%s%d", p.osc2 > 0 ? "+" : "", p.osc2); break;
            case 42: tx("FREEZE", bank.fzLatch ? "LATCH" : "HOLD"); break;
            case 43: tx("DESTROY", bank.dsLatch ? "LATCH" : "HOLD"); break;
            case 44: tx("PRESETS", "USINE"); break;
            default: snprintf(a, n, "%d %.15s", r, bank.pre[r - 1].name); if(r - 1 == bank.cur) snprintf(b, n, "<");
        }
    }
    void Px(int x, int y, int c = 1) { if(x >= 0 && x < 128 && y >= 0 && y < 64) fb[y * 128 + x] = c; }
    void Box(int x, int y, int w, int h, int c = 1) { for(int j = 0; j < h; j++) for(int i = 0; i < w; i++) Px(x + i, y + j, c); }
    void Txt(const char *t, int x, int y, int c = 1, int z = 1)
    {
        for(; *t; t++, x += 6 * z)
        {
            const int k = *t - 32; if(k < 0 || k >= 59) continue;
            for(int i = 0; i < 5; i++) for(int j = 0; j < 8; j++) if(kFont[k][i] >> j & 1) Box(x + i * z, y + j * z, z, z, c);
        }
    }
    void Line(float x0, float y0, float x1, float y1)
    {
        const float m = fmaxf(1, fmaxf(fabsf(x1 - x0), fabsf(y1 - y0))); const int n = Ci((int)m, 1, 400);
        for(int i = 0; i <= n; i++) Px((int)floorf(x0 + (x1 - x0) * i / n), (int)floorf(y0 + (y1 - y0) * i / n));
    }
    void Eye(uint32_t now, int cz)
    {
        const float L = Cl(lvl_ * 1.6f); ex_ += ((x_[0] - .6f) * 62 - ex_) * .25f; ey_ += ((x_[1] - .6f) * 22 - ey_) * .25f;
        if((int32_t)(now - blink_) > 0) { lid_ = 0; blink_ = now + 600 + (uint32_t)(R() * 4200); }
        lid_ = fminf(1, lid_ + .22f); const float op = lid_ * (.45f + .55f * L + (cz >= 0 ? .3f : 0)); float pu = 0, pd = 0;
        for(int i = 0; i < 128; i++)
        {
            const float u = (i - 64) / 64.f, h = (1 - u * u) * 30 * op, j = sc_[i] * (3 + 9 * (1 - fabsf(u))), a = 32 - h + j, b = 32 + h * .86f + j * .6f;
            if(i) { Line(i - 1, pu, i, a); Line(i - 1, pd, i, b); }
            pu = a; pd = b; if(i % 7 == 3 && h > 4) Line(i, a, i + u * 7, a - 4 - 5 * L);
        }
        const float cx = 64 + ex_, cy = 32 + ey_ * op, ri = 15 + 3 * L, rp = cz >= 0 ? 2 : 3 + 8 * L;
        for(int y = -20; y <= 20; y++) for(int i = -20; i <= 20; i++)
        {
            const int X = (int)(cx + i), Y = (int)(cy + y); const float u = (X - 64) / 64.f, h = (1 - u * u) * 30 * op, dj = sc_[X & 127] * (3 + 9 * (1 - fabsf(u)));
            if(Y < 33 - h + dj || Y > 31 + h * .86f + dj * .6f) continue;
            const float d = sqrtf((float)(i * i + y * y)), an = atan2f(y, i), w = ri + sc_[Ci((int)((an + 3.15f) * 20), 0, 127)] * 6;
            if(d < rp * (cz >= 0 && abs(i) < 2 ? 5 : 1)) Px(X, Y);
            else if(fabsf(d - w) < 1 || (d < w && d > rp + 2 && ((int)floorf(an * 9 + .5f) & 1) && ((i + y) & 1))) Px(X, Y);
        }
    }
    template <typename Fn> void Wv(Fn f) { float q = 0; for(int i = 0; i < 128; i++) { const float y = fminf(63, fmaxf(0, 32 + f((float)i) * 24)); if(i) Line(i - 1, q, i, y); q = y; } }
    // Un dessin par encodeur : plus on monte, plus l'ecran souffre comme le son
    void Gesture(int i, float v, uint32_t now)
    {
        const float t = (now % 628318) / 1000.f; const bool K = i < 8 && (p.kick >> i & 1); if(K) v = R();
        switch(i)
        {
            case 0: Wv([=](float a) { return SinR(a / 128 * 6.283f * (1 + v * v * 30) + t * 5); }); break;
            case 1: Wv([=](float a) { return SinR(a * .12f + t * 4 + v * v * 14 * SinR(a * .19f - t * 6)); }); break;
            case 2: { const float d = v * v * .75f + v * .12f; for(int k = 0; k < 8192; k++) if(R() < d) fb[k] = 1; } break;
            case 3:
                for(int k = 0; k <= (int)(v * 15 + .5f); k++)
                {
                    const float w = 60 - k * 4, h = 30 - k * 2, a = v * v * k * 1.2f, X = 64 + SinR(t * 7 + k * .5f) * a, Y = 32 + SinR(t * 5 + k * .6f + 1.57f) * a * .5f;
                    if(w < 1 || h < 1) break;
                    Line(X - w, Y - h, X + w, Y - h); Line(X + w, Y - h, X + w, Y + h); Line(X + w, Y + h, X - w, Y + h); Line(X - w, Y + h, X - w, Y - h);
                }
                break;
            case 4:
            {
                const int b = 1 + (int)(v * v * 20 + .5f), s = b > 3 ? b - 1 : b;
                for(int y = 0; y < 64; y += b) for(int a = 0; a < 128; a += b)
                    if(fabsf(y + b / 2.f - (SinR(a * .09f + t * 3) * 20 + 32)) < fmaxf(2, b * .75f) || (v > .5f && R() < (v - .5f) * .35f)) Box(a, y, s, s);
            }
            break;
            case 5: Wv([=](float a) { return SinR((1 + v * 11) * 1.5708f * SinR(a * .075f + t * 2)); }); break;
            case 6: { const float g = 3 + v * v * 60; for(float a = 4 + fmodf(t * 30, g) - g; a < 128; a += g) if(a >= 0) { const int h = (int)(28 * (1 - a / 150)); Box((int)a, 32 - h, 2, h * 2); } } break;
            case 7:
            {
                Eye(now, -1); static uint8_t c[8192]; memcpy(c, fb, 8192);
                for(int k = 0; k < (int)(v * v * 26 + .5f); k++)
                {
                    const int y0 = R() * 64, h = 1 + (int)(R() * 8), sh = (int)((R() - .5f) * 120 * v); const uint8_t iv = R() < v * .35f;
                    for(int y = y0; y < 64 && y < y0 + h; y++) for(int a = 0; a < 128; a++) fb[y * 128 + a] = c[y * 128 + ((a + sh + 256) & 127)] ^ iv;
                }
            }
            break;
            default: for(int a = 0; a < 128; a += 3) { const int h = (int)(v * 31 * (.35f + .65f * fabsf(SinR(a * .21f + t * 5) * SinR(a * .07f - t * 3)))); Box(a, 32 - h, 2, h * 2 + 1); }
        }
        char n[20]; snprintf(n, sizeof n, "%s%s", kKnob[i], K ? "" : v < .005f ? " OFF" : v > .995f ? " MAX" : "");
        Box(0, 53, (int)strlen(n) * 6 + 4, 11, 0); Txt(n, 2, 55);
    }
    void Menu()
    {
        Box(0, 0, 128, 10); Txt(kPageN[page_], 2, 1, 0);
        char a[20], b[20]; snprintf(a, sizeof a, "%d/5", page_ + 1); if(in_) Txt(edit_ ? "EDIT" : ">", edit_ ? 102 : 120, 1, 0); else Txt(a, 108, 1, 0);
        const int n = Rows(), nR = page_ == PG_CHAOS || page_ == PG_ROUTING ? 3 : 5, top = Ci(row_ - 2, 0, n > nR ? n - nR : 0);
        for(int i = 0; i < nR && top + i < n; i++)
        {
            Item(top + i, a, b); const int y = 12 + i * (page_ == PG_CHAOS ? 9 : 10); const bool sel = in_ && top + i == row_, inv = sel && !edit_;
            if(inv) Box(0, y - 1, 128, 9);
            Txt(a, 2, y, !inv); const int X = 126 - (int)strlen(b) * 6; if(sel && edit_) Box(X - 2, y - 1, 128, 9);
            Txt(b, X, y, sel ? 0 : 1);
        }
        if(page_ == PG_CHAOS) for(int i = 0; i < 8; i++) { const int h = (int)(11 * x_[i]); Box(i * 16 + 2, 63 - h, 11, h); }
        if(page_ == PG_ROUTING && p.wire) for(int i = 0; i < 14; i++) Line((p.wire * (i * 37 + 11)) % 128, 44, (p.wire * (i * 53 + 29)) % 128, 63);
    }

    uint32_t seed_ = 1, tT_ = 0, noteT_ = 0, blink_ = 0, invT_ = 0;
    int      tI_ = -1, page_ = 0, row_ = 0;
    bool     in_ = false, edit_ = false, saving_ = false, noted_ = false, inv_ = false;
    uint16_t touch_ = 0;
    char     note_[16] = {0};
    int      tear_[4][3] = {};
    float    ex_ = 0, ey_ = 0, lid_ = 1, lvl_ = 0;
    const float *sc_ = nullptr, *x_ = nullptr;
};
} // namespace chaos
