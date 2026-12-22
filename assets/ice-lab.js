// Ham Radio Pills · animazione di IceCube ("ice"): il ciclo della macchina del ghiaccio.
// Engine e Screw riscrivono in JavaScript cycle_engine.h e dispenser_engine.h del firmware, stesse fasi e stessi tempi (ms).
(() => {
const FILL = 0, FREEZE = 1, OPEN = 2, DEICE = 3, CLOSE = 4, PREP = -1, WAIT = -2, STOP = -3, OVER = -4, MOVE = -5;
class Engine {
  constructor() { this.sec = [15, 60, 3, 10, 3]; this.hi = 132; this.lo = 0; this.ov = 145; this.ovMs = 500; this.phase = STOP; this.angle = 0; this.cycles = 0; this.t0 = 0; this.dur = 0; this.off(); }
  off() { this.pump = this.valve = this.comp = false; }
  stop() { this.phase = STOP; this.off(); this.dur = 0; this.finishing = this.finished = this.dry = false; }
  left(t) { return Math.max(0, this.t0 + this.dur - t); }
  start(t, wait = 0) { this.cycles = 0; this.finishing = this.finished = this.dry = false; if (wait) { this.off(); this.phase = WAIT; this.t0 = t; this.dur = wait; } else this.over(PREP, t); }
  finish(t) {                                           // arresto con scarico: vaschetta a 0 gradi, sghiaccio, tutto spento
    if (this.phase === STOP || this.finishing) return;
    this.finishing = true; if (this.phase === OPEN || this.phase === DEICE) return;
    this.dry = !this.comp; this.enter(OPEN, t); if (this.dry) this.comp = false;
  }
  finishLeft(t) { return this.left(t) + (this.phase === OPEN && !this.dry ? this.sec[DEICE] * 1000 : 0); }
  over(next, t) { this.after = next; this.set(MOVE, t, this.sec[CLOSE] * 1000, this.hi); }
  set(ph, t, dur, a) { this.phase = ph; this.t0 = t; this.dur = dur; this.angle = a; this.comp = true; this.pump = ph === FILL; this.valve = ph === DEICE; }
  enter(ph, t) { this.set(ph, t, this.sec[ph] * 1000, ph === OPEN || ph === DEICE ? this.lo : this.hi); }
  tick(t, done) {
    if (this.phase === STOP || this.left(t)) return;
    if (this.phase === WAIT) this.over(PREP, t);
    else if (this.phase === MOVE) this.set(OVER, t, this.ovMs, this.ov);
    else if (this.phase === OVER) this.after === PREP ? this.set(PREP, t, this.sec[CLOSE] * 1000, this.hi) : this.enter(CLOSE, t);
    else if (this.phase === PREP) this.enter(FILL, t);
    else if (this.phase === DEICE && !done) this.valve = false;
    else if (this.finishing && (this.phase === DEICE || this.dry)) { this.stop(); this.finished = true; }
    else if (this.phase === CLOSE) { this.cycles++; this.enter(FILL, t); }
    else if (this.phase === DEICE) this.over(CLOSE, t);
    else this.enter(this.phase + 1, t);
  }
}
// Sequenza della vite come elenco di passi [durata, verso, motore]: 300 ms di pausa, 150 ms di assestamento.
class Screw {
  constructor() { this.reset(); }
  reset() { this.q = []; this.hold = false; this.auto = false; this.r5 = this.r6 = false; }
  get active() { return this.hold || this.q.length > 0; }
  put(t, q) { this.q = q; this.t0 = t; this.apply(); }
  apply() { const s = this.q[0]; this.r5 = !!s && !!s[1]; this.r6 = !!s && !!s[2]; }
  press(t) { if (this.active) return false; this.hold = true; this.last = t; this.put(t, [[300, 0, 0], [150, 0, 0], [Infinity, 0, 1]]); return true; }
  release(t) { if (!this.hold) return; const fwd = this.r6; this.hold = false; this.put(t, fwd ? [[300, 0, 0], [150, 1, 0], [5000, 1, 1], [300, 1, 0]] : [[300, 0, 0]]); }
  abort(t) { this.hold = this.auto = false; this.put(t, [[300, this.r5, 0]]); }
  level(t) { this.auto = true; this.put(t, [[300, 0, 0], [150, 1, 0], [4000, 1, 1], [300, 1, 0], [150, 0, 0], [500, 0, 1], [300, 0, 0]]); }
  tick(t) {
    if (this.hold && t - this.last >= 1200) { this.abort(t); return 'timeout'; }
    while (this.q.length && t - this.t0 >= this.q[0][0]) { this.t0 += this.q[0][0]; this.q.shift(); this.apply(); }
    if (!this.q.length) this.auto = false;
  }
}
class Machine {
  constructor() { this.t = 0; this.e = new Engine(); this.s = new Screw(); this.w = false; this.pend = this.req = false; this.msg = ''; }
  step() {                                              // 10 ms, come il task della vite
    const { e, s } = this, t = this.t;
    e.tick(t, !this.pend && !s.auto);
    if (e.phase !== DEICE) this.req = false;
    else if (!this.req) { this.req = this.pend = true; if (s.active) s.abort(t); }
    if (s.tick(t) === 'timeout') this.msg = 'ice';
    if (this.pend && !s.active) { this.pend = false; s.level(t); }
    if (this.w && t - this.wl >= 1200) { this.w = false; this.msg = 'water'; }
    this.t += 10;
  }
  stop() { this.e.stop(); this.s.reset(); this.w = this.pend = this.req = false; }
}
if (typeof module !== 'undefined') { module.exports = { Machine }; return; }
window.IceMachine = Machine;

const nf = (x, d = 1) => x.toFixed(d).replace('.', ',');
const el = h => { const d = document.createElement('div'); d.innerHTML = h.trim(); return d.firstElementChild; };
const NAMES = { [STOP]: 'Fermo', [PREP]: 'Preparazione', [MOVE]: 'Vaschetta verso 132°', [OVER]: 'Overshoot a 145°', [FILL]: '1 · Carico acqua', [FREEZE]: '2 · Congelamento', [OPEN]: '3 · Apertura', [DEICE]: '4 · Sghiaccio', [CLOSE]: '5 · Chiusura' };
const ROWS = [['Servo', null], ['R1 pompa', '--s-blue'], ['R8 compress.', '--s-amb'], ['R7 valvola', '--s-red'], ['R5 indietro', '--s-grn'], ['R6 vite', '--s-grn'], ['R4 acqua', '--s-blue']];

function ice(root) {
  const svg = root.querySelector('svg'), $ = q => svg.querySelector(q), NS = 'http://www.w3.org/2000/svg';
  const M = new Machine(); let speed = 10, lost = false, ang = 132, grow = [0, 0], tray = 0, bin = 6, gi = 0, gw = 0, fall = [], hist = [], ka = 0, press = null, blade = 0, helix = 0, dumped = false;
  root.append(el('<div class="nl-cv ice-strip"><canvas></canvas></div>'));
  root.append(el(`<div class="nl-ctl"><div class="nl-btns"><button data-f="60">Piccolo, 1 min</button><button data-f="180">Medio, 3 min</button><button data-f="300">Grande, 5 min</button><button data-stop>Arresto tutto</button>
    <span class="nl-seg"><span>velocità</span><button data-v="1">1×</button><button data-v="10">10×</button><button data-v="30">30×</button></span></div>
    <div class="nl-btns"><button class="ice-hold" data-h="ice">Eroga ghiaccio (tieni premuto)</button><button class="ice-hold" data-h="water">Eroga acqua (tieni premuto)</button><label class="nl-chk"><input type="checkbox"> il telefono perde la rete</label></div><div class="nl-read" role="status"></div></div>`));
  const rd = root.querySelector('.nl-read'), cv = root.querySelector('canvas'), c = cv.getContext('2d'), host = cv.parentElement; let w = 1, h = 1;
  new ResizeObserver(() => { const r = host.getBoundingClientRect(), d = Math.min(devicePixelRatio || 1, 2); w = r.width; h = r.height; cv.width = w * d; cv.height = h * d; cv.style.width = w + 'px'; cv.style.height = h + 'px'; c.setTransform(d, 0, 0, d, 0, 0); paint(); }).observe(host);
  const mark = () => { root.querySelectorAll('[data-f]').forEach(b => b.classList.toggle('on', M.e.phase !== STOP && +b.dataset.f === M.e.sec[1])); root.querySelectorAll('[data-v]').forEach(b => b.classList.toggle('on', +b.dataset.v === speed)); };
  const go = f => { M.stop(); M.e.sec[1] = f; M.e.start(M.t); grow.fill(0); tray = 0; M.msg = ''; mark(); };
  root.querySelectorAll('[data-f]').forEach(b => b.onclick = () => go(+b.dataset.f));
  root.querySelectorAll('[data-v]').forEach(b => b.onclick = () => { speed = +b.dataset.v; mark(); });
  root.querySelector('[data-stop]').onclick = () => { M.stop(); M.msg = ''; mark(); };
  root.querySelector('input').onchange = ev => { lost = ev.target.checked; };
  const down = k => { if (press) return; M.msg = ''; if (lost) { M.msg = 'lost'; return; }
    if (k === 'ice') { if (M.pend || !M.s.press(M.t)) { M.msg = 'busy'; return; } } else { if (M.w) return; M.w = true; M.wl = M.t; } press = k; ka = M.t; };
  const up = () => { if (!press) return; if (!lost) { press === 'ice' ? M.s.release(M.t) : M.w = false; } press = null; };
  root.querySelectorAll('.ice-hold').forEach(b => { const k = b.dataset.h;
    b.addEventListener('pointerdown', ev => { ev.preventDefault(); b.setPointerCapture(ev.pointerId); down(k); });
    b.addEventListener('pointerup', up); b.addEventListener('pointercancel', up); b.addEventListener('contextmenu', ev => ev.preventDefault());
    b.addEventListener('keydown', ev => { if ((ev.key === ' ' || ev.key === 'Enter') && !ev.repeat) { ev.preventDefault(); down(k); } });
    b.addEventListener('keyup', ev => { if (ev.key === ' ' || ev.key === 'Enter') { ev.preventDefault(); up(); } }); });
  const dot = (g, n, pos, r) => { while (g.childElementCount > n) g.lastChild.remove(); while (g.childElementCount < n) { const e = document.createElementNS(NS, 'ellipse'); e.setAttribute('fill', 'var(--s-ice)'); e.setAttribute('stroke', 'var(--s-blue)'); g.append(e); }
    [...g.children].forEach((e, i) => { const [x, y] = pos(i); e.setAttribute('cx', x); e.setAttribute('cy', y); e.setAttribute('rx', r); e.setAttribute('ry', r * 1.15); }); };
  const lit = (n, on) => svg.querySelector(`.rl[data-r="${n}"]`).classList.toggle('on', !!on);

  function sim(ms) {                                    // avanza la simulazione di ms millisecondi della macchina
    for (let k = 0; k < ms; k += 10) {
      if (press && !lost && M.t - ka >= 250) { ka = M.t; if (press === 'ice') M.s.last = M.t; else M.wl = M.t; }
      M.step(); const e = M.e;
      if (e.phase === FILL) tray = Math.min(1, tray + .01 / e.sec[0]);
      if (e.phase === FREEZE) grow = grow.map(() => Math.sqrt((M.t - e.t0) / 300000));
      if (e.phase === DEICE) tray = 0;
      if (e.phase === DEICE && M.t - e.t0 > 3500 && !dumped) { dumped = true; const size = 5 + 5 * grow[0]; [474, 474, 474, 526, 526, 526].forEach((x, i) => fall.push({ x, y: 190 - (i % 3) * 14, to: x + (i % 3 - 1) * 12 + (x < 500 ? 10 : 0), v: 0, r: size })); grow.fill(0); }
      if (e.phase === FILL) dumped = false;
      if (M.s.r6 && !M.s.r5 && M.s.hold && M.t % 500 === 0 && bin > 0) { bin--; gi = Math.min(9, gi + 1); }
      if (M.w) gw = Math.min(1, gw + .0025);
      if (M.t % 100 === 0) hist.push([M.t, e.angle, e.pump, e.comp, e.valve, M.s.r5, M.s.r6, M.w]);
    }
    while (hist.length && hist[0][0] < M.t - 125000) hist.shift();
  }
  function paint(dt = 0) {
    const e = M.e, s = M.s, target = e.phase === STOP && M.t === 0 ? 132 : e.angle;
    const rate = speed > 1 && !press ? 900 : 353;       // a 1x la velocita' del servo: 60 gradi in 0,17 s
    ang += Math.max(-dt * rate, Math.min(dt * rate, target - ang));
    // vaschetta: arco di raggio 61,5 px con l'asse 13,5 px sotto il perno (500,165). 132 gradi = sotto, 0 = capovolta sopra
    const rot = 132 - ang, a = rot * Math.PI / 180, hx = 500 + 60 * Math.cos(a), hy = 165 + 60 * Math.sin(a), cx = 500 - 13.5 * Math.sin(a), cy = 165 + 13.5 * Math.cos(a), RR = 60;
    $('.tray').setAttribute('transform', `rotate(${rot} 500 165)`);
    const tilt = Math.max(-14, Math.min(14, (ang - prevAng) * 1.2)); prevAng = ang;      // la pala pende dalla cerniera e resta un po' indietro
    const ta = tilt * Math.PI / 180; $('.pala').setAttribute('d', `M${hx} ${hy}L${hx - 66 * Math.sin(ta)} ${hy + 66 * Math.cos(ta)}`); $('.cern').setAttribute('cx', hx); $('.cern').setAttribute('cy', hy);
    // acqua: pelo libero sempre orizzontale, il bordo che scende la fa uscire
    const lowRim = Math.max(hy, 330 - hy), fillY = cy + RR - tray * (cy + RR - 171), lv = Math.max(fillY, lowRim), tw = $('.trayw'), wet = tray > .01 && rot < 92 && lv < cy + RR - 1;
    if (wet) { const q = Math.sqrt(RR * RR - (lv - cy) ** 2); tw.setAttribute('d', `M${cx - q} ${lv}A${RR} ${RR} 0 ${lv < cy ? 1 : 0} 0 ${cx + q} ${lv}z`); } tw.style.opacity = wet ? .5 : 0;
    const spill = wet && lowRim > fillY + 1; if (spill) pourT = .35; else pourT = Math.max(0, pourT - dt); $('.pour').setAttribute('d', `${spill ? `M${hx + 5} ${hy}V288` : 'M500 288'}H545V440`); $('.pour').style.opacity = pourT ? .7 : 0;
    svg.querySelectorAll('.tl').forEach(x => x.style.opacity = ang > 110 ? 1 : 0);
    svg.querySelectorAll('.icep').forEach((p, i) => { p.setAttribute('rx', 4 + 9 * grow[i]); p.setAttribute('ry', 22 + 6 * grow[i]); p.style.opacity = grow[i] > .02 ? 1 : 0; });
    // cubetti: cadono sul ripiano, poi la pala che torna avanti li spinge nel deposito
    fall.forEach(f => { const floor = f.x > 570 ? 330 : 290 - f.r; if (f.y < floor) { f.v += dt * 900; f.y = Math.min(floor, f.y + f.v * dt); } else f.v = 0;
      if (f.x < 570) f.x += (f.to - f.x) * Math.min(1, dt * 8); if (e.phase !== DEICE && e.phase !== OPEN && f.y > 240 && f.x < hx + f.r + 6) f.x = f.to = hx + f.r + 6; });
    fall = fall.filter(f => !(f.x > 570 && f.y >= 318) || (bin = Math.min(15, bin + 1), 0));
    dot($('.fall'), fall.length, i => [fall[i].x, fall[i].y], fall.length ? fall[0].r : 6);
    dot($('.bin'), bin, i => [577 + (i % 5) * 18 + (Math.floor(i / 5) % 2) * 5, 322 - Math.floor(i / 5) * 17], 8);
    dot($('.glass'), gi, i => [698 + (i % 3) * 11, 500 - Math.floor(i / 3) * 17], 6.5);
    const gl = $('.glassw'); gl.setAttribute('y', 510 - 58 * gw); gl.setAttribute('height', 58 * gw); if (!press && !M.w && !s.active && (gi || gw) && ++idle > 240) { gi = 0; gw = 0; idle = 0; } else if (press) idle = 0;
    $('.jet').style.opacity = M.w ? .9 : 0; $('.fill').style.opacity = e.pump ? .9 : 0;
    if (e.comp) blade += dt * 500; $('.blade').setAttribute('transform', `rotate(${blade % 360})`);
    if (s.r6) helix += dt * (s.r5 ? -45 : 45); $('.helix').setAttribute('transform', `translate(${((helix % 21) + 21) % 21 - 10} 0)`);
    svg.querySelector('.hot').style.opacity = e.valve ? 1 : .22; svg.querySelectorAll('.evap').forEach(x => x.classList.toggle('hot-on', e.valve));
    lit(1, e.pump); lit(2, e.comp); lit(8, e.comp); lit(7, e.valve); lit(5, s.r5); lit(6, s.r6); lit(4, M.w);
    // cronogramma
    const cs = getComputedStyle(svg), col = k => cs.getPropertyValue(k).trim(), L = w < 560 ? 84 : 100, T = 120000, X = t => w - 8 - (M.t - t) / T * (w - L - 8), rh = (h - 22) / ROWS.length;
    c.clearRect(0, 0, w, h); c.font = '12px system-ui'; c.textBaseline = 'middle';
    ROWS.forEach(([n, k], i) => { const y = 4 + rh * i; c.textAlign = 'right'; c.fillStyle = col('--s-mute'); c.fillText(n, L - 8, y + rh / 2);
      if (!k) { c.strokeStyle = col('--s-blue'); c.lineWidth = 2; c.beginPath(); hist.forEach((q, j) => { const yy = y + rh - 4 - q[1] / 150 * (rh - 7), x = Math.max(L, X(q[0])); j ? c.lineTo(x, yy) : c.moveTo(x, yy); }); c.stroke(); return; }
      c.fillStyle = col('--s-line'); c.fillRect(L, y + rh - 3, w - L - 8, 1); c.fillStyle = col(k); const id = i + 1; let a = null;
      hist.forEach((q, j) => { if (q[id] && a === null) a = q[0]; if (a !== null && (!q[id] || j === hist.length - 1)) { const x = Math.max(L, X(a)); c.fillRect(x, y + 4, Math.max(1.5, X(q[0]) - x), rh - 8); a = null; } }); });
    c.fillStyle = col('--s-mute'); c.textAlign = 'left'; c.fillText('2 minuti fa', L, h - 8); c.textAlign = 'right'; c.fillText('adesso', w - 8, h - 8);
    const note = { ice: '<b class="bad">1200 ms senza messaggi: la vite si è fermata da sola</b>', water: '<b class="bad">1200 ms senza messaggi: la pompa si è spenta da sola</b>', lost: '<b class="bad">il comando non arriva: la rete non c\'è</b>', busy: '<b>la vite è impegnata, riprova tra poco</b>' }[M.msg] || '';
    rd.innerHTML = `<span><b>${NAMES[e.phase]}</b></span>${e.phase === STOP ? '' : `<span>mancano ${nf(e.left(M.t) / 1000, 1)} s</span>`}<span>servo ${e.angle}°</span><span>cicli completati ${e.cycles}</span>${press || s.hold || M.w ? '<span>durante l\'erogazione il tempo va a 1×</span>' : ''}<span>${note}</span>`;
  }
  let idle = 0, prevAng = 132, pourT = 0, vis = false, last = 0, raf = 0;
  const loop = now => { const dt = Math.min(.05, (now - last) / 1000); last = now; const v = press || M.s.hold || M.w ? 1 : speed; acc += dt * 1000 * v; const n = Math.floor(acc / 10) * 10; acc -= n; sim(n); paint(dt); raf = vis ? requestAnimationFrame(loop) : 0; }; let acc = 0;
  go(60); if (matchMedia('(prefers-reduced-motion: reduce)').matches) speed = 1; mark(); sim(60000); ang = M.e.angle; paint();
  new IntersectionObserver(es => { vis = es[0].isIntersecting; if (!vis) up(); if (vis && !raf) { last = performance.now(); raf = requestAnimationFrame(loop); } }).observe(root);
  root.iceTest = { M, sim, paint };
}
const init = () => document.querySelectorAll('.nl[data-w="ice"]').forEach(ice);
document.readyState === 'loading' ? document.addEventListener('DOMContentLoaded', init) : init();
})();
