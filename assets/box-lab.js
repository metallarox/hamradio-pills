// Ham Radio Pills · animazione degli incastri di Scatolator ("fingers").
// Stessa regola di scatolator_core.segments(): il tratto interno L − 2t è diviso in n parti uguali, n dispari.
(() => {
const nf = (x, d = 1) => Number.isFinite(x) ? x.toFixed(d).replace('.', ',') : '—';
const el = h => { const d = document.createElement('div'); d.innerHTML = h.trim(); return d.firstElementChild; };
const theme = () => { const dk = document.documentElement.getAttribute('data-theme') === 'dark';
  return dk ? { ink: '#e6eef7', mute: '#93a3b8', A: '#c9a26b', A2: '#a9824f', B: '#7fb3d5', B2: '#5b93b8', line: '#26344a', o: '#ff7a5c', g: '#4fc27a' }
            : { ink: '#0a1a2e', mute: '#64748b', A: '#d9b88a', A2: '#b48f5c', B: '#9ec9e6', B2: '#5f9cc4', line: '#cfd8e3', o: '#e0563b', g: '#2a9d5c' }; };

function segments(L, t, f) {
  const inner = L - 2 * t; if (inner <= 0) return null;
  const raw = inner / f; let n = Math.max(1, Math.round(raw)), alt = null;
  if (n % 2 === 0) { const lo = n - 1, hi = n + 1; alt = [lo, hi];
    n = lo >= 1 && Math.abs(inner / lo - f) <= Math.abs(inner / hi - f) ? lo : hi; }
  return { inner, raw, n, w: inner / n, alt };
}

function fingers(root) {
  const S = { L: 120, t: 3, f: 10, k: 0 };
  root.append(el('<div class="nl-cv nl-wide bx-cv" style="height:270px"></div>'));
  const ctl = el(`<div class="nl-ctl"><div class="nl-sl">
    <label>lunghezza del lato <input type="range" min="20" max="300" step="1" data-k="L"><b data-o="L"></b></label>
    <label>spessore del materiale <input type="range" min="1" max="10" step="0.1" data-k="t"><b data-o="t"></b></label></div><div class="nl-sl">
    <label>larghezza voluta del dente <input type="range" min="3" max="40" step="0.5" data-k="f"><b data-o="f"></b></label>
    <label>kerf del laser <input type="range" min="0" max="0.4" step="0.01" data-k="k"><b data-o="k"></b></label>
    <button class="nl-reset">scatola d'esempio: 120 mm</button></div><div class="nl-read"></div></div>`);
  root.append(ctl);
  const U = { L: v => nf(v, 0) + ' mm', t: v => nf(v, 1) + ' mm', f: v => nf(v, 1) + ' mm', k: v => nf(v, 2) + ' mm' };
  const inputs = ctl.querySelectorAll('input'), rd = ctl.querySelector('.nl-read');
  const sync = () => inputs.forEach(i => { S[i.dataset.k] = +i.value; ctl.querySelector(`[data-o="${i.dataset.k}"]`).textContent = U[i.dataset.k](+i.value); });
  const put = () => inputs.forEach(i => { i.value = S[i.dataset.k]; });
  inputs.forEach(i => i.addEventListener('input', () => { sync(); ph = 0; }));
  ctl.querySelector('.nl-reset').addEventListener('click', () => { Object.assign(S, { L: 120, t: 3, f: 10, k: 0 }); put(); sync(); ph = 0; });
  put(); sync();
  const host = root.querySelector('.bx-cv'), cv = document.createElement('canvas'); host.appendChild(cv);
  const c = cv.getContext('2d'); let w = 1, h = 1;
  const rs = () => { const r = host.getBoundingClientRect(), d = Math.min(devicePixelRatio || 1, 2); w = r.width; h = r.height; cv.width = w * d; cv.height = h * d; c.setTransform(d, 0, 0, d, 0, 0); };
  new ResizeObserver(rs).observe(host); rs();
  let ph = 0, vis = false, last = 0, raf = 0, txt = 0;
  const draw = dt => {
    const T = theme(); ph = (ph + dt / 4) % 1;
    c.clearRect(0, 0, w, h);
    const sg = segments(S.L, S.t, S.f);
    if (!sg) { c.fillStyle = T.o; c.font = '14px system-ui'; c.textAlign = 'center'; c.fillText('Lato troppo corto per questo spessore: L − 2t ≤ 0', w / 2, h / 2); rd.innerHTML = ''; return; }
    const pad = 34, sc = (w - 2 * pad) / S.L, X = v => pad + v * sc;
    const th = Math.max(6, Math.min(40, S.t * sc * 1.0)), body = 54;
    // movimento: B sale verso A, si incastra, resta, poi riparte
    const e = ph < 0.45 ? 1 - Math.pow(1 - ph / 0.45, 3) : ph < 0.85 ? 1 : 1 - (ph - 0.85) / 0.15;
    const gap = (1 - e) * 70;
    const yA = 40, yJ = yA + body;                // linea di giunzione del pannello A
    const yB = yJ + th + gap;                     // bordo inferiore della zona dei denti di B
    const kp = S.k / 2 * sc;                      // compensazione del kerf, in pixel
    const seg = [[0, S.t, 'A']].concat(Array.from({ length: sg.n }, (_, i) => [S.t + i * sg.w, S.t + (i + 1) * sg.w, i % 2 === 0 ? 'A' : 'B']), [[S.L - S.t, S.L, 'A']]);
    // pannello A: corpo + denti verso il basso
    c.fillStyle = T.A; c.strokeStyle = T.A2; c.lineWidth = 1.2;
    c.beginPath(); c.moveTo(X(0), yA); c.lineTo(X(S.L), yA);
    for (let i = seg.length - 1; i >= 0; i--) { const [a, b, o] = seg[i], yy = o === 'A' ? yJ + th : yJ; c.lineTo(X(b) + (o === 'A' ? kp : -kp), yy); c.lineTo(X(a) - (o === 'A' ? kp : -kp), yy); }
    c.closePath(); c.fill(); c.stroke();
    // pannello B: denti verso l'alto dove A ha i vuoti
    c.fillStyle = T.B; c.strokeStyle = T.B2;
    c.beginPath(); c.moveTo(X(0), yB + body); c.lineTo(X(0), yB);
    for (const [a, b, o] of seg) { const yy = o === 'B' ? yB - th : yB; c.lineTo(X(a) - (o === 'B' ? kp : -kp), yy); c.lineTo(X(b) + (o === 'B' ? kp : -kp), yy); }
    c.lineTo(X(S.L), yB + body); c.closePath(); c.fill(); c.stroke();
    // etichette
    c.font = '12px system-ui'; c.textAlign = 'left'; c.fillStyle = T.ink;
    c.fillText(w < 560 ? 'pannello A: denti alle estremità' : 'pannello A: i denti alle due estremità sono suoi', X(0), yA - 8);
    c.fillText(w < 560 ? 'pannello B' : 'pannello B: i denti nei vuoti di A', X(0), yB + body + 18);
    // quote
    const yq = yA + body / 2 - 4; c.strokeStyle = '#5a4424'; c.fillStyle = '#4a3618'; c.lineWidth = 1; c.textAlign = 'center';
    const dim = (a, b, y, s) => { c.beginPath(); c.moveTo(X(a), y); c.lineTo(X(b), y); c.moveTo(X(a), y - 4); c.lineTo(X(a), y + 4); c.moveTo(X(b), y - 4); c.lineTo(X(b), y + 4); c.stroke(); c.fillText(s, (X(a) + X(b)) / 2, y - 5); };
    dim(S.t, S.L - S.t, yq, w < 560 ? `L − 2t = ${nf(sg.inner, 1)} mm = ${sg.n} × ${nf(sg.w, 2)} mm` : `tratto interno L − 2t = ${nf(sg.inner, 1)} mm, in ${sg.n} denti da ${nf(sg.w, 2)} mm`);
    if (S.t * sc > 14) { c.fillText('t', (X(0) + X(S.t)) / 2, yJ + th / 2 + 4); c.fillText('t', (X(S.L - S.t) + X(S.L)) / 2, yJ + th / 2 + 4); }
    // numeri dei denti
    if (sg.w * sc > 16) { c.font = '11px system-ui'; c.fillStyle = T.ink; c.fillStyle = '#2b2b2b'; seg.slice(1, -1).forEach(([a, b], i) => c.fillText(String(i + 1), (X(a) + X(b)) / 2, (seg[i + 1][2] === 'A' ? yJ + th - 4 : yB - 4) + (seg[i + 1][2] === 'A' ? 0 : 0))); }
    if (e === 1 && ph < 0.85) { c.fillStyle = T.g; c.font = 'bold 13px system-ui'; const msg = S.k > 0 ? `chiuso, con ${nf(S.k, 2)} mm di interferenza per dente: entra a pressione` : 'chiuso: nessun vuoto, nessuna sovrapposizione'; if (w < 560) { c.textAlign = 'left'; c.fillText(S.k > 0 ? `chiuso, a pressione (${nf(S.k, 2)} mm)` : 'chiuso: niente vuoti', X(0), yB + body + 38); } else { c.textAlign = 'right'; c.fillText(msg, X(S.L), yB + body + 18); } }
    if (performance.now() - txt > 120) { txt = performance.now();
      const alt = sg.alt ? `<span>${nf(sg.raw, 2)} arrotonda a ${Math.round(sg.raw)}, pari: tra ${sg.alt[0]} (${nf(sg.inner / sg.alt[0], 2)} mm) e ${sg.alt[1]} (${nf(sg.inner / sg.alt[1], 2)} mm) vince il più vicino a ${nf(S.f, 1)} mm → <b>${sg.n}</b></span>` : `<span>${nf(sg.inner, 1)} / ${nf(S.f, 1)} = ${nf(sg.raw, 2)} → <b>${sg.n}</b>, già dispari</span>`;
      rd.innerHTML = `${alt}<span>dente reale <b>${nf(sg.w, 2)} mm</b> (${sg.w >= S.f ? '+' : ''}${nf((sg.w / S.f - 1) * 100, 1)} % rispetto al voluto)</span><span>A ha ${(sg.n + 1) / 2} denti, B ne ha ${(sg.n - 1) / 2}</span>${sg.w < 2 * S.t ? '<span><b class="bad">denti più stretti di due spessori: fragili</b></span>' : ''}`; }
  };
  const tick = now => { draw(Math.min(0.05, (now - last) / 1000)); last = now; raf = vis ? requestAnimationFrame(tick) : 0; };
  new IntersectionObserver(es => { vis = es[0].isIntersecting; if (vis && !raf) { last = performance.now(); raf = requestAnimationFrame(tick); } }).observe(root);
}
const init = () => document.querySelectorAll('.nl[data-w="fingers"]').forEach(fingers);
document.readyState === 'loading' ? document.addEventListener('DOMContentLoaded', init) : init();
})();
