// CHAOS SEED V1, moteur DSP n.2 (violent). Meme fichier pour l'AudioWorklet et le secours dans la page.
// Ecrit echantillon par echantillon, sans allocation dans la boucle, pour etre porte en C++ (libDaisy).

//                sin  tri  saw  sqr  drive fbMax lp    xmod am   white digi dust  glitch srr gate
const MODES = [
  /* ORGANIC    */ [.60, .40, 0, 0, 1.6, 1.02, .45, .35, .25, .60, .10, .30, .04, .3, 0],
  /* INDUSTRIAL */ [0, 0, .5, .5, 7.0, 1.16, .65, .30, .40, .50, .50, .20, .08, .6, 0],
  /* GLITCH     */ [.1, 0, .2, .7, 2.5, 1.0, .95, .50, .60, .10, .80, .70, .90, 1, 0],
  /* DRONE      */ [.35, .25, .40, 0, 2.2, 1.08, .20, .12, .10, .80, 0, .15, .02, .15, 0],
  /* CHAOS      */ [.25, .15, .3, .3, 4.5, 1.14, .65, 1.4, .55, .30, .50, .50, .35, .8, 0],
  /* CLEAN      */ [.65, .35, 0, 0, 1.0, .98, .45, .15, .10, .60, .10, .30, 0, .2, 0]  // le premier moteur
];
const DEPTH = [.45, .8, .6, .5, .7, .8, .65, 0], DEPTH_CLEAN = [.22, .5, .4, .3, .45, .5, .35, 0];
const SEMI = Math.LN2 / 12, TAU = 6.2831853;
const rnd = () => Math.random();

