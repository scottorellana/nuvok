#include "rm.h"
#include "body.h"
static const Stop rBABY[] = {{0, {.553, .341, .278}}, {.25, {.718, .514, .435}}, {.5, {.851, .678, .592}}, {.72, {.925, .788, .706}}, {.9, {.969, .867, .804}}, {1, {.992, .922, .875}}};
static const Stop rHAND[] = {{0, {.263, .125, .059}}, {.25, {.427, .227, .145}}, {.5, {.596, .376, .247}}, {.74, {.725, .486, .341}}, {.9, {.816, .604, .455}}, {1, {.894, .706, .561}}};
static const Stop rNAP[] = {{0, {.49, .537, .58}}, {.3, {.667, .71, .745}}, {.55, {.827, .859, .878}}, {.75, {.929, .945, .957}}, {1, {1, 1, 1}}};
static const Stop rCLOTH[] = {{0, {.043, .071, .133}}, {.4, {.094, .153, .259}}, {.72, {.149, .227, .369}}, {.9, {.212, .314, .486}}, {1, {.27, .38, .56}}};
static const Stop rHAIR[] = {{0, {.05, .035, .03}}, {.4, {.11, .08, .065}}, {.72, {.18, .135, .11}}, {.9, {.27, .21, .17}}, {1, {.38, .3, .25}}};
static int SCENE = 0; static V CAM, CR, CU, CF; static float FOC, CX, CY; static V LD;
static V TGT; // measured contact point
static float seg(float x, float y, float ax, float ay, float bx, float by) { float dx = bx - ax, dy = by - ay, t = clampf(((x - ax) * dx + (y - ay) * dy) / (dx * dx + dy * dy + 1e-9f), 0, 1); return hypotf(x - ax - dx * t, y - ay - dy * t); }
static float poly(float x, float y, const float *q, int n) { float d = 1e9; for (int i = 0; i < n - 1; i++) d = fminf(d, seg(x, y, q[2 * i], q[2 * i + 1], q[2 * i + 2], q[2 * i + 3])); return d; }
static V tint(V c, unsigned h, float a) { return mix3(c, hex(h), clampf(a, 0, 1)); }
static float line(float d, float w, float soft) { return 1 - sstep(w, w + soft, d); }
static float gl(float d, float s) { return expf(-d * d / (s * s)); }
static float hash(float n) { float s = sinf(n * 127.1f) * 43758.5453f; return s - floorf(s); }
static V babyPaint(V c, V p, V n) {
  V q = add(rot(sub(p, v(0, 6, 5)), v(1, 0, 0), -headPitch), v(0, 6, 5)); V nh = rot(n, v(1, 0, 0), -headPitch); float ax = fabsf(q.x);
  if (q.y > 6.2f) { // head
    float up = (q.y - 15.2f) * .75f + (9.2f - q.z) * .42f - ax * .02f; float a = sstep(.2f, 3.0f, up) * sstep(9.5f, 12.5f, q.y + (8 - q.z) * .3f); a *= 1 - .8f * sstep(4.6f, 6.0f, ax) * (1 - sstep(13.2f, 15.8f, q.y + (8 - q.z) * .25f));
    if (a > 0) { float ang = atan2f(q.x, q.z - 7), st = hash(floorf(ang * 38)) * .5f + hash(floorf(ang * 90 + q.y * .7f)) * .5f; c = tint(c, 0x6b4430, a * (.46f + .10f * st)); }
    if (nh.z > .05f && q.z > 9.5f) {
      const float ey = q.y - EYE;
      static const float lid[] = {1.45, 12.62, 1.95, 12.36, 2.65, 12.26, 3.3, 12.36, 3.85, 12.62}, under[] = {1.7, 11.95, 2.65, 11.75, 3.6, 12.0};
      c = tint(c, 0x8f6e66, .22f * line(hypotf((ax - 2.65f) / 1.9f, (ey - 12.8f) / 1.2f), .55f, .6f));
      c = tint(c, 0x74492f, .38f * gl(ey - (14.85f - .14f * (ax - 2.6f) * (ax - 2.6f)), .3f) * (1 - sstep(1.1f, 1.7f, fabsf(ax - 2.75f)))); c = tint(c, 0x93594b, .42f * gl(ey - (13.6f - .26f * (ax - 2.65f) * (ax - 2.65f)), .1f) * (1 - sstep(.9f, 1.25f, fabsf(ax - 2.65f)))); c = tint(c, 0x9c776c, .28f * line(poly(ax, ey, under, 3), .02f, .35f));
      c = tint(c, 0x40201a, .88f * line(poly(ax, ey, lid, 5), .045f, .09f));
      float m = hypotf(q.x / 1.45f, (q.y - 8.78f) / .68f); c = tint(c, 0xc3958b, .75f * (1 - sstep(.78f, 1.0f, m))); 
      c = tint(c, 0x4a2a32, .93f * (1 - sstep(.75f, 1.05f, hypotf(q.x / 1.08f, (q.y - 8.78f) / .21f))));
      if (nh.y < .25f) c = tint(c, 0x5f2f27, .8f * (1 - sstep(.55f, 1.1f, hypotf((ax - .48f) / .26f, (q.y - 10.27f) / .2f))));
    }
    if (ax > 6.2f) c = tint(c, 0x8a5648, .25f * gl(hypotf((q.y - 12.3f) / 1.25f, (q.z - 6.7f) / .85f) - .85f, .12f));
  } else if (p.z > 5.2f && ax < 9 && p.y > -14) {
    float d = hypotf(ax - 4.2f, p.y); c = tint(c, 0xb97468, .55f * (1 - sstep(.35f, .75f, d))); c = tint(c, 0x9a5549, .75f * (1 - sstep(.12f, .3f, d)));
    float k = hypotf(q.x, (p.y + 9.9f) * 1.15f); c = tint(c, 0x98594b, .55f * (1 - sstep(.3f, .75f, k))); c = tint(c, 0x6d382c, .75f * (1 - sstep(.12f, .3f, hypotf(q.x * .7f, p.y + 9.75f))));
    static const float rib[] = {.6, -4.4, 1.9, -5.3, 3.9, -7.0, 6.5, -9.2}, clav[] = {.8, 3.4, 3.1, 3.8, 6.1, 3.1};
    c = tint(c, 0xa86f60, .10f * gl(poly(ax, p.y, rib, 4), .7f)); c = tint(c, 0xa5695a, .15f * gl(poly(ax, p.y, clav, 3), .45f)); c = tint(c, 0xa86f60, .09f * gl(seg(q.x, p.y, 0, 3.2, 0, -3.8), .4f));
  }
  for (int i = 0; i < NF; i++) { Foot *f = &FT[i]; V d = sub(p, f->heel); float w = dot(d, f->t), u = dot(d, f->m), o = dot(n, f->n); if (w < -1 || w > 11 || fabsf(u) > 3.2f || dot(d, f->n) < (w > 5.5f ? -1.9f : -2.6f) || o < .1f) continue; float fr = sstep(.1f, .5f, o);
      c = tint(c, 0xd98a7c, .30f * fr * (1 - sstep(.5f, 1.2f, hypotf(u / 1.5f, (w - 1.4f) / 1.3f)))); c = tint(c, 0xd98a7c, .28f * fr * (1 - sstep(.6f, 1.2f, hypotf(u / 2.3f, (w - 6.9f) / 1.2f)))); if (w > 7.9f) c = tint(c, 0xd98a7c, .22f * fr);
      const float c1[] = {-1.9, 5.75, -.9, 5.45, .3, 5.45, 1.7, 6.0}, c2[] = {-1.5, 4.1, -.2, 3.9, 1.1, 4.1}, c3[] = {.3, 6.9, .6, 5.6, .3, 4.0}; c = tint(c, 0x9a5b4c, fr * .20f * gl(poly(u, w, c1, 4), .16f)); c = tint(c, 0x9a5b4c, fr * .13f * gl(poly(u, w, c2, 3), .16f)); c = tint(c, 0x9a5b4c, fr * .05f * gl(poly(u, w, c3, 3), .2f)); }
  return c; }
