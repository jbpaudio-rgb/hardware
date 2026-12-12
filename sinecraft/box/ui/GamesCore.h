// The hidden games (an easter egg): the shared part. A 400 x 240 picture (shown 3 x larger), a 5 x 5 pixel font, and
// Host: what a game may do with the synth. The games make no sound of their own: they play the selected part like a
// sequencer (notes on a synth engine, drum hits on DR8 / DFAM / SAMPLER), in its key, at the box's tempo. Rhythms go
// through the box's game step player (Box::gameRun), so they stay in time whatever the screen's frame rate.
#pragma once
#include "../Box.h"
#include "../Panel.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <functional>
#include <string>
#include <vector>

namespace ui {
namespace games {

constexpr int W = 400, H = 240;
constexpr float TAU = 6.28318531f, PI = 3.14159265f;
using Col = uint32_t;
constexpr Col ACC = 0xff5a36, DIM = 0x8d8d94, WHITE = 0xffffff;
inline float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
inline Col rgb(int r, int g, int b) { return (Col) ((std::clamp(r, 0, 255) << 16) | (std::clamp(g, 0, 255) << 8) | std::clamp(b, 0, 255)); }
inline float angDiff(float a, float b) { float d = std::fmod(a - b + PI, TAU); if (d < 0) d += TAU; return d - PI; }

// the 5 x 5 font: 5 rows of 5 bits each
inline const uint8_t* glyph(char c) {
    static const uint8_t SP[5] {}, Q[5] { 14, 17, 2, 0, 4 };
    static const uint8_t A[26][5] = { { 14, 17, 31, 17, 17 }, { 30, 17, 30, 17, 30 }, { 15, 16, 16, 16, 15 }, { 30, 17, 17, 17, 30 }, { 31, 16, 30, 16, 31 },
        { 31, 16, 30, 16, 16 }, { 15, 16, 19, 17, 15 }, { 17, 17, 31, 17, 17 }, { 31, 4, 4, 4, 31 }, { 7, 1, 1, 17, 14 }, { 17, 18, 28, 18, 17 },
        { 16, 16, 16, 16, 31 }, { 17, 27, 21, 17, 17 }, { 17, 25, 21, 19, 17 }, { 14, 17, 17, 17, 14 }, { 30, 17, 30, 16, 16 }, { 14, 17, 21, 18, 13 },
        { 30, 17, 30, 18, 17 }, { 15, 16, 14, 1, 30 }, { 31, 4, 4, 4, 4 }, { 17, 17, 17, 17, 14 }, { 17, 17, 17, 10, 4 }, { 17, 17, 21, 27, 17 },
        { 17, 10, 4, 10, 17 }, { 17, 10, 4, 4, 4 }, { 31, 2, 4, 8, 31 } };
    static const uint8_t D[10][5] = { { 14, 19, 21, 25, 14 }, { 4, 12, 4, 4, 14 }, { 30, 1, 14, 16, 31 }, { 30, 1, 6, 1, 30 }, { 18, 18, 31, 2, 2 },
        { 31, 16, 30, 1, 30 }, { 14, 16, 30, 17, 14 }, { 31, 1, 2, 4, 4 }, { 14, 17, 14, 17, 14 }, { 14, 17, 15, 1, 14 } };
    static const uint8_t DASH[5] { 0, 0, 14, 0, 0 }, DOT[5] { 0, 0, 0, 0, 4 }, COLON[5] { 0, 4, 0, 4, 0 }, EXC[5] { 4, 4, 4, 0, 4 }, SL[5] { 1, 2, 4, 8, 16 },
        GT[5] { 8, 4, 2, 4, 8 }, LT[5] { 2, 4, 8, 4, 2 }, PL[5] { 0, 4, 14, 4, 0 }, HS[5] { 10, 31, 10, 31, 10 }, PC[5] { 25, 26, 4, 11, 19 };
    if (c >= 'a' && c <= 'z') c = (char) (c - 32);
    if (c >= 'A' && c <= 'Z') return A[c - 'A'];
    if (c >= '0' && c <= '9') return D[c - '0'];
    switch (c) { case ' ': return SP; case '-': return DASH; case '.': return DOT; case ':': return COLON; case '!': return EXC; case '/': return SL;
        case '>': return GT; case '<': return LT; case '+': return PL; case '#': return HS; case '%': return PC; default: return Q; }
}

// the picture: drawing in pixels, colours 0xRRGGBB, a with alpha
struct Pix {
    std::vector<Col> px = std::vector<Col>((size_t) W * H, 0);
    static Col mix(Col d, Col c, float a) {
        if (a >= 1) return c; if (a <= 0) return d;
        auto ch = [&](int s) { const float x = (float) ((d >> s) & 255), y = (float) ((c >> s) & 255); return (Col) std::lround(x + (y - x) * a) << s; };
        return ch(16) | ch(8) | ch(0);
    }
    void clear(Col c) { std::fill(px.begin(), px.end(), c); }
    void put(int x, int y, Col c, float a = 1) { if ((unsigned) x >= (unsigned) W || (unsigned) y >= (unsigned) H) return; Col& d = px[(size_t) y * W + x]; d = mix(d, c, a); }
    void rect(float x, float y, float w, float h, Col c, float a = 1) {
        const int x0 = std::max(0, (int) std::lround(x)), y0 = std::max(0, (int) std::lround(y)), x1 = std::min(W, (int) std::lround(x + w)), y1 = std::min(H, (int) std::lround(y + h));
        for (int j = y0; j < y1; ++j) for (int i = x0; i < x1; ++i) put(i, j, c, a);
    }
    void frame(float x, float y, float w, float h, Col c, float a = 1) { rect(x, y, w, 1, c, a); rect(x, y + h - 1, w, 1, c, a); rect(x, y + 1, 1, h - 2, c, a); rect(x + w - 1, y + 1, 1, h - 2, c, a); }
    void line(float x0, float y0, float x1, float y1, Col c, float a = 1, int wd = 1) {
        const float dx = x1 - x0, dy = y1 - y0; int n = (int) std::max(std::fabs(dx), std::fabs(dy)); if (n < 1) n = 1; if (n > 3000) return;
        const bool xm = std::fabs(dx) > std::fabs(dy);
        for (int i = 0; i <= n; ++i) { const int x = (int) std::lround(x0 + dx * i / n), y = (int) std::lround(y0 + dy * i / n); put(x, y, c, a);
            if (wd > 1) { if (xm) put(x, y + 1, c, a); else put(x + 1, y, c, a); } }
    }
    void poly(const float* xs, const float* ys, int n, Col c, float a = 1) {   // filled, even-odd
        if (n < 3) return; float ymin = ys[0], ymax = ys[0]; for (int i = 1; i < n; ++i) { ymin = std::min(ymin, ys[i]); ymax = std::max(ymax, ys[i]); }
        const int ya = std::max(0, (int) std::ceil(ymin - .5f)), yb = std::min(H - 1, (int) std::floor(ymax - .5f)); float xi[64];
        for (int y = ya; y <= yb; ++y) {
            const float yc = y + .5f; int k = 0;
            for (int i = 0, j = n - 1; i < n && k < 64; j = i++) { const float y0 = ys[j], y1 = ys[i];
                if ((y0 <= yc && yc < y1) || (y1 <= yc && yc < y0)) xi[k++] = xs[j] + (yc - y0) * (xs[i] - xs[j]) / (y1 - y0); }
            std::sort(xi, xi + k);
            for (int q = 0; q + 1 < k; q += 2) { const int a0 = std::max(0, (int) std::ceil(xi[q] - .5f)), a1 = std::min(W - 1, (int) std::floor(xi[q + 1] - .5f)); for (int x = a0; x <= a1; ++x) put(x, y, c, a); }
        }
    }
    void polyline(const float* xs, const float* ys, int n, Col c, float a = 1, bool closed = false) {
        for (int i = 0; i + 1 < n; ++i) line(xs[i], ys[i], xs[i + 1], ys[i + 1], c, a); if (closed && n > 2) line(xs[n - 1], ys[n - 1], xs[0], ys[0], c, a);
    }
    void ellipseF(float cx, float cy, float rx, float ry, Col c, float a = 1, float rot = 0, float a0 = 0, float a1 = TAU) {
        float xs[40], ys[40]; int n = 0; const bool full = a1 - a0 >= TAU - 1e-3f; if (!full) { xs[n] = cx; ys[n] = cy; ++n; }
        const int seg = full ? 36 : 30; const float cr = std::cos(rot), sr = std::sin(rot);
        for (int i = 0; i <= seg - (full ? 1 : 0); ++i) { const float t = a0 + (a1 - a0) * i / seg, x = std::cos(t) * rx, y = std::sin(t) * ry; xs[n] = cx + x * cr - y * sr; ys[n] = cy + x * sr + y * cr; ++n; }
        poly(xs, ys, n, c, a);
    }
    void ellipse(float cx, float cy, float rx, float ry, Col c, float a = 1, float rot = 0) {
        float xs[49], ys[49]; const float cr = std::cos(rot), sr = std::sin(rot); const int seg = std::clamp((int) (std::max(rx, ry) * 1.5f), 12, 48);
        for (int i = 0; i <= seg; ++i) { const float t = TAU * i / seg, x = std::cos(t) * rx, y = std::sin(t) * ry; xs[i] = cx + x * cr - y * sr; ys[i] = cy + x * sr + y * cr; }
        polyline(xs, ys, seg + 1, c, a);
    }
    void glow(float cx, float cy, float r, Col c, float a) {   // a soft round light: rings fading out
        for (int k = 6; k >= 1; --k) ellipseF(cx, cy, r * k / 6, r * k / 6, c, a * .22f);
    }
    int txtW(const std::string& s, int sc = 1) const { return (int) s.size() * 6 * sc - sc; }
    void txt(const std::string& s, float x, float y, int sc = 1, Col c = WHITE, int align = 0, float a = 1) {   // align: 0 left, 1 centre, 2 right
        const int w = txtW(s, sc); int X = (int) std::lround(align == 1 ? x - w / 2.f : align == 2 ? x - w : x), Y = (int) std::lround(y);
        for (size_t i = 0; i < s.size(); ++i) { const uint8_t* g = glyph(s[i]);
            for (int r = 0; r < 5; ++r) for (int q = 0; q < 5; ++q) if (g[r] & (16 >> q)) for (int u = 0; u < sc; ++u) for (int v = 0; v < sc; ++v) put(X + ((int) i * 6 + q) * sc + u, Y + r * sc + v, c, a); }
    }
    // a sprite: rows of characters, '.' clear; pal gives each character's colour; sc = pixel size; flip = mirrored
    template <class F> void spr(const char* const* rows, int nr, float cx, float cy, F pal, int sc = 1, bool flip = false, bool centred = true, bool white = false) {
        const int w = (int) std::strlen(rows[0]); const int x0 = (int) std::lround(centred ? cx - w * sc / 2.f : cx), y0 = (int) std::lround(centred ? cy - nr * sc / 2.f : cy);
        for (int r = 0; r < nr; ++r) for (int q = 0; q < w; ++q) { const char ch = rows[r][flip ? w - 1 - q : q]; if (ch == '.') continue;
            const Col c = white && ch != 'k' ? WHITE : pal(ch); for (int u = 0; u < sc; ++u) for (int v = 0; v < sc; ++v) put(x0 + q * sc + u, y0 + r * sc + v, c); }
    }
};

// what a game may do with the synth (and its input)
struct Host {
    box::Box& box; box::PanelHost& ph;
    float T = 0;                     // seconds since the games opened
    float jx = 0, jy = 0;            // the joystick, -1..1 (y up), dead zone taken out
    int ix = 0, iy = 0;              // the same as a cross: -1, 0, 1
    float steer = 0;                 // knob 6 since the last frame
    uint32_t seed = 0x2545f491u;
    float rnd() { seed = seed * 1664525u + 1013904223u; return (float) (seed >> 8) / 16777216.f; }
    std::string toastS; float toastT = 0;
    bool aHeld = false;               // A (the joystick's push or VOICE) held down
    std::function<void(float)> filt;  // the part's FILTER page, knob 1 (its cutoff on most engines), 0-1; put back when the game ends
    // notes a little later (jingles, the ear trainer): seconds from now
    struct Later { float at; int m; float vel; int ms; }; std::vector<Later> later;
    void noteIn(float sec, int m, float vel, int ms) { later.push_back({ T + sec, m, vel, ms }); }
    void toast(const std::string& s) { toastS = s; toastT = 2; }
    Host(box::Box& b, box::PanelHost& p) : box(b), ph(p) {}

