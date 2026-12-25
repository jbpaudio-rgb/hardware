// GrainMaster : gestes, menus et ecran 128 x 64. Meme interface que le simulateur, sans dependance materielle.
#pragma once
#include <cstdio>
#include "engine.h"
#include "font5x7.h"
#include "sounds.h"
#include "textures.h"
namespace gu
{
enum Key { K_REC, K_PLAY, K_FREEZE, K_STUTTER, K_SCATTER, K_MUTATE, K_SNAP, K_UNDO, K_TAPE, K_GRAIN, K_RESON, K_BREAK, K_SPACE, K_MOD, K_MORPH, KEYS };
struct Scene { float v[NP], D[4][NP], mr[4]; uint8_t ms[4], env, gch; };

// Ce qui reste en memoire quand on debranche. 16 bits par reglage, 8 bits par cable
struct Pack { uint16_t v[NP]; int8_t D[4][NP]; uint8_t mr[4], ms[4], env, gch; };
struct Bank
{
    uint32_t magic; Pack cur, sc[4]; uint8_t by[5], tex, gam, mon, mono, son;
    bool operator!=(const Bank &o) const { return memcmp(this, &o, sizeof(Bank)) != 0; }
};
constexpr uint32_t kMagic = 0x47553031; // GU01

class Ui
{
  public:
    Scene s, sc[4]; float vol = .5f, touch = -1, mpos = -1; uint8_t by[5] = {}, gam = 0, mon = 0, mono = 0; int tex = 1, son = 0;
    bool  play = true, freeze = false, stut = false, scat = false, mor = false, on = true, dirty = true;
    int   wantLoad = -1; Cmd wantCmd[4] = {}; int cmds = 0; uint32_t changed = 0; // pour main.cpp
    // Carte microSD. wantFile : -1 rien, 0 relire la carte, 1 sauver, 2 et plus : charger le fichier wantFile - 2
    int   wantFile = -1, files = 0; bool card = false; uint8_t act = 0; // act : 0 charge tout, 1 le son seul, 2 efface
    const char *(*fileName)(int) = nullptr;
    uint8_t fb[1024];

    void Init(uint32_t seed) { sd_ = seed | 1; Texture_(1, s); static const uint8_t k[4] = {0, 1, 10, 3}; for(int i = 0; i < 4; i++) Texture_(k[i], sc[i]); memset(hist_, 0, sizeof hist_); memset(fb, 0, sizeof fb); }
    void Fill(Params &p) const
    {
        memcpy(p.v, s.v, sizeof p.v); memcpy(p.D, s.D, sizeof p.D); memcpy(p.mr, s.mr, sizeof p.mr); memcpy(p.ms, s.ms, 4); memcpy(p.by, by, 5);
        p.vol = vol; p.touch = touch; p.env = s.env; p.gch = s.gch; p.gam = gam; p.mon = mon; p.mono = mono; p.on = on; p.freeze = freeze; p.play = play; p.scat = scat; p.stut = stut;
    }
    // ------------------------------------------------ memoire permanente
    void Store(Bank &b) const { memset(&b, 0, sizeof b); b.magic = kMagic; To(s, b.cur); for(int i = 0; i < 4; i++) To(sc[i], b.sc[i]); memcpy(b.by, by, 5); b.tex = tex; b.gam = gam; b.mon = mon; b.mono = mono; b.son = son; }
    bool Recall(const Bank &b)
    {
        if(b.magic != kMagic || b.tex > 11 || b.gam > 3 || b.mon > 2 || b.mono > 1 || b.son > 3) return false;
        for(int i = -1; i < 4; i++) { const Pack &q = i < 0 ? b.cur : b.sc[i]; if(q.env > 3 || q.gch > 4) return false; for(int k = 0; k < 4; k++) if(q.ms[k] > 6) return false; }
        From(b.cur, s); for(int i = 0; i < 4; i++) From(b.sc[i], sc[i]); memcpy(by, b.by, 5); tex = b.tex; gam = b.gam; mon = b.mon; mono = b.mono; son = b.son; dirty = true; return true;
    }

