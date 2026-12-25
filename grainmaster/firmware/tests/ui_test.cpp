// g++ -std=c++17 -O2 -DGU_SECONDS=20 -o t tests/ui_test.cpp && ./t [dossier pour les images]
#include <cstdlib>
#include <string>
#include "../ui.h"
#include "../hands.h"
using namespace gu;
static int bad = 0; static void Ok(bool c, const char *n) { printf("%s  %s\n", c ? "OK " : "NON", n); if(!c) bad++; }
static Fr A[kMax], B[kMax]; static float ec[kEcho][2], work[2 * kFactory]; static Engine E; static Ui U; static Factory F; static uint32_t now = 1000; static std::string dir; static float peak, inA = 0;
static void Run(int ms) // une milliseconde = un bloc de 48, comme sur la Daisy
{
    static float l[48], r[48], in[48]; static int loadN = 0; static bool loading = false; static double ph = 0;
    for(; ms--; now++)
    {
        U.Tick(now); for(int i = 0; i < U.cmds; i++) E.Command(U.wantCmd[i]); U.cmds = 0; if(U.dirty) { U.Fill(E.p); U.dirty = false; }
        if(U.wantLoad >= 0 && !loading) { loadN = U.wantLoad; U.wantLoad = -1; loading = true; E.Command(C_EMPTY); } if(loading && E.empty) { F.Make(loadN, work, A, 7); E.Prepare(kFactory); E.Command(C_LOADED); loading = false; }
        for(int i = 0; i < 48; i++) { ph += 300 / 48000.; in[i] = inA * (float)sin(6.2831853 * ph); } E.Process(in, in, l, r, 48); for(int i = 0; i < 48; i++) { peak = fmaxf(peak, fmaxf(fabsf(l[i]), fabsf(r[i]))); if(!(l[i] == l[i])) { printf("NaN\n"); exit(1); } }
        if(now % 33 == 0) U.Draw(now, E);
    }
}
static void Tap(int k, int ms = 80) { U.Down(k, now, E.st); Run(ms); U.Up(k, now); Run(20); }
static void Shot(const char *n) { U.Draw(now, E); if(dir.empty()) return; FILE *f = fopen((dir + "/" + n + ".pgm").c_str(), "wb"); fprintf(f, "P5 128 64 255\n"); for(int y = 0; y < 64; y++) for(int x = 0; x < 128; x++) fputc(U.Get(x, y) ? 255 : 0, f); fclose(f); }
static float Sum() { float s = 0; for(float x : U.s.v) s += x; for(auto &d : U.s.D) for(float x : d) s += x * 3; return s; }
int main(int c, char **a)
{
    if(c > 1) dir = a[1]; U.Init(5); E.Init(A, B, ec, 5); E.SetBlock(48); Run(50); Ok(E.st == 0, "vide au depart"); Run(900); Shot("01_vide");
    inA = .3f; Tap(K_REC); Run(1500); Ok(E.st == 1, "REC enregistre"); Shot("02_rec"); Tap(K_REC); Ok(E.st == 2 && abs(E.len / 48 - 1600) < 40, "REC encore ferme la boucle"); inA = 0; peak = 0; Run(500); Ok(peak > .05f, "et elle joue");
    const int len = E.len; inA = .3f; Tap(K_REC); Run(300); Ok(E.st == 3, "troisieme REC : couche"); Tap(K_REC); inA = 0; Tap(K_UNDO); Run(200); Ok(E.st == 2 && E.len == len, "UNDO garde la boucle"); Tap(K_UNDO, 1000); Run(200); Ok(E.st == 0, "UNDO tenu vide la memoire");
    U.LoadSon(0, now); Run(400); Ok(E.st == 2 && E.len == kFactory, "son d'usine charge"); Run(900); Shot("03_grain"); peak = 0; Run(3000); Ok(peak > .05f && peak < 1, "il joue, sans saturer");
    for(int i = 0; i < 4; i++) { U.LoadSon(i, now); peak = 0; Run(2500); if(!(peak > .05f)) Ok(false, kSons[i]); } Ok(true, "les 4 sons d'usine sonnent"); U.LoadSon(0, now); Run(500);

    Tap(K_TAPE); U.Turn(0, -3, now); Run(100); Shot("04_vitesse"); Ok(fabsf(U.s.v[SPEED] - .56f) < .001f, "un cran = 2 %"); U.Press(0, now); Ok(U.s.v[SPEED] == kDef[SPEED], "peser remet au depart"); Run(1100); Tap(K_TAPE); Shot("05_boucle"); Tap(K_TAPE);
    Tap(K_RESON); U.Turn(5, 4, now); Run(60); Shot("06_filtre"); Run(1100); Tap(K_SPACE, 600); Ok(U.by[4] == 1, "bloc tenu = coupe"); Run(900); Shot("07_resongrid"); Tap(K_SPACE, 600); Ok(U.by[4] == 0, "tenu encore = remis");
    Tap(K_MOD); Shot("08_mod"); const int f0 = U.s.ms[0]; U.Turn(4, 1, now); Ok(U.s.ms[0] == (f0 + 1) % 7, "MOD : forme suivante"); Run(40); Shot("09_forme"); Run(1100); Tap(K_BREAK); U.MenuTurn(1, now); U.Turn(1, 10, now); Ok(U.s.D[1][FOLD] > .2f, "MOD M2 > FOLD"); Run(200); Shot("10_cable"); Run(1100); Shot("11_modgrid"); Tap(K_MOD); Tap(K_MOD); Tap(K_MOD);
    U.MenuTurn(1, now); Shot("12_menu"); U.MenuPress(now); U.MenuTurn(2, now); U.MenuPress(now); Run(100); Ok(U.tex == 3, "MENU : texture choisie"); Shot("13_texture"); Run(900); U.MenuBack(); U.MenuTurn(5, now); U.MenuPress(now); U.MenuPress(now); U.MenuTurn(1, now); Ok(U.mono == 1, "SYSTEME : entree mono"); Shot("14_systeme"); U.MenuTurn(1, now); U.MenuPress(now); U.MenuBack();

    // SNAP
    const float s0 = Sum(); Tap(K_SNAP); Tap(K_MUTATE); Ok(fabsf(Sum() - s0) > .001f, "MUTATE change le son"); Tap(K_SNAP); Ok(fabsf(Sum() - s0) < 1e-4f, "SNAP ramene la photo");
    Tap(K_MUTATE, 700); const float s1 = Sum(); U.Down(K_SNAP, now, E.st); Run(320); Shot("15_snap"); U.Ring(1, .251f, 0, now); U.Ring(0, 0, 0, now); Run(400); Shot("16_range"); U.Up(K_SNAP, now); Ok(fabsf(Sum() - s1) < 1e-4f, "SNAP + B : le son reste en place");
    U.LoadTex(5, now); Tap(K_MORPH); U.Ring(1, .25f, 0, now); Run(500); Ok(fabsf(Sum() - s1) < 1e-3f, "MORPH sur B : le son range est la"); U.Ring(1, .3f, 0, now); Run(500); Shot("17_morph"); Ok(fabsf(Sum() - s1) > .01f, "entre B et C : un melange"); U.Ring(0, 0, 0, now); Tap(K_MORPH);
    // anneau
    U.Ring(1, .2f, 0, now); Run(30); Ok(U.touch == .2f, "un doigt gratte"); U.Ring(2, .5f, .2f, now); Run(10); Ok(U.touch < 0 && U.s.v[START] == .2f && fabsf(U.s.v[LEN] * U.s.v[LEN] - .3f) < .001f, "deux doigts : le morceau de .2 a .5"); U.Ring(1, .5f, 0, now); U.Ring(0, 0, 0, now); Run(500); U.Ring(1, .4f, 0, now); Run(40); U.Ring(0, 0, 0, now); Run(100); U.Ring(1, .41f, 0, now); Run(20); U.Ring(0, 0, 0, now); Ok(U.s.v[START] == 0 && U.s.v[LEN] == 1, "deux petits coups : boucle entiere");
    Tap(K_FREEZE); Ok(U.freeze, "FREEZE : petit coup reste"); Tap(K_FREEZE); Ok(!U.freeze, "encore : lache"); Tap(K_STUTTER, 600); Ok(!U.stut, "STUTTER tenu lache avec le doigt");
    // carte microSD : un cran a gauche depuis MAIN
    static const char *const nm[4] = {"BOUCLE 001", "BOUCLE 002", "PLUIE SUR LE TOIT", "VOIX DE MAMAN"}; U.fileName = [](int i) { return nm[i]; }; U.MenuBack(); U.MenuBack(); U.MenuTurn(-1, now); U.MenuPress(now); Ok(U.wantFile == 0, "FICHIERS relit la carte"); U.wantFile = -1; Run(900); Shot("18_sans_carte"); U.MenuPress(now); Ok(U.wantFile == 0, "sans carte : relit encore"); U.wantFile = -1;
    U.card = true; U.files = 4; U.MenuPress(now); Ok(U.wantFile == 1, "SAUVER"); U.wantFile = -1; U.MenuTurn(1, now); U.MenuPress(now); U.MenuTurn(1, now); Ok(U.act == 1 && U.wantFile < 0, "EN PESANT : son seul"); U.MenuPress(now); U.MenuTurn(3, now); Run(900); Shot("19_fichiers"); U.MenuPress(now); Ok(U.wantFile == 4, "troisieme fichier"); U.wantFile = -1;
    U.MenuTurn(9, now); U.card = false; U.MenuPress(now); Ok(U.wantFile == 0, "carte retiree : la liste ne deborde pas"); U.wantFile = -1; Run(50); U.MenuBack(); U.act = 2; U.card = true; U.files = 4; U.MenuTurn(-1, now); U.MenuPress(now); U.wantFile = -1; U.MenuTurn(-9, now); U.MenuTurn(3, now); U.MenuPress(now); Ok(U.wantFile < 0, "EFFACE demande une fois"); Shot("20_efface"); Run(300); U.MenuPress(now); Ok(U.wantFile == 3, "puis efface"); U.wantFile = -1; U.MenuPress(now); Run(2600); U.MenuPress(now); Ok(U.wantFile < 0, "trop tard : redemande"); U.act = 0; U.card = false; U.files = 0; U.MenuBack();
    // memoire permanente
    static Bank b; U.Store(b); static Ui V; V.Init(1); Ok(V.Recall(b), "reglages relus"); float e = 0; for(int i = 0; i < NP; i++) { e = fmaxf(e, fabsf(V.s.v[i] - U.s.v[i])); for(int m = 0; m < 4; m++) e = fmaxf(e, fabsf(V.sc[1].D[m][i] - U.sc[1].D[m][i])); } Ok(e < .005f, "et identiques"); b.sc[2].ms[1] = 99; Ok(!V.Recall(b), "memoire abimee : refusee"); printf("     %d octets\n", (int)sizeof(Bank));

    // doigts sur l'anneau
    RingReader R; int d[12]; float worst = 0; for(int k = 0; k < 1200; k++) { const float p = k / 1200.f; uint16_t t = 0; for(int i = 0; i < 12; i++) { float q = fabsf(p * 12 - i); q = fminf(q, 12 - q); d[i] = (int)(60 * fmaxf(0, 1 - q / 1.1f)); if(d[i] > 10) t |= 1 << i; } R.Read(t, d); float q = fabsf(R.pos[0] - p); q = fminf(q, 1 - q); worst = fmaxf(worst, q); if(R.n != 1) worst = 9; } printf("     erreur de position : %.1f degres\n", worst * 360); Ok(worst < .02f, "anneau : position fine, un seul doigt");
    for(int i = 0; i < 12; i++) d[i] = i == 1 || i == 7 ? 50 : 0; R.Read(1 << 1 | 1 << 7, d); Ok(R.n == 2, "deux doigts separes"); R.Read(0xFFF, d); Ok(R.n == 1, "paume : pas de plantage"); R.Read(0, d); Ok(R.n == 0, "rien");
    Accel ac; ac.t[0] = 1000; Ok(ac.Step(0, 1, 1200) == 1 && ac.Step(0, 1, 1210) == 6 && ac.Step(0, -2, 1300) == -4, "tourner vite va plus loin");

    // n'importe quoi, longtemps
    srand(3); for(int k = 0; k < 9000; k++)
    {
        const int q = rand() % 12, z = rand() % KEYS; inA = rand() % 3 * .4f; if(q < 3) U.Down(z, now, E.st); else if(q < 6) U.Up(z, now); else if(q == 6) U.Turn(rand() % 8, rand() % 13 - 6, now); else if(q == 7) U.MenuTurn(rand() % 2 ? 1 : -1, now); else if(q == 8) U.MenuPress(now); else if(q == 9) U.Ring(rand() % 3, rand() / (RAND_MAX + 1.f), rand() / (RAND_MAX + 1.f), now); else if(q == 10) U.Press(rand() % 8, now); else if(rand() % 9 == 0) U.MenuBack(); else U.Volume(rand() % 100 * .01f, now, true); Run(rand() % 25);
        for(float x : U.s.v) if(!(x >= 0 && x <= 1)) { Ok(false, "reglage hors limites"); k = 1 << 20; break; }
    }
    Ok(E.heals == 0, "9000 gestes au hasard, aucune erreur de calcul"); printf(bad ? "%d ECHEC(S)\n" : "TOUT PASSE\n", bad); return bad;
}
