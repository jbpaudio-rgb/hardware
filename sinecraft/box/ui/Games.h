// The hidden games: an easter egg of the Sinecraft (and the Polycraft). Hold + (the PAGE 2 key) and
// press a part button 1-4 (or type "games" in the terminal): a menu of little games takes the screen and plays
// that part. + and a part button again: back to the synth.
// They make no sound of their own: they play the selected part like a sequencer would, in its key (the QUANTIZER's
// key and scale, else A minor pentatonic; a note played on a keyboard sets the key) at the box's tempo (GamesCore.h).
// The panel while they run:
//   joystick       move (in the menu: up / down picks a game); its push = A
//   VOICE = A, PAGE 2 (+) = B, ENGINE = back (a game -> the menu -> the synth); + held + a part: leave
//   the volume knob   the volume, as usual (held 2 s: off)
//   knobs 1-4      the part's FILTER page, as usual (the bars at the bottom show them)
//   knob 5         the drone's level        knob 6   steer (the games that turn)
//   knob 7         the tempo                knob 8   the swing (the rhythm games)
//   part buttons   pick the part, as usual: the game follows its engine
//   Polycraft      steps 1-14 start a game from the menu; the step LEDs follow its rhythm; OCT - / + as usual
// Drawn at 400 x 240 (GamesCore.h) and shown 3 x larger in the middle of the 1280 x 720 screen.
#pragma once
#include "Canvas.h"
#include "GamesList.h"
#include <functional>
#include <memory>

namespace ui {
namespace games {

struct Games {
    box::Box& box; box::Panel& panel; Host h; Pix pix;
    std::function<void(std::string*, float*)> knobInfo;   // the 4 first controls of the page shown (names, 0-1)
    bool active = false, pending = false; int state = 0;   // state 0: the menu, 1: a game
    std::vector<std::unique_ptr<Game>> list; int sel = 0, cur = -1, savedPage = 0; int hi[32] {};
    double lastT = -1; bool egg = false; float navAcc = 0, joyRep = 0; bool rep = false;   // egg: the egg key held (in the games)
    float swing = -1;

    int fT = -1, fI = -1, fE = -1; float fV = 0, fLast = -1e9f;   // the FILTER knob 1 a game moved, and its value before
    void filtRestore() { if (fI >= 0) panel.setp(fT, fI, fV); fI = -1; fLast = -1e9f; }
    Games(box::Box& b, box::Panel& p, box::PanelHost& ph) : box(b), panel(p), h(b, ph), list(makeGames()) {
        panel.intercept = [this](const uint8_t* m, size_t n) { return onPanel(m, n); };
        // the egg + a part button, outside the games (Panel.h): that part, then the games
        panel.eggCombo = [this](int part) { if (on()) return; panel.eggHeld = false; h.ph.command("p " + std::to_string(part + 1)); open(); };
        // Polycraft: the 16 step LEDs follow the game's rhythm (its step player): the step playing white, the steps
        // that have notes dim in the part's colour; dark in the menu
        panel.stepHook = [this](int j, int* c) {
            if (!active) return false;
            c[0] = c[1] = c[2] = 0; if (state != 1) return true;
            const int len = std::clamp(box.gLen, 1, box::Box::G_STEPS), at = box.gStep.load(), t = box.selected.load();
            bool notes = false; for (int s = j; s < len; s += 16) for (int l = 0; l < box::Box::G_LANES; ++l) notes |= box.gVel[s][l] > 0;
            if (at >= 0 && at % 16 == j) c[0] = c[1] = c[2] = 110;
            else if (notes) for (int q = 0; q < 3; ++q) c[q] = box::Panel::COL[t][q] / 6;
            return true;
        };
        h.filt = [this](float n) {
            const int t = box.selected.load(), i = panel.knobId(t, 0), e = box.tr[(size_t) t].e.load(); if (i < 0 || box::Panel::isVirtual(i)) return;
            auto& E = panel.eng(t); if (i >= E.np) return;
            if (fT != t || fI != i || fE != e) { filtRestore(); fT = t; fI = i; fE = e; fV = box.tr[(size_t) t].shown[(size_t) e][(size_t) i].load(); }
            const float lo = E.D[i].mn, hi2 = E.D[i].mx, v = lo + clampf(n, 0, 1) * (hi2 - lo);
            if (std::fabs(v - fLast) > (hi2 - lo) * .004f) { panel.setp(t, i, v); fLast = v; }
        };
    }
    bool on() const { return active || pending; }
    void open() { pending = true; }
    void enter() {   // (screen thread, the panel's lock held)
        pending = false; if (active) return; active = true; state = 0; cur = -1; savedPage = panel.page; panel.page = box::Panel::FILTER; h.T = 0; h.reset();
    }
    void leave() { if (cur >= 0) stopGame(); h.reset(); active = false; panel.page = savedPage; }
    void startGame(int i) { cur = i; state = 1; list[(size_t) i]->start(h); swing = -1; }
    void stopGame() { if (cur >= 0) { hi[cur] = std::max(hi[cur], list[(size_t) cur]->score); } h.reset(); filtRestore(); state = 0; cur = -1; }
    void back() { if (state == 1) stopGame(); else leave(); }
    void act(int b) {
        if (state == 0) { if (b == 0) startGame(sel); return; }
        Game& g = *list[(size_t) cur]; if (g.over) { if (b == 0) { hi[cur] = std::max(hi[cur], g.score); g.start(h); } return; }
        g.action(h, b);
    }