static V handPaint(V c, V p, V n) {
  for (int i = 0; i < NT; i++) { Tip *t = &TP[i]; V d = sub(p, t->tip); float a = dot(d, t->d), b = dot(d, t->r) , o = dot(n, t->n); if (len(d) > 1.9f || o < .15f) continue; float R = t->rad;
    float e = powf(powf(fabsf(b) / (R * .74f), 3.2f) + powf(fabsf(a - R * .02f) / (R * .92f), 3.2f), 1 / 3.2f); c = tint(c, 0x33160d, .6f * (1 - sstep(1.0f, 1.22f, e)) * sstep(.15f, .4f, o)); float in = (1 - sstep(.9f, 1.02f, e)) * sstep(.15f, .4f, o);
    float L = .3f * c.x + .6f * c.y + .1f * c.z; (void)L; c = mix3(c, mix3(hex(0xc48a70), hex(0xeec4ae), clampf(o * o, 0, 1)), in); c = mix3(c, hex(0xfbe8dc), in * .8f * sstep(R * .55f, R * .8f, a)); }
  for (int i = 0; i < NJ; i++) { Jt *j = &JT[i]; V d = sub(p, j->c); if (len(d) > 1.9f) continue; float o = dot(n, j->n); if (o < .2f) continue; float a = dot(d, j->d); for (int k = -1; k <= 1; k++) c = tint(c, 0x33160d, (k ? .12f : .22f) * sstep(.2f, .6f, o) * line(fabsf(a - k * .26f + .0f), .015f, .07f)); }
  return c; }
