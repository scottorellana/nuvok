// Baby and adult hands in centimetres. Baby on its back: x = its left, y = towards the head, z = up; y = 0 is the nipple line, z = 0 the table.
enum { SKIN, HAND, NAPPY, CLOTH, HAIR, FACE, LIPS };
#define SX for (int s = -1; s <= 1; s += 2)
static V HP(V p, float pitch) { return add(rot(sub(p, v(0, 6, 5)), v(1, 0, 0), pitch), v(0, 6, 5)); } // nod about the neck
static float headPitch = 0, heelPad = 0; static const float EYE = .6f; // eyes sit a little above the nose bridge
static void babyHead(Group *g) {
  V X = v(1, 0, 0), Y = rot(v(0, 1, 0), X, headPitch), Z = rot(v(0, 0, 1), X, headPitch);
#define H(a, b, c) HP(v(a, b, c), headPitch)
  ellr(g, H(0, 15.4, 7.1), v(6.7, 6.5, 7.05), X, Y, Z, 1.2f);            // skull
  ellr(g, H(0, 14.9, 9.0), v(5.6, 4.6, 4.85), X, Y, Z, 1.5f);            // forehead
  ellr(g, H(0, 11.0, 8.2), v(5.7, 4.6, 4.5), X, Y, Z, 1.8f);             // face
  SX cone(g, H(s * 2.95f, 10.2f, 10.0f), H(s * 3.1f, 10.0f, 8.4f), 2.45f, 2.5f, 1.6f); // cheeks
  ellr(g, H(0, 7.6, 10.5), v(1.8, 1.25, 1.45), X, Y, Z, 1.1f);           // chin
  ellr(g, H(0, 9.0, 11.6), v(2.2, 1.6, 1.25), X, Y, Z, 1.0f);            // round the mouth
  cone(g, H(0, 13.5, 12.75), H(0, 10.8, 13.45), .5f, .64f, .8f);       // nose
  SX cone(g, H(s * .55f, 10.6f, 13.0f), H(s * .6f, 10.6f, 12.8f), .42f, .42f, .45f);
  cone(g, H(-.75, 9.2, 12.78), H(.75, 9.2, 12.78), .3f, .3f, .35f);      // lips, slightly parted
  cone(g, H(-.65, 8.35, 12.55), H(.65, 8.35, 12.55), .32f, .32f, .35f);
  ellr(g, H(0, 8.78, 12.98), v(.95, .2, .35), X, Y, Z, -.25f);
  SX ellr(g, H(s * 2.65f, 12.7f + EYE, 11.85f), v(1.35, .85, .8), X, Y, Z, .6f);     // closed lids
  SX { V o = H(s * 6.6f, 12.4f, 6.6f); V ax = norm(v(s * .9f, -.05f, .45f)); V ay = norm(rot(v(0, .96f, -.25f), X, headPitch)); ax = norm(sub(ax, mul(ay, dot(ax, ay)))); V az = cross(ax, ay);
    ellr(g, o, v(.42, 1.75, 1.15), ax, ay, az, .35f); ellr(g, add(o, mul(ax, .62f)), v(.38, 1.05, .6), ax, ay, az, -.4f); }
}
static void babyTrunk(Group *g) {
  SX { cone(g, v(s * 2.6f, 1.5f, 5.0f), v(s * 2.5f, -6, 5.0f), 4.75f, 4.8f, 1.4f); cone(g, v(s * 2.5f, -6, 5.05f), v(s * 2.6f, -12, 5.05f), 4.95f, 4.95f, 1.6f);
    cone(g, v(s * 2.6f, -12, 4.95f), v(s * 2.6f, -17.5f, 4.6f), 4.9f, 4.4f, 1.6f); cone(g, v(s * 1.f, 2.6f, 5.3f), v(s * 5.8f, 1.9f, 5.0f), 3.4f, 3.1f, 1.6f); }
  cone(g, v(0, 2.5f, 5.9f), v(0, 8.5f, 6.6f), 3.0f, 3.1f, 1.8f);
}
typedef struct { V elbow, wrist, tip, palmUp; } Arm;
static void babyArm(Group *g, int s, V el, V wr, V dir, V up) { // limp, palm up, fingers half open
  cone(g, v(s * 6.6f, 1.4f, 5.0f), el, 2.75f, 1.95f, 1.6f); cone(g, el, wr, 1.95f, 1.35f, .5f);
  dir = norm(dir); up = norm(sub(up, mul(dir, dot(up, dir)))); V side = cross(dir, up); // thumb side
  if (s < 0) side = mul(side, -1);
  ellr(g, add(wr, mul(dir, 2.1f)), v(2.3, 1.9, .95), dir, side, up, .6f);
  for (int i = 0; i < 4; i++) { float o = 1.25f - .82f * i, l = (float[]){1, 1.12f, 1, .78f}[i]; V a = add(add(wr, mul(dir, 3.7f - .25f * abs(i - 1))), mul(side, o)); V b = add(add(a, mul(dir, 1.35f * l)), mul(up, .35f)); V c = add(add(b, mul(dir, .75f * l)), mul(up, .75f * l));
    cone(g, a, b, .58f, .52f, .18f); cone(g, b, c, .52f, .44f, .1f); }
  V t0 = add(add(wr, mul(dir, 1.1f)), mul(side, 1.2f)), t1 = add(add(t0, mul(dir, 1.3f)), mul(side, 1.0f)), t2 = add(add(t1, mul(dir, 1.1f)), mul(up, .35f)); cone(g, t0, t1, .9f, .66f, .4f); cone(g, t1, t2, .64f, .52f, .1f);
}
typedef struct { V heel, t, m, n; float s; } Foot; // heel, towards the toes, towards the big toe, out of the sole
static Foot FT[2]; static int NF = 0;
static void babyFoot(Group *g, V heel, V toes, V out, int s, V ankle) { V t = norm(toes), n = norm(sub(out, mul(t, dot(out, t)))), m = cross(t, n); if (dot(m, v(-s, 0, 0)) < 0) m = mul(m, -1);
  FT[NF++] = (Foot){heel, t, m, n, 1};
#define F(u, w, d) add(heel, add(add(mul(t, w), mul(m, u)), mul(n, d)))
  cone(g, F(0, 1.7f, -1.45f), ankle, 1.6f, 1.75f, 1.0f);
  cone(g, F(0, 1.6f, -1.5f), F(-.1f, 1.7f, -1.5f), 1.65f, 1.6f, .3f);
  cone(g, F(-.15f, 1.9f, -1.4f), F(-.95f, 6.6f, -1.05f), 1.5f, 1.05f, .8f);          // outer edge
  cone(g, F(0, 2.4f, -1.7f), F(.95f, 6.9f, -1.15f), 1.4f, 1.18f, .8f);               // inner edge
  cone(g, F(-.8f, 6.8f, -1.05f), F(.8f, 7.1f, -1.05f), 1.05f, 1.1f, .6f);            // ball
  cone(g, F(1.35f, 7.8f, -.95f), F(1.35f, 8.9f, -.85f), .78f, .8f, .22f);            // toes
  const float tu[4] = {.2f, -.62f, -1.35f, -1.98f}, tw[4] = {8.95f, 8.7f, 8.25f, 7.65f}, tr[4] = {.56f, .53f, .5f, .46f};
  for (int i = 0; i < 4; i++) cone(g, F(tu[i] * .9f, tw[i] - 1.1f, -.95f), F(tu[i], tw[i], -.78f), tr[i] * .9f, tr[i], .16f);
}
static void babyLeg(Group *g, int s, V knee, V ankle) { cone(g, v(s * 4.1f, -17.2f, 4.7f), knee, 4.0f, 2.85f, 1.2f); cone(g, knee, ankle, 2.8f, 1.8f, .7f); }