    // the panel's MIDI (panel thread, its lock held): true = ours
    bool onPanel(const uint8_t* b, size_t n) {
        if (n < 3) return false; const int st = b[0] & 0xF0;
        if (!on()) return false;   // the way in is the egg + a part button (Panel.h, eggCombo)
        if (st == 0xB0) {
            const int cc = b[1], d = b[2] < 64 ? b[2] : b[2] - 128;
            if (cc >= 16 && cc <= 19) return false;   // knobs 1-4: the part's FILTER page
            if (cc == 20) { h.dVol = clampf(h.dVol + d * .02f, 0, 1); return true; }   // the drone's level (its own voice)
            if (cc == 21) { h.steer += d * .08f; return true; }
            if (cc == 22) { box::Msg m; m.k = box::BPM; m.v = std::clamp(std::round(box.bpm.load() + d), 40.f, 240.f); h.ph.send(h.part(), m); return true; }
            if (cc == 23) { if (state == 1) { const float s = clampf((swing < 0 ? h.sSwing : swing) + d * .01f, 0, .4f); swing = s; h.swing(s); } return true; }
            if (cc == 24) { if (state == 0) { navAcc += d; nav(); } return true; }
            if (cc == 25 || cc == 26) { const float v = clampf((b[2] - 64) / 63.f, -1, 1); if (cc == 25) h.jx = v; else h.jy = -v; return true; }
            return cc != 7 && cc != 27;   // the volume (the Polycraft's pot, the Sinecraft's encoder) stays the volume
        }
        if (st == 0x90 || st == 0x80) {
            const bool down = st == 0x90 && b[2] > 0; const int note = b[1];
            if (note == 18) egg = down;                  // the egg: B (below), and held + a part button = leave
            if (note >= 32 && note < 36) { if (down && egg) { egg = false; leave(); return true; } return false; }   // the part buttons
            if (note == 9) return false;                 // the volume knob held 2 s: the machine off, as usual
            if (note == 56 || note == 57) return false;  // OCT - / + (Polycraft): the keyboard's octave, as usual
            if (note >= 40 && note < 56) {               // the Polycraft's steps: in the menu, step n starts game n
                if (down && state == 0 && note - 40 < (int) list.size()) { sel = note - 40; startGame(sel); }
                return true;
            }
            if (note < 8) return note < 4 ? false : true;   // knobs 1-4 pushed: back to their default value
            if (note == 8 || note == 17) h.aHeld = down;
            if (!down) return true;
            if (note == 8 || note == 17) act(0); else if (note == 18) act(1); else if (note == 16) back();
            return true;
        }
        return true;
    }
    bool key(int c) {   // the computer's keys standing in for the panel (desktop window): e back, v / space A, b B, [ ] menu
        if (!on()) return false;
        box::Guard l(panel.mx);
        if (c == 'e') back(); else if (c == 'v' || c == ' ') act(0); else if (c == 'b') act(1);
        else if ((c == '[' || c == ']') && state == 0) { navAcc += c == ']' ? 1 : -1; nav(); }
        else return c >= '1' && c <= '4' ? false : true;
        return true;
    }
    void touch(int what, float x, float y) {
        if (what != 0) return; const float lx = (x - 40) / 3, ly = y / 3;
        if (state == 0) { const int r = menuOff() + (int) std::floor((ly - 54 + 6) / 16); if (r >= 0 && r < (int) list.size()) { if (r == sel) startGame(r); else sel = r; } return; }
        Game& g = *list[(size_t) cur]; if (g.over) { act(0); return; } g.tap(h, lx, ly);
    }

