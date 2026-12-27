// Small drawing kit: hand-placed control points -> smooth paths, and a
// "relief" (height map -> diffuse light -> skin colour ramp) made of SVG filters.
let prec = 10; // height levels are blurred anyway, so they are written with whole numbers
const f = v => (Math.round(v * prec) / prec).toString();
const coarse = fn => { prec = 1; const r = fn(); prec = 10; return r; };
let uid = 0; const defs = [];
const W = 1536, H = 1024;

function catmull(pts, per = 6, closed = false) { // pts: arrays of equal length
  const n = pts.length, out = [], get = i => closed ? pts[(i + n) % n] : pts[Math.max(0, Math.min(n - 1, i))];
  const segs = closed ? n : n - 1;
  for (let i = 0; i < segs; i++) for (let k = 0; k < per; k++) {
    const t = k / per, [a, b, c, d] = [get(i - 1), get(i), get(i + 1), get(i + 2)];
    out.push(b.map((_, j) => 0.5 * (2 * b[j] + (c[j] - a[j]) * t + (2 * a[j] - 5 * b[j] + 4 * c[j] - d[j]) * t * t + (3 * b[j] - a[j] - 3 * c[j] + d[j]) * t * t * t)));
  }
  if (!closed) out.push([...pts[n - 1]]);
  return out;
}
// closed smooth bezier through points
function closedPath(p) {
  const n = p.length; let s = `M${f(p[0][0])} ${f(p[0][1])}`;
  for (let i = 0; i < n; i++) {
    const a = p[(i - 1 + n) % n], b = p[i], c = p[(i + 1) % n], d = p[(i + 2) % n];
    s += `C${f(b[0] + (c[0] - a[0]) / 6)} ${f(b[1] + (c[1] - a[1]) / 6)} ${f(c[0] - (d[0] - b[0]) / 6)} ${f(c[1] - (d[1] - b[1]) / 6)} ${f(c[0])} ${f(c[1])}`;
  }
  return s + 'Z';
}
function openPath(p) {
  const n = p.length, g = i => p[Math.max(0, Math.min(n - 1, i))]; let s = `M${f(p[0][0])} ${f(p[0][1])}`;
  for (let i = 0; i < n - 1; i++) {
    const a = g(i - 1), b = g(i), c = g(i + 1), d = g(i + 2);
    s += `C${f(b[0] + (c[0] - a[0]) / 6)} ${f(b[1] + (c[1] - a[1]) / 6)} ${f(c[0] - (d[0] - b[0]) / 6)} ${f(c[1] - (d[1] - b[1]) / 6)} ${f(c[0])} ${f(c[1])}`;
  }
  return s;
}
// limb: centreline with radii. k shrinks the radius (for nested height levels)
function tube(pts, k = 1, per = 4, sq = 1) {
  const c = catmull(pts, per), n = c.length, L = [], R = [];
  for (let i = 0; i < n; i++) {
    const a = c[Math.max(0, i - 1)], b = c[Math.min(n - 1, i + 1)];
    let dx = b[0] - a[0], dy = b[1] - a[1]; const l = Math.hypot(dx, dy) || 1; dx /= l; dy /= l;
    const r = c[i][2] * k;
    L.push([c[i][0] + dy * r, c[i][1] - dx * r]); R.push([c[i][0] - dy * r, c[i][1] + dx * r]);
  }
  const cap = (i, j) => { // semicircle after point i, direction from j to i
    let dx = c[i][0] - c[j][0], dy = c[i][1] - c[j][1]; const l = Math.hypot(dx, dy) || 1; dx /= l; dy /= l;
    const r = c[i][2] * k, o = [];
    for (const a of [-60, -30, 0, 30, 60]) { const t = a * Math.PI / 180, e = Math.cos(t) * sq, s = Math.sin(t) * Math.pow(Math.abs(Math.sin(t)) || 1, sq < 1 ? -0.12 : 0);
      o.push([c[i][0] + dx * e * r - dy * s * r, c[i][1] + dy * e * r + dx * s * r]); }
    return o; };
  return closedPath([...L, ...cap(n - 1, n - 2), ...R.reverse(), ...cap(0, 1)]);
}
// superellipse cross-section sampled at even angles: [outline scale, height of the band]
const levels = (n, p) => Array.from({ length: n }, (_, i) => { const a = i / n * Math.PI / 2, b = (i + .5) / n * Math.PI / 2; return [Math.pow(Math.cos(a), 2 / p), Math.pow(Math.sin(b), 2 / p)]; });
const grey = v => { const g = Math.max(0, Math.min(255, Math.round(v * 255))); return `rgb(${g},${g},${g})`; };
// nested levels of a rounded cross-section. h0..h1 = base and top height (0..1)
function hTube(pts, h0, h1, { n = 12, p = 2, sq = 1 } = {}) {
  let s = '';
  coarse(() => { for (const [k, z] of levels(n, p)) s += `<path d="${tube(pts, k, 4, sq)}" fill="${grey(h0 + (h1 - h0) * z)}"/>`; });
  return `<g style="mix-blend-mode:lighten">${s}</g>`;
}
// nested levels of a closed shape shrinking towards a centre
function hBlob(pts, c, h0, h1, { n = 14, p = 2 } = {}) {
  let s = '';
  coarse(() => { for (const [k, z] of levels(n, p)) s += `<path d="${closedPath(pts.map(q => [c[0] + (q[0] - c[0]) * k, c[1] + (q[1] - c[1]) * k]))}" fill="${grey(h0 + (h1 - h0) * z)}"/>`; });
  return `<g style="mix-blend-mode:lighten">${s}</g>`;
}
function hex(c) { return [1, 3, 5].map(i => parseInt(c.slice(i, i + 2), 16)); }
function ramp(stops) { // [[pos,color],...] -> 17-entry tables
  const T = [[], [], []];
  for (let i = 0; i <= 16; i++) { const t = i / 16; let j = 0; while (j < stops.length - 2 && t > stops[j + 1][0]) j++;
    const [p0, c0] = stops[j], [p1, c1] = stops[j + 1], u = Math.max(0, Math.min(1, (t - p0) / (p1 - p0))), a = hex(c0), b = hex(c1);
    for (let k = 0; k < 3; k++) T[k].push(((a[k] + (b[k] - a[k]) * u) / 255).toFixed(3)); }
  return `<feComponentTransfer><feFuncR type="table" tableValues="${T[0].join(' ')}"/><feFuncG type="table" tableValues="${T[1].join(' ')}"/><feFuncB type="table" tableValues="${T[2].join(' ')}"/></feComponentTransfer>`;
}
const LIGHT = { az: 238, el: 50, zoom: 1 }; // zoom: relief height follows the scale of the scene
// heights: svg string of grey shapes; sil: path d list (union silhouette)
function relief({ heights, sil, stops, scale, b1 = 2, b2 = 1.5, over = '', spec = 0, shadow = null, outline = null, box = [0, 0, W, H], clipExtra = '' }) {
  const id = 'r' + (++uid), [x, y, w, h] = box, fr = `filterUnits="userSpaceOnUse" x="${x}" y="${y}" width="${w}" height="${h}" color-interpolation-filters="sRGB"`;
  const L = `<feDistantLight azimuth="${LIGHT.az}" elevation="${LIGHT.el}"/>`;
  defs.push(`<filter id="${id}" ${fr}><feColorMatrix values="0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 1 0 0 0 0"/><feGaussianBlur stdDeviation="${b1}" result="h"/>` +
    `<feDiffuseLighting in="h" surfaceScale="${(scale * LIGHT.zoom).toFixed(1)}" diffuseConstant="1" lighting-color="#fff">${L}</feDiffuseLighting><feGaussianBlur stdDeviation="${b2}"/>${ramp(stops)}` +
    (spec ? `<feComponentTransfer result="d"><feFuncA type="linear" slope="1"/></feComponentTransfer><feSpecularLighting in="h" surfaceScale="${(scale * LIGHT.zoom).toFixed(1)}" specularConstant="${spec}" specularExponent="14" lighting-color="#fff4e6">${L}</feSpecularLighting><feGaussianBlur stdDeviation="${b2 + 1.5}" result="s"/><feComposite in="d" in2="s" operator="arithmetic" k1="0" k2="1" k3="1" k4="0"/>` : '') + `</filter>`);
  const paths = sil.map(d => `<path d="${d}"/>`).join('');
  defs.push(`<clipPath id="c${id}">${paths}</clipPath>`);
  let s = '';
  if (shadow) s += shadow.map(q => `<g fill="${q.c || '#14100e'}" opacity="${q.o}" transform="translate(${q.dx} ${q.dy})" filter="url(#${blur(q.b)})"${''}>${q.d ? q.d.map(d => `<path d="${d}"/>`).join('') : paths}</g>`).join('');
  if (outline) s += `<g fill="none" stroke="${outline.c}" stroke-width="${outline.w * 2}" stroke-linejoin="round" opacity="${outline.o ?? 1}">${paths}</g>`;
  s += `<g clip-path="url(#c${id})"${clipExtra}><g filter="url(#${id})"><rect x="${x}" y="${y}" width="${w}" height="${h}" fill="#000"/>${heights}</g>${over}</g>`;
  return s;
}
const blurs = {};
function blur(b) { const k = 'b' + String(b).replace('.', '_'); if (!blurs[k]) { blurs[k] = 1; defs.push(`<filter id="${k}" filterUnits="userSpaceOnUse" x="-900" y="-300" width="1800" height="1700" color-interpolation-filters="sRGB"><feGaussianBlur stdDeviation="${b}"/></filter>`); } return k; }
// soft airbrush touches
const soft = (d, c, o, b, sw = 0) => `<path d="${d}" ${sw ? `fill="none" stroke="${c}" stroke-width="${sw}" stroke-linecap="round" stroke-linejoin="round"` : `fill="${c}"`} opacity="${o}"${b ? ` filter="url(#${blur(b)})"` : ''}/>`;
const ell = (x, y, rx, ry, c, o, b, rot = 0) => `<ellipse cx="${f(x)}" cy="${f(y)}" rx="${rx}" ry="${ry}" fill="${c}" opacity="${o}"${rot ? ` transform="rotate(${f(rot)} ${f(x)} ${f(y)})"` : ''}${b ? ` filter="url(#${blur(b)})"` : ''}/>`;
module.exports = { LIGHT, levels, f, W, H, defs, catmull, closedPath, openPath, tube, hTube, hBlob, grey, relief, blur, soft, ell };
