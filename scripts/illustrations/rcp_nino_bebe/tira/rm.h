// Tiny signed-distance renderer: round cones and ellipsoids, smooth unions, soft light, skin colour ramps.
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <omp.h>
typedef struct { float x, y, z; } V;
static inline V v(float x, float y, float z) { V r = {x, y, z}; return r; }
static inline V add(V a, V b) { return v(a.x + b.x, a.y + b.y, a.z + b.z); }
static inline V sub(V a, V b) { return v(a.x - b.x, a.y - b.y, a.z - b.z); }
static inline V mul(V a, float s) { return v(a.x * s, a.y * s, a.z * s); }
static inline float dot(V a, V b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline V cross(V a, V b) { return v(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x); }
static inline float len(V a) { return sqrtf(dot(a, a)); }
static inline V norm(V a) { return mul(a, 1.f / (len(a) + 1e-9f)); }
static inline V mix3(V a, V b, float t) { return add(mul(a, 1 - t), mul(b, t)); }
static inline float clampf(float x, float a, float b) { return x < a ? a : x > b ? b : x; }
static inline float sstep(float a, float b, float x) { float t = clampf((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); }
static inline float smin(float a, float b, float k) { if (k <= 0) return a < b ? a : b; float h = fmaxf(k - fabsf(a - b), 0) / k; return fminf(a, b) - h * h * k * .25f; }
static inline V rot(V p, V ax, float a) { float c = cosf(a), s = sinf(a); return add(add(mul(p, c), mul(cross(ax, p), s)), mul(ax, dot(ax, p) * (1 - c))); }

typedef struct { int type; V a, b; float r1, r2, k; V X, Y, Z; } Prim; // type 0 round cone, 1 ellipsoid (a centre, b radii), negative k: smooth subtraction
typedef struct { Prim p[160]; int n; int mat; V bc; float br; float grow; } Group;
#define MAXG 40
static Group G[MAXG]; static int NG = 0;
static Group *group(int mat) { Group *g = &G[NG++]; g->n = 0; g->mat = mat; g->grow = 0; return g; }
static void cone(Group *g, V a, V b, float r1, float r2, float k) { Prim q = {0, a, b, r1, r2, k}; g->p[g->n++] = q; }
static void ell(Group *g, V c, V r, float k) { Prim q = {1, c, r, 0, 0, k, {1, 0, 0}, {0, 1, 0}, {0, 0, 1}}; g->p[g->n++] = q; }
static void ellr(Group *g, V c, V r, V X, V Y, V Z, float k) { Prim q = {1, c, r, 0, 0, k, X, Y, Z}; g->p[g->n++] = q; }
static void bounds(void) { for (int i = 0; i < NG; i++) { Group *g = &G[i]; V lo = v(1e9, 1e9, 1e9), hi = v(-1e9, -1e9, -1e9);
    for (int j = 0; j < g->n; j++) { Prim *q = &g->p[j]; V c[2] = {q->a, q->type ? q->a : q->b}; float r[2] = {q->r1, q->r2}; if (q->type) r[0] = r[1] = fmaxf(q->b.x, fmaxf(q->b.y, q->b.z));
      for (int e = 0; e < 2; e++) { lo = v(fminf(lo.x, c[e].x - r[e]), fminf(lo.y, c[e].y - r[e]), fminf(lo.z, c[e].z - r[e])); hi = v(fmaxf(hi.x, c[e].x + r[e]), fmaxf(hi.y, c[e].y + r[e]), fmaxf(hi.z, c[e].z + r[e])); } }
    g->bc = mul(add(lo, hi), .5f); g->br = len(sub(hi, lo)) * .5f + g->grow; } }
static inline float sdCone(V p, V a, V b, float r1, float r2) {
  V ba = sub(b, a); float l2 = dot(ba, ba), rr = r1 - r2, a2 = l2 - rr * rr, il2 = 1.f / l2; V pa = sub(p, a); float y = dot(pa, ba), z = y - l2; V q = sub(mul(pa, l2), mul(ba, y)); float x2 = dot(q, q), y2 = y * y * l2, z2 = z * z * l2;
  float k = (rr > 0 ? 1.f : rr < 0 ? -1.f : 0.f) * rr * rr * x2;
  if ((z > 0 ? 1.f : -1.f) * a2 * z2 > k) return sqrtf(x2 + z2) * il2 - r2;
  if ((y > 0 ? 1.f : -1.f) * a2 * y2 < k) return sqrtf(x2 + y2) * il2 - r1;
  return (sqrtf(x2 * a2 * il2) + y * rr) * il2 - r1; }
static inline float sdEll(V p, const Prim *q) { V d = sub(p, q->a); d = v(dot(d, q->X), dot(d, q->Y), dot(d, q->Z)); V r = q->b;
  float k0 = sqrtf(d.x * d.x / (r.x * r.x) + d.y * d.y / (r.y * r.y) + d.z * d.z / (r.z * r.z)), k1 = sqrtf(d.x * d.x / (r.x * r.x * r.x * r.x) + d.y * d.y / (r.y * r.y * r.y * r.y) + d.z * d.z / (r.z * r.z * r.z * r.z));
  if (k0 < 1e-4f) return -fminf(r.x, fminf(r.y, r.z)); return k0 * (k0 - 1) / k1; }
static float gdist(const Group *g, V p) { float d = 1e9f; for (int j = 0; j < g->n; j++) { const Prim *q = &g->p[j]; float e = q->type ? sdEll(p, q) : sdCone(p, q->a, q->b, q->r1, q->r2);
    if (q->k < 0) { float k = -q->k, h = fmaxf(k - fabsf(-d - e), 0) / k; d = fmaxf(d, -e) + h * h * k * .25f; } else d = smin(d, e, q->k); } return d - g->grow; }
static float (*extra)(V p, float d, int g) = 0; // optional trimming of a group
static float mapx(V p) { float d = 1e9f; int o[MAXG]; (void)o; for (int i = 0; i < NG; i++) { float lb = len(sub(p, G[i].bc)) - G[i].br; if (lb > d) continue; float e = gdist(&G[i], p); if (extra) e = extra(p, e, i); if (e < d) d = e; } return d; }
static float mapd(V p, int *gi) { float d = 1e9f; int b = -1; for (int i = 0; i < NG; i++) { float lb = len(sub(p, G[i].bc)) - G[i].br; if (lb > d) continue; if (lb > 4) { if (lb < d) { d = lb; b = i; } continue; }
    float e = gdist(&G[i], p); if (extra) e = extra(p, e, i); if (e < d) { d = e; b = i; } }
  if (gi) *gi = b; return d; }
static float mapall(V p, int *gi) { int b; float d = mapd(p, &b); if (p.z < d) { d = p.z; b = -2; } if (gi) *gi = b; return d; }
static V normal(V p, float h) { return norm(v(mapall(v(p.x + h, p.y, p.z), 0) - mapall(v(p.x - h, p.y, p.z), 0), mapall(v(p.x, p.y + h, p.z), 0) - mapall(v(p.x, p.y - h, p.z), 0), mapall(v(p.x, p.y, p.z + h), 0) - mapall(v(p.x, p.y, p.z - h), 0))); }
static float shadow(V p, V l, float k) { float r = 1, t = .25f; for (int i = 0; i < 90 && t < 45; i++) { float h = mapx(add(p, mul(l, t))); r = fminf(r, .5f + .5f * k * h / t); if (r < 0.001f) break; t += clampf(h * .6f, .1f, 1.2f); } r = clampf(r, 0, 1); return r * r * (3 - 2 * r); }
static float ao(V p, V n) { float o = 0, s = 1; for (int i = 1; i <= 6; i++) { float h = .12f + .42f * i; V q = add(p, mul(n, h)); float d = fminf(mapx(q), q.z); o += (h - d) * s; s *= .72f; } return clampf(1 - .34f * o, 0, 1); }
typedef struct { float t; V c; } Stop;
static V hex(unsigned h) { return v(((h >> 16) & 255) / 255.f, ((h >> 8) & 255) / 255.f, (h & 255) / 255.f); }
static V ramp(const Stop *s, int n, float t) { t = clampf(t, 0, 1); for (int i = 0; i < n - 1; i++) if (t <= s[i + 1].t) return mix3(s[i].c, s[i + 1].c, clampf((t - s[i].t) / (s[i + 1].t - s[i].t), 0, 1)); return s[n - 1].c; }
