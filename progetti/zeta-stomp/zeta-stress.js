// Studio strutturale della Zeta Stomp: mostra i risultati del calcolo (sforzo e spostamento) su ogni modello.
// File .bin: lunghezza intestazione (u32), JSON, triangoli, posizioni i16, spostamenti i16, sforzo u8 (mezzi punti %).
const box = document.querySelector('.zs-fem');
const CASES = JSON.parse(box?.dataset.cases || '[]');
const $ = s => box.querySelector(s);
const it = (v, d) => v.toLocaleString('it-IT', { minimumFractionDigits: d, maximumFractionDigits: d });
// colori: 0 % grigio chiaro, 50 % rosso (l'obiettivo), oltre diventa viola scuro
const STOPS = [[0, [226, 232, 238]], [6, [188, 214, 226]], [14, [250, 224, 130]], [28, [247, 160, 60]], [42, [224, 78, 46]], [50, [176, 20, 40]], [70, [70, 0, 70]]];
function ramp(p) {
  for (let i = 1; i < STOPS.length; i++) if (p <= STOPS[i][0]) { const [a, c] = STOPS[i - 1], [b, d] = STOPS[i], k = (p - a) / (b - a); return c.map((x, j) => x + (d[j] - x) * k); }
  return STOPS[STOPS.length - 1][1];
}
if (box) {
  $('.fem-scale').style.background = `linear-gradient(90deg,${STOPS.map(([p, c]) => `rgb(${c}) ${p / 70 * 100}%`).join(',')})`;
  new IntersectionObserver((es, io) => { if (es.some(e => e.isIntersecting)) { io.disconnect(); start().catch(e => { console.warn(e); box.classList.add('fem-fail'); }); } }, { rootMargin: '250px' }).observe(box);
}
async function start() {
  const THREE = await import('three');
  const { OrbitControls } = await import('https://cdn.jsdelivr.net/npm/three@0.160.0/examples/jsm/controls/OrbitControls.js');
  const LUT = Array.from({ length: 256 }, (_, i) => { const c = new THREE.Color().setRGB(...ramp(i / 2).map(x => x / 255), THREE.SRGBColorSpace); return [c.r, c.g, c.b]; });
  const stage = $('.fem-stage'), renderer = new THREE.WebGLRenderer({ antialias: true, alpha: true });
  renderer.setPixelRatio(Math.min(devicePixelRatio || 1, 2)); stage.appendChild(renderer.domElement);
  const scene = new THREE.Scene(), camera = new THREE.PerspectiveCamera(32, 1, 5, 3000); camera.up.set(0, 0, 1);
  const ctl = new OrbitControls(camera, renderer.domElement); ctl.enableDamping = true;
  scene.add(new THREE.HemisphereLight(0xffffff, 0x8a94a0, 2.3));
  const sun = new THREE.DirectionalLight(0xffffff, 1.3); sun.position.set(-80, -120, 260); scene.add(sun);
  const low = new THREE.DirectionalLight(0xffffff, 1.1); low.position.set(60, -60, -200); scene.add(low);
  const mat = new THREE.MeshStandardMaterial({ vertexColors: true, flatShading: true, roughness: .8, side: THREE.DoubleSide });
  const world = new THREE.Group(); scene.add(world);
  let cur = null, load = 1, amp = +$('.fem-amp').value, turn = 0, anim = 0, under = false, size = 220;
  const cache = new Map();
  async function get(f) {
    if (cache.has(f)) return cache.get(f);
    const r = await fetch(`3d/studio/${f}.bin?v=2`); if (!r.ok) throw Error(f);
    const b = await r.arrayBuffer(), n = new DataView(b).getUint32(0, true), h = JSON.parse(new TextDecoder().decode(new Uint8Array(b, 4, n)));
    let o = 4 + n; const tri = h.idx === 4 ? new Uint32Array(b, o, h.nt * 3) : new Uint16Array(b, o, h.nt * 3);
    o += tri.byteLength; o += (4 - o % 4) % 4;
    const pos = Float32Array.from(new Int16Array(b, o, h.nv * 3), x => x * h.sp); o += h.nv * 6;
    const mv = Float32Array.from(new Int16Array(b, o, h.nv * 3), x => x * h.sm); o += h.nv * 6;
    const ut = new Uint8Array(b, o, h.nv), d = { h, tri, pos, mv, ut };
    if (cache.size > 2) cache.delete(cache.keys().next().value);
    cache.set(f, d); return d;
  }
  const paint = () => {
    if (!cur) return; const { d, geo } = cur, p = geo.attributes.position.array, c = geo.attributes.color.array, k = amp * load;
    for (let i = 0; i < p.length; i++) p[i] = d.pos[i] + d.mv[i] * k;
    for (let i = 0; i < d.ut.length; i++) { const l = LUT[Math.round(d.ut[i] * load)]; c[3 * i] = l[0]; c[3 * i + 1] = l[1]; c[3 * i + 2] = l[2]; }
    geo.attributes.position.needsUpdate = geo.attributes.color.needsUpdate = true;
    cur.foot.position.z = cur.dz * k; cur.foot.visible = load > .02;
  };
  const view = () => { under = !!(cur && cur.c.u); home(); };
  const home = () => { const s = size * (stage.clientWidth < 520 ? 1.5 : .95) * (under ? 1.15 : 1); camera.position.set(-.35 * s, (under ? -.55 : -1.35) * s, (under ? -1.75 : 1.25) * s); ctl.target.set(0, 0, -12); ctl.update(); $('.fem-under').classList.toggle('on', under); };
  function press() {
    cancelAnimationFrame(anim); const t0 = performance.now();
    const step = t => { const k = Math.min(1, Math.max(0, (t - t0) / 2600)); load = k < .45 ? Math.sin(k / .45 * Math.PI / 2) : k < .6 ? 1 : k < .8 ? 1 - (k - .6) / .2 : (k - .8) / .2; if (k >= 1) load = 1; paint(); if (k < 1) anim = requestAnimationFrame(step); };
    anim = requestAnimationFrame(step);
  }
  async function pick(c) {
    const n = ++turn; box.classList.add('busy');
    let d; try { d = await get(c.f); } catch (e) { console.warn(e); if (n === turn) { box.classList.remove('busy'); $('.fem-tip').textContent = 'Modello non caricato: riprova.'; } return; }
    if (n !== turn) return; box.classList.remove('busy'); cancelAnimationFrame(anim); load = 1;
    const old = cur && cur.group; if (old) { world.remove(old); old.traverse(o => { o.geometry?.dispose(); if (o.material && o.material !== mat) o.material.dispose(); }); }
    const h = d.h, geo = new THREE.BufferGeometry(); geo.setIndex(new THREE.BufferAttribute(d.tri, 1));
    geo.setAttribute('position', new THREE.BufferAttribute(new Float32Array(d.pos), 3)); geo.setAttribute('color', new THREE.BufferAttribute(new Float32Array(d.pos.length), 3));
    geo.computeBoundingBox(); const bb = geo.boundingBox, cx = (bb.min.x + bb.max.x) / 2; size = bb.max.x - bb.min.x;
    const group = new THREE.Group(), mesh = new THREE.Mesh(geo, mat); mesh.frustumCulled = false; group.add(mesh); group.position.x = -cx;
    const sup = new THREE.Group(); group.add(sup);
    for (const s of h.sup) { const [x0, y0, z0, x1, y1, z1] = s.b, post = s.r && s.n !== 'Parete' && s.n !== 'Fianco', edge = s.n === 'Bordo inferiore', rub = /^(Striscia|Tassello)/.test(s.n);
      if (edge) continue;
      const g = post ? new THREE.BoxGeometry(x1 - x0, y1 - y0, 9) : new THREE.BoxGeometry(Math.max(2, x1 - x0), Math.max(2, y1 - y0), 2.5);
      const m = new THREE.Mesh(g, new THREE.MeshStandardMaterial({ color: rub ? 0x3a3f45 : post ? 0x2f9e5a : 0x1d6fc2, roughness: .7 })); m.position.set((x0 + x1) / 2, (y0 + y1) / 2, post ? z0 - 5 : z0 - 1.6); sup.add(m); }
    sup.visible = $('.fem-sup').checked;
    const foot = new THREE.Group(), fm = new THREE.MeshStandardMaterial({ color: 0x0b2a4a, roughness: .5 });
    const cone = new THREE.Mesh(new THREE.ConeGeometry(7, 16, 24), fm), rod = new THREE.Mesh(new THREE.CylinderGeometry(2.6, 2.6, 26, 16), fm);
    cone.rotation.x = -Math.PI / 2; cone.position.z = 9; rod.rotation.x = Math.PI / 2; rod.position.z = 30; foot.add(cone, rod);
    const inner = new THREE.Group(); inner.add(foot); inner.position.set(h.spot[0], h.spot[1], h.spot[2] || 0); group.add(inner);
    const pk = new THREE.Mesh(new THREE.SphereGeometry(2.4, 20, 14), new THREE.MeshBasicMaterial({ color: 0xe0007a })); pk.position.set(...h.at); group.add(pk);
    world.rotation.x = h.tilt * Math.PI / 180; world.add(group);
    let dz = 0, best = 1e9; for (let i = 0; i < d.ut.length; i++) { const q = (d.pos[3 * i] - h.spot[0]) ** 2 + (d.pos[3 * i + 1] - h.spot[1]) ** 2 + (d.pos[3 * i + 2] - (h.spot[2] || 0)) ** 2; if (q < best) { best = q; dz = d.mv[3 * i + 2]; } }
    cur = { c, d, geo, group, mesh, foot, dz, sup }; paint(); view();
    let mm = 0; for (let i = 0; i < d.mv.length; i += 3) mm = Math.max(mm, Math.hypot(d.mv[i], d.mv[i + 1], d.mv[i + 2]));
    const ok = h.factor >= 2;
    $('.fem-k').innerHTML = `<div><b>${Math.round(-h.force / 10)} kg</b><span>carico</span></div><div class="${ok ? 'ok' : 'no'}"><b>${it(Math.floor(h.factor * 100) / 100, 2)}</b><span>margine, obiettivo 2 ${ok ? '✓' : '✗ sotto'}</span></div><div><b>${it(h.peak, 0)} %</b><span>punto più sollecitato</span></div><div><b>${it(mm, 2)} mm</b><span>flessione reale</span></div>`;
    $('.fem-txt').innerHTML = c.t; $('.fem-tip').textContent = 'Tocca il modello per leggere un punto.';
  }
  const tabs = $('.fem-size'), sub = $('.fem-case'), groups = [...new Set(CASES.map(c => c.g))];
  const mk = (host, txt, fn) => { const b = document.createElement('button'); b.type = 'button'; b.textContent = txt; b.addEventListener('click', () => { for (const o of host.children) { o.classList.toggle('on', o === b); o.setAttribute('aria-pressed', o === b); } fn(); }); host.appendChild(b); return b; };
  for (const g of groups) mk(tabs, g, () => { sub.replaceChildren(); for (const c of CASES.filter(c => c.g === g)) mk(sub, c.n, () => { pick(c); }); sub.children[0].click(); });
  tabs.children[0].click();
  $('.fem-amp').addEventListener('input', e => { amp = +e.target.value; $('.fem-ampv').textContent = amp ? `×${amp}` : 'spenta'; cancelAnimationFrame(anim); load = 1; paint(); });
  $('.fem-press').addEventListener('click', press);
  $('.fem-under').addEventListener('click', () => { under = !under; home(); });
  $('.fem-home').addEventListener('click', view);
  $('.fem-sup').addEventListener('change', e => { if (cur) cur.sup.visible = e.target.checked; });
  let dn = null; const cv = renderer.domElement;
  cv.addEventListener('pointerdown', e => { dn = [e.clientX, e.clientY]; });
  cv.addEventListener('pointerup', e => {
    if (!dn || !cur || Math.hypot(e.clientX - dn[0], e.clientY - dn[1]) > 6) return;
    const r = cv.getBoundingClientRect(), ray = new THREE.Raycaster(); ray.setFromCamera(new THREE.Vector2((e.clientX - r.left) / r.width * 2 - 1, 1 - (e.clientY - r.top) / r.height * 2), camera);
    cur.geo.computeBoundingSphere(); const hit = ray.intersectObject(cur.mesh)[0]; if (!hit) return;
    const { d } = cur, q = [hit.face.a, hit.face.b, hit.face.c], p = Math.max(...q.map(i => d.ut[i] / 2)), m = Math.max(...q.map(i => Math.hypot(d.mv[3 * i], d.mv[3 * i + 1], d.mv[3 * i + 2])));
    $('.fem-tip').textContent = `In quel punto: ${it(p, 0)} % del limite, spostamento ${it(m, 2)} mm.`;
  });
  const fit = () => { const w = stage.clientWidth, h = stage.clientHeight; renderer.setSize(w, h, false); camera.aspect = w / h; camera.updateProjectionMatrix(); }; new ResizeObserver(fit).observe(stage); fit();
  new IntersectionObserver(es => renderer.setAnimationLoop(es[es.length - 1].isIntersecting ? () => { ctl.update(); renderer.render(scene, camera); } : null)).observe(stage);
  box.classList.add('fem-ready');
}
