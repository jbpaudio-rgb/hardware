// The block games (see GamesCore.h and Games.h): NOTE CRAFT (3D, you build the music) and WILD LANDS (generative, a
// landscape that plays as it goes by). Both are drawn as cubes in an oblique view: x across (time), z away from you,
// y up.
#pragma once
#include "GamesCore.h"
#include <array>

namespace ui {
namespace games {

namespace vox {
constexpr float S = 21, BH = 14, DX = 8, DY = 7;
enum M : uint8_t { NONE, GRASS, DIRT, STONE, WOOD, LEAF, CRYSTAL, GOLD, SAND, SNOW, ROCK, CACTUS, WATER };
struct Mat { Col t, f, s; bool strip, ring; Col glow; float alpha; const char* n; };
inline const Mat& mat(int m) {
    static const Mat T[13] = {
        { 0, 0, 0, false, false, 0, 1, "" },
        { 0x6cc24a, 0x7a5230, 0x5e3f24, true, false, 0, 1, "GRASS" }, { 0x8a5c34, 0x7a5230, 0x5e3f24, false, false, 0, 1, "DIRT" },
        { 0xb9b9c2, 0x8e8e98, 0x6c6c76, false, false, 0, 1, "STONE" }, { 0xc89058, 0x9a6a38, 0x77502a, false, true, 0, 1, "WOOD" },
        { 0x56b84a, 0x3f9236, 0x2e6e28, false, false, 0, 1, "LEAF" }, { 0xb8f8ff, 0x5fd8f0, 0x3aa8c8, false, false, 0x7ff0ff, 1, "CRYSTAL" },
        { 0xffe06a, 0xe8b020, 0xb88418, false, false, 0xffd23f, 1, "GOLD" }, { 0xecd9a0, 0xd4bd80, 0xb39e66, false, false, 0, 1, "SAND" },
        { 0xf4f6fa, 0x7a5230, 0x5e3f24, true, false, 0, 1, "SNOW" }, { 0x9a9aa4, 0x7c7c86, 0x5e5e68, false, false, 0, 1, "ROCK" },
        { 0x6cbc52, 0x3d8a3a, 0x2c6a2a, false, true, 0, 1, "CACTUS" }, { 0x4a8ae0, 0x2f6fd0, 0x2458a8, false, false, 0, .72f, "WATER" } };
    return T[std::clamp(m, 0, 12)];
}
inline uint32_t hash(int a, int b, int c) { uint32_t h = (uint32_t) (a * 374761393 + b * 668265263 + c * 2147483647); h = (h ^ (h >> 13)) * 1274126177u; return h ^ (h >> 16); }
inline void quad(Pix& p, float a, float b, float c, float d, float e, float f, float g, float i, Col col, float al) { const float xs[4] = { a, c, e, g }, ys[4] = { b, d, f, i }; p.poly(xs, ys, 4, col, al); }
inline void top(float ox, float oy, int x, int y, int z, float& cx, float& cy) { const float X = ox + x * S + z * DX, Y = oy - y * BH - z * DY; cx = X + S / 2 + DX / 2; cy = Y - BH - DY / 2; }
// one cube at x y z; ex: 1 top, 2 front, 4 right side; fl: an orange flash on its top
inline void cube(Pix& p, float ox, float oy, int x, int y, int z, int m, int ex, float fl = 0, int seed = 0) {
    const Mat& M = mat(m); const float X = std::round(ox + x * S + z * DX), Y = oy - y * BH - z * DY, a = M.alpha;
    if (ex & 2) { p.rect(X, Y - BH, S, BH, M.f, a); if (M.strip) { p.rect(X, Y - BH, S, 3, M.t, a); p.rect(X + 3, Y - BH + 3, 2, 1, M.t, a); p.rect(X + 12, Y - BH + 3, 2, 2, M.t, a); }
        if (M.ring) { p.rect(X + 5, Y - BH, 1, BH, 0, .18f); p.rect(X + 13, Y - BH, 1, BH, 0, .18f); }
        const uint32_t h = hash(x + seed, y, z); p.rect(X + 2 + h % 14, Y - BH + 4 + (h >> 4) % 5, 2, 1, 0, .16f); p.rect(X + 3 + (h >> 8) % 13, Y - BH + 6 + (h >> 12) % 4, 1, 1, 0, .16f);
        p.rect(X + 2 + (h >> 16) % 14, Y - BH + 5 + (h >> 20) % 4, 1, 1, WHITE, .08f); }
    if (ex & 4) quad(p, X + S, Y, X + S + DX, Y - DY, X + S + DX, Y - BH - DY, X + S, Y - BH, M.s, a);
    if (ex & 1) { quad(p, X, Y - BH, X + S, Y - BH, X + S + DX, Y - BH - DY, X + DX, Y - BH - DY, M.t, a);
        if (fl > 0) quad(p, X, Y - BH, X + S, Y - BH, X + S + DX, Y - BH - DY, X + DX, Y - BH - DY, ACC, std::min(1.f, fl * .8f));
        p.rect(X, Y - BH, S, 1, WHITE, .28f); }
}
inline float daylight(float ph) { return clampf(std::sin(ph * TAU) * 1.6f + .15f, 0, 1); }
struct Star { float x, y, ph; };
// the sky at a time of day ph (0 dawn, .25 noon, .5 dusk, .75 night)
inline float sky(Pix& p, float ph, const std::vector<Star>& stars, float T) {
    const float s = std::sin(ph * TAU), day = daylight(ph); p.clear(rgb((int) (4 + day * 20), (int) (4 + day * 40), (int) (10 + day * 70)));
    const float dusk = clampf(1 - std::fabs(s) * 3, 0, 1); if (dusk > 0) for (int y = 60; y < 140; y += 4) p.rect(0, (float) y, W, 4, ACC, dusk * .35f * (y - 60) / 80.f);
    if (day < .5f) for (auto& st : stars) p.put((int) st.x, (int) st.y, WHITE, (.5f - day) * 2 * (.4f + .6f * std::fabs(std::sin(T * .7f + st.ph))));
    const float a = ph * TAU, sx = W / 2 - std::cos(a) * 175, sy = 126 - s * 96;
    if (s > -.15f) { p.rect(sx - 8, sy - 8, 16, 16, rgb(255, 179, 71)); p.rect(sx - 5, sy - 5, 10, 10, ACC); }
    const float mx = W / 2 + std::cos(a) * 175, my = 126 + s * 96; if (s < .15f) { p.rect(mx - 6, my - 6, 12, 12, rgb(232, 232, 240)); p.rect(mx - 3, my - 2, 3, 3, rgb(184, 184, 196)); p.rect(mx + 2, my + 2, 2, 2, rgb(184, 184, 196)); }
    return day;
}
inline void night(Pix& p, float day) { if (day < 1) p.rect(0, 0, W, H, rgb(0, 0, 14), (1 - day) * .55f); }
inline void glow(Pix& p, float x, float y, Col c, float r, float a) { p.rect(x - r, y - r * .6f, r * 2, r * 1.2f, c, a); p.rect(x - r / 2, y - r * .3f, r, r * .6f, c, std::min(1.f, a * 1.6f)); }
inline std::vector<Star> stars(Host& h) { std::vector<Star> v; for (int i = 0; i < 60; ++i) v.push_back({ h.rnd() * W, h.rnd() * 110, h.rnd() * TAU }); return v; }
} // namespace vox

// ============================================ NOTE CRAFT ============================================
// The world is the sequence: 16 columns = 16 8ths on the box's step player, 6 rows deep. The top block of each column
// plays: STONE the melody, WOOD the bass, CRYSTAL a bell, GOLD two notes; its height is the note in the part's key.
// A puts a block under the little robot (it climbs), B digs. Ore hides under some columns (it sparkles at night): each
// one found gives something new, CRYSTAL, then an ECHO, then GOLD. Day and night open and close the part's filter.
struct NoteCraft : Game {
    const char* name() const override { return "NOTE CRAFT"; }
    const char* tag() const override { return "3D"; }
    bool ambient() const override { return true; }
    static constexpr int C = 16, Z = 6, MAXH = 7; static constexpr float OX = 8, OY = 214;
    uint8_t st[C][Z][MAXH] {}; int hg[C][Z] {}; bool ore[C][Z] {}; float fl[C][Z] {};
    std::vector<int> mats; int mi = 0, unl = 0, ores = 0, px = 3, pz = 1, col = -1, lastStep = -1; bool echo = false; float ph = .12f, mvT = 0, acc = 0, jump = 0;
    struct P { float x, y, vx, vy, t; Col c; }; std::vector<P> parts; std::vector<vox::Star> sky;
    Host::Watch w; bool dirty = true;
    int cur() const { return mats[(size_t) (mi % (int) mats.size())]; }
    void start(Host& h) override {
        using namespace vox; score = 0; lives = 0; combo = 0; over = won = false; mats = { STONE, WOOD }; mi = 0; unl = ores = 0; echo = false; px = 3; pz = 1; col = -1; lastStep = -1; ph = .12f; mvT = acc = jump = 0; parts.clear(); w = {}; dirty = true;
        sky = stars(h);
        for (int x = 0; x < C; ++x) for (int z = 0; z < Z; ++z) { const int n = 1 + (int) ((std::sin(x * .6f + z * .9f) + std::sin(x * .23f - z * .4f) + 2) * .7f); hg[x][z] = n; for (int y = 0; y < n; ++y) st[x][z][y] = y == n - 1 ? GRASS : DIRT; fl[x][z] = 0; }
        static const int mel[8] = { 2, 4, 3, 5, 2, 4, 6, 5 };
        for (int i = 0; i < 8; ++i) { const int x = i * 2; st[x][2][0] = DIRT; for (int k = 0; k < mel[i]; ++k) st[x][2][k + 1] = STONE; hg[x][2] = mel[i] + 1; }
        st[0][4][0] = GRASS; st[0][4][1] = WOOD; hg[0][4] = 2; st[8][4][0] = GRASS; st[8][4][1] = WOOD; st[8][4][2] = WOOD; hg[8][4] = 3;
        for (int x = 0; x < C; ++x) for (int z = 0; z < Z; ++z) ore[x][z] = z != 2 && !(z == 4 && x % 8 == 0) && hg[x][z] >= 2 && h.rnd() < .18f;
        h.drone(true, 45); write(h); h.seq(true, 32, 220, 0);
    }
    // the main note of a column (0: none) and a second one (gold)
    int noteOf(Host& h, int x, int z, int& extra, float& vel) const {
        using namespace vox; const int n = hg[x][z], m = st[x][z][n - 1]; extra = 0;
        switch (m) { case STONE: vel = .55f; return h.scale(n - 1, 57); case WOOD: vel = .7f; return h.scale(n - 1, 33); case CRYSTAL: vel = .45f; return h.scale(n + 6, 57);
            case GOLD: vel = .4f; extra = h.scale(n + 1, 57); return h.scale(n - 1, 57); default: return 0; }
    }
    void write(Host& h) {   // column x on step 2x, row z on lane z; gold's 2nd note on lane 6+z, the echo 3 steps later on lane 6+z
        static uint8_t N[32][12], V[32][12]; std::memset(N, 0, sizeof N); std::memset(V, 0, sizeof V);
        for (int x = 0; x < C; ++x) { int k = 0; for (int z = 0; z < Z && k < 4; ++z) { int ex; float vel; const int n = noteOf(h, x, z, ex, vel); if (!n) continue; ++k;
            N[x * 2][z] = (uint8_t) h.out(n); V[x * 2][z] = (uint8_t) (vel * 127);
            if (ex) { N[x * 2][6 + z] = (uint8_t) h.out(ex); V[x * 2][6 + z] = (uint8_t) (vel * 127); }
            if (echo) { const int s = (x * 2 + 3) % 32; N[s][6 + z] = (uint8_t) h.out(n); V[s][6 + z] = (uint8_t) (vel * 45); } } }
        for (int s = 0; s < 32; ++s) for (int l = 0; l < 12; ++l) h.cell(s, l, N[s][l], V[s][l] / 127.f);
        dirty = false;
    }
    void burst(Host& h, int x, int z, Col c, int n) { float cx, cy; vox::top(OX, OY, x, hg[x][z] - 1, z, cx, cy); for (int k = 0; k < n; ++k) parts.push_back({ cx, cy, (h.rnd() - .5f) * 70, -30 - h.rnd() * 50, .6f, c }); }
    void unlock(Host& h) {
        const int k = unl++;
        if (k == 0) { mats.push_back(vox::CRYSTAL); h.toast("CRYSTAL!"); } else if (k == 1) { echo = true; h.toast("ECHO!"); } else if (k == 2) { mats.push_back(vox::GOLD); h.toast("GOLD!"); } else h.toast("ORE +1");
        static const int J[4] = { 0, 2, 4, 7 }; for (int i = 0; i < 4; ++i) h.noteIn(i * .08f, h.scale(J[i], 69), .5f, 150); dirty = true;
    }
    void action(Host& h, int b) override {
        int& n = hg[px][pz];
        if (b == 0) { if (n >= MAXH) { h.note(h.scale(0, 81), .2f, 30); return; } st[px][pz][n++] = (uint8_t) cur(); jump = .25f; int ex; float vel; const int m = noteOf(h, px, pz, ex, vel); if (m) h.note(m, vel, 250);
            burst(h, px, pz, vox::mat(cur()).t, 5); dirty = true; }
        else { if (n <= 1) { h.note(h.scale(0, 81), .2f, 30); return; } const int m = st[px][pz][--n]; h.note(h.scale(0, 81), .25f, 30); burst(h, px, pz, vox::mat(m).f, 8);
            if (n == 1 && ore[px][pz]) { ore[px][pz] = false; ++ores; burst(h, px, pz, rgb(255, 210, 63), 16); unlock(h); } dirty = true; }
    }
    void tap(Host& h, float x, float y) override {
        int bx = -1, bz = -1; float bd = 14; for (int z = 0; z < Z; ++z) for (int c = 0; c < C; ++c) { float cx, cy; vox::top(OX, OY, c, hg[c][z] - 1, z, cx, cy); const float d = std::hypot(cx - x, cy - y); if (d < bd) { bd = d; bx = c; bz = z; } }
        if (bx < 0) return; if (bx == px && bz == pz) action(h, 0); else { px = bx; pz = bz; }
    }
    void update(Host& h, float dt) override {
        mvT -= dt; if ((h.ix || h.iy) && mvT <= 0) { px = std::clamp(px + h.ix, 0, C - 1); pz = std::clamp(pz + h.iy, 0, Z - 1); mvT = mvT < -1 ? .3f : .12f; }
        if (!h.ix && !h.iy) mvT = -2;
        acc += h.steer; const int nm = (int) mats.size(); while (acc > .5f) { acc -= .5f; mi = (mi + 1) % nm; } while (acc < -.5f) { acc += .5f; mi = (mi + nm - 1) % nm; }
        ph = std::fmod(ph + dt * .016f, 1.f);
        const int s = h.step(); if (s >= 0 && s != lastStep) { lastStep = s; if (s % 2 == 0) { col = s / 2; for (int z = 0; z < Z; ++z) if (h.cV[s][z]) fl[col][z] = 1; } }
        for (auto& r : fl) for (auto& f : r) f = std::max(0.f, f - dt * 3);
        for (auto& q : parts) { q.x += q.vx * dt; q.y += q.vy * dt; q.vy += 160 * dt; q.t -= dt; } parts.erase(std::remove_if(parts.begin(), parts.end(), [](const P& q) { return q.t <= 0; }), parts.end());
        jump = std::max(0.f, jump - dt);
        if (h.filt) h.filt(.08f + .8f * vox::daylight(ph));
        if (h.changed(w)) dirty = true; if (dirty) write(h);
    }
    void bot(Host& h, Pix& p, float cx, float cy) {
        const float j = std::sin(jump / .25f * PI) * 5, y = std::round(cy - j), x = std::round(cx);
        p.rect(x - 4, std::round(cy) - 1, 8, 2, 0, .3f);
        p.rect(x - 3, y - 4, 2, 4, rgb(58, 58, 68)); p.rect(x + 1, y - 4, 2, 4, rgb(58, 58, 68));
        p.rect(x - 4, y - 10, 8, 6, rgb(216, 216, 222)); p.rect(x - 1, y - 8, 2, 2, ACC);
        p.rect(x - 4, y - 17, 8, 7, rgb(240, 240, 244)); p.rect(x - 3, y - 15, 6, 3, rgb(22, 22, 28)); p.rect(x - 2, y - 14, 4, 1, ACC);
        p.rect(x, y - 20, 1, 3, rgb(136, 136, 136)); p.rect(x - 1, y - 21, 2, 2, ((int) (h.T * 2)) % 2 ? ACC : rgb(255, 179, 159));
        const auto& M = vox::mat(cur()); p.rect(x + 4, y - 9, 5, 5, M.f); p.rect(x + 4, y - 10, 5, 2, M.t);
    }
    void draw(Host& h, Pix& p) override {
        using namespace vox; const float day = vox::sky(p, ph, sky, h.T); const bool nt = day < .45f;
        for (int z = Z - 1; z >= 0; --z) for (int x = 0; x < C; ++x) { const int n = hg[x][z];
            for (int y = 0; y < n; ++y) { const int ex = (y == n - 1 ? 1 : 0) | (z == 0 || hg[x][z - 1] <= y ? 2 : 0) | (x == C - 1 || hg[x + 1][z] <= y ? 4 : 0); if (ex) cube(p, OX, OY, x, y, z, st[x][z][y], ex, y == n - 1 ? fl[x][z] : 0); }
            if (x == px && z == pz) { float cx, cy; top(OX, OY, x, n - 1, z, cx, cy); bot(h, p, cx, cy); } }
        vox::night(p, day);
        for (int z = Z - 1; z >= 0; --z) for (int x = 0; x < C; ++x) { const int n = hg[x][z]; float cx, cy; top(OX, OY, x, n - 1, z, cx, cy); const auto& M = mat(st[x][z][n - 1]);
            if (M.glow && day < .8f) glow(p, cx, cy - 4, M.glow, 7, (.8f - day) * .35f);
            if (nt && ore[x][z] && std::sin(h.T * 3 + x * 1.7f + z) > .6f) p.rect(cx - 1 + (x * 7 + z) % 6 - 3, cy - 1, 2, 2, rgb(255, 210, 63)); }
        if (col >= 0) { const float x = OX + col * S + S / 2; p.rect(x - 3, OY + 3, 7, 2, ACC); p.rect(x - 1, OY + 1, 3, 2, ACC); }
        for (auto& q : parts) p.rect(std::round(q.x), std::round(q.y), 2, 2, q.c, q.t / .6f);
    }
    void hud(Host&, Pix& p) override {
        p.txt("NOTE CRAFT", 6, 6); const auto& M = vox::mat(cur()); p.rect(W / 2 - 28, 6, 7, 6, M.f); p.rect(W / 2 - 28, 5, 7, 2, M.t); p.txt(M.n, W / 2 - 17, 6);
        const bool d = std::sin(ph * TAU) > 0; p.txt(d ? "DAY" : "NIGHT", W - 6, 6, 1, d ? WHITE : DIM, 2); if (ores) p.txt("ORE " + std::to_string(ores), W - 6, 16, 1, rgb(255, 210, 63), 2);
    }
};

// ============================================ WILD LANDS ============================================
// A landscape scrolls past at the box's tempo (one column per 8th) and each column that reaches the orange line plays
// what grows on it: trees a middle voice, cacti short notes, crystals bells, flowers little high notes, and the land's
// height the bass. The biome changes by itself (MEADOW, FOREST, DESERT, SNOW), each with its mood; day follows night.
// A: plant a tree, B: next biome; joystick up / down: brightness (the part's filter), left / right: growth.
struct WildLands : Game {
    const char* name() const override { return "WILD LANDS"; }
    const char* tag() const override { return "GEN"; }
    bool ambient() const override { return true; }
    static constexpr int C = 16, Z = 6, PH = 6, MH = 11; static constexpr float OX = 12, OY = 216;
    struct Biome { const char* n; uint8_t top, sub; int mood; float tree, flower, cactus, cr, base, amp; int sea; };
    static const Biome& biome(int i) {
        using namespace vox; static const Biome B[4] = { { "MEADOW", GRASS, DIRT, 0, .1f, .22f, 0, .01f, 1.6f, 1.1f, 1 }, { "FOREST", GRASS, DIRT, 2, .38f, .06f, 0, .02f, 2, 1.5f, 1 },
            { "DESERT", SAND, SAND, 3, 0, 0, .13f, .05f, 1.4f, .9f, 0 }, { "SNOW", SNOW, DIRT, 1, .14f, 0, 0, .07f, 2.6f, 2, 0 } };
        return B[((i % 4) + 4) % 4];
    }
    enum Deco : uint8_t { D_NONE, D_WATER, D_TREE, D_CACTUS, D_CRYSTAL, D_FLOWER };
    struct Col { uint8_t st[Z][MH] {}; uint8_t h[Z] {}; uint8_t deco[Z] {}; int bi = 0; };
    std::vector<Col> vis, snd; int gn = 0, bi = 0, biT = 48, lastStep = -1, adv = 0; bool plant = false; float seedF = 0, ph = .1f, growth = 1, bright = 1, visT = 0, fl[Z] {};
    struct Cloud { float x, y; int n; }; std::vector<Cloud> clouds; std::vector<vox::Star> sky;
    Col gen(Host& h) {
        using namespace vox; const int n = gn++; Col c; c.bi = bi;
        if (--biT <= 0) { biT = 40 + (int) (h.rnd() * 24); bi = (bi + 1) % 4; h.toast(biome(bi).n); }
        const Biome& B = biome(c.bi); const int pz = plant ? (int) (h.rnd() * Z) % Z : -1; plant = false;
        for (int z = 0; z < Z; ++z) {
            const float v = std::sin(n * .21f + z * .5f + seedF) * .6f + std::sin(n * .07f + z * .23f + seedF * 2) + std::sin(n * .43f - z * .9f) * .35f;
            int hh = std::clamp((int) std::lround(B.base + B.amp * v), 0, 6); int k = 0; for (int y = 0; y < hh; ++y) c.st[z][k++] = y == hh - 1 ? B.top : (y == 0 ? ROCK : B.sub);
            const float r = (hash(n, z, 7) % 1000) / 1000.f, r2 = (hash(n, z, 9) % 1000) / 1000.f; uint8_t d = D_NONE;
            if (hh < B.sea) { while (k < B.sea) c.st[z][k++] = WATER; d = D_WATER; }
            else if (z == pz || (r < B.tree * growth && hh <= 4)) { const int th = 2 + (int) (r2 * 2); for (int i = 0; i < th; ++i) c.st[z][k++] = WOOD; c.st[z][k++] = LEAF; if (r2 > .5f) c.st[z][k++] = LEAF; d = D_TREE; }
            else if (r < (B.cactus + B.tree) * growth) { const int ch = 1 + (int) (r2 * 3); for (int i = 0; i < ch; ++i) c.st[z][k++] = CACTUS; d = D_CACTUS; }
            else if (r > 1 - B.cr) { c.st[z][k++] = CRYSTAL; d = D_CRYSTAL; }
            else if (r2 < B.flower) d = D_FLOWER;
            c.h[z] = (uint8_t) k; c.deco[z] = d;
        }
        return c;
    }
    void start(Host& h) override {
        score = 0; lives = 0; combo = 0; over = won = false; gn = 0; bi = 0; biT = 48; lastStep = -1; adv = 0; plant = false; seedF = h.rnd() * 100; ph = .1f; growth = 1; bright = 1; visT = h.T;
        for (auto& f : fl) f = 0; sky = vox::stars(h); clouds.clear(); for (int i = 0; i < 5; ++i) clouds.push_back({ i * 90 + h.rnd() * 40, 20 + h.rnd() * 50, 3 + (int) (h.rnd() * 4) });
        vis.clear(); for (int i = 0; i <= C; ++i) vis.push_back(gen(h)); snd = vis;
        h.drone(true, 36); h.clearCells(); h.seq(true, 16, 100, 0);   // the step player plays nothing here: it is the clock
    }
    void advance(Host& h) {
        snd.push_back(gen(h)); if ((int) snd.size() > C + 2) snd.erase(snd.begin()); vis.push_back(snd.back()); if ((int) vis.size() > C + 1) vis.erase(vis.begin()); visT = h.T;
        for (auto& f : fl) f = 0;
        const int i = adv++; const int at = (int) vis.size() - 1 - (C - PH); if (at < 0) return; const Col& p = vis[(size_t) at]; const int M = biome(p.bi).mood;
        if (i % 4 == 0) { int a = 0; for (int z = 0; z < Z; ++z) a += p.h[z]; h.note(h.mnote(M, (int) std::lround((float) a / Z), 33), .35f, 2400); }
        int k = 0; for (int z = 0; z < Z && k < 3; ++z) { const int hh = p.h[z];
            switch (p.deco[z]) { case D_TREE: h.note(h.mnote(M, hh - 1 + z, 45), .5f, 450); break; case D_CACTUS: h.note(h.mnote(M, hh + z, 57), .5f, 100); break;
                case D_CRYSTAL: h.note(h.mnote(M, hh + 4 + z, 69), .4f, 2000); break; case D_FLOWER: if (i % 2) continue; h.note(h.mnote(M, z + hh, 69), .3f, 100); break; default: continue; }
            fl[z] = 1; ++k; }
    }
    void action(Host& h, int b) override { if (b == 1) { bi = (bi + 1) % 4; biT = 48; h.toast(biome(bi).n); } else { plant = true; h.note(h.scale(4, 57), .4f, 200); } }
    void update(Host& h, float dt) override {
        bright = clampf(bright + h.jy * .6f * dt, .1f, 1); growth = clampf(growth + (h.jx * .8f * dt) + h.steer * .1f, 0, 2.5f);
        ph = std::fmod(ph + dt * .014f, 1.f);
        const int s = h.step(); if (s >= 0 && s != lastStep) { lastStep = s; if (s % 2 == 0) advance(h); }
        for (auto& f : fl) f = std::max(0.f, f - dt * 2.5f);
        for (auto& c : clouds) { c.x -= dt * 6; if (c.x < -60) c.x = W + 20; }
        if (h.filt) h.filt((.08f + .8f * vox::daylight(ph)) * bright);
    }
    void draw(Host& h, Pix& p) override {
        using namespace vox; const float day = vox::sky(p, ph, sky, h.T), dur = 60.f / std::max(40.f, h.bpm()) / 2, fr = clampf((h.T - visT) / dur, 0, 1), ox = OX - fr * S;
        for (auto& c : clouds) for (int k = 0; k < c.n; ++k) p.rect(c.x + k * 9, c.y + (k % 2) * 3, 12, 6, WHITE, .25f + day * .35f);
        const int NV = (int) vis.size(); auto hgt = [&](int x, int z) { return x >= 0 && x < NV ? (int) vis[(size_t) x].h[z] : 0; };
        auto see = [](int m) { return m == WATER || m == LEAF; };
        for (int z = Z - 1; z >= 0; --z) for (int x = 0; x < NV; ++x) { const Col& c = vis[(size_t) x]; const int n = c.h[z];
            for (int y = 0; y < n; ++y) { const int m = c.st[z][y];
                const bool fr2 = z == 0 || hgt(x, z - 1) <= y || (see(vis[(size_t) x].st[z - 1][y]) && !see(m)), rt = x == NV - 1 || hgt(x + 1, z) <= y || (see(vis[(size_t) x + 1].st[z][y]) && !see(m));
                const int ex = (y == n - 1 ? 1 : 0) | (fr2 ? 2 : 0) | (rt ? 4 : 0); if (ex) cube(p, ox, OY, x, y, z, m, ex, (x == PH && y == n - 1) ? fl[z] : 0, c.bi * 31); }
            if (c.deco[z] == D_FLOWER) { float cx, cy; top(ox, OY, x, n - 1, z, cx, cy); const uint32_t k = hash(x + gn, z, 3); static const ::ui::games::Col FC[4] = { 0xff5a7a, 0xffd23f, 0xffffff, 0xb48cff };
                p.rect(cx - 3 + k % 5, cy - 2, 2, 2, FC[k % 4]); p.rect(cx - 3 + k % 5, cy, 2, 1, 0x2e6e28); } }
        vox::night(p, day);
        for (int z = Z - 1; z >= 0; --z) for (int x = 0; x < NV; ++x) { const Col& c = vis[(size_t) x]; if (!c.h[z]) continue; const auto& M = mat(c.st[z][c.h[z] - 1]);
            if (M.glow && day < .8f) { float cx, cy; top(ox, OY, x, c.h[z] - 1, z, cx, cy); glow(p, cx, cy - 4, M.glow, 7, (.8f - day) * .4f); } }
        const float lx = OX + PH * S + S / 2; p.rect(lx - 1, 40, 2, OY - 40, ACC, .18f); p.rect(lx - 3, OY + 3, 7, 2, ACC); p.rect(lx - 1, OY + 1, 3, 2, ACC);
    }
    void hud(Host&, Pix& p) override { p.txt("WILD LANDS", 6, 6); p.txt(biome(bi).n, W / 2, 6, 1, DIM, 1); p.txt(std::string("MOOD ") + Host::moodName(biome(bi).mood), W - 6, 6, 1, WHITE, 2); }
};

} // namespace games
} // namespace ui