// ---------- adult hand by joint angles
typedef struct { V W, D, N, R; } Frame; // wrist, towards the fingers, back of the hand, thumb side
typedef struct { V tip, d, n, r; float rad; } Tip; static Tip TP[24]; static int NT = 0;
typedef struct { V c, d, n; float r; } Jt; static Jt JT[64]; static int NJ = 0;
static float FL[5][3] = {{4.3f, 2.5f, 1.75f}, {4.7f, 2.9f, 1.85f}, {4.3f, 2.7f, 1.85f}, {3.4f, 2.0f, 1.65f}};
static V LP(Frame f, float r, float d, float n) { return add(f.W, add(add(mul(f.R, r), mul(f.D, d)), mul(f.N, n))); }
static const float MR[4] = {2.55f, .65f, -1.2f, -2.95f}, MD[4] = {8.9f, 9.1f, 8.6f, 7.7f}, MN[4] = {.0f, .25f, .15f, -.15f}, RAD[4] = {.98f, 1.0f, .95f, .82f};
static V tipC; // centre of the last fingertip
static V finger(Group *g, Frame f, int i, float m, float p, float d, float spread, int build) { // flexion in degrees, towards the palm
  V a = LP(f, MR[i], MD[i], MN[i]); V D = rot(f.D, f.N, 0), R = f.R; float sg = dot(cross(f.D, f.N), f.R) > 0 ? 1 : -1; D = add(mul(f.D, cosf(spread)), mul(f.R, sinf(spread))); R = norm(sub(f.R, mul(D, dot(f.R, D)))); V N = f.N; (void)sg;
  float an[3] = {m, p, d}, r = RAD[i]; for (int k = 0; k < 3; k++) { float t = an[k] * (float)M_PI / 180; V D2 = add(mul(D, cosf(t)), mul(N, -sinf(t))); N = add(mul(N, cosf(t)), mul(D, sinf(t))); D = D2; V b = add(a, mul(D, FL[i][k])); float r2 = r * (k == 0 ? .92f : k == 1 ? .9f : .86f);
    if (build) { cone(g, a, b, r, r2, k ? .12f : .5f); if (k) JT[NJ++] = (Jt){a, D, N, r}; if (k == 2) TP[NT++] = (Tip){b, D, N, R, r2}; } a = b; r = r2; }
  tipC = a; return add(a, mul(N, -r)); } // pad of the fingertip
