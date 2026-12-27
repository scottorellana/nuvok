#define ENV(k, d) ((float)(getenv(k) ? atof(getenv(k)) : (d)))
static void (*lightFix)(void) = 0; static V (*sky)(V rd, float u, float w) = 0;
static float inpoly(float x, float y, const float *q, int n) { float d = 1e9; int in = 0; for (int i = 0, j = n - 1; i < n; j = i++) { d = fminf(d, seg(x, y, q[2 * j], q[2 * j + 1], q[2 * i], q[2 * i + 1])); if ((q[2 * i + 1] > y) != (q[2 * j + 1] > y) && x < (q[2 * j] - q[2 * i]) * (y - q[2 * i + 1]) / (q[2 * j + 1] - q[2 * i + 1]) + q[2 * i]) in = !in; } return in ? -d : d; }
// short hair, outline in profile: (out of the face, up)
static const float HL[] = {4, 13.6f, -1.6f, 13.2f, -3.6f, 12.2f, -5.0f, 10.6f, -5.6f, 9.0f, -7.6f, 8.2f, -8.3f, 6.4f, -8.4f, 3.6f, -9.3f, 3.5f, -9.7f, 6.4f, -10.6f, 7.3f, -11.8f, 6.9f, -12.6f, 5.4f, -13.1f, 4.4f, -13.9f, 3.7f, -15.0f, 3.3f, -16.5f, 3.2f, -30, 3.2f, -30, 40, 4, 40};
static float hairline(V p) { V q = mul(sub(p, AO), 1 / AS); return inpoly(dot(q, AN), dot(q, AU), HL, 20); }
static V facePaint(V c, V p, V nn) { V q = mul(sub(p, AO), 1 / AS); float u = dot(q, AU), n = dot(q, AN), ax = fabsf(q.x); 
  float h = hairline(p); c = tint(c, 0x1d120d, .62f * (1 - sstep(-.1f, .75f, h)) * (ax > 2 || u > 9) * sstep(-2.f, 1.5f, u) * (1 - sstep(13.f, 15.5f, -n))); // hair fades into the skin
  if (n > -5.2f && ax > 1.0f) { // lowered eyelid, lashes, brow
    // open eye, looking down towards the baby's chest
    float dn = (n + 2.85f) / 1.12f, arch = fmaxf(0, 1 - dn * dn), top = 5.5f + .66f * arch, bot = 5.5f - .30f * arch, w = 1 - sstep(.96f, 1.04f, fabsf(dn));
    c = tint(c, 0x4b2614, .28f * (1 - sstep(.6f, 1.5f, hypotf((n + 2.85f) / 1.5f, (u - 5.9f) / 1.0f))));
    float in = w * sstep(bot - .03f, bot + .05f, u) * (1 - sstep(top - .05f, top + .03f, u)); c = mix3(c, hex(0xdccdbf), in);
    float iu = u - 5.42f, id = hypotf((n + 3.12f) / .42f, iu / .47f); c = tint(c, 0x2a140b, in * (1 - sstep(.88f, 1.04f, id))); c = tint(c, 0x080403, in * (1 - sstep(.38f, .5f, id))); c = tint(c, 0xffffff, in * .9f * (1 - sstep(.07f, .13f, hypotf(n + 3.0f, u - 5.64f))));
    c = tint(c, 0x120806, .95f * w * line(fabsf(u - top), .07f, .08f)); c = tint(c, 0x3a1c10, .6f * w * line(fabsf(u - bot), .02f, .07f)); c = tint(c, 0x3a1c10, .5f * w * gl(u - top - .5f, .1f));
    float br = u - (8.1f + .2f * (n + 2.75f) - .10f * (n + 2.6f) * (n + 2.6f)); c = tint(c, 0x1d110c, .8f * (1 - sstep(1.3f, 2.0f, fabsf(n + 2.75f))) * line(fabsf(br), .18f, .22f)); }
  return c; }
