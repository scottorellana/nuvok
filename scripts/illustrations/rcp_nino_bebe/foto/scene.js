// Infant CPR, two thumb-encircling hands, seen from above. Local units: 20 = 1 cm, x = 0 is the midline.
const K = require('./kit.js'); const { f, W, H, defs, closedPath, openPath, tube, hTube, hBlob, relief, blur, soft, ell } = K;
const fs = require('fs');
const S = 1.22, TOP = 18, TX = W / 2, TY = TOP - 70 * S; K.LIGHT.zoom = S;
const BOX = [-640, 40, 1280, 890];
const BABY = [[0, '#8d5747'], [.25, '#b7836f'], [.5, '#d9ad97'], [.72, '#ecc9b4'], [.9, '#f7ddcd'], [1, '#fdebdf']];
const HAND = [[0, '#43200f'], [.25, '#6d3a25'], [.5, '#98603f'], [.74, '#b97c57'], [.9, '#d09a74'], [1, '#e4b48f']];
const DIAPER = [[0, '#7d8994'], [.3, '#aab5be'], [.55, '#d3dbe0'], [.75, '#edf1f4'], [1, '#ffffff']];
const INK = '#33160d', BINK = '#7f4c40';
const NIP = 508, PAD = 542; // nipple line and centre of the thumb pads
const sym = half => [...half, ...half.slice().reverse().filter(p => Math.abs(p[0]) > .01).map(([x, y]) => [-x, y])];
const mir = a => a.map(p => [-p[0], ...p.slice(1)]);
const id = a => a;
const shadowOf = (sil, list) => list.map(([dx, dy, b, op]) => `<g fill="#14100e" opacity="${op}" transform="translate(${dx} ${dy})" filter="url(#${blur(b)})">${sil.map(d => `<path d="${d}"/>`).join('')}</g>`).join('');