#include "scenes.h"
static V shade(V p, V rd, int gi, float *lumo) {
  V n = normal(p, .02f); float s = shadow(add(p, mul(n, .06f)), LD, 5.0f), o = ao(p, n);
  float nl = dot(n, LD), dif = clampf(nl * .5f + .5f, 0, 1); // wrapped light, like the airbrushed skin of the main picture
  float lam = clampf(nl, 0, 1), l = .16f + .36f * dif + .50f * lam * s; l *= .45f + .55f * o; float rim = powf(1 - clampf(-dot(n, rd), 0, 1), 3); l -= .12f * rim;
  if (gi == -2) { float r = hypotf((p.x) * .8f, p.y + 6) / 60; V c = mix3(hex(0xbfc5c8), hex(0x8d979d), clampf(r, 0, 1)); float k = .42f + .58f * (.25f + .75f * s) * (.35f + .65f * o); *lumo = k; return mul(c, clampf(k, 0, 1.02f)); }
  int m = G[gi].mat; if (m == HAND || m == FACE) l = l * .93f - .015f; if (m == SKIN) l -= .02f; if (m == HAND && SCENE == 2) l += .17f * clampf(-n.z + .15f, 0, 1); *lumo = l; V h = norm(sub(LD, rd)); float sp = powf(clampf(dot(n, h), 0, 1), 28) * s;
  if (m == SKIN) return babyPaint(add(ramp(rBABY, 6, l), mul(v(1, .96f, .9f), sp * .05f)), p, n);
  if (m == HAND || m == FACE) { V c = add(ramp(rHAND, 6, l), mul(v(1, .9f, .8f), sp * .07f)); return m == FACE ? facePaint(c, p, n) : handPaint(c, p, n); }
  if (m == NAPPY) return nappyPaint(ramp(rNAP, 5, l), p, n);
  if (m == CLOTH) return ramp(rCLOTH, 5, l);
  if (m == LIPS) return mix3(mul(hex(0xa8584a), .50f + .75f * l), hex(0xe0a494), .4f * sp);
  return hairPaint(add(ramp(rHAIR, 5, l), mul(v(1, .9f, .8f), sp * .10f)), p, n); }