    // ------------------------------------------------ encodeurs. d en crans, deja acceleres
    void Turn(int i, int d, uint32_t now)
    {
        if(sel_ == 5) { if(i < 4) s.mr[i] = Cl(s.mr[i] + d * .02f); else s.ms[i - 4] = (s.ms[i - 4] + (d > 0 ? 1 : 6)) % 7; M_ = i % 4; }
        else { const int k = sel_ * 8 + i; if(modOn_) s.D[M_][k] = Cl(s.D[M_][k] + d * .024f, -1, 1); else s.v[k] = Cl(s.v[k] + d * .02f); }
        in_ = false; page_ = 0; Show(i, now); Touch_(now);
    }
    void Press(int i, uint32_t now) // remet au depart
    {
        if(sel_ == 5) { if(i < 4) s.mr[i] = .4f; else s.ms[i - 4] = 0; } else { const int k = sel_ * 8 + i; if(modOn_) s.D[M_][k] = 0; else s.v[k] = kDef[k]; } Show(i, now); Touch_(now);
    }
    void Volume(float v, uint32_t now, bool show) { vol = v; dirty = true; if(show) Show(8, now); }
    void MenuTurn(int d, uint32_t now)
    {
        tI_ = -1; const int q = d > 0 ? 1 : -1; if(modOn_) { M_ = (M_ + q + 4) % 4; return; }
        for(int n = abs(d); n--;) { if(!in_) page_ = (page_ + q + 7) % 7; else { const int L = Count(); if(edit_) Edit(q); else row_ = row_ + q < 0 ? 0 : row_ + q >= L ? L - 1 : row_ + q; } } Touch_(now);
    }
    void MenuPress(uint32_t now)
    {
        tI_ = -1; if(modOn_) { M_ = (M_ + 1) % 4; return; } if(!Count()) return;
        if(!in_) { in_ = true; edit_ = false; row_ = page_ == 1 ? tex : page_ == 2 ? son : 0; if(page_ == 6) wantFile = 0; } else { if(row_ >= Count()) row_ = 0; if(Editable()) edit_ = !edit_; else Go(now); } Touch_(now);
    }
    void MenuBack() { if(edit_) edit_ = false; else { in_ = false; page_ = 0; } }

    // ------------------------------------------------ touches
    void Down(int k, uint32_t now, int st)
    {
        if(k < 0 || k >= KEYS || held_[k]) return; held_[k] = true; t0_[k] = now; done_[k] = false;
        switch(k)
        {
            case K_REC: if(st == 0) { s.v[START] = 0; s.v[LEN] = 1; play = true; } Queue(C_REC); break;
            case K_PLAY: play = !play; break;
            case K_FREEZE: Mom(k, freeze); break; case K_STUTTER: Mom(k, stut); break; case K_SCATTER: Mom(k, scat); break;
            case K_SNAP: used_ = false; was_[k] = snap_; if(!snap_) { snap_ = true; shot_ = s; memcpy(shotBy_, by, 5); Say("PHOTO", now); } break;
            case K_MOD: if(modOn_) { modOn_ = false; sel_ = last_; } else { modOn_ = true; last_ = sel_; sel_ = 5; } in_ = false; page_ = 0; tI_ = -1; break;
            case K_MORPH: mor = !mor; touch = -1; Say(mor ? "MORPH A B C D" : "BOUCLE", now); break;
        }
        Touch_(now);
    }
    void Up(int k, uint32_t now)
    {
        if(k < 0 || k >= KEYS || !held_[k]) return; held_[k] = false; const bool shrt = now - t0_[k] <= 350;
        switch(k)
        {
            case K_FREEZE: if(was_[k] || !shrt) freeze = false; break; case K_STUTTER: if(was_[k] || !shrt) stut = false; break; case K_SCATTER: if(was_[k] || !shrt) scat = false; break;
            case K_SNAP: if(used_) { used_ = false; if(!was_[k]) snap_ = false; } else if(was_[k] || !shrt) { s = shot_; memcpy(by, shotBy_, 5); snap_ = false; mpos = -1; Say("RETOUR", now); } break;
            case K_MUTATE: if(!done_[k]) Mutate(false, now); break;
            case K_UNDO: if(!done_[k]) { Queue(C_UNDO); Say("UNDO", now); } break;
            case K_TAPE: case K_GRAIN: case K_RESON: case K_BREAK: case K_SPACE: if(!done_[k]) { const int i = k - K_TAPE; big_ = sel_ == i && !modOn_ ? !big_ : false; sel_ = i; in_ = false; page_ = 0; tI_ = -1; } break;
        }
        Touch_(now);
    }
    void Tick(uint32_t now) // touches tenues
    {
        auto due = [&](int k, uint32_t ms) { if(held_[k] && !done_[k] && now - t0_[k] >= ms) { done_[k] = true; return true; } return false; };
        if(due(K_MUTATE, 550)) Mutate(true, now); if(due(K_UNDO, 900)) { Queue(C_WIPE); Say("VIDE", now); }
        for(int i = 0; i < 5; i++) if(due(K_TAPE + i, 500)) { by[i] ^= 1; char t[16]; snprintf(t, sizeof t, "%s %s", kBlock[i], by[i] ? "OFF" : "ON"); Say(t, now); Touch_(now); }
    }