    // a picture (screen thread, the panel's lock held)
    void frame(Canvas& C, double t) {
        if (pending) enter(); if (!active) return;
        const float dt = lastT < 0 ? 0.f : (float) std::clamp(t - lastT, 0.0, .05); lastT = t; h.T += dt;
        const float dz = .2f; auto dzf = [&](float v) { return std::fabs(v) < dz ? 0.f : (v - std::copysign(dz, v)) / (1 - dz); };
        const float jx = h.jx, jy = h.jy; h.jx = dzf(jx); h.jy = dzf(jy);
        h.ix = std::fabs(h.jx) >= .5f && std::fabs(h.jx) >= std::fabs(h.jy) ? (h.jx > 0 ? 1 : -1) : 0; h.iy = std::fabs(h.jy) >= .5f && std::fabs(h.jy) > std::fabs(h.jx) ? (h.jy > 0 ? 1 : -1) : 0;
        h.tick(dt);
        if (state == 0) menu(dt); else { Game& g = *list[(size_t) cur]; g.update(h, dt); g.draw(h, pix); g.hud(h, pix); bars(); if (g.over) overlay(g); }
        h.jx = jx; h.jy = jy; h.steer = 0;
        if (h.toastT > 0) { h.toastT -= dt; if (h.toastT > .4f || ((int) (h.toastT * 10)) % 2) pix.txt(h.toastS, W / 2, state == 0 ? 44 : 62, state == 0 ? 1 : 2, WHITE, 1); }
        blit(C);
    }
    void menu(float dt) {
        joyRep -= dt; if (h.iy && joyRep <= 0) { navAcc -= h.iy; joyRep = rep ? .16f : .45f; rep = true; } if (!h.iy) { joyRep = 0; rep = false; }
        nav();
        pix.clear(0); pix.txt(panel.polycraft ? "POLYCRAFT" : "SINECRAFT", W / 2, 10, 2, WHITE, 1); pix.txt("SECRET GAMES", W / 2, 28, 1, ACC, 1); pix.rect(24, 42, W - 48, 1, rgb(38, 38, 38));
        const int off = menuOff(); if (off > 0) pix.txt("+", 18, 54, 1, DIM); if (off + MV < (int) list.size()) pix.txt("+", 18, 54 + (MV - 1) * 16, 1, DIM);
        for (int i = off; i < std::min((int) list.size(), off + MV); ++i) {
            const float y = 54.f + (i - off) * 16; const bool s = i == sel; const Game& g = *list[(size_t) i];
            if (s) pix.rect(28, y - 4, 244, 13, WHITE);
            pix.txt(g.name(), 38, y, 1, s ? 0 : WHITE); pix.txt(g.tag(), 206, y, 1, s ? 0 : DIM);
            if (!g.ambient()) pix.txt("HI " + std::to_string(hi[i]), 266, y, 1, s ? 0 : DIM, 2);
        }
        const float cx = 338, cy = 116, a = h.T * .9f, bb = h.T * .6f; float V[8][2];
        for (int i = 0; i < 8; ++i) { const float x = i & 1 ? 1.f : -1.f, y = i & 2 ? 1.f : -1.f, z = i & 4 ? 1.f : -1.f;
            const float x1 = x * std::cos(a) - z * std::sin(a), z1 = x * std::sin(a) + z * std::cos(a), y1 = y * std::cos(bb) - z1 * std::sin(bb), z2 = y * std::sin(bb) + z1 * std::cos(bb);
            V[i][0] = cx + x1 / (z2 + 4) * 110; V[i][1] = cy + y1 / (z2 + 4) * 110; }
        static const int E[12][2] = { { 0, 1 }, { 2, 3 }, { 4, 5 }, { 6, 7 }, { 0, 2 }, { 1, 3 }, { 4, 6 }, { 5, 7 }, { 0, 4 }, { 1, 5 }, { 2, 6 }, { 3, 7 } };
        for (auto& e : E) pix.line(V[e[0]][0], V[e[0]][1], V[e[1]][0], V[e[1]][1], ACC);
        bars();
    }
    static constexpr int MV = 10;
    int menuOff() const { return std::clamp(sel - 4, 0, std::max(0, (int) list.size() - MV)); }
    void nav() { while (navAcc >= 1) { navAcc -= 1; sel = (sel + 1) % (int) list.size(); } while (navAcc <= -1) { navAcc += 1; sel = (sel + (int) list.size() - 1) % (int) list.size(); } }
    void bars() {   // the 4 first controls of the part's FILTER page (knobs 1-4), then the drone's level (knob 5)
        std::string nm[5]; float v[5] {}; if (knobInfo) knobInfo(nm, v);
        nm[4] = h.dWant ? "DRONE" : "DRONE -"; v[4] = h.dVol;
        pix.rect(0, H - 17, W, 17, 0); pix.rect(0, H - 18, W, 1, rgb(38, 38, 38));
        for (int i = 0; i < 5; ++i) { const float x = 8.f + i * 78, y = H - 14.f; std::string s = nm[i]; if (s.size() > 12) s = s.substr(0, 12);
            pix.txt(s, x, y, 1, DIM); pix.rect(x, y + 7, 46, 3, rgb(38, 38, 38)); if (!nm[i].empty()) pix.rect(x, y + 7, std::max(1.f, 46 * clampf(v[i], 0, 1)), 3, i == 0 ? ACC : i == 4 ? rgb(120, 200, 255) : WHITE); }
    }
    void overlay(const Game& g) {
        pix.rect(0, 0, W, H, 0, .72f);
        if (g.won) { pix.txt(g.winTitle(), W / 2, 46, 2, ACC, 1); pix.txt("SCORE " + std::to_string(g.score), W / 2, 74, 2, WHITE, 1); pix.txt(g.winLine, W / 2, 104, 1, WHITE, 1); }
        else { pix.txt("GAME OVER", W / 2, 62, 3, ACC, 1); pix.txt("SCORE " + std::to_string(g.score), W / 2, 98, 2, WHITE, 1); }
        pix.txt("HI " + std::to_string(std::max(hi[cur], g.score)), W / 2, 124, 1, DIM, 1);
    }
    void blit(Canvas& C) {   // 3 x larger, in the middle (40 px of black on each side)
        const int ox = (C.w - W * 3) / 2, oy = (C.h - H * 3) / 2; std::fill(C.px.begin(), C.px.end(), 0u);
        for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) { const Px c = pix.px[(size_t) y * W + x];
            for (int v = 0; v < 3; ++v) { const int Y = oy + y * 3 + v; if (Y < 0 || Y >= C.h) continue; Px* row = &C.px[(size_t) Y * C.w]; for (int u = 0; u < 3; ++u) { const int X = ox + x * 3 + u; if (X >= 0 && X < C.w) row[X] = c; } } }
    }
};

} // namespace games
} // namespace ui
