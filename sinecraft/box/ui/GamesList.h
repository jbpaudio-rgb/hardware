// The hidden games themselves (see GamesCore.h and Games.h): WAVE TUNNEL (3D), PIXEL JUMP and MONKEY JAM (2D),
// BEAT BUGS (generative drums). Each plays the selected part: its notes in the part's key, its rhythms on the box's
// game step player, at the box's tempo.
#pragma once
#include "GamesCore.h"
#include <memory>

namespace ui {
namespace games {

// ============================================ WAVE TUNNEL ============================================
// A tunnel shaped like a waveform; steer round it (joystick or knob 6), dodge the red plates, catch the diamonds
// (each plays a note, higher with the combo). A: laser (3 charges), B: shield. An arpeggio runs on the step player.
struct WaveTunnel : Game {
    const char* name() const override { return "WAVE TUNNEL"; }
    const char* tag() const override { return "3D"; }
    static constexpr float R = 3, ZP = 4, ZF = 40, SP = 2, FOC = 128, CY = H / 2 - 12;
    struct Obj { int k; float z, th, w, rot; bool done, got; };
    struct Deb { float th, r, z, vth, vr, vz, life; };
    std::vector<Obj> objs; std::vector<Deb> deb;
    float a = 0, speed = 6, dist = 0, next = 8, phase = 0, flash = 0, bump = 0, inv = 0, recharge = 0, beam = 0, beamZ = 0, shield = 0, shCd = 0;
    int level = 0, charges = 3, aKey = -1, aLevel = -1, aPart = -1, aMask = -1; bool aDrum = false;
    static const char* waveName(int i) { static const char* N[4] = { "SINE", "TRI", "SAW", "SQUARE" }; return N[i & 3]; }
    static float wf(int i, float x) {
        if (i == 0) return std::sin(x); if (i == 1) return 2 / PI * std::asin(std::sin(x));
        if (i == 2) { float p = std::fmod(x / TAU, 1.f); if (p < 0) p += 1; return p * 2 - 1; } return std::sin(x) >= 0 ? 1.f : -1.f;
    }
    void start(Host& h) override {
        objs.clear(); deb.clear(); a = 0; speed = 6; dist = 0; score = 0; lives = 3; next = 8; phase = 0; over = won = false; flash = bump = inv = 0;
        level = 0; combo = 0; charges = 3; recharge = beam = beamZ = shield = shCd = 0; aKey = -1;
        h.drone(true, 45); h.toast("WAVE: SINE"); arp(h); h.seq(true, 16, 110, 0);
    }
    void arp(Host& h) {   // the arpeggio, 8ths, in the key
        static const int pat[8] = { 0, 2, 4, 2, 5, 4, 2, 1 };
        for (int i = 0; i < 8; ++i) { h.cell(i * 2, 0, h.out(h.scale(pat[i] + level, 57)), .42f); h.cell(i * 2 + 1, 0, 0, 0); }
        aKey = h.root(); aLevel = level; aPart = h.part(); aMask = h.mask(); aDrum = h.drums();
    }
    void end(Host& h) { over = true; h.drone(false); h.seq(false); }
    void pt(float th, float r, float z, float& x, float& y) const { const float ph = th - a + PI / 2; x = W / 2 + r * std::cos(ph) / z * FOC; y = CY + r * std::sin(ph) / z * FOC; }
    void spawn(Host& h) {
        const float th = a + (h.rnd() * 2 - 1) * PI;
        if (h.rnd() < .62f) { const float w = .7f + h.rnd() * .9f + std::min(.8f, dist * .002f); objs.push_back({ 0, ZF, th, w, 0, false, false });
            if (dist > 150 && h.rnd() < .35f) objs.push_back({ 0, ZF, th + PI, w * .8f, 0, false, false }); }
        else objs.push_back({ 1, ZF, th, 0, 0, false, false });
    }
    void action(Host& h, int b) override {
        if (over) return;
        if (b == 1) { if (shCd <= 0) { shield = 1.2f; shCd = 5; h.note(h.scale(4, 69), .5f, 200); } return; }
        if (charges < 1) return; --charges; beam = .15f;
        Obj* tg = nullptr; for (auto& o : objs) if (o.k == 0 && !o.done && !o.got && o.z > ZP && std::fabs(angDiff(o.th, a)) < o.w / 2 + .1f && (!tg || o.z < tg->z)) tg = &o;
        beamZ = tg ? tg->z : ZF;
        if (tg) { tg->got = true; score += 15; bump = 1; h.note(h.scale(7 + (int) (h.rnd() * 5), 45), .7f, 200);
            for (int i = 0; i < 14; ++i) deb.push_back({ tg->th + (h.rnd() - .5f) * tg->w, R * (.62f + h.rnd() * .36f), tg->z, (h.rnd() - .5f) * 2, (h.rnd() - .5f) * 3, (h.rnd() * 2 - 1) * 4, .6f }); }
    }
    void update(Host& h, float dt) override {
        if (over) return;
        a -= h.steer * 1.2f + h.jx * 3.4f * dt;
        speed = std::min(22.f, 6 + dist * .012f); const float dz = speed * dt; dist += dz; phase += dt * 2;
        const int lv = std::min(3, (int) (dist / 220));
        if (lv != level) { level = lv; h.toast(std::string("WAVE: ") + waveName(lv)); h.note(h.keyRoot(81), .6f, 300); }
        shield -= dt; shCd -= dt; beam -= dt; if (charges < 3) { recharge += dt; if (recharge >= 1.6f) { recharge = 0; ++charges; } }
        for (auto& d : deb) { d.th += d.vth * dt; d.r += d.vr * dt; d.z += (d.vz - speed) * dt; d.life -= dt; }
        deb.erase(std::remove_if(deb.begin(), deb.end(), [](const Deb& d) { return d.life <= 0 || d.z <= 1.2f; }), deb.end());
        next -= dz; while (next <= 0) { spawn(h); next += std::max(1.6f, 3.2f - dist * .002f); }
        for (auto& o : objs) {
            const float pz = o.z; o.z -= dz; if (o.k == 1) o.rot += dt * 4;
            if (!o.done && pz >= ZP && o.z < ZP) { o.done = true; const float d = angDiff(o.th, a);
                if (o.k == 0) {
                    if (std::fabs(d) < o.w / 2 + .13f && shield > 0) { o.got = true; score += 15; bump = 1; h.hit(1, .6f); }
                    else if (std::fabs(d) < o.w / 2 + .13f && inv <= 0) { --lives; combo = 0; flash = 1; inv = .8f; h.note(h.keyRoot(33), .9f, 300); if (lives <= 0) end(h); }
                } else if (std::fabs(d) < .38f) { o.got = true; ++combo; score += 10 * combo; bump = 1; h.note(h.scale(std::min(14, combo + 4), 57), .8f, 250); }
                else combo = 0; }
        }
        objs.erase(std::remove_if(objs.begin(), objs.end(), [](const Obj& o) { return o.z <= .8f || o.got; }), objs.end());
        flash = std::max(0.f, flash - dt * 2.5f); inv -= dt; bump = std::max(0.f, bump - dt * 1.5f);
        if (h.root() != aKey || level != aLevel || h.part() != aPart || h.mask() != aMask || h.drums() != aDrum) arp(h);
    }
    void draw(Host& h, Pix& p) override {
        (void) h; p.clear(0);
        float x0, y0, x1, y1;
        for (int i = 0; i < 12; ++i) { const float th = i / 12.f * TAU; pt(th, R, 1.2f, x0, y0); pt(th, R, ZF, x1, y1); p.line(x0, y0, x1, y1, WHITE, .13f); }
        const float off = std::fmod(dist, SP);
        for (int k = (int) std::ceil(ZF / SP); k >= 0; --k) {
            const float z = k * SP - off + 1.2f; if (z < 1.2f || z > ZF) continue; const float al = std::max(0.f, 1 - z / ZF);
            float xs[41], ys[41];
            for (int i = 0; i <= 40; ++i) { const float th = i / 40.f * TAU, r = R * (1 + .13f * wf(level, th * 3 + phase + z * .5f)); pt(th, r, z, xs[i], ys[i]); }
            p.polyline(xs, ys, 41, WHITE, al * .85f);
        }
        std::vector<const Obj*> v; for (auto& o : objs) v.push_back(&o); std::sort(v.begin(), v.end(), [](const Obj* A, const Obj* B) { return A->z > B->z; });
        for (const Obj* o : v) {
            const float al = std::max(.12f, 1 - o->z / ZF);
            if (o->k == 0) { float xs[18], ys[18]; const int n = 8;
                for (int i = 0; i <= n; ++i) pt(o->th - o->w / 2 + o->w * i / n, R * .98f, o->z, xs[i], ys[i]);
                for (int i = n; i >= 0; --i) pt(o->th - o->w / 2 + o->w * i / n, R * .62f, o->z, xs[n + 1 + (n - i)], ys[n + 1 + (n - i)]);
                p.poly(xs, ys, 18, ACC, al * .85f); p.polyline(xs, ys, 18, rgb(255, 190, 170), al, true); }
            else { float cx, cy; pt(o->th, 2.5f, o->z, cx, cy); const float s = std::max(1.5f, .35f / o->z * FOC), c = std::cos(o->rot), sn = std::sin(o->rot);
                const float lx[4] = { 0, s * .7f, 0, -s * .7f }, ly[4] = { -s, 0, s, 0 }; float xs[4], ys[4];
                for (int i = 0; i < 4; ++i) { xs[i] = cx + lx[i] * c - ly[i] * sn; ys[i] = cy + lx[i] * sn + ly[i] * c; }
                p.poly(xs, ys, 4, WHITE, al * .3f); p.polyline(xs, ys, 4, WHITE, al, true); }
        }
        float sx, sy; pt(a, 2.5f, ZP, sx, sy);
        if (beam > 0) { float bx, by; pt(a, 2.5f, beamZ, bx, by); p.line(sx, sy - 8, bx, by, ACC, beam / .15f, 2); p.line(sx, sy - 8, bx, by, WHITE); }
        for (auto& d : deb) { float qx, qy; pt(d.th, d.r, d.z, qx, qy); p.rect(qx - 1, qy - 1, 2, 2, rgb(255, 120 + (int) (d.life * 200), 90), d.life / .6f); }
        if (shield > 0) p.ellipse(sx, sy - 2, 16, 16, WHITE, .4f + .4f * std::sin(h.T * 30));
        if (!(inv > 0 && ((int) (inv * 20) % 2))) { const float xs[4] = { sx, sx + 11, sx, sx - 11 }, ys[4] = { sy - 9, sy + 4, sy + 1, sy + 4 }; p.poly(xs, ys, 4, 0); p.polyline(xs, ys, 4, WHITE, 1, true); }
        if (flash > 0) p.rect(0, 0, W, H, ACC, flash * .35f);
        p.txt(std::string("WAVE ") + waveName(level), W / 2, 6, 1, DIM, 1);
        for (int i = 0; i < 3; ++i) p.rect(6 + i * 8, 16, 6, 5, i < charges ? ACC : rgb(42, 42, 42));
    }
};

// ============================================ PIXEL JUMP ============================================
// A platform game in real pixel art. Each jump plays a note (higher up, higher note), each note picked up plays one too.
// The B, E and A blocks, hit from below, add layers to the music on the step player: BASS, ECHO, ACCENTS.
struct PixelJump : Game {
    const char* name() const override { return "PIXEL JUMP"; }
    const char* tag() const override { return "2D"; }
    static constexpr int TS = 16, C = 112, RW = 14;
    std::vector<std::string> m; struct Ent { float x, y, vx, t; bool alive; }; std::vector<Ent> ents; float flagX = 107 * TS;
    struct Shot { float x, y, vx, life; }; std::vector<Shot> shots; struct Pop { float x, y; std::string s; float t; }; std::vector<Pop> pops;
    float px = 0, py = 0, vx = 0, vy = 0, camX = 0, flash = 0, inv = 0, anim = 0, shotCd = 0, safeX = 0, safeY = 0, jumpBuf = 0, coyote = 0, enc = 0;
    int face = 1, coins = 0; bool ground = false, lBass = false, lEcho = false, lAcc = false; int aKey = -1, aPart = -1, aMask = -1; bool aDrum = false;
    static Col pal(char c) { switch (c) { case 'a': return ACC; case 'w': return WHITE; case 'k': return 0; default: return DIM; } }
    void build() {
        m.assign(RW, std::string(C, '.')); ents.clear();
        const int gaps[] = { 18, 19, 34, 35, 36, 58, 59, 77, 78, 79, 95, 96 }; auto isGap = [&](int x) { for (int g : gaps) if (g == x) return true; return false; };
        for (int x = 0; x < C; ++x) if (!isGap(x)) { m[12][x] = '#'; m[13][x] = '#'; }
        const int pl[][3] = { { 10, 9, 4 }, { 22, 9, 3 }, { 27, 6, 3 }, { 40, 9, 5 }, { 47, 6, 3 }, { 62, 9, 4 }, { 68, 6, 3 }, { 82, 9, 3 }, { 88, 6, 4 }, { 100, 9, 3 } };
        for (auto& q : pl) for (int i = 0; i < q[2]; ++i) { m[q[1]][q[0] + i] = '#'; if (m[q[1] - 1][q[0] + i] == '.') m[q[1] - 1][q[0] + i] = 'o'; }
        const int col[][2] = { { 30, 2 }, { 52, 3 }, { 72, 2 }, { 91, 3 } }; for (auto& q : col) for (int i = 0; i < q[1]; ++i) m[11 - i][q[0]] = '#';
        for (int g : gaps) m[9][g] = 'o';
        m[8][6] = 'B'; m[8][55] = 'E'; m[8][85] = 'A';
        for (int x : { 16, 25, 38, 50, 65, 75, 93, 103 }) ents.push_back({ (float) x * TS, 11.f * TS + 6, -30, 0, true });
    }
    void start(Host& h) override {
        build(); px = 2 * TS; py = 10 * TS; vx = vy = 0; face = 1; ground = false; camX = 0; score = 0; lives = 3; combo = 0; over = won = false; flash = inv = 0; anim = 0; shotCd = 0;
        coins = 0; lBass = lEcho = lAcc = false; shots.clear(); pops.clear(); safeX = px; safeY = py; jumpBuf = coyote = 0; enc = 0; aKey = -1;
        h.drone(true, 45); music(h); h.seq(true, 16, 140, .06f);
    }
    void music(Host& h) {   // the arpeggio, and the layers the blocks added
        static const int pat[8] = { 0, 2, 4, 2, 5, 4, 2, 1 };
        for (int s = 0; s < 16; ++s) {
            const bool e8 = s % 2 == 0; const int n = h.scale(pat[(s / 2) % 8], 57);
            h.cell(s, 0, h.out(n), e8 ? (lAcc && s % 4 == 0 ? .75f : .38f) : 0);
            h.cell(s, 1, h.out(h.keyRoot(33)), lBass && s % 4 == 0 ? .8f : 0);
            h.cell(s, 2, h.out(h.scale(pat[((s - 1) / 2 + 8) % 8], 69)), lEcho && s % 2 == 1 ? .25f : 0);
        }
        aKey = h.root(); aPart = h.part(); aMask = h.mask(); aDrum = h.drums();
    }
    char tile(int tx, int ty) const { if (tx < 0 || tx >= C) return '#'; if (ty < 0 || ty >= RW) return '.'; return m[ty][tx]; }
    static bool solid(char c) { return c == '#' || c == 'B' || c == 'E' || c == 'A' || c == 'u'; }
    template <class F> void hits(float x, float y, float w, float hh, F f) {
        for (int ty = (int) std::floor(y / TS); ty <= (int) std::floor((y + hh - 1) / TS); ++ty) for (int tx = (int) std::floor(x / TS); tx <= (int) std::floor((x + w - 1) / TS); ++tx) if (solid(tile(tx, ty))) f(tx, ty);
    }
    bool anyHit(float x, float y, float w, float hh) { bool a = false; hits(x, y, w, hh, [&](int, int) { a = true; }); return a; }
    void pop(float x, float y, const std::string& s) { pops.push_back({ x, y, s, .8f }); }
    void tryJump(Host& h) {
        if (jumpBuf > 0 && (ground || coyote > 0)) { jumpBuf = 0; coyote = 0; vy = -350; ground = false; const int row = (int) ((py + 14) / TS); h.note(h.scale(std::max(0, 13 - row) + 2, 57), .6f, 150); }
    }
    void action(Host& h, int b) override {
        if (over) return;
        if (b == 1) { if (shotCd > 0) return; shotCd = .3f; shots.push_back({ px + 3 + face * 6, py + 6, face * 240.f, .9f }); h.note(h.scale(9, 69), .4f, 60); return; }
        jumpBuf = .15f; tryJump(h);
    }
    void hurt(Host& h) { if (inv > 0 || over) return; --lives; inv = 1.2f; flash = 1; combo = 0; vy = -200; h.note(h.keyRoot(33), .8f, 200); if (lives <= 0) { over = true; h.drone(false); h.seq(false); } }
    void bump(Host& h, int tx, int ty) {
        const char c = tile(tx, ty); if (c != 'B' && c != 'E' && c != 'A') return; m[ty][tx] = 'u'; score += 50;
        if (c == 'B') { lBass = true; h.toast("+ BASS"); } if (c == 'E') { lEcho = true; h.toast("+ ECHO"); } if (c == 'A') { lAcc = true; h.toast("+ ACCENTS"); }
        pop(tx * TS + 8.f, ty * TS - 4.f, c == 'B' ? "BASS" : c == 'E' ? "ECHO" : "ACCENTS");
        for (int i = 0; i < 3; ++i) h.note(h.scale(3 + i * 2, 57), .5f, 120);
        music(h);
    }
    void update(Host& h, float dt) override {
        if (over) return;
        enc = clampf(enc + h.steer * 6, -1, 1); enc *= std::pow(.02f, dt);
        const float ixf = clampf(h.jx + enc, -1, 1);
        vx += (ixf * 100 - vx) * std::min(1.f, dt * (ground ? 12 : 5)); if (std::fabs(ixf) > .1f) face = ixf > 0 ? 1 : -1;
        if (h.jy > .6f) jumpBuf = std::max(jumpBuf, .05f);
        vy = std::min(500.f, vy + 900 * dt);
        px += vx * dt; hits(px, py, 10, 14, [&](int tx, int) { if (vx > 0) px = tx * TS - 10.f; else if (vx < 0) px = (tx + 1.f) * TS; vx = 0; }); px = std::max(0.f, px);
        py += vy * dt; const bool was = ground; ground = false;
        hits(px, py, 10, 14, [&](int tx, int ty) { if (vy > 0) { py = ty * TS - 14.f; vy = 0; ground = true; } else if (vy < 0) { py = (ty + 1.f) * TS; vy = 0; bump(h, tx, ty); } });
        if (!ground && vy >= 0 && anyHit(px, py + 1, 10, 14)) { ground = true; vy = 0; }
        if (ground) coyote = .1f; else coyote -= dt;
        jumpBuf -= dt; tryJump(h);
        if (ground) { if (!was) combo = 0; if (solid(tile((int) ((px + 5) / TS), (int) ((py + 15) / TS)))) { safeX = px; safeY = py; } }
        if (py > H) { --lives; flash = 1; if (lives <= 0) { over = true; h.drone(false); h.seq(false); return; } px = safeX; py = safeY; vx = vy = 0; inv = 1; }
        for (int ty = (int) (py / TS); ty <= (int) ((py + 13) / TS); ++ty) for (int tx = (int) (px / TS); tx <= (int) ((px + 9) / TS); ++tx)
            if (tile(tx, ty) == 'o') { m[ty][tx] = '.'; ++coins; score += 10; h.note(h.scale(coins % 10, 69), .55f, 150); }
        shotCd -= dt; inv -= dt; flash = std::max(0.f, flash - dt * 2.5f); anim += std::fabs(vx) * dt;
        for (auto& e : ents) {
            if (!e.alive || std::fabs(e.x - px) > 320) continue; e.t += dt;
            const float nx = e.x + e.vx * dt, ahead = e.vx > 0 ? nx + 12 : nx; const int tx = (int) std::floor(ahead / TS);
            if (solid(tile(tx, (int) ((e.y + 5) / TS))) || !solid(tile(tx, (int) ((e.y + 11) / TS)))) e.vx = -e.vx; else e.x = nx;
            if (px < e.x + 12 && px + 10 > e.x && py < e.y + 10 && py + 14 > e.y) {
                if (vy > 0 && py + 14 - e.y < 8) { e.alive = false; vy = -220; ++combo; score += 20 * combo; h.note(h.keyRoot(36), .9f, 250); pop(e.x + 6, e.y, "+" + std::to_string(20 * combo)); }
                else hurt(h); }
        }
        for (auto& s : shots) { s.x += s.vx * dt; s.life -= dt; if (solid(tile((int) std::floor(s.x / TS), (int) std::floor(s.y / TS)))) s.life = 0;
            for (auto& e : ents) if (e.alive && s.life > 0 && s.x > e.x && s.x < e.x + 12 && s.y > e.y - 2 && s.y < e.y + 10) { e.alive = false; s.life = 0; score += 20; h.note(h.keyRoot(40), .8f, 200); pop(e.x + 6, e.y, "+20"); } }
        shots.erase(std::remove_if(shots.begin(), shots.end(), [](const Shot& s) { return s.life <= 0; }), shots.end());
        for (auto& q : pops) { q.t -= dt; q.y -= 20 * dt; } pops.erase(std::remove_if(pops.begin(), pops.end(), [](const Pop& q) { return q.t <= 0; }), pops.end());
        if (px > flagX) { over = won = true; score += lives * 100; winLine = std::string("LAYERS ") + std::to_string((int) lBass + lEcho + lAcc) + "/3"; h.drone(false); h.seq(false);
            for (int i = 0; i < 7; ++i) h.note(h.scale(i, 57), .5f, 120); return; }
        camX += (clampf(px - 170, 0, (float) (C * TS - W)) - camX) * std::min(1.f, dt * 8);
        if (h.root() != aKey || h.part() != aPart || h.mask() != aMask || h.drums() != aDrum) music(h);
    }
    void draw(Host& h, Pix& p) override {
        static const char* P1[] = { "...aaaa...", "..aaaaaa..", "..wwwwww..", "..wwkwwk..", "..wwwwww..", "...wwww...", ".dddddddd.", "wddddddddw", "wddddddddw", ".dddddddd.", "..dd..dd..", "..dd..dd..", "..ww..ww..", ".www..www." };
        static const char* P2[] = { "...aaaa...", "..aaaaaa..", "..wwwwww..", "..wwkwwk..", "..wwwwww..", "...wwww...", ".dddddddd.", "wddddddddw", "wddddddddw", ".dddddddd.", ".dd....dd.", ".dd....dd.", ".ww....ww.", "www....www" };
        static const char* E1[] = { "....aaaa....", "..aaaaaaaa..", ".aaaaaaaaaa.", "aawwaaaawwaa", "aawkaaaawkaa", "aaaaaaaaaaaa", "aakakakakaaa", ".aaaaaaaaaa.", ".aa......aa.", "aa........aa" };
        static const char* E2[] = { "....aaaa....", "..aaaaaaaa..", ".aaaaaaaaaa.", "aawwaaaawwaa", "aawkaaaawkaa", "aaaaaaaaaaaa", "aakakakakaaa", ".aaaaaaaaaa.", "..aa....aa..", "..aa....aa.." };
        static const char* NOTE[] = { "...ww.", "...w.w", "...w.w", "...w..", "...w..", ".www..", "wwww..", ".ww..." };
        const int cx = (int) std::lround(camX); p.clear(0);
        for (int i = 0; i < 46; ++i) { const int sx = ((i * 97 - (int) (cx * .12f)) % W + W) % W, sy = (i * 53) % 130; p.put(sx, sy, rgb(58, 58, 62)); }
        const float par[2] = { .25f, .5f }, base[2] = { 128, 158 }, amp[2] = { 16, 12 }; const Col hc[2] = { rgb(19, 19, 21), rgb(30, 14, 10) };
        for (int l = 0; l < 2; ++l) for (int x = 0; x < W; ++x) { const float wx = x + cx * par[l]; const int y = (int) std::lround(base[l] + amp[l] * std::sin(wx * .021f) + amp[l] * .5f * std::sin(wx * .057f)); p.rect((float) x, (float) y, 1, (float) (H - y), hc[l]); }
        const int t0 = cx / TS, t1 = t0 + W / TS + 1;
        for (int ty = 0; ty < RW; ++ty) for (int tx = t0; tx <= t1; ++tx) {
            const char c = tile(tx, ty); const float x = (float) (tx * TS - cx), y = (float) (ty * TS);
            if (c == '#' && tx < C) { p.rect(x, y, TS, TS, rgb(27, 27, 30)); p.rect(x, y + 8, TS, 1, rgb(46, 46, 51)); p.rect(x + (ty % 2 ? 4 : 12), y, 1, 8, rgb(46, 46, 51)); p.rect(x + (ty % 2 ? 12 : 4), y + 8, 1, 8, rgb(46, 46, 51));
                if (!solid(tile(tx, ty - 1))) p.rect(x, y, TS, 2, WHITE); }
            else if (c == 'B' || c == 'E' || c == 'A') { p.rect(x, y, TS, TS, rgb(42, 15, 8)); p.frame(x, y, TS, TS, ACC); p.txt(std::string(1, c), x + 5, y + 5 + std::lround(std::sin(h.T * 6)), 1, ACC); }
            else if (c == 'u') { p.rect(x, y, TS, TS, rgb(38, 38, 41)); p.rect(x + 3, y + 3, TS - 6, TS - 6, rgb(58, 58, 62)); }
            else if (c == 'o') p.spr(NOTE, 8, x + 5, y + 4 + std::lround(std::sin(h.T * 5 + tx) * 1.5f), pal, 1, false, false);
        }
        const float fx = flagX - cx; if (fx > -30 && fx < W + 10) { p.rect(fx, 48, 2, 144, WHITE); for (int i = 0; i < 14; ++i) p.rect(fx + 2, 50.f + i, (float) (20 - (int) (std::abs(i - 7) * 2.6f)), 1, ACC); p.txt("END", fx - 8, 40); }
        for (auto& e : ents) if (e.alive) { const float x = std::round(e.x - cx); if (x > -16 && x < W) p.spr(((int) (e.t * 6)) % 2 ? E2 : E1, 10, x, std::round(e.y), pal, 1, e.vx > 0, false); }
        for (auto& s : shots) { const float x = std::round(s.x - cx); p.rect(x - 3, s.y - 1, 6, 3, ACC); p.rect(x - 1, s.y, 2, 1, WHITE); }
        if (!(inv > 0 && ((int) (inv * 16)) % 2)) p.spr(ground ? (((int) (anim / 10)) % 2 && std::fabs(vx) > 5 ? P2 : P1) : P2, 14, std::round(px - cx), std::round(py), pal, 1, face < 0, false);
        for (auto& q : pops) p.txt(q.s, q.x - cx, q.y, 1, WHITE, 1);
        if (flash > 0) p.rect(0, 0, W, H, ACC, flash * .35f);
        p.txt("NOTES " + std::to_string(coins), W / 2, 6, 1, DIM, 1);
        p.txt("B", 6, 16, 1, lBass ? ACC : rgb(68, 68, 68)); p.txt("E", 16, 16, 1, lEcho ? ACC : rgb(68, 68, 68)); p.txt("A", 26, 16, 1, lAcc ? ACC : rgb(68, 68, 68));
    }
};

// ============================================ BEAT BUGS ============================================
// A round garden where each ring is a species and a drum: beetles KICK, crickets SNARE, hoppers CLAP, ants CLOSED HAT,
// bees OPEN HAT, snails TOM, ladybugs RIM, fireflies SHAKER. A ray of sun goes round once a bar; every bug it touches
// plays (on a synth engine, a note of the key: the beetles are the bass). The bugs move by themselves, the groove
// mutates with an energy that rises and falls; a bird sometimes passes (breakdown) and the style changes every 32 bars.
// You are the frog: the joystick moves it round and across the rings, A eats the bug aimed at, B feeds a new one.
struct BeatBugs : Game {
    const char* name() const override { return "BEAT BUGS"; }
    const char* tag() const override { return "GEN"; }
    bool ambient() const override { return true; }
    static constexpr float CX = 200, CYG = 126, EX = 185, EY = 92;
    struct Style { const char* n; float sw; int p[8][2]; };
    static const Style* styles() {
        static const Style S[4] = { { "HOUSE", 0, { { 4, 0 }, { 0, 0 }, { 2, 4 }, { 8, 1 }, { 4, 2 }, { 2, 7 }, { 3, 3 }, { 12, 0 } } },
            { "BREAK", .18f, { { 3, 0 }, { 2, 4 }, { 1, 12 }, { 6, 0 }, { 2, 6 }, { 3, 5 }, { 5, 2 }, { 7, 1 } } },
            { "TECHNO", 0, { { 4, 0 }, { 0, 0 }, { 1, 12 }, { 16, 0 }, { 4, 2 }, { 5, 3 }, { 7, 1 }, { 9, 0 } } },
            { "DUB", .1f, { { 2, 0 }, { 2, 4 }, { 0, 0 }, { 5, 2 }, { 3, 6 }, { 3, 10 }, { 4, 3 }, { 6, 0 } } } }; return S; }
    static const char* spec(int d) { static const char* N[8] = { "BEETLE", "CRICKET", "HOPPER", "ANTS", "BEE", "SNAIL", "LADYBUG", "FIREFLY" }; return N[d]; }
    static const char* drum(int d) { static const char* N[8] = { "KICK", "SNARE", "CLAP", "CHAT", "OHAT", "TOM", "RIM", "SHAKE" }; return N[d]; }
    static Col bcol(int d) { static const Col C8[8] = { ACC, rgb(143, 209, 106), rgb(214, 232, 106), rgb(232, 232, 232), rgb(255, 210, 63), rgb(201, 138, 85), rgb(255, 59, 47), rgb(255, 242, 122) }; return C8[d]; }
    static Col bpal(char c) {
        switch (c) { case 'a': return ACC; case 'k': return 0; case 'g': return rgb(143, 209, 106); case 'y': return rgb(214, 232, 106); case 'w': return rgb(232, 232, 232);
            case 'b': return rgb(255, 210, 63); case 'n': return rgb(176, 122, 74); case 's': return rgb(239, 224, 192); case 'r': return rgb(255, 59, 47); case 'f': return rgb(255, 242, 122);
            case 'G': return rgb(63, 207, 106); case 'o': return rgb(29, 90, 42); case 'h': return rgb(138, 247, 162); case 'L': return rgb(196, 242, 180); case 'p': return rgb(255, 122, 168);
            case 'd': return rgb(42, 154, 74); case 'q': return rgb(232, 232, 232); default: return WHITE; } }
    static void euclid(int k, int rot, bool* out) { bool a[16]; for (int i = 0; i < 16; ++i) a[i] = k > 0 && (int) std::floor(i * k / 16.0) != (int) std::floor((i - 1) * k / 16.0); for (int i = 0; i < 16; ++i) out[i] = a[((i - rot) % 16 + 16) % 16]; }
    bool cells[8][16] {}; int base[8] {}; float bias[8] {}, fl[8][16] {}, hatch[8][16] {}; struct Mv { int from = -1; float t = 1; } mv[8][16];
    int style = 0, bar = 0, brk = 0, eaten = 0, fed = 0, half = -1, lastStep = -1, wKey = -1, wPart = -1, wMask = -1; bool wDrum = false;
    float swing = 0, energy = .5f, eOff = 0, fr = 7, fc = 0, tongue = 0, feedCd = 0, sweep = 0, kp = 0, birdT = -1; int tgR = 7, tgC = 0;
    struct P2 { float x, y, vx, vy, t; Col c; }; std::vector<P2> parts; struct Rip { float x, y, t; Col c; int s; }; std::vector<Rip> rips;
    struct Pop { float x, y; std::string s; float t; }; std::vector<Pop> pops;
    struct Deco { float k, a, ph; bool leaf; Col c; }; std::vector<Deco> deco; struct Tuft { float x, y, ph; Col c; }; std::vector<Tuft> tufts; struct Pol { float x, y, vx, vy, ph; }; std::vector<Pol> pollen;
    void setStyle(int i) {
        style = ((i % 4) + 4) % 4; const Style& S = styles()[style]; swing = S.sw;
        for (int d = 0; d < 8; ++d) { base[d] = S.p[d][0]; bias[d] = 0; euclid(S.p[d][0], S.p[d][1], cells[d]); }
    }
    void start(Host& h) override {
        score = 0; lives = 0; combo = 0; over = won = false; bar = 0; brk = 0; eaten = fed = 0; half = -1; lastStep = -1; eOff = 0; fr = 7; fc = 0; tongue = feedCd = 0; sweep = 0; kp = 0; birdT = -1;
        parts.clear(); rips.clear(); pops.clear(); for (auto& r : fl) std::fill(r, r + 16, 0.f); for (auto& r : hatch) std::fill(r, r + 16, 0.f); for (auto& r : mv) for (auto& x : r) x = Mv();
        setStyle(0);
        deco.clear(); const Col FC[5] = { ACC, rgb(255, 210, 63), rgb(244, 244, 244), rgb(255, 122, 168), rgb(154, 208, 255) };
        for (int i = 0; i < 30; ++i) deco.push_back({ ((float) (int) (h.rnd() * 7) + .5f + 1.6f) / 8.6f, h.rnd() * TAU, h.rnd() * TAU, h.rnd() < .45f, FC[(int) (h.rnd() * 5) % 5] });
        tufts.clear(); while (tufts.size() < 70) { const float x = h.rnd() * W, y = 14 + h.rnd() * (H - 32), u = (x - CX) / EX, v = (y - CYG) / EY; if (u * u + v * v > 1.08f) tufts.push_back({ x, y, h.rnd() * TAU, h.rnd() < .5f ? rgb(47, 106, 36) : rgb(63, 138, 46) }); }
        pollen.clear(); for (int i = 0; i < 24; ++i) pollen.push_back({ h.rnd() * W, h.rnd() * H, (h.rnd() - .5f) * 8, -3 - h.rnd() * 5, h.rnd() * TAU });
        h.drone(false); writeHalf(h, 0); writeHalf(h, 1); h.seq(true, 32, 120, swing);
    }
    void writeHalf(Host& h, int hf) {   // the bar as it will play, into steps hf*16..hf*16+15 of the step player
        const bool fill = bar % 8 == 7;
        for (int s = 0; s < 16; ++s) for (int d = 0; d < 8; ++d) {
            bool on = cells[d][s]; if (brk > 0 && (d == 0 || d == 5)) on = false;
            if (fill && s >= 12 && (d == 1 || d == 5) && ((s * 7 + d * 3 + bar) % 5) < 3) on = true;
            h.cell(hf * 16 + s, d, h.hitNote(d), on ? (s % 4 == 0 ? 1.f : .75f) * (d == 7 ? .7f : 1.f) : 0);
        }
        wKey = h.root(); wPart = h.part(); wMask = h.mask(); wDrum = h.drums();
    }
    static void idx(const bool* row, bool v, int* out, int& n) { n = 0; for (int i = 0; i < 16; ++i) if (row[i] == v) out[n++] = i; }
    void moveBug(int d, int i, int j) { cells[d][i] = false; cells[d][j] = true; mv[d][j] = { i, 0 }; }
    void mutate(Host& h) {
        for (int d = 0; d < 8; ++d) {
            bool* row = cells[d]; const bool anchor = d == 0 || (d == 1 && base[1] > 0) || (d == 2 && base[1] == 0); bias[d] *= .95f;
            const int target = (int) std::lround(clampf(base[d] * (.3f + energy * 1.4f) + bias[d], 0, 16)); int hs[16], em[16], nh, ne; idx(row, true, hs, nh); idx(row, false, em, ne);
            const float mvp[8] = { .05f, .03f, .4f, .5f, .6f, .15f, .5f, 0 };
            if (nh && h.rnd() < mvp[d] * (anchor ? .3f : 1)) { const int i = hs[(int) (h.rnd() * nh) % nh]; int j;
                if (d == 4) j = ne ? em[(int) (h.rnd() * ne) % ne] : i; else if (d == 3 || d == 5) j = (i + 1) % 16; else if (d == 2) j = (i + (h.rnd() < .5f ? 2 : 14)) % 16; else j = (i + (h.rnd() < .5f ? 1 : 15)) % 16;
                if (j != i && !row[j]) moveBug(d, i, j); }
            if (d == 7) { idx(row, true, hs, nh); idx(row, false, em, ne);
                if (nh && h.rnd() < .5f) row[hs[(int) (h.rnd() * nh) % nh]] = false;
                if (h.rnd() < .6f && nh <= target && ne) { const int i = em[(int) (h.rnd() * ne) % ne]; row[i] = true; hatch[d][i] = 1; } continue; }
            if (anchor || h.rnd() > .35f + energy * .3f) continue;
            idx(row, true, hs, nh); idx(row, false, em, ne);
            if (nh < target && ne) { const int i = em[(int) (h.rnd() * ne) % ne]; row[i] = true; hatch[d][i] = 1; }
            else if (nh > target) row[hs[(int) (h.rnd() * nh) % nh]] = false;
        }
    }
    void nextBar(Host& h) {
        ++bar;
        if (bar % 32 == 0) { setStyle(style + 1); h.toast(std::string("STYLE: ") + styles()[style].n); h.swing(swing); }
        mutate(h);
        if (brk > 0) { if (--brk == 0) { h.toast("DROP"); birdT = -1; } }
        else if ((energy < .22f && h.rnd() < .4f) || bar % 24 == 16) { brk = 2; birdT = 0; h.toast("BIRD! HIDE!");
            for (int k = 0; k < 2; ++k) { const int d = 2 + (int) (h.rnd() * 6) % 6; int hs[16], nh; idx(cells[d], true, hs, nh); if (nh) cells[d][hs[(int) (h.rnd() * nh) % nh]] = false; } }
    }
    void cellXY(float ri, float cf, float lift, float& x, float& y) const { const float k = (ri + 1.6f) / 8.6f, a = -PI / 2 + cf / 16 * TAU; x = CX + std::cos(a) * EX * k; y = CYG + std::sin(a) * EY * k - lift; }
    void action(Host& h, int b) override {
        const int ri = (int) std::lround(fr), c = ((int) std::lround(fc)) % 16, d = 7 - ri; float x, y; cellXY((float) ri, (float) c, 0, x, y);
        if (b == 1) { if (feedCd > 0) return; feedCd = .35f;
            if (!cells[d][c]) { cells[d][c] = true; hatch[d][c] = 1; bias[d] = std::min(4.f, bias[d] + .7f); ++fed; h.hit(d, .7f); pops.push_back({ x, y - 8, std::string("+") + spec(d), .8f }); rewrite(h); }
            return; }
        tongue = .22f; tgR = ri; tgC = c;
        if (cells[d][c]) { cells[d][c] = false; bias[d] = std::max(-4.f, bias[d] - .7f); ++eaten;
            const int st = h.step(); const bool on = st >= 0 && st % 16 == c; const int pts = on ? 20 : 10; score += pts; pops.push_back({ x, y - 8, on ? "ON BEAT +20" : "+10", .8f });
            h.note(h.scale(10, 69), .5f, 60); rewrite(h); }
    }
    void rewrite(Host& h) { writeHalf(h, 0); writeHalf(h, 1); }
    void tap(Host& h, float x, float y) override {
        const float u = (x - CX) / EX, v = (y - CYG) / EY; const int ri = (int) std::lround(std::hypot(u, v) * 8.6f - 1.6f); if (ri < 0 || ri > 7) return;
        const int c = (((int) std::lround((std::atan2(v, u) + PI / 2) / TAU * 16)) % 16 + 16) % 16;
        if (ri == (int) std::lround(fr) && c == ((int) std::lround(fc)) % 16) action(h, 0); else { fr = (float) ri; fc = (float) c; }
    }
    void update(Host& h, float dt) override {
        fc = std::fmod(fc + h.steer * 4 + h.jx * 7 * dt + 16, 16.f); fr = clampf(fr + h.jy * 6 * dt, 0, 7);
        energy = clampf(.5f + .35f * std::sin(bar / 32.f * TAU) + eOff, 0, 1);
        const int st = h.step();
        if (st >= 0) {
            const int hf = st / 16; if (half < 0) half = hf;
            if (hf != half) { half = hf; nextBar(h); writeHalf(h, 1 - hf); }
            if (st != lastStep) { lastStep = st; const int s = st % 16;
                for (int d = 0; d < 8; ++d) if (h.cV[st][d]) { fl[d][s] = 1; if (d == 0) kp = 1; float x, y; cellXY((float) (7 - d), (float) s, 0, x, y);
                    rips.push_back({ x, y, 0, bcol(d), 7 - d >= 3 ? 2 : 1 }); for (int k = 0; k < 3; ++k) parts.push_back({ x, y - 4, (h.rnd() - .5f) * 40, -20 - h.rnd() * 30, .6f, bcol(d) }); } }
            const float d = std::fmod((st % 16) - sweep + 24, 16.f) - 8; sweep = std::fmod(sweep + d * std::min(1.f, dt * 18) + 16, 16.f);
        }
        if (h.root() != wKey || h.part() != wPart || h.mask() != wMask || h.drums() != wDrum) rewrite(h);
        for (int r = 0; r < 8; ++r) for (int c = 0; c < 16; ++c) { fl[r][c] = std::max(0.f, fl[r][c] - dt * 5); hatch[r][c] = std::max(0.f, hatch[r][c] - dt * .8f); if (mv[r][c].from >= 0) { mv[r][c].t += dt * 3; if (mv[r][c].t >= 1) mv[r][c].from = -1; } }
        if (birdT >= 0) birdT = std::min(1.f, birdT + dt / (2 * 16 * 60 / std::max(20.f, h.bpm()) / 4));
        tongue -= dt; feedCd -= dt; kp = std::max(0.f, kp - dt * 4);
        for (auto& q : pops) { q.t -= dt; q.y -= 14 * dt; } pops.erase(std::remove_if(pops.begin(), pops.end(), [](const Pop& q) { return q.t <= 0; }), pops.end());
        for (auto& q : parts) { q.x += q.vx * dt; q.y += q.vy * dt; q.vy += 80 * dt; q.t -= dt; } parts.erase(std::remove_if(parts.begin(), parts.end(), [](const P2& q) { return q.t <= 0; }), parts.end());
        for (auto& r : rips) r.t += dt; rips.erase(std::remove_if(rips.begin(), rips.end(), [](const Rip& r) { return r.t >= .5f; }), rips.end());
        for (auto& q : pollen) { q.x += (q.vx + std::sin(h.T + q.ph) * 3) * dt; q.y += q.vy * dt; if (q.y < 0) { q.y = H; q.x = h.rnd() * W; } if (q.x < 0) q.x += W; if (q.x > W) q.x -= W; }
    }
    void draw(Host& h, Pix& p) override {
        static const char* SP[8][7] = {
            { "..aaaaa..", ".aakakaa.", "aaaaaaaaa", "aaaakaaaa", "aaaakaaaa", ".aaakaaa.", "a.a...a.a" }, { "g.....g", ".g...g.", "..ggg..", ".ggggg.", "ggggggg", "g.g.g.g", 0 },
            { "y......y", ".yyyyyy.", "yyyyyyyy", ".y.yy.y.", "y......y", 0, 0 }, { "w...w", ".www.", "wwwww", "w.w.w", 0, 0, 0 }, { ".ww.ww.", ".bkbkb.", "bkbkbkb", ".bkbkb.", "..b.b..", 0, 0 },
            { "..nnn..", ".nnsnn.", ".nsnnn.", "sssssss", "s......", 0, 0 }, { ".kkk.", "rrkrr", "rkrkr", "rrkrr", ".r.r.", 0, 0 }, { "f", 0, 0, 0, 0, 0, 0 } };
        static const int SN[8] = { 7, 6, 5, 4, 5, 5, 5, 1 };
        static const char* FROG[] = { "..ooo.....ooo..", ".owwko...okwwo.", ".owkko...okkwo.", "..oooGGGGGooo..", ".oGGhhGGGhhGGo.", "oGdGGGGGGGGGdGo", "oGGpppppppppGGo", ".oGGGGdGGGGGGo.", "oGoGLLLLLLLGoGo", "oGGoLLLLLLLoGGo", ".ooo.ooooo.ooo." };
        static const char* FROGB[] = { "..ooo.....ooo..", ".oGGGo...oGGGo.", ".ooooo...ooooo.", "..oooGGGGGooo..", ".oGGhhGGGhhGGo.", "oGdGGGGGGGGGdGo", "oGGpppppppppGGo", ".oGGGGdGGGGGGo.", "oGoGLLLLLLLGoGo", "oGGoLLLLLLLoGGo", ".ooo.ooooo.ooo." };
        static const char* FROGO[] = { "..ooo.....ooo..", ".owwko...okwwo.", ".owkko...okkwo.", "..oooGGGGGooo..", ".oGGhhGGGhhGGo.", "oGdGGGGGGGGGdGo", "oGGokkkkkkkoGGo", ".oGGGGdGGGGGGo.", "oGoGLLLLLLLGoGo", "oGGoLLLLLLLoGGo", ".ooo.ooooo.ooo." };
        static const char* BIRD1[] = { "q.........q", ".qq.....qq.", "..qqq.qqq..", "....qqq....", ".....q....." }, *BIRD2[] = { "...........", "qq.......qq", ".qqqqqqqqq.", "....qqq....", ".....q....." };
        p.clear(rgb(7, 10, 6));
        for (auto& t : tufts) { const float sw = std::sin(h.T * 1.6f + t.ph) * 1.5f; p.line(t.x, t.y, t.x - 2 + sw, t.y - 5, t.c); p.line(t.x, t.y, t.x + sw, t.y - 7, t.c); p.line(t.x, t.y, t.x + 2 + sw, t.y - 4, t.c); }
        for (int i = 8; i >= 0; --i) { const float k = (i + 1.1f) / 8.6f; p.ellipseF(CX, CYG, EX * k, EY * k, i == 8 ? rgb(28, 22, 14) : (i % 2 ? rgb(19, 32, 14) : rgb(15, 25, 11))); }
        for (int i = 0; i < 56; ++i) { const float a = i / 56.f * TAU, k = 9.15f / 8.6f; p.rect(std::round(CX + std::cos(a) * EX * k) - 2, std::round(CYG + std::sin(a) * EY * k) - 1, i % 2 ? 4 : 3, 2, i % 3 ? rgb(58, 55, 44) : rgb(74, 70, 58)); }
        if (kp > 0) p.ellipseF(CX, CYG, EX * 9 / 8.6f, EY * 9 / 8.6f, rgb(255, 120, 60), kp * .07f);
        const float sa = -PI / 2 + sweep / 16 * TAU;
        for (int k = 3; k >= 1; --k) p.ellipseF(CX, CYG, EX * 1.04f * k / 3, EY * 1.04f * k / 3, rgb(255, 224, 110), .12f, 0, sa - .3f, sa + .3f);
        p.line(CX, CYG, CX + std::cos(sa) * EX * 1.04f, CYG + std::sin(sa) * EY * 1.04f, rgb(255, 236, 150), .75f);
        for (auto& d : deco) { const float x = std::round(CX + std::cos(d.a) * EX * d.k), y = std::round(CYG + std::sin(d.a) * EY * d.k), sw = std::round(std::sin(h.T * 1.3f + d.ph));
            if (d.leaf) { p.rect(x - 3, y, 7, 2, rgb(35, 74, 24)); p.rect(x - 2, y - 1, 5, 1, rgb(35, 74, 24)); p.rect(x - 2, y, 5, 1, rgb(58, 122, 40)); }
            else { p.rect(x, y, 1, 3, rgb(47, 106, 36)); p.put((int) (x - 1 + sw), (int) y - 2, d.c); p.put((int) (x + 1 + sw), (int) y - 2, d.c); p.put((int) (x + sw), (int) y - 3, d.c); p.put((int) (x + sw), (int) y - 1, d.c); p.put((int) (x + sw), (int) y - 2, rgb(255, 210, 63)); } }
        const float pu = 1 + kp * .22f;
        for (int i = 0; i < 12; ++i) { const float a = i / 12.f * TAU + h.T * .15f; p.ellipseF(CX + std::cos(a) * 9 * pu, CYG + std::sin(a) * 6 * pu, 4 * pu, 2 * pu, i % 2 ? rgb(255, 210, 63) : rgb(240, 169, 42), 1, a); }
        p.ellipseF(CX, CYG, 6 * pu, 4.2f * pu, rgb(90, 58, 26)); for (int i = 0; i < 7; ++i) { const float a = i / 7.f * TAU; p.put((int) std::lround(CX + std::cos(a) * 3), (int) std::lround(CYG + std::sin(a) * 2), rgb(58, 36, 16)); }
        for (auto& r : rips) { const float k = r.t / .5f; p.ellipse(r.x, r.y, (3 + k * 12) * r.s / 1.4f, (1.5f + k * 5) * r.s / 1.4f, r.c, 1 - k); }
        struct It { float y; int kind, d, c; float x, lift; }; std::vector<It> items;
        for (int d = 0; d < 8; ++d) for (int c = 0; c < 16; ++c) { if (!cells[d][c]) continue; const Mv& m = mv[d][c]; float cf = (float) c, lift = 0;
            if (m.from >= 0) { const float df = std::fmod((float) (c - m.from) + 24, 16.f) - 8; cf = m.from + df * m.t; lift = (d == 1 || d == 2) ? std::sin(m.t * PI) * 8 : (d == 4 ? std::sin(m.t * PI) * 14 : 0); }
            float x, y; cellXY((float) (7 - d), cf, 0, x, y); items.push_back({ y, 0, d, c, x, lift }); }
        const int ri = (int) std::lround(fr), cc = ((int) std::lround(fc)) % 16; float tx, ty; cellXY((float) ri, (float) cc, 0, tx, ty);
        const float fk = (fr + 2.6f) / 8.6f, fa = -PI / 2 + fc / 16 * TAU, fx = CX + std::cos(fa) * EX * fk, fy = clampf(CYG + std::sin(fa) * EY * fk, 40, H - 34);
        items.push_back({ fy, 1, 0, 0, fx, 0 });
        std::sort(items.begin(), items.end(), [](const It& A, const It& B) { return A.y < B.y; });
        for (auto& it : items) {
            if (it.kind == 1) {
                p.ellipseF(fx, fy + 7, 19, 6, 0, .4f); p.ellipseF(fx, fy + 5, 18, 6, rgb(31, 90, 42), 1, 0, .35f, TAU - .35f); p.ellipseF(fx, fy + 4, 15, 4.5f, rgb(44, 122, 58), 1, 0, .35f, TAU - .35f);
                for (int i = 0; i < 5; ++i) { const float a = .6f + i * 1.1f; p.line(fx, fy + 4, fx + std::cos(a) * 13, fy + 4 + std::sin(a) * 4, rgb(63, 154, 76)); }
                if (tongue > 0) { const float k = std::sin((1 - tongue / .22f) * PI), ex = fx + (tx - fx) * k, ey = fy - 4 + (ty - fy + 4) * k; p.line(fx, fy - 4, ex, ey, rgb(255, 122, 168), 1, 2); p.rect(ex - 2, ey - 2, 4, 4, rgb(255, 79, 138)); }
                p.spr(tongue > 0 ? FROGO : (std::fmod(h.T, 3.2f) < .15f ? FROGB : FROG), 11, fx, fy - 8, bpal, 2);
                continue; }
            const int d = it.d, c = it.c, sc = 7 - d >= 3 ? 2 : 1; const float f = fl[d][c], hh = hatch[d][c]; const bool hid = brk > 0 && (d == 0 || d == 5);
            if (hid) { p.rect(it.x - 3, it.y - 1, 6, 2, rgb(42, 42, 34)); continue; }
            const float jump = (f > .5f ? 3.f : 0.f) * sc / 1.5f, bh = SN[d] * sc; const int bw = (int) std::strlen(SP[d][0]);
            if (d != 7) p.ellipseF(it.x, it.y + bh / 2, bw * sc * .45f, 1.2f * sc, 0, .45f); else p.glow(it.x, it.y - it.lift, 7 + f * 5, rgb(255, 242, 122), .55f + f * .4f);
            if (hh > 0 && ((int) (h.T * 10)) % 2) continue;
            const float wob = d == 4 && mv[d][c].from < 0 ? std::sin(h.T * 9 + c) : 0.f;
            p.spr(SP[d], SN[d], it.x + wob, it.y - it.lift - jump + (d == 4 ? std::cos(h.T * 7 + c) : 0.f), bpal, sc, false, true, f > .6f);
        }
        p.ellipse(tx, ty + 2, 9, 4, rgb(120, 255, 150), .5f + .3f * std::sin(h.T * 6));
        for (auto& q : parts) p.rect(std::round(q.x), std::round(q.y), 2, 2, q.c, q.t / .6f);
        for (auto& q : pollen) p.put((int) std::lround(q.x), (int) std::lround(q.y), rgb(255, 230, 140), .25f + .2f * std::sin(h.T * 2 + q.ph));
        if (birdT >= 0) { const float x = -40 + birdT * (W + 80), y = CYG - 70 + birdT * 120; p.ellipseF(x + 6, y + 14, 20, 6, 0, .6f, .4f); p.spr(((int) (h.T * 6)) % 2 ? BIRD2 : BIRD1, 5, x, y, bpal, 2); }
        for (auto& q : pops) p.txt(q.s, q.x, q.y, 1, WHITE, 1);
    }
    void hud(Host& h, Pix& p) override {
        const int d = 7 - (int) std::lround(fr); const int e = h.box.tr[(size_t) h.part()].e.load();
        p.txt("PART " + std::to_string(h.part() + 1) + " " + ENGS[e].name, 6, 6);
        p.txt(std::string(styles()[style].n) + " " + std::to_string((int) std::lround(h.bpm())) + " BPM", W - 6, 6, 1, WHITE, 2);
        static const char* NN[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
        const int n = h.hitNote(d); p.txt(std::string(spec(d)) + " - " + (h.drums() ? drum(d) : (std::string(NN[n % 12]) + std::to_string(n / 12 - 1))), W / 2, 6, 1, bcol(d), 1);
        p.txt("EATEN " + std::to_string(eaten) + "  FED " + std::to_string(fed) + "  SCORE " + std::to_string(score), 6, 16, 1, rgb(102, 102, 102));
    }
};

// ============================================ MONKEY JAM ============================================
// Two monkeys drumming on a jungle stage: BONGO plays kick and toms, COCO snare, hats, ride and cymbals. They improvise
// together, answer each other with solos every 4 bars, move from hi-hat to ride every 8. Each has a banana meter that
// drops every bar (fuller = busier); at zero a monkey falls asleep and stops; both asleep: the end. Too many bananas:
// a wild bar, then a dizzy one. The joystick (left / right) picks a monkey, A throws a banana (+20 on the beat), B asks
// it for a solo. On a synth engine BONGO plays the bass and COCO the chords.
struct MonkeyJam : Game {
    const char* name() const override { return "MONKEY JAM"; }
    const char* tag() const override { return "2D"; }
    struct Hand { float t = 0, x = 0, y = 0; };
    struct M { const char* n; float cx, e; bool sleep; int dizzy, wild; float happy, foot; Hand hd[2]; };
    M mk[2];
    struct Hit { int k; float v; }; std::vector<Hit> pat[2][16];
    int bar = 0, half = -1, lastStep = -1, tgt = 0, soloNext = -1, soloCd = 0, streak = 0, asleep = 0, wKey = -1, wPart = -1, wMask = -1; bool afterSolo = false, wDrum = false;
    float swing = .08f, beat = 0, throwCd = 0, tAcc = 0, stepAt = 0, kfl[11] {};
    struct Ban { int m; float t; }; std::vector<Ban> bans; struct Pop { float x, y; std::string s; float t; }; std::vector<Pop> pops;
    struct Vine { float x, l, ph; }; std::vector<Vine> vines; struct Fly { float x, y, ph; }; std::vector<Fly> flies;
    static Col mpal(char c) { switch (c) { case 'B': return rgb(94, 58, 25); case 'b': return rgb(138, 90, 43); case 'f': return rgb(232, 199, 154); case 'e': return rgb(217, 162, 111);
        case 'k': return 0; case 'w': return WHITE; case 'p': return rgb(255, 122, 168); default: return rgb(255, 210, 63); } }
    static void dp(int k, float& x, float& y) {
        switch (k) { case 0: x = 120; y = 172; break; case 5: x = 98; y = 146; break; case 9: x = 144; y = 149; break; case 3: case 4: x = 306; y = 137; break;
            case 8: x = 247; y = 115; break; case 10: x = 323; y = 119; break; default: x = 262; y = 151; } }
    void start(Host& h) override {
        score = 0; lives = 0; combo = 0; over = won = false; bar = 0; half = -1; lastStep = -1; tgt = 0; soloNext = -1; soloCd = 0; streak = 0; asleep = 0; afterSolo = false; swing = .08f;
        beat = throwCd = tAcc = 0; std::fill(kfl, kfl + 11, 0.f); bans.clear(); pops.clear();
        mk[0] = { "BONGO", 120, .6f, false, 0, 0, 0, 0, {} }; mk[1] = { "COCO", 280, .6f, false, 0, 0, 0, 0, {} };
        vines.clear(); for (int i = 0; i < 7; ++i) vines.push_back({ 20 + i * 58 + h.rnd() * 20, 30 + h.rnd() * 50, h.rnd() * TAU });
        flies.clear(); for (int i = 0; i < 14; ++i) flies.push_back({ h.rnd() * W, 40 + h.rnd() * 120, h.rnd() * TAU });
        h.drone(false); genBar(h); writeHalf(h, 0); genBar(h); writeHalf(h, 1); bar = 0; h.seq(true, 32, 110, swing);
    }
    bool can(const M& m) const { return !m.sleep && !m.dizzy; }
    static void euc(int k, bool* o) { for (int i = 0; i < 16; ++i) o[i] = k > 0 && (int) std::floor(i * k / 16.0) != (int) std::floor((i - 1) * k / 16.0); }
    void genBar(Host& h) {
        const int ph = bar % 4; int solo = soloNext >= 0 ? soloNext : (ph == 3 ? ((bar / 4) % 2 ? 1 : 0) : -1); soloNext = -1;
        for (auto& side : pat) for (auto& v : side) v.clear();
        auto add = [&](int m, int s, int k, float v) { pat[m][s].push_back({ k, v }); };
        const bool ride = (bar / 8) % 2 == 1; M& L = mk[0]; M& R = mk[1];
        if (can(L)) { const float e = L.e; bool kp[16]; euc(std::clamp((int) std::lround(2 + e * 4), 2, 7), kp);
            for (int s = 0; s < 16; ++s) { if (solo == 0 && s >= 8) continue; if (solo == 1 && s % 8) continue; if (kp[s]) add(0, s, 0, s % 8 == 0 ? 1 : .8f); }
            if (e > .55f && solo < 0) for (int s = 1; s < 16; s += 2) if (h.rnd() < (e - .5f) * .45f) add(0, s, h.rnd() < .5f ? 5 : 9, .5f);
            if (solo == 0) for (int s = 8; s < 16; ++s) if (h.rnd() < .45f + e * .5f) add(0, s, s < 12 ? 5 : 9, .7f + h.rnd() * .3f);
            if (L.wild) for (int s = 0; s < 16; ++s) if (h.rnd() < .35f) { const int ks[3] = { 0, 5, 9 }; add(0, s, ks[(int) (h.rnd() * 3) % 3], .9f); } }
        if (can(R)) { const float e = R.e; const bool sn = solo == 0; const int st = e < .3f ? 4 : (e < .7f ? 2 : 1);
            if (!sn) { add(1, 4, 1, 1); add(1, 12, 1, 1); }
            for (int s = 0; s < 16; s += st) { if (solo == 1 && s >= 8) break; if (sn && s % 4) continue; add(1, s, ride ? 10 : 3, s % 4 == 0 ? .9f : .6f); }
            if (e > .5f && !ride && !sn) add(1, 14, 4, .7f);
            if (e > .5f && !sn) for (int s = 1; s < 16; s += 2) if (h.rnd() < (e - .4f) * .3f) add(1, s, 6, .4f);
            if (ph == 0 || afterSolo) add(1, 0, 8, 1);
            if (solo == 1) for (int s = 8; s < 16; ++s) if (h.rnd() < .4f + e * .55f) add(1, s, s >= 14 && h.rnd() < .5f ? 2 : 1, .5f + (s - 8) / 16.f);
            if (R.wild) for (int s = 0; s < 16; ++s) if (h.rnd() < .35f) { const int ks[4] = { 1, 3, 8, 6 }; add(1, s, ks[(int) (h.rnd() * 4) % 4], .9f); } }
        afterSolo = solo >= 0; if (solo >= 0) h.toast(std::string(mk[solo].n) + " SOLO!");
    }
    void writeHalf(Host& h, int hf) {
        for (int s = 0; s < 16; ++s) { float v[11] {}; for (int m = 0; m < 2; ++m) for (auto& x : pat[m][s]) v[x.k] = std::max(v[x.k], x.v);
            for (int k = 0; k < 11; ++k) h.cell(hf * 16 + s, k, h.hitNote(k), v[k]); }
        wKey = h.root(); wPart = h.part(); wMask = h.mask(); wDrum = h.drums();
    }
    void barUpdate(Host& h) {
        for (auto& m : mk) { if (m.wild > 0) { if (!--m.wild) m.dizzy = 1; } else if (m.dizzy > 0) --m.dizzy;
            m.e = std::max(0.f, m.e - .05f); if (m.e < .08f && !m.sleep) { m.sleep = true; h.toast(std::string(m.n) + " FELL ASLEEP"); } }
        if (can(mk[0]) && can(mk[1])) { ++streak; score += 10 * std::min(streak, 10); } else streak = 0;
        if (mk[0].sleep && mk[1].sleep) { if (++asleep >= 2) { over = true; h.seq(false); } } else asleep = 0;
        --soloCd;
    }
    void feed(Host& h, int i) {
        M& m = mk[i]; const int st = h.step(); const bool on = st >= 0 && st % 4 == 0 && h.T - stepAt < .14f;
        m.e += .25f; m.happy = .9f; if (m.sleep) { m.sleep = false; h.toast(std::string(m.n) + " WOKE UP"); }
        if (m.e > 1.05f) { m.wild = 1; m.e = .65f; h.toast(std::string(m.n) + " GOES WILD!"); }
        const int pts = on ? 20 : 5; score += pts; pops.push_back({ m.cx, 80, on ? "ON BEAT +20" : "+5", .9f }); h.note(h.scale(on ? 12 : 9, 57), .4f, 80);
    }
    void action(Host& h, int b) override {
        if (over) return; M& m = mk[tgt];
        if (b == 1) { if (soloCd > 0) return; soloNext = tgt; soloCd = 4; h.toast(std::string("CUE: ") + m.n + " SOLO"); return; }
        if (throwCd > 0) return; throwCd = .35f; bans.push_back({ tgt, 0 });
    }
    void tap(Host& h, float x, float) override { tgt = x < W / 2 ? 0 : 1; action(h, 0); }
    void update(Host& h, float dt) override {
        if (over) return;
        if (h.ix) tgt = h.ix < 0 ? 0 : 1; tAcc += h.steer; if (tAcc > .4f) { tgt = 1; tAcc = 0; } if (tAcc < -.4f) { tgt = 0; tAcc = 0; }
        const int st = h.step();
        if (st >= 0) {
            const int hf = st / 16; if (half < 0) half = hf;
            if (hf != half) { half = hf; ++bar; barUpdate(h); if (over) return; genBar(h); writeHalf(h, 1 - hf); }
            if (st != lastStep) { lastStep = st; stepAt = h.T; if (st % 4 == 0) beat = 1;
                for (int k = 0; k < 11; ++k) if (h.cV[st][k]) { kfl[k] = 1; const int mi = (k == 0 || k == 5 || k == 9) ? 0 : 1; M& m = mk[mi];
                    if (k == 0) { m.foot = 1; continue; } const int hand = mi == 0 ? (k == 5 ? 0 : 1) : (k == 3 || k == 4 || k == 10 ? 1 : 0); float x, y; dp(k, x, y); m.hd[hand] = { 1, x, y }; } }
        }
        if (h.root() != wKey || h.part() != wPart || h.mask() != wMask || h.drums() != wDrum) { writeHalf(h, half < 0 ? 0 : half); }
        beat = std::max(0.f, beat - dt * 5); for (auto& k : kfl) k = std::max(0.f, k - dt * 6);
        for (auto& m : mk) { m.foot = std::max(0.f, m.foot - dt * 8); m.happy = std::max(0.f, m.happy - dt); for (auto& x : m.hd) x.t = std::max(0.f, x.t - dt * 7); }
        for (auto& b : bans) b.t += dt / .55f; for (auto& b : bans) if (b.t >= 1) feed(h, b.m); bans.erase(std::remove_if(bans.begin(), bans.end(), [](const Ban& b) { return b.t >= 1; }), bans.end());
        throwCd -= dt; for (auto& q : pops) { q.t -= dt; q.y -= 16 * dt; } pops.erase(std::remove_if(pops.begin(), pops.end(), [](const Pop& q) { return q.t <= 0; }), pops.end());
    }
    void bg(Host& h, Pix& p) {
        for (int y = 0; y < 190; ++y) { const float t = y / 190.f; p.rect(0, (float) y, W, 1, rgb((int) (7 + 11 * t), (int) (21 + 29 * t), (int) (19 + 21 * t))); }
        p.rect(0, 190, W, H - 190, rgb(18, 50, 40));
        for (int i = 0; i < 20; ++i) p.put((i * 83) % W, (i * 37) % 70 + 4, WHITE, .5f);
        p.glow(214, 46, 40, rgb(243, 239, 208), .3f); p.ellipseF(214, 46, 13, 13, rgb(243, 239, 208)); p.rect(208, 42, 3, 3, rgb(217, 212, 176)); p.rect(217, 49, 4, 3, rgb(217, 212, 176));
        for (int i = 0; i < 14; ++i) p.ellipseF(i * 32.f + (i * 13) % 10, 168.f - (i % 3) * 10, 30, 30, rgb(13, 38, 29), 1, 0, PI, TAU);
        for (int s = 0; s < 2; ++s) { const float x = s ? 384.f : 18.f, dir = s ? -1.f : 1.f; float xs[21], ys[21];
            for (int i = 0; i <= 20; ++i) { const float t = i / 20.f; xs[i] = (1 - t) * (1 - t) * x + 2 * (1 - t) * t * (x + dir * 10) + t * t * (x + dir * 4); ys[i] = (1 - t) * (1 - t) * 190 + 2 * (1 - t) * t * 120 + t * t * 60; }
            for (int o = -3; o <= 3; ++o) { float xo[21]; for (int i = 0; i <= 20; ++i) xo[i] = xs[i] + o; p.polyline(xo, ys, 21, rgb(11, 31, 23)); }
            for (int f = 0; f < 6; ++f) { const float a = -PI / 2 + (f - 2.5f) * .55f + std::sin(h.T + f) * .04f, tx0 = x + dir * 4; float fx[13], fy[13];
                for (int i = 0; i <= 12; ++i) { const float t = i / 12.f, cxq = tx0 + std::cos(a) * 24, cyq = 60 + std::sin(a) * 24 - 6, ex = tx0 + std::cos(a) * 42, ey = 60 + std::sin(a) * 42 + 14;
                    fx[i] = (1 - t) * (1 - t) * tx0 + 2 * (1 - t) * t * cxq + t * t * ex; fy[i] = (1 - t) * (1 - t) * 60 + 2 * (1 - t) * t * cyq + t * t * ey; }
                for (int o = -1; o <= 1; ++o) { float fo[13]; for (int i = 0; i <= 12; ++i) fo[i] = fy[i] + o; p.polyline(fx, fo, 13, rgb(11, 31, 23)); } } }
        for (auto& v : vines) { const float sw = std::sin(h.T * .8f + v.ph) * 4; float xs[11], ys[11];
            for (int i = 0; i <= 10; ++i) { const float t = i / 10.f; xs[i] = (1 - t) * (1 - t) * v.x + 2 * (1 - t) * t * (v.x + sw) + t * t * (v.x + sw * 1.5f); ys[i] = t * v.l; }
            p.polyline(xs, ys, 11, rgb(29, 74, 42)); for (float j = 10; j < v.l; j += 10) { const float xx = v.x + sw * 1.5f * j / v.l; p.rect(std::round(xx) + ((int) j % 20 ? 1 : -3), j, 3, 2, rgb(44, 122, 58)); } }
        for (int s = 0; s < 2; ++s) { const float x = s ? 340.f : 60.f, sw = std::sin(h.T * 1.2f + x) * 3, lx = x + sw, ly = 34; p.line(x, 0, lx, ly, rgb(58, 42, 24));
            p.glow(lx, ly + 6, 34, rgb(255, 170, 80), .4f); p.rect(lx - 3, ly, 6, 9, rgb(255, 154, 60)); p.rect(lx - 1, ly + 2, 2, 5, rgb(255, 210, 122)); p.rect(lx - 4, ly - 1, 8, 2, rgb(58, 42, 24)); p.rect(lx - 4, ly + 9, 8, 2, rgb(58, 42, 24)); }
        for (auto& f : flies) p.put((int) std::lround(f.x + std::sin(h.T * .5f + f.ph) * 10), (int) std::lround(f.y + std::cos(h.T * .7f + f.ph) * 6), rgb(255, 240, 120), .3f + .4f * std::sin(h.T * 2 + f.ph));
        p.rect(0, 196, W, H - 196, rgb(26, 17, 8)); p.rect(30, 184, 340, 13, rgb(90, 59, 30)); p.rect(30, 184, 340, 2, rgb(122, 82, 48));
        for (int x = 30; x < 370; x += 28) p.rect((float) x, 186, 1, 11, rgb(62, 41, 20)); p.rect(30, 196, 340, 1, rgb(62, 41, 20));
    }
    void monkey(Host& h, Pix& p, int i) {
        static const char* HEAD[] = { "....BBBBBBBB....", "..BBbbbbbbbbBB..", ".BbbbbbbbbbbbbB.", "BBbbffffffffbbBB", "BebfwkffffkwfbeB", "BebffffffffffbeB", ".BbfffkffkfffbB.", "..bfffppppfffb..", "...bffffffffb...", "....bbbbbbbb....",
            "...bbbbbbbbbb...", "..bbbffffffbbb..", "..bbffffffffbb..", "..bbbffffffbbb..", "...bbbbbbbbbb..." };
        const char* rows[15]; for (int r = 0; r < 15; ++r) rows[r] = HEAD[r];
        const M& m = mk[i]; static const char* HAP4 = "BebfkkffffkkfbeB", *HAP7 = "..bffppppppffb..", *SL7 = "..bffffppffffb..", *WI4 = "BebwwkffffkwwbeB", *WI7 = "..bffpkkkkpffb..";
        if (m.sleep) { rows[4] = HAP4; rows[7] = SL7; } else if (m.wild) { rows[4] = WI4; rows[7] = WI7; } else if (m.happy > 0) { rows[4] = HAP4; rows[7] = HAP7; }
        const int bob = (int) std::lround(beat * (can(m) ? 1.5f : 0)), sh = m.wild ? (int) std::lround(std::sin(h.T * 50)) : 0; const float x0 = m.cx - 16 + sh, top = 98.f + bob;
        { float xs[11], ys[11]; const float sx = m.cx + (i ? -8 : 8), sy = top + 26, cx2 = m.cx + (i ? -30 : 30), cy2 = top + 30, ex = m.cx + (i ? -26 : 26), ey = top + 10 + std::sin(h.T * 2 + i) * 3;
          for (int q = 0; q <= 10; ++q) { const float t = q / 10.f; xs[q] = (1 - t) * (1 - t) * sx + 2 * (1 - t) * t * cx2 + t * t * ex; ys[q] = (1 - t) * (1 - t) * sy + 2 * (1 - t) * t * cy2 + t * t * ey; }
          for (int o = -1; o <= 1; ++o) { float yo[11]; for (int q = 0; q <= 10; ++q) yo[q] = ys[q] + o; p.polyline(xs, yo, 11, rgb(94, 58, 25)); } }
        p.spr(rows, 15, x0, top, mpal, 2, false, false);
        if (m.sleep) { const float z = std::fmod(h.T * .7f, 1.f); p.txt("Z", m.cx + 14 + z * 8, top - 4 - z * 14, 1, WHITE, 0, 1 - z); p.txt("Z", m.cx + 10, top - 2, 1, rgb(136, 136, 136)); }
        if (m.dizzy) for (int k = 0; k < 3; ++k) { const float a = h.T * 5 + k * TAU / 3; p.rect(std::round(m.cx + std::cos(a) * 14), std::round(top - 4 + std::sin(a) * 4), 2, 2, rgb(255, 210, 63)); }
        if (m.happy > .5f) { const float hx = m.cx + (i ? -18 : 18); p.rect(hx - 2, top - 6, 2, 2, rgb(255, 122, 168)); p.rect(hx, top - 6, 2, 2, rgb(255, 122, 168)); p.rect(hx - 1, top - 4, 2, 2, rgb(255, 122, 168)); }
    }
    void arms(Host& h, Pix& p, int i) {
        const M& m = mk[i]; const float top = 98.f + std::lround(beat * (can(m) ? 1.5f : 0));
        for (int j = 0; j < 2; ++j) { const Hand& hd = m.hd[j]; const float sx = m.cx + (j ? 13 : -13), sy = top + 24, rx = m.cx + (j ? 19 : -19), ry = top + 38;
            float f = std::pow(hd.t, .6f); if (m.wild) f = .5f + .5f * std::sin(h.T * 30 + j * 2); if (m.sleep) f = 0;
            const bool act = hd.t > 0 || m.wild; const float hx = act ? rx + (hd.x - rx) * f : rx, hy = act ? ry + (hd.y - 6 - ry) * f : ry;
            for (int o = -1; o <= 2; ++o) p.line(sx + o * .5f, sy, hx + o * .5f, hy, rgb(94, 58, 25)); p.line(sx, sy, hx, hy, rgb(138, 90, 43), 1, 2);
            const float ang = f > .2f ? std::atan2(hd.y - hy, hd.x - hx) : (j ? -1.1f : -2.f); p.line(hx, hy, hx + std::cos(ang) * 11, hy + std::sin(ang) * 11, rgb(231, 210, 160), 1, 2);
            p.rect(std::round(hx) - 2, std::round(hy) - 2, 4, 4, rgb(232, 199, 154)); }
    }
    void kits(Host& h, Pix& p) {
        auto f = [&](int k) { return kfl[k]; };
        auto tom = [&](float x, float y, float rx, int k) { const float o = std::round(f(k) * 2); p.rect(x - rx, y + o, rx * 2, 9, rgb(184, 50, 42)); p.rect(x - rx + 2, y + o + 2, 2, 6, WHITE, .25f);
            p.ellipseF(x, y + o, rx, 4, f(k) > .3f ? WHITE : rgb(233, 226, 207)); p.ellipse(x, y + o, rx, 4, rgb(153, 153, 153)); };
        auto cym = [&](float x, float y, float rx, float rot, int k) { p.line(x, y, x, 184, rgb(119, 119, 119)); const float r = rot + std::sin(h.T * 30) * f(k) * .15f;
            p.ellipseF(x, y, rx, 2.5f, f(k) > .3f ? rgb(255, 233, 160) : rgb(217, 178, 74), 1, r); p.rect(x - 1, y - 1, 2, 2, rgb(168, 130, 44)); if (f(k) > .2f) p.ellipse(x, y, rx + 5 * f(k), 4 + 3 * f(k), rgb(255, 233, 160), f(k), r); };
        p.line(98, 152, 104, 170, rgb(119, 119, 119)); p.line(144, 156, 140, 184, rgb(119, 119, 119));
        tom(98, 146, 11, 5); tom(144, 149, 13, 9);
        const float kr = 17 * (1 + f(0) * .06f); p.ellipseF(120, 170, kr, kr, rgb(184, 50, 42)); p.ellipseF(120, 170, kr - 3, kr - 3, f(0) > .3f ? WHITE : rgb(233, 226, 207)); p.txt("OCT", 120, 168, 1, ACC, 1);
        p.rect(106, 184, 4, 2, rgb(119, 119, 119)); p.rect(130, 184, 4, 2, rgb(119, 119, 119));
        cym(247, 115, 15, -.2f, 8); cym(323, 119, 17, .15f, 10);
        p.line(306, 137, 306, 184, rgb(119, 119, 119)); p.line(262, 158, 256, 184, rgb(119, 119, 119)); p.line(262, 158, 268, 184, rgb(119, 119, 119));
        const float hg = f(4) > .1f ? 4.f : 1.f; const Col hc = f(3) + f(4) > .3f ? rgb(255, 233, 160) : rgb(217, 178, 74); p.ellipseF(306, 137 - hg, 12, 2.5f, hc); p.ellipseF(306, 138, 12, 2.5f, hc);
        const float so = std::round(f(1) * 2); p.rect(250, 151 + so, 24, 7, rgb(154, 160, 168)); p.rect(252, 153 + so, 2, 4, rgb(200, 206, 214));
        p.ellipseF(262, 151 + so, 12, 4, f(1) > .3f ? WHITE : rgb(233, 226, 207)); p.ellipse(262, 151 + so, 12, 4, rgb(136, 136, 136));
    }
    void draw(Host& h, Pix& p) override {
        bg(h, p); monkey(h, p, 0); monkey(h, p, 1); kits(h, p); arms(h, p, 0); arms(h, p, 1);
        p.rect(186, 206, 28, 12, rgb(107, 74, 38)); p.rect(186, 211, 28, 1, rgb(74, 50, 24)); p.rect(199, 206, 1, 12, rgb(74, 50, 24));
        auto banana = [&](float x, float y, float rot) { float xs[9], ys[9]; for (int i = 0; i <= 8; ++i) { const float a = PI * 1.1f + PI * .8f * i / 8 + rot; xs[i] = x + std::cos(a) * 5; ys[i] = y + std::sin(a) * 5; }
            for (int o = 0; o < 2; ++o) { float yo[9]; for (int i = 0; i <= 8; ++i) yo[i] = ys[i] + o; p.polyline(xs, yo, 9, rgb(255, 210, 63)); } };
        for (int i = 0; i < 3; ++i) banana(193.f + i * 7, 206, 0);
        const M& tm = mk[tgt]; const float ay = 70 + std::sin(h.T * 6) * 2; { const float xs[3] = { tm.cx - 5, tm.cx + 5, tm.cx }, ys[3] = { ay, ay, ay + 6 }; p.poly(xs, ys, 3, ACC); }
        for (int i = 0; i < 24; i += 2) { const float t = i / 24.f, x = (1 - t) * (1 - t) * 200 + 2 * (1 - t) * t * ((200 + tm.cx) / 2) + t * t * tm.cx, y = (1 - t) * (1 - t) * 206 + 2 * (1 - t) * t * 40 + t * t * 112; p.put((int) x, (int) y, rgb(255, 210, 63), .35f); }
        for (auto& b : bans) { const M& m = mk[b.m]; const float t = b.t, x = 200 + (m.cx - 200) * t, y = (1 - t) * (1 - t) * 206 + 2 * (1 - t) * t * 40 + t * t * 112; banana(x, y, t * 12); }
        for (int i = 0; i < 2; ++i) { const M& m = mk[i]; p.txt(m.n, m.cx, 70, 1, i == tgt ? WHITE : DIM, 1);
            for (int k = 0; k < 5; ++k) { const bool on = m.e * 5 > k + .5f; p.rect(m.cx - 14 + k * 6, 80, 4, 3, on ? (m.e > .95f ? ACC : rgb(255, 210, 63)) : rgb(42, 42, 32)); } }
        for (auto& q : pops) p.txt(q.s, q.x, q.y, 1, WHITE, 1);
    }
    void hud(Host& h, Pix& p) override {
        const int e = h.box.tr[(size_t) h.part()].e.load();
        p.txt("MONKEY JAM", 6, 6); p.txt("PART " + std::to_string(h.part() + 1) + " " + ENGS[e].name + "  " + std::to_string((int) std::lround(h.bpm())) + " BPM", W - 6, 6, 1, WHITE, 2);
        p.txt("SCORE " + std::to_string(score), W / 2, 6, 1, ACC, 1);
        p.txt("BAR " + std::to_string(bar + 1) + (streak > 1 ? "  GROOVE X" + std::to_string(std::min(streak, 10)) : ""), W - 6, 16, 1, rgb(136, 136, 136), 2);
    }
};

} // namespace games
} // namespace ui

#include "GamesMore.h"
#include "GamesCraft.h"

namespace ui {
namespace games {

inline std::vector<std::unique_ptr<Game>> makeGames() {   // 3D, then 2D, then the generative ones
    std::vector<std::unique_ptr<Game>> v;
    v.push_back(std::make_unique<WaveTunnel>()); v.push_back(std::make_unique<SkyPatch>()); v.push_back(std::make_unique<SineQuest>()); v.push_back(std::make_unique<NoteCraft>());
    v.push_back(std::make_unique<PixelJump>()); v.push_back(std::make_unique<MonkeyJam>()); v.push_back(std::make_unique<Bricks>()); v.push_back(std::make_unique<Simon>());
    v.push_back(std::make_unique<EarTrainer>()); v.push_back(std::make_unique<Snake>()); v.push_back(std::make_unique<FilterRider>());
    v.push_back(std::make_unique<Orbits>()); v.push_back(std::make_unique<RainPond>()); v.push_back(std::make_unique<Cells>()); v.push_back(std::make_unique<WildLands>()); v.push_back(std::make_unique<BeatBugs>());
    return v;
}

} // namespace games
} // namespace ui