    // ---- the part, its key ----
    int part() const { return box.selected.load(); }
    bool drums() const { const int e = box.tr[(size_t) part()].e.load(); return !std::strcmp(box::Panel::family(e), "RHYTHM"); }
    bool silent() const { const int e = box.tr[(size_t) part()].e.load(); return !std::strcmp(box::Panel::family(e), "INPUT"); }
    int played = -1, seenN = -1;     // the key a keyboard note set (-1: none yet)
    int root() const { if (played >= 0) return played; return box.qScale.load() ? box.qRoot.load() : 9; }   // A by default
    uint16_t mask() const { const int sc = box.qScale.load(); return sc ? box::Box::SCALE_MASK[sc] : box::Box::SCALE_MASK[11]; }   // minor penta by default
    int keyRoot(int base) const { int d = ((root() - base) % 12 + 12) % 12; if (d > 6) d -= 12; return base + d; }
    int scale(int i, int base) const {
        int deg[12], n = 0; const uint16_t m = mask(); for (int s = 0; s < 12; ++s) if ((m >> s) & 1) deg[n++] = s; if (!n) { deg[0] = 0; n = 1; }
        i = std::max(0, i); return std::clamp(keyRoot(base) + deg[i % n] + 12 * (i / n), 0, 127);
    }
    // ---- sound: notes and drum hits on the part ----
    static constexpr int GM[11] = { 36, 38, 39, 42, 46, 45, 37, 56, 49, 41, 51 };   // kick snare clap closed-hat open-hat tom rim shaker crash low-tom ride
    static int drumOf(int m) { return m < 50 ? 0 : m < 55 ? 9 : m < 60 ? 5 : m < 65 ? 1 : m < 69 ? 6 : m < 74 ? 2 : m < 79 ? 3 : m < 84 ? 7 : 4; }
    int out(int m) const { return drums() ? GM[drumOf(m)] : m; }   // a game's note as the part plays it
    void note(int m, float vel, int ms) {
        if (silent()) return; box::Msg x; x.k = box::NOTE; x.i = out(m); x.v = clampf(vel, .05f, 1); x.ms = ms; ph.send(part(), x);
    }
    int hitNote(int k) const {   // drum k as a note: its drum on a drum engine, a note of the key on a synth
        if (drums()) return GM[std::clamp(k, 0, 10)];
        const int kr = keyRoot(45);
        switch (k) { case 0: return kr; case 9: return kr + 7; case 5: return kr + 12; case 1: return scale(5, 57); case 2: return scale(7, 57);
            case 6: return scale(9, 57); case 3: return scale(12, 57); case 4: return scale(14, 57); case 8: return keyRoot(57) + 12; case 10: return scale(10, 57); default: return scale(11, 57); }
    }
    void hit(int k, float vel, int ms = 120) { if (silent()) return; box::Msg x; x.k = box::NOTE; x.i = hitNote(k); x.v = clampf(vel, .05f, 1); x.ms = ms; ph.send(part(), x); }

