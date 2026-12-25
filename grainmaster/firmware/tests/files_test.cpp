// Le vrai FatFS, sur une fausse carte (une image FAT32). Voir LISEZMOI.md pour la commande.
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
#include "../files.h"
extern "C" {
#include "diskio.h"
}
using namespace gu;
static int bad = 0; static void Ok(bool c, const char *n) { printf("%s  %s\n", c ? "OK " : "NON", n); if(!c) bad++; }
static std::vector<uint8_t> img; static bool in = true; static long budget = -1; static int writes = 0;
extern "C" {
DSTATUS disk_initialize(BYTE) { return in ? 0 : STA_NOINIT; } DSTATUS disk_status(BYTE) { return in ? 0 : STA_NOINIT; }
DRESULT disk_read(BYTE, BYTE *b, DWORD s, UINT n) { if(!in || (s + n) * 512ul > img.size()) return RES_ERROR; memcpy(b, &img[s * 512ul], n * 512); return RES_OK; }
DRESULT disk_write(BYTE, const BYTE *b, DWORD s, UINT n) { if(!in || (s + n) * 512ul > img.size()) return RES_ERROR; if(budget == 0) { in = false; return RES_ERROR; } if(budget > 0) budget--; writes++; memcpy(&img[s * 512ul], b, n * 512); return RES_OK; }
DRESULT disk_ioctl(BYTE, BYTE c, void *b) { if(c == GET_SECTOR_COUNT) *(DWORD *)b = img.size() / 512; else if(c == GET_SECTOR_SIZE) *(WORD *)b = 512; return RES_OK; }
}
static FileName names[kFiles]; static FileWork work; static Files F(names, work); static Fr A[kMax + 8], B[kMax + 8]; static Bank ba, bb; static bool has;
static int Find(const char *n) { for(int i = 0; i < F.count; i++) if(!strcmp(names[i].show, n)) return i; return -1; }
static Files::Msg Save(int n) { Files::Msg m = F.Save(n, ba); while(F.Active()) m = F.SaveStep([](int i) { return A[i]; }); return m; }
static Files::Msg Load(int i) { memset(B, 0x55, sizeof B); Files::Msg m = F.Open(i, bb, has); while(F.Active()) m = F.LoadStep(B); return m; }
int main(int c, char **a)
{
    FILE *f = fopen(a[1], "rb"); fseek(f, 0, SEEK_END); img.resize(ftell(f)); rewind(f); if(fread(&img[0], 1, img.size(), f)) {} fclose(f);
    srand(3); for(int i = 0; i < kMax; i++) A[i] = {(int16_t)(rand() % 65536 - 32768), (int16_t)(rand() % 65536 - 32768)}; Ui u, v; u.Init(7); u.LoadTex(5, 1); u.sc[2].v[3] = .123f; u.Store(ba); v.Init(1);
    in = false; F.Scan(); Ok(!F.card, "sans carte"); Ok(F.Save(1000, ba) == Files::NOCARD, "sauver sans carte : refuse"); in = true; F.Scan(); Ok(F.card, "carte lue"); printf("     %d fichiers\n", F.count); for(int i = 0; i < F.count && i < 30; i++) printf("       [%s] %s\n", names[i].show, names[i].open);
    // les fichiers prepares par files_make.py : une onde de 440 Hz (gauche) et 660 Hz (droite) a la moitie du maximum
    for(int i = 0; i < F.count; i++)
    {
        const Files::Msg m = Load(i); if(strstr(names[i].show, "MAUVAIS")) { Ok(m == Files::BAD, names[i].show); continue; } if(m != Files::LOADED) { Ok(false, names[i].show); continue; }
        const int n = F.Frames(); const bool mono = (strstr(names[i].show, "MONO") || strstr(names[i].show, "NNNN")); double e = 0, s = 0; const float fr = 660.f; for(int k = 200; k < n - 200; k++) { const double x = 16383.5 * sin(6.283185307179586 * 440 * k / 48000.), y = mono ? x : 16383.5 * sin(6.283185307179586 * fr * k / 48000.); e += (B[k].l - x) * (B[k].l - x) + (B[k].r - y) * (B[k].r - y); s += x * x + y * y; }
        const double db = 10 * log10(s / (e + 1e-9)); printf("       %-18s %6.2f s, %.0f dB\n", names[i].show, n / 48000., db); if(db < (strstr(names[i].show, "8B") ? 38 : 55)) Ok(false, "son abime");
        if(B[n].l != 0x5555) Ok(false, "ecrit trop loin");
    }
    Ok(!bad, "tous les formats lus");
    const int n0 = F.count; int k0; Ok(Save(48000 * 10 + 7) == Files::SAVED && !strcmp(F.Name(), "BOUCLE 001"), "BOUCLE 001"); Ok(Save(4001) == Files::SAVED && !strcmp(F.Name(), "BOUCLE 002"), "BOUCLE 002"); Ok(F.count == n0 + 2, "elles sont dans la liste");
    writes = 0; Ok(Save(kMax) == Files::SAVED, "la plus longue"); printf("     2 min 30 : %d ecritures\n", writes); bool same = Load(Find("BOUCLE 003")) == Files::LOADED && F.Frames() == kMax && !memcmp(A, B, kMax * 4); Ok(same && B[kMax].l == 0x5555, "relue a l'identique"); Ok(has && v.Recall(bb) && v.tex == 5 && fabsf(v.sc[2].v[3] - .123f) < .001f, "avec ses reglages et ses scenes");
    Ok(Load(Find("BOUCLE 002")) == Files::LOADED && F.Frames() == 4001 && !memcmp(A, B, 4001 * 4), "la petite aussi");
    k0 = F.count; Ok(F.Delete(Find("BOUCLE 002")) == Files::GONE && F.count == k0 - 1 && Find("BOUCLE 002") < 0, "effacer un fichier");
    // la boucle change pendant la sauvegarde
    F.Save(48000 * 20, ba); F.SaveStep([](int i) { return A[i]; }); Ok(F.Drop(Files::STOPPED) == Files::STOPPED, "arretee"); F.Scan(); Ok(Find("BOUCLE 004") < 0, "et effacee");
    // carte pleine
    int k = 0; Files::Msg m = Files::SAVED; while(m == Files::SAVED && k++ < 200) m = Save(kMax); Ok(m == Files::FULL, "carte pleine : dit, sans planter"); const int nf = F.count; F.Scan(); Ok(F.count == nf || F.count == nf + 0, "pas de fichier a moitie"); Ok(Load(Find("BOUCLE 003")) == Files::LOADED && !memcmp(A, B, kMax * 4), "les anciennes sont intactes");
    f = fopen((std::string(a[1]) + ".apres").c_str(), "wb"); fwrite(&img[0], 1, img.size(), f); fclose(f);
    // carte retiree au milieu
    f = fopen(a[1], "rb"); if(fread(&img[0], 1, img.size(), f)) {} fclose(f); F.Scan(); Save(48000 * 5); std::vector<uint8_t> base = img; int ok = 0;
    for(int t = 0; t < 60; t++) { img = base; in = true; F.Scan(); budget = rand() % 90; m = Save(48000 * 8); budget = -1; in = true; F.Scan(); if(F.card && Load(Find("BOUCLE 001")) == Files::LOADED && F.Frames() == 240000 && !memcmp(A, B, 240000 * 4)) ok++; }
    Ok(ok == 60, "carte retiree pendant l'ecriture : l'ancienne boucle reste bonne"); img = base; in = true; F.Scan(); F.Open(Find("BOUCLE 001"), bb, has); F.LoadStep(B); in = false; m = Files::NONE; while(F.Active()) m = F.LoadStep(B); Ok(m == Files::ERR, "retiree pendant la lecture : dit");
    printf(bad ? "%d ECHEC(S)\n" : "TOUT PASSE\n", bad); return bad;
}
