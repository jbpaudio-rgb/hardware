// Encodeurs et anneau tactile. Aucune dependance materielle, essaye par tests/ui_test.cpp
#pragma once
#include <cmath>
#include <cstdint>
namespace gu
{
// 4 registres 74HC165 : pour chaque puce, D7 sort d'abord. Rend un mot ou le bit n est le contact n (A, B, bouton de l'encodeur n/3)
inline uint32_t Unshift(uint32_t stream) { uint32_t v = 0; for(int k = 0; k < 32; k++) if(stream >> k & 1) v |= 1u << (k / 8 * 8 + 7 - k % 8); return v; }
// Les cinq dernieres entrees sont a la masse : sans la carte, la broche tiree vers le haut donne des 1
inline bool BoardOk(uint32_t v) { return (v >> 27) == 0 && v != 0; }
struct Encoders
{
    int dir = 1, perDetent = 2; volatile int pos[9] = {}; volatile uint32_t sw = 0;
    void Start(uint32_t v) { for(int i = 0; i < 9; i++) { const uint8_t ab = v >> (i * 3) & 3; st_[i] = ab << 2 | ab; } }
    void Scan(uint32_t v)
    {
        static const int8_t q[16] = {0, -1, 1, 0, 1, 0, 0, -1, -1, 0, 0, 1, 0, 1, -1, 0}; uint32_t s = 0;
        for(int i = 0; i < 9; i++)
        {
            st_[i] = (st_[i] << 2 | (v >> (i * 3) & 3)) & 15; acc_[i] += q[st_[i]] * dir; if(acc_[i] >= perDetent) { acc_[i] -= perDetent; pos[i] = pos[i] + 1; } if(acc_[i] <= -perDetent) { acc_[i] += perDetent; pos[i] = pos[i] - 1; }
            if(!(v >> (i * 3 + 2) & 1)) s |= 1u << i;
        }
        h_[n_] = s; n_ = (n_ + 1) % 3; const uint32_t a = h_[0] & h_[1] & h_[2], o = h_[0] | h_[1] | h_[2]; sw = (sw | a) & o; // trois lectures identiques
    }
  private:
    uint8_t st_[9] = {}; int acc_[9] = {}, n_ = 0; uint32_t h_[3] = {};
};
// Tourner vite va plus loin : 1 pas par cran lentement, jusqu'a 6
struct Accel { uint32_t t[9] = {}; int Step(int i, int d, uint32_t now) { const uint32_t dt = now - t[i]; t[i] = now; const int per = dt / (d < 0 ? -d : d); return d * (per < 14 ? 6 : per < 28 ? 3 : per < 50 ? 2 : 1); } };

// 12 zones en cercle -> 0, 1 ou 2 doigts, au centre de gravite des zones touchees et de leurs voisines
struct RingReader
{
    float pos[2] = {}; int n = 0;
    void Read(uint16_t touched, const int *delta)
    {
        int count = 0; float p[6], w[6]; touched &= 0xFFF; n = 0; if(!touched) return;
        int start = 0; if(touched != 0xFFF) while(!((touched >> start & 1) && !(touched >> ((start + 11) % 12) & 1))) start++;
        for(int k = 0; k < 12 && count < 6;)
        {
            const int i = (start + k) % 12; if(!(touched >> i & 1)) { k++; continue; }
            int len = 0; while(len < 12 - k && (touched >> ((i + len) % 12) & 1)) len++;
            float s = 0, m = 0; for(int j = -1; j <= len; j++) { const int d = delta[(i + j + 12) % 12]; const float g = j >= 0 && j < len ? (d > 1 ? d : 1) : d > 2 ? d - 2 : 0; s += g; m += g * j; }
            p[count] = (i + m / s) / 12; p[count] -= floorf(p[count]); w[count++] = s; k += len;
        }
        int a = 0, b = -1; for(int i = 1; i < count; i++) if(w[i] > w[a]) { b = a; a = i; } else if(b < 0 || w[i] > w[b]) b = i;
        pos[0] = p[a]; n = 1; if(b >= 0) { pos[1] = p[b]; n = 2; }
    }
};
}
