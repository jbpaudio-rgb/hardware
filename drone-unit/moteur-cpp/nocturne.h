// NOCTURNE - moteur sonore, port C++ de dsp.js pour Daisy Seed. Aucune allocation dynamique.
#pragma once
#include <math.h>
#include <stdint.h>
#include <string.h>
#ifndef BIGMEM
#define BIGMEM
#endif
#ifndef MIDMEM
#define MIDMEM
#endif
#ifndef TOUCHMEM
#define TOUCHMEM(p)
#endif
namespace noc {
typedef float f32;
enum { NP = 24, CT = 64, GB = 1 << 18, AB = 1 << 15, FL = 8192, TS = 2048, NG = 24 };
static BIGMEM f32 gl_[GB], gr_[GB], al_[AB], ar_[AB];
static MIDMEM f32 fd_[8][FL + 136]; // marge : evite que les 8 lignes se chassent du cache
static f32 apb_[4][1024];
static f32 tab_[3][TS + 1];
static uint32_t rng = 0x12345678;
static inline f32 R() { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return (rng >> 8) * 5.9604644775390625e-8f; }
static inline f32 cl(f32 v) { return v < 0 ? 0 : v > 1 ? 1 : v; }
static inline f32 mx(f32 a, f32 b) { return a > b ? a : b; }
static inline f32 mn(f32 a, f32 b) { return a < b ? a : b; }
static inline int fl(f32 v) { int i = (int)v; return i - (v < (f32)i); }
#ifdef EXACT
static inline f32 S(f32 x) { return tanhf(x); }
static inline f32 sn(f32 p) { return sinf(6.283185f * p); }
#else
static inline f32 S(f32 x) { if (x > 4.97f) return 1; if (x < -4.97f) return -1; f32 q = x * x; return x * (10395 + q * (1260 + 21 * q)) / (10395 + q * (4725 + q * (210 + q))); }
static inline f32 sn(f32 p) { // sinus, phase en tours 0..1
  f32 x = p - .5f; f32 a = fabsf(x); if (a > .25f) { x = x > 0 ? .5f - x : -.5f - x; } f32 y = 6.2831853f * x, q = y * y;
  return -y * (1 + q * (-.16666667f + q * (.0083333310f + q * (-.00019840874f + q * 2.7525562e-6f)))); }
#endif
static const f32 RAT[3][12] = {{1,2,3,4,5,6,7,8,9,10,11,12},{1,1.59f,2.14f,2.3f,2.65f,2.92f,3.16f,3.5f,3.6f,4.06f,4.15f,4.6f},{.5f,1,1.2f,1.5f,2,2.51f,2.67f,3.01f,4.17f,5.43f,6.8f,8.21f}};
static const f32 RATN[3][12] = {{1,1.25f,1.5f,1.6667f,2,2.25f,2.5f,3,3.3333f,4,4.5f,5},{1,1.25f,1.5f,2,2.25f,2.5f,3,3.3333f,4,4.5f,5,6},{2,2.25f,2.5f,3,3.3333f,4,4.5f,5,6,6.6667f,8,9}};
static const f32 CH[8][4] = {{1,1.25f,1.5f,1.125f},{1.3333f,1.6667f,1,1.25f},{.8333f,1,1.25f,1.5f},{1,1.25f,1.5f,1.875f},{1.3333f,1.6667f,1,1.125f},{1.125f,1.3333f,1.6667f,1},{.75f,1.125f,1.3333f,1.875f},{1,1.4063f,1.5f,1.875f}};
struct Pars { f32 fnd, sub, fsub, fbr, res, rdr, fdr, fmx, fbi, dens, par, gfb, aby, afb, adr, apm, adl, acf, ans, dmp, wet, dry, dg, bt; };
struct Eng {
  f32 sr; int ct;
  f32 base[NP], cur[NP], eff[NP], vol, volT, glide, g1; bool ended;
  struct { bool on; f32 from[NP], to[NP]; bool mask[NP]; f32 p, dur; } mo;
  struct { f32 t, a, b, g; } walk[8];
  struct Layer { f32 p1, p2, f1, f2, amp, fade, sp, ratio, pick, beat, bp, br, pan, w0, w1, w2, next, pj, at, ag, d; int up; bool hasPj; } La[7];
  f32 subP, subF, lp[4], cut;
  f32 my1[12], my2[12], ma1[12], ma2[12], mb[12], mn_[12], mw[12], mg[12], rx1, rx2, exc, excT, excD, hit, bow;
  f32 ta, tx, ty, wg; int fz; f32 pts[3][2]; int npt; f32 tr[1504]; int ntr;
  struct { bool on; int i; f32 a, gap, o; } gh; f32 held, deep, speed; int zone; f32 lx; int dec; f32 fcut, fl4[4];
  struct { f32 p1, p2, p3, f1, f2, r, a, at, d, pan, up, y; } fg3[3];
  int chi; f32 cht, tn[4];
  struct { int n, k; f32 d, p2, u, p, f, ft, a, at, pan, vb, len, v; } birds[3];
  struct { int n, k, s; f32 t, v, pan, sp; } run; f32 sou;
  struct { f32 a, e, f, g, d, p, pan; } drops[8];
  struct { f32 a, at, c1, c2, b, y1, y2, f, ph; } eo[8];
  f32 nz[10], sea, wv, wvT, nj;
  int gw; f32 gn; struct Grain { int on, n, len, pi; f32 pf, inc, il, l, r; } gr[NG]; f32 pl, pr;
  int aw; f32 ap, as[8], aenv, surge, surgeT, apr;
  int dl[8]; int fw; f32 fL[8], fG[8], fo[8], fp; int apw; f32 hp[4], lim, lv[4], peak;
  f32 gx, gy, gwt, tp, gp, gj, gsize, gt, gc, gdp;
  Pars KT; struct { f32 fnd, sub, res, par, aby, wet, dry, adl; } K, D;

