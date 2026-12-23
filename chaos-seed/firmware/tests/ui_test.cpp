// Verifie le menu, les presets et les touches, et dessine des ecrans en PBM.
#include "../ui.h"
#include <cstdlib>
using namespace chaos;
static int bad = 0; 
#define T(c) do { if(!(c)) { printf("ECHEC ligne %d : %s\n", __LINE__, #c); bad++; } } while(0)
static float sc[128], xx[8] = {.5f, .7f, .3f, .8f, .6f, .4f, .9f, .2f};
static void Shot(Ui &u, const char *n, uint32_t t) { u.Draw(t, sc, xx, .4f); char f[64]; snprintf(f, 64, "/tmp/ui_%s.pbm", n); FILE *h = fopen(f, "w"); fprintf(h, "P1\n128 64\n"); for(int i = 0; i < 8192; i++) fprintf(h, "%d ", !u.fb[i]); fclose(h); }
int main()
{
    for(int i = 0; i < 128; i++) sc[i] = .5f * sinf(i * .3f) * sinf(i * .05f);
    static Ui u; u.Init(99); uint32_t t = 5000; T(Ui::Valid(u.bank)); T(u.bank.cur == 0 && u.p.mode == 4);
    // encodeurs : bornes, pas de boucle
    for(int i = 0; i < 100; i++) u.Turn(2, 1, t); T(u.p.v[2] == 1); for(int i = 0; i < 40; i++) u.Turn(2, -5, t); T(u.p.v[2] == 0);
    u.Push(3, true, t); T(u.p.kick == 8); u.Push(3, false, t); T(u.p.kick == 0);
    // touches : FREEZE a bascule, MODE fait le tour des 6, DESTROY suit les doigts
    u.Touch(1, t); u.Touch(0, t); T(u.p.freeze); u.Touch(1, t); u.Touch(0, t); T(!u.p.freeze);
    const int m = u.p.mode; for(int i = 0; i < 6; i++) { u.Touch(4, t); u.Touch(0, t); } T(u.p.mode == m);
    u.Touch(0xFF8, t); T(u.p.destroy == 0x1FF); u.Touch(1 << 11, t); T(u.p.destroy == 0x100); u.Touch(0, t); T(u.p.destroy == 0);
    u.Touch(2, t); T(u.p.wire >= 1 && u.p.wire <= 999); u.Touch(0, t);
    // presets : sauver en 3, charger 1, recharger 3
    for(int i = 0; i < 3; i++) u.MenuTurn(1, t); T(u.Page() == PG_PRESETS); u.MenuPress(t); u.MenuPress(t); const Params k = u.p; u.MenuTurn(3, t); u.MenuPress(t); T(u.wantSave); u.wantSave = false; T(u.bank.cur == 2);
    u.MenuTurn(-2, t); u.MenuPress(t); T(u.bank.cur == 0 && u.p.wire == 214); u.MenuTurn(2, t); u.MenuPress(t); T(u.p.wire == k.wire && u.p.v[0] == k.v[0] && u.p.osc2 == k.osc2); T(Ui::Valid(u.bank)); T(!strcmp(u.bank.pre[2].name, "PERSO 3"));
    Shot(u, "presets", t + 2000); u.MenuBack();
    // systeme : mono et OSC 2 borne
    u.MenuTurn(1, t); T(u.Page() == PG_SYSTEM); u.MenuPress(t); u.MenuPress(t); u.MenuTurn(1, t); T(u.p.mono); Shot(u, "system", t + 2000); u.MenuBack(); T(u.wantSave); u.wantSave = false;
    u.MenuTurn(1, t); u.MenuPress(t); u.MenuTurn(99, t); T(u.p.osc2 == 24); u.MenuPress(t); u.MenuTurn(3, t); u.MenuPress(t); T(u.bank.cur == 0 && u.p.wire == 214 && u.p.mono); u.MenuBack();
    u.MenuTurn(1, t); u.MenuTurn(1, t); T(u.Page() == PG_CHAOS); Shot(u, "chaos", t + 3000); u.MenuPress(t); for(int i = 0; i < 9; i++) { u.MenuTurn(1, t); } u.MenuPress(t); u.MenuTurn(-50, t); T(u.p.slew == 0); u.MenuBack(); u.MenuBack(); u.MenuTurn(1, t); Shot(u, "routing", t + 4000); u.MenuTurn(-2, t);
    // memoire abimee refusee
    Bank b = u.bank; b.version = 0; T(!Ui::Valid(b)); b = u.bank; b.pre[4].v[2] = NAN; T(!Ui::Valid(b)); memset(&b, 0xFF, sizeof b); T(!Ui::Valid(b));
    // ecrans : MAIN, accident, 9 gestes
    for(int i = 0; i < 12; i++) u.Draw(t + 9000 + i * 33, sc, xx, .5f); Shot(u, "main", t + 9500); u.Touch(1 << 5, t + 9600); Shot(u, "hurle", t + 9700); u.Touch(0, t + 9800);
    for(int i = 0; i < 9; i++) for(int q = 0; q < 2; q++) { const float v = q ? .85f : .25f; uint32_t n = t + 12000 + i * 100; if(i < 8) { u.p.v[i] = v; u.Turn(i, 1, n); } else u.Volume(v, n, true); char s[8]; snprintf(s, 8, "g%d%d", i, q); Shot(u, s, n + 50); if(i == 2) printf("NOISE %.2f : %d pixels allumes\n", v, u.lit); }
    // malmenage : 300 000 gestes au hasard, tout doit rester valide
    srand(1); for(int i = 0; i < 300000; i++) { t += 7; switch(rand() % 9) { case 0: u.Turn(rand() % 8, rand() % 9 - 4, t); break; case 1: u.Touch(rand() & 0xFFF, t); break; case 2: u.MenuTurn(rand() % 7 - 3, t); break; case 3: u.MenuPress(t); break; case 4: u.MenuBack(); break; case 5: u.Volume(rand() % 100 / 99.f, t, true); break; case 6: u.Push(rand() % 8, rand() & 1, t); break; case 7: u.Touch(0, t); break; default: if(i % 40 == 0) u.Draw(t, sc, xx, .5f); }
        if(!Ui::Valid(u.bank) || u.p.mode > 5 || u.p.type > 2 || u.p.wire < 0 || u.p.wire > 999) { T(!"etat invalide"); break; } }
    printf("interface : %d echec(s)\n", bad); return bad;
}
