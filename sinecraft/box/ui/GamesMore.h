// The rest of the hidden games (see GamesCore.h and Games.h): SKY PATCH and SINE QUEST (3D); BRICKS, SIMON, EAR
// TRAINER, SNAKE and FILTER RIDER (2D); ORBITS, RAIN POND and CELLS (generative). Like the others they play the
// selected part in its key at the box's tempo; some move the part's FILTER knob 1 as you play (Host::filt).
#pragma once
#include "GamesCore.h"
#include <array>
#include <set>

namespace ui {
namespace games {

// ============================================ SKY PATCH ============================================
// Fly through the rings (each plays the next note of the scale), shoot the bandits (A, held: a burst), roll away from
// their fire (B). The altitude opens and closes the part's filter.
struct SkyPatch : Game {
    const char* name() const override { return "SKY PATCH"; }
    const char* tag() const override { return "3D"; }
    static constexpr float ZP = 4, FOC = 128, CY = H / 2 - 12;
    struct Ring { float x, y, z; bool done, hit; }; struct Bul { float x, y, z; bool dead; };
    struct Foe { float x, y, z, t; int hp; float cd, fl; bool dead; }; struct Shot { float x, y, z, vx, vy, vz; bool dead; }; struct Deb { float x, y, z, vx, vy, vz, life; };
    std::vector<Ring> rings; std::vector<Bul> bul; std::vector<Foe> foes; std::vector<Shot> es; std::vector<Deb> deb;
    float px = 0, py = 3, vx = 0, vy = 0, bank = 0, speed = 13, dist = 0, next = 20, nx = 0, ny = 3, flash = 0, inv = 0, roll = 0, rollCd = 0, gunCd = 0, enext = 40;
    Host::Watch w;
    void start(Host& h) override {
        rings.clear(); bul.clear(); foes.clear(); es.clear(); deb.clear(); px = 0; py = 3; vx = vy = bank = 0; speed = 13; dist = 0; next = 20; nx = 0; ny = 3;
        score = 0; lives = 3; combo = 0; over = won = false; flash = inv = roll = rollCd = gunCd = 0; enext = 40; w = {};
        h.drone(true, 45); h.arp(0, 0, .4f); h.seq(true, 16, 110, 0);
    }
    void hurt(Host& h) { if (inv > 0 || over) return; --lives; inv = 1; flash = 1; combo = 0; h.note(h.keyRoot(33), .8f, 250); if (lives <= 0) { over = true; h.drone(false); h.seq(false); } }
    void action(Host& h, int b) override {
        if (over) return;
        if (b == 1) { if (rollCd > 0) return; roll = .6f; rollCd = 1.5f; inv = std::max(inv, .6f); h.note(h.scale(4, 69), .4f, 120); return; }
        if (gunCd > 0) return; gunCd = .12f; bul.push_back({ px - .9f, py, ZP + 1, false }); bul.push_back({ px + .9f, py, ZP + 1, false });
    }
    void proj(float x, float y, float z, float& sx, float& sy) const {   // y up, the camera rolled with the bank
        float X = W / 2 + x / z * FOC, Y = CY - y / z * FOC; const float r = -bank * .25f, c = std::cos(r), s = std::sin(r), dx = X - W / 2, dy = Y - CY;
        sx = W / 2 + dx * c - dy * s; sy = CY + dx * s + dy * c;
    }
    void update(Host& h, float dt) override {
        if (over) return;
        vx += (h.jx * 9 - vx) * std::min(1.f, dt * 4); px = clampf(px + vx * dt + h.steer * 2.5f, -9, 9);
        vy += (h.jy - vy) * std::min(1.f, dt * 6); py = clampf(py + h.jy * 5 * dt, .6f, 8);
        bank += (clampf(vx / 9 + h.steer * 6, -1, 1) - bank) * std::min(1.f, dt * 6);
        speed = std::min(26.f, 13 + dist * .006f); const float dz = speed * dt; dist += dz;
        gunCd -= dt; roll -= dt; rollCd -= dt; inv -= dt; if (h.aHeld) action(h, 0);
        for (auto& b : bul) b.z += 50 * dt;
        enext -= dz; if (enext <= 0) { enext = std::max(14.f, 30 - dist * .01f) + h.rnd() * 15; foes.push_back({ (h.rnd() * 2 - 1) * 6, 1.5f + h.rnd() * 5, 70, h.rnd() * 5, 2, 1 + h.rnd(), 0, false }); }
        for (auto& f : foes) {
            const float pz = f.z; f.t += dt; f.fl -= dt; f.z -= (speed + 8) * dt; f.x += std::sin(f.t * 2) * 2.5f * dt; f.y = clampf(f.y + std::cos(f.t * 1.5f) * 1.2f * dt, .8f, 7.5f); f.cd -= dt;
            if (f.cd <= 0 && f.z > 14 && f.z < 50) { f.cd = 1.5f + h.rnd(); const float dx = px - f.x, dy = py - f.y, dd = ZP - f.z, l = std::sqrt(dx * dx + dy * dy + dd * dd); es.push_back({ f.x, f.y, f.z, dx / l * 24, dy / l * 24, dd / l * 24, false }); }
            for (auto& b : bul) if (!b.dead && std::fabs(b.x - f.x) < 1.1f && std::fabs(b.y - f.y) < .9f && std::fabs(b.z - f.z) < 2) { b.dead = true; --f.hp; f.fl = .1f;
                if (f.hp <= 0 && !f.dead) { f.dead = true; ++combo; score += 25 * combo; h.note(h.scale(std::min(14, combo + 2), 45), .8f, 250);
                    for (int i = 0; i < 16; ++i) deb.push_back({ f.x, f.y, f.z, (h.rnd() - .5f) * 8, (h.rnd() - .5f) * 8, (h.rnd() - .5f) * 8, .7f }); } }
            if (!f.dead && pz >= ZP && f.z < ZP && std::hypot(f.x - px, f.y - py) < 1.4f) hurt(h);
        }
        for (auto& e : es) { const float pz = e.z; e.x += e.vx * dt; e.y += e.vy * dt; e.z += e.vz * dt; if (pz >= ZP && e.z < ZP) { e.dead = true; if (std::hypot(e.x - px, e.y - py) < .8f) hurt(h); } }
        for (auto& d : deb) { d.x += d.vx * dt; d.y += d.vy * dt; d.z += (d.vz - speed) * dt; d.life -= dt; }
        bul.erase(std::remove_if(bul.begin(), bul.end(), [](const Bul& b) { return b.dead || b.z >= 75; }), bul.end());
        foes.erase(std::remove_if(foes.begin(), foes.end(), [](const Foe& f) { return f.dead || f.z <= .6f; }), foes.end());
        es.erase(std::remove_if(es.begin(), es.end(), [](const Shot& e) { return e.dead || e.z <= .6f; }), es.end());
        deb.erase(std::remove_if(deb.begin(), deb.end(), [](const Deb& d) { return d.life <= 0 || d.z <= .6f; }), deb.end());
        next -= dz; while (next <= 0) { nx = clampf(nx + (h.rnd() * 2 - 1) * 3.2f, -7, 7); ny = clampf(ny + (h.rnd() * 2 - 1) * 1.8f, 1, 7); rings.push_back({ nx, ny, 60, false, false }); next += 12; }
        for (auto& r : rings) { const float pz = r.z; r.z -= dz;
            if (!r.done && pz >= ZP && r.z < ZP) { r.done = true; if (std::hypot(r.x - px, r.y - py) < 1.35f) { r.hit = true; ++combo; score += 10 * combo; h.note(h.scale(std::min(14, combo + 2), 57), .8f, 300); } else hurt(h); } }
        rings.erase(std::remove_if(rings.begin(), rings.end(), [](const Ring& r) { return r.z <= .6f; }), rings.end());
        flash = std::max(0.f, flash - dt * 2.5f);
        if (h.filt) h.filt(.15f + .85f * py / 8);
        if (h.changed(w)) h.arp(0, 0, .4f);
    }
    void draw(Host& h, Pix& p) override {
        p.clear(0); const float camY = py + .9f; float a0, b0, a1, b1;
        { float sx, sy; proj(-px * 2 * 0, 0, 1, sx, sy); (void) sx; }
        // sun and mountains (on the horizon, rolled)
        { float cx, cy; proj(0, 0, 1e6f, cx, cy); cx -= px * 2; p.ellipseF(cx, cy - 4, 26, 26, ACC, .35f, -bank * .25f, PI, TAU);
          float xs[52], ys[52]; int n = 0; const float r = -bank * .25f, c = std::cos(r), s = std::sin(r);
          auto rot = [&](float X, float Y, float& ox, float& oy) { const float dx = X - W / 2, dy = Y - CY; ox = W / 2 + dx * c - dy * s; oy = CY + dx * s + dy * c; };
          rot(-120, CY, xs[n], ys[n]); ++n;
          for (int i = 0; i <= 48; ++i) { const float x = i / 48.f * (W + 240) - 120, t = (x + px * 6) * .03f, hh = 12 + 9 * std::sin(t) + 6 * std::sin(t * 2.3f + 1) + 4 * std::sin(t * 5.1f); rot(x, CY - hh, xs[n], ys[n]); ++n; }
          rot(W + 120, CY, xs[n], ys[n]); ++n; p.poly(xs, ys, n, 0); p.polyline(xs + 1, ys + 1, n - 2, WHITE, .5f); }
        for (int k = -14; k <= 14; ++k) { const float x = k * 2 - std::fmod(px, 2.f); proj(x, -camY, 1, a0, b0); proj(x, -camY, 60, a1, b1); p.line(a0, b0, a1, b1, WHITE, .2f); }
        for (int j = 0; j < 20; ++j) { const float z = j * 3 - std::fmod(dist, 3.f) + 1; if (z < 1) continue; proj(-40, -camY, z, a0, b0); proj(40, -camY, z, a1, b1); p.line(a0, b0, a1, b1, WHITE, .2f); }
        const Ring* nr = nullptr; for (auto& r : rings) if (!r.done) { nr = &r; break; }
        std::vector<const Ring*> rv; for (auto& r : rings) rv.push_back(&r); std::sort(rv.begin(), rv.end(), [](const Ring* A, const Ring* B) { return A->z > B->z; });
        for (const Ring* r : rv) { float x, y, sx, sy; proj(r->x - px, r->y - camY, r->z, x, y); proj(r->x - px, -camY, r->z, sx, sy); const float rad = 1.2f / r->z * FOC, al = clampf(1 - r->z / 60, .15f, 1);
            p.line(sx - rad * .6f, sy, sx + rad * .6f, sy, WHITE, al * .35f); if (r->hit) p.ellipseF(x, y, rad, rad, WHITE, al * .25f);
            p.ellipse(x, y, rad, rad, r == nr ? ACC : WHITE, r == nr ? 1 : al); if (r->z < 12) p.ellipse(x, y, rad + 1, rad + 1, r == nr ? ACC : WHITE, r == nr ? 1 : al); }
        std::vector<const Foe*> fv; for (auto& f : foes) fv.push_back(&f); std::sort(fv.begin(), fv.end(), [](const Foe* A, const Foe* B) { return A->z > B->z; });
        for (const Foe* f : fv) { if (f->z < .8f) continue; const float al = clampf(1.2f - f->z / 60, .2f, 1); static const float V[5][3] = { { 0, 0, -1.1f }, { -1.2f, 0, .4f }, { 1.2f, 0, .4f }, { 0, .45f, .4f }, { 0, 0, .4f } };
            float X[5], Y[5]; for (int i = 0; i < 5; ++i) proj(f->x + V[i][0] - px, f->y + V[i][1] - camY, f->z + V[i][2], X[i], Y[i]);
            const float xs[4] = { X[0], X[1], X[4], X[2] }, ys[4] = { Y[0], Y[1], Y[4], Y[2] }; p.poly(xs, ys, 4, rgb(60, 15, 8), al); p.polyline(xs, ys, 4, f->fl > 0 ? WHITE : ACC, f->fl > 0 ? 1 : al, true);
            p.line(X[0], Y[0], X[3], Y[3], ACC, al); p.line(X[3], Y[3], X[4], Y[4], ACC, al); }
        for (auto& b : bul) { if (b.z < 1) continue; proj(b.x - px, b.y - camY, b.z, a0, b0); proj(b.x - px, b.y - camY, b.z + 1.5f, a1, b1); p.line(a0, b0, a1, b1, WHITE); }
        for (auto& e : es) { if (e.z < 1) continue; proj(e.x - px, e.y - camY, e.z, a0, b0); const float r = std::max(1.5f, .3f / e.z * FOC); p.rect(a0 - r, b0 - r, r * 2, r * 2, ACC); }
        for (auto& d : deb) { proj(d.x - px, d.y - camY, d.z, a0, b0); p.rect(a0 - 1, b0 - 1, 2, 2, rgb(255, 140 + (int) (d.life * 160), 90), d.life / .7f); }
        p.txt("ALT " + std::to_string((int) py) + "." + std::to_string((int) (py * 10) % 10), W / 2, 6, 1, DIM, 1);
        if (!(inv > 0 && roll <= 0 && ((int) (inv * 16)) % 2)) {
            static const float PV[6][3] = { { 0, 0, 1.3f }, { -1.5f, 0, -.3f }, { 1.5f, 0, -.3f }, { 0, 0, -.5f }, { 0, .55f, -.5f }, { 0, .12f, .3f } };
            const float rl = -bank * .7f + (roll > 0 ? (1 - roll / .6f) * TAU : 0), pc = .55f + vy * .2f, cr = std::cos(rl), sr = std::sin(rl), cp = std::cos(pc), sp = std::sin(pc);
            float X[6], Y[6]; for (int i = 0; i < 6; ++i) { const float x = PV[i][0], y = PV[i][1], z = PV[i][2], x1 = x * cr - y * sr, y1 = x * sr + y * cr, y2 = y1 * cp + z * sp, z2 = -y1 * sp + z * cp;
                X[i] = W / 2 + x1 / (z2 + ZP) * FOC; Y[i] = CY - (y2 - 1.2f) / (z2 + ZP) * FOC; }
            const float sy = CY + camY / ZP * FOC; p.line(W / 2 - 14, sy, W / 2 + 14, sy, WHITE, .3f);
            const float xs[4] = { X[0], X[1], X[3], X[2] }, ys[4] = { Y[0], Y[1], Y[3], Y[2] }; p.poly(xs, ys, 4, rgb(17, 17, 17)); p.polyline(xs, ys, 4, WHITE, 1, true);
            p.line(X[3], Y[3], X[4], Y[4], WHITE); p.line(X[4], Y[4], X[5], Y[5], WHITE); p.line(X[5], Y[5], X[0], Y[0], WHITE);
        }
        if (flash > 0) p.rect(0, 0, W, H, ACC, flash * .35f);
        (void) h;
    }
};

// ============================================ SINE QUEST ============================================
// A knight in a little dungeon, seen from above. Each room is a module: in OSC the strip you stand on picks the
// arpeggio, in FILTER left / right is the part's cutoff and forward the notes' length, the chest gives the ECHO, and
// the boss, a giant VCO, takes double damage when hit on the beat. A: sword, B: dash.
struct SineQuest : Game {
    const char* name() const override { return "SINE QUEST"; }
    const char* tag() const override { return "3D"; }
    const char* winTitle() const override { return "QUEST COMPLETE"; }
    static constexpr float QC = .61394061f, QS = .78935222f;   // 7 / sqrt 130, 9 / sqrt 130
    struct Foe { int k; float x, z; int hp; float fl, t; int hit, room; };
    struct Orb { float x, z, vx, vz, life; bool dead; };
    std::vector<Foe> foes; std::vector<Orb> orbs;
    float px = 0, pz = 2, ang = 0, camX = 0, camZ = -5, flash = 0, inv = 0, atk = 0, cool = 0, comboT = 0, dashCd = 0, beatTxt = 0, cut = .5f, gate = .3f;
    int swing = 0, room = 0, pat = 1, lastStep = -1; bool echo = false, open[2] {}, chest = false, chestOpen = false; float stepAt = -9;
    struct Boss { float x = 0, z = 26; int hp = 14, max = 14; float t = 0, fl = 0, pulse = 0; int hit = -1; bool alive = true; } boss;
    Host::Watch w; int wPat = -1, wRoom = -1; bool wEcho = false; float wGate = -1;
    static const char* roomName(int r) { static const char* N[3] = { "OSC", "FILTER", "BOSS" }; return N[r]; }
    void start(Host& h) override {
        px = 0; pz = 2; ang = 0; camX = 0; camZ = -5; score = 0; lives = 5; combo = 0; comboT = 0; over = won = false; flash = inv = atk = cool = dashCd = beatTxt = 0;
        swing = 0; room = 0; pat = 1; echo = false; open[0] = open[1] = false; chest = chestOpen = false; orbs.clear(); cut = .5f; gate = .3f; lastStep = -1; w = {}; wPat = -1;
        foes = { { 0, -3, 6, 2, 0, 0, -1, 0 }, { 0, 3, 7, 2, 0, 1, -1, 0 }, { 0, -3, 15, 2, 0, 2, -1, 1 }, { 0, 3, 13.5f, 2, 0, .5f, -1, 1 }, { 1, 0, 18, 3, 0, 0, -1, 1 }, { 1, -4, 18, 3, 0, 1, -1, 1 } };
        boss = Boss(); h.drone(true, 45); music(h); h.seq(true, 16, 120, 0);
    }
    void music(Host& h) {   // the arpeggio of the strip chosen, its echo, the boss's 16ths
        static const int P[4][8] = { { 0, 1, 2, 3, 4, 3, 2, 1 }, { 0, 2, 4, 2, 5, 4, 2, 1 }, { 0, 4, 1, 5, 2, 6, 3, 7 }, { 7, 5, 4, 2, 0, 2, 4, 5 } };
        for (int s = 0; s < 16; ++s) {
            const bool e8 = s % 2 == 0; const int n = h.scale(P[pat][(s / 2) % 8] + room, 57);
            h.cell(s, 0, h.out(n), e8 ? .45f : (room == 2 ? .3f : 0));
            h.cell(s, 1, h.out(n + 12), echo && !e8 ? .22f : 0);
        }
        wPat = pat; wRoom = room; wEcho = echo; h.seq(true, 16, (int) (40 + gate * 500), 0); wGate = gate;
    }
    void cam3(float x, float y, float z, float& cx, float& cy, float& cz) const { const float dx = x - camX, dy = y - 9, dz = z - camZ; cx = dx; cy = dy * QC + dz * QS; cz = -dy * QS + dz * QC; }
    void scr(float cx, float cy, float cz, float& sx, float& sy) const { sx = W / 2 + cx / cz * 290; sy = H / 2 + 18 - cy / cz * 290; }
    bool qp(float x, float y, float z, float& sx, float& sy) const { float a, b, c; cam3(x, y, z, a, b, c); if (c < 1) return false; scr(a, b, c, sx, sy); return true; }
    void line3(Pix& p, float x1, float y1, float z1, float x2, float y2, float z2, Col c, float al = 1, int wd = 1) const {
        float a[3], b[3]; cam3(x1, y1, z1, a[0], a[1], a[2]); cam3(x2, y2, z2, b[0], b[1], b[2]); if (a[2] < 1 && b[2] < 1) return;
        if (a[2] < 1) { const float t = (1 - a[2]) / (b[2] - a[2]); for (int i = 0; i < 3; ++i) a[i] += (b[i] - a[i]) * t; } else if (b[2] < 1) { const float t = (1 - b[2]) / (a[2] - b[2]); for (int i = 0; i < 3; ++i) b[i] += (a[i] - b[i]) * t; }
        float sx, sy, tx, ty; scr(a[0], a[1], a[2], sx, sy); scr(b[0], b[1], b[2], tx, ty); p.line(sx, sy, tx, ty, c, al, wd);
    }
    void poly3(Pix& p, const float (*pts)[3], int n, Col c, float al) const { float xs[8], ys[8]; for (int i = 0; i < n; ++i) if (!qp(pts[i][0], pts[i][1], pts[i][2], xs[i], ys[i])) return; p.poly(xs, ys, n, c, al); }
    void box(Pix& p, float cx, float cy, float cz, float w2, float h2, float d, float rot, Col col, Col fill = 0, float fa = 1) const {
        const float c = std::cos(rot), s = std::sin(rot); float X[8], Y[8];
        for (int i = 0; i < 8; ++i) { const float lx = (i & 1 ? .5f : -.5f) * w2, ly = (i & 2 ? .5f : -.5f) * h2, lz = (i & 4 ? .5f : -.5f) * d; if (!qp(cx + lx * c + lz * s, cy + ly, cz - lx * s + lz * c, X[i], Y[i])) return; }
        static const int Fc[6][4] = { { 0, 1, 3, 2 }, { 4, 5, 7, 6 }, { 0, 1, 5, 4 }, { 2, 3, 7, 6 }, { 0, 2, 6, 4 }, { 1, 3, 7, 5 } };
        for (auto& f : Fc) { const float xs[4] = { X[f[0]], X[f[1]], X[f[2]], X[f[3]] }, ys[4] = { Y[f[0]], Y[f[1]], Y[f[2]], Y[f[3]] }; p.poly(xs, ys, 4, fill, fa); }
        static const int E[12][2] = { { 0, 1 }, { 2, 3 }, { 4, 5 }, { 6, 7 }, { 0, 2 }, { 1, 3 }, { 4, 6 }, { 5, 7 }, { 0, 4 }, { 1, 5 }, { 2, 6 }, { 3, 7 } };
        for (auto& e : E) p.line(X[e[0]], Y[e[0]], X[e[1]], Y[e[1]], col);
    }
    bool blocked(float x, float z) const { if (x < -5.6f || x > 5.6f || z < .4f || z > 29.6f) return true; for (int k = 0; k < 2; ++k) { const float zw = (k + 1) * 10.f; if (std::fabs(z - zw) < .45f && (std::fabs(x) > .9f || !open[k])) return true; } return false; }
    void moveP(float dx, float dz) { if (!blocked(px + dx, pz)) px += dx; if (!blocked(px, pz + dz)) pz += dz; }
    bool inArc(float x, float z, float r) const { const float dx = x - px, dz = z - pz, d = std::hypot(dx, dz); if (d > r) return false; return d < .6f || std::fabs(angDiff(std::atan2(dx, dz), ang)) < 1.4f; }
    void action(Host& h, int b) override {
        if (over) return;
        if (b == 1) { if (dashCd > 0) return; dashCd = 1; inv = std::max(inv, .35f); for (int i = 0; i < 10; ++i) moveP(std::sin(ang) * .22f, std::cos(ang) * .22f); return; }
        if (cool > 0) return; atk = .25f; cool = .38f; ++swing; h.note(h.scale(swing % 5, 69), .3f, 80);
    }
    void landHit(Host& h, int p) { ++combo; comboT = 1.2f; score += p * combo; h.note(h.scale(std::min(14, combo + 3), 57), .7f, 200); }
    void hurt(Host& h, float nx, float nz) { if (inv > 0 || over) return; --lives; inv = 1; flash = 1; combo = 0; h.note(h.keyRoot(33), .8f, 250); moveP(nx * 1.2f, nz * 1.2f); if (lives <= 0) { over = true; h.drone(false); h.seq(false); } }
    void update(Host& h, float dt) override {
        if (over) return;
        ang += h.steer * 1.5f; float mx = 0, mz = 0;
        if (h.jx != 0 || h.jy != 0) { const float l = std::hypot(h.jx, h.jy), sp = 4 * std::min(1.f, l); mx += h.jx / l * sp * dt; mz += h.jy / l * sp * dt; ang += angDiff(std::atan2(h.jx, h.jy), ang) * std::min(1.f, dt * 12); }
        moveP(mx, mz);
        camX += (px - camX) * std::min(1.f, dt * 5); camZ += (pz - 7 - camZ) * std::min(1.f, dt * 5);
        const int rm = std::clamp((int) std::floor(pz / 10), 0, 2); if (rm != room) { room = rm; h.toast(rm == 2 ? "BOSS: GIANT VCO" : std::string("ROOM: ") + roomName(rm)); }
        atk -= dt; cool -= dt; inv -= dt; dashCd -= dt; flash = std::max(0.f, flash - dt * 2.5f); comboT -= dt; if (comboT <= 0) combo = 0; beatTxt -= dt;
        const int st = h.step(); if (st >= 0 && st != lastStep) { lastStep = st; stepAt = h.T;
            if (room == 2 && boss.alive && st % 4 == 0) { boss.pulse = 1;
                if (st % 8 == 4) { const float a0 = std::atan2(px - boss.x, pz - boss.z), sp = 4 + (1 - (float) boss.hp / boss.max) * 2;
                    for (float s : { -.4f, 0.f, .4f }) orbs.push_back({ boss.x, boss.z, std::sin(a0 + s) * sp, std::cos(a0 + s) * sp, 3, false }); h.note(h.keyRoot(33), .6f, 200); } } }
        if (atk > 0) {
            for (auto& f : foes) if (f.hp > 0 && f.hit != swing && inArc(f.x, f.z, 1.8f)) { f.hit = swing; --f.hp; f.fl = .2f; f.x += std::sin(ang) * .8f; f.z += std::cos(ang) * .8f;
                landHit(h, f.k == 0 ? 5 : 8); h.note(f.k == 0 ? h.keyRoot(36) : h.scale(9, 69), .8f, 200); if (f.hp <= 0) score += f.k == 0 ? 10 : 20; }
            if (boss.alive && room == 2 && boss.hit != swing && inArc(boss.x, boss.z, 2.4f)) {
                boss.hit = swing; const bool on = h.T - stepAt < .2f && lastStep % 4 == 0; boss.hp -= on ? 2 : 1; boss.fl = .25f; if (on) beatTxt = .7f; landHit(h, on ? 20 : 10);
                if (boss.hp <= 0) { boss.alive = false; score += 200; over = won = true; static const char* PN[4] = { "STEPS", "WAVE", "LEAPS", "FALL" };
                    winLine = std::string(PN[pat]) + " / CUT " + std::to_string((int) std::lround(cut * 100)) + "% / ECHO " + (echo ? "ON" : "OFF");
                    for (int i = 0; i < 7; ++i) h.noteIn(i * .11f, h.scale(i, 57), .5f, 200); h.drone(false); h.seq(false); return; } }
            for (auto& o : orbs) if (!o.dead && inArc(o.x, o.z, 1.6f)) { o.dead = true; score += 2; h.note(h.scale(12, 69), .3f, 60); }
        }
        for (auto& f : foes) { if (f.hp <= 0 || f.room != room) continue; f.t += dt; f.fl -= dt;
            const float dx = px - f.x, dz = pz - f.z, d = std::max(.001f, std::hypot(dx, dz)), sp = f.k == 0 ? (std::sin(f.t * 5) > 0 ? 2.2f : .2f) : 2.f;
            if (d > .6f) { f.x += dx / d * sp * dt; f.z += dz / d * sp * dt; }
            const float z0 = f.room * 10.f; f.x = clampf(f.x, -5.4f, 5.4f); f.z = clampf(f.z, z0 + .7f, z0 + 9.3f); if (d < .75f) hurt(h, dx / d, dz / d); }
        for (int k = 0; k < 2; ++k) if (!open[k]) { bool any = false; for (auto& f : foes) any = any || (f.room == k && f.hp > 0);
            if (!any) { open[k] = true; h.toast("DOOR OPEN"); for (int i = 0; i < 4; ++i) h.noteIn(i * .08f, h.scale(i + 3, 57), .45f, 150); if (k == 1) chest = true; } }
        if (chest && !chestOpen && std::hypot(4 - px, 16 - pz) < 1) { chestOpen = true; echo = true; lives = std::min(5, lives + 1); h.toast("ECHO FOUND!"); h.note(h.scale(9, 69), .6f, 400); }
        if (boss.alive && room == 2) { boss.t += dt; boss.fl -= dt; boss.pulse = std::max(0.f, boss.pulse - dt * 3); const float sp = .5f + (1 - (float) boss.hp / boss.max) * .6f;
            boss.x = std::sin(boss.t * sp) * 3.5f; boss.z = 25 + std::cos(boss.t * sp * 1.3f) * 2;
            const float dx = px - boss.x, dz = pz - boss.z, d = std::max(.001f, std::hypot(dx, dz)); if (d < 1.3f) hurt(h, dx / d, dz / d); }
        for (auto& o : orbs) { o.x += o.vx * dt; o.z += o.vz * dt; o.life -= dt; if (std::hypot(o.x - px, o.z - pz) < .5f) { o.dead = true; hurt(h, o.vx / 5, o.vz / 5); } if (o.life < 0 || std::fabs(o.x) > 6 || o.z < 20 || o.z > 30) o.dead = true; }
        orbs.erase(std::remove_if(orbs.begin(), orbs.end(), [](const Orb& o) { return o.dead; }), orbs.end());
        if (room == 0) pat = std::clamp((int) std::floor((px + 6) / 3), 0, 3);
        else if (room == 1) { cut = clampf((px + 6) / 12, 0, 1); gate = clampf((pz - 10) / 10, 0, 1); if (h.filt) h.filt(.08f + .92f * cut); }
        if (h.changed(w) || pat != wPat || room != wRoom || echo != wEcho || std::fabs(gate - wGate) > .05f) music(h);
    }
    void draw(Host& h, Pix& p) override {
        p.clear(0); static const char* PN[4] = { "STEPS", "WAVE", "LEAPS", "FALL" };
        for (int k = std::max(0, room - 1); k <= std::min(2, room + 1); ++k) { const float z0 = k * 10.f;
            if (k == 0) for (int i = 0; i < 4; ++i) { const float x0 = -6.f + i * 3; const bool on = room == 0 && pat == i; const float q[4][3] = { { x0, 0, 0 }, { x0 + 3, 0, 0 }, { x0 + 3, 0, 10 }, { x0, 0, 10 } };
                poly3(p, q, 4, on ? ACC : WHITE, on ? .22f : (i % 2 ? .03f : .07f)); float sx, sy; if (qp(x0 + 1.5f, 0, 1.2f, sx, sy)) p.txt(PN[i], sx, sy - 2, 1, on ? ACC : DIM, 1); }
            if (k == 1) { float sx, sy; if (qp(0, 0, 10.9f, sx, sy)) p.txt("< CUTOFF >", sx, sy - 2, 1, DIM, 1); }
            for (int x = -6; x <= 6; x += 2) line3(p, (float) x, 0, z0, (float) x, 0, z0 + 10, WHITE, .12f);
            for (float z = z0; z <= z0 + 10; z += 2) line3(p, -6, 0, z, 6, 0, z, WHITE, .12f); }
        static const float WL[8][4] = { { -6, 0, -6, 30 }, { 6, 0, 6, 30 }, { -6, 30, 6, 30 }, { -6, 0, 6, 0 }, { -6, 10, -1.2f, 10 }, { 1.2f, 10, 6, 10 }, { -6, 20, -1.2f, 20 }, { 1.2f, 20, 6, 20 } }; const float hw = 1.2f;
        for (auto& q : WL) { const bool near = std::max(q[1], q[3]) < pz - 3 && q[1] == q[3];
            if (!near) { const float pts[4][3] = { { q[0], 0, q[1] }, { q[2], 0, q[3] }, { q[2], hw, q[3] }, { q[0], hw, q[1] } }; poly3(p, pts, 4, WHITE, .05f); }
            const float al = near ? .25f : .75f; line3(p, q[0], 0, q[1], q[2], 0, q[3], WHITE, al); line3(p, q[0], hw, q[1], q[2], hw, q[3], WHITE, al); line3(p, q[0], 0, q[1], q[0], hw, q[1], WHITE, al); line3(p, q[2], 0, q[3], q[2], hw, q[3], WHITE, al); }
        for (int k = 0; k < 2; ++k) if (!open[k]) { const float zw = (k + 1) * 10.f; for (float x = -1.2f; x <= 1.21f; x += .6f) line3(p, x, 0, zw, x, hw, zw, ACC); line3(p, -1.2f, hw, zw, 1.2f, hw, zw, ACC); line3(p, -1.2f, hw / 2, zw, 1.2f, hw / 2, zw, ACC); }
        struct E { float z; int kind, i; }; std::vector<E> es;
        for (int i = 0; i < (int) foes.size(); ++i) { const Foe& f = foes[(size_t) i]; if (f.hp > 0 && (f.room == room || (f.room == room + 1 && open[std::min(room, 1)]))) es.push_back({ f.z, 0, i }); }
        if (boss.alive && room >= 1) es.push_back({ boss.z, 1, 0 }); if (chest) es.push_back({ 16, 2, 0 });
        for (int i = 0; i < (int) orbs.size(); ++i) es.push_back({ orbs[(size_t) i].z, 3, i }); es.push_back({ pz, 4, 0 });
        std::sort(es.begin(), es.end(), [](const E& A, const E& B) { return A.z > B.z; });
        for (auto& e : es) {
            if (e.kind == 0) { const Foe& f = foes[(size_t) e.i]; const bool hit = f.fl > 0; line3(p, f.x - .35f, 0, f.z, f.x + .35f, 0, f.z, WHITE, .25f);
                if (f.k == 0) { const float bo = std::max(0.f, std::sin(f.t * 5)) * .4f, sq = std::sin(f.t * 10) * .12f; box(p, f.x, bo + .25f * (1 - sq), f.z, .8f * (1 + sq), .5f * (1 - sq), .8f * (1 + sq), f.t * .5f, hit ? WHITE : ACC, hit ? WHITE : rgb(60, 15, 8)); }
                else { const float fa = std::atan2(px - f.x, pz - f.z); box(p, f.x, .5f, f.z, .4f, .9f, .28f, fa, hit ? ACC : rgb(187, 187, 187)); box(p, f.x, 1.15f, f.z, .36f, .34f, .36f, fa, hit ? WHITE : ACC); } }
            else if (e.kind == 1) { const float y = 1.8f, r = 1.3f + boss.pulse * .2f, c = std::cos(boss.t), s = std::sin(boss.t); static const float V0[6][3] = { { 1, 0, 0 }, { -1, 0, 0 }, { 0, 1, 0 }, { 0, -1, 0 }, { 0, 0, 1 }, { 0, 0, -1 } };
                float V[6][3]; for (int i = 0; i < 6; ++i) { const float x = V0[i][0] * r, yy = V0[i][1] * r, z = V0[i][2] * r; V[i][0] = boss.x + x * c + z * s; V[i][1] = y + yy; V[i][2] = boss.z - x * s + z * c; }
                line3(p, boss.x - 1, 0, boss.z, boss.x + 1, 0, boss.z, WHITE, .25f);
                static const int BE[12][2] = { { 0, 2 }, { 0, 3 }, { 0, 4 }, { 0, 5 }, { 1, 2 }, { 1, 3 }, { 1, 4 }, { 1, 5 }, { 2, 4 }, { 4, 3 }, { 3, 5 }, { 5, 2 } };
                for (auto& q : BE) line3(p, V[q[0]][0], V[q[0]][1], V[q[0]][2], V[q[1]][0], V[q[1]][1], V[q[1]][2], boss.fl > 0 ? WHITE : ACC, 1, 2);
                for (int i = 0; i < 32; ++i) { const float a1 = i / 32.f * TAU, a2 = (i + 1) / 32.f * TAU; auto rr = [&](float k) { return 2.1f + .3f * std::sin(k * 6 + boss.t * 4) + boss.pulse * .4f; };
                    line3(p, boss.x + std::sin(a1) * rr(a1), y, boss.z + std::cos(a1) * rr(a1), boss.x + std::sin(a2) * rr(a2), y, boss.z + std::cos(a2) * rr(a2), WHITE, .4f + boss.pulse * .6f); } }
            else if (e.kind == 2) { box(p, 4, .25f, 16, .8f, .5f, .5f, 0, chestOpen ? DIM : WHITE, rgb(26, 26, 26)); float sx, sy; if (!chestOpen && qp(4, .9f + std::sin(h.T * 4) * .1f, 16, sx, sy)) p.txt("?", sx, sy, 1, ACC, 1); }
            else if (e.kind == 3) { const Orb& o = orbs[(size_t) e.i]; float sx, sy; if (qp(o.x, .9f, o.z, sx, sy)) { const float xs[4] = { sx, sx + 3, sx, sx - 3 }, ys[4] = { sy - 4, sy, sy + 4, sy }; p.poly(xs, ys, 4, ACC); } }
            else if (!(inv > 0 && ((int) (inv * 16)) % 2)) {
                const float a = ang, c = std::cos(a), s = std::sin(a); auto loc = [&](float lx, float lz, float& wx, float& wz) { wx = px + lx * c + lz * s; wz = pz - lx * s + lz * c; };
                line3(p, px - .4f, 0, pz, px + .4f, 0, pz, WHITE, .3f); box(p, px, .45f, pz, .6f, .8f, .4f, a, WHITE); box(p, px, 1.05f, pz, .42f, .4f, .42f, a, WHITE);
                float wx, wz; loc(0, -.3f, wx, wz); line3(p, px, 1.25f, pz, wx, 1.5f, wz, ACC, 1, 2);
                loc(-.42f, .1f, wx, wz); box(p, wx, .5f, wz, .08f, .5f, .4f, a, rgb(187, 187, 187), rgb(17, 17, 17));
                float hx, hz; loc(.38f, .15f, hx, hz); const bool sw = atk > 0; const float rel = sw ? -1.3f + 2.6f * (1 - atk / .25f) : .3f, da = a + rel, ty = sw ? .6f : 1.2f;
                if (sw) for (float r = -1.3f; r <= rel; r += .2f) line3(p, px + std::sin(a + r) * 1.2f, .6f, pz + std::cos(a + r) * 1.2f, px + std::sin(a + r + .2f) * 1.2f, .6f, pz + std::cos(a + r + .2f) * 1.2f, ACC, .7f);
                line3(p, hx, .55f, hz, hx + std::sin(da) * 1.25f, ty, hz + std::cos(da) * 1.25f, WHITE, 1, 2); }
        }
        if (flash > 0) p.rect(0, 0, W, H, ACC, flash * .35f);
        p.txt(roomName(room), W / 2, 6, 1, DIM, 1);
        if (room == 2 && boss.alive) { p.rect(W / 2 - 80, 26, 160, 4, rgb(38, 38, 38)); p.rect(W / 2 - 80, 26, 160.f * boss.hp / boss.max, 4, ACC); p.txt("GIANT VCO", W / 2, 33, 1, DIM, 1); }
        if (beatTxt > 0) p.txt("ON BEAT X2", W / 2, 48, 2, WHITE, 1);
    }
};

// ============================================ BRICKS ============================================
// Each row of bricks is a note (higher up, higher), the scale climbs with the combo; the paddle plays the bass, the
// ball's height opens the part's filter. A: launch, B: slow motion.
struct Bricks : Game {
    const char* name() const override { return "BRICKS"; }
    const char* tag() const override { return "2D"; }
    struct Br { float x, y, w, h; int r, hp; }; std::vector<Br> br; struct P { float x, y, vx, vy, t; Col c; }; std::vector<P> parts; std::vector<std::pair<float, float>> trail;
    int level = 1; float px = 200, pw = 48, bx = 200, by = 193, vx = 0, vy = 0, slow = 0, slowCd = 0, flash = 0, shake = 0; bool stuck = true; Host::Watch w;
    static Col rowCol(int r) { static const Col C6[6] = { ACC, rgb(255, 138, 61), rgb(255, 179, 71), rgb(255, 210, 63), rgb(232, 232, 232), rgb(154, 208, 255) }; return C6[r]; }
    void build(Host& h) { br.clear(); for (int r = 0; r < 6; ++r) for (int c = 0; c < 10; ++c) { if (level > 1 && h.rnd() < .15f) continue; br.push_back({ 21.f + c * 36, 30.f + r * 12, 34, 10, r, level > 2 && r < 2 ? 2 : 1 }); } }
    float speed() const { return 170.f + level * 20; }
    void start(Host& h) override { score = 0; lives = 3; combo = 0; over = won = false; level = 1; px = 200; bx = 200; by = 193; vx = vy = 0; stuck = true; slow = slowCd = flash = shake = 0; parts.clear(); trail.clear(); w = {};
        build(h); h.drone(true, 45); h.arp(0, 0, .35f); h.seq(true, 16, 100, 0); }
    void action(Host& h, int b) override {
        if (over) return; if (b == 1) { if (slowCd <= 0) { slow = 2.5f; slowCd = 7; h.toast("SLOW MO"); } return; }
        if (stuck) { stuck = false; const float a = -PI / 2 + (h.rnd() - .5f) * .7f; vx = std::cos(a) * speed(); vy = std::sin(a) * speed(); }
    }
    bool collide(Host& h) {
        if (bx < 4) { bx = 4; vx = std::fabs(vx); } if (bx > W - 4) { bx = W - 4; vx = -std::fabs(vx); } if (by < 24) { by = 24; vy = std::fabs(vy); }
        if (vy > 0 && by >= 197 && by <= 206 && std::fabs(bx - px) < pw / 2 + 3) {
            vy = -std::fabs(vy); vx += (bx - px) / (pw / 2) * 110; const float sp = speed(), m = std::hypot(vx, vy); vx *= sp / m; vy *= sp / m;
            if (std::fabs(vy) < sp * .35f) { vy = -sp * .35f; vx = (vx < 0 ? -1.f : 1.f) * std::sqrt(sp * sp - vy * vy); }
            h.note(h.keyRoot(45) + (combo > 4 ? 7 : 0), .8f, 220); combo = 0; }
        if (by > H - 16) { --lives; flash = 1; combo = 0; stuck = true; h.note(h.keyRoot(33), .7f, 250); if (lives <= 0) { over = true; h.drone(false); h.seq(false); } return true; }
        for (size_t i = 0; i < br.size(); ++i) { Br& b = br[i];
            if (bx > b.x - 2 && bx < b.x + b.w + 2 && by > b.y - 2 && by < b.y + b.h + 2) {
                const float ox = std::min(bx - (b.x - 2), b.x + b.w + 2 - bx), oy = std::min(by - (b.y - 2), b.y + b.h + 2 - by); if (ox < oy) vx = -vx; else vy = -vy;
                --b.hp; shake = .12f;
                if (b.hp <= 0) { ++combo; score += 10 * combo; h.note(h.scale(5 - b.r + combo / 3 * 2, 57), .75f, 250);
                    for (int k = 0; k < 10; ++k) parts.push_back({ b.x + b.w / 2, b.y + b.h / 2, (h.rnd() - .5f) * 120, (h.rnd() - .8f) * 100, .6f, rowCol(b.r) }); br.erase(br.begin() + (long) i); }
                else h.note(h.scale(5 - b.r, 45), .55f, 120);
                if (br.empty()) { ++level; build(h); stuck = true; h.toast("LEVEL " + std::to_string(level)); for (int j = 0; j < 4; ++j) h.noteIn(j * .09f, h.scale(j * 2, 57), .5f, 150); }
                return true; } }
        return false;
    }
    void update(Host& h, float dt) override {
        if (over) return;
        px = clampf(px + h.steer * 70 + h.jx * 280 * dt, pw / 2, W - pw / 2); slow -= dt; slowCd -= dt; flash = std::max(0.f, flash - dt * 2.5f); shake = std::max(0.f, shake - dt);
        if (stuck) { bx = px; by = 193; } else { const float sd = dt * (slow > 0 ? .45f : 1); for (int i = 0; i < 4; ++i) { bx += vx * sd / 4; by += vy * sd / 4; if (collide(h)) break; } }
        trail.insert(trail.begin(), { bx, by }); if (trail.size() > 8) trail.pop_back();
        for (auto& q : parts) { q.x += q.vx * dt; q.y += q.vy * dt; q.vy += 200 * dt; q.t -= dt; } parts.erase(std::remove_if(parts.begin(), parts.end(), [](const P& q) { return q.t <= 0; }), parts.end());
        if (h.filt) h.filt(.1f + .85f * clampf(1 - (by - 20) / 190, 0, 1));
        if (h.changed(w)) h.arp(0, 0, .35f);
    }
    void draw(Host& h, Pix& p) override {
        p.clear(rgb(11, 11, 16)); for (int x = 0; x < W; x += 20) p.rect((float) x, 22, 1, 190, rgb(21, 21, 29)); for (int y = 22; y < 212; y += 20) p.rect(0, (float) y, W, 1, rgb(21, 21, 29));
        const float sx = shake > 0 ? std::round((h.rnd() - .5f) * 3) : 0;
        for (auto& b : br) { p.rect(b.x + sx, b.y, b.w, b.h, b.hp > 1 ? rgb(58, 58, 68) : rowCol(b.r)); p.rect(b.x + sx, b.y, b.w, 2, WHITE, .35f); p.rect(b.x + sx, b.y + b.h - 2, b.w, 2, 0, .3f); if (b.hp > 1) p.frame(b.x + sx, b.y, b.w, b.h, rowCol(b.r)); }
        for (size_t i = 0; i < trail.size(); ++i) p.rect(std::round(trail[i].first) - 2, std::round(trail[i].second) - 2, 4, 4, ACC, .5f - i * .06f);
        p.rect(std::round(bx) - 2, std::round(by) - 2, 5, 5, WHITE);
        const float x0 = std::round(px - pw / 2); p.rect(x0, 200, pw, 6, rgb(216, 216, 220)); p.rect(x0 + 4, 202, pw - 8, 2, ACC); p.rect(x0, 200, pw, 1, WHITE);
        for (auto& q : parts) p.rect(std::round(q.x), std::round(q.y), 2, 2, q.c, q.t / .6f);
        if (flash > 0) p.rect(0, 0, W, H, ACC, flash * .35f);
        p.txt("LEVEL " + std::to_string(level), W / 2, 6, 1, DIM, 1);
    }
};

// ============================================ SIMON ============================================
// 16 pads (the Polycraft's 16 lit buttons): the synth plays a sequence that grows, play it back. Each pad is a note;
// each level opens the filter a little more. Joystick: the cursor, A: play the pad, B: listen again.
struct Simon : Game {
    const char* name() const override { return "SIMON"; }
    const char* tag() const override { return "2D"; }
    static constexpr float X0 = 118, Y0 = 28, S = 41;
    std::vector<int> sq; int idx = 0, phase = 0, lit = -1, cur = 5, level = 0, fail = -1; float t = .8f, litT = 0, mvT = 0, acc = 0;   // phase 0 wait, 1 show, 2 input
    static Col hue(int i, float l) { const float hh = std::fmod(i * 22.5f + 10, 360.f) / 60, c = (1 - std::fabs(2 * l - 1)) * .85f, x = c * (1 - std::fabs(std::fmod(hh, 2.f) - 1)), m = l - c / 2;
        float r = 0, g = 0, b = 0; const int k = (int) hh; if (k == 0) { r = c; g = x; } else if (k == 1) { r = x; g = c; } else if (k == 2) { g = c; b = x; } else if (k == 3) { g = x; b = c; } else if (k == 4) { r = x; b = c; } else { r = c; b = x; }
        return rgb((int) ((r + m) * 255), (int) ((g + m) * 255), (int) ((b + m) * 255)); }
    void start(Host& h) override { score = 0; lives = 1; combo = 0; over = won = false; sq.clear(); idx = 0; phase = 0; t = .8f; lit = -1; litT = 0; cur = 5; level = 0; fail = -1; mvT = acc = 0; h.drone(false); }
    float speed() const { return std::max(.2f, .55f - level * .02f); }
    void light(Host& h, int i, float dur) { lit = i; litT = dur; h.note(h.scale(i, 45), .7f, (int) ((dur + .1f) * 1000)); }
    void press(Host& h, int i) {
        if (phase != 2 || over) return; cur = i; light(h, i, .22f);
        if (sq[(size_t) idx] == i) { ++idx; score += 5; if (idx >= (int) sq.size()) { score += 10 * level; phase = 0; t = .8f; h.toast("LEVEL " + std::to_string(level + 1)); } }
        else { fail = i; over = true; h.note(h.keyRoot(33), .8f, 400); }
    }
    void action(Host& h, int b) override { if (over) return; if (b == 1) { if (phase == 2) { phase = 1; idx = 0; t = .4f; } return; } press(h, cur); }
    void tap(Host& h, float x, float y) override { const int c = (int) std::floor((x - X0) / (S + 3)), r = (int) std::floor((y - Y0) / (S + 3)); if (c >= 0 && c < 4 && r >= 0 && r < 4) press(h, r * 4 + c); }
    void update(Host& h, float dt) override {
        if (over) return;
        auto mv = [&](int dx, int dy) { const int c = (cur % 4 + dx + 4) % 4, r = (cur / 4 + dy + 4) % 4; cur = r * 4 + c; };
        acc += h.steer; while (acc > .4f) { acc -= .4f; mv(1, 0); } while (acc < -.4f) { acc += .4f; mv(-1, 0); }
        mvT -= dt; if ((h.ix || h.iy) && mvT <= 0) { mv(h.ix, -h.iy); mvT = .2f; } if (!h.ix && !h.iy) mvT = 0;
        litT -= dt; if (litT <= 0) lit = -1; t -= dt;
        if (phase == 0 && t <= 0) { sq.push_back((int) (h.rnd() * 16) % 16); level = (int) sq.size(); phase = 1; idx = 0; t = .6f; }
        else if (phase == 1 && t <= 0) { if (idx < (int) sq.size()) { light(h, sq[(size_t) idx], speed() * .75f); ++idx; t = speed(); } else { phase = 2; idx = 0; } }
        if (h.filt) h.filt(clampf(.25f + level * .05f, 0, 1));
    }
    void draw(Host& h, Pix& p) override {
        (void) h; p.clear(rgb(8, 8, 11)); const float SZ = 4 * (S + 3); p.rect(X0 - 10, Y0 - 10, SZ + 17, SZ + 17, rgb(22, 22, 27)); p.frame(X0 - 10, Y0 - 10, SZ + 17, SZ + 17, rgb(44, 44, 51));
        for (int i = 0; i < 16; ++i) { const float x = X0 + (i % 4) * (S + 3), y = Y0 + (i / 4) * (S + 3); const bool on = lit == i;
            if (on) p.rect(x - 4, y - 4, S + 8, S + 8, hue(i, .6f), .35f);
            p.rect(x, y, S, S, hue(i, on ? .66f : .2f)); p.rect(x, y, S, 3, hue(i, on ? .88f : .3f)); p.rect(x, y + S - 3, S, 3, 0, .35f);
            if (over && fail == i) p.frame(x, y, S, S, WHITE); if (cur == i && !over) { p.frame(x - 2, y - 2, S + 4, S + 4, WHITE); p.frame(x - 1, y - 1, S + 2, S + 2, WHITE); } }
        p.txt("LEVEL", 52, 70, 1, DIM, 1); p.txt(std::to_string(level), 52, 82, 3, WHITE, 1);
        p.txt(phase == 1 ? "WATCH" : phase == 2 ? "YOUR TURN" : "GET READY", W - 54, 74, 1, phase == 2 ? ACC : WHITE, 1);
        if (phase == 2) p.txt(std::to_string(idx) + "/" + std::to_string(sq.size()), W - 54, 88, 1, DIM, 1);
        for (int i = 0; i < std::min((int) sq.size(), 24); ++i) p.rect(W - 86.f + (i % 8) * 8, 110.f + (i / 8) * 8, 5, 5, i < idx && phase == 2 ? ACC : rgb(51, 51, 51));
    }
    void hud(Host&, Pix& p) override { p.txt("SIMON", 6, 6); p.txt("SCORE " + std::to_string(score), W - 6, 6, 1, WHITE, 2); }
};

// ============================================ EAR TRAINER ============================================
// The synth plays two notes, one after the other then together: which interval? The harder ones come with the rounds.
// Joystick: the choice, A: answer, B: listen again.
struct EarTrainer : Game {
    const char* name() const override { return "EAR TRAINER"; }
    const char* tag() const override { return "2D"; }
    static const char* ivl(int s) { static const char* N[13] = { "", "MIN 2ND", "MAJ 2ND", "MIN 3RD", "MAJ 3RD", "4TH", "TRITONE", "5TH", "MIN 6TH", "MAJ 6TH", "MIN 7TH", "MAJ 7TH", "OCTAVE" }; return N[std::clamp(s, 0, 12)]; }
    int opts[4] {}, ans = 12, root = 57, cur = 0, picked = -1, streak = 0, round = 0, state = 0; float t = .4f, hl = 0, mvT = 0, acc = 0;   // state 0 listen, 1 answer, 2 result
    void newRound(Host& h) {
        static const int ORD[12] = { 12, 7, 4, 3, 5, 9, 2, 10, 8, 11, 1, 6 }; const int lv = std::min(12, 4 + round / 3); int n = 0;
        while (n < 4) { const int v = ORD[(int) (h.rnd() * lv) % lv]; bool dup = false; for (int i = 0; i < n; ++i) dup = dup || opts[i] == v; if (!dup) opts[n++] = v; }
        ans = opts[(int) (h.rnd() * 4) % 4]; root = h.keyRoot(54); state = 0; picked = -1; t = .4f; ++round;
    }
    void start(Host& h) override { score = 0; lives = 3; combo = 0; over = won = false; streak = 0; round = 0; cur = 0; mvT = acc = 0; h.drone(false); newRound(h); }
    void play(Host& h) { h.note(root, .7f, 550); h.noteIn(.6f, root + ans, .7f, 550); h.noteIn(1.25f, root, .5f, 900); h.noteIn(1.25f, root + ans, .5f, 900); hl = 2.1f; }
    void pick(Host& h, int i) {
        if (state != 1 || over) return; picked = i;
        if (opts[i] == ans) { ++streak; score += 10 * streak; h.note(root + 12, .5f, 200); }
        else { --lives; streak = 0; h.note(h.keyRoot(33), .7f, 300); if (lives <= 0) over = true; }
        state = 2; t = 1.8f;
    }
    void action(Host& h, int b) override { if (over) return; if (b == 1) { play(h); return; } pick(h, cur); }
    static void boxXY(int i, float& x, float& y) { x = 42.f + (i % 2) * 166; y = 132.f + (i / 2) * 34; }
    void tap(Host& h, float x, float y) override { for (int i = 0; i < 4; ++i) { float bx, by; boxXY(i, bx, by); if (x > bx && x < bx + 150 && y > by && y < by + 26) { if (cur == i) pick(h, i); else cur = i; } } }
    void update(Host& h, float dt) override {
        if (over) return;
        acc += h.steer; while (acc > .4f) { acc -= .4f; cur = (cur + 1) % 4; } while (acc < -.4f) { acc += .4f; cur = (cur + 3) % 4; }
        mvT -= dt; if ((h.ix || h.iy) && mvT <= 0) { if (h.ix) cur = cur % 2 == 0 ? cur + 1 : cur - 1; else cur = (cur + 2) % 4; mvT = .25f; } if (!h.ix && !h.iy) mvT = 0;
        t -= dt; hl -= dt;
        if (state == 0 && t <= 0) { play(h); state = 1; } else if (state == 2 && t <= 0) newRound(h);
    }
    void draw(Host& h, Pix& p) override {
        (void) h; p.clear(rgb(10, 10, 13)); static const int WK[7] = { 0, 2, 4, 5, 7, 9, 11 }; auto white = [&](int n) { for (int k : WK) if (n % 12 == k) return true; return false; };
        const int base = root - root % 12; float kx[25]; bool kw[25]; int wi = 0;
        for (int n = 0; n < 25; ++n) if (white(n)) { kx[n] = 42.f + wi * 21; kw[n] = true; ++wi; }
        for (int n = 0; n < 25; ++n) if (!white(n)) { kx[n] = kx[n - 1] + 14; kw[n] = false; }
        const int hr = root - base, ht = root + ans - base; const bool show = state == 2, good = picked >= 0 && opts[picked] == ans; const Col tc = good ? rgb(107, 227, 138) : rgb(255, 210, 63);
        const bool pulse = hl > 0 && !show && (hl > 1.5f || hl <= .9f);
        for (int n = 0; n < 25; ++n) if (kw[n]) { Col c = rgb(232, 232, 232); if (n == hr) c = pulse ? rgb(255, 154, 122) : ACC; if (show && n == ht) c = tc; p.rect(kx[n], 30, 20, 64, c); p.rect(kx[n], 92, 20, 2, rgb(138, 138, 138)); }
        for (int n = 0; n < 25; ++n) if (!kw[n]) { Col c = rgb(20, 20, 20); if (n == hr) c = ACC; if (show && n == ht) c = tc; p.rect(kx[n], 30, 13, 38, c); }
        static const char* NN[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }; auto nm = [&](int m) { return std::string(NN[m % 12]) + std::to_string(m / 12 - 1); };
        auto lx = [&](int n) { return kx[n] + (kw[n] ? 10 : 6); };
        p.txt(nm(root), lx(hr), 98, 1, ACC, 1); if (show && ht >= 0 && ht < 25) p.txt(nm(root + ans), lx(ht), 107, 1, tc, 1);
        p.txt(show ? (good ? std::string("CORRECT!") : std::string("IT WAS ") + ivl(ans)) : std::string("WHAT INTERVAL?"), W / 2, 119, 1, show ? tc : WHITE, 1);
        for (int i = 0; i < 4; ++i) { float bx, by; boxXY(i, bx, by); const bool sel = cur == i; Col bc = sel ? WHITE : rgb(51, 51, 51);
            if (show && opts[i] == ans) bc = rgb(107, 227, 138); else if (show && i == picked) bc = ACC;
            p.rect(bx, by, 150, 26, sel ? rgb(30, 30, 38) : rgb(19, 19, 23)); p.frame(bx, by, 150, 26, bc); p.txt(ivl(opts[i]), bx + 75, by + 10, 1, WHITE, 1); }
        p.txt("STREAK " + std::to_string(streak), 42, 203, 1, DIM);
    }
    void hud(Host&, Pix& p) override { p.txt("EAR TRAINER", 6, 6); p.txt("SCORE " + std::to_string(score) + "  LIVES " + std::to_string(lives), W - 6, 6, 1, WHITE, 2); }
};

// ============================================ SNAKE ============================================
// The snake is the sequence: it moves on the box's 8ths (16ths past 14 notes) and each part of its body plays its
// note in a loop on the step player. Each note eaten (higher up the screen) joins the loop.
struct Snake : Game {
    const char* name() const override { return "SNAKE"; }
    const char* tag() const override { return "2D"; }
    static constexpr int CS = 16, COLS = 25, ROWS = 12, OY = 20;
    struct Pt { int x, y; }; std::vector<Pt> body; std::vector<int> notes; Pt apple { 0, 0 }; int appleN = 60; int dir[2] { 1, 0 }, ndir[2] { 1, 0 }, lastStep = -1, play = -1; float pf = 0, tAcc = 0;
    Host::Watch w; size_t wLen = 0; bool wFast = false;
    bool fast() const { return body.size() > 14; }
    void spawn(Host& h) { for (int k = 0; k < 400; ++k) { const int x = (int) (h.rnd() * COLS) % COLS, y = (int) (h.rnd() * ROWS) % ROWS; bool on = false; for (auto& b : body) on = on || (b.x == x && b.y == y); if (!on) { apple = { x, y }; appleN = ROWS - 1 - y; return; } } }
    void start(Host& h) override { score = 0; lives = 1; combo = 0; over = won = false; body = { { 7, 6 }, { 6, 6 }, { 5, 6 } }; notes = { 4, 2, 0 }; dir[0] = ndir[0] = 1; dir[1] = ndir[1] = 0; lastStep = -1; play = -1; pf = tAcc = 0; w = {}; wLen = 0;
        spawn(h); h.drone(false); write(h); }
    void write(Host& h) {   // the loop: one note per part of the body, on 8ths (16ths when fast), at most 32 steps
        const int per = fast() ? 1 : 2, n = std::min((int) notes.size(), 32 / per), len = std::max(2, n * per);
        for (int s = 0; s < 32; ++s) { const bool on = s % per == 0 && s / per < n; h.cell(s, 0, on ? h.out(h.scale(notes[(size_t) (s / per)], 45)) : 0, on ? .6f : 0); }
        h.seq(true, len, 160, 0); wLen = notes.size(); wFast = fast();
    }
    void turn(int t) { const int dx = dir[0], dy = dir[1]; if (t > 0) { ndir[0] = -dy; ndir[1] = dx; } else { ndir[0] = dy; ndir[1] = -dx; } }
    void setDir(int x, int y) { if (x == -dir[0] && y == -dir[1]) return; ndir[0] = x; ndir[1] = y; }
    void action(Host&, int b) override { if (!over) turn(b == 0 ? -1 : 1); }
    void tap(Host&, float x, float y) override { const float dx = x - (body[0].x * CS + 8), dy = y - (OY + body[0].y * CS + 8); if (std::fabs(dx) > std::fabs(dy)) setDir(dx > 0 ? 1 : -1, 0); else setDir(0, dy > 0 ? 1 : -1); }
    void stepMove(Host& h) {
        dir[0] = ndir[0]; dir[1] = ndir[1]; const int nx = body[0].x + dir[0], ny = body[0].y + dir[1];
        bool hit = nx < 0 || ny < 0 || nx >= COLS || ny >= ROWS; for (size_t k = 0; k + 1 < body.size(); ++k) hit = hit || (body[k].x == nx && body[k].y == ny);
        if (hit) { over = true; h.seq(false); h.note(h.keyRoot(33), .8f, 300); return; }
        body.insert(body.begin(), { nx, ny });
        if (apple.x == nx && apple.y == ny) { notes.insert(notes.begin(), appleN); score += 10 * (int) body.size(); spawn(h); } else body.pop_back();
    }
    void update(Host& h, float dt) override {
        if (over) return;
        if (h.ix) setDir(h.ix, 0); else if (h.iy) setDir(0, -h.iy);
        tAcc += h.steer; if (tAcc > .5f) { tAcc = 0; turn(1); } if (tAcc < -.5f) { tAcc = 0; turn(-1); }
        const int st = h.step();
        if (st >= 0 && st != lastStep) { lastStep = st; const int per = fast() ? 1 : 2; if (st % per == 0) { play = st / per; pf = 1; stepMove(h); } }
        pf = std::max(0.f, pf - dt * 5);
        if (h.changed(w) || notes.size() != wLen || fast() != wFast) write(h);
    }
    void draw(Host& h, Pix& p) override {
        p.clear(rgb(7, 9, 11)); p.rect(0, OY, COLS * CS, ROWS * CS, rgb(15, 20, 24));
        for (int x = 0; x < COLS; ++x) for (int y = 0; y < ROWS; ++y) p.rect(x * CS + 7.f, OY + y * CS + 7.f, 2, 2, rgb(27, 35, 43));
        static const char* NOTE[] = { "...ww.", "...w.w", "...w.w", "...w..", "...w..", ".www..", "wwww..", ".ww..." };
        const float ax = apple.x * CS, ay = OY + apple.y * CS; p.ellipseF(ax + 8, ay + 8, 9 + std::sin(h.T * 6), 9 + std::sin(h.T * 6), rgb(255, 210, 63), .18f);
        p.spr(NOTE, 8, ax + 5, ay + 4, [](char) { return WHITE; }, 1, false, false);
        static const char* NN[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }; const int an = h.scale(appleN, 45);
        p.txt(std::string(NN[an % 12]) + std::to_string(an / 12 - 1), ax + 8, std::max(OY + 1.f, ay - 7), 1, rgb(255, 210, 63), 1);
        const int L = (int) body.size();
        for (int k = L - 1; k >= 0; --k) { const float x = body[(size_t) k].x * CS, y = OY + body[(size_t) k].y * CS, t = (float) k / L; const bool hot = k == play && pf > 0;
            p.rect(x + 1, y + 1, CS - 2, CS - 2, hot ? WHITE : rgb(255, (int) (90 + t * 110), (int) (54 + t * 120))); p.rect(x + 1, y + 1, CS - 2, 2, WHITE, .28f); p.rect(x + 1, y + CS - 3, CS - 2, 2, 0, .25f);
            if (k == 0) { const float cx = x + 8 + dir[0] * 2, cy = y + 8 + dir[1] * 2; p.rect(cx - dir[1] * 3 - 1, cy + dir[0] * 3 - 1, 2, 2, 0); p.rect(cx + dir[1] * 3 - 1, cy - dir[0] * 3 - 1, 2, 2, 0); } }
    }
    void hud(Host&, Pix& p) override { p.txt("SNAKE", 6, 6); p.txt("SCORE " + std::to_string(score), W - 6, 6, 1, WHITE, 2); p.txt("LOOP " + std::to_string(notes.size()) + " NOTES", W / 2, 6, 1, DIM, 1); }
};

// ============================================ FILTER RIDER ============================================
// Surf a cave shaped like an oscilloscope trace: your height is the part's cutoff. Don't touch the walls, catch the
// orbs (a note each, by their height). The cave narrows and speeds up.
struct FilterRider : Game {
    const char* name() const override { return "FILTER RIDER"; }
    const char* tag() const override { return "2D"; }
    struct Orb { float x, y; bool got; }; std::vector<Orb> orbs; std::vector<float> trail;
    float y = 118, vy = 0, dist = 0, speed = 80, next = 120, flash = 0, inv = 0, dsc = 0; Host::Watch w;
    float gap() const { return std::max(64.f, 130 - dist * .012f); }
    float mid(float wx) const { return 118 + 34 * std::sin(wx * .011f) + 18 * std::sin(wx * .031f + 1.3f) + 8 * std::sin(wx * .07f + 2); }
    void bounds(float wx, float& t, float& b) const { const float m = mid(wx), g = gap() / 2; t = m - g; b = m + g; }
    void start(Host& h) override { score = 0; lives = 3; combo = 0; over = won = false; y = 118; vy = 0; dist = 0; speed = 80; next = 120; flash = inv = dsc = 0; orbs.clear(); trail.clear(); w = {};
        h.drone(true, 41); h.arp(0, 0, .35f); h.seq(true, 16, 100, 0); }
    void action(Host&, int b) override { if (!over) vy = b == 0 ? -150.f : 150.f; }
    void update(Host& h, float dt) override {
        if (over) return;
        speed = std::min(200.f, 80 + dist * .01f); const float dx = speed * dt; dist += dx;
        vy += (-h.jy * 170 - vy) * std::min(1.f, dt * 6); y = clampf(y + vy * dt - h.steer * 40, 22, 210);
        float tp, bt; bounds(dist + 80, tp, bt); inv -= dt; flash = std::max(0.f, flash - dt * 2.5f);
        if ((y < tp + 3 || y > bt - 3) && inv <= 0) { --lives; inv = 1.2f; flash = 1; combo = 0; h.note(h.keyRoot(33), .7f, 250); y = (tp + bt) / 2; vy = 0; if (lives <= 0) { over = true; h.drone(false); h.seq(false); return; } }
        next -= dx; if (next <= 0) { next = 90 + h.rnd() * 80; float t2, b2; const float ox = dist + W + 10; bounds(ox, t2, b2); orbs.push_back({ ox, t2 + 10 + h.rnd() * std::max(4.f, b2 - t2 - 20), false }); }
        for (auto& o : orbs) if (!o.got && std::fabs(o.x - (dist + 80)) < 8 && std::fabs(o.y - y) < 9) { o.got = true; ++combo; score += 10 * combo; h.note(h.scale(std::max(0, (int) std::lround((210 - o.y) / 14)), 45), .8f, 300); }
        orbs.erase(std::remove_if(orbs.begin(), orbs.end(), [&](const Orb& o) { return o.got || o.x <= dist - 20; }), orbs.end());
        dsc += dx; while (dsc >= 50) { dsc -= 50; ++score; }
        trail.insert(trail.begin(), y); if (trail.size() > 24) trail.pop_back();
        if (h.filt) h.filt(clampf(1 - (y - 22) / 188, 0, 1));
        if (h.changed(w)) h.arp(0, 0, .35f);
    }
    void draw(Host& h, Pix& p) override {
        p.clear(rgb(5, 8, 7)); const float off = std::fmod(dist, 40.f);
        for (float x = -off; x < W; x += 40) p.rect(std::round(x), 20, 1, 192, rgb(14, 26, 20)); for (int yy = 20; yy < 212; yy += 24) p.rect(0, (float) yy, W, 1, rgb(14, 26, 20));
        float tx[101], ty[101], bx[101], byv[101];
        for (int i = 0; i <= 100; ++i) { const float x = i * 4.f; float t, b; bounds(dist + x, t, b); tx[i] = bx[i] = x; ty[i] = t; byv[i] = b; }
        for (int i = 0; i < 100; ++i) { p.rect(tx[i], 0, 4, ty[i], rgb(12, 32, 23)); p.rect(bx[i], byv[i], 4, H - byv[i], rgb(12, 32, 23)); }
        for (int o = -1; o <= 1; ++o) { float y1[101], y2[101]; for (int i = 0; i <= 100; ++i) { y1[i] = ty[i] + o; y2[i] = byv[i] + o; } p.polyline(tx, y1, 101, rgb(120, 255, 170), o ? .22f : 1); p.polyline(bx, y2, 101, rgb(120, 255, 170), o ? .22f : 1); }
        p.polyline(tx, ty, 101, rgb(125, 255, 176)); p.polyline(bx, byv, 101, rgb(125, 255, 176));
        for (auto& o : orbs) { const float x = o.x - dist, q = 1 + std::sin(h.T * 6 + o.x) * .5f; p.ellipseF(x, o.y, 7 + q, 7 + q, ACC, .25f); p.ellipseF(x, o.y, 3.5f, 3.5f, ACC); p.rect(std::round(x) - 1, std::round(o.y) - 1, 2, 2, WHITE); }
        for (size_t i = 1; i < trail.size(); ++i) p.line(80.f - (i - 1) * 3, trail[i - 1], 80.f - i * 3, trail[i], WHITE, .5f);
        if (!(inv > 0 && ((int) (inv * 16)) % 2)) { const float yy = std::round(y); p.rect(75, yy - 1, 11, 3, WHITE); p.rect(78, yy - 5, 5, 4, WHITE); p.rect(86, yy, 3, 1, ACC); p.rect(73, yy + 2, 14, 1, ACC); p.rect(81, yy - 4, 1, 1, 0); }
        p.txt(std::to_string((int) std::lround(100 * clampf(1 - (y - 22) / 188, 0, 1))) + "%", 96, std::round(y) - 3, 1, rgb(125, 255, 176));
        if (flash > 0) p.rect(0, 0, W, H, ACC, flash * .35f);
        p.txt("CUTOFF", W / 2, 6, 1, DIM, 1);
    }
};

// ============================================ ORBITS ============================================
// Planets on 7 orbits round a sun; each orbit is a note (inner = higher), a planet crossing the line in front plays it.
// The inner ones go faster: rhythms that hardly ever repeat. It changes by itself (planets come and go, the mood moves).
// Joystick left / right: speed, up / down: brightness (the part's filter). A: add a planet, B: next mood.
struct Orbits : Game {
    const char* name() const override { return "ORBITS"; }
    const char* tag() const override { return "GEN"; }
    bool ambient() const override { return true; }
    static constexpr int NR = 7; static constexpr float CY = H / 2 - 12;
    struct Pl { int ring; float a, sz, v, fl; }; std::vector<Pl> pl; struct Rp { int ring; float t; }; std::vector<Rp> rips; float flashR[NR] {}; std::vector<std::array<float, 3>> stars;
    int mood = 0; float speed = 1, bright = .55f, tt = 0, evo = 10;
    static float rad(int i) { return 22.f + i * 15; }
    int note(Host& h, int i) const { return h.mnote(mood, NR - 1 - i, 48); }
    void add(Host& h, bool quiet) { if (pl.size() >= 10) return; const int ring = (int) (h.rnd() * NR) % NR;
        pl.push_back({ ring, h.rnd() * TAU, 2.5f + h.rnd() * 3, (.9f + h.rnd() * .2f) * 2.2f / std::pow(rad(ring) / 22, .8f) * (h.rnd() < .2f ? -1.f : 1.f), 0 });
        if (!quiet) h.note(note(h, ring) + 12, .35f, 1500); }
    void setMood(Host& h, int m) { mood = ((m % 4) + 4) % 4; h.toast(std::string("MOOD: ") + Host::moodName(mood)); }
    void start(Host& h) override { score = 0; lives = 0; combo = 0; over = won = false; mood = 0; speed = 1; bright = .55f; tt = 0; evo = 10; pl.clear(); rips.clear(); std::fill(flashR, flashR + NR, 0.f);
        stars.clear(); for (int i = 0; i < 70; ++i) stars.push_back({ h.rnd() * W, h.rnd() * H, h.rnd() * TAU }); for (int i = 0; i < 4; ++i) add(h, true);
        h.drone(true, 36); }
    void action(Host& h, int b) override { if (b == 1) setMood(h, mood + 1); else add(h, false); }
    void update(Host& h, float dt) override {
        speed = clampf(speed + h.steer * .6f + h.jx * .6f * dt, .2f, 2.5f); bright = clampf(bright + h.jy * .3f * dt, 0, 1);
        const float sd = dt * speed; tt += sd;
        for (auto& q : pl) { const int k0 = (int) std::floor((q.a - PI / 2) / TAU); q.a += q.v * sd * .35f; const int k1 = (int) std::floor((q.a - PI / 2) / TAU); q.fl -= dt;
            if (k0 != k1) { q.fl = .6f; flashR[q.ring] = 1; rips.push_back({ q.ring, 0 }); h.note(note(h, q.ring), .15f + q.sz * .08f, (int) ((2 + q.sz * .4f) * 1000)); } }
        for (auto& f : flashR) f = std::max(0.f, f - dt * 1.2f);
        for (auto& r : rips) r.t += dt; rips.erase(std::remove_if(rips.begin(), rips.end(), [](const Rp& r) { return r.t >= 1.5f; }), rips.end());
        evo -= dt; if (evo <= 0) { evo = 12 + h.rnd() * 12; const float r = h.rnd();
            if (r < .4f && pl.size() < 9) add(h, false); else if (r < .7f && pl.size() > 3) pl.erase(pl.begin() + (long) ((int) (h.rnd() * pl.size()) % (int) pl.size()));
            else if (r < .85f) setMood(h, mood + 1 + (int) (h.rnd() * 2)); else if (!pl.empty()) { auto& q = pl[(size_t) ((int) (h.rnd() * pl.size()) % (int) pl.size())]; q.ring = std::clamp(q.ring + (h.rnd() < .5f ? -1 : 1), 0, NR - 1); } }
        if (h.filt) h.filt(bright * (1 + .12f * std::sin(tt * .5f)));
    }
    void pos(int ring, float a, float& x, float& y, float& d) const { const float r = rad(ring); x = W / 2 + r * std::cos(a) * 1.25f; y = CY + 4 + r * std::sin(a) * .42f; d = std::sin(a); }
    void draw(Host& h, Pix& p) override {
        p.clear(0); for (auto& s : stars) p.put((int) s[0], (int) s[1], WHITE, .15f + .25f * (.5f + .5f * std::sin(h.T * .8f + s[2])));
        p.line(W / 2, CY + 14, W / 2, CY + 60, ACC, .25f);
        for (int i = 0; i < NR; ++i) { const float f = flashR[i]; p.ellipse(W / 2, CY + 4, rad(i) * 1.25f, rad(i) * .42f, f > 0 ? rgb(255, 255 - (int) (f * 165), 255 - (int) (f * 200)) : WHITE, f > 0 ? .25f + f * .6f : .16f); }
        for (auto& r : rips) { float x, y, d; pos(r.ring, PI / 2, x, y, d); const float k = r.t / 1.5f; p.ellipse(x, y, 4 + k * 30, (4 + k * 30) * .42f, ACC, 1 - k); }
        auto drawP = [&](const Pl& q) { float x, y, d; pos(q.ring, q.a, x, y, d); const float s = q.sz * (.85f + .3f * d); p.ellipseF(x, y, s, s, q.fl > 0 ? ACC : 0); p.ellipse(x, y, s, s, q.fl > 0 ? WHITE : WHITE, q.fl > 0 ? 1 : .55f + .45f * d); };
        for (auto& q : pl) if (std::sin(q.a) < 0) drawP(q);
        const float sr = 10 + 2 * std::sin(h.T * 1.3f); p.ellipseF(W / 2, CY + 4, sr + 8, sr + 8, ACC, .18f); p.ellipseF(W / 2, CY + 4, sr, sr, 0); p.ellipse(W / 2, CY + 4, sr, sr, ACC);
        for (auto& q : pl) if (std::sin(q.a) >= 0) drawP(q);
    }
    void hud(Host&, Pix& p) override { p.txt("ORBITS", 6, 6); p.txt(std::string("MOOD ") + Host::moodName(mood), W - 6, 6, 1, WHITE, 2); p.txt("PLANETS " + std::to_string(pl.size()), W / 2, 6, 1, DIM, 1); }
};

// ============================================ RAIN POND ============================================
// Rain on a pond: each drop plays a note by where it falls, its ripples ring the tuned lily pads they reach; a fish
// comes up now and then. The weather changes by itself (CLEAR, DRIZZLE, SHOWER, STORM with lightning). Joystick left /
// right: how much rain, up / down: brightness. A: throw a stone, B: next mood.
struct RainPond : Game {
    const char* name() const override { return "RAIN POND"; }
    const char* tag() const override { return "GEN"; }
    bool ambient() const override { return true; }
    static constexpr float RX = 175, RY = 66, PY = 138;
    struct Drop { float u, v, t; bool big, done; }; struct Rip { float u, v, t, amp; int hit; }; struct Pad { float a, r, s; int deg; float fl; }; struct Stk { float x, y, l; };
    std::vector<Drop> drops; std::vector<Rip> rips; std::vector<Pad> pads; std::vector<Stk> streaks;
    int mood = 1, wx = 1; float density = .6f, bright = .6f, wxT = 25, accR = 0, flash = 0, thT = 6, fishT = 0, fishNext = 12, fishUp = 0;
    static const char* wName(int i) { static const char* N[4] = { "CLEAR", "DRIZZLE", "SHOWER", "STORM" }; return N[i]; }
    static float wMul(int i) { static const float M[4] = { .15f, .5f, 1, 1.9f }; return M[i]; }
    void start(Host& h) override {
        score = 0; lives = 0; combo = 0; over = won = false; mood = 1; wx = 1; density = .6f; bright = .6f; wxT = 25; accR = 0; flash = 0; thT = 6; fishT = 0; fishNext = 12; fishUp = 0;
        drops.clear(); rips.clear(); streaks.clear(); pads.clear(); for (int i = 0; i < 5; ++i) pads.push_back({ i / 5.f * TAU + h.rnd(), .35f + h.rnd() * .45f, (h.rnd() < .5f ? -1.f : 1.f) * (.02f + h.rnd() * .03f), i, 0 });
        h.drone(true, 36);
    }
    void scr(float u, float v, float& x, float& y) const { x = W / 2 + u * RX; y = PY + v * RY; }
    void drop(Host& h, bool big) { float u, v; do { u = h.rnd() * 2 - 1; v = h.rnd() * 2 - 1; } while (u * u + v * v > .92f); drops.push_back({ u, v, 0, big, false }); }
    int dropNote(Host& h, float u, float v) const { int n = 0; const uint16_t m = h.mask(); for (int s = 0; s < 12; ++s) n += (m >> s) & 1; const int k = (int) std::floor((u + 1) / 2 * n * 2 * .999f); return h.mnote(mood, k, 57) + (v < -.4f ? 12 : 0); }
    void action(Host& h, int b) override { if (b == 1) { mood = (mood + 1) % 4; h.toast(std::string("MOOD: ") + Host::moodName(mood)); } else drop(h, true); }
    void update(Host& h, float dt) override {
        density = clampf(density + h.steer * .5f + h.jx * .5f * dt, .05f, 2); bright = clampf(bright + h.jy * .3f * dt, 0, 1);
        const float rate = density * wMul(wx) * 5; accR += rate * dt; while (accR >= 1) { accR -= 1; drop(h, false); }
        for (auto& d : drops) { d.t += dt; if (d.t >= .45f && !d.done) { d.done = true; const float amp = d.big ? 2.f : .6f + h.rnd() * .6f; rips.push_back({ d.u, d.v, 0, amp, 0 });
            if (d.big) h.note(h.keyRoot(45), 1, 3000); else h.note(dropNote(h, d.u, d.v), .2f + amp * .25f, (int) ((1.6f + amp) * 1000)); } }
        drops.erase(std::remove_if(drops.begin(), drops.end(), [](const Drop& d) { return d.done; }), drops.end());
        for (auto& r : rips) { r.t += dt; const float rd = r.t * .32f;
            for (int i = 0; i < (int) pads.size(); ++i) { if (r.hit >> i & 1) continue; Pad& q = pads[(size_t) i]; const float pu = std::cos(q.a) * q.r, pv = std::sin(q.a) * q.r;
                if (std::hypot(pu - r.u, pv - r.v) < rd) { r.hit |= 1 << i; if (r.amp * (1 - r.t / 3) > .25f) { q.fl = 1; h.note(h.mnote(mood, q.deg * 2, 45), .12f * r.amp + .1f, 2500); } } } }
        rips.erase(std::remove_if(rips.begin(), rips.end(), [](const Rip& r) { return r.t >= 3; }), rips.end());
        for (auto& q : pads) { q.a += q.s * dt; q.fl = std::max(0.f, q.fl - dt); }
        const int sc = (int) std::floor(rate * 8 * dt + h.rnd()); for (int i = 0; i < sc; ++i) streaks.push_back({ h.rnd() * (W + 60), -10, 6 + h.rnd() * 8 });
        for (auto& k : streaks) { k.y += 260 * dt; k.x -= 50 * dt; } streaks.erase(std::remove_if(streaks.begin(), streaks.end(), [](const Stk& k) { return k.y >= PY; }), streaks.end());
        fishT += dt * .25f; fishNext -= dt; fishUp = std::max(0.f, fishUp - dt);
        if (fishNext <= 0) { fishNext = 10 + h.rnd() * 15; fishUp = 1; rips.push_back({ std::sin(fishT * 1.3f) * .6f, std::sin(fishT * 2.1f) * .5f, 0, 1.2f, 0 }); h.note(h.scale(2, 69), .35f, 2500); }
        wxT -= dt; if (wxT <= 0) { wxT = 20 + h.rnd() * 20; wx = std::clamp(wx + (h.rnd() < .5f ? -1 : 1), 0, 3); h.toast(std::string("WEATHER: ") + wName(wx)); if (h.rnd() < .3f) mood = (mood + 1) % 4; }
        if (wx == 3) { thT -= dt; if (thT <= 0) { thT = 6 + h.rnd() * 10; flash = 1; h.note(h.keyRoot(28), 1, 2500); } }
        flash = std::max(0.f, flash - dt * 3);
        if (h.filt) h.filt(bright * (wx == 3 ? .8f : 1));
    }
    void draw(Host& h, Pix& p) override {
        p.clear(0); for (auto& k : streaks) p.line(k.x, k.y, k.x + 2, k.y - k.l, WHITE, .22f);
        p.ellipseF(W / 2, PY, RX, RY, rgb(7, 7, 9));
        for (float yy = PY - RY; yy < PY + RY; yy += 6) { const float o = std::sin(h.T * .7f + yy * .3f) * 8, dy = (yy - PY) / RY, half = RX * std::sqrt(std::max(0.f, 1 - dy * dy)); const float a = std::max(W / 2 - 150 + o, W / 2 - half), b = std::min(W / 2 + 150 + o, W / 2 + half); if (b > a) p.rect(a, std::floor(yy), b - a, 1, WHITE, .05f); }
        float fx, fy; scr(std::sin(fishT * 1.3f) * .6f, std::sin(fishT * 2.1f) * .5f, fx, fy); const float fa = std::atan2(std::cos(fishT * 2.1f) * 2.1f * .5f * RY, std::cos(fishT * 1.3f) * 1.3f * .6f * RX);
        p.ellipseF(fx, fy, 8, 3, ACC, .25f + fishUp * .6f, fa); { const float c = std::cos(fa), s = std::sin(fa), lx[3] = { -7, -12, -12 }, ly[3] = { 0, -3, 3 }; float xs[3], ys[3]; for (int i = 0; i < 3; ++i) { xs[i] = fx + lx[i] * c - ly[i] * s; ys[i] = fy + lx[i] * s + ly[i] * c; } p.poly(xs, ys, 3, ACC, .25f + fishUp * .6f); }
        for (auto& r : rips) { const float k = r.t / 3, rd = r.t * .32f; float x, y; scr(r.u, r.v, x, y);
            for (int j = 0; j < (r.amp > 1.5f ? 3 : 2); ++j) { const float rr = rd - j * .04f; if (rr <= 0) continue; float xs[37], ys[37]; int n = 0;
                for (int i = 0; i <= 36; ++i) { const float a = i / 36.f * TAU, ex = x + std::cos(a) * rr * RX, ey = y + std::sin(a) * rr * RY, du = (ex - W / 2) / RX, dv = (ey - PY) / RY;
                    if (du * du + dv * dv <= 1) { xs[n] = ex; ys[n] = ey; ++n; } else if (n > 1) { p.polyline(xs, ys, n, WHITE, (1 - k) * .7f * std::min(1.f, r.amp) / (j + 1)); n = 0; } else n = 0; }
                if (n > 1) p.polyline(xs, ys, n, WHITE, (1 - k) * .7f * std::min(1.f, r.amp) / (j + 1)); } }
        for (auto& q : pads) { float x, y; scr(std::cos(q.a) * q.r, std::sin(q.a) * q.r, x, y); p.ellipseF(x, y, 14, 5.5f, q.fl > 0 ? ACC : rgb(22, 22, 26), q.fl > 0 ? .3f + q.fl * .5f : 1, 0, .25f, TAU - .25f);
            p.ellipse(x, y, 14, 5.5f, q.fl > 0 ? WHITE : WHITE, q.fl > 0 ? 1 : .45f); }
        p.ellipse(W / 2, PY, RX, RY, WHITE, .5f);
        for (auto& d : drops) { float x, y; scr(d.u, d.v, x, y); const float k = d.t / .45f, yy = y - (1 - k) * 90; p.line(x, yy, x, yy - (d.big ? 8 : 5), d.big ? ACC : WHITE, 1, d.big ? 2 : 1); }
        if (flash > 0) p.rect(0, 0, W, H, WHITE, flash * .5f);
    }
    void hud(Host&, Pix& p) override { p.txt("RAIN POND", 6, 6); p.txt(std::string("MOOD ") + Host::moodName(mood), W - 6, 6, 1, WHITE, 2); p.txt(wName(wx), W / 2, 6, 1, DIM, 1); }
};

// ============================================ CELLS ============================================
// Conway's Game of Life as a sequencer: the playhead sweeps the 16 columns (8ths, on the box's step player), the live
// cells play their row's note (higher up, higher). Each time round the grid moves to its next generation, mutates a
// little and seeds itself again when it dies. A: a glider, B: next mood; touch a cell to set or clear it.
struct Cells : Game {
    const char* name() const override { return "CELLS"; }
    const char* tag() const override { return "GEN"; }
    bool ambient() const override { return true; }
    static constexpr int C = 16, R = 8; static constexpr float X = 42, Y = 38, S = 20;
    bool g[R][C] {}, born[R][C] {}; float fl[R][C] {}; int mood = 2, gen = 0, rep = 0, lastStep = -1, col = -1; std::vector<std::string> hist; float bright = .55f; Host::Watch w; int wMood = -1;
    void seed(Host& h) { for (auto& r : g) for (auto& c : r) c = h.rnd() < .28f; gen = 0; hist.clear(); rep = 0; }
    int note(Host& h, int r) const { return h.mnote(mood, R - 1 - r, 57); }
    void write(Host& h) {   // column c on step 2c: up to 4 of its live cells
        for (int c = 0; c < C; ++c) { int rows[R], n = 0; for (int r = 0; r < R; ++r) if (g[r][c]) rows[n++] = r; const int keep = n > 4 ? (n + 3) / 4 : 1;
            for (int r = 0; r < R; ++r) { bool on = false; for (int j = 0; j < n; ++j) on = on || (rows[j] == r && j % keep == 0); h.cell(c * 2, r, h.out(note(h, r)), on ? .45f : 0); h.cell(c * 2 + 1, r, 0, 0); } }
        wMood = mood;
    }
    void start(Host& h) override { score = 0; lives = 0; combo = 0; over = won = false; mood = 2; bright = .55f; lastStep = -1; col = -1; w = {}; for (auto& r : born) for (auto& c : r) c = false; for (auto& r : fl) for (auto& c : r) c = 0;
        seed(h); h.drone(true, 36); write(h); h.seq(true, 32, 600, 0); }
    void next(Host& h) {
        bool n[R][C];
        for (int r = 0; r < R; ++r) for (int c = 0; c < C; ++c) { int k = 0; for (int dr = -1; dr <= 1; ++dr) for (int dc = -1; dc <= 1; ++dc) if (dr || dc) k += g[(r + dr + R) % R][(c + dc + C) % C]; n[r][c] = g[r][c] ? (k == 2 || k == 3) : k == 3; }
        int pop = 0; std::string key(R * C, '0');
        for (int r = 0; r < R; ++r) for (int c = 0; c < C; ++c) { born[r][c] = n[r][c] && !g[r][c]; g[r][c] = n[r][c]; }
        ++gen; if (h.rnd() < .3f) { const int r = (int) (h.rnd() * R) % R, c = (int) (h.rnd() * C) % C; g[r][c] = !g[r][c]; }
        for (int r = 0; r < R; ++r) for (int c = 0; c < C; ++c) if (g[r][c]) { key[(size_t) (r * C + c)] = '1'; ++pop; }
        rep = std::find(hist.begin(), hist.end(), key) != hist.end() ? rep + 1 : 0; hist.push_back(key); if (hist.size() > 6) hist.erase(hist.begin());
        if (pop < 4 || rep >= 6) { seed(h); h.toast("RESEED"); }
        if (gen % 16 == 15 && h.rnd() < .5f) { mood = (mood + 1) % 4; h.toast(std::string("MOOD: ") + Host::moodName(mood)); }
        write(h);
    }
    void action(Host& h, int b) override {
        if (b == 1) { mood = (mood + 1) % 4; h.toast(std::string("MOOD: ") + Host::moodName(mood)); write(h); return; }
        const int r = (int) (h.rnd() * R) % R, c = (int) (h.rnd() * C) % C; static const int GL[5][2] = { { 0, 1 }, { 1, 2 }, { 2, 0 }, { 2, 1 }, { 2, 2 } };
        for (auto& q : GL) { const int rr = (r + q[0]) % R, cc = (c + q[1]) % C; g[rr][cc] = true; born[rr][cc] = true; } h.note(note(h, 0), .4f, 1500); write(h);
    }
    void tap(Host& h, float x, float y) override { const int c = (int) std::floor((x - X) / S), r = (int) std::floor((y - Y) / S); if (c >= 0 && c < C && r >= 0 && r < R) { g[r][c] = !g[r][c]; if (g[r][c]) { born[r][c] = true; h.note(note(h, r), .4f, 1200); } write(h); } }
    void update(Host& h, float dt) override {
        bright = clampf(bright + h.jy * .3f * dt, 0, 1); if (h.filt) h.filt(bright);
        const int st = h.step();
        if (st >= 0 && st != lastStep) { if (lastStep >= 0 && st < lastStep) next(h); lastStep = st; if (st % 2 == 0) { col = st / 2; for (int r = 0; r < R; ++r) if (h.cV[st][r]) fl[r][col] = 1; } }
        for (auto& r : fl) for (auto& c : r) c = std::max(0.f, c - dt * 2);
        if (h.changed(w) || mood != wMood) write(h);
    }
    void draw(Host&, Pix& p) override {
        p.clear(0); if (col >= 0) p.rect(X + col * S - 1, Y - 3, S, R * S + 4, rgb(20, 20, 22));
        for (int r = 0; r < R; ++r) for (int c = 0; c < C; ++c) { const float x = X + c * S, y = Y + r * S, f = fl[r][c];
            if (g[r][c]) { const float q = f > 0 ? -1.f : 1.f; p.rect(x + q, y + q, S - 4 - 2 * q, S - 4 - 2 * q, f > 0 ? ACC : (born[r][c] ? rgb(255, 179, 159) : WHITE)); }
            else p.rect(x + 7, y + 7, 3, 3, c % 4 == 0 ? rgb(51, 51, 51) : rgb(34, 34, 34)); }
    }
    void hud(Host& h, Pix& p) override { p.txt("CELLS", 6, 6); p.txt(std::string("MOOD ") + Host::moodName(mood), W - 6, 6, 1, WHITE, 2); p.txt("GEN " + std::to_string(gen), W / 2, 6, 1, DIM, 1);
        p.txt(std::to_string((int) std::lround(h.bpm())) + " BPM", W - 6, 16, 1, rgb(85, 85, 85), 2); }
};

} // namespace games
} // namespace ui