  void init(f32 s) {
    memset((void*)this, 0, sizeof(*this)); sr = s;
    static const f32 B0[NP] = {.5f,.2f,.55f,.35f,.3f,.2f,.5f,9,.5f,.4f,.3f,.5f,.35f,.33f,1,1,1,1,0,1,1,1,1,0};
    memcpy(base, B0, sizeof base); memcpy(cur, B0, sizeof base); volT = .7f; glide = .15f; g1 = base[7];
    static const f32 H[3][19] = {{0,1,.28f,.1f,.03f},{0,.8f,0,.5f,0,.36f,0,.25f,0,.14f,0,.1f},{0,.7f,.4f,.3f,.35f,.5f,.42f,.3f,.32f,.2f,.1f,.16f,.12f,.08f,.09f,.06f,.05f,.05f,.04f}};
    for (int h = 0; h < 3; h++) { f32 m = 0; for (int i = 0; i <= TS; i++) { f32 v = 0; for (int k = 1; k < 19; k++) if (H[h][k]) v += H[h][k] * (f32)sin(6.283185307179586 * k * i / TS + k * k * .7); tab_[h][i] = v; m = mx(m, fabsf(v)); } for (int i = 0; i <= TS; i++) tab_[h][i] /= m; }
    for (int i = 0; i < 7; i++) { Layer& L = La[i]; L.p1 = R(); L.p2 = R(); L.f1 = L.f2 = .001f; L.up = 1; L.sp = .3f; L.ratio = i ? 0 : 1; L.pick = 9; R(); L.beat = .3f + R(); L.bp = R() * 6.28f; L.br = .02f + R() * .06f; L.pan = i ? (i % 2 ? -1 : 1) * (.25f + i * .1f) : 0; L.w0 = 1; }
    subF = .001f; cut = .1f; excD = .999f; hit = .3f; tx = .5f; wg = 1; zone = -1; lx = .5f; fcut = .1f;
    for (int i = 0; i < 3; i++) fg3[i].p2 = .3f;
    cht = 15; tn[0] = 1; tn[1] = 1.125f; tn[2] = 1.25f; tn[3] = 1.5f;
    for (int i = 0; i < 3; i++) { birds[i].d = R() * 4; birds[i].pan = .5f; } run.s = 1;
    for (int i = 0; i < 8; i++) { drops[i].g = 1; drops[i].d = .99f; drops[i].pan = .5f; }
    for (int i = 0; i < 8; i++) eo[i].ph = R() * 6.28f;
    memset(gl_, 0, sizeof gl_); memset(gr_, 0, sizeof gr_); memset(al_, 0, sizeof al_); memset(ar_, 0, sizeof ar_); memset(fd_, 0, sizeof fd_); memset(apb_, 0, sizeof apb_);
    static const int DL[8] = {1687,2053,2389,2767,3181,3557,3989,4447}; for (int i = 0; i < 8; i++) dl[i] = (int)(DL[i] * sr / 48000 + .5f);
    lim = 1; control(); K = {KT.fnd, KT.sub, KT.res, KT.par, KT.aby, KT.wet, KT.dry, KT.adl};
  }
  void set(int i, f32 v) { base[i] = v; if (mo.on) mo.mask[i] = false; }
  void all(const f32* v) { memcpy(base, v, sizeof base); mo.on = false; }
  void morph(const f32* v, f32 dur) { memcpy(mo.from, base, sizeof base); memcpy(mo.to, v, sizeof base); for (int i = 0; i < NP; i++) mo.mask[i] = true; mo.p = 0; mo.dur = mx(.05f, dur); mo.on = true; }
  void touch(const f32 (*p)[2], int k) {
    int n = npt; npt = k; for (int i = 0; i < k; i++) { pts[i][0] = p[i][0]; pts[i][1] = p[i][1]; }
    if (k > n) { const f32* q = pts[k - 1]; if (base[20] > .5f) strike(q[0], .5f + q[1] * .8f); if (!n) { ntr = 0; gh.on = false; held = 0; speed = 0; lx = q[0]; zone = fl(q[0] * 7.99f); if (ta < .1f) tx = q[0]; } }
    if (!k && n) { if (ntr > 25) { gh.on = true; gh.i = 0; gh.a = .72f; gh.gap = .25f; gh.o = 0; } if (deep > .35f && base[19] > .5f) { Layer& L = La[2 + (int)(R() * 4)]; L.next = fg3[0].r; L.up = 0; L.sp = .8f; } }
  }
  bool inCh(f32 v) { while (v >= 1.99f) v *= .5f; while (v < .995f) v *= 2; for (int i = 0; i < 4; i++) if (fabsf(tn[i] - v) < .012f) return true; return false; }
  void strike(f32 x, f32 a) {
    if (cur[23] > .5f) { const f32* T = RATN[fl(cur[12] * 2) < 1 ? fl(cur[12] * 2) : 1]; int k = fl(x * 11 + .5f), n = 0; while (n < 11 && !inCh(T[(k + n) % 12])) n++; x = ((k + n) % 12) / 11.f; a = mn(a, .8f); }
    hit = x; exc = mx(exc, a); excD = expf(-1 / (sr * (.03f + R() * .09f))); }
  f32 ratioFor(Layer& L, int i, f32 t) {
    static const f32 lo[9] = {1,2,1.5f,2,3,1,4,3,1.5f}, mid[9] = {1.2f,1.25f,1.5f,1.7778f,2.25f,2.4f,1.125f,2,3}, hi[9] = {1.0667f,1.4063f,1.75f,1.375f,1.8877f,2.1333f,2.8284f,1.0293f,3.75f};
    static const f32 oc[7] = {1,1,1,2,2,4,4};
    if (i == 0) return 1;
    if (R() < cur[23]) { const f32* C = CH[chi]; if (i == 1) return C[0]; if (i == 2) return C[2]; f32 v = 1;
      for (int k = 0; k < 5; k++) { v = tn[(int)(R() * 4)] * oc[i]; if (i > 3 && R() < .3f) v *= .5f; bool dup = false; for (int q = 0; q < 7; q++) if (&La[q] != &L && fabsf(La[q].ratio - v) < .01f) dup = true; if (!dup) break; } return v; }
    f32 r = R(); const f32* p; if (r < 1 - t * 1.9f) p = lo; else p = R() < (t - .45f) * 1.8f ? hi : (t < .12f ? lo : mid);
    f32 v = p[(int)(R() * 9)]; return i < 3 && v > 2.5f ? v / 2 : v; }
  void control() {
    const f32 dt = CT / sr; f32 *c = cur, *e = eff, *B = base;
    if (mo.on) { mo.p = mn(1, mo.p + dt / mo.dur); f32 s = mo.p * mo.p * (3 - 2 * mo.p); for (int i = 0; i < NP; i++) if (mo.mask[i]) B[i] = mo.from[i] + (mo.to[i] - mo.from[i]) * s; if (mo.p >= 1) { mo.on = false; ended = true; } }
    const f32 sm = 1 - expf(-dt / .06f), sw = mo.on ? sm : 1 - expf(-dt / 1.6f); for (int i = 0; i < NP; i++) if (i != 7) c[i] += (B[i] - c[i]) * (i == 23 ? sw : sm);
    glide = .75f * powf(4, e[3]); const f32 gk = 1 - expf(-dt / glide); g1 += (B[7] - g1) * gk; c[7] += (g1 - c[7]) * gk;
    const f32 b = c[13] * 3, Dk = c[4], M = c[3], P = c[18], J = c[23], rate = .012f * powf(45, M) * (1 + 2 * P), amt = (1 + 1.4f * P) * (.05f + .1f * mn(b, 2) + .06f * mx(0, b - 2)) * (.45f + Dk);
    const f32 un = cl(b - 1) * (1 - J), co = cl(b - 2) * (1 - J), sun = cl(b - 2) * J, riv = mx(0, 1 - fabsf(b - 2) * .8f) * J, brz = mx(0, 1 - fabsf(b - 1)) * J;
    const f32 wq = 1 - expf(-dt * rate * 3);
    for (auto& w : walk) { w.t -= dt * rate; if (w.t <= 0) { w.t = .5f + R(); f32 a = R(), d = R(); w.g = (a + d - 1) * 2 * (R() < Dk * .3f ? 1.6f : 1); } w.a += (w.g - w.a) * wq; w.b += (w.a - w.b) * wq; }
    auto& W = walk; for (int i = 0; i < NP; i++) e[i] = c[i];
    e[0] = cl(c[0] + W[0].b * amt); e[1] = cl(c[1] + W[1].b * amt * .8f + un * .16f + co * .06f); e[2] = cl(c[2] + W[2].b * amt * .5f); e[3] = cl(c[3] + W[3].b * amt * .5f); e[4] = cl(c[4] + W[4].b * amt * .4f + co * .1f); e[5] = cl(c[5] + W[5].b * amt + co * .3f);
    e[10] = cl(c[10] + W[6].b * amt + un * .06f + co * .25f); e[12] = cl(c[12] + W[7].b * amt * 1.2f);
    e[1] = cl(e[1] * (1 + .6f * P)); e[5] = cl(e[5] * (1 + .4f * P)); e[10] = cl(e[10] * (1 + .8f * P) + .12f * P);
    const f32 ev = (.01f + .3f * c[9] * c[9]) * (.25f + M * 1.3f) * (.3f + b * .5f) * (1 + 2 * P) * (1 + 2.2f * J) * dt;
    if (R() < ev) { f32 x = R(); x *= R(); strike(x, (.12f + R() * (.25f + Dk * .5f)) * (1 + P)); }
    if (R() < ev * co * .5f) surgeT = .4f + R() * .6f; surgeT *= expf(-dt / 2.5f); surge += (surgeT - surge) * dt * 2;
    f32 Qon = 0, Qw = 0, Qx = tx, Qy = 0; const bool live = npt > 0;
    if (live) { Qon = Qw = 1; Qx = pts[0][0]; Qy = pts[0][1]; held += dt; if (++dec % 8 == 0 && ntr < 1500) { tr[ntr++] = Qx; tr[ntr++] = Qy; } }
    else if (gh.on) { if (gh.gap > 0) gh.gap -= dt; else { if (++dec % 8 == 0) gh.i += 2; if (gh.i >= ntr) { gh.i = 0; gh.a *= .66f; gh.gap = .3f + R() * 1.2f * (1.3f - M); gh.o = (R() - .5f) * c[4] * .5f; if (gh.a < .14f) gh.on = false; } else { Qw = gh.a; Qx = cl(tr[gh.i] + gh.o); Qy = tr[gh.i + 1] * (.5f + gh.a * .5f); } } }
    gx = Qx; gy = Qy; gwt = Qw;
    ta += (Qw - ta) * (1 - expf(-dt / (Qw > ta ? .035f : .8f))); deep += ((live ? 1 - expf(-held / 3.5f) : 0) - deep) * (1 - expf(-dt / (live ? .1f : 2.5f)));
    if (Qw) { f32 q = 1 - expf(-dt / .05f); speed += (mn(1, fabsf(Qx - lx) / dt / 1.6f) - speed) * (1 - expf(-dt / .09f)); lx = Qx; tx += (Qx - tx) * q; ty += (Qy - ty) * q;
      int z = fl(Qx * 7.99f); if (z != zone) { if (c[20] > .5f && zone >= 0) strike((z + .5f) / 8, (.35f + Qy * .6f + speed * .3f) * Qw); zone = z; } } else speed *= .99f;
    const f32 dp = deep, sp = speed, tR = Qon * c[20], tP = ta * c[21] * c[16], tA = ta * c[22] * c[17];
    const f32 duck = 1 - ta * (.25f + .35f * ty) * mn(1, c[19] * c[14] + c[20] * c[15] + c[21] * c[16] + c[22] * c[17]);
    if (J > .5f && (cht -= dt) <= 0) { int n = 3 + fl(mn(.99f, c[1]) * 5.5f), k = chi; while (k == chi) k = (int)(R() * n); chi = k; for (int i = 0; i < 4; i++) tn[i] = CH[k][i] < 1 ? CH[k][i] * 2 : CH[k][i];
      for (int i = 1; i < 4; i++) for (int j = i; j && tn[j] < tn[j - 1]; j--) { f32 q = tn[j]; tn[j] = tn[j - 1]; tn[j - 1] = q; }
      cht = 38 * powf(.24f, M) * (.7f + R() * .6f); for (int i = 1; i < 7; i++) if (i < 3 || !inCh(La[i].ratio)) { La[i].up = 0; La[i].sp = 1.2f + R() * 3.5f; } }
    const f32 f0 = 32.703f * powf(2, e[7] / 12) / sr, t = e[1], mut = (.006f + .1f * Dk * M + .02f * b) * (.15f + Dk) * dt; f32 sum = 0;
    for (int i = 0; i < 7; i++) { Layer& L = La[i]; bool far = i && (fabsf(t - L.pick) > .2f || (L.hasPj && fabsf(J - L.pj) > .45f));
      if (L.up && i && (far || R() < mut)) { L.up = 0; L.sp = far ? .8f : 3 + R() * 9 * (1.2f - M); }
      L.fade += ((L.up ? 1.02f : -.02f) - L.fade) * (1 - expf(-dt / (L.sp * .4f))); if (L.fade > 1) L.fade = 1;
      if (!L.up && L.fade <= 0) { L.fade = 0; L.ratio = L.next ? L.next : ratioFor(L, i, t); L.next = 0; L.pick = t; L.pj = J; L.hasPj = true; L.up = 1; }
      if (!L.ratio) { L.ratio = ratioFor(L, i, t); L.pick = t; L.pj = J; L.hasPj = true; }
      L.bp += 6.283f * dt * L.br * (.3f + M * 3) * (1 + 1.3f * J);
      const f32 on = cl(e[0] * 6.6f + 1 - i), br = .72f - .2f * J + (.28f + .18f * J) * sinf(L.bp), h = (i ? 1 : 1 - .35f * J) / (1 + .35f * (1 - .7f * J) * mx(0, L.ratio - 1)); L.at = on * L.fade * br * h; sum += L.at * L.at;
      const f32 bright = cl(e[12] * .9f + .3f * sinf(L.bp * .73f + i)), odd = .5f + .5f * sinf(L.bp * .41f + i * 2); L.w2 = bright * .7f * (1 - .93f * J); L.w1 = (1 - L.w2) * odd * .7f * (1 - .7f * J); L.w0 = 1 - L.w1 - L.w2;
      const f32 beat = L.beat * (.12f + .3f * J + t * t * 5 * (1 - .85f * J)) * (1 + 2 * P * (1 - J)) / sr, cents = sinf(L.bp * .29f + i * 1.7f) * (1.5f + (t * t * 26 + un * 10) * (1 - J)) * (1 + 1.6f * P * (1 - J)) + (i ? (1 - J) * aenv * 45 * sinf(L.bp * 1.9f) : 0);
      const f32 f = f0 * 2 * L.ratio * powf(2, cents / 1200); L.f1 = f - beat / 2; L.f2 = f + beat / 2; }
    subF = f0; Pars& k = KT; const f32 g = .4f * (1 - .2f * J) / powf(.6f + sum, .32f) * (1 + W[0].a * (.2f + Dk * .4f)); for (auto& L : La) L.ag = L.at * g * duck;
    { f32 h[8]; static const f32 H1[8] = {1,1.5f,2,2.5f,3,4,5,6}, H2[8] = {1,1.5f,1.7778f,2.4f,3,3.5556f,4.8f,6}, H3[8] = {1.0667f,1.4063f,2.1333f,2.8284f,3.75f,4.2667f,5.6569f,7.5f};
      if (J > .5f) for (int i = 0; i < 4; i++) { h[i] = tn[i]; h[i + 4] = tn[i] * 2; } else memcpy(h, t < .4f ? H1 : t < .7f ? H2 : H3, sizeof h);
      for (int i = 0; i < 3; i++) { auto& V = fg3[i]; f32 q0 = 0, q1 = 0; bool q = false; if (live) { if (i < npt) { q = true; q0 = pts[i][0]; q1 = pts[i][1]; } } else if (i == 0 && Qw) { q = true; q0 = Qx; q1 = Qy; }
        if (q) { int z = fl(q0 * 8); f32 want = h[z > 7 ? 7 : z]; if (V.a < .004f || !V.r) V.r = want; V.r += (want - V.r) * (1 - expf(-dt / .07f)); V.y = q1; V.pan = (q0 - .5f) * 1.1f; }
        const f32 go = q ? (live ? 1 : Qw) * (.16f + .5f * V.y) : 0; V.up += (go - V.up) * (1 - expf(-dt / (go > V.up ? .05f : 1.1f)));
        const f32 f = f0 * 2 * V.r, bt = (.4f + t * 3 + dp * 1.5f) * (1 + P) / sr; V.f1 = f - bt / 2; V.f2 = f + bt / 2; V.at = V.up * c[19] * c[14] / (1 + .1f * V.r); }
      fcut = 1 - expf(-6.283f * mn(.4f, 500 * powf(16, cl(ty * .75f + sp * .35f + P * .15f)) / sr)); k.fsub = dp * .8f * (1 - .6f * J); k.fbr = cl(.15f + .7f * ty + .2f * dp) * (1 - .55f * J); }
    k.fnd = mx(0, e[14]) * (1 - .8f * e[5] * e[16]); k.sub = e[6] * .42f * e[14] * (1 + .6f * W[2].a) * (1 - .72f * J);
    cut = 1 - expf(-6.283f * mn(.4f, (180 * (1 + 3.4f * J + 1.5f * sun) * (1 + 2.2f * P) * powf(26, e[12]) * (1 + .4f * W[3].b * .5f)) / sr));
    { const f32 mt = e[12] * 2; int z = fl(mt); if (z > 1) z = 1; const f32 zf = mt - z, *A = RAT[z], *C = RAT[z + 1], *AN = RATN[z], *CN = RATN[z + 1], rf = f0 * 4, t60 = (1 + dp * c[20]) * (1.6f * (1 - J) + (.5f + 3 * e[12]) * J) + 7 * (1 - fabsf(e[12] - .7f)) * (.5f + e[2] * .6f) * (1 - .7f * J), qx = tR > .5f ? tx : hit, foc = (tR > .5f ? 32 : 14) + 200 * J;
      for (int i = 0; i < 12; i++) { f32 f = rf * ((A[i] + (C[i] - A[i]) * zf) * (1 - J) + (AN[i] + (CN[i] - AN[i]) * zf) * J) * (1 + .004f * t * sinf(La[i % 7].bp + i)); if (f > .3f) f = .3f;
        const f32 r = expf(-6.9077553f * (1 + i * .09f) / (t60 * sr)); ma1[i] = 2 * r * cosf(6.28318f * f); ma2[i] = r * r; mb[i] = (1 - r * r) / 2; mn_[i] = sqrtf(mb[i]) * 1.5f; const f32 d = i / 11.f - qx; mw[i] = expf(-d * d * foc); mg[i] = 1 / (1 + i * .13f); } }
    k.res = e[15] * (1 - .4f * J) * (.35f + .45f * e[12]) * (1 + .3f * ta * c[20]); k.rdr = 1.3f * (1 + 2.5f * P * (1 - .8f * J)); k.fdr = 1 + 3 * P + 9 * P * P * (.4f + .8f * e[0]); k.fmx = mn(1, P * 4) * (1 - .85f * J); k.fbi = .3f * P; k.dg = 1 / sqrtf(k.fdr); k.bt = S(k.fbi); bow = tR * (.025f + ty * ty * .16f + sp * .12f + dp * .04f);
    k.dens = (1.5f + 34 * e[5] * e[5]) * (1 + 1.8f * P) / sr; k.par = e[16] * powf(e[5], .7f) * 1.15f * (1 - .25f * J); k.gfb = e[5] * (.35f + .4f * P); gp = P; gj = J; gsize = mx((.03f + .85f * e[11] * e[11]) * sr, .22f * J * sr); gt = t; gc = co;
    fz = live && c[21] * c[16] > .5f; tp = tP; k.dens += tP * (8 + 30 * ty + 20 * sp) / sr; k.par = mx(k.par, tP * (1.1f + 1.7f * ty)); gsize += tP * ((.09f + .5f * dp) * (1 - .7f * sp) * sr - gsize); gdp = tP * dp;
    const f32 y = cl(e[10] + surge * .4f * (1 - J) + tA * ty * .75f); k.aby = e[17] * y * .5f * (1 + .9f * P); k.afb = .35f + y * .8f + .25f * P + tA * dp * .2f; k.aby += tA * ty * .25f; k.adr = (1 + y * 5) * (1 + 2 * P); k.apm = 4 + 160 * y * Dk; k.adl = expf(logf(.045f + .33f * (1 - y * .6f)) * (1 - tA) + logf(.3f * powf(.02f, tx)) * tA) * sr; apr = (.05f + Dk * Dk * 9 * y) / sr;
    k.aby *= 1 - .6f * J; k.afb = k.afb * (1 - J) + (.3f + .3f * y) * J; k.adr = k.adr * (1 - J) + 1.5f * J; k.apm *= 1 - .8f * J;
    nature(dt, J, y, brz, riv, sun, P, e, c, f0, tA, tP);
    k.acf = mn(.6f, 6.283f * (260 + 2600 * y * (.4f + e[12])) / sr); k.ans = y * y * (.02f + .07f * Dk) * (1 - J);
    const f32 T60 = 1.5f * powf(18, e[2]); for (int j = 0; j < 8; j++) fG[j] = expf(-6.9077553f * dl[j] / (T60 * sr));
    k.dmp = 1 - expf(-6.283f * (900 * powf(9, e[8])) / sr); k.wet = mn(1.15f, powf(e[2], .8f) * .95f + (ta * .1f + dp * .25f) * mn(1, c[19] + c[20] + c[21] + c[22])); k.dry = 1 - .55f * e[2]; vol += (volT - vol) * sm;
  }
  f32 sc(int k, f32 lo, f32 f0) { f32 f = f0 * sr; while (f < lo) f *= 2; return f * tn[((k % 4) + 4) % 4] * (f32)(1 << (k >> 2)); }
  void nature(f32 dt, f32 J, f32 y, f32 brz, f32 riv, f32 sun, f32 P, f32* e, f32* c, f32 f0, f32 tA, f32 tP) {
    const f32 on = J * e[16]; nj = J; sou += dt * (.07f + .12f * e[3]); const f32 br = .5f + .5f * sinf(sou), liv = (.2f + .8f * e[5]) * (.4f + .9f * e[9]) * (1 + .8f * sun) * (1 + .6f * P);
    for (int i = 0; i < 3; i++) { auto& B = birds[i];
      if (!B.n) { B.at = 0; B.d -= dt * (.3f + 1.2f * liv) * (.5f + br); if (B.d <= 0 && on > .05f) { B.n = 1; B.u = 0; B.len = (5 + R() * 7) * (1.3f - .5f * e[3]); B.k = (int)(R() * 4); if (R() < .35f) B.k += 4; B.v = (.04f + .035f * R()) * (.6f + .5f * e[5]) / (B.k > 3 ? 1.6f : 1); B.pan = .15f + .7f * R(); B.f = 0; } continue; }
      B.u += dt / B.len; B.vb += dt * .9f; f32 want = sc(B.k, 290, f0) * (1 + (.0015f + .006f * e[4]) * sinf(B.vb + i * 2)) / sr; if (!B.f) B.f = want; B.ft = want; f32 z = sinf(3.1416f * cl(B.u)); B.at = B.v * on * z * z; if (B.u >= 1) { B.n = 0; B.at = 0; B.d = .5f + R() * 6; } }
    auto& Q = run; Q.t -= dt;
    if (Q.t <= 0 && on > .05f) { if (Q.n <= 0) { Q.n = 1 + (int)(R() * (1.6f + 2 * riv)); Q.k = (int)(R() * 6); Q.s = R() < .6f ? 1 : -1; Q.v = .4f + .6f * R(); Q.pan = R(); Q.sp = .15f + .5f * R(); }
      for (auto& G : drops) if (G.a < .0004f) { G.f = sc(Q.k, 560, f0) / sr; G.d = expf(-1 / (sr * (.035f + R() * .08f))); G.g = 1 + .5f / sr; G.a = .06f * Q.v * (.5f + .5f * R()) * on * (1 + tP * ty); G.e = 0; G.p = 0; G.pan = cl(Q.pan + (R() - .5f) * .3f); break; }
      if (!(R() < .5f)) Q.k = (int)(R() * 7); Q.n--; if (Q.n > 0) Q.t = Q.sp * (.8f + .4f * R()); else Q.t = (.4f + 7 * R()) / ((.35f + 1.8f * e[5]) * (.4f + e[9]) * (1.4f - br) * (1 + 3.5f * riv + 5 * tP * ty) * (1 + P)); }
    const f32 w = J * e[17] * cl(y * 1.15f + brz * .2f) * (1.25f - .5f * br); sea += dt * (.35f + .5f * e[3]);
    for (int i = 0; i < 8; i++) { auto& o = eo[i]; f32 want = sc((i >> 1) + (i & 1) * 2 + (tA > .1f ? fl(tx * 4) : 0), 260 + 160 * e[12], f0) / sr; if (o.a < .002f || !o.f) o.f = want; else o.f += (want - o.f) * (1 - expf(-dt / 1.5f));
      f32 bw = o.f * (.02f + .03f * y), rr = expf(-3.1416f * bw), sf = sinf(6.283185f * o.f); o.c1 = 2 * rr * cosf(6.283185f * o.f); o.c2 = rr * rr; o.b = sqrtf((1 - rr * rr) * .5f) * 2.2f * sf; f32 g = .5f + .5f * sinf(sea * (.55f + .13f * i) + o.ph); o.at = w * g * g * .3f / (1 + (i >> 1) * .35f); }
    f32 ph = sea / 6.2832f; ph -= (int)ph; f32 sw = ph < .24f ? ph * ph / .0576f : expf(-(ph - .24f) * 5); wvT = J * e[17] * cl((y - .35f) * 1.5f) * (.1f + sw) * .3f;
  }
  void spawn() { Grain* G = 0; for (auto& g : gr) if (!g.on) { G = &g; break; } if (!G) return; f32 r = R();
    static const f32 p1[7] = {1,.5f,1.498f,.749f,2,1.06f,.944f}, p0[7] = {1,1,.5f,2,1,.5f,1.498f}, pj[8] = {1,2,1.5f,2,1,3,4,1.25f}, pp[6] = {4,.25f,2.828f,1.414f,.354f,3};
    f32 inc = (gt > .5f ? p1 : p0)[(int)(R() * 7)]; if (R() < gj) inc = pj[(int)(R() * (5 + 3 * gp))]; else if (R() < gp * .5f) inc = pp[(int)(R() * 6)]; if (gc > 0 && R() < gc * .5f) inc *= .5f;
    if (R() < gdp * .45f) inc *= R() < .6f ? 2 : .5f; inc *= 1 + (R() - .5f) * .02f * (1 + gc * 4); int len = (int)mx(400, mn(gsize * (.6f + R() * .8f), 50000));
    f32 back = 600 + len * mx(0, inc - 1) + r * r * sr * 3; if (R() < tp) back = 700 + len * mx(0, inc - 1) + (1 - tx) * sr * 3.6f + R() * sr * .08f; else if (R() < .2f * (1 - .7f * gj)) { inc = -inc; back = 600 + R() * sr * 2; }
    back = mn(back, GB - 4000); f32 pan = R(), ex = len * KT.dens, a = 1.25f / (1 + mn(ex, 24) * .3f) * 1.4f; int bi = fl(-back);
    G->on = 1; G->pi = gw + bi; G->pf = -back - bi; G->inc = inc; G->n = 0; G->len = len; G->il = 1.f / len; G->l = a * cosf(pan * 1.5708f); G->r = a * sinf(pan * 1.5708f); }
  static inline f32 rd(const f32* t, f32 p) { f32 x = p * TS; int j = (int)x; return t[j] + (t[j + 1] - t[j]) * (x - j); }
  void process(f32* oL, f32* oR, int n) {
    const f32 *t0 = tab_[0], *t1 = tab_[1], *t2 = tab_[2]; const Pars& T = KT;
    for (int s = 0; s < n; s++) {
      if (ct-- <= 0) { ct = CT - 1; control(); const f32 iC = 1.f / CT; for (auto& L : La) L.d = (L.ag - L.amp) * iC; for (auto& V : fg3) V.d = (V.at - V.a) * iC;
        D = {(T.fnd - K.fnd) * iC, (T.sub - K.sub) * iC, (T.res - K.res) * iC, (T.par - K.par) * iC, (T.aby - K.aby) * iC, (T.wet - K.wet) * iC, (T.dry - K.dry) * iC, (T.adl - K.adl) * iC}; }
      K.fnd += D.fnd; K.sub += D.sub; K.res += D.res; K.par += D.par; K.aby += D.aby; K.wet += D.wet; K.dry += D.dry; K.adl += D.adl;
      f32 l = 0, r = 0;
      for (auto& L : La) { L.amp += L.d; if (L.amp < 1e-5f) continue; L.p1 += L.f1; if (L.p1 >= 1) L.p1 -= 1; L.p2 += L.f2; if (L.p2 >= 1) L.p2 -= 1;
        f32 x = L.p1 * TS; int j = (int)x; f32 f = x - j; const f32 a = L.w0 * (t0[j] + (t0[j+1] - t0[j]) * f) + L.w1 * (t1[j] + (t1[j+1] - t1[j]) * f) + L.w2 * (t2[j] + (t2[j+1] - t2[j]) * f); TOUCHMEM(t0+j) TOUCHMEM(t1+j) TOUCHMEM(t2+j)
        x = L.p2 * TS; j = (int)x; f = x - j; const f32 c = L.w0 * (t0[j] + (t0[j+1] - t0[j]) * f) + L.w1 * (t1[j] + (t1[j+1] - t1[j]) * f) + L.w2 * (t2[j] + (t2[j+1] - t2[j]) * f); TOUCHMEM(t0+j) TOUCHMEM(t1+j) TOUCHMEM(t2+j)
        const f32 p = L.pan * .5f; l += L.amp * (a * (1 - p) + c * .55f); r += L.amp * (c * (1 + p) + a * .55f); }
      lp[0] += (l - lp[0]) * cut; lp[1] += (lp[0] - lp[1]) * cut; lp[2] += (r - lp[2]) * cut; lp[3] += (lp[2] - lp[3]) * cut;
      subP += subF; if (subP >= 1) subP -= 1; const f32 sub = sn(subP) * K.sub * .55f; f32 fl_ = lp[1], fr = lp[3];
      if (T.fmx > 0) { fl_ += T.fmx * ((S(lp[1] * T.fdr + T.fbi) - T.bt) * T.dg - lp[1]); fr += T.fmx * ((S(lp[3] * T.fdr + T.fbi) - T.bt) * T.dg - lp[3]); }
      f32 vl = 0, vr = 0; const f32 b2 = T.fbr, b1 = (1 - b2) * .4f, b0 = 1 - b2 - b1;
      for (auto& V : fg3) { V.a += V.d; if (V.a < 1e-5f) continue; V.p1 += V.f1; if (V.p1 >= 1) V.p1 -= 1; V.p2 += V.f2; if (V.p2 >= 1) V.p2 -= 1; V.p3 += V.f1 * .5f; if (V.p3 >= 1) V.p3 -= 1;
        const f32 a = b0 * rd(t0, V.p1) + b1 * t1[(int)(V.p1 * TS)] + b2 * rd(t2, V.p1), c = b0 * rd(t0, V.p2) + b1 * t1[(int)(V.p2 * TS)] + b2 * rd(t2, V.p2), u = t1[(int)(V.p3 * TS)] * T.fsub * .7f;
        vl += V.a * (a * (1 - V.pan * .6f) + c * .4f + u); vr += V.a * (c * (1 + V.pan * .6f) + a * .4f + u); }
      fl4[0] += fcut * (vl - fl4[0]); fl4[1] += fcut * (fl4[0] - fl4[1]); fl4[2] += fcut * (vr - fl4[2]); fl4[3] += fcut * (fl4[2] - fl4[3]); const f32 wl0 = fl4[1], wr0 = fl4[3];
      exc *= excD; excT += (exc * .55f + bow - excT) * .004f;
      const f32 xi = (fl_ + fr) * .5f * T.fnd + (wl0 + wr0) * .3f + (pl + pr) * .3f, xd = (xi - rx2) * 5, nzz = (R() * 2 - 1) * excT; rx2 = rx1; rx1 = xi;
      f32 re = 0, ro = 0; for (int i = 0; i < 12; i += 2) { f32 y = mb[i] * xd + mn_[i] * mw[i] * nzz + ma1[i] * my1[i] - ma2[i] * my2[i]; my2[i] = my1[i]; my1[i] = y; re += y * mg[i]; const int j = i + 1; y = mb[j] * xd + mn_[j] * mw[j] * nzz + ma1[j] * my1[j] - ma2[j] * my2[j]; my2[j] = my1[j]; my1[j] = y; ro += y * mg[j]; }
      const f32 rl = S((ro + re * .35f) * T.rdr) * K.res, rr = S((re + ro * .35f) * T.rdr) * K.res;
      f32 nl = 0, nr = 0, hl = 0, hr = 0, vl2 = 0, vr2 = 0;
      if (nj > .002f) {
        for (auto& B : birds) { B.a += (B.at - B.a) * .0005f; if (B.a < 1e-5f) continue; B.f += (B.ft - B.f) * .0007f; B.p += B.f; if (B.p >= 1) B.p -= 1; B.p2 += B.f * 1.0035f; if (B.p2 >= 1) B.p2 -= 1; const f32 o = (sn(B.p) + .8f * sn(B.p2)) * .6f * B.a; hl += o * (1 - B.pan); hr += o * B.pan; }
        for (auto& G : drops) { if (G.a < .0004f) continue; G.a *= G.d; G.e += (1 - G.e) * .006f; G.f *= G.g; if (G.f > .2f) G.a = 0; G.p += G.f; if (G.p >= 1) G.p -= 1; const f32 o = sn(G.p) * G.a * G.e; nl += o * (1 - G.pan); nr += o * G.pan; }
        const f32 n1 = R() * 2 - 1, n2 = R() * 2 - 1; wv += (wvT - wv) * .0006f; f32 ve = 0, vo = 0;
        for (int i = 0; i < 8; i++) { auto& O = eo[i]; O.a += (O.at - O.a) * .0005f; const f32 q = O.b * (i & 1 ? n1 : n2) + O.c1 * O.y1 - O.c2 * O.y2; O.y2 = O.y1; O.y1 = q; if (i & 1) vo += q * O.a; else ve += q * O.a; } vl2 = vo + ve * .3f; vr2 = ve + vo * .3f;
        nz[4] += .035f * (n1 - nz[4]); nz[5] += .035f * (n2 - nz[5]); nz[6] += .008f * (nz[4] - nz[6]); nz[7] += .008f * (nz[5] - nz[7]); vl2 += (nz[4] - nz[6]) * wv; vr2 += (nz[5] - nz[7]) * wv; }
      wg += ((fz ? 0 : 1) - wg) * .003f; if (!(fz && wg < .01f)) gw++; const int gi = gw & (GB - 1);
      if (!fz || wg >= .01f) { const f32 ff = T.fnd * .5f + .5f * eff[14]; gl_[gi] = wg * S(wl0 * .8f + fl_ * ff + rl + (nl + hl) * .6f + pr * T.gfb); gr_[gi] = wg * S(wr0 * .8f + fr * ff + rr + (nr + hr) * .6f + pl * T.gfb); TOUCHMEM(gl_+gi) TOUCHMEM(gr_+gi) }
      gn += T.dens; if (gn >= 1) { gn -= 1 + (R() - .5f) * .8f; if (K.par > .001f) spawn(); }
      f32 p0 = 0, p1 = 0;
      for (auto& G : gr) { if (!G.on) continue; const f32 u = G.n * G.il, u1 = u * (1 - u), w = 16 * u1 * u1, f = G.pf; const int a = G.pi & (GB - 1), c = (G.pi + 1) & (GB - 1); TOUCHMEM(gl_+a) TOUCHMEM(gr_+a) TOUCHMEM(gl_+c) TOUCHMEM(gr_+c)
        const f32 v1 = gl_[a] + (gl_[c] - gl_[a]) * f, v2 = gr_[a] + (gr_[c] - gr_[a]) * f; p0 += (v1 * .7f + v2 * .3f) * w * G.l; p1 += (v2 * .7f + v1 * .3f) * w * G.r; const f32 q = f + G.inc; const int k = fl(q); G.pi += k; G.pf = q - k; if (++G.n >= G.len) G.on = 0; }
      pl = p0; pr = p1; p0 = p0 * K.par + nl + hl * .4f; p1 = p1 * K.par + nr + hr * .4f;
      const f32 dL = fl_ * K.fnd + wl0, dR = fr * K.fnd + wr0;
      ap += apr; if (ap >= 1) ap -= 1; const f32 ph = sn(ap) * T.apm; aw++;
      f32 d = -(K.adl + 170 + ph); int q = fl(d); f32 f = d - q; const f32 a1 = al_[(aw + q) & (AB-1)] * (1 - f) + al_[(aw + q + 1) & (AB-1)] * f; TOUCHMEM(al_+((aw+q)&(AB-1)))
      d = -(K.adl * .83f + 170 - ph); q = fl(d); f = d - q; const f32 a2 = ar_[(aw + q) & (AB-1)] * (1 - f) + ar_[(aw + q + 1) & (AB-1)] * f; TOUCHMEM(ar_+((aw+q)&(AB-1)))
      const f32 no = (R() * 2 - 1) * T.ans; as[4] += .004f * (a1 - as[4]); as[5] += .004f * (a2 - as[5]);
      const f32 i1 = S(((dL + rl + p0) * .5f + no) * T.adr * .5f + (a2 - as[5]) * T.afb), i2 = S(((dR + rr + p1) * .5f - no) * T.adr * .5f + (a1 - as[4]) * T.afb);
      as[0] += T.acf * (i1 - as[0]); as[1] += T.acf * (as[0] - as[1]); as[2] += T.acf * (i2 - as[2]); as[3] += T.acf * (as[2] - as[3]); al_[aw & (AB-1)] = as[1]; ar_[aw & (AB-1)] = as[3]; TOUCHMEM(al_+(aw&(AB-1))) TOUCHMEM(ar_+(aw&(AB-1)))
      const f32 aL = (a1 - as[4]) * K.aby + vl2, aR = (a2 - as[5]) * K.aby + vr2; aenv += (fabsf(aL) + fabsf(aR) - aenv) * .0004f;
      f32 ml = dL + rl + p0 + aL, mr = dR + rr + p1 + aR, x1 = ml * .5f + hl * .5f, x2 = mr * .5f + hr * .5f; const int w = apw = (apw + 1) & 1023; static const int AN[4] = {241,433,317,577};
      for (int i = 0; i < 4; i++) { f32* bf = apb_[i]; const f32 z = bf[(w - AN[i]) & 1023], x = i < 2 ? x1 : x2, v = x - z * .6f; bf[w] = v; if (i < 2) x1 = z + v * .6f; else x2 = z + v * .6f; }
      fw = (fw + 1) & (FL - 1); f32 sm = 0; fp += .35f / sr; if (fp > 1) fp -= 1; const f32 mo_ = 9 + 8 * sn(fp);
      for (int j = 0; j < 8; j++) { const f32* bf = fd_[j]; f32 o; if (j & 1) { const f32 dd = dl[j] - mo_; const int qi = (int)dd; const f32 ff = dd - qi; o = bf[(fw - qi) & (FL-1)] * (1 - ff) + bf[(fw - qi - 1) & (FL-1)] * ff; } else o = bf[(fw - dl[j]) & (FL-1)]; TOUCHMEM(bf+((fw-dl[j])&(FL-1)))
        fL[j] += T.dmp * (o - fL[j]); fo[j] = fL[j] * fG[j]; sm += fo[j]; }
      sm *= .25f; for (int j = 0; j < 8; j++) { fd_[j][fw] = fo[j] - sm + (j & 1 ? x1 : x2) * .5f + 1e-18f; TOUCHMEM(fd_[j]+fw) }
      const f32 *o = fo, wl = (o[0] + o[2] - o[4] + o[6] + o[1] * .5f) * .6f, wr = (o[1] - o[3] + o[5] + o[7] + o[0] * .5f) * .6f;
      ml = ml * K.dry + wl * K.wet + sub; mr = mr * K.dry + wr * K.wet + sub;
      hp[0] += .0028f * (ml - hp[0]); hp[1] += .0028f * (mr - hp[1]); const f32 g = 1.5f + .45f * nj; ml = (ml - hp[0]) * g; mr = (mr - hp[1]) * g;
      const f32 pk = mx(mx(fabsf(ml), fabsf(mr)), 1e-6f), tg = pk > .75f ? .75f / pk : 1; lim += (tg - lim) * (tg < lim ? .02f : .00003f);
      oL[s] = S(ml * lim) * vol; oR[s] = S(mr * lim) * vol;
      lv[0] += (fabsf(dL) + fabsf(sub) * .5f - lv[0]) * .0006f; lv[1] += (fabsf(rl) + fabsf(rr) - lv[1]) * .0006f; lv[2] += (fabsf(p0) + fabsf(p1) - lv[2]) * .0006f; lv[3] += (fabsf(aL) + fabsf(aR) - lv[3]) * .0006f; const f32 op = fabsf(oL[s]); peak = op > peak ? op : peak * .99985f;
    }
  }
};
} // namespace noc