static V hairPaint(V c, V p, V n) { V q = mul(sub(p, AO), 1 / AS); float u = dot(q, AU), m = dot(q, AN); float a = hash(floorf(u * 5.f + 2 * sinf(m * 2.1f)) + 57 * floorf(m * 3.3f + 2 * sinf(u * 1.7f)) + 131 * floorf(q.x * 4)); c = mul(c, .93f + .14f * a); return c; }
static V nappyPaint(V c, V p, V n) { float ax = fabsf(p.x); c = tint(c, 0x8b98a4, .45f * line(fabsf(p.y + 12.6f), .03f, .12f)); if (p.z > 5) { float e = fmaxf(fabsf(ax - 6.3f) / 1.5f, fabsf(p.y + 13.7f) / .85f); c = tint(c, 0xdfe7ec, .7f * (1 - sstep(.95f, 1.0f, e))); c = tint(c, 0x94a1ac, .8f * line(fabsf(e - 1), .02f, .05f)); } return c; }
static int gNappy = -1, gHair = -1;
static float trim(V p, float d, int g) { if (g == gHair) return d > 1 ? d : fmaxf(d, hairline(p) * AS * .9f); if (g != gNappy) return d; // waistband and leg openings
  d = fmaxf(d, p.y + 11.7f); return d; }