    // ------------------------------------------------ anneau : 0, 1 ou 2 doigts, positions de 0 a 1
    void Ring(int n, float a, float b, uint32_t now)
    {
        if(n == 0) { if(rn_) { touch = -1; rn_ = 0; two_ = false; ignore_ = false; dirty = true; } return; }
        if(n == 2 && rn_ && Far(b, ra_) < Far(a, ra_)) { const float t = a; a = b; b = t; } // le premier doigt reste le premier
        if(!rn_)
        {
            if(held_[K_SNAP]) { const int i = (int)(a * 4 + .5f) & 3; sc[i] = s; used_ = true; tI_ = -1; ignore_ = true; char t[] = "SNAP > A"; t[7] += i; Say(t, now); }
            else if(!mor && n == 1) { if(now - rT_ < 330 && Far(a, rX_) < .06f) { s.v[START] = 0; s.v[LEN] = 1; Say("BOUCLE ENTIERE", now); } rT_ = now; rX_ = a; }
        }
        rn_ = n; ra_ = a; if(ignore_) return;
        if(mor) Morph(a); else if(n == 2 || two_) { two_ = true; touch = -1; if(n == 2) { s.v[START] = a; float d = b - a; if(d < 0) d += 1; s.v[LEN] = sqrtf(fmaxf(.004f, d)); } } else touch = a;
        Touch_(now);
    }
    void Morph(float x)
    {
        mpos = x; const float q = x * 4; const int i = (int)q; const float t = Cl((q - i - .07f) / .86f), k = t * t * (3 - 2 * t); const Scene &A = sc[i & 3], &B = sc[(i + 1) & 3], &N = t < .5f ? A : B;
        for(int j = 0; j < NP; j++) { s.v[j] = A.v[j] + (B.v[j] - A.v[j]) * k; for(int m = 0; m < 4; m++) s.D[m][j] = A.D[m][j] + (B.D[m][j] - A.D[m][j]) * k; }
        for(int m = 0; m < 4; m++) { s.mr[m] = A.mr[m] + (B.mr[m] - A.mr[m]) * k; s.ms[m] = N.ms[m]; } s.env = N.env; s.gch = N.gch; dirty = true;
    }
    void LoadTex(int i, uint32_t now) { tex = (i % 12 + 12) % 12; Texture_(tex, s); memset(by, 0, 5); mpos = -1; Say(kTex[tex].name, now); Touch_(now); }
    void LoadSon(int i, uint32_t now) { son = i & 3; wantLoad = son; play = true; freeze = false; s.v[START] = 0; Say(kSons[son], now); Touch_(now); }
    void Say(const char *t, uint32_t now) { strncpy(note_, t, sizeof note_ - 1); noteT_ = now; noteOn_ = true; }
    bool Idle() const { if(rn_) return false; for(bool h : held_) if(h) return false; return true; }

    // ------------------------------------------------ dessin
    int  Lit() const { int n = 0; for(uint8_t b : fb) n += __builtin_popcount(b); return n; }
    bool Get(int x, int y) const { return fb[y / 8 * 128 + x] >> (y & 7) & 1; }
    void Splash(const char *a, const char *b) { memset(fb, 0, sizeof fb); Mid(a, 14, 2); Mid(b, 36, 2); }
    void Draw(uint32_t now, const Engine &E)
    {
        memset(fb, 0, sizeof fb); hp_ = (hp_ + 1) & 127; for(int m = 0; m < 4; m++) hist_[m][hp_] = (int8_t)(E.m[m] * 20);
        const bool rec1 = E.st == 1, rec = rec1 || E.st == 3; char t[24];
        if(tI_ >= 0 && now - tT_ < 1000) Gest(tI_, now, E);
        else if(held_[K_SNAP] && !used_ && now - t0_[K_SNAP] > 280)
        {
            noteOn_ = false; Txt("SNAP SUR ?", 34, 28); static const uint8_t X0[4] = {61, 114, 61, 8}, Y0[4] = {8, 28, 49, 28}; for(int i = 0; i < 4; i++) { Box(X0[i] - 3, Y0[i] - 3, 12, 13); char c[2] = {(char)('A' + i), 0}; Txt(c, X0[i], Y0[i], false); }
        }
        else if(page_ == 0 && mor && rn_)
        {
            static const uint8_t X0[4] = {64, 104, 64, 24}, Y0[4] = {10, 32, 54, 32};
            for(int i = 0; i < 4; i++) { float d = fabsf(mpos * 4 - i); d = fminf(d, 4 - d); const float r = 2 + fmaxf(0, 1 - d) * 8; for(float a = 0; a < 1; a += .016f) Px(X0[i] + Sn(a + .25f) * r * 1.6f, Y0[i] + Sn(a) * r); char c[2] = {(char)('A' + i), 0}; Txt(c, X0[i] - 2, Y0[i] - 3); }
            Line(64, 32, 64 + Sn(mpos) * 26, 32 - Sn(mpos + .25f) * 13);
        }
        else if(page_ == 0)
        {
            const float sec = (rec1 ? E.w : E.len) / (float)kRate;
            if(big_ && !modOn_) { Wave(now, 10, 46, true, E); if(rec) strcpy(t, "REC"); else if(!play) strcpy(t, "STOP"); else Val(SPEED, s.v[SPEED], t); Txt(t, 2, 1); if(E.st) { Time(sec, t); Txt(t, 90, 1); } Box(0, 60, Cl(E.lvl) * 128, 3); }
            else if(rec1) { Wave(now, 12, 50, false, E); Box(0, 0, 128, 10); strcpy(t, "REC "); Time(sec, t + 4); Txt(t, 2, 1, false); }
            else Grid(now, E);
            if(E.st == 3) Box(120, 2, 5, 5, now % 600 < 300);
        }
        else
        {
            static const char *const P[7] = {"MAIN", "TEXTURES", "SONS", "SCENES", "GRAINS", "SYSTEME", "FICHIERS"}; Box(0, 0, 128, 10); Txt(P[page_], 2, 1, false);
            if(in_) Txt(edit_ ? "EDIT" : ">", edit_ ? 102 : 120, 1, false); else { snprintf(t, sizeof t, "%d/6", page_); Txt(t, 108, 1, false); }
            const int L = Count(); if(row_ >= L) row_ = L ? L - 1 : 0; int top = row_ - 2; if(top > L - 5) top = L - 5; if(top < 0) top = 0;
            for(int i = 0; i < 5 && top + i < L; i++)
            {
                char a[20], b[12]; Item(top + i, a, b); const int y = 13 + i * 10, X0 = 126 - (int)strlen(b) * 6; const bool h = in_ && top + i == row_;
                if(h && !edit_) Box(0, y - 1, 128, 9); Txt(a, 2, y, !(h && !edit_)); if(h && edit_) Box(X0 - 2, y - 1, 128, 9); Txt(b, X0, y, !h);
            }
        }
        if(noteOn_ && now - noteT_ < 800) { int w = (int)strlen(note_) * 6 + 10; if(w > 128) w = 128; Box(64 - w / 2, 22, w, 19, false); Box(65 - w / 2, 23, w - 2, 17); Txt(note_, 69 - w / 2, 28, false); } else noteOn_ = false;
    }