class ChaosDSP {
  constructor(sr) {
    this.sr = sr;
    this.p = { v: [.4, .2, .1, .4, 0, .2, .5, .5], kick: 0, mode: 0, fz: 0, ds: 0, type: 1, speed: .45, slew: .2, osc2: 7, vol: .5, on: 0, wire: 0, wamt: .5, mut: .3 };
    this.s = this.p.v.slice(); this.eff = this.p.v.slice(); this.m = MODES[0].slice();
    this.x = [.31, .47, .62, .23, .71, .55, .39, .83]; this.y = new Float64Array(8); this.kv = new Float64Array(8);
    this.W = new Float64Array(64); this.pw = -1; this.wire = 0; this.b1 = this.b2 = this.b3 = 0;
    this.act = new Float64Array(9); this.pds = 0; this.cl = 0; this.wk = 0;
    this.xa = .4; this.xaP = 0; this.clk = 0; this.jt = 0; this.gate = 1; this.gateT = 1;
    this.p1 = this.p2 = this.o1 = this.o2 = 0; this.fall = 1; this.tele = 1;
    this.dig = 0; this.digP = 0; this.dust = 0; this.hold = 0; this.holdP = 1;
    this.N = Math.ceil(sr * 2); this.dl = new Float32Array(this.N); this.dr = new Float32Array(this.N); this.w = 0; this.tm = .3 * sr;
    this.lpl = this.lpr = this.hl = this.hr = 0; this.fz = false; this.fl = this.fr = 0;
    this.G = Math.ceil(sr); this.gb = new Float32Array(this.G); this.gw = 0; this.gOn = 0; this.gLen = 1; this.gPos = 0; this.gSt = 0; this.gMix = 0; this.gG = 0;
    this.rv = 0; this.rs = 1; this.s1 = this.s2 = 0; this.cut = .1; this.cutT = .1; this.chop = 1; this.chG = 1; this.rP = 0; this.rI = .01; this.rot = 0x55;
    this.hP = 1; this.hR = 12; this.hA = 0;
    this.vol = 0; this.env = 0; this.dcL = this.dcR = this.xl = this.xr = this.fbS = 0; this.lvl = 0; this.gr = 1; this.k = 0;
    this.scope = new Float32Array(128); this.sc = 0; this.scD = 0;
  }
  // Un cablage = un numero. Chaque numero donne toujours la meme machine.
  setWire(n) {
    this.wire = n; let a = (n * 2654435761) >>> 0 || 1; const R = () => { a ^= a << 13; a >>>= 0; a ^= a >>> 17; a ^= a << 5; a >>>= 0; return a / 4294967296; };
    for (let i = 0; i < 64; i++) this.W[i] = n && R() < .28 ? R() * 2 - 1 : 0;
    this.b1 = n && R() < .4 ? 1 : 0; this.b2 = n && R() < .5 ? 1 : 0; this.b3 = n && R() < .4 ? 1 : 0;
  }
  wave(ph, m) {
    return Math.sin(TAU * ph) * m[0] + (1 - 4 * Math.abs(ph - .5)) * m[1] + (2 * ph - 1) * m[2] * .8 + (ph < .5 ? 1 : -1) * m[3] * .7;
  }
  control(n) {
    const p = this.p, sr = this.sr, dt = n / sr, s = this.s, sm = 1 - Math.exp(-dt / .012), A = this.act;
    if (p.wire !== this.pw) { this.pw = p.wire; this.setWire(p.wire); }
    for (let i = 0; i < 8; i++) s[i] += (p.v[i] - s[i]) * sm;
    const tgt = MODES[p.mode], mm = 1 - Math.exp(-dt / .06);
    for (let i = 0; i < 15; i++) this.m[i] += (tgt[i] - this.m[i]) * mm;
    // cl : 0 = moteur violent, 1 = CLEAN (reglages de la premiere version, sans recablage)
    this.cl += ((p.mode === 5 ? 1 : 0) - this.cl) * mm; const cl = this.cl, mix = (a, b) => a + (b - a) * cl; this.wk = p.wamt * (1 - cl);
    const ch = s[7], live = p.type !== 0, amt = p.type === 0 ? 0 : p.type === 1 ? ch : .5 + .5 * ch;
    // Les accidents ne partent que sous les doigts. MUTATION : chance qu'un nouvel eclat touche recable la machine
    if (p.ds & ~this.pds && rnd() < p.mut) this.setWire(1 + (rnd() * 998 | 0));
    if (p.ds & 64 && !(this.pds & 64)) this.rv = this.gw;
    this.pds = p.ds;
    for (let i = 0; i < 9; i++) A[i] += ((p.ds >> i & 1 ? 1 : 0) - A[i]) * (1 - Math.exp(-dt / .0015));
    // Suites logistiques couplees
    const r = 3.5 - .05 * cl + (.499 + .05 * cl) * Math.max(ch, p.type === 2 ? .6 : 0);
    this.clk += dt * mix(.5, .25) * Math.pow(60, p.speed) * (p.ds ? 3 : 1);
    if (this.clk >= 1) {
      this.clk %= 1; const x = this.x;
      for (let i = 0; i < 8; i++) { let a = x[i] + .02 * (x[(i + 1) & 7] - x[i]) + (rnd() - .5) * 1e-4; a = r * a * (1 - a); x[i] = a > .001 && a < .9999 ? a : .37; }
      this.gateT = live && rnd() < this.m[14] * amt * .7 ? 0 : 1;
    }
    this.jt -= dt;
    if (this.jt <= 0) { // tirages rapides, utilises par les accidents et les morsures
      this.jt = .02 + .11 * rnd() * rnd();
      this.tele = Math.pow(2, Math.floor(rnd() * 8) - 4); this.chop = rnd() < .5 ? 0 : 1; this.rI = 40 * Math.pow(80, rnd()) / sr; this.rot = rnd() * 255 | 0;
      this.cutT = .04 + .7 * rnd() * rnd(); this.rs = [.5, 1, 1, 2, 3][rnd() * 5 | 0]; this.hR = 5 + 28 * rnd();
      for (let i = 0; i < 8; i++) this.kv[i] = rnd();
    }
    const sl = 1 - Math.exp(-dt / (.0008 + 1.2 * p.slew * p.slew));
    for (let i = 0; i < 8; i++) this.y[i] += (this.x[i] * 2 - 1.1 - this.y[i]) * sl;
    for (let i = 0; i < 8; i++) {
      let e = s[i];
      if (i < 7) {
        // A zero, un reglage est vraiment coupe, a fond il est vraiment a fond : le chaos et le cablage ne peuvent pas le rallumer (sauf OSC et TIME)
        const open = i === 0 || i === 6 ? 1 : Math.min(1, s[i] * 2.5, (1 - s[i]) * 3); let mo = amt * mix(DEPTH[i], DEPTH_CLEAN[i]) * this.y[i];
        let c = 0; for (let j = 0; j < 8; j++) c += this.W[i * 8 + j] * (s[j] - .5 + this.y[j] * amt); mo += c * this.wk * .4; e += mo * open;
        e += (this.kv[i] - e) * A[7] * .8;
        if (p.kick >> i & 1) e = this.kv[i];
        if (cl > .5) e = e < 0 ? 0 : e > 1 ? 1 : e; e = Math.abs(e) % 2; if (e > 1) e = 2 - e;   // rebondit aux limites au lieu de s'y coller
      }
      this.eff[i] = e;
    }
    this.vol += ((p.on ? p.vol * p.vol * 1.2 : 0) - this.vol) * (1 - Math.exp(-dt / .02));
    const e = this.eff, chx = p.kick >> 7 & 1 ? 1 : ch;
    this.fall = A[1] > .5 ? Math.max(.015, this.fall * Math.exp(-dt * 6)) : this.fall + (1 - this.fall) * Math.min(1, dt * 25);
    this.f1 = mix(18, 20) * Math.pow(2, e[0] * mix(7.5, 7)) * this.fall * (1 + A[7] * (this.tele - 1)); this.f2 = this.f1 * Math.exp(p.osc2 * SEMI) * 1.004;
    const fmO = Math.min(1, e[1] * 3); this.fmI = e[1] * e[1] * mix(14, 8) + chx * chx * 1.5 * (1 - cl) * fmO;
    this.fold = e[5]; this.fg = 1 + this.fold * mix(14, 8);
    const cr = Math.min(1, e[4] + A[3] * .5);
    this.crQ = Math.pow(2, 13 - 12 * Math.sqrt(cr)); this.crOn = cr > .01;
    this.hInc = 1 / (1 + cr * cr * 70 * this.m[13]);
    this.drv = this.m[4] * (1 + 1.5 * chx * (1 - cl));
    this.fbk = e[3] * this.m[5] * 1.08 + A[2] * .5;
    this.tT = A[2] > .5 ? sr * (.0015 + .006 * this.kv[6]) : .002 * Math.pow(600, e[6]) * sr;
    this.tmK = A[2] > .5 ? .01 : .00015 + .0008 * chx * chx * (1 - cl);
    this.lpc = 1 - Math.exp(-TAU * (300 + 14000 * this.m[6]) / sr);
    this.nz = e[2]; this.xc = chx * chx * mix(1, .6) * fmO; this.xaI = (60 + 9000 * chx * chx) / sr; this.xaR = 3.57 + .429 * chx; this.dgI = (400 + 12000 * e[2]) / sr;
    this.fx = Math.min(1, A[2] + .4 * chx * amt * (1 - cl) * Math.min(1, e[3] * 2)); this.cut += (this.cutT - this.cut) * .08;
    if (!this.gOn && (A[0] > .5 || rnd() < (this.m[12] * (.1 + e[4]) * 8) * dt)) {
      this.gLen = Math.floor(sr * (.002 + .1 * rnd() * rnd())); this.gOn = this.gLen * (2 + Math.floor(rnd() * 9)); this.gSt = (this.gw - this.gLen + this.G) % this.G; this.gPos = 0;
    }
    if (p.fz && !this.fz) { this.fl = Math.max(64, Math.round(this.tm)); this.fr = Math.max(64, Math.round(this.tm * 1.063)); }
    this.fz = !!p.fz;
  }
  process(inL, inR, L, R) {
    const n = L.length, m = this.m, N = this.N, A = this.act, h = .5 / this.sr;
    for (let i = 0; i < n; i++) {
      if ((this.k++ & 15) === 0) this.control(16);
      this.xaP += this.xaI; if (this.xaP >= 1) { this.xaP -= 1; const a = this.xaR * this.xa * (1 - this.xa); this.xa = a > .001 && a < .9999 ? a : .41; }
      const xs = (this.xa - .55) * 2, self = this.b2 * this.fbS * this.wk * 5;
      let a = 0;
      for (let q = 0; q < 2; q++) {
        this.p2 += this.f2 * (1 + m[7] * this.fmI * .35 * this.o1) * h; this.p2 -= Math.floor(this.p2); this.o2 = this.wave(this.p2, m);
        this.p1 += this.f1 * (1 + this.fmI * this.o2 + this.xc * 5 * xs + self) * h; this.p1 -= Math.floor(this.p1); this.o1 = this.wave(this.p1, m);
        let s = (this.o1 * .62 + this.o2 * .38) * (1 - m[8] + m[8] * (.5 + this.o2));
        if (this.fold > .005) s += (Math.sin(this.fg * s * 1.5708) - s) * Math.min(1, this.fold * 4);
        a += s * .5;
      }
      this.digP += this.dgI; if (this.digP >= 1) { this.digP -= 1; this.dig = rnd() < .5 ? -1 : 1; }
      if (rnd() < this.nz * 90 / this.sr) this.dust = rnd() < .5 ? -2 : 2; this.dust *= .98;
      const ns = ((rnd() * 2 - 1) * m[9] + this.dig * m[10] * .7 + this.dust * m[11]) * this.nz * this.nz * 1.5;
      a = a * (1 - .92 * this.nz) + ns * .6;
      a += ((inL ? inL[i] : 0) + (inR ? inR[i] : 0)) * .8;
      // 8 MARTEAU
      this.hP += this.hR / this.sr; if (this.hP >= 1) { this.hP -= 1; this.hA = 0; }
      if (A[8] > .001) { const t = this.hP / this.hR; this.hA += (38 + 2600 * Math.exp(-t * 90)) / this.sr; a = a * (1 - .8 * A[8]) + Math.tanh(Math.sin(TAU * this.hA) * 6) * Math.exp(-t * 14) * 1.3 * A[8]; }
      // 5 LAMES
      if (A[5] > .001) { this.rP += this.rI; this.rP -= Math.floor(this.rP); a *= 1 - A[5] + A[5] * (this.rP < .5 ? 1.6 : -1.6); }
      // 0 BEGAIE et 6 ENVERS
      this.gb[this.gw] = a; this.gw = (this.gw + 1) % this.G;
      this.gMix += ((this.gOn ? 1 : 0) - this.gMix) * .03;
      if (this.gOn) { this.gOn--; this.gG = this.gb[(this.gSt + this.gPos) % this.G]; this.gPos = (this.gPos + 1) % this.gLen; }
      if (this.gMix > .001) a += (this.gG - a) * this.gMix;
      if (A[6] > .001) { this.rv -= this.rs; if (this.rv < 0) this.rv += this.G; a += (this.gb[this.rv | 0] * 1.4 - a) * A[6]; } else this.rv = this.gw;
      // Reduction, 3 POURRI
      this.holdP += this.hInc;
      if (this.holdP >= 1) {
        this.holdP -= 1; this.hold = this.crOn ? Math.round(a * this.crQ) / this.crQ : a;
        if (A[3] > .01) { const b = (Math.max(-1, Math.min(1, a)) * 127 | 0) + 128; this.hold += (((b ^ (b >> 1) ^ this.rot) & 255) / 127 - 1 - this.hold) * A[3]; }
      }
      a = Math.tanh(this.hold * this.drv) / (1 + (this.drv - 1) * .06) * (1 - .6 * this.nz) + ns * .6;  // une part du bruit passe apres la destruction
      // 2 HURLE : filtre resonant qui se module lui-meme
      if (this.fx > .001) {
        const f = Math.min(.9, Math.max(.01, this.cut * (1 + .6 * this.s1))); const hp = a - this.s2 - .12 * this.s1;
        this.s1 = Math.tanh(this.s1 + f * hp); this.s2 = Math.tanh((this.s2 + f * this.s1) * .9) * 1.1; a += (Math.tanh(this.s1 * 2.5) - a) * this.fx;
      }
      let l, r; const w = this.w;
      if (this.fz) {
        l = this.dl[(w - this.fl + N) % N]; r = this.dr[(w - this.fr + N) % N]; this.dl[w] = l; this.dr[w] = r; l *= 1.1; r *= 1.1;
      } else {
        this.tm += (this.tT - this.tm) * this.tmK;
        const td = Math.max(2, this.tm * (1 + this.b3 * this.o2 * .05 * this.wk));
        const rd = (b, d) => { let q = w - d; if (q < 0) q += N; const j = q | 0, f = q - j; return b[j % N] + (b[(j + 1) % N] - b[j % N]) * f; };
        l = rd(this.dl, Math.min(N - 2, td)); r = rd(this.dr, Math.min(N - 2, td * 1.063));
        this.lpl += (l - this.lpl) * this.lpc; this.lpr += (r - this.lpr) * this.lpc;
        this.hl += (this.lpl - this.hl) * .003; this.hr += (this.lpr - this.hr) * .003;
        let fl = this.lpl - this.hl, fr = this.lpr - this.hr; const c = this.fbk;
        if (this.b1 && this.cl < .5) { fl += (Math.sin(fl * 5) - fl) * .5; fr += (Math.sin(fr * 5.3) - fr) * .5; }
        this.dl[w] = Math.tanh(a * .7 + (fl * .7 + fr * .3) * c); this.dr[w] = Math.tanh(a * .7 + (fr * .7 + fl * .3) * c);
        const o = Math.min(1, c * 1.6); l = fl * o; r = fr * o;
      }
      this.w = (w + 1) % N;
      l = a * .6 + l * .8; r = a * .6 + r * .8; this.fbS = l;
      // 4 COUPURE et trous de courant : le silence fait partie de la violence
      this.gate += (this.gateT - this.gate) * .02; this.chG += ((A[4] > .5 ? this.chop : 1) - this.chG) * .03;
      const g0 = this.gate * this.chG; l *= g0; r *= g0;
      // Securite : anti-continu, garde NaN, limiteur
      this.dcL = l - this.xl + .9985 * this.dcL; this.xl = l; this.dcR = r - this.xr + .9985 * this.dcR; this.xr = r; l = this.dcL; r = this.dcR;
      if (!(Math.abs(l) + Math.abs(r) < 50)) { this.reset(); l = r = 0; }
      const pk = Math.max(Math.abs(l), Math.abs(r)); this.env = pk > this.env ? pk : this.env * .9997;
      const g = this.env > .7 ? .7 / this.env : 1; this.gr = g; l *= g; r *= g;
      this.lvl += (pk * g - this.lvl) * .002;
      if (++this.scD >= 4) { this.scD = 0; if (this.sc < 128) this.scope[this.sc++] = l; }
      if (this.p.mono) l = r = (l + r) * .5;  // MONO : le melange complet sort sur OUT L et OUT R
      L[i] = l * this.vol; if (R) R[i] = r * this.vol;
    }
  }
  reset() {
    this.dl.fill(0); this.dr.fill(0); this.gb.fill(0);
    this.lpl = this.lpr = this.hl = this.hr = this.dcL = this.dcR = this.xl = this.xr = this.env = this.hold = this.gG = this.p1 = this.p2 = this.o1 = this.o2 = this.s1 = this.s2 = this.fbS = 0; this.tm = .3 * this.sr;
  }
  report() {
    const o = { eff: this.eff.slice(), x: this.x.slice(), lvl: this.lvl, wire: this.wire, pw: this.pw, scope: this.scope.slice() };
    this.sc = 0; return o;
  }
}

if (typeof registerProcessor === 'function') {
  registerProcessor('chaos-seed', class extends AudioWorkletProcessor {
    constructor() { super(); this.d = new ChaosDSP(sampleRate); this.c = 0; this.port.onmessage = e => { this.d.p = e.data; }; }
    process(i, o) {
      this.d.process(i[0][0], i[0][1] || i[0][0], o[0][0], o[0][1]);
      if (++this.c >= 12) { this.c = 0; this.port.postMessage(this.d.report()); }
      return true;
    }
  });
} else globalThis.ChaosDSP = ChaosDSP;