// ---------- limp open baby hand, palm up; wrist at the origin, fingers towards -y, thumb at -x
function babyHand(x, y, dir, m) {
  const a = Math.atan2(dir[0], -dir[1]), T = p => m(p.map(([u, v, r]) => { const q = [x + u * Math.cos(a) - v * Math.sin(a), y + u * Math.sin(a) + v * Math.cos(a)]; return r === undefined ? q : [...q, r]; }));
  const palm = [[-24, 6], [-34, -22], [-38, -54], [-33, -80], [-2, -90], [30, -80], [38, -56], [34, -24], [24, 6], [0, 10]];
  const fingers = [[[-25, -74, 13], [-31, -100, 11.5], [-29, -120, 10.8], [-24, -132, 9.5]], [[-6, -80, 13.5], [-8, -112, 12], [-5, -134, 11.2], [0, -146, 10]], [[13, -78, 13], [15, -108, 11.5], [18, -128, 10.8], [20, -139, 9.5]], [[29, -68, 11.5], [36, -90, 10], [38, -106, 9.4], [37, -115, 8.4]]];
  const thumb = [[-16, -20, 19], [-36, -44, 16], [-50, -66, 12.8], [-52, -84, 12], [-46, -96, 10]];
  const all = [...fingers, thumb];
  let o = ell(...T([[0, -38]])[0], 17, 17, '#c98d80', .22, 7) + ell(...T([[8, -70]])[0], 24, 8, '#fff0e6', .3, 6, a * 57.3 * (m === mir ? -1 : 1));
  o += soft(openPath(T([[-30, -62], [-12, -52], [6, -56], [30, -66]])), BINK, .4, 1.1, 1.8) + soft(openPath(T([[-22, -66], [-10, -40], [-10, -16]])), BINK, .4, 1.3, 2);
  for (const g of fingers) for (const i of [1, 2]) { const [u, v, r] = g[i]; o += soft(openPath(T([[u - r * .8, v + 3], [u, v + 5], [u + r * .8, v + 3]])), BINK, .38, .9, 1.5); }
  for (const g of fingers) o += ell(...T([g[3]])[0].slice(0, 2), 6.5, 6.5, '#dba99c', .5, 3);
  const sil = [closedPath(T(palm)), ...all.map(g => tube(T(g)))];
  return shadowOf(sil, [[8, 11, 9, .4], [2, 3, 3, .45]]) + relief({ heights: hBlob(T(palm), T([[0, -40]])[0], 0, .8, { p: 2.6 }) + all.map(g => hTube(T(g), 0, .6)).join('') + hTube(T([[-18, -12, 21], [-28, -36, 18]]), 0, .8), sil, stops: BABY, scale: 24, b1: 2.6, b2: 1.4, over: o, box: BOX, outline: { c: BINK, w: 1, o: .65 } });
}
function baby(under) {
  let s = '';
  const leg = [[70, 846, 72], [138, 915, 69], [192, 985, 55]];
  for (const m of [id, mir]) s += relief({ heights: hTube(m(leg), 0, .95, { n: 16 }), sil: [tube(m(leg))], stops: BABY, scale: 46, b1: 6, b2: 3, box: BOX, shadow: [{ dx: 10, dy: 14, b: 14, o: .36 }], outline: { c: BINK, w: 1.1, o: .7 } });
  // ---- trunk and arms, one form; both arms have fallen open on the surface
  const prof = [[330, 66], [380, 70], [402, 84], [420, 110], [440, 138], [466, 154], [500, 158], [540, 155], [580, 153], [630, 154], [680, 158], [730, 159], [780, 156], [830, 140], [875, 108], [905, 60]];
  const torsoPts = k => [...prof.map(([y, w]) => [w * k, y]), ...prof.slice().reverse().map(([y, w]) => [-w * k, y])];
  let th = '', ov = ''; for (const [k, z] of K.levels(26, 2.4)) th += `<path d="${closedPath(torsoPts(k))}" fill="${K.grey(z)}"/>`;
  const sil = [closedPath(torsoPts(1))];
  const armR = [[104, 474, 52], [160, 479, 49], [214, 490, 43], [272, 506, 39], [332, 522, 37], [384, 536, 35], [428, 551, 30], [456, 562, 26]];
  const armL = [[104, 474, 52], [160, 480, 49], [214, 494, 43], [270, 516, 39], [326, 544, 37], [370, 578, 35.5], [408, 616, 30.5], [430, 640, 26]];
  const hands = babyHand(458, 563, [.92, .39], id) + babyHand(433, 643, [.70, .71], mir);
  for (const [m, arm] of [[id, armR], [mir, armL]]) {
    th += hTube(m(arm), 0, .62, { n: 16 }); sil.push(tube(m(arm)));
    ov += soft(openPath(m([[16, 440], [62, 432], [122, 446]])), '#a5695a', .30, 5, 9) + soft(openPath(m([[18, 430], [64, 422], [118, 434]])), '#fff1e8', .45, 4, 7);
    ov += ell(m([[78]])[0][0], 494, 54, 36, '#fff0e6', .24, 18);
    ov += soft(openPath(m([[8, 596], [34, 612], [76, 646], [130, 690]])), '#a86f60', .34, 7, 10); // lower rim of the ribcage
    ov += soft(openPath(m([[30, 594], [72, 626], [124, 666]])), '#fff0e6', .28, 7, 9);
    const nx = m([[84]])[0][0];
    ov += ell(nx, NIP, 13, 11, '#b97468', .5, 2) + ell(nx + 1, NIP + 1, 5, 4.6, '#9a5549', .7, 1) + ell(nx - 1.5, NIP - 1.5, 2, 1.6, '#f6dccf', .7, .6);
    ov += soft(openPath(m([[150, 556], [162, 536], [184, 526]])), BINK, .45, 2.4, 4);
  }
  ov += soft(openPath([[-318, 512], [-332, 526], [-352, 530]]), BINK, .35, 1.6, 2.4) + soft(openPath([[330, 494], [340, 508], [356, 516]]), BINK, .35, 1.6, 2.4);
  ov += soft(openPath([[0, 452], [0, 500], [0, 590]]), '#a86f60', .2, 6, 9) + ell(0, 442, 13, 8, '#9a5f50', .3, 5) + ell(-8, 692, 90, 40, '#fff0e6', .28, 22);
  // the chest gives a little under the thumb pads
  ov += ell(0, PAD + 2, 74, 46, '#8e5042', .24, 10) + soft(openPath([[-58, PAD - 4], [-44, PAD - 28], [0, PAD - 37], [44, PAD - 28], [58, PAD - 4]]), '#7a3f33', .28, 4.5, 8);
  ov += soft(openPath([[-74, PAD - 12], [-52, PAD - 44], [0, PAD - 56], [52, PAD - 44], [76, PAD - 8]]), '#fff4ec', .3, 5, 8);
  ov += ell(0, 706, 11, 8.5, '#98594b', .55, 2.5) + soft(openPath([[-9, 702], [0, 698], [9, 702]]), '#71392c', .6, 1, 2.4) + ell(0, 711, 6, 3, '#fbe0d3', .6, 1.5);
  ov += ell(0, 392, 92, 24, '#85493b', .5, 10);
  s += shadowOf(sil, [[12, 16, 16, .42], [3, 4, 5, .45]]) + under;
  s += relief({ heights: th, sil, stops: BABY, scale: 58, b1: 7, b2: 5, over: ov, box: BOX, outline: { c: BINK, w: 1.1, o: .7 } }) + hands;
  // ---- nappy
  const nap = [[-160, 752], [-100, 745], [0, 741], [100, 745], [160, 752], [165, 790], [159, 824], [128, 848], [98, 878], [74, 914], [40, 936], [0, 941], [-40, 936], [-74, 914], [-98, 878], [-128, 848], [-159, 824], [-165, 790]];
  let no = soft(openPath([[-160, 769], [-60, 759], [60, 759], [160, 769]]), '#8b98a4', .5, 2, 3);
  for (const m of [id, mir]) no += soft(openPath(m([[158, 836], [122, 860], [94, 890]])), '#8492a0', .5, 3, 5) + soft(openPath(m([[62, 790], [50, 840], [20, 884]])), '#8b98a4', .3, 6, 8) + `<path d="${closedPath(m([[104, 764], [156, 767], [158, 797], [104, 792]]))}" fill="#dfe7ec" stroke="#94a1ac" stroke-width="1.4"/>`;
  s += relief({ heights: hBlob(nap, [0, 815], 0, 1, { n: 22, p: 2.6 }), sil: [closedPath(nap)], stops: DIAPER, scale: 56, b1: 7, b2: 5, over: no, box: BOX, shadow: [{ dx: 3, dy: 4, b: 5, o: .4 }], outline: { c: '#66727d', w: 1.1, o: .7 } });
  // ---- head
  for (const m of [id, mir]) {
    const ear = m([[122, 218], [140, 204], [155, 209], [159, 231], [152, 256], [139, 274], [122, 272]]);
    s += relief({ heights: hBlob(ear, [m([[136]])[0][0], 240], 0, 1, { n: 10 }), sil: [closedPath(ear)], stops: BABY, scale: 15, b1: 3, b2: 1.6, box: BOX,
      over: soft(openPath(m([[134, 266], [147, 249], [151, 226], [143, 215], [132, 222]])), BINK, .5, 1.8, 4), outline: { c: BINK, w: 1, o: .6 }, shadow: [{ dx: 5, dy: 7, b: 5, o: .4 }] });
  }
  const head = sym([[0, 70], [54, 76], [101, 100], [129, 142], [138, 190], [134, 232], [130, 262], [127, 290], [113, 322], [85, 351], [46, 373], [0, 380]]);
  s += relief({ heights: hBlob(head, [0, 226], 0, 1, { n: 30, p: 2.5 }), sil: [closedPath(head)], stops: BABY, scale: 54, b1: 10, b2: 7, over: face(), box: BOX, shadow: [{ dx: 12, dy: 16, b: 15, o: .42 }, { dx: 3, dy: 5, b: 5, o: .4 }], outline: { c: BINK, w: 1.1, o: .7 } });
  return s;
}
function face() {
  let o = soft(closedPath([[-150, 210], [-140, 110], [-70, 50], [0, 40], [70, 50], [140, 110], [150, 210], [134, 190], [122, 150], [92, 118], [48, 104], [6, 108], [-40, 102], [-90, 118], [-122, 150], [-134, 190]]), '#6b4430', .5, 10);
  const rnd = n => { const q = Math.sin(n * 127.1 + 3.7) * 43758.5453; return q - Math.floor(q); };
  for (let i = 0; i < 150; i++) { const u = rnd(i), v = rnd(i + 500), sg = i % 2 ? 1 : -1, r = 1.0 - v * .23, a0 = u * 1.3 - .1, c = .012 * (rnd(i + 900) - .5), P = t => [sg * Math.sin(a0 + t) * 139 * (r + c * t * 10), 206 - Math.cos(a0 + t) * 137 * (r + c * t * 10)];
    o += soft(openPath([P(0), P(.12), P(.24), P(.34)]), '#4f2b1a', (.13 - .08 * v).toFixed(2), .5, 1.5); }
  for (const m of [id, mir]) {
    const X = v => m([[v]])[0][0];
    o += ell(X(52), 242, 36, 22, '#8f6e66', .26, 10) + ell(X(52), 244, 24, 11, '#f0d6ca', .42, 5);
    // lids closed but slack: flatter line, no lashes
    o += soft(openPath(m([[30, 259], [42, 265], [56, 267], [72, 262]])), '#86666a', .32, 3.4, 6);
    o += soft(openPath(m([[28, 253], [40, 257.5], [53, 258.5], [66, 256.5], [78, 252]])), '#6b3b30', .7, 1.2, 3.6) + soft(openPath(m([[34, 256], [44, 258.5], [54, 259], [66, 257], [75, 253.5]])), '#40201a', .75, .5, 2);
    o += soft(openPath(m([[30, 236], [52, 230], [76, 238]])), '#93594b', .42, 1.4, 2.2) + soft(openPath(m([[30, 212], [54, 207], [80, 214]])), '#74492f', .38, 3, 6.5);
    o += ell(X(78), 302, 30, 24, '#c9a097', .22, 13) + ell(X(9.5), 296, 4.4, 3, '#5f2f27', .75, 1.1) + soft(openPath(m([[18, 282], [22, 290], [17, 298]])), '#93594b', .5, 1.4, 2.4);
    o += soft(openPath(m([[24, 306], [36, 318], [40, 332]])), '#93594b', .16, 4, 5);
  }
  o += ell(-3, 266, 9, 28, '#fbe9df', .42, 6) + ell(-1, 286, 16, 11, '#fbe9df', .38, 5) + ell(-3, 282, 6, 5, '#ffffff', .4, 3) + ell(0, 301, 16, 4, '#93594b', .36, 2.6);
  // slack, parted, greyish-blue lips
  o += ell(0, 334, 44, 26, '#7f8a9c', .13, 10);
  o += `<path d="${closedPath([[-26, 334], [-16, 326.5], [-6, 322], [0, 323.5], [6, 322], [16, 326.5], [26, 334], [14, 331.5], [0, 330.5], [-14, 331.5]])}" fill="#a88d90" opacity=".92" filter="url(#${blur(.8)})"/>`;
  o += `<path d="${closedPath([[-24, 335.5], [-12, 339.5], [0, 341], [12, 339.5], [24, 335.5], [15, 346.5], [0, 350], [-15, 346.5]])}" fill="#b39a9c" opacity=".92" filter="url(#${blur(.8)})"/>`;
  o += `<path d="${closedPath([[-24, 334.5], [-13, 331], [0, 330], [13, 331], [24, 334.5], [12, 339.5], [0, 341], [-12, 339.5]])}" fill="#54303a" opacity=".9" filter="url(#${blur(.8)})"/>`;
  o += ell(0, 339, 10, 1.8, '#8a5a62', .5, 1.2) + ell(-2, 345.5, 7, 1.7, '#d9cfcf', .4, 1.5) + ell(0, 361, 20, 4, '#93594b', .26, 4) + ell(-24, 158, 62, 40, '#fff4ec', .26, 20);
  return o;
}
// ---------- adult hand round the chest (picture right; mirrored for the other side)
function wrapHand(m) {
  const A = m;
  // the palm faces the flank, so from above we look at the thumb side of the hand: the index finger wraps the ribs next to
  // the armpit; middle, ring and little finger lie one below the other towards the feet, each partly hidden by the one before
  const index = [[189, 648, 30], [193, 604, 27.5], [184, 574, 25.5], [161, 554, 23.5], [130, 547, 22]];
  const lower = [ // knuckle -> bend -> under the hand
    [[217, 676, 28], [225, 642, 26.5], [217, 613, 25], [195, 596, 23.5], [180, 592, 22]],
    [[235, 716, 27], [244, 684, 25.5], [237, 657, 24], [215, 640, 22.5], [198, 636, 21]],
    [[240, 754, 25], [251, 726, 23], [246, 702, 21.5], [226, 687, 20], [208, 684, 19]]];
  const metas = [[[204, 806, 44], [198, 730, 41], [190, 668, 33], [189, 640, 29]], [[206, 806, 42], [211, 740, 36], [217, 676, 28]], [[209, 812, 42], [225, 764, 33], [235, 716, 27]], [[212, 822, 40], [228, 787, 32], [240, 754, 25]]];
  const palm = [[148, 556], [186, 552], [204, 590], [204, 660], [164, 652], [149, 622]]; // skin seen in the hollow between finger and flank
  // contact shade where the fingers slide under the ribs and the arm
  const ao = soft(openPath(A([[150, 510], [151, 550], [151, 590]])), '#1c0b05', .75, 7, 18) + soft(openPath(A([[150, 516], [190, 524], [250, 538], [300, 556]])), '#1c0b05', .6, 7, 14);
  const knuckle = ([x, y]) => ell(...A([[x - (m === mir ? -5 : 5), y - 4]])[0], 14, 17, '#eab98f', .42, 6);
  const crease = ([x, y, r], t) => soft(openPath(A([[x - r * .5, y - r * .15], [x + r * .1, y + 1], [x + r * .72, y - r * .05]])), INK, .28 * t, 1.1, 1.8);
  const fore = [[238, 1080, 68], [227, 970, 59], [217, 890, 50.5], [211, 840, 47], [210, 802, 47], [212, 774, 45]];
  const thumb = [[212, 930, 48], [200, 836, 45], [168, 758, 43], [120, 704, 36], [76, 662, 29], [45, 627, 24.8], [28, 595, 23], [23.5, 571, 23.2], [23, 552, 22.2], [23, 538, 20]];
  const web = [[50, 640], [84, 666], [112, 676], [136, 670], [149.5, 660], [160, 636], [185, 632], [196, 720], [180, 790], [130, 760], [70, 690]];
  // a finger hides the next one: its outline is blacked out in the height map before it is drawn
  const over1 = (p, h1) => `<path d="${tube(A(p))}" fill="#000"/>` + hTube(A(p), .04, h1);
  const h = `<path d="${closedPath(A(palm))}" fill="${K.grey(.12)}"/>` + over1(lower[2], .5) + over1(lower[1], .55) + over1(lower[0], .6) + over1(index, .66) +
    hTube(A(fore), 0, .82) + metas.map((q, i) => hTube(A(q), 0, [.8, .74, .68, .62][i])).join('') + hBlob(A(web), A([[150, 710]])[0], 0, .5, { p: 3 }) + hTube(A(thumb), 0, .8);
  let o = ao;
  // edge of each finger over the next one, strongest at the notch and fading into the back of the hand
  [[[214.5, 578], [219, 590], [221.5, 606], [221, 626], [218, 646], [213, 664]], [[250.5, 633], [252, 644], [251, 658], [248, 672], [244, 686], [239, 700]], [[270, 693], [268, 704], [264.5, 716], [261, 728], [257, 740], [252, 752]]].forEach((l, i) => {
    const g = 'gr' + i; if (m === id) for (const [n, c] of [['', INK], ['s', '#1c0b05']]) defs.push(`<linearGradient id="${g}${n}" gradientUnits="userSpaceOnUse" x1="0" y1="${l[0][1]}" x2="0" y2="${l[5][1]}"><stop offset="0" stop-color="${c}"/><stop offset=".45" stop-color="${c}" stop-opacity=".8"/><stop offset="1" stop-color="${c}" stop-opacity="0"/></linearGradient>`);
    o += soft(openPath(A(l.map(([x, y]) => [x + 5, y + 2]))), `url(#${g}s)`, .5, 3.5, 8) + soft(openPath(A(l)), `url(#${g})`, .9, .8, 2.4);
  });
  // knuckles and the small folds over them
  for (const [x, y, k] of [[191, 628, 1], [227, 658, .9], [247, 696, .8], [252, 738, .7]]) o += ell(...A([[x - 2, y]])[0], 11, 14, '#eab98f', .4 * k, 5);
  o += crease([190, 628, 27], .8) + crease([192, 620, 26], .65) + crease([229, 660, 21], .6) + crease([231, 653, 20], .5) + crease([249, 699, 17], .5) + crease([250, 693, 16], .4);
  for (const [y, x, w, op] of [[580, 25, 13, .5], [586, 26, 16, .62], [592, 28, 14, .45]]) o += soft(openPath(A([[x - w, y + 1], [x, y + 4], [x + w, y - 1]])), INK, op, .8, 1.9);
  for (const [y, x, w, op] of [[640, 52, 15, .28], [648, 57, 17, .25]]) o += soft(openPath(A([[x - w, y + 8], [x, y + 2], [x + w * .8, y - 9]])), INK, op, 1.4, 2.2);
  const nail = [[9.5, 556], [9.2, 538], [13, 528], [23, 524], [33, 528], [36.8, 538], [36.5, 556], [31, 563], [23, 565], [15, 563]], nx = m([[23]])[0][0];
  o += soft(closedPath(A(nail)), INK, .5, 1.6, 2.6) + `<path d="${closedPath(A(nail))}" fill="#dda68c"/>` + soft(closedPath(A([[13, 536], [16, 529], [23, 526.5], [30, 529], [33, 536], [23, 533]])), '#fbe8dc', .85, .8);
  o += soft(openPath([[nx - 6, 541], [nx - 6.5, 555]]), '#fff', .45, 1.6, 4) + ell(nx, 560, 7.5, 3.2, '#f1ccbb', .7, 1);
  const spec = { heights: h, sil: [...[fore, ...metas, thumb, index, ...lower].map(p => tube(A(p))), closedPath(A(web)), closedPath(A(palm))], stops: HAND, scale: 52, b1: 5, b2: 2.4, over: o, spec: .1, box: BOX, outline: { c: INK, w: 1.2, o: .85 } };
  const under = relief({ ...spec, shadow: [{ dx: 11, dy: 15, b: 13, o: .4 }, { dx: 3, dy: 4, b: 4, o: .5 }] });
  // drawn again over the trunk, but only the thumb and what lies below the web: the index finger stays under the flank
  const cid = 'w' + (m === mir ? 'l' : 'r');
  defs.push(`<mask id="${cid}" maskUnits="userSpaceOnUse" x="-640" y="40" width="1280" height="900"><path fill="#fff" d="M${A([[-640, 400], [88, 400], [88, 590], [130, 590], [130, 639], [154, 639], [154, 612], [640, 612], [640, 1100], [-640, 1100]]).map(p => p.map(f).join(' ')).join('L')}Z"/></mask><clipPath id="t${cid}"><path d="M-153 400h306v214h400v416h-1106v-416h400Z"/></clipPath>`);
  const cast = [tube(A(thumb)), closedPath(A(web))].map(d => `<path d="${d}"/>`).join('');
  const top = `<g clip-path="url(#t${cid})"><g fill="#3a1a10" opacity=".42" transform="translate(8 12)" filter="url(#${blur(10)})">${cast}</g><g fill="#3a1a10" opacity=".5" transform="translate(2 3)" filter="url(#${blur(3.5)})">${cast}</g></g><g mask="url(#${cid})">${relief(spec)}</g>`;
  return { under, top };
}
// only the two thumb pads: a low, wide ring between the nipple line and the end of the breastbone
const cue = `<ellipse cx="0" cy="534.8" rx="51" ry="24.6" fill="none" stroke="#fff" stroke-width="9" opacity=".5" filter="url(#${blur(2.5)})"/><ellipse cx="0" cy="534.8" rx="51" ry="24.6" fill="none" stroke="#dc1f1a" stroke-width="6.2"/>`;
const r = wrapHand(id), l = wrapHand(mir);
defs.push(`<radialGradient id="bg" cx=".47" cy=".45" r=".75"><stop offset="0" stop-color="#c3c9cc"/><stop offset=".6" stop-color="#a3abb0"/><stop offset="1" stop-color="#7c868c"/></radialGradient>`);
defs.push(`<filter id="grain" filterUnits="userSpaceOnUse" x="0" y="0" width="${W}" height="${H}" color-interpolation-filters="sRGB"><feTurbulence type="fractalNoise" baseFrequency=".55" numOctaves="2" seed="4"/><feColorMatrix values="1.6 0 0 0 -.3 1.6 0 0 0 -.3 1.6 0 0 0 -.3 0 0 0 0 1"/></filter>`);
const body = `<rect width="${W}" height="${H}" fill="url(#bg)"/><g transform="translate(${TX} ${f(TY)}) scale(${S})">${baby(l.under + r.under)}${r.top}${l.top}${cue}</g><rect width="${W}" height="${H}" filter="url(#grain)" opacity=".07" style="mix-blend-mode:soft-light"/>`;
fs.writeFileSync(__dirname + '/rcp.svg', `<svg xmlns="http://www.w3.org/2000/svg" width="${W}" height="${H}" viewBox="0 0 ${W} ${H}"><defs>${defs.join('')}</defs>${body}</svg>`);