  private:
    static constexpr const char *kBlock[5] = {"TAPE", "GRAIN", "RESON", "BREAK", "SPACE"}; static constexpr const char *kShape[7] = {"ONDE", "RAMPE", "CARRE", "HASAR", "DERIV", "CHAOS", "SUIVI"};
    static constexpr const char *kName[NP] = {"SPEED", "START", "LEN", "SLICE", "SHUF", "STUT", "WOW", "MEM", "SIZE", "DENS", "SPRAY", "PITCH", "STACK", "BACK", "WARP", "MIX", "NOTE", "CHORD", "DECAY", "DAMP", "DETUN", "CUT", "RESO", "WET",
                                              "DRIVE", "FOLD", "CRUSH", "RATE", "RING", "GATE", "TILT", "WET", "TIME", "FBACK", "SHIM", "ROOM", "TAIL", "TONE", "DUCK", "WET"};
    uint32_t sd_ = 1, tT_ = 0, noteT_ = 0, t0_[KEYS] = {}, rT_ = 0; int sel_ = 1, last_ = 1, M_ = 0, tI_ = -1, page_ = 0, row_ = 0, rn_ = 0, hp_ = 0; bool modOn_ = false, big_ = false, in_ = false, edit_ = false, snap_ = false, used_ = false, two_ = false, ignore_ = false, noteOn_ = false;
    bool held_[KEYS] = {}, was_[KEYS] = {}, done_[KEYS] = {}; float ra_ = 0, rX_ = -9, ph_ = 0; Scene shot_; uint8_t shotBy_[5]; char note_[20] = {}; int8_t hist_[4][128]; int sure_ = -1;

    float R() { sd_ = sd_ * 1664525u + 1013904223u; return (sd_ >> 8) * (1 / 16777216.f); }
    static float Far(float a, float b) { const float d = fabsf(a - b); return d > .5f ? 1 - d : d; }
    void Touch_(uint32_t now) { dirty = true; changed = now ? now : 1; }
    void Show(int i, uint32_t now) { tI_ = i; tT_ = now; }
    void Queue(Cmd c) { if(cmds < 4) wantCmd[cmds++] = c; }
    void Mom(int k, bool &b) { was_[k] = b; b = true; }
    static void To(const Scene &a, Pack &b) { for(int i = 0; i < NP; i++) { b.v[i] = (uint16_t)(Cl(a.v[i]) * 65535 + .5f); for(int m = 0; m < 4; m++) b.D[m][i] = (int8_t)lrintf(Cl(a.D[m][i], -1, 1) * 125); } for(int m = 0; m < 4; m++) { b.mr[m] = (uint8_t)(Cl(a.mr[m]) * 250 + .5f); b.ms[m] = a.ms[m]; } b.env = a.env; b.gch = a.gch; }
    static void From(const Pack &a, Scene &b) { for(int i = 0; i < NP; i++) { b.v[i] = a.v[i] / 65535.f; for(int m = 0; m < 4; m++) b.D[m][i] = Cl(a.D[m][i] / 125.f, -1, 1); } for(int m = 0; m < 4; m++) { b.mr[m] = Cl(a.mr[m] / 250.f); b.ms[m] = a.ms[m]; } b.env = a.env; b.gch = a.gch; }
    static void Texture_(int i, Scene &q)
    {
        const Texture &T = kTex[i]; memcpy(q.v, kDef, sizeof q.v); memset(q.D, 0, sizeof q.D); for(const auto &a : T.set) { if(a[0] < 0) break; q.v[a[0]] = a[1] * .01f; } for(const auto &a : T.mod) { if(a[0] < 0) break; q.D[a[0]][a[1]] = a[2] * .01f; }
        for(int m = 0; m < 4; m++) { q.mr[m] = T.mr[m] * .01f; q.ms[m] = T.ms[m]; } q.env = T.env; q.gch = T.gch;
    }
    void Mutate(bool all, uint32_t now)
    {
        const float w = all ? .5f : .22f; const int b = sel_ > 4 ? 1 : sel_; float *v = s.v;
        for(int k = 0; k < NP; k++) { if(k == MEM || (k == START && !all) || (!all && k / 8 != b)) continue; if(R() < (all ? .55f : .7f)) { float t = v[k] + (R() + R() - 1) * w * 2; if(t < 0) t = -t; if(t > 1) t = 2 - t; v[k] = Cl(t); } }
        v[LEN] = fmaxf(.12f, v[LEN]); v[BWET] = fmaxf(.4f, v[BWET]); if(fabsf(v[SPEED] - .5f) < .03f) v[SPEED] = .6f;
        if(all)
        {
            static const uint8_t K[16] = {SPEED, START, SIZE, DENS, SPRAY, PITCH, WARP, NOTE, CHORD, CUT, FOLD, RATE, RING, TIME, SHIM, STUT}; memset(s.D, 0, sizeof s.D);
            for(int n = 0; n < 7; n++) { const int m = (int)(R() * 4), k = K[(int)(R() * 16)]; s.D[m][k] = (R() * 2 - 1) * .8f; } for(int m = 0; m < 4; m++) { s.mr[m] = .15f + R() * .6f; s.ms[m] = (uint8_t)(R() * 7); } s.env = (uint8_t)(R() * 4); s.gch = (uint8_t)(R() * 5); Say("TOUT MUTE", now);
        }
        else { char t[16]; snprintf(t, sizeof t, "MUTE %s", kBlock[b]); Say(t, now); }
        mpos = -1; Touch_(now);
    }