typedef struct { float f[4][3], sp[4]; V t1, t2, t3; } Pose; // finger angles, spread, thumb joints in hand coordinates (thumb side, distal, dorsal)
static void hand(Group *g, Frame f, const Pose *P) {
  for (int i = 0; i < 4; i++) { cone(g, LP(f, MR[i] * .55f, .8f, -.1f), LP(f, MR[i], MD[i], MN[i]), 1.35f, RAD[i] * 1.12f, .9f); cone(g, LP(f, MR[i] * .6f, 2.2f, -1.0f), LP(f, MR[i] * .95f, MD[i] - .5f, -.75f), 1.15f, .95f, .9f); }
  cone(g, LP(f, 1.7f, 1.5f, -1.1f), LP(f, 2.7f, 4.8f, -1.35f), 1.45f, 1.3f, .9f); // ball of the thumb
  cone(g, LP(f, -1.9f, 1.3f, -1.1f), LP(f, -2.7f, 5.2f, -.8f), 1.45f, 1.15f, .9f); // little finger side of the heel
  if (heelPad > 0) { cone(g, LP(f, -1.35f, 1.0f, -1.45f), LP(f, 1.35f, 1.0f, -1.45f), heelPad, heelPad, .9f); }
  V c0 = LP(f, 1.9f, 1.4f, -.5f), c1 = LP(f, P->t1.x, P->t1.y, P->t1.z), c2 = LP(f, P->t2.x, P->t2.y, P->t2.z), c3 = LP(f, P->t3.x, P->t3.y, P->t3.z);
  cone(g, c0, c1, 1.5f, 1.2f, .9f); cone(g, LP(f, 2.4f, 5.6f, -.3f), mix3(c0, c1, .8f), .9f, 1.0f, 1.2f); cone(g, c1, c2, 1.18f, 1.08f, .5f); cone(g, c2, c3, 1.08f, .92f, .15f);
  V d = norm(sub(c3, c2)), n = norm(sub(add(mul(f.N, .75f), mul(f.R, .5f)), mul(d, dot(add(mul(f.N, .75f), mul(f.R, .5f)), d)))); TP[NT++] = (Tip){c3, d, n, cross(d, n), .92f}; JT[NJ++] = (Jt){c2, d, n, 1.1f};
  for (int i = 0; i < 4; i++) finger(g, f, i, P->f[i][0], P->f[i][1], P->f[i][2], P->sp[i], 1);
}
static void forearm(Group *g, Frame f, V dir, float L) { V up = norm(sub(f.R, mul(dir, dot(f.R, dir)))); // two bones side by side
  for (int s = -1; s <= 1; s += 2) { cone(g, add(f.W, mul(f.R, s * .95f)), add(f.W, add(mul(dir, 5), mul(up, s * 1.0f))), 1.75f, 1.95f, .9f); cone(g, add(f.W, add(mul(dir, 5), mul(up, s * 1.0f))), add(f.W, add(mul(dir, L), mul(up, s * 1.5f))), 1.95f, 3.0f, .9f); } }