static void nappy(void) { Group *g = group(NAPPY); gNappy = NG - 1; SX { cone(g, v(s * 2.6f, -11, 5.0f), v(s * 2.6f, -17.6f, 4.75f), 5.85f, 4.95f, 1.6f); } cone(g, v(0, -16.5f, 4.8f), v(0, -20.2f, 4.0f), 4.3f, 2.9f, 1.8f); extra = trim; }
static void look(V at, float az, float el, float dist, float foc, float cx, float cy) { float a = az * M_PI / 180, e = el * M_PI / 180; V d = v(sinf(a) * cosf(e), -cosf(a) * cosf(e), sinf(e)); CAM = add(at, mul(d, dist)); CF = mul(d, -1); FOC = foc; CX = cx; CY = cy; }
static void scene(int s) {
  Group *b = group(SKIN); babyTrunk(b); babyHead(b);
  if (s == 0) { babyArm(b, 1, v(14, -1.8, 2.2), v(21.5, -4.6, 1.6), v(.92, -.4, 0), v(0, 0, 1)); babyArm(b, -1, v(-13.5, -3, 2.2), v(-19, -8.5, 1.6), v(-.7, -.7, 0), v(0, 0, 1)); babyLeg(b, 1, v(10, -24, 5), v(6.6, -32, 3)); babyLeg(b, -1, v(-10, -24, 5), v(-6.6, -32, 3)); nappy(); look(v(0, 0, 5), 0, 89.5, 160, 160 * 11, 256, 512); }
  if (s == 1) { // from the feet: the baby's right sole is turned towards the middle, two fingertips of an adult tap it
    babyArm(b, 1, v(12.6, -4.2, 2.2), v(15.0, -11.6, 1.6), v(.15, -.98, 0), v(0, 0, 1)); babyArm(b, -1, v(-12.6, -4.0, 2.2), v(-15.4, -11.0, 1.6), v(-.35, -.93, 0), v(0, 0, 1));
    V n = norm(v(ENV("NX", 1.05), -.72, .34)), t = norm(sub(v(-.05, 0, 1), mul(n, dot(v(-.05, 0, 1), n)))); V hl = v(ENV("FX", -3.6), -33.6f, .6f), al = add(hl, add(mul(n, -2.4f), mul(t, 3.3f))), kl = v(-11.0, -23.6, 6.0);
    babyLeg(b, -1, kl, al); babyFoot(b, hl, t, n, -1, al); babyLeg(b, 1, v(10.6, -24.0, 6.0), v(15.6, -30.4, 3.6)); babyFoot(b, v(17.0, -32.6, .5), v(.3, .2, .93), v(.35, -.9, .2), 1, v(15.6, -30.4, 3.6)); nappy();
    const float HS1 = ENV("HS", .8f); Foot *f = &FT[0]; TGT = add(f->heel, add(mul(f->t, ENV("TW", 4.0)), mul(f->m, ENV("TM", .2))));
    Group *h = group(HAND); V D = norm(add(add(mul(n, -ENV("DN", .9)), mul(t, ENV("DT", .1))), v(-ENV("DX", .5), 0, 0))), N = v(ENV("NNX", .1), ENV("NNY", -.8), .9); N = norm(sub(N, mul(D, dot(N, D)))); V R = cross(D, N); Frame fr = {v(0, 0, 0), D, N, R}; // left hand
    Pose P = {{{ENV("M0", 6), 15, 8}, {ENV("M1", 12), 25, 12}, {70, 98, 60}, {72, 98, 55}}, {-.045, .03, 0, 0}, {3.4, 4.4, -1.8}, {2.9, 6.9, -3.0}, {1.9, 8.8, -3.9}};
    finger(h, fr, 0, P.f[0][0], P.f[0][1], P.f[0][2], P.sp[0], 0); V a = tipC; finger(h, fr, 1, P.f[1][0], P.f[1][1], P.f[1][2], P.sp[1], 0); V c = tipC; fr.W = sub(add(TGT, mul(n, ENV("GAP", .5) + .7f)), mul(mix3(a, c, .5f), HS1));
    hand(h, fr, &P); handScale(h, 0, 0, 0, fr.W, HS1); V e = norm(v(ENV("EX", .82), -.52, ENV("EZ", .26))); { int n0 = h->n; forearm(h, fr, e, 24 / HS1); handScale(h, n0, NT, NJ, fr.W, HS1); } Group *sl = group(CLOTH); cone(sl, add(fr.W, mul(e, 11)), add(fr.W, mul(e, 34)), 3.3f, 4.8f, 0);
    look(v(ENV("TX", -1.4), ENV("TY", -18.5), 4), ENV("AZ", 0), ENV("EL", 40), 62, 62 * ENV("Z", 23), 256, ENV("CYY", 552));
  }
  if (s == 2) { // three-quarter view from the baby's right foot; left hand of a rescuer kneeling at the baby's left
    babyArm(b, 1, v(12.4, -4.4, 2.2), v(14.0, -11, 1.6), v(.1, -1, 0), v(0, 0, 1)); babyArm(b, -1, v(-13.0, -3.4, 2.2), v(-17.6, -9.4, 1.6), v(-.6, -.8, 0), v(0, 0, 1));
    babyLeg(b, 1, v(9.6, -24, 6), v(6, -32, 3)); babyLeg(b, -1, v(-9.6, -24, 6), v(-6, -32, 3)); nappy();
    TGT = v(ENV("HX", 0), ENV("HY", -.5), ENV("HZ", 9.32)); // lowest point of the heel
    ell(b, add(TGT, v(0, 0, 1.55f)), v(2.7, ENV("DWY", 2.1), 1.6), -1.0f); // the breastbone gives under it
    Group *h = group(HAND); const float yw = ENV("YAW", 70) * M_PI / 180, sl0 = ENV("SL", 47) * M_PI / 180, hs = ENV("HS", .69);
    V D = v(-cosf(sl0) * cosf(yw), cosf(sl0) * sinf(yw), sinf(sl0)), N = rot(norm(sub(v(0, 0, 1), mul(D, D.z))), D, ENV("TILT", 0) * M_PI / 180), R = cross(D, N); Frame fr = {v(0, 0, 0), D, N, R}; heelPad = ENV("PAD", 1.05);
    const float X = ENV("EXT", -18); Pose P = {{{X, 14, 8}, {X - 1, 16, 8}, {X, 16, 8}, {X + 3, 14, 8}}, {.07f, .02f, -.05f, -.13f}, {4.0, 4.4, -.4}, {4.9, 6.9, .9}, {5.0, 9.1, 2.4}};
    fr.W = add(sub(TGT, mul(add(mul(D, 1.0f), mul(N, -1.45f)), hs)), v(0, 0, heelPad * hs)); hand(h, fr, &P); handScale(h, 0, 0, 0, fr.W, hs);
    const float ln = ENV("LEAN", 23) * M_PI / 180; V e = v(sinf(ln) * cosf(yw), -sinf(ln) * sinf(yw), cosf(ln)); { int n0 = h->n; forearm(h, fr, e, 26 / hs); handScale(h, n0, NT, NJ, fr.W, hs); }
    Group *sl = group(CLOTH); cone(sl, add(fr.W, mul(e, 14)), add(fr.W, mul(e, 46)), 3.5f, 6.6f, 0);
    look(v(0, -1.6f, 10), ENV("AZ", -90), ENV("EL", 21), 95, 95 * ENV("Z", 18.6), ENV("CXX", 308), ENV("CYY", 585));
  }
  if (s == 3) { // from the baby's right side; the rescuer leans in from the feet, open mouth over nose and mouth
    ell(b, v(0, -1.0f, 6.6f), v(6.5, 6.4, ENV("RISE", 4.7)), 1.6f); // chest gently risen
    babyArm(b, 1, v(13.6, -2.2, 2.2), v(20, -6, 1.6), v(.85, -.5, 0), v(0, 0, 1)); babyArm(b, -1, v(-11.0, -6.4, 2.2), v(-12.6, -14.4, 1.6), v(-.2, -.98, 0), v(0, 0, 1)); nappy();
    float th = ENV("TH", 65) * M_PI / 180; AU = v(0, cosf(th), sinf(th)); AN = v(0, sinf(th), -cosf(th)); const float up = ENV("UP", 1.5); cone(b, v(0, 13.1f, 12.95f), v(0, 11.0f, 14.65f), .42f, .6f, .5f); AO = v(0, 11.4f, 14.0f + up); V low = v(0, 7.2f, 12.65f + up * .75f); AS = .88f;
    Group *f = group(FACE); adultHead(f, add(AO, mul(sub(low, AO), 1 / AS))); cone(f, AP(0, -2.0f, -11.5f), v(0, -9, 24), 5.0f, 5.8f, 2.0f);
    SX { V X = v(1, 0, 0); (void)X; V b0 = rot(AU, X, .16f), b1 = rot(AN, X, .16f), eo = AP(s * 6.6f, 3.4f, -10.6f); // ear: shell, rim, bowl, lobe, tragus
#define EP(u, w, o) add(eo, add(add(mul(b0, u), mul(b1, w)), v(s * (o), 0, 0)))
      ellr(f, EP(.5f, 0, .5f), v(.55, 2.7, 1.6), X, b0, b1, .3f); { V pr = {0, 0, 0}; for (int k = 0; k <= 16; k++) { float t = k / 16.f, w = (-35 + 270 * t) * M_PI / 180; V q = EP(.55f + 2.45f * sinf(w + .1f) * (1 - .06f * t), 1.38f * cosf(w) * (1 - .1f * t), .75f + .4f * sinf(t * M_PI)); if (k) cone(f, pr, q, .3f, .3f, 0); pr = q; } cone(f, pr, EP(-2.1f, .05f, .7f), .34f, .5f, .3f); }
      cone(f, EP(1.5f, -.3f, .85f), EP(-.6f, -.55f, .9f), .28f, .3f, .3f); ellr(f, EP(-.1f, .45f, 1.1f), v(.5, .9, .55), X, b0, b1, -.25f); cone(f, EP(-.3f, 1.25f, .75f), EP(.3f, 1.25f, .75f), .36f, .32f, .3f); }
    handScale(f, 0, NT, NJ, AO, AS);
    Group *lp = group(LIPS); for (int i = 0; i < 20; i++) { V q[2], c[2]; for (int k = 0; k < 2; k++) { float w = (i + k) * M_PI / 10, x = 2.65f * sinf(w), y = 9.3f + 1.98f * cosf(w); q[k] = v(x, y, 13.3f - .125f * x * x - .045f * (y - 10.8f) * (y - 10.8f) + 1.6f * gl(x, .9f) * sstep(9.9f, 11.1f, y)); c[k] = v(x * .95f, 9.3f + (y - 9.3f) * .98f, q[k].z + ENV("CZ", 2.0)); }
      cone(lp, q[0], q[1], .74f, .74f, 0); cone(f, c[0], c[1], ENV("CR", .88), ENV("CR", .88), 1.2f); } // open lips pressed round the nose and mouth, cheeks closing behind them
    Group *hr = group(HAIR); gHair = NG - 1; ellr(hr, AP(0, 9.7f, -8.95f), v(7.75, 8.7, 9.65), v(1, 0, 0), AU, AN, 0); ellr(hr, AP(0, 9.4, -4.7), v(6.45, 5.9, 4.8), v(1, 0, 0), AU, AN, 1.5f); SX { cone(hr, AP(s * 5.2f, 3.4f, -7.4f), AP(s * 5.6f, 7.4f, -8.4f), 2.05f, 2.1f, 1.f); cone(hr, AP(s * 3.0f, 3.6f, -13.0f), AP(s * 4.0f, 8, -12.4f), 2.9f, 3.4f, 1.6f); }
    handScale(hr, 0, NT, NJ, AO, AS);
    Group *sl = group(CLOTH); SX { cone(sl, v(s * 6.f, -11, 24), v(s * 15.f, -13, 22), 6.5f, 6.0f, 3); cone(sl, v(s * 8.f, -13, 24), v(s * 8.f, -45, 30), 8.5f, 11, 3); } cone(sl, v(20, 11, 17), v(29, 6, 18), 3.4f, 4.4f, 1); cone(sl, v(29, 6, 18), v(15, -13, 23), 4.4f, 5.5f, 2);
    // far hand: four fingertips rest side by side on the forehead, below the soft spot; its arm comes from behind the baby's head
    Group *h = group(HAND); const float hs = .72f; V D = norm(v(-.99, ENV("DYY", .08), -.05)), N = norm(sub(v(0, .06, .98), mul(D, dot(v(0, .06, .98), D)))), R = cross(N, D); Frame fr = {v(ENV("WX", 8.9), ENV("WY", 16.1), ENV("WZ", 15.7)), D, N, R};
    Pose P = {{{0, 18, 8}, {0, 22, 10}, {0, 22, 10}, {0, 18, 8}}, {.0f, .0f, .01f, .03f}, {2.2, 3.5, -1.2}, {1.2, 5.2, -1.7}, {.4, 6.2, -1.9}};
    for (int i = 0; i < 4; i++) { float lo = -20; for (; lo < 75; lo += .25f) { finger(h, fr, i, lo, P.f[i][1], P.f[i][2], P.sp[i], 0); if (gdist(b, add(fr.W, mul(sub(tipC, fr.W), hs))) < hs * .69f * RAD[i] - .03f) break; } P.f[i][0] = lo; V t = add(fr.W, mul(sub(tipC, fr.W), hs)); printf("brow finger %d bend %.1f tip %.1f %.1f %.1f\n", i, lo, t.x, t.y, t.z); }
    hand(h, fr, &P); handScale(h, 0, 0, 0, fr.W, hs); { int n0 = h->n; forearm(h, fr, norm(v(.86, -.42, .10)), 20 / hs); handScale(h, n0, NT, NJ, fr.W, hs); }
    look(v(0, ENV("TY", 8.6), 12), ENV("AZ", -96), ENV("EL", 14), 110, 110 * ENV("Z", 19.5), 264, ENV("CYY", 610));
  }
}
static void px(const char *n, V p) { V d = sub(p, CAM); float z = dot(d, CF); printf("%s at panel pixel %.0f, %.0f\n", n, CX + FOC * dot(d, CR) / z, CY - FOC * dot(d, CU) / z); }
static void toPx(V p, float *x, float *y);
static void measure(void) {
  if (SCENE == 1) { float x, y; for (int i = 1; i < 3; i++) { toPx(TP[i].tip, &x, &y); printf("fingertip %d at panel pixel %.0f, %.0f\n", i, x, y); } }
  if (SCENE == 2) { px("near nipple", v(-4.2f, 0, 9.3f)); px("nipple line, midline", v(0, 0, 9.6f)); px("end of breastbone, midline", v(0, -4.1f, 9.6f)); px("navel", v(0, -9.9f, 9.6f)); }
  if (SCENE == 2) { Group *h = 0, *b = &G[0]; for (int i = 0; i < NG; i++) if (G[i].mat == HAND) h = &G[i]; float y0 = 99, y1 = -99, x0 = 99, x1 = -99, sy = 0, sx = 0; int n = 0;
    for (float y = -14; y < 8; y += .1f) for (float x = -8; x < 8; x += .1f) for (float z = 13; z > 3; z -= .05f) { V p = v(x, y, z); if (gdist(b, p) < 0) { if (gdist(h, p) < .12f) { n++; sx += x; sy += y; y0 = fminf(y0, y); y1 = fmaxf(y1, y); x0 = fminf(x0, x); x1 = fmaxf(x1, x); } break; } }
    printf("heel contact: %d cells, centre x %.2f y %.2f, x %.1f..%.1f, y %.1f..%.1f (nipple line 0, end of breastbone -4.1, navel -9.9)\n", n, sx / n, sy / n, x0, x1, y0, y1);
    for (int i = 0; i < NT; i++) printf("tip %d gap to baby %.1f cm\n", i, gdist(b, TP[i].tip) - TP[i].rad); }
  if (SCENE == 1) { Group *b = &G[0]; for (int i = 0; i < NT; i++) printf("tip %d distance to baby %.2f\n", i, gdist(b, TP[i].tip) - TP[i].rad); }
}
// what the viewer sees: hand pixels that sit on baby pixels at the same depth, along the line from nipple (0 %) to navel (100 %)
static void toPx(V p, float *x, float *y) { V d = sub(p, CAM); float z = dot(d, CF); *x = CX + FOC * dot(d, CR) / z; *y = CY - FOC * dot(d, CU) / z; }
static void contact(const int *ids, const float *dep, int Wd, int Hd, float k) { if (SCENE != 2) return; int hg = -1; for (int i = 0; i < NG; i++) if (G[i].mat == HAND) hg = i; float ax, ay, bx, by, nx, ny; toPx(v(0, 0, 9.5f), &ax, &ay); toPx(v(0, -9.9f, 9.6f), &bx, &by); toPx(v(-4.2f, 0, 9.3f), &nx, &ny);
  float lo = 1e9, hi = -1e9, L = (bx - ax) * (bx - ax) + (by - ay) * (by - ay), xl = 1e9, xh = -1e9, slo = 1e9, shi = -1e9; for (int y = 2; y < Hd - 3; y++) for (int x = 2; x < Wd - 2; x++) { int i = y * Wd + x; if (ids[i] != hg) continue; for (int o = 0; o < 3; o++) { int j = i + (o == 0 ? Wd : o == 1 ? 1 : -1); if (ids[j] != 0) continue; float X = x / k, Y = y / k, t = ((X - ax) * (bx - ax) + (Y - ay) * (by - ay)) / L; float dd = fabsf(dep[j] - dep[i]); if (dd < .45f) { lo = fminf(lo, t); hi = fmaxf(hi, t); xl = fminf(xl, X); xh = fmaxf(xh, X); } if (o == 0) { slo = fminf(slo, t); shi = fmaxf(shi, t); } } }
  { int ym = 0; for (int y = (int)(500 * k); y < Hd - 3; y++) for (int x = 2; x < Wd - 2; x++) if (ids[y * Wd + x] == hg && ids[(y + 1) * Wd + x] == 0 && y > ym) ym = y; float a = 1e9, b = -1e9; for (int x = 2; x < Wd - 2; x++) { int last = -1; for (int y = (int)(500 * k); y <= ym; y++) if (ids[y * Wd + x] == hg) last = y; if (last > ym - 12 * k) { a = fminf(a, x / k); b = fmaxf(b, x / k); } } printf("by eye, bottom 12 px of the heel: %.0f%% .. %.0f%%\n", 100 * (a - ax) / (bx - ax), 100 * (b - ax) / (bx - ax)); }
  printf("seen contact %.0f%% .. %.0f%% (pixels x %.0f..%.0f); hand outline over skin %.0f%% .. %.0f%%; near nipple pixel %.0f,%.0f navel %.0f,%.0f, midline nipple %.0f,%.0f\n", lo * 100, hi * 100, xl, xh, slo * 100, shi * 100, nx, ny, bx, by, ax, ay); }
