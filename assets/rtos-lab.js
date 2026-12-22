// Ham Radio Pills · FreeRTOS ("rtos"): loop() e task sullo stesso core, con il tasto dell'acqua.
// Tempo rallentato: un secondo vero vale 100 ms simulati. Durate prese dal firmware di IceCube V12.
(() => {
const TASK = 10, DRAW = 200, DRAW_MS = 25, LONG = 500, DEB = 25, WIN = 500;
class Sim {
  constructor() { this.t = 0; this.inTask = true; this.finger = false; this.pump = false; this.busy = 0; this.kind = ''; this.nextDraw = 60; this.want = 0; this.raw = this.down = false; this.ch = 0; this.log = []; this.relAt = null; this.last = null; this.lastWhere = ''; }
  poll() {                                              // antirimbalzo come in panel_input.h
    if (this.finger !== this.raw) { this.raw = this.finger; this.ch = this.t; }
    if (this.raw !== this.down && this.t - this.ch >= DEB) { this.down = this.raw; this.pump = this.down; if (!this.down && this.relAt !== null) { this.last = this.t - this.relAt; this.relAt = null; } }
  }
  press(on) { if (on === this.finger) return; this.finger = on; if (on) { this.relAt = null; this.last = null; } else if (this.pump) this.relAt = this.t; }
  step() {                                              // 1 ms
    const task = this.t % TASK === 0;
    if (task && this.inTask) this.poll();
    if (this.busy > 0) { if (--this.busy === 0) this.kind = ''; }
    else { if (!this.inTask) this.poll(); if (this.want) { this.want = 0; this.busy = LONG; this.kind = 'long'; } else if (this.t >= this.nextDraw) { this.nextDraw = this.t + DRAW; this.busy = DRAW_MS; this.kind = 'draw'; } }
    this.log.push([this.t, this.finger, this.pump, this.kind, task]); if (this.log.length > WIN) this.log.shift(); this.t++;
  }
}
if (typeof module !== 'undefined') { module.exports = { Sim }; return; }
const el = h => { const d = document.createElement('div'); d.innerHTML = h.trim(); return d.firstElementChild; };
function lab(root) {
  const S = new Sim(); let vis = false, raf = 0, last = 0, acc = 0, w = 1, h = 1, auto = [];
  root.append(el('<div class="nl-cv rt-cv"><canvas role="img" aria-label="Andamento nel tempo di tasto, task, loop e pompa"></canvas></div>'));
  root.append(el(`<div class="nl-ctl"><div class="nl-btns"><button class="rt-hold">ACQUA (tieni premuto)</button><button data-a>Blocca loop() per 500 ms</button><button data-b>Prova guidata</button></div>
<div class="nl-btns"><span class="nl-seg"><span>il tasto lo legge</span><button data-m="1">il task</button><button data-m="0">loop()</button></span></div><div class="nl-read" role="status"></div></div>`));
  const cv = root.querySelector('canvas'), c = cv.getContext('2d'), host = cv.parentElement, rd = root.querySelector('.nl-read'), hb = root.querySelector('.rt-hold');
  const mark = () => root.querySelectorAll('[data-m]').forEach(b => b.classList.toggle('on', !!+b.dataset.m === S.inTask));
  root.querySelectorAll('[data-m]').forEach(b => b.onclick = () => { S.inTask = !!+b.dataset.m; S.last = null; mark(); });
  root.querySelector('[data-a]').onclick = () => { S.want = 1; };
  root.querySelector('[data-b]').onclick = () => { S.press(false); const t = S.t; auto = [[t + 60, () => S.press(true)], [t + 180, () => { S.want = 1; }], [t + 260, () => S.press(false)]]; };
  hb.addEventListener('pointerdown', e => { e.preventDefault(); hb.setPointerCapture(e.pointerId); auto = []; S.press(true); }); ['pointerup', 'pointercancel', 'blur'].forEach(n => hb.addEventListener(n, () => { if (!auto.length) S.press(false); }));
  hb.addEventListener('contextmenu', e => e.preventDefault()); hb.addEventListener('keydown', e => { if (e.key === ' ' || e.key === 'Enter') { e.preventDefault(); if (!e.repeat) { auto = []; S.press(true); } } }); hb.addEventListener('keyup', e => { if (e.key === ' ' || e.key === 'Enter') S.press(false); });
  new ResizeObserver(() => { const r = host.getBoundingClientRect(), d = Math.min(devicePixelRatio || 1, 2); w = r.width; h = r.height; cv.width = w * d; cv.height = h * d; cv.style.width = w + 'px'; cv.style.height = h + 'px'; c.setTransform(d, 0, 0, d, 0, 0); paint(); }).observe(host);
  function run(ms) { for (let i = 0; i < ms; i++) { while (auto.length && S.t >= auto[0][0]) auto.shift()[1](); S.step(); } }
  function paint() {
    const cs = getComputedStyle(root), col = k => cs.getPropertyValue(k).trim(), L = w < 560 ? 74 : 150, rows = [['Dito sul tasto', '--s-mute'], ['Task, priorità 2', '--s-grn'], ['loop(), priorità 1', '--s-blue'], ['Pompa (R4)', '--s-amb']], sh = ['Dito', 'Task', 'loop()', 'Pompa'], rh = (h - 26) / 4, X = t => w - 10 - (S.t - t) / WIN * (w - L - 10);
    c.clearRect(0, 0, w, h); c.font = '13px system-ui'; c.textBaseline = 'middle';
    rows.forEach(([n], i) => { c.textAlign = 'right'; c.fillStyle = col('--s-ink'); c.fillText(w < 560 ? sh[i] : n, L - 10, 4 + rh * i + rh / 2); c.fillStyle = col('--s-line'); c.fillRect(L, 4 + rh * (i + 1) - 6, w - L - 10, 1); });
    const seg = (i, f, k, a = 1) => { let s = null; c.fillStyle = col(k); c.globalAlpha = a; S.log.forEach((q, j) => { const on = f(q); if (on && s === null) s = q[0]; if (s !== null && (!on || j === S.log.length - 1)) { const e = on ? q[0] + 1 : q[0]; c.fillRect(X(s), 6 + rh * i, Math.max(1.5, X(e) - X(s)), rh - 12); s = null; } }); c.globalAlpha = 1; };
    seg(0, q => q[1], '--s-mute'); seg(2, q => q[3] === '', '--s-blue', .18); seg(2, q => q[3] === 'draw', '--s-blue', .75); seg(2, q => q[3] === 'long', '--s-red', .85); seg(3, q => q[2], '--s-amb');
    c.fillStyle = col('--s-grn'); S.log.forEach(q => { if (q[4]) c.fillRect(X(q[0]), 6 + rh, 2, rh - 12); });
    // etichette dentro i blocchi larghi
    let s = null; c.textAlign = 'center'; c.fillStyle = '#fff'; c.font = '600 12px system-ui'; S.log.forEach((q, j) => { if (q[3] === 'long' && s === null) s = q[0]; if (s !== null && (q[3] !== 'long' || j === S.log.length - 1)) { if (X(q[0]) - X(s) > 90) c.fillText('occupato', (X(s) + X(q[0])) / 2, 4 + rh * 2.5 - 1); s = null; } });
    c.fillStyle = col('--s-mute'); c.font = '12px system-ui'; c.textAlign = 'left'; c.fillText('500 ms fa', L, h - 9); c.textAlign = 'right'; c.fillText('adesso', w - 10, h - 9);
    const wait = S.relAt !== null ? S.t - S.relAt : null;
    rd.innerHTML = `<span>loop(): <b>${S.kind === 'long' ? 'bloccato' : S.kind === 'draw' ? 'disegna il display' : 'libero'}</b></span><span>pompa <b>${S.pump ? 'accesa' : 'spenta'}</b></span>` + (wait !== null ? `<span>tasto rilasciato da <b class="bad">${wait} ms</b></span>` : S.last !== null ? `<span>spenta <b${S.last > 60 ? ' class="bad"' : ''}>${S.last} ms</b> dopo il rilascio</span>` : '<span>tieni premuto ACQUA, blocca loop() e rilascia</span>');
  }
  const loop = now => { const d = Math.min(.05, (now - last) / 1000); last = now; acc += d * 100; const n = Math.floor(acc); acc -= n; run(n); paint(); raf = vis ? requestAnimationFrame(loop) : 0; };
  mark(); run(WIN); paint(); new IntersectionObserver(x => { vis = x[0].isIntersecting; if (vis && !raf) { last = performance.now(); raf = requestAnimationFrame(loop); } }).observe(root);
  root.rtTest = { S, run, paint };
}
const init = () => document.querySelectorAll('.nl[data-w="rtos"]').forEach(lab);
document.readyState === 'loading' ? document.addEventListener('DOMContentLoaded', init) : init();
})();