    // ---- the step player (Box::gameRun): a copy of what it holds, so only changes are sent ----
    static constexpr int GS = box::Box::G_STEPS, GL = box::Box::G_LANES;
    uint8_t cN[GS][GL] {}, cV[GS][GL] {};
    int sOn = -1, sLen = -1, sGate = -1, sPart = -1; float sSwing = -1;
    void gset(int i, float v, int ms = 0) { box::Msg x; x.k = box::GAME; x.i = i; x.v = v; x.ms = ms; ph.send(part(), x); }
    void cell(int step, int lane, int n, float vel) {
        if (step < 0 || step >= GS || lane < 0 || lane >= GL) return;
        const uint8_t v = (uint8_t) std::clamp((int) std::lround(vel * 127), 0, 127), nn = (uint8_t) std::clamp(n, 0, 127);
        if (cV[step][lane] == v && (v == 0 || cN[step][lane] == nn)) return;
        cV[step][lane] = v; cN[step][lane] = nn; gset(step * GL + lane, v / 127.f, nn);
    }
    void clearCells() { for (int s = 0; s < GS; ++s) for (int l = 0; l < GL; ++l) cell(s, l, 0, 0); }
    void seq(bool on, int len = 16, int gate = 120, float swing = 0) {
        if (len != sLen) { sLen = len; gset(1001, (float) len); }
        if (gate != sGate) { sGate = gate; gset(1003, (float) gate); }
        if (swing != sSwing) { sSwing = swing; gset(1002, swing); }
        if (part() != sPart) { sPart = part(); gset(1004, (float) sPart); }
        if ((int) on != sOn) { sOn = on; gset(1000, on ? 1.f : 0.f); }
    }
    void swing(float s) { if (s != sSwing) { sSwing = s; gset(1002, s); } }
    int step() const { return box.gStep.load(); }   // the step just played, -1 when off
    float bpm() const { return box.bpm.load(); }