    // ------------------------------------------------ menu
    int  Count() const { static const uint8_t n[6] = {0, 12, 4, 5, 3, 3}; return page_ == 6 ? (card ? 2 + files : 1) : n[page_]; }
    bool Editable() const { return page_ == 4 || (page_ == 5 && row_ < 2) || (page_ == 6 && row_ == 1); }
    void Item(int i, char *a, char *b) const
    {
        static const char *const env[4] = {"DOUX", "PERCU", "ENVERS", "CARRE"}, *const ch[5] = {"OCTAVES", "QUINTES", "MAJEUR", "MINEUR", "SUS"}, *const g[4] = {"DEMI-TONS", "QUINTES", "OCTAVES", "LIBRE"}, *const eco[3] = {"AUTO", "ON", "OFF"};
        b[0] = 0; if(page_ == 1) { strcpy(a, kTex[i].name); if(i == tex) strcpy(b, "<"); } else if(page_ == 2) { strcpy(a, kSons[i]); if(i == son) strcpy(b, "<"); }
        else if(page_ == 3) { if(i < 4) { strcpy(a, "RANGER EN A"); a[10] += i; } else strcpy(a, "HASARD X4"); }
        else if(page_ == 4) { strcpy(a, i == 0 ? "FORME" : i == 1 ? "STACK" : "PITCH"); strcpy(b, i == 0 ? env[s.env] : i == 1 ? ch[s.gch] : g[gam]); }
        else if(page_ == 6) { if(!card) strcpy(a, "PAS DE CARTE"); else if(i == 0) strcpy(a, "SAUVER LA BOUCLE"); else if(i == 1) { strcpy(a, "EN PESANT"); strcpy(b, act == 0 ? "CHARGE" : act == 1 ? "SON SEUL" : "EFFACE"); } else { strncpy(a, fileName(i - 2), 19); a[19] = 0; } }
        else { strcpy(a, i == 0 ? "ENTREE" : i == 1 ? "ECOUTE IN" : "VIDER"); if(i < 2) strcpy(b, i ? eco[mon] : mono ? "MONO L" : "STEREO"); }
    }
    void Edit(int q)
    {
        auto c = [q](uint8_t &x, int n) { x = (x + q + n) % n; };
        if(page_ == 4) { if(row_ == 0) c(s.env, 4); else if(row_ == 1) c(s.gch, 5); else c(gam, 4); } else if(page_ == 6) c(act, 3); else if(page_ == 5) { if(row_ == 0) c(mono, 2); else if(row_ == 1) c(mon, 3); }
    }
    void Go(uint32_t now)
    {
        if(page_ == 6) { if(card && row_ > 1 && act == 2 && (sure_ != row_ || now - noteT_ > 2500)) { sure_ = row_; Say("ENCORE = EFFACE", now); } else { sure_ = -1; wantFile = card ? row_ + (row_ == 0) : 0; } } else if(page_ == 1) LoadTex(row_, now); else if(page_ == 2) LoadSon(row_, now); else if(page_ == 5) { Queue(C_WIPE); Say("VIDE", now); }
        else if(row_ < 4) { sc[row_] = s; char t[] = "SCENE A"; t[6] += row_; Say(t, now); }
        else { uint8_t q[12]; for(int i = 0; i < 12; i++) q[i] = i; for(int i = 0; i < 4; i++) { const int j = i + (int)(R() * (12 - i)); const uint8_t t = q[i]; q[i] = q[j]; q[j] = t; Texture_(q[i], sc[i]); } Say("4 SCENES", now); }
    }

