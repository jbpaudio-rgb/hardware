// g++ -O2 -o t tests/core_test.cpp && ./t [dossier pour les images]
#include "../test_core.h"
#include <string>
#include <vector>
using namespace gu;
static int bad = 0;
static void Ok(bool c, const char *n) { printf("%s  %s\n", c ? "OK " : "NON", n); if(!c) bad++; }
// Vraie chaine de 74HC165 : U1 D0..D7 = contacts 0..7, QH de U1 vers la Daisy, U2 derriere
static uint32_t Chain(uint32_t contacts)
{
    bool r[4][8]; for(int u = 0; u < 4; u++) for(int d = 0; d < 8; d++) r[u][d] = contacts >> (u * 8 + d) & 1;
    uint32_t s = 0;
    for(int k = 0; k < 32; k++) { if(r[0][7]) s |= 1u << k; for(int u = 0; u < 4; u++) { const bool in = u < 3 ? r[u + 1][7] : false; for(int d = 7; d > 0; d--) r[u][d] = r[u][d - 1]; r[u][0] = in; } }
    return s;
}
int main(int argc, char **argv)
{
    const uint32_t rest = 0x07FFFFFF; bool all = true; for(int i = 0; i < 27; i++) all &= Unshift(Chain(rest & ~(1u << i))) == (rest & ~(1u << i)); Ok(all, "les 27 contacts arrivent a leur place");
    Ok(BoardOk(Unshift(Chain(rest))), "carte reconnue"); Ok(!BoardOk(0xFFFFFFFF) && !BoardOk(0), "sans carte : pas reconnue");
    Encoders e; e.Start(rest); static const uint8_t q[4] = {3, 1, 0, 2}; int ph = 0;
    auto turn = [&](int i, int n) { for(int k = 0; k < abs(n); k++) { ph = (ph + (n > 0 ? 1 : 3)) & 3; e.Scan((rest & ~(3u << (i * 3))) | uint32_t(q[ph]) << (i * 3)); } };
    turn(4, 20); const int up = e.pos[4]; turn(4, -20); Ok(abs(up) == 10 && e.pos[4] == 0, "20 transitions = 10 crans, et retour a zero"); bool quiet = true; for(int i = 0; i < 9; i++) quiet &= e.pos[i] == 0; Ok(quiet, "les autres encodeurs ne bougent pas");
    e.Scan(rest & ~(1u << 26)); Ok(!(e.sw >> 8), "un rebond de MENU est ignore"); for(int i = 0; i < 3; i++) e.Scan(rest & ~(1u << 26)); Ok(e.sw == 1u << 8, "MENU pese");

    static float L[kLoop], R[kLoop]; Audio a; a.Init(L, R); a.MakeLoop(); a.vol = 1;
    float l[48], r[48], z[48] = {}; double sl, sr; float pk, jump, last; bool nan;
    auto run = [&](float sec) { sl = sr = 0; pk = jump = 0; nan = false; const int n = (int)(sec * 1000); for(int b = 0; b < n; b++) { a.Process(z, z, l, r, 48); for(int i = 0; i < 48; i++) { sl += l[i] * l[i]; sr += r[i] * r[i]; pk = fmaxf(pk, fmaxf(fabsf(l[i]), fabsf(r[i]))); jump = fmaxf(jump, fabsf(l[i] - last)); last = l[i]; nan |= l[i] != l[i] || r[i] != r[i]; } } sl = sqrt(sl / (n * 48)); sr = sqrt(sr / (n * 48)); };
    last = 0; a.page = BILAN; run(.5f); Ok(sl == 0 && sr == 0, "silence sur le bilan");
    a.page = SON; a.step = 0; run(.2f); run(1); printf("     gauche %.3f %.5f\n", sl, sr); Ok(sl > .3 && sr < .0001, "GAUCHE : a gauche seulement");
    a.step = 1; run(.2f); run(1); Ok(sr > .3 && sl < .0001, "DROITE : a droite seulement"); a.step = 2; run(.2f); run(1); Ok(sl > .3 && sr > .3, "LES DEUX"); Ok(jump < .04f, "aucun saut dans le son");
    a.page = GRAINS; run(.5f); run(30); printf("     grains %.3f %.3f crete %.2f\n", sl, sr, pk); Ok(!nan && sl > .03 && sr > .03 && pk < .9f, "grains : du son des deux cotes, sans saturer");
    a.on = false; run(.6f); run(.1f); Ok(pk < .001f, "veille : silence");
    a.on = true; a.page = ENTREES; float s[48]; for(int b = 0; b < 200; b++) { for(int i = 0; i < 48; i++) s[i] = .5f * sinf(kTau * 5 * i / 48); a.Process(s, z, l, r, 48); } Ok(fabsf(a.inL - .5f) < .02f && a.inR < .001f, "entree gauche mesuree a -6 dB, droite a zero");

    Screen c; State st; st.daisy = "SEED3"; st.mem = 64; st.vol = .4f; st.cpu = 9; a.step = 0; e.pos[0] = 12; e.pos[3] = -7; e.sw = 4;
    int maxLit = 0; for(int p = 0; p < PAGES; p++)
    {
        st.board = p >= COMMANDES; st.touch[0] = st.touch[1] = p >= COMMANDES; st.pads[0] = 0x41; st.pads[1] = 4; c.Draw(p, 1234, st, a, e); maxLit = c.Lit() > maxLit ? c.Lit() : maxLit;
        if(argc > 1) { FILE *f = fopen((std::string(argv[1]) + "/p" + std::to_string(p) + ".pgm").c_str(), "wb"); fprintf(f, "P5 128 64 255\n"); for(int y = 0; y < 64; y++) for(int x = 0; x < 128; x++) fputc(c.Get(x, y) ? 255 : 0, f); fclose(f); }
    }
    Ok(maxLit < 3000, "ecran : jamais trop de pixels allumes"); printf(bad ? "%d ECHEC(S)\n" : "TOUT PASSE\n", bad); return bad;
}