    // ---- the drone: a note held on the part, its tonic (silent on drum engines) ----
    bool dWant = false; int dBase = 45, dCur = -1, dPart = -1; float dVol = .5f, dVolHold = 0; bool dVolDirty = false;
    void drone(bool on, int base = 45) { dWant = on; dBase = base; }
    void droneOff() { if (dCur < 0) return; box::Msg x; x.k = box::MIDI; x.m[0] = 0x80; x.m[1] = (uint8_t) dCur; x.m[2] = 0; ph.send(dPart, x); dCur = -1; }
    void tick(float dt) {
        for (size_t i = 0; i < later.size();) { if (later[i].at <= T) { note(later[i].m, later[i].vel, later[i].ms); later.erase(later.begin() + (long) i); } else ++i; }
        if (box.inNoteN.load() != seenN) { if (seenN >= 0) { const int n = box.inNote.load(); if (n >= 0) { played = n % 12; static const char* NN[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }; toast(std::string("KEY ") + NN[played]); } } seenN = box.inNoteN.load(); }
        if (part() != sPart && sPart >= 0) { sPart = part(); gset(1004, (float) sPart); }
        dVolHold -= dt;
        const bool want = dWant && !drums() && !silent() && dVol > .01f; const int n = std::clamp(keyRoot(dBase), 0, 127);
        if (!want) { droneOff(); return; }
        if (dCur != n || dPart != part() || (dVolDirty && dVolHold <= 0)) {
            droneOff(); dVolDirty = false;
            box::Msg x; x.k = box::MIDI; x.m[0] = 0x90; x.m[1] = (uint8_t) n; x.m[2] = (uint8_t) std::clamp((int) std::lround(dVol * 127), 1, 127);
            dPart = part(); ph.send(dPart, x); dCur = n;
        }
    }
    void reset() { droneOff(); dWant = false; seq(false); clearCells(); later.clear(); }
    // an arpeggio on the step player: 8 notes of the key on the 8ths of lane l (16 steps)
    void arp(int l, int level, float vel, int base = 57) {
        static const int pat[8] = { 0, 2, 4, 2, 5, 4, 2, 1 };
        for (int i = 0; i < 8; ++i) { cell(i * 2, l, out(scale(pat[i] + level, base)), vel); cell(i * 2 + 1, l, 0, 0); }
    }
    // the moods of the ambient games: ways of playing inside the part's scale (step between notes, octave)
    static const char* moodName(int m) { static const char* N[4] = { "DAWN", "NIGHT", "DRIFT", "GLASS" }; return N[((m % 4) + 4) % 4]; }
    int mnote(int mood, int k, int base) const { static const int st[4] = { 1, 1, 3, 2 }, oc[4] = { 12, 0, 0, 12 }; const int m = ((mood % 4) + 4) % 4; return scale(k * st[m], base + oc[m]); }
    struct Watch { int key = -1, part = -1, mask = -1; bool drum = false; };   // to rewrite a game's cells when the key or the part changes
    bool changed(Watch& w) const { if (w.key == root() && w.part == part() && w.mask == mask() && w.drum == drums()) return false; w = { root(), part(), mask(), drums() }; return true; }
};

// a game
struct Game {
    virtual ~Game() = default;
    virtual const char* name() const = 0;
    virtual const char* tag() const = 0;          // 3D, 2D or GEN
    virtual void start(Host&) = 0;
    virtual void update(Host&, float dt) = 0;
    virtual void draw(Host&, Pix&) = 0;
    virtual void action(Host&, int /*0 A, 1 B*/) {}
    virtual void tap(Host& h, float, float) { action(h, 0); }
    virtual void hud(Host&, Pix& p) {   // score and lives at the top
        p.txt("SCORE " + std::to_string(score), 6, 6); if (lives > 0 || !ambient()) p.txt("LIVES " + std::to_string(std::max(0, lives)), W - 6, 6, 1, WHITE, 2);
        if (combo > 1) p.txt("X" + std::to_string(combo), W / 2, 16, 1, ACC, 1);
    }
    virtual bool ambient() const { return false; }
    virtual const char* winTitle() const { return "LEVEL CLEAR"; }
    int score = 0, lives = 0, combo = 0; bool over = false, won = false; std::string winLine;
};

} // namespace games
} // namespace ui
