// g++ -std=c++17 -O2 -o t tests/store_test.cpp && ./t
#include <cstdio>
#include <cstdlib>
#include <vector>
#include "../store.h"
#include "../sounds.h"
#include "../ui.h"
using namespace gu;
static int bad = 0; static void Ok(bool c, const char *n) { printf("%s  %s\n", c ? "OK " : "NON", n); if(!c) bad++; }
struct Nor // fausse puce : effacer met des 1, ecrire ne peut mettre que des 0. S'arrete net apres « left » operations
{
    std::vector<uint8_t> m = std::vector<uint8_t>(kFlashEnd, 0xA5); long left = -1; int erases = 0, big = 0; bool Dead() { if(left == 0) return true; if(left > 0) left--; return false; }
    void Erase(uint32_t a, uint32_t n) { if(a % n || a + n > kFlashEnd) { printf("effacement mal aligne\n"); exit(1); } if(Dead()) return; memset(&m[a], 255, n); erases++; big += n == 0x10000; }
    void Write(uint32_t a, const uint8_t *p, uint32_t n) { if(a + n > kFlashEnd) { printf("depasse la puce\n"); exit(1); } if(Dead()) n /= 3; for(uint32_t i = 0; i < n; i++) m[a + i] &= p[i]; }
    const uint8_t *At(uint32_t a, uint32_t) { return &m[a]; }
};
static Nor nor; static Store<Nor> S(nor); static Fr A[kMax + 1024], B[kMax + 1024]; static float work[2 * kFactory]; static Factory F;
static bool Save(int len, bool fast) { S.Begin(1, len, 0); for(int k = 0; k < 1000000 && S.Active(); k++) S.Step([](int i) { return A[i]; }, fast); return S.Good(); }
static double Snr(int len) { double s = 1e-9, e = 0; for(int i = 0; i < len; i++) { double d = A[i].l - B[i].l; s += (double)A[i].l * A[i].l; e += d * d; d = A[i].r - B[i].r; s += (double)A[i].r * A[i].r; e += d * d; } return e == 0 ? 999 : 10 * log10(s / e); }
// Le vrai moteur enregistre, superpose, se sauve, puis un autre moteur relit
static Fr b1[2][kMax], b2[2][kMax]; static float ec1[kEcho][2], ec2[kEcho][2]; static Engine E1, E2;
static void Whole()
{
    static Params p; static Ui u; u.Init(1); u.Fill(p); p.on = true; E1.Init(b1[0], b1[1], ec1, 1); E1.SetBlock(48); E1.p = p; E2.Init(b2[0], b2[1], ec2, 2); E2.SetBlock(48); E2.p = p;
    static float in[2][48], out[2][48]; int t = 0; auto Run = [&](int n) { for(int k = 0; k < n; k++) { for(int i = 0; i < 48; i++, t++) { in[0][i] = .4f * sinf(t * .03f); in[1][i] = .3f * sinf(t * .041f); } E1.Process(in[0], in[1], out[0], out[1], 48); } };
    const uint32_t r0 = E1.rev; E1.Command(C_REC); Run(3000); E1.Command(C_REC); Run(50); const uint32_t r1 = E1.rev; Run(4000); Ok(r1 != r0 && E1.rev == r1 && E1.st == 2 && E1.source == -1, "le moteur signale un nouvel enregistrement, et rien d'autre");
    E1.Command(C_REC); Run(700); E1.Command(C_REC); Run(50); Ok(E1.rev != r1, "superposer compte comme un changement");
    S.Begin(1, E1.len, 0); while(S.Active()) S.Step([](int i) { return E1.Frame(i); }, true); const Head h = S.Look(); bool ok = h.kind == 1 && S.Read(h, b2[0]); E2.Prepare(h.len); E2.Command(C_RESTORED); ok = ok && E2.len == E1.len && E2.st == 2; for(int i = 0; i < E1.len; i++) if(E1.Frame(i).l != E2.Frame(i).l || E1.Frame(i).r != E2.Frame(i).r) { ok = false; break; }
    Ok(ok, "boucle superposee relue a l'identique dans un autre moteur");
}
int main()
{
    Ok(S.Look().kind == 0, "puce neuve : rien a relire");
    for(int n = 0; n < 4; n++)
    {
        F.Make(n, work, A, 3); for(int i = kFactory; i < kMax; i++) A[i] = A[i % kFactory]; printf("     %s\n", kSons[n]);
        for(int len : {kRate * 8 + 17, kRate * 60 + 5, kMax})
        {
            memset(B, 0, sizeof B); const bool ok = Save(len, len != kRate * 8 + 17); const Head h = S.Look(); const bool rd = h.kind == 1 && S.Read(h, B); const double q = Snr(len); printf("       %5.1f s : %2d bits, %.0f dB\n", len / (float)kRate, (int)h.bits, q);
            if(!ok || !rd || (int)h.len != len || q < (h.bits == 16 ? 900 : h.bits == 8 ? 45 : 20)) Ok(false, "relecture");
        }
    }
    Ok(!bad, "les 4 sons, courts, moyens et longs, relus correctement");
    // bruit a fond, le pire cas
    srand(2); for(int i = 0; i < kMax; i++) A[i] = {(int16_t)(rand() % 64000 - 32000), (int16_t)(rand() % 2 ? 32000 : -32000)}; Ok(Save(kMax, true) && S.Read(S.Look(), B), "bruit a fond : pas de plantage");
    // on debranche au milieu : jamais une boucle abimee
    F.Make(0, work, A, 3); int empty = 0, whole = 0; for(int k = 0; k < 400; k++) { nor.left = -1; Save(20000, false); nor.left = rand() % 60; S.Begin(1, 60000, 0); for(int j = 0; j < 500 && S.Active(); j++) S.Step([](int i) { return A[i]; }, k & 1); nor.left = -1; S.Abort(); const Head h = S.Look(); if(!h.kind) empty++; else if(S.Read(h, B) && Snr(h.len) > 900) whole++; else { Ok(false, "boucle abimee relue"); break; } }
    printf("     debranche au hasard : %d fois vide, %d fois intacte\n", empty, whole); Ok(empty + whole == 400, "debranche pendant la sauvegarde : rien d'abime");
    S.Begin(2, 0, 3); while(S.Active()) S.Step([](int) { return Fr{0, 0}; }, false); Ok(S.Look().kind == 2 && S.Look().son == 3, "son d'usine : seulement son numero"); S.Begin(0, 0, 0); while(S.Active()) S.Step([](int) { return Fr{0, 0}; }, false); Ok(S.Look().kind == 0, "memoire videe : reste vide");
    Whole(); nor.erases = nor.big = 0; Save(kRate * 8, false); printf("     8 s : %d petits effacements\n", nor.erases); nor.erases = nor.big = 0; Save(kMax, true); printf("     2 min 30 : %d gros effacements\n", nor.big); printf(bad ? "%d ECHEC(S)\n" : "TOUT PASSE\n", bad); return bad;
}