// scale a finished hand about the wrist (default joints describe a large 19 cm hand)
static void handScale(Group *g, int from, int t0, int j0, V W, float s) { for (int i = from; i < g->n; i++) { Prim *q = &g->p[i]; q->a = add(W, mul(sub(q->a, W), s)); q->b = q->type ? mul(q->b, s) : add(W, mul(sub(q->b, W), s)); q->r1 *= s; q->r2 *= s; q->k *= s; }
  for (int i = t0; i < NT; i++) { TP[i].tip = add(W, mul(sub(TP[i].tip, W), s)); TP[i].rad *= s; } for (int i = j0; i < NJ; i++) { JT[i].c = add(W, mul(sub(JT[i].c, W), s)); JT[i].r *= s; } }
// ---------- rescuer's head: local axes x (side), u (towards the crown), n (out of the face); origin at the upper lip
static V AO, AU, AN; static float AS = 1; static V AP(float x, float u, float n) { return add(AO, add(v(x, 0, 0), add(mul(AU, u), mul(AN, n)))); }
static void adultHead(Group *g, V lowLip) { V X = v(1, 0, 0);
  ellr(g, AP(0, 9.6, -8.9), v(7.4, 8.4, 9.3), X, AU, AN, 1.f); ellr(g, AP(0, 9.4, -4.6), v(6.2, 5.6, 4.6), X, AU, AN, 1.5f); // skull, forehead
  ellr(g, AP(0, 2.6, -6.2), v(6.0, 6.8, 5.7), X, AU, AN, 1.8f); // face
  SX { cone(g, AP(s * 3.9f, 3.0f, -3.4f), AP(s * 5.2f, 3.4f, -7.0f), 1.9f, 1.9f, 1.4f); cone(g, AP(s * .8f, 7.0f, -.9f), AP(s * 3.4f, 7.0f, -1.9f), .95f, .95f, 1.0f); }
  cone(g, AP(0, 6.3f, -.55f), AP(0, 2.5f, 1.35f), .75f, .95f, 1.0f); SX cone(g, AP(s * .95f, 1.95f, .55f), AP(s * 1.1f, 1.9f, .0f), .72f, .7f, .5f); SX cone(g, AP(s * .7f, 2.4f, -.1f), AP(s * 1.5f, 2.5f, -1.7f), 1.0f, 1.1f, .8f); // nose
  cone(g, AP(-1.6f, .6f, -.8f), AP(1.6f, .6f, -.8f), 1.05f, 1.05f, .8f); // upper lip area
  V chin = add(lowLip, v(0, -1.7f, 1.35f)); SX { V jaw = AP(s * 4.7f, -1.9f, -9.0f); cone(g, add(chin, v(s * 1.0f, 0, 0)), jaw, 1.55f, 1.7f, 2.4f); cone(g, jaw, AP(s * 5.0f, 3.0f, -9.6f), 1.7f, 1.9f, 2.4f); cone(g, add(lowLip, v(s * 1.5f, -.4f, .8f)), AP(s * 4.6f, .2f, -5.4f), 1.5f, 2.3f, 1.6f); cone(g, AP(s * 2.6f, .3f, -2.2f), AP(s * 4.7f, .6f, -6), 1.7f, 2.4f, 1.4f); }
}