    // ------------------------------------------------ outils de dessin
    void Px(int x, int y, bool on = true) { if((unsigned)x > 127 || (unsigned)y > 63) return; uint8_t &b = fb[y / 8 * 128 + x], m = 1 << (y & 7); b = on ? b | m : b & ~m; }
    void Px(float x, float y) { Px((int)floorf(x), (int)floorf(y)); }
    void Box(float x, float y, float w, float h, bool on = true) { const int X = (int)floorf(x), Y = (int)floorf(y), W = (int)ceilf(w), H = (int)ceilf(h); for(int j = Y < 0 ? 0 : Y; j < Y + H && j < 64; j++) for(int i = X < 0 ? 0 : X; i < X + W && i < 128; i++) Px(i, j, on); }
    void Txt(const char *t, int x, int y, bool on = true, int z = 1) { for(; *t; t++, x += 6 * z) { const int c = *t - 32; if(c < 0 || c > 58) continue; for(int i = 0; i < 5; i++) for(int j = 0; j < 8; j++) if(kFont[c][i] >> j & 1) Box(x + i * z, y + j * z, z, z, on); } }
    void Mid(const char *t, int y, int z) { Txt(t, 64 - ((int)strlen(t) * 6 - 1) * z / 2, y, true, z); }
    void Line(float x0, float y0, float x1, float y1) { const float n = fmaxf(1, fmaxf(fabsf(x1 - x0), fabsf(y1 - y0))); for(int i = 0; i <= (int)n; i++) Px(x0 + (x1 - x0) * i / n, y0 + (y1 - y0) * i / n); }
    static void Time(float t, char *o) { const int d = (int)(t * 10); snprintf(o, 12, "%d:%02d.%d", d / 600 % 100, d / 10 % 60, d % 10); }
    static void Fix(float v, char *o) { const int n = (int)lrintf(fabsf(v) * 100); snprintf(o, 12, "%s%d.%02d", v < 0 && n ? "-" : "", n / 100 % 1000, n % 100); }
    void Wave(uint32_t now, int y0, int h, bool full, const Engine &E)
    {
        const int c = y0 + h / 2; if(E.st == 0) { if(full) Txt("VIDE", 40, 14, true, 2); if(now % 1000 < 600) Txt("TOUCHE REC", 34, full ? 40 : c - 3); return; }
        const int n = E.st == 1 ? E.w : E.len, K = n / kBlk + 1; const float ln = .002f + .998f * s.v[LEN] * s.v[LEN];
        for(int x = 0; x < 128; x++)
        {
            int a = (int)((int64_t)x * K / 128), b = (int)((int64_t)(x + 1) * K / 128), m = 0; if(b <= a) b = a + 1; for(; a < b; a++) if(E.pk[a] > m) m = E.pk[a];
            const int q = (int)lrintf(sqrtf(m * kIQ) * (h / 2 - 1)); float d = x / 128.f - s.v[START]; if(d < 0) d += 1; const bool in = ln > .995f || d < ln;
            for(int y = -q; y <= q; y++) if(in ? ((x + y) & 1) || abs(y) == q : x % 3 == 0 && (y == 0 || abs(y) == q)) Px(x, c + y);
        }
        if(E.st == 1 || n <= 0) return; auto fr = [n](double v) { v = v / n; return (float)(v - floor(v)); };
        const int hx = (int)(fr(E.r) * 127); Box(hx - 1, y0, 3, h, false); Box(hx, y0, 1, h); if(E.st == 3) Box(E.w * 127.f / n, y0, 1, h);
        for(const Voice &g : E.v) if(g.on) { const int z = Sn(g.ph / 2) > .6f ? 3 : 2, x = (int)(fr(g.x) * 127); const float Y = Cl(c - g.s * h / 64 + (g.y - .5f) * h * .7f, y0, y0 + h - 3); Box(x - 2, Y - 1, z + 2, z + 2, false); Box(x - 1, Y, z, z); }
    }
    static void Pct(float x, char *o, const char *pre = "") { snprintf(o, 12, "%s%d%%", pre, (int)lrintf(Cl(x) * 100)); }
    static void Val(int k, float v, char *o)
    {
        static const char *const N[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"}; int n;
        switch(k)
        {
            case SPEED: { const float d = (v - .5f) * 4; o[0] = 'X'; Fix(fabsf(d - 1) < .05f ? 1 : fabsf(d + 1) < .05f ? -1 : fabsf(d) < .05f ? 0 : d, o + 1); break; }
            case PITCH: n = (int)lrintf((v - .5f) * 48); snprintf(o, 12, n > 0 ? "+%d" : "%d", n); break; case SLICE: snprintf(o, 12, "%d", kSlices[(int)fminf(9, v * 10)]); break;
            case SIZE: snprintf(o, 12, "%d MS", (int)lrintf(6 * powf(110, v))); break; case TIME: snprintf(o, 12, "%d MS", (int)lrintf(8 * powf(150, v))); break; case NOTE: n = (int)(v * 48 + .5f); snprintf(o, 12, "%s%d", N[n % 12], 1 + n / 12); break;
            case CUT: if(fabsf(v - .5f) < .02f) strcpy(o, "OUVERT"); else Pct(fabsf(v - .5f) * 2, o, v < .5f ? "LP " : "HP "); break; case WARP: case TILT: n = (int)lrintf((v - .5f) * 200); snprintf(o, 12, n > 0 ? "+%d" : "%d", n); break; default: Pct(v, o);
        }
    }
    void Grid(uint32_t now, const Engine &E)
    {
        char t[16]; auto X = [](int i) { return (i % 4) * 32; }; auto Y = [](int i) { return i < 4 ? 24 : 45; };
        if(sel_ == 5)
        {
            Txt("MOD", 2, 2); for(int i = 0; i < 4; i++) { const float h = E.m[i] * 8; Box(38 + i * 24, h < 0 ? 10 : 10 - h, 12, fabsf(h) + 1); if(i == M_) Box(38 + i * 24, 20, 12, 1); }
            for(int i = 0; i < 8; i++) { const int x = X(i), y = Y(i), m = i % 4; if(i < 4) { t[0] = 'M'; t[1] = '1' + m; t[2] = 0; Txt(t, x + 1, y); Bar(x, y, 0, s.mr[m] * 27); } else Txt(kShape[s.ms[m]], x + 1, y + 4); } return;
        }
        Wave(now, 0, 21, false, E); if(modOn_) snprintf(t, sizeof t, "M%d>%s", M_ + 1, kBlock[sel_]); else snprintf(t, sizeof t, "%s%s", kBlock[sel_], by[sel_] ? " OFF" : ""); const int n = (int)strlen(t) * 6; Box(0, 0, n + 3, 10, false); Box(0, 0, n + 2, 9); Txt(t, 1, 1, false);
        for(int i = 0; i < 8; i++)
        {
            const int x = X(i), y = Y(i), k = sel_ * 8 + i; const float v = s.v[k]; Txt(kName[k], x + 1, y);
            if(modOn_) { const float d = s.D[M_][k] * 13; Bar(x, y, d < 0 ? 13 + d : 13, fabsf(d)); Box(x + 15, y + 9, 1, 6); }
            else if(k == SPEED || k == PITCH || k == WARP || k == CUT || k == TILT) { const float d = (v - .5f) * 26; Bar(x, y, d < 0 ? 13 + d : 13, fmaxf(1, fabsf(d))); } else Bar(x, y, 0, 27 * v);
            if(s.D[0][k] != 0 || s.D[1][k] != 0 || s.D[2][k] != 0 || s.D[3][k] != 0) { const float q = x + 2 + Cl(E.e[k]) * 26; Box(q - 1, y + 8, 3, 8, false); Box(q, y + 8, 1, 8); }
        }
    }
    void Bar(int x, int y, float a, float w) { Box(x + 1, y + 9, 29, 6); Box(x + 2, y + 10, 27, 4, false); if(w > .3f) Box(x + 2 + a, y + 10, w, 4); }
    template <class F> void Plot(F f) { float o = 0; for(int x = 0; x < 128; x++) { const float y = Cl(26 - f((float)x), 0, 51); if(x) Line(x - 1, o, x, y); o = y; } }
    static float S(float x) { return Sn(x * (1 / kTau)); }
    // un dessin par famille de reglage
    enum { FLECHE, BLOCS, TRANCHES, MELANGE, TROUS, DERIVE, BARRES, POINTS, ECLATE, ONDE, PILE, CORDE, PENTE, PLI, GROS, ECHOS, RONDS };
    void Art(int f, float v, float t)
    {
        const float vv = v * v;
        switch(f)
        {
            case FLECHE: ph_ += (v - .5f) * 10; ph_ -= floorf(ph_ / 24) * 24; for(int x = -24; x < 150; x += 24) for(int y = 8; y < 46; y++) Box(x + ph_ + abs(y - 27) * (v < .5f ? .5f : -.5f), y, 5, 1); break;
            case BLOCS: { const float w = 2 + vv * 110; float x = 2; for(int k = 0; x < 126; x += w + 3, k++) Box(x, 10 + (k & 1) * 4, fminf(w, 126 - x), 30); break; }
            case TRANCHES: { const int n = kSlices[(int)fminf(9, v * 10)]; const float w = 128.f / n; for(int k = 0; k < n; k++) { const float h = 10 + fabsf(S(k * 7.3f)) * 32; Box(k * w, 27 - h / 2, fmaxf(1, w - 1), h); } break; }
            case MELANGE: for(int k = 0; k < 16; k++) Box(k * 8, 20 + lrintf(S(k * 9.1f + floorf(t * 4) * 3.3f * v) * v * 20), 7, 14); break;
            case TROUS: for(int k = 0; k < 16; k++) if(fabsf(S(k * 12.9f + floorf(t * 6))) > v * .85f) Box(k * 8, 12, 7, 30); break;
            case DERIVE: Plot([&](float x) { return S(x * .15f + S(x * .03f + t * 3) * v * 9) * (17 - v * 6) + S(t * 2 + x * .02f) * v * 8; }); break;
            case BARRES: for(int x = 0; x < 128; x += 4) { const float a = v * 22 * (.35f + .65f * fabsf(S(x * .21f + t * 5) * S(x * .07f - t * 3))); Box(x, 27 - a, 3, a * 2 + 1); } break;
            case POINTS: { const int n = 3 + (int)(vv * 190); for(int k = 0; k < n; k++) { const float a = k * 2.39996f + t * .15f, r = sqrtf(k / (float)n) * 62; Box(64 + S(a + 1.5708f) * r, 27 + S(a) * r * .38f, 2, 2); } break; }
            case ECLATE: for(int k = 0; k < 60; k++) Box(64 + S(k * 47.3f + t * 2 * v) * 62 * vv, 8 + k * .64f + S(k * 91.7f) * 4 * vv, 2, 2); break;
            case ONDE: Plot([&](float x) { return S(x / 128 * 6.2832f * (1 + vv * 22) + t * 4) * 17; }); break;
            case PILE: { const int n = 1 + (int)lrintf(v * 6); for(int k = 0; k < n; k++) { const float w = 70 - k * 7; Box(64 - w / 2 + S(t * 2 + k) * v * 7, 42 - k * 6, w, 4); } break; }
            case CORDE: for(int j = 0; j < 6; j++) { float o = 0; for(int x = 0; x < 128; x++) { const float y = 7 + j * 8 + S(x / 128.f * 3.1416f * (1 + j)) * S(t * 20 + j) * v * 7; if(x) Line(x - 1, o, x, y); o = y; } } break;
            case PENTE: Plot([&](float x) { const float c = v < .5f ? v * 256 : (v - .5f) * 256; return (v < .5f ? x < c : x > c) ? 14.f : fmaxf(-24, 14 - fabsf(x - c) * .9f); }); break;
            case PLI: Plot([&](float x) { return S((1 + v * 10) * 1.57f * S(x * .075f + t * 2)) * 19; }); break;
            case GROS: { const int b = 1 + (int)lrintf(vv * 20); for(int x = 0; x < 128; x += b) { const float q = S(x * .09f + t * 3) * 17 + 27, m = fmaxf(2, b * .75f); for(int y = 0; y < 52; y += b) if(fabsf(y + b / 2.f - q) < m) Box(x, y, fmaxf(1, b - (b > 3)), fmaxf(1, b - (b > 3))); } break; }
            case ECHOS: { const float g = 3 + vv * 50; for(float x = 2; x < 128; x += g) { const float h = 24 * (1 - x / 145); Box(x, 27 - h, 2, h * 2); } break; }
            case RONDS: { const int n = 1 + (int)lrintf(v * 9); for(int k = 0; k < n; k++) { const float z = t * .8f, r = 4 + (k + z - floorf(z)) * 6.2f; for(float a = 0; a < 6.28f; a += .35f / sqrtf(r)) Px(64 + S(a + 1.5708f) * r, 27 + S(a) * r * .42f); } break; }
        }
    }
    void Gest(int i, uint32_t now, const Engine &E)
    {
        static const uint8_t A[NP] = {FLECHE, FLECHE, BLOCS, TRANCHES, MELANGE, TROUS, DERIVE, BARRES, BLOCS, POINTS, ECLATE, ONDE, PILE, MELANGE, DERIVE, BARRES, CORDE, PILE, CORDE, PENTE, DERIVE, PENTE, ONDE, BARRES,
                                      PLI, PLI, GROS, GROS, ONDE, TROUS, PENTE, BARRES, ECHOS, ECHOS, ONDE, RONDS, RONDS, PENTE, BARRES, RONDS};
        const float t = (now % 600000) * .001f; char n[16], q[16];
        if(i == 8) { Art(BARRES, vol, t); strcpy(n, "VOLUME"); Pct(vol, q); }
        else if(sel_ == 5) { const int m = i % 4; for(int x = 1; x < 128; x++) Line(x - 1, 26 - hist_[m][(hp_ + x) & 127], x, 26 - hist_[m][(hp_ + 1 + x) & 127]); snprintf(n, sizeof n, "M%d%s", m + 1, i < 4 ? " VITESSE" : " FORME"); if(i < 4) { Fix(.02f * powf(1500, s.mr[m]), q); strcat(q, "HZ"); } else strcpy(q, kShape[s.ms[m]]); }
        else { const int k = sel_ * 8 + i; if(modOn_) { const int d = (int)lrintf(s.D[M_][k] * 100); Art(A[k], Cl(E.e[k]), t); snprintf(n, sizeof n, "M%d>%s", M_ + 1, kName[k]); snprintf(q, sizeof q, d > 0 ? "+%d" : "%d", d); } else { Art(A[k], s.v[k], t); strcpy(n, kName[k]); Val(k, s.v[k], q); } }
        Box(0, 53, 128, 11, false); Txt(n, 2, 55); Txt(q, 126 - (int)strlen(q) * 6, 55);
    }
};
}
