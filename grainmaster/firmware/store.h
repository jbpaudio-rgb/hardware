// Garde la boucle en memoire permanente (puce QSPI de 8 Mo). Aucune dependance materielle, essaye par tests/store_test.cpp
// Jusqu'a 43 s : copie exacte. Jusqu'a 84 s : 8 bits. Au-dela : 4 bits (ADPCM). La machine choisit toute seule.
#pragma once
#include "engine.h"
namespace gu
{
constexpr uint32_t kHeadAt = 0x8000, kDataAt = 0x10000, kFlashEnd = 0x800000, kRoom = kFlashEnd - kDataAt, kHeadMagic = 0x474D4C31; // GML1
struct Head { uint32_t magic, kind, bits, len, son, sum, check; }; // kind : 0 vide, 1 enregistrement, 2 son d'usine
inline uint32_t Check(const Head &h) { return (h.magic ^ h.kind * 31 ^ h.bits * 1009 ^ h.len * 40503u ^ h.son * 77 ^ h.sum * 2654435761u) + 0x5A17; }
inline int      BitsFor(int len) { return (int64_t)len * 4 <= kRoom ? 16 : ((int64_t)len + 31) / 32 * 66 <= kRoom ? 8 : 4; }
inline int      GroupBytes(int bits) { return bits == 16 ? 128 : 2 * (1 + 4 * bits); } // 32 echantillons stereo

struct Channel // prediction lineaire, 4 filtres, un pas par groupe de 32
{
    int a = 0, b = 0;
    static int Pred(int f, int a, int b) { static const int16_t k0[4] = {0, 60, 115, 98}, k1[4] = {0, 0, -52, -55}; return (k0[f] * a + k1[f] * b + 32) >> 6; }
    static int Clip(int x) { return x > 32767 ? 32767 : x < -32768 ? -32768 : x; }
    void Encode(const int16_t *x, int bits, uint8_t *o)
    {
        const int hi = (1 << (bits - 1)) - 1; int bf = 0, bs = 0; int64_t best = INT64_MAX; int8_t q[32], bq[32]; int ba = 0, bb = 0;
        for(int f = 0; f < 4; f++)
        {
            int p = a, r = b, m = 0; for(int i = 0; i < 32; i++) { const int d = abs(x[i] - Pred(f, p, r)); if(d > m) m = d; r = p; p = x[i]; }
            int s0 = 0; while(s0 < 12 && (hi << s0) < m) s0++;
            for(int s = s0 ? s0 - 1 : 0; s <= s0; s++) // le pas juste, et un cran plus fin
            {
                int64_t e = 0; p = a; r = b; for(int i = 0; i < 32 && e < best; i++) { const int z = Pred(f, p, r), d = x[i] - z; int k = s ? (d + (1 << (s - 1))) >> s : d; k = k > hi ? hi : k < -hi - 1 ? -hi - 1 : k; q[i] = k; r = p; p = Clip(z + k * (1 << s)); const int64_t w = x[i] - p; e += w * w; }
                if(e < best) { best = e; bf = f; bs = s; ba = p; bb = r; memcpy(bq, q, 32); }
            }
        }
        a = ba; b = bb; *o++ = bf << 4 | bs; if(bits == 8) memcpy(o, bq, 32); else for(int i = 0; i < 16; i++) o[i] = (bq[2 * i] & 15) | (bq[2 * i + 1] & 15) << 4;
    }
    void Decode(const uint8_t *in, int bits, int16_t *x)
    {
        const int f = *in >> 4 & 3, s = *in & 15; in++;
        for(int i = 0; i < 32; i++) { const int k = bits == 8 ? (int8_t)in[i] : (int8_t)(in[i / 2] << (i & 1 ? 0 : 4)) >> 4, y = Clip(Pred(f, a, b) + k * (1 << s)); b = a; a = y; x[i] = y; }
    }
};

// F : Erase(adresse, taille), Write(adresse, donnees, taille), At(adresse) relit. Chaque Step est court, sauf l'effacement
template <class F> class Store
{
  public:
    explicit Store(F &f) : f_(f) {}
    bool Active() const { return on_; }
    int  Percent() const { return on_ && total_ ? (int)(100 * (int64_t)done_ / total_) : 0; }
    // Commence une sauvegarde. L'ancienne n'est plus valide des le premier pas
    void Begin(int kind, int len, int son) { h_ = {kHeadMagic, (uint32_t)kind, 16, (uint32_t)len, (uint32_t)son, 2166136261u, 0}; at_ = 0; done_ = 0; fill_ = 0; erased_ = 0; phase_ = 0; on_ = true; ok_ = true; l_ = r_ = Channel(); if(kind == 1) { h_.bits = BitsFor(len); total_ = ((len + 31) / 32) * GroupBytes(h_.bits); } else total_ = 0; }
    void Abort() { on_ = false; }
    // Un pas. fast : gros blocs, plus rapide mais plus long a chaque coup. Rend vrai quand c'est fini
    template <class G> bool Step(G frame, bool fast)
    {
        if(!on_) return false;
        if(phase_ == 0) { f_.Erase(kHeadAt, 0x1000); phase_ = h_.kind == 1 ? 1 : 2; return false; }
        if(phase_ == 1)
        {
            if(erased_ < total_ && erased_ < done_ + 4096) { const int n = fast && !(erased_ & 0xFFFF) ? 0x10000 : 0x1000; f_.Erase(kDataAt + erased_, n); erased_ += n; return false; }
            const int g = GroupBytes(h_.bits);
            while(fill_ < 4096 && at_ < (int)h_.len)
            {
                int16_t x[2][32]; for(int i = 0; i < 32; i++) { const Fr q = at_ + i < (int)h_.len ? frame(at_ + i) : Fr{0, 0}; x[0][i] = q.l; x[1][i] = q.r; } at_ += 32;
                if(h_.bits == 16) { for(int i = 0; i < 32; i++) { memcpy(buf_ + fill_ + 4 * i, &x[0][i], 2); memcpy(buf_ + fill_ + 4 * i + 2, &x[1][i], 2); } } else { l_.Encode(x[0], h_.bits, buf_ + fill_); r_.Encode(x[1], h_.bits, buf_ + fill_ + g / 2); } fill_ += g;
            }
            const int n = fill_ < 4096 ? fill_ : 4096; if(n) { h_.sum = Sum(h_.sum, buf_, n); f_.Write(kDataAt + done_, buf_, n); if(memcmp(f_.At(kDataAt + done_, n), buf_, n)) { on_ = ok_ = false; return true; } done_ += n; fill_ -= n; memmove(buf_, buf_ + n, fill_); }
            if(at_ >= (int)h_.len && !fill_) phase_ = 2; return false;
        }
        h_.check = Check(h_); f_.Write(kHeadAt, (const uint8_t *)&h_, sizeof h_); ok_ = !memcmp(f_.At(kHeadAt, sizeof h_), &h_, sizeof h_); on_ = false; return true;
    }
    bool Good() const { return ok_; }
    // Rend l'entete, ou kind 0 s'il n'y a rien de bon
    Head Look() { Head h; memcpy(&h, f_.At(kHeadAt, sizeof h), sizeof h); if(h.magic != kHeadMagic || h.check != Check(h) || h.kind > 2 || (h.kind == 1 && (h.len < 64 || h.len > (uint32_t)kMax || (h.bits != 16 && h.bits != 8 && h.bits != 4))) || (h.kind == 2 && h.son > 3)) h.kind = 0; return h; }
    bool Read(const Head &h, Fr *out)
    {
        const int g = GroupBytes(h.bits), n = ((h.len + 31) / 32) * g; const uint8_t *p = f_.At(kDataAt, n); if(Sum(2166136261u, p, n) != h.sum) return false; Channel l, r;
        for(uint32_t i = 0; i < h.len; i += 32, p += g)
        {
            int16_t x[2][32]; if(h.bits == 16) { for(int k = 0; k < 32; k++) { memcpy(&x[0][k], p + 4 * k, 2); memcpy(&x[1][k], p + 4 * k + 2, 2); } } else { l.Decode(p, h.bits, x[0]); r.Decode(p + g / 2, h.bits, x[1]); }
            for(uint32_t k = 0; k < 32 && i + k < h.len; k++) out[i + k] = {x[0][k], x[1][k]};
        }
        return true;
    }
  private:
    F &f_; Head h_{}; Channel l_, r_; uint8_t buf_[4096 + 128]; int at_ = 0, done_ = 0, fill_ = 0, erased_ = 0, total_ = 0, phase_ = 0; bool on_ = false, ok_ = true;
    static uint32_t Sum(uint32_t s, const uint8_t *p, int n) { for(int i = 0; i < n; i++) s = (s ^ p[i]) * 16777619u; return s; }
};
}
