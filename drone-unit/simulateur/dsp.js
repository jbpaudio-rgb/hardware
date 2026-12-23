// NOCTURNE - moteur sonore. Une seule classe, sans dependance, pensee pour etre portee en C++ sur Daisy Seed.
// Le meme fichier tourne dans l'AudioWorklet, dans le repli ScriptProcessor et dans les tests Node.
class Nocturne {
  // Ordre des parametres (0..1, sauf root en demi-tons au-dessus de do1)
  static NAMES = ['mass','tension','depth','motion','darkness','dissolve',
    'sub','root','tone','events','abyss','grain','matter','behaviour','fnd','res','par','aby','power','tfnd','tres','tpar','taby','world'];
  constructor(sr) {
    this.sr = sr; this.CT = 64; this.ct = 0;
    const F = n => new Float32Array(n), N = Nocturne.NAMES.length;
    this.base = F(N); this.base.set([.5,.2,.55,.35,.3,.2,.5,9,.5,.4,.3,.5,.35,.33,1,1,1,1,0,1,1,1,1,0]);
    this.cur = F(N); this.cur.set(this.base); this.eff = F(N);
    this.vol = 0; this.volT = .7; this.glide = .15; this.g1 = this.base[7];
    this.morph = null; this.ended = false;
    // Marcheurs lents : un par parametre anime
    this.walk = Array.from({length: 8}, () => ({t: 0, a: 0, b: 0, g: 0}));
    // FOUNDATION
    const T = 2048, mk = h => { const t = F(T + 1); let m = 0;
      for (let i = 0; i <= T; i++) { let s = 0; for (let k = 1; k < h.length; k++) s += h[k] * Math.sin(2 * Math.PI * k * i / T + k * k * .7); t[i] = s; m = Math.max(m, Math.abs(s)); }
      for (let i = 0; i <= T; i++) t[i] /= m; return t; };
    this.tabs = [mk([0,1,.28,.1,.03]), mk([0,.8,0,.5,0,.36,0,.25,0,.14,0,.1]), mk([0,.7,.4,.3,.35,.5,.42,.3,.32,.2,.1,.16,.12,.08,.09,.06,.05,.05,.04])];
    this.layers = Array.from({length: 7}, (_, i) => ({p1: Math.random(), p2: Math.random(), f1: .001, f2: .001, amp: 0, fade: 0, up: 1, sp: .3,
      ratio: i ? 0 : 1, pick: 9, seed: Math.random(), beat: .3 + Math.random(), bp: Math.random() * 6.28, br: .02 + Math.random() * .06,
      pan: i ? (i % 2 ? -1 : 1) * (.25 + i * .1) : 0, w0: 1, w1: 0, w2: 0}));
    this.subP = 0; this.subF = .001; this.lp = F(4); this.cut = .1;
    // RESONATOR
    this.M = 12; this.my1 = F(12); this.my2 = F(12); this.ma1 = F(12); this.ma2 = F(12); this.mb = F(12); this.mn = F(12); this.mw = F(12);
    this.mg = F(12); this.mf = F(12); this.rx1 = 0; this.rx2 = 0; this.exc = 0; this.excT = 0; this.excD = .999; this.hit = .3;
    this.ratios = [[1,2,3,4,5,6,7,8,9,10,11,12],[1,1.59,2.14,2.3,2.65,2.92,3.16,3.5,3.6,4.06,4.15,4.6],[.5,1,1.2,1.5,2,2.51,2.67,3.01,4.17,5.43,6.8,8.21]];
    this.ta = 0; this.tx = .5; this.ty = 0; this.wg = 1; this.fz = 0;
    // TACTILE : doigts, trace du geste, fantome, profondeur (duree d'appui), vitesse
    this.pts = []; this.tr = []; this.ghost = null; this.held = 0; this.deep = 0; this.speed = 0; this.zone = -1; this.lx = .5; this.dec = 0; this.fcut = .1; this.fl4 = F(4);
    this.fing = Array.from({length: 3}, () => ({p1: 0, p2: .3, p3: 0, f1: 0, f2: 0, r: 0, a: 0, at: 0, d: 0, pan: 0, up: 0}));
    // NATURE : accords, cloches accordees, oiseaux, gouttes, vent
    this.ratN = [[1,1.25,1.5,1.6667,2,2.25,2.5,3,3.3333,4,4.5,5],[1,1.25,1.5,2,2.25,2.5,3,3.3333,4,4.5,5,6],[2,2.25,2.5,3,3.3333,4,4.5,5,6,6.6667,8,9]];
    // Une harmonie commune : drone, doigt, cloches, flutes, gouttes et vent lisent tous le meme accord
    this.chords = [[1,1.25,1.5,1.125],[1.3333,1.6667,1,1.25],[.8333,1,1.25,1.5],[1,1.25,1.5,1.875],[1.3333,1.6667,1,1.125],[1.125,1.3333,1.6667,1],[.75,1.125,1.3333,1.875],[1,1.4063,1.5,1.875]];
    this.chi = 0; this.cht = 15; this.tn = [1,1.125,1.25,1.5];
    this.birds = Array.from({length: 3}, () => ({n: 0, d: Math.random() * 4, p2: 0, u: 0, p: 0, f: 0, ft: 0, a: 0, at: 0, pan: .5, vb: 0}));
    this.run = {n: 0, t: 0, k: 0, s: 1}; this.sou = 0;
    this.drops = Array.from({length: 8}, () => ({a: 0, e: 0, f: 0, g: 1, d: .99, p: 0, pan: .5}));
    // Vent chante : huit resonateurs accordes sur l'accord
    this.eo = Array.from({length: 8}, () => ({a: 0, at: 0, c1: 0, c2: 0, b: 0, y1: 0, y2: 0, f: 0, ph: Math.random() * 6.28}));
    this.nz = F(10); this.sea = 0; this.wv = 0; this.wvT = 0; this.nj = 0;
    // PARTICLES
    this.GB = 1 << 18; this.gl = F(this.GB); this.gr = F(this.GB); this.gw = 0; this.gn = 0;
    this.grains = Array.from({length: 24}, () => ({on: false, p: 0, i: 1, n: 0, len: 1, l: 0, r: 0}));
    this.pl = 0; this.pr = 0;
    // ABYSS
    this.AB = 1 << 15; this.al = F(this.AB); this.ar = F(this.AB); this.aw = 0; this.ap = 0; this.as = F(8); this.aenv = 0; this.surge = 0; this.surgeT = 0;
    // ESPACE : reseau de 8 retards
    const k = sr / 48000; this.dl = [1687,2053,2389,2767,3181,3557,3989,4447].map(v => Math.round(v * k));
    this.fd = this.dl.map(() => F(8192 * Math.ceil(k))); this.FM = this.fd[0].length - 1; this.fw = 0; this.fl = F(8); this.fg = F(8); this.fo = F(8); this.fp = 0;
    this.apb = [F(1024), F(1024), F(1024), F(1024)]; this.apn = [241, 433, 317, 577]; this.apw = 0;
    this.hp = F(4); this.lim = 1; this.lv = F(4); this.peak = 0;
    this.k = {}; this.control(); this.ka = Object.assign({}, this.k);
  }
  msg(m) {
    if (m.t === 'set') { this.base[m.i] = m.v; if (this.morph) this.morph.mask[m.i] = 0; }
    else if (m.t === 'all') { this.base.set(m.v); this.morph = null; }
    else if (m.t === 'morph') this.morph = {from: this.base.slice(), to: Float32Array.from(m.v), mask: new Uint8Array(m.v.length).fill(1), p: 0, dur: Math.max(.05, m.dur)};
    else if (m.t === 'stop') this.morph = null;
    else if (m.t === 'vol') this.volT = m.v;
    else if (m.t === 'touch') {
      const n = this.pts.length; this.pts = m.p;
      if (m.p.length > n) { const q = m.p[m.p.length - 1]; if (this.base[20] > .5) this.strike(q[0], .5 + q[1] * .8); if (!n) { this.tr = []; this.ghost = null; this.held = 0; this.speed = 0; this.lx = q[0]; this.zone = Math.floor(q[0] * 7.99); if (this.ta < .1) this.tx = q[0]; } }
      if (!m.p.length && n) this.release();
    }
  }
  // Le doigt se leve : le geste revient en echo, et un appui long laisse sa note dans le drone
  release() {
    if (this.tr.length > 25) this.ghost = {i: 0, a: .72, gap: .25};
    if (this.deep > .35 && this.base[19] > .5) { const L = this.layers[2 + Math.floor(Math.random() * 4)]; L.next = this.fing[0].r; L.up = 0; L.sp = .8; }
  }
  inCh(v) { while (v >= 1.99) v /= 2; while (v < .995) v *= 2; return this.tn.some(q => Math.abs(q - v) < .012); }
  strike(x, a) { if (this.cur[23] > .5) { const T = this.ratN[Math.min(1, Math.floor(this.cur[12] * 2))]; let k = Math.round(x * 11), n = 0; while (n < 11 && !this.inCh(T[(k + n) % 12])) n++; x = ((k + n) % 12) / 11; a *= 1; a = Math.min(a, .8); } this.hit = x; this.exc = Math.max(this.exc, a); this.excD = Math.exp(-1 / (this.sr * (.03 + Math.random() * .09))); }
  ratioFor(L, i, t) {
    const lo = [1,2,1.5,2,3,1,4,3,1.5], mid = [1.2,1.25,1.5,1.7778,2.25,2.4,1.125,2,3], hi = [1.0667,1.4063,1.75,1.375,1.8877,2.1333,2.8284,1.0293,3.75];
    if (i === 0) return 1;
    if (Math.random() < this.cur[23]) { // une note de l'accord, registre selon la couche, sans doubler une voisine
      const C = this.chords[this.chi]; if (i === 1) return C[0]; if (i === 2) return C[2];
      let v = 1; for (let k = 0; k < 5; k++) { v = this.tn[Math.floor(Math.random() * 4)] * [1,1,1,2,2,4,4][i] * (i > 3 && Math.random() < .3 ? .5 : 1); if (!this.layers.some(q => q !== L && Math.abs(q.ratio - v) < .01)) break; }
      return v;
    }
    const r = Math.random(), pool = r < 1 - t * 1.9 ? lo : (Math.random() < (t - .45) * 1.8 ? hi : (t < .12 ? lo : mid));
    let v = pool[Math.floor(Math.random() * pool.length)];
    return i < 3 && v > 2.5 ? v / 2 : v;
  }
  // Tout ce qui evolue lentement, a cadence reduite
  control() {
    const dt = this.CT / this.sr, c = this.cur, e = this.eff, B = this.base, R = Math.random, cl = v => v < 0 ? 0 : v > 1 ? 1 : v;
    if (this.morph) { const m = this.morph; m.p = Math.min(1, m.p + dt / m.dur); const s = m.p * m.p * (3 - 2 * m.p);
      for (let i = 0; i < B.length; i++) if (m.mask[i]) B[i] = m.from[i] + (m.to[i] - m.from[i]) * s;
      if (m.p >= 1) { this.morph = null; this.ended = true; } }
    const sm = 1 - Math.exp(-dt / .06); for (let i = 0; i < c.length; i++) if (i !== 7) c[i] += (B[i] - c[i]) * (i === 23 && !this.morph ? 1 - Math.exp(-dt / 1.6) : sm);
    // Glide de la note : deux etages, depart et arrivee en douceur, 5 s au plus court (MOTION a zero), 20 s au maximum (suit MOTION tel qu'il evolue)
    this.glide = .15 * 5 * Math.pow(4, e[3]); const gk = 1 - Math.exp(-dt / this.glide); this.g1 += (B[7] - this.g1) * gk; c[7] += (this.g1 - c[7]) * gk;
    // DARK EVOLUTION
    const b = c[13] * 3, D = c[4], M = c[3], rate = .012 * Math.pow(45, M) * (1 + 2 * c[18]), amt = (1 + 1.4 * c[18]) * (.05 + .1 * Math.min(b, 2) + .06 * Math.max(0, b - 2)) * (.45 + D);
    const P = c[18]; // INTENSITE : 0 doux, 0.5 intense, 1 extreme. A 0, tout reste comme avant
    const J = c[23], un = cl(b - 1) * (1 - J), co = cl(b - 2) * (1 - J), sun = cl(b - 2) * J, riv = Math.max(0, 1 - Math.abs(b - 2) * .8) * J, brz = Math.max(0, 1 - Math.abs(b - 1)) * J;
    for (const w of this.walk) { w.t -= dt * rate; if (w.t <= 0) { w.t = .5 + R(); w.g = (R() + R() - 1) * 2 * (R() < D * .3 ? 1.6 : 1); }
      const q = 1 - Math.exp(-dt * rate * 3); w.a += (w.g - w.a) * q; w.b += (w.a - w.b) * q; }
    const W = this.walk;
    for (let i = 0; i < c.length; i++) e[i] = c[i];
    e[0] = cl(c[0] + W[0].b * amt); e[1] = cl(c[1] + W[1].b * amt * .8 + un * .16 + co * .06); e[2] = cl(c[2] + W[2].b * amt * .5);
    e[3] = cl(c[3] + W[3].b * amt * .5); e[4] = cl(c[4] + W[4].b * amt * .4 + co * .1); e[5] = cl(c[5] + W[5].b * amt + co * .3);
    e[10] = cl(c[10] + W[6].b * amt + un * .06 + co * .25); e[12] = cl(c[12] + W[7].b * amt * 1.2);
    e[1] = cl(e[1] * (1 + .6 * P)); e[5] = cl(e[5] * (1 + .4 * P)); e[10] = cl(e[10] * (1 + .8 * P) + .12 * P);
    const ev = (.01 + .3 * c[9] * c[9]) * (.25 + M * 1.3) * (.3 + b * .5) * (1 + 2 * P) * (1 + 2.2 * J) * dt;
    if (R() < ev) this.strike(R() * R(), (.12 + R() * (.25 + D * .5)) * (1 + P));
    if (R() < ev * co * .5) this.surgeT = .4 + R() * .6; this.surgeT *= Math.exp(-dt / 2.5); this.surge += (this.surgeT - this.surge) * dt * 2;
    // TACTILE : une enveloppe commune, puis une fonction par moteur branche
    const Q = {on: 0, w: 0, x: this.tx, y: 0}, live = this.pts.length > 0;
    if (live) { Q.on = Q.w = 1; Q.x = this.pts[0][0]; Q.y = this.pts[0][1]; this.held += dt; if (++this.dec % 8 === 0 && this.tr.length < 1500) this.tr.push(Q.x, Q.y); }
    else if (this.ghost) { const G = this.ghost, d = c[4]; // l'echo derive un peu plus a chaque passage, selon DARKNESS
      if (G.gap > 0) G.gap -= dt; else { if (++this.dec % 8 === 0) G.i += 2; if (G.i >= this.tr.length) { G.i = 0; G.a *= .66; G.gap = .3 + R() * 1.2 * (1.3 - M); G.o = (R() - .5) * d * .5; if (G.a < .14) this.ghost = null; }
        else { Q.w = G.a; Q.x = cl(this.tr[G.i] + (G.o || 0)); Q.y = this.tr[G.i + 1] * (.5 + G.a * .5); } } }
    this.gx = Q.x; this.gy = Q.y; this.gwt = Q.w;
    this.ta += (Q.w - this.ta) * (1 - Math.exp(-dt / (Q.w > this.ta ? .035 : .8)));
    this.deep += ((live ? 1 - Math.exp(-this.held / 3.5) : 0) - this.deep) * (1 - Math.exp(-dt / (live ? .1 : 2.5)));
    if (Q.w) { const q = 1 - Math.exp(-dt / .05); this.speed += (Math.min(1, Math.abs(Q.x - this.lx) / dt / 1.6) - this.speed) * (1 - Math.exp(-dt / .09)); this.lx = Q.x; this.tx += (Q.x - this.tx) * q; this.ty += (Q.y - this.ty) * q;
      const z = Math.floor(Q.x * 7.99); if (z !== this.zone) { if (c[20] > .5 && this.zone >= 0) this.strike((z + .5) / 8, (.35 + Q.y * .6 + this.speed * .3) * Q.w); this.zone = z; } } else this.speed *= .99;
    const ta = this.ta, ty = this.ty, dp = this.deep, sp = this.speed, tF = ta * c[19] * c[14], tR = Q.on * c[20], tP = ta * c[21] * c[16], tA = ta * c[22] * c[17];
    // Le drone recule pour laisser la place au doigt
    const duck = 1 - ta * (.25 + .35 * ty) * Math.min(1, c[19] * c[14] + c[20] * c[15] + c[21] * c[16] + c[22] * c[17]);
    // NATURE : l'accord change lentement (MOTION), TENSION ouvre des accords plus colores
    if (J > .5 && (this.cht -= dt) <= 0) { const n = 3 + Math.floor(Math.min(.99, c[1]) * 5.5); let k = this.chi; while (k === this.chi) k = Math.floor(R() * n);
      this.chi = k; this.tn = this.chords[k].map(v => v < 1 ? v * 2 : v).sort((a, b) => a - b); this.cht = 38 * Math.pow(.24, M) * (.7 + R() * .6);
      this.layers.forEach((L, i) => { if (i && (i < 3 || !this.inCh(L.ratio))) { L.up = 0; L.sp = 1.2 + R() * 3.5; } }); }
    // Couches de FOUNDATION
    const f0 = 32.703 * Math.pow(2, e[7] / 12) / this.sr, t = e[1], mut = (.006 + .1 * D * M + .02 * b) * (.15 + D) * dt;
    let sum = 0;
    this.layers.forEach((L, i) => {
      const far = (Math.abs(t - L.pick) > .2 || (L.pj !== undefined && Math.abs(J - L.pj) > .45)) && i;
      if (L.up && i && (far || R() < mut)) { L.up = 0; L.sp = far ? .8 : 3 + R() * 9 * (1.2 - M); }
      L.fade += ((L.up ? 1.02 : -.02) - L.fade) * (1 - Math.exp(-dt / (L.sp * .4))); if (L.fade > 1) L.fade = 1;
      if (!L.up && L.fade <= 0) { L.fade = 0; L.ratio = L.next || this.ratioFor(L, i, t); L.next = 0; L.pick = t; L.pj = J; L.up = 1; }
      if (!L.ratio) { L.ratio = this.ratioFor(L, i, t); L.pick = t; L.pj = J; }
      L.bp += 6.283 * dt * L.br * (.3 + M * 3) * (1 + 1.3 * J);
      const on = cl(e[0] * 6.6 + 1 - i), breathe = .72 - .2 * J + (.28 + .18 * J) * Math.sin(L.bp), h = (i ? 1 : 1 - .35 * J) / (1 + .35 * (1 - .7 * J) * Math.max(0, L.ratio - 1));
      L.at = on * L.fade * breathe * h; sum += L.at * L.at;
      const bright = cl(e[12] * .9 + .3 * Math.sin(L.bp * .73 + i)), odd = .5 + .5 * Math.sin(L.bp * .41 + i * 2);
      L.w2 = bright * .7 * (1 - .93 * J); L.w1 = (1 - L.w2) * odd * .7 * (1 - .7 * J); L.w0 = 1 - L.w1 - L.w2;
      // battement en Hz + derive en cents, poussee par ABYSS
      const beat = L.beat * (.12 + .3 * J + t * t * 5 * (1 - .85 * J)) * (1 + 2 * P * (1 - J)) / this.sr, cents = Math.sin(L.bp * .29 + i * 1.7) * (1.5 + (t * t * 26 + un * 10) * (1 - J)) * (1 + 1.6 * P * (1 - J)) + (i ? (1 - J) * this.aenv * 45 * Math.sin(L.bp * 1.9) : 0);
      const f = f0 * 2 * L.ratio * Math.pow(2, cents / 1200); L.f1 = f - beat / 2; L.f2 = f + beat / 2; });
    this.subF = f0; const K = this.k || (this.k = {});
    const g = .4 * (1 - .2 * J) / Math.pow(.6 + sum, .32) * (1 + W[0].a * (.2 + D * .4)); for (const L of this.layers) L.ag = L.at * g * duck;
    { // Voix des doigts : jusqu'a trois notes harmoniques, hors du filtre du drone
      const h = J > .5 ? [...this.tn, ...this.tn.map(v => v * 2)] : t < .4 ? [1, 1.5, 2, 2.5, 3, 4, 5, 6] : t < .7 ? [1, 1.5, 1.7778, 2.4, 3, 3.5556, 4.8, 6] : [1.0667, 1.4063, 2.1333, 2.8284, 3.75, 4.2667, 5.6569, 7.5];
      for (let i = 0; i < 3; i++) { const V = this.fing[i], q = live ? this.pts[i] : i === 0 && Q.w ? [Q.x, Q.y] : null;
        if (q) { const want = h[Math.min(7, Math.floor(q[0] * 8))]; if (V.a < .004 || !V.r) V.r = want; V.r += (want - V.r) * (1 - Math.exp(-dt / .07)); V.y = q[1]; V.pan = (q[0] - .5) * 1.1; }
        const go = q ? (live ? 1 : Q.w) * (.16 + .5 * V.y) : 0; V.up += (go - V.up) * (1 - Math.exp(-dt / (go > V.up ? .05 : 1.1)));
        const f = f0 * 2 * V.r, bt = (.4 + t * 3 + dp * 1.5) * (1 + P) / this.sr; V.f1 = f - bt / 2; V.f2 = f + bt / 2; V.at = V.up * c[19] * c[14] / (1 + .1 * V.r); }
      this.fcut = 1 - Math.exp(-6.283 * Math.min(.4, 500 * Math.pow(16, cl(ty * .75 + sp * .35 + P * .15)) / this.sr)); K.fsub = dp * .8 * (1 - .6 * J); K.fbr = cl(.15 + .7 * ty + .2 * dp) * (1 - .55 * J); }
    K.fnd = Math.max(0, e[14]) * (1 - .8 * e[5] * e[16]); K.sub = e[6] * .42 * e[14] * (1 + .6 * W[2].a) * (1 - .72 * J);
    this.cut = 1 - Math.exp(-6.283 * Math.min(.4, (180 * (1 + 3.4 * J + 1.5 * sun) * (1 + 2.2 * P) * Math.pow(26, e[12]) * (1 + .4 * W[3].b * .5)) / this.sr));
    // Modes du RESONATOR
    const mt = e[12] * 2, z = Math.min(1, Math.floor(mt)), zf = mt - z, A = this.ratios[z], C = this.ratios[z + 1], rf = f0 * 4, t60 = (1 + dp * c[20]) * (1.6 * (1 - J) + (.5 + 3 * e[12]) * J) + 7 * (1 - Math.abs(e[12] - .7)) * (.5 + e[2] * .6) * (1 - .7 * J), AN = this.ratN[z], CN = this.ratN[z + 1];
    const tx = tR > .5 ? this.tx : this.hit, foc = (tR > .5 ? 32 : 14) + 200 * J;
    for (let i = 0; i < 12; i++) { let f = rf * ((A[i] + (C[i] - A[i]) * zf) * (1 - J) + (AN[i] + (CN[i] - AN[i]) * zf) * J) * (1 + .004 * t * Math.sin(this.layers[i % 7].bp + i)); if (f > .3) f = .3;
      const r = Math.pow(.001, 1 / (t60 * this.sr * (1 / (1 + i * .09)))); this.ma1[i] = 2 * r * Math.cos(6.28318 * f); this.ma2[i] = r * r; this.mb[i] = (1 - r * r) / 2; this.mn[i] = Math.sqrt(this.mb[i]) * 1.5;
      const d = i / 11 - tx; this.mw[i] = Math.exp(-d * d * foc); this.mg[i] = 1 / (1 + i * .13); }
    K.res = e[15] * (1 - .4 * J) * (.35 + .45 * e[12]) * (1 + .3 * ta * c[20]); K.rdr = 1.3 * (1 + 2.5 * P * (1 - .8 * J)); K.fdr = 1 + 3 * P + 9 * P * P * (.4 + .8 * e[0]); K.fmx = Math.min(1, P * 4) * (1 - .85 * J); K.fbi = .3 * P; this.bow = tR * (.025 + ty * ty * .16 + sp * .12 + dp * .04);
    // PARTICLES
    K.dens = (1.5 + 34 * e[5] * e[5]) * (1 + 1.8 * P) / this.sr; K.par = e[16] * Math.pow(e[5], .7) * 1.15 * (1 - .25 * J); K.gfb = e[5] * (.35 + .4 * P); this.gp = P; this.gj = J; this.gsize = (.03 + .85 * e[11] * e[11]) * this.sr; this.gt = t; this.gc = co; this.gsize = Math.max(this.gsize, .22 * J * this.sr);
    // Doigt sur PARTICLES : la memoire se fige et on la parcourt
    this.fz = live && c[21] * c[16] > .5 ? 1 : 0; this.tp = tP; K.dens += tP * (8 + 30 * ty + 20 * sp) / this.sr; K.par = Math.max(K.par, tP * (1.1 + 1.7 * ty)); this.gsize += tP * ((.09 + .5 * dp) * (1 - .7 * sp) * this.sr - this.gsize); this.gdp = tP * dp;
    // ABYSS
    const y = cl(e[10] + this.surge * .4 * (1 - J) + tA * ty * .75); K.aby = e[17] * y * .5 * (1 + .9 * P); K.afb = .35 + y * .8 + .25 * P + tA * dp * .2; K.aby += tA * ty * .25; K.adr = (1 + y * 5) * (1 + 2 * P); K.apm = (4 + 160 * y * D); K.adl = Math.exp(Math.log(.045 + .33 * (1 - y * .6)) * (1 - tA) + Math.log(.3 * Math.pow(.02, this.tx)) * tA) * this.sr; this.apr = (.05 + D * D * 9 * y) / this.sr;
    // En NATURE, ABYSS devient un echo doux et du vent
    K.aby *= 1 - .6 * J; K.afb = K.afb * (1 - J) + (.3 + .3 * y) * J; K.adr = K.adr * (1 - J) + 1.5 * J; K.apm *= 1 - .8 * J;
    this.nature(dt, J, y, brz, riv, sun, P, e, c, f0, tA, ty, tP);
    K.acf = Math.min(.6, 6.283 * (260 + 2600 * y * (.4 + e[12])) / this.sr); K.ans = y * y * (.02 + .07 * D) * (1 - J);
    // ESPACE
    const T60 = 1.5 * Math.pow(18, e[2]); for (let j = 0; j < 8; j++) this.fg[j] = Math.pow(.001, this.dl[j] / (T60 * this.sr));
    K.dmp = 1 - Math.exp(-6.283 * (900 * Math.pow(9, e[8])) / this.sr); K.wet = Math.min(1.15, Math.pow(e[2], .8) * .95 + (ta * .1 + dp * .25) * Math.min(1, c[19] + c[20] + c[21] + c[22])); K.dry = 1 - .55 * e[2];
    this.vol += (this.volT - this.vol) * sm;
  }
  // Halos et gouttes (PARTICLES), vent chante (ABYSS). Cadence reduite ; le son se fait dans process
  nature(dt, J, y, brz, riv, sun, P, e, c, f0, tA, ty, tP) {
    const R = Math.random, cl = v => v < 0 ? 0 : v > 1 ? 1 : v, sr = this.sr, tn = this.tn, on = J * e[16]; this.nj = J;
    const sc = (k, lo) => { let f = f0 * sr; while (f < lo) f *= 2; return f * tn[((k % 4) + 4) % 4] * Math.pow(2, Math.floor(k / 4)); };
    // Un souffle commun d'environ 50 s : tantot les halos, tantot le vent et les gouttes
    this.sou += dt * (.07 + .12 * e[3]); const br = .5 + .5 * Math.sin(this.sou), liv = (.2 + .8 * e[5]) * (.4 + .9 * e[9]) * (1 + .8 * sun) * (1 + .6 * P);
    // Halos : des notes de l'accord qui emergent sur plusieurs secondes et se chevauchent. Pas de melodie, pas d'attaque
    this.birds.forEach((B, i) => {
      if (!B.n) { B.at = 0; B.d -= dt * (.3 + 1.2 * liv) * (.5 + br); if (B.d <= 0 && on > .05) { B.n = 1; B.u = 0; B.len = (5 + R() * 7) * (1.3 - .5 * e[3]); B.k = Math.floor(R() * 4) + (R() < .35 ? 4 : 0); B.v = (.04 + .035 * R()) * (.6 + .5 * e[5]) / (B.k > 3 ? 1.6 : 1); B.pan = .15 + .7 * R(); B.f = 0; } return; }
      B.u += dt / B.len; B.vb += dt * .9; const want = sc(B.k, 290) * (1 + (.0015 + .006 * e[4]) * Math.sin(B.vb + i * 2)) / sr; if (!B.f) B.f = want; B.ft = want;
      const z = Math.sin(3.1416 * cl(B.u)); B.at = B.v * on * z * z; if (B.u >= 1) { B.n = 0; B.at = 0; B.d = .5 + R() * 6; } });
    // Gouttes : isolees ou par deux ou trois, douces, sans dessin melodique
    const Q = this.run; Q.t -= dt;
    if (Q.t <= 0 && on > .05) { if (Q.n <= 0) { Q.n = 1 + Math.floor(R() * (1.6 + 2 * riv)); Q.k = Math.floor(R() * 6); Q.s = R() < .6 ? 1 : -1; Q.v = .4 + .6 * R(); Q.pan = R(); Q.sp = .15 + .5 * R(); }
      const G = this.drops.find(d => d.a < .0004); if (G) { G.f = sc(Q.k, 560) / sr; G.d = Math.exp(-1 / (sr * (.035 + R() * .08))); G.g = 1 + .5 / sr; G.a = .06 * Q.v * (.5 + .5 * R()) * on * (1 + tP * ty); G.e = 0; G.p = 0; G.pan = cl(Q.pan + (R() - .5) * .3); }
      Q.k = R() < .5 ? Q.k : Math.floor(R() * 7); Q.n--; Q.t = Q.n > 0 ? Q.sp * (.8 + .4 * R()) : (.4 + 7 * R()) / ((.35 + 1.8 * e[5]) * (.4 + e[9]) * (1.4 - br) * (1 + 3.5 * riv + 5 * tP * ty) * (1 + P)); }
    // Vent : chaque note de l'accord se leve et retombe a son rythme
    const w = J * e[17] * cl(y * 1.15 + brz * .2) * (1.25 - .5 * br); this.sea += dt * (.35 + .5 * e[3]);
    this.eo.forEach((o, i) => { const want = sc((i >> 1) + (i & 1) * 2 + (tA > .1 ? Math.floor(this.tx * 4) : 0), 260 + 160 * e[12]) / sr; o.f = o.a < .002 || !o.f ? want : o.f + (want - o.f) * (1 - Math.exp(-dt / 1.5));
      const bw = o.f * (.02 + .03 * y), rr = Math.exp(-3.1416 * bw); o.c1 = 2 * rr * Math.cos(6.283185 * o.f); o.c2 = rr * rr; o.b = Math.sqrt((1 - rr * rr) * .5) * 2.2 * Math.sin(6.283185 * o.f); const g = .5 + .5 * Math.sin(this.sea * (.55 + .13 * i) + o.ph); o.at = w * g * g * .3 / (1 + (i >> 1) * .35); });
    const ph = this.sea / 6.2832 % 1, sw = ph < .24 ? ph * ph / .0576 : Math.exp(-(ph - .24) * 5); this.wvT = J * e[17] * cl((y - .35) * 1.5) * (.1 + sw) * .3;
  }
  spawn() { const G = this.grains.find(g => !g.on); if (!G) return; const R = Math.random, r = R();
    const p = this.gt > .5 ? [1,.5,1.498,.749,2,1.06,.944] : [1,1,.5,2,1,.5,1.498]; let inc = p[Math.floor(R() * p.length)]; if (R() < this.gj) inc = [1,2,1.5,2,1,3,4,1.25][Math.floor(R() * (5 + 3 * this.gp))]; else if (R() < this.gp * .5) inc = [4, .25, 2.828, 1.414, .354, 3][Math.floor(R() * 6)]; if (this.gc > 0 && R() < this.gc * .5) inc *= .5;
    if (R() < (this.gdp || 0) * .45) inc *= R() < .6 ? 2 : .5; inc *= 1 + (R() - .5) * .02 * (1 + this.gc * 4); const len = Math.max(400, Math.min(this.gsize * (.6 + R() * .8), 50000)) | 0;
    let back = 600 + len * Math.max(0, inc - 1) + r * r * this.sr * 3; if (R() < this.tp) back = 700 + len * Math.max(0, inc - 1) + (1 - this.tx) * this.sr * 3.6 + R() * this.sr * .08; else if (R() < .2 * (1 - .7 * this.gj)) { inc = -inc; back = 600 + R() * this.sr * 2; }
    back = Math.min(back, this.GB - 4000);
    const pan = R(), ex = len / this.sr * (this.k.dens * this.sr), a = 1.25 / (1 + Math.min(ex, 24) * .3);
    G.on = true; G.p = this.gw - back; G.i = inc; G.n = 0; G.len = len; G.l = a * Math.cos(pan * 1.5708); G.r = a * Math.sin(pan * 1.5708); }
  process(outL, outR, n) {
    const T = this.tabs, t0 = T[0], t1 = T[1], t2 = T[2], La = this.layers, lp = this.lp, GM = this.GB - 1, AM = this.AB - 1, as = this.as, S = Math.tanh, lv = this.lv, K = this.ka, KT = this.k;
    for (let s = 0; s < n; s++) {
      if (this.ct-- <= 0) { this.ct = this.CT - 1; this.control(); for (const L of La) L.d = (L.ag - L.amp) / this.CT; for (const V of this.fing) V.d = (V.at - V.a) / this.CT; for (const q in KT) { K['_' + q] = (KT[q] - K[q]) / this.CT; } this.kk = this.kk || Object.keys(KT); }
      K.fnd += K._fnd; K.sub += K._sub; K.res += K._res; K.par += K._par; K.aby += K._aby; K.wet += K._wet; K.dry += K._dry; K.adl += K._adl; K.afb = KT.afb; K.adr = KT.adr; K.acf = KT.acf; K.ans = KT.ans; K.apm = KT.apm; K.gfb = KT.gfb; K.dmp = KT.dmp; K.dens = KT.dens;
      let l = 0, r = 0;
      for (let i = 0; i < 7; i++) { const L = La[i]; L.amp += L.d; if (L.amp < 1e-5) continue;
        L.p1 += L.f1; if (L.p1 >= 1) L.p1 -= 1; L.p2 += L.f2; if (L.p2 >= 1) L.p2 -= 1;
        let x = L.p1 * 2048, j = x | 0, f = x - j; const a = L.w0 * (t0[j] + (t0[j + 1] - t0[j]) * f) + L.w1 * (t1[j] + (t1[j + 1] - t1[j]) * f) + L.w2 * (t2[j] + (t2[j + 1] - t2[j]) * f);
        x = L.p2 * 2048; j = x | 0; f = x - j; const c = L.w0 * (t0[j] + (t0[j + 1] - t0[j]) * f) + L.w1 * (t1[j] + (t1[j + 1] - t1[j]) * f) + L.w2 * (t2[j] + (t2[j + 1] - t2[j]) * f);
        const p = L.pan; l += L.amp * (a * (1 - p * .5) + c * .55); r += L.amp * (c * (1 + p * .5) + a * .55); }
      const cu = this.cut; lp[0] += (l - lp[0]) * cu; lp[1] += (lp[0] - lp[1]) * cu; lp[2] += (r - lp[2]) * cu; lp[3] += (lp[2] - lp[3]) * cu;
      this.subP += this.subF; if (this.subP >= 1) this.subP -= 1; const sub = Math.sin(6.283185 * this.subP) * K.sub * .55, mx = KT.fmx, dg = Math.pow(KT.fdr, -.5), bi = KT.fbi, bt = S(bi);
      const fl = lp[1] + mx * ((S(lp[1] * KT.fdr + bi) - bt) * dg - lp[1]), fr = lp[3] + mx * ((S(lp[3] * KT.fdr + bi) - bt) * dg - lp[3]);
      let vl = 0, vr = 0; const VF = this.fing, b2 = KT.fbr, b1 = (1 - b2) * .4, b0 = 1 - b2 - b1;
      for (let i = 0; i < 3; i++) { const V = VF[i]; V.a += V.d; if (V.a < 1e-5) continue;
        V.p1 += V.f1; if (V.p1 >= 1) V.p1 -= 1; V.p2 += V.f2; if (V.p2 >= 1) V.p2 -= 1; V.p3 += V.f1 * .5; if (V.p3 >= 1) V.p3 -= 1;
        let x = V.p1 * 2048, j = x | 0, f = x - j; const a = b0 * (t0[j] + (t0[j + 1] - t0[j]) * f) + b1 * t1[j] + b2 * (t2[j] + (t2[j + 1] - t2[j]) * f);
        x = V.p2 * 2048; j = x | 0; f = x - j; const c = b0 * (t0[j] + (t0[j + 1] - t0[j]) * f) + b1 * t1[j] + b2 * (t2[j] + (t2[j + 1] - t2[j]) * f); x = V.p3 * 2048; j = x | 0; const u = t1[j] * KT.fsub * .7;
        vl += V.a * (a * (1 - V.pan * .6) + c * .4 + u); vr += V.a * (c * (1 + V.pan * .6) + a * .4 + u); }
      const f4 = this.fl4, fc = this.fcut; f4[0] += fc * (vl - f4[0]); f4[1] += fc * (f4[0] - f4[1]); f4[2] += fc * (vr - f4[2]); f4[3] += fc * (f4[2] - f4[3]); const wl0 = f4[1], wr0 = f4[3];
      // RESONATOR : excite par FOUNDATION, PARTICLES, le toucher et les evenements
      this.exc *= this.excD; this.excT += (this.exc * .55 + this.bow - this.excT) * .004;
      const xi = (fl + fr) * .5 * KT.fnd + (wl0 + wr0) * .3 + (this.pl + this.pr) * .3, xd = xi - this.rx2, nz = (Math.random() * 2 - 1) * this.excT; this.rx2 = this.rx1; this.rx1 = xi;
      let rl = 0, rr = 0;
      for (let i = 0; i < 12; i++) { const y = this.mb[i] * xd * 5 + this.mn[i] * this.mw[i] * nz + this.ma1[i] * this.my1[i] - this.ma2[i] * this.my2[i]; this.my2[i] = this.my1[i]; this.my1[i] = y; const o = y * this.mg[i]; if (i & 1) { rl += o; rr += o * .35; } else { rr += o; rl += o * .35; } }
      rl = S(rl * KT.rdr) * K.res; rr = S(rr * KT.rdr) * K.res;
      // NATURE
      let nl = 0, nr = 0, hl = 0, hr = 0, vl2 = 0, vr2 = 0;
      if (this.nj > .002) { const Z = this.nz;
        for (let i = 0; i < 3; i++) { const B = this.birds[i]; B.a += (B.at - B.a) * .0005; if (B.a < 1e-5) continue; B.f += (B.ft - B.f) * .0007; B.p += B.f; if (B.p >= 1) B.p -= 1; B.p2 += B.f * 1.0035; if (B.p2 >= 1) B.p2 -= 1; const o = (Math.sin(6.283185 * B.p) + .8 * Math.sin(6.283185 * B.p2)) * .6 * B.a; hl += o * (1 - B.pan); hr += o * B.pan; }
        for (let i = 0; i < 8; i++) { const G = this.drops[i]; if (G.a < .0004) continue; G.a *= G.d; G.e += (1 - G.e) * .006; G.f *= G.g; if (G.f > .2) G.a = 0; G.p += G.f; if (G.p >= 1) G.p -= 1; const o = Math.sin(6.283185 * G.p) * G.a * G.e; nl += o * (1 - G.pan); nr += o * G.pan; }
        const n1 = Math.random() * 2 - 1, n2 = Math.random() * 2 - 1; this.wv += (this.wvT - this.wv) * .0006;
        for (let i = 0; i < 8; i++) { const O = this.eo[i]; O.a += (O.at - O.a) * .0005; const q = O.b * (i & 1 ? n1 : n2) + O.c1 * O.y1 - O.c2 * O.y2; O.y2 = O.y1; O.y1 = q; if (i & 1) { vl2 += q * O.a; vr2 += q * O.a * .3; } else { vr2 += q * O.a; vl2 += q * O.a * .3; } }
        Z[4] += .035 * (n1 - Z[4]); Z[5] += .035 * (n2 - Z[5]); Z[6] += .008 * (Z[4] - Z[6]); Z[7] += .008 * (Z[5] - Z[7]); vl2 += (Z[4] - Z[6]) * this.wv; vr2 += (Z[5] - Z[7]) * this.wv; }
      // PARTICLES
      this.wg += ((this.fz ? 0 : 1) - this.wg) * .003; const gw = this.gw = this.gw + (this.fz && this.wg < .01 ? 0 : 1), gi = gw & GM, wg = this.wg; if (!this.fz || wg >= .01) { this.gl[gi] = wg * S(wl0 * .8 + fl * KT.fnd * .5 + fl * .5 * this.eff[14] + rl + (nl + hl) * .6 + this.pr * K.gfb); this.gr[gi] = wg * S(wr0 * .8 + fr * KT.fnd * .5 + fr * .5 * this.eff[14] + rr + (nr + hr) * .6 + this.pl * K.gfb); }
      this.gn += K.dens; if (this.gn >= 1) { this.gn -= 1 + (Math.random() - .5) * .8; if (K.par > .001) this.spawn(); }
      let pl = 0, pr = 0;
      for (let i = 0; i < 24; i++) { const G = this.grains[i]; if (!G.on) continue; const u = G.n / G.len, w = 16 * u * u * (1 - u) * (1 - u), q = Math.floor(G.p), f = G.p - q, a = q & GM, c = (q + 1) & GM;
        const v1 = this.gl[a] + (this.gl[c] - this.gl[a]) * f, v2 = this.gr[a] + (this.gr[c] - this.gr[a]) * f; pl += (v1 * .7 + v2 * .3) * w * G.l * 1.4; pr += (v2 * .7 + v1 * .3) * w * G.r * 1.4; G.p += G.i; if (++G.n >= G.len) G.on = false; }
      this.pl = pl; this.pr = pr; pl = pl * K.par + nl + hl * .4; pr = pr * K.par + nr + hr * .4; // halos surtout dans l'espace
      const dl = fl * K.fnd + wl0, dr = fr * K.fnd + wr0;
      // ABYSS : retard en boucle saturee, phase modulee
      this.ap += this.apr; if (this.ap >= 1) this.ap -= 1; const ph = Math.sin(6.283185 * this.ap) * K.apm, aw = this.aw = this.aw + 1;
      let d = aw - K.adl - 170 - ph, q = Math.floor(d), f = d - q; const a1 = this.al[q & AM] * (1 - f) + this.al[(q + 1) & AM] * f; d = aw - K.adl * .83 - 170 + ph; q = Math.floor(d); f = d - q; const a2 = this.ar[q & AM] * (1 - f) + this.ar[(q + 1) & AM] * f;
      const no = (Math.random() * 2 - 1) * K.ans; as[4] += .004 * (a1 - as[4]); as[5] += .004 * (a2 - as[5]);
      const i1 = S(((dl + rl + pl) * .5 + no) * K.adr * .5 + (a2 - as[5]) * K.afb), i2 = S(((dr + rr + pr) * .5 - no) * K.adr * .5 + (a1 - as[4]) * K.afb);
      as[0] += K.acf * (i1 - as[0]); as[1] += K.acf * (as[0] - as[1]); as[2] += K.acf * (i2 - as[2]); as[3] += K.acf * (as[2] - as[3]); this.al[aw & AM] = as[1]; this.ar[aw & AM] = as[3];
      const al = (a1 - as[4]) * K.aby + vl2, ar = (a2 - as[5]) * K.aby + vr2; this.aenv += (Math.abs(al) + Math.abs(ar) - this.aenv) * .0004;
      let ml = dl + rl + pl + al, mr = dr + rr + pr + ar;
      // ESPACE
      let x1 = ml * .5 + hl * .5, x2 = mr * .5 + hr * .5; const w = this.apw = (this.apw + 1) & 1023;
      for (let i = 0; i < 4; i++) { const bf = this.apb[i], z = bf[(w - this.apn[i]) & 1023], x = i < 2 ? x1 : x2, v = x - z * .6; bf[w] = v; if (i < 2) x1 = z + v * .6; else x2 = z + v * .6; }
      const fw = this.fw = (this.fw + 1) & this.FM; let sm = 0; this.fp += .35 / this.sr; if (this.fp > 1) this.fp -= 1; const mo = 9 + 8 * Math.sin(6.283185 * this.fp);
      for (let j = 0; j < 8; j++) { const bf = this.fd[j]; let o; if (j & 1) { const dd = this.dl[j] - mo, qi = dd | 0, ff = dd - qi; o = bf[(fw - qi) & this.FM] * (1 - ff) + bf[(fw - qi - 1) & this.FM] * ff; } else o = bf[(fw - this.dl[j]) & this.FM];
        this.fl[j] += K.dmp * (o - this.fl[j]); this.fo[j] = this.fl[j] * this.fg[j]; sm += this.fo[j]; }
      sm *= .25; for (let j = 0; j < 8; j++) this.fd[j][fw] = this.fo[j] - sm + (j & 1 ? x1 : x2) * .5 + 1e-18;
      const o = this.fo, wl = (o[0] + o[2] - o[4] + o[6] + o[1] * .5) * .6, wr = (o[1] - o[3] + o[5] + o[7] + o[0] * .5) * .6;
      ml = ml * K.dry + wl * K.wet + sub; mr = mr * K.dry + wr * K.wet + sub;
      // Sortie : coupe-bas, limiteur permanent
      const hp = this.hp; hp[0] += .0028 * (ml - hp[0]); hp[1] += .0028 * (mr - hp[1]); { const gn = 1.5 + .45 * this.nj; ml = (ml - hp[0]) * gn; mr = (mr - hp[1]) * gn; }
      const pk = Math.max(Math.abs(ml), Math.abs(mr), 1e-6), tg = pk > .75 ? .75 / pk : 1; this.lim += (tg - this.lim) * (tg < this.lim ? .02 : .00003);
      outL[s] = S(ml * this.lim) * this.vol; outR[s] = S(mr * this.lim) * this.vol;
      lv[0] += (Math.abs(dl) + Math.abs(sub) * .5 - lv[0]) * .0006; lv[1] += (Math.abs(rl) + Math.abs(rr) - lv[1]) * .0006; lv[2] += (Math.abs(pl) + Math.abs(pr) - lv[2]) * .0006; lv[3] += (Math.abs(al) + Math.abs(ar) - lv[3]) * .0006; const op = Math.abs(outL[s]); this.peak = op > this.peak ? op : this.peak * .99985;
    }
  }
  report() { const m = this.morph, e = this.ended; this.ended = false; return {eff: Array.from(this.eff), base: m || e ? Array.from(this.base) : null, morph: m ? m.p : -1, touch: [this.gx || 0, this.gy || 0, this.gwt || 0, this.pts.length ? 1 : 0, this.deep], lv: Array.from(this.lv), peak: this.peak}; }
}
if (typeof registerProcessor === 'function') registerProcessor('nocturne', class extends AudioWorkletProcessor {
  constructor() { super(); this.n = new Nocturne(sampleRate); this.c = 0; this.port.onmessage = e => this.n.msg(e.data); }
  process(_, out) { const o = out[0]; this.n.process(o[0], o[1] || o[0], o[0].length); if (++this.c % 16 === 0) this.port.postMessage(this.n.report()); return true; }
});
if (typeof module === 'object') module.exports = Nocturne;