int main(int c, char **av) { SCENE = atoi(av[1]); int w = atoi(av[2]), hh = atoi(av[3]), ss = atoi(av[4]); const char *out = av[5]; float scl = w / 512.f; scene(SCENE); bounds(); CF = norm(CF); CR = norm(cross(CF, v(0, 0, 1))); CU = cross(CR, CF); LD = norm(add(add(mul(CR, -.34f), mul(CU, .56f)), mul(CF, -.75f))); if (lightFix) lightFix();
  int Wd = w * ss, Hd = hh * ss; float *img = malloc(sizeof(float) * 3 * Wd * Hd), *dep = malloc(sizeof(float) * Wd * Hd); int *ids = malloc(sizeof(int) * Wd * Hd); float foc = FOC * scl * ss, cx = CX * scl * ss, cy = CY * scl * ss;
#pragma omp parallel for schedule(dynamic, 4)
  for (int y = 0; y < Hd; y++) for (int x = 0; x < Wd; x++) { V rd = norm(add(CF, add(mul(CR, (x + .5f - cx) / foc), mul(CU, -(y + .5f - cy) / foc)))); float t = 6; int gi = -1; int hit = 0;
      for (int i = 0; i < 260; i++) { V p = add(CAM, mul(rd, t)); float d = mapall(p, &gi); if (d < .0025f * (1 + t * .004f)) { hit = 1; break; } t += d * .8f; if (t > 600) break; }
      V col = v(.55f, .59f, .615f); float lum = 1; if (hit) col = shade(add(CAM, mul(rd, t)), rd, gi, &lum); else { gi = -3; if (sky) col = sky(rd, (x + .5f) / Wd, (y + .5f) / Hd); }
      float *q = &img[3 * (y * Wd + x)]; q[0] = col.x; q[1] = col.y; q[2] = col.z; dep[y * Wd + x] = hit ? t : 600; ids[y * Wd + x] = gi; }
  // thin ink line where one form passes in front of another
  float *o2 = malloc(sizeof(float) * 3 * Wd * Hd); memcpy(o2, img, sizeof(float) * 3 * Wd * Hd); float R = fmaxf(1, 1.15f * scl * ss); int Ri = (int)ceilf(R);
#pragma omp parallel for
  for (int y = Ri; y < Hd - Ri; y++) for (int x = Ri; x < Wd - Ri; x++) { int i = y * Wd + x; float e = 0; int near = ids[i]; float dn = dep[i]; for (int b = -Ri; b <= Ri; b++) for (int a = -Ri; a <= Ri; a++) { if (a * a + b * b > R * R + .3f) continue; int j = i + b * Wd + a, jj = i - b * Wd - a; float dd = fabsf(dep[j] - dep[i]) - .8f * fabsf(dep[jj] - dep[i]) ; if (dd > (ids[i] == 0 ? .95f : .5f) || (ids[j] != ids[i] && dd > .12f)) e += 1; if (dep[j] < dn) { dn = dep[j]; near = ids[j]; } }
      if (e > 0 && near >= 0) { int m = G[near].mat; V ink = m == SKIN ? hex(0x7f4c40) : m == NAPPY ? hex(0x66727d) : hex(0x2c130b); float a = clampf(e / (3.0f * R * R) * 1.25f, 0, m == SKIN ? .72f : .85f); for (int k = 0; k < 3; k++) o2[3 * i + k] = img[3 * i + k] * (1 - a) + (&ink.x)[k] * a; } }
  FILE *f = fopen(out, "wb"); fprintf(f, "P6\n%d %d\n255\n", w, hh); for (int y = 0; y < hh; y++) for (int x = 0; x < w; x++) { float a[3] = {0, 0, 0}; for (int j = 0; j < ss; j++) for (int i = 0; i < ss; i++) for (int k = 0; k < 3; k++) a[k] += o2[3 * ((y * ss + j) * Wd + x * ss + i) + k]; for (int k = 0; k < 3; k++) fputc((int)(clampf(a[k] / (ss * ss), 0, 1) * 255 + .5f), f); } fclose(f); measure(); contact(ids, dep, Wd, Hd, scl * ss); return 0; }
