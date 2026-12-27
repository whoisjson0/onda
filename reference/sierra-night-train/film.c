// Sierra night train: 3D world inked with opaque acrylic marker strokes.
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef struct {
  float x, y, z;
} V;
static inline V v3(float x, float y, float z) {
  V a = {x, y, z};
  return a;
}
static inline V add(V a, V b) { return v3(a.x + b.x, a.y + b.y, a.z + b.z); }
static inline V sub(V a, V b) { return v3(a.x - b.x, a.y - b.y, a.z - b.z); }
static inline V mul(V a, float k) { return v3(a.x * k, a.y * k, a.z * k); }
static inline V mv(V a, V b) { return v3(a.x * b.x, a.y * b.y, a.z * b.z); }
static inline V mad(V a, V b, float k) { return add(a, mul(b, k)); }
static inline float dot(V a, V b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline V cross(V a, V b) {
  return v3(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z,
            a.x * b.y - a.y * b.x);
}
static inline V norm(V a) { return mul(a, 1.f / sqrtf(dot(a, a) + 1e-20f)); }
static inline float len(V a) { return sqrtf(dot(a, a)); }
static inline float cl(float x, float a, float b) {
  return x < a ? a : x > b ? b : x;
}
static inline float ss(float a, float b, float x) {
  x = cl((x - a) / (b - a), 0, 1);
  return x * x * (3 - 2 * x);
}
static inline float mx(float a, float b, float t) { return a + (b - a) * t; }
static float mix1(float a, float b, float t) {
  t = t < 0 ? 0 : t > 1 ? 1 : t;
  return a + (b - a) * t;
}
static inline V mix(V a, V b, float t) { return add(mul(a, 1 - t), mul(b, t)); }
static inline uint32_t hu(int x, int y, int z) {
  uint32_t h =
      x * 374761393u + y * 668265263u + z * 2147483647u * 3u + z * 1274126177u;
  h = (h ^ (h >> 13)) * 1274126177u;
  h ^= h >> 16;
  h *= 2246822519u;
  return h ^ (h >> 13);
}
static inline float h01(int x, int y, int z) {
  return (hu(x, y, z) >> 8) * (1.f / 16777216.f);
}
static inline int fl(float x) {
  int i = (int)x;
  return i - (x < i);
}
static float n2(float x, float y, int s) {
  int i = fl(x), j = fl(y);
  float u = x - i, v = y - j;
  u = u * u * (3 - 2 * u);
  v = v * v * (3 - 2 * v);
  return mx(mx(h01(i, j, s), h01(i + 1, j, s), u),
            mx(h01(i, j + 1, s), h01(i + 1, j + 1, s), u), v);
}
static float vn(float t, int s) {
  return 2 * n2(t, s * 7.13f + .37f, 400 + s) - 1;
}
static int W, H;
static float S;
#define NB 4096
static int8_t *gf, *gm, *gl;
static void mknoise(int8_t *o, int cell, int seed) {
  int n = NB / cell;
  for (int y = 0; y < NB; y++)
    for (int x = 0; x < NB; x++) {
      float fx = (float)x / cell, fy = (float)y / cell;
      int i = fx, j = fy;
      float u = fx - i, v = fy - j;
      u = u * u * (3 - 2 * u);
      v = v * v * (3 - 2 * v);
#define HH(a, b)                                                               \
  (h01((a) % n, (b) % n, seed) + h01((a) % n, (b) % n, seed + 7) - 1)
      o[y * NB + x] = (int8_t)cl(mx(mx(HH(i, j), HH(i + 1, j), u),
                                    mx(HH(i, j + 1), HH(i + 1, j + 1), u), v) *
                                     95,
                                 -127, 127);
    }
}
#define NT(g, x, y) (g[(((y) & (NB - 1)) * NB) + ((x) & (NB - 1))] * (1.f / 32))

// ------------------------------------------------ world
#define Z_VA 3500.f
#define Z_VB 4140.f
#define Z_GA 5560.f
#define Z_GB 5860.f
#define Z_TA 6060.f
#define Z_TB 6476.f
#define Z_P1 6720.f
#define Z_P2 7700.f
static float tX(float z) {
  return 105 * sinf((z - 2500) / 330) * ss(2600, 3300, z) *
             (1 - ss(5900, 6500, z)) +
         90 * sinf((z - 7700) / 520) * ss(7900, 8700, z) *
             (1 - ss(11200, 12300, z));
}
static float tY(float z) {
  return 8 + 132 * ss(2700, 4000, z) - 124 * ss(7780, 9500, z);
}
static V tT(float z) {
  return norm(v3((tX(z + 4) - tX(z - 4)) / 8, (tY(z + 4) - tY(z - 4)) / 8, 1));
}
static float quA = 0, quT = 0;
static float vn(float t, int s);
static V trk(float z, float lat, float up) {
  if (quA > 0) {
    lat += quA * (.62f * sinf(z * .105f - quT * 11) +
                  .30f * sinf(z * .31f + quT * 17));
    up += quA * (.34f * fabsf(sinf(z * .083f - quT * 8.5f)) - .05f);
  }
  V t = tT(z);
  V r = norm(v3(t.z, 0, -t.x));
  return v3(tX(z) + r.x * lat, tY(z) + up, z + r.z * lat);
}
static float foot(float z) {
  return -520 +
         mx(0, tX(z) + 700, ss(2750, 3400, z) * (1 - ss(7750, 8300, z))) +
         260 * ss(6550, 6800, z) * (1 - ss(7600, 7760, z));
}
static float ridge(float x, float z, int o) {
  float a = 1, f = 1, s = 0, w = 1, t = 0;
  for (int i = 0; i < o; i++) {
    float n =
        1 - fabsf(2 * n2(x * f + i * 17.3f, z * f - i * 9.1f, 300 + i) - 1);
    n *= n;
    s += a * n * w;
    t += a;
    w = cl(n * 1.6f, 0, 1);
    a *= .52f;
    f *= 2.07f;
  }
  return s / t;
}
static int onbridge(float z) {
  return (z > Z_VA && z < Z_VB) || (z > Z_TA && z < Z_TB);
}
static float gorgeC(float x, int k) {
  return (k ? (Z_TA + Z_TB) / 2 : (Z_VA + Z_VB) / 2) +
         70 * sinf(x / 210 + k) * ss(60, 400, fabsf(x - 60));
}
static float bowl(float x, float z) {
  if (x < -1440 || x > -260 || z < 4650 || z > 5370)
    return 0;
  float c = 5010 + 22 * sinf(x / 170);
  float hw = mix1(150, 230, (x + 1400) / 1100);
  return (1 - ss(hw, hw + 95, fabsf(z - c))) * ss(-1425, -1385, x) *
         (1 - ss(-420, -270, x));
}
static float bowlH(float x, float z) {
  float c = 5010 + 22 * sinf(x / 170), d = z - c;
  float h = x < -900 ? 510 + .90f * (-900 - x) : 180 + .471f * (-200 - x);
  h += 18 * ss(-1020, -900, x) * (1 - ss(-900, -760, x));
  return h + .0011f * d * d + 9 * (n2(x / 85, z / 85, 95) - .5f) +
         3 * (n2(x / 26, z / 26, 96) - .5f);
}
static float Hh(float x, float z, int o) {
  float d = foot(z) - x;
  float val = 5 * n2(x / 160, z / 160, 50) + 2.2f * n2(x / 38, z / 38, 51) +
              18 * ss(300, 2500, x) * n2(x / 600, z / 600, 52);
  float h = val;
  if (d > 0) {
    float wx = x + 90 * (n2(x / 330, z / 330, 53) - .5f),
          wz = z + 140 * (n2(x / 410 + 5, z / 410, 54) - .5f);
    float R = ridge(wx / 1150, wz / 560 + 3.1f, o);
    float E = 880 + 480 * n2(z / 1300, 1, 55);
    float a = (z - 2700) / 900, b = (x + 2500) / 1000;
    E += 1050 * expf(-1.9f * sqrtf(a * a + b * b));
    a = (z - 5050) / 620;
    b = (x + 1650) / 800;
    E += 900 * expf(-1.9f * sqrtf(a * a + b * b));
    float r = ss(120, 2500, d);
    h += 126 * ss(0, 185, d) * (.82f + .36f * n2(x / 90, z / 90, 56)) +
         E * powf(r, .92f) * (.22f + 1.25f * R);
  }
  {
    float w = bowl(x, z);
    if (w > 0)
      h = mx(h, bowlH(x, z), w);
  }
  for (int k = 0; k < 2; k++) {
    float hw = k ? 205 : 315;
    float q = fabsf(z - gorgeC(x, k)) / hw;
    if (q < 1) {
      float g = 1 - ss(.05f, 1, q);
      float low = 2 + fmaxf(0, (d - 190) * .42f);
      if (low < h)
        h = mx(h, low, g);
    }
  }
  float dx = x - tX(z), ad = fabsf(dx);
  if (ad < 80) {
    int tun = z > Z_P1 + 7 && z < Z_P2 - 7;
    float br = 0;
    if (z > Z_VA - 20 && z < Z_VB + 20)
      br = ss(Z_VA - 14, Z_VA + 2, z) * (1 - ss(Z_VB - 2, Z_VB + 14, z));
    if (z > Z_TA - 20 && z < Z_TB + 20)
      br = ss(Z_TA - 14, Z_TA + 2, z) * (1 - ss(Z_TB - 2, Z_TB + 14, z));
    float ap =
        z < Z_P1 + 200 ? ss(Z_P1 - 80, Z_P1, z) : 1 - ss(Z_P2, Z_P2 + 80, z);
    float w = (1 - ss(6.5f, mx(dx < 0 ? 34 : 62, 18, ap), ad)) * (1 - br);
    if (tun)
      w = 0;
    h = mx(h, tY(z) - .55f, w);
    if (z > 3515 && z < 3612 && ad < 30) {
      float lt = 1 - ss(11, 28, ad);
      if (z < 3553)
        h = mx(h, fminf(h, tY(z) + 13.8f + (3553 - z) * 1.0f), lt);
      else
        h = mx(h, fminf(h, tY(z) - 2.6f), lt * (1 - ss(3580, 3612, z)));
    }
    if (tun && ad < 26) {
      float q = fminf(z - Z_P1 - 7, Z_P2 - 7 - z);
      h = fmaxf(h,
                tY(z) + 13.6f + fminf(q * .5f, 34) - fmaxf(0, ad - 15) * .9f);
    }
  }
  {
    float d2 = foot(z) - x;
    if (d2 > 500)
      h += ss(500, 1200, d2) *
           (34 * (1 - fabsf(2 * n2(x / 70, z / 70, 91) - 1)) - 12);
  }
  return h;
}
static float Hq(float x, float z) { return Hh(x, z, 5); }

enum {
  M_SKY,
  M_TERR,
  M_TRAIN,
  M_CONC,
  M_STEEL,
  M_PUFF,
  M_TREE,
  M_BUSH,
  M_ROCK,
  M_BIRD,
  M_TUN,
  M_DARK,
  M_RAIL,
  M_WHEEL,
  M_LAMP,
  M_SLP,
  M_SLAB
};
enum {
  C_SNOW,
  C_ROCK,
  C_SAGE,
  C_SCRUB,
  C_BALL,
  C_CONC,
  C_TREE,
  C_STEEL,
  C_PUFF,
  C_RIVER,
  C_BUSH,
  C_BIRD,
  NC
};
// looks: 0 night, 1 alpenglow, 2 gold morning. three tones each
static const V PAL[3][NC][3] = {
    {{{.74, .84, 1}, {.43, .54, .98}, {.22, .24, .74}},
     {{.46, .38, .88}, {.29, .20, .64}, {.13, .10, .40}},
     {{.14, .50, .66}, {.12, .30, .56}, {.09, .13, .38}},
     {{.10, .38, .52}, {.09, .22, .44}, {.07, .10, .30}},
     {{.40, .36, .70}, {.26, .21, .52}, {.13, .11, .34}},
     {{.62, .64, .98}, {.38, .36, .78}, {.20, .16, .50}},
     {{.07, .40, .46}, {.06, .23, .38}, {.05, .08, .26}},
     {{.70, .76, 1}, {.40, .42, .82}, {.17, .15, .44}},
     {{.80, .88, 1}, {.50, .58, 1}, {.28, .28, .80}},
     {{.30, .80, 1}, {.16, .52, .90}, {.10, .26, .70}},
     {{.18, .60, .66}, {.13, .36, .58}, {.09, .14, .40}},
     {{.92, .80, .95}, {.34, .22, .56}, {.12, .08, .30}}},
    {{{1, .80, .66}, {1, .52, .58}, {.44, .42, .98}},
     {{1, .47, .13}, {.90, .22, .30}, {.36, .17, .62}},
     {{1, .70, .10}, {.92, .38, .24}, {.38, .22, .60}},
     {{.70, .52, .14}, {.45, .28, .36}, {.22, .15, .46}},
     {{1, .66, .50}, {.70, .40, .58}, {.33, .22, .56}},
     {{1, .84, .62}, {.90, .55, .62}, {.42, .30, .74}},
     {{.34, .62, .24}, {.08, .40, .40}, {.10, .15, .44}},
     {{1, .86, .66}, {.80, .48, .62}, {.30, .18, .52}},
     {{1, .93, .82}, {1, .66, .64}, {.56, .50, 1}},
     {{1, .76, .50}, {.50, .62, .96}, {.24, .30, .80}},
     {{1, .62, .12}, {.72, .34, .30}, {.30, .18, .52}},
     {{1, .80, .60}, {.50, .20, .36}, {.22, .10, .36}}},
    {{{1, .99, .93}, {.80, .88, 1}, {.42, .56, 1}},
     {{1, .62, .22}, {.94, .36, .26}, {.46, .24, .70}},
     {{1, .84, .10}, {1, .60, .08}, {.62, .32, .52}},
     {{.90, .72, .14}, {.58, .62, .20}, {.28, .30, .52}},
     {{.98, .80, .62}, {.72, .55, .70}, {.40, .30, .66}},
     {{1, .95, .80}, {.82, .76, .92}, {.48, .42, .84}},
     {{.40, .76, .20}, {.04, .54, .42}, {.06, .24, .50}},
     {{1, .96, .86}, {.75, .70, .88}, {.34, .26, .62}},
     {{1, 1, .95}, {.82, .90, 1}, {.55, .64, 1}},
     {{.60, .96, 1}, {.10, .74, .94}, {.06, .44, .86}},
     {{1, .76, .06}, {.90, .48, .10}, {.50, .24, .46}},
     {{1, .88, .62}, {.58, .26, .30}, {.26, .12, .38}}}};
static const V SKY[3][7] = {{{.86, .32, .68},
                             {.60, .26, .76},
                             {.40, .22, .76},
                             {.26, .20, .70},
                             {.16, .16, .60},
                             {.10, .11, .46},
                             {.07, .07, .34}},
                            {{1, .74, .30},
                             {1, .55, .28},
                             {1, .42, .44},
                             {.96, .40, .66},
                             {.72, .40, .84},
                             {.48, .38, .90},
                             {.30, .32, .84}},
                            {{1, .90, .42},
                             {1, .74, .34},
                             {.98, .86, .66},
                             {.52, .90, .90},
                             {.18, .78, .95},
                             {.06, .60, .95},
                             {.06, .40, .88}}};
static const V TMUL[3][3] = {
    {{.80, .88, 1.08}, {.52, .55, .96}, {.32, .29, .70}},
    {{1.03, .90, .80}, {.92, .64, .76}, {.52, .40, .84}},
    {{1, 1, .96}, {.84, .87, 1}, {.52, .54, .92}}};
static const V HAZE[3] = {{.40, .26, .74}, {1, .56, .52}, {.72, .84, .98}},
               UNDER[3] = {{.80, .10, .52}, {1, .16, .40}, {1, .40, .16}};
static float LK = 0;
static int La, Lb;
static float Lf;
static float sunline = -1e9;
static V SUN_;
static void setlook(float l) {
  LK = l;
  La = l < 1 ? 0 : 1;
  Lb = La + 1;
  Lf = l - La;
}
static inline V viv(V c) {
  float k = 1 + 1.1f * Lf * (1 - Lf) * 4 * .5f,
        l = .3f * c.x + .59f * c.y + .11f * c.z;
  return v3(cl(l + (c.x - l) * k, .04f, 1), cl(l + (c.y - l) * k, .03f, 1),
            cl(l + (c.z - l) * k, .05f, 1));
}
static inline V pal(int c, int t) {
  return viv(mix(PAL[La][c][t], PAL[Lb][c][t], Lf));
}
static inline V tmul(int t) { return mix(TMUL[La][t], TMUL[Lb][t], Lf); }
#define NIGHT (1 - ss(.3f, .95f, LK))

typedef struct {
  V p[3], n[3], l[3];
  uint8_t m, ax;
  uint16_t ob;
} Prim;
static Prim *P;
static int nP, capP;
static Prim *np() {
  if (nP == capP) {
    capP = capP ? capP * 2 : 400000;
    P = realloc(P, capP * sizeof(Prim));
  }
  return &P[nP++];
}
static void tri(V a, V b, V c, V na, V nb, V nc, V la, V lb, V lc, int m,
                int ax, int ob) {
  Prim *q = np();
  q->p[0] = a;
  q->p[1] = b;
  q->p[2] = c;
  q->n[0] = na;
  q->n[1] = nb;
  q->n[2] = nc;
  q->l[0] = la;
  q->l[1] = lb;
  q->l[2] = lc;
  q->m = m;
  q->ax = ax;
  q->ob = ob;
}
static void quad(V a, V b, V c, V d, V n, int m, int ax, int ob) {
  tri(a, b, c, n, n, n, a, b, c, m, ax, ob);
  tri(a, c, d, n, n, n, a, c, d, m, ax, ob);
}
static void obox(V c, V X, V Y, V Z, int m, int ax, int ob) {
  V e[3] = {X, Y, Z};
  for (int k = 0; k < 3; k++)
    for (int s = -1; s <= 1; s += 2) {
      V n = norm(mul(e[k], s)), o = mad(c, e[k], s), u = e[(k + 1) % 3],
        v = e[(k + 2) % 3];
      quad(add(o, add(u, v)), add(o, sub(u, v)), sub(o, add(u, v)),
           sub(o, sub(u, v)), n, m, ax, ob);
    }
}
// box in track frame at z
static void tbox(float z, float lat, float up, float hx, float hy, float hz,
                 int m, int ax, int ob) {
  V t = tT(z), r = norm(v3(t.z, 0, -t.x)), u = cross(t, r);
  obox(trk(z, lat, up), mul(r, hx), mul(u, hy), mul(t, hz), m, ax, ob);
}
typedef struct {
  V a, b;
  float w;
  V c;
  float mp, al;
  int mv;
} Line;
static int curMv = 0;
static Line *L;
static int nL, capL;
static void line(V a, V b, float w, V c, float mp, float al) {
  if (nL == capL) {
    capL = capL ? capL * 2 : 20000;
    L = realloc(L, capL * sizeof(Line));
  }
  Line q = {a, b, w, c, mp, al, curMv};
  L[nL++] = q;
}

typedef struct {
  V o, F, R, U;
  float f, cx, cy;
} Cam;
static Cam C;
static V camV;
static inline V tocam(V p) {
  V d = sub(p, C.o);
  return v3(dot(d, C.R), dot(d, C.U), dot(d, C.F));
}
static inline V ray(float x, float y) {
  return add(C.F, add(mul(C.R, (x - C.cx) / C.f), mul(C.U, -(y - C.cy) / C.f)));
}
static int visAll;
static int vis(V p, float r) {
  if (visAll)
    return 1;
  V c = tocam(p);
  if (c.z < -r)
    return 0;
  return fabsf(c.x) < c.z * C.cx / C.f + r * 1.5f &&
         fabsf(c.y) < c.z * C.cy / C.f + r * 1.5f;
}

static int visAll = 0;
#define NCS 13
static Cam camS[NCS];
static int nCS = 0;
static V refO;
static float refF = 1;
static int nStat = 0;
// smallest size of a screen unit at p over the whole shot: decides stroke size
// once, so strokes never re-form
static float pxrAt(V p) {
  float b = 1e9;
  for (int i = 0; i < nCS; i++) {
    V a = camS[i].o;
    float f = camS[i].f;
    V q = sub(p, a);
    float d;
    if (i < nCS - 1) {
      V e = sub(camS[i + 1].o, a);
      float l = dot(e, e);
      float u = l > 1e-4f ? cl(dot(q, e) / l, 0, 1) : 0;
      V w = sub(q, mul(e, u));
      d = dot(w, w);
    } else
      d = dot(q, q);
    d = sqrtf(d) / f;
    if (d < b)
      b = d;
  }
  return fmaxf(b * S, 1e-4f);
}
static float path2(float x, float z) {
  float b = 1e18;
  for (int i = 0; i < nCS; i++) {
    float ax = camS[i].o.x, az = camS[i].o.z, qx = x - ax, qz = z - az;
    if (i < nCS - 1) {
      float ex = camS[i + 1].o.x - ax, ez = camS[i + 1].o.z - az,
            l = ex * ex + ez * ez;
      float u = l > 1e-4f ? cl((qx * ex + qz * ez) / l, 0, 1) : 0;
      qx -= ex * u;
      qz -= ez * u;
    }
    float d = qx * qx + qz * qz;
    if (d < b)
      b = d;
  }
  return sqrtf(b);
}
static int visAny(V p, float r) {
  Cam k = C;
  int v = 0;
  for (int i = 0; i < nCS && !v; i++) {
    C = camS[i];
    v = vis(p, r);
  }
  C = k;
  return v;
}
static void patch(float x0, float z0, float cell) {
  enum { N = 16 };
  static float h[N + 3][N + 3];
  static V g[N + 1][N + 1], nn[N + 1][N + 1], lv[N + 1][N + 1];
  for (int j = 0; j < N + 3; j++)
    for (int i = 0; i < N + 3; i++)
      h[j][i] = Hh(x0 + (i - 1) * cell, z0 + (j - 1) * cell, 5);
  for (int j = 0; j <= N; j++)
    for (int i = 0; i <= N; i++) {
      g[j][i] = v3(x0 + i * cell, h[j + 1][i + 1], z0 + j * cell);
      nn[j][i] = norm(v3(h[j + 1][i] - h[j + 1][i + 2], 2 * cell,
                         h[j][i + 1] - h[j + 2][i + 1]));
      lv[j][i] = v3(pxrAt(g[j][i]), 0, 0);
    }
  for (int j = 0; j < N; j++)
    for (int i = 0; i < N; i++) {
      V A = g[j][i], B = g[j][i + 1], D = g[j + 1][i], E = g[j + 1][i + 1];
      float ty = tY(A.z);
      if (fabsf(A.x + cell / 2 - tX(A.z)) < 8 + cell / 2 &&
          ((A.z > Z_P1 - 10 - cell && A.z < Z_P1 + 8) ||
           (A.z > Z_P2 - 9 - cell && A.z < Z_P2 + 10) ||
           (A.z > 3553 - cell && A.z < 3555)) &&
          (A.y > ty + .6f || B.y > ty + .6f || D.y > ty + .6f ||
           E.y > ty + .6f) &&
          fminf(fminf(A.y, B.y), fminf(D.y, E.y)) < ty + 9.5f)
        continue;
      tri(A, B, E, nn[j][i], nn[j][i + 1], nn[j + 1][i + 1], lv[j][i],
          lv[j][i + 1], lv[j + 1][i + 1], M_TERR, 1, 1);
      tri(A, E, D, nn[j][i], nn[j + 1][i + 1], nn[j + 1][i], lv[j][i],
          lv[j + 1][i + 1], lv[j + 1][i], M_TERR, 1, 1);
    }
  if (cell > 3.1f)
    for (int e = 0; e < 4; e++)
      for (int i = 0; i < N; i++) {
        int a0 = e == 0   ? 0
                 : e == 1 ? N
                          : i,
            b0 = e < 2    ? i
                 : e == 2 ? 0
                          : N,
            a1 = e < 2 ? a0 : i + 1, b1 = e < 2 ? i + 1 : b0;
        V A = g[a0][b0], B = g[a1][b1];
        V dn_ = v3(0, -1.2f * cell, 0);
        tri(A, B, add(B, dn_), nn[a0][b0], nn[a1][b1], nn[a1][b1], lv[a0][b0],
            lv[a1][b1], lv[a1][b1], M_TERR, 1, 1);
        tri(A, add(B, dn_), add(A, dn_), nn[a0][b0], nn[a1][b1], nn[a0][b0],
            lv[a0][b0], lv[a1][b1], lv[a0][b0], M_TERR, 1, 1);
      }
}
static void quadt(float x, float z, float s) {
  float cell = s / 16;
  float d = fmaxf(path2(x, z) - s * .71f, 0);
  if (s > 400 && !visAny(v3(x, 500, z), s * .71f + 900))
    return;
  if (cell > 3.1f && d < 44 * cell) {
    float q = s / 4;
    for (int k = 0; k < 4; k++)
      quadt(x + ((k & 1) ? q : -q), z + ((k & 2) ? q : -q), s / 2);
    return;
  }
  if (!visAny(v3(x, Hq(x, z), z), s * 1.1f + 60))
    return;
  patch(x - s / 2, z - s / 2, cell);
}
static V hn(float x, float z, float e);
static void hood(float z0, float dir) {
  for (int i = -9; i < 9; i++) {
    float xa = tX(z0) + i * 1.6f, xb = xa + 1.6f, y0 = tY(z0) + 8;
    V n = v3(0, .25f, -dir);
    n = norm(n);
    float zz[5] = {2, 5, 8, 12, 17};
    for (int k = 0; k < 4; k++) {
      float za = z0 + dir * zz[k], zb_ = z0 + dir * zz[k + 1];
      float a = fmaxf(y0, Hq(xa, za)), b = fmaxf(y0, Hq(xb, za)),
            c = fmaxf(y0, Hq(xa, zb_)), d = fmaxf(y0, Hq(xb, zb_));
      V A = v3(xa, a, za), B = v3(xb, b, za), D = v3(xa, c, zb_),
        E = v3(xb, d, zb_);
      V l1 = v3(pxrAt(A), 0, 0);
      V N = hn(xa, za, 4);
      if (!k) {
        V A0 = v3(xa, y0 - 1, za), B0 = v3(xb, y0 - 1, za);
        tri(A0, B0, B, n, n, n, l1, l1, l1, M_TERR, 1, 1);
        tri(A0, B, A, n, n, n, l1, l1, l1, M_TERR, 1, 1);
      }
      tri(A, B, E, N, N, N, l1, l1, l1, M_TERR, 1, 1);
      tri(A, E, D, N, N, N, l1, l1, l1, M_TERR, 1, 1);
    }
  }
}
static void terrain() {
  quadt(0, 6144, 49152);
  if (refO.z > 6000 && refO.z < 6760)
    hood(Z_P1, 1);
}

// ---- generic blob, local coords rotate with it
static void blob(V c, float r, float sy, int seed, int m, int ob, int A, int B,
                 float rough, float rot, V axr) {
  V p[12][20], l[12][20];
  float cr = cosf(rot), sr = sinf(rot);
  for (int j = 0; j <= B; j++)
    for (int i = 0; i <= A; i++) {
      int ii = i % A;
      float th = (float)j / B * 3.1416f, ph = ii * 6.2832f / A;
      float k = 1 + rough * (h01(j == 0 || j == B ? 0 : ii, j, seed) - .5f);
      V q = v3(sinf(th) * cosf(ph) * k, cosf(th) * k, sinf(th) * sinf(ph) * k);
      l[j][i] = mul(q, r);
      V w = add(mul(q, cr),
                add(mul(cross(axr, q), sr), mul(axr, dot(axr, q) * (1 - cr))));
      w.y *= sy;
      p[j][i] = w;
    }
  for (int j = 0; j < B; j++)
    for (int i = 0; i < A; i++) {
      V a = p[j][i], b = p[j][i + 1], e = p[j + 1][i + 1], d = p[j + 1][i];
      int flat = m == M_ROCK;
      V na = norm(a), nb = norm(b), ne = norm(e), nd = norm(d);
      if (flat) {
        V f = norm(add(add(na, nb), add(ne, nd)));
        na = nb = ne = nd = f;
      }
      V q = mad(c, a, r), s = mad(c, b, r), t = mad(c, e, r), u = mad(c, d, r);
      if (j)
        tri(q, s, t, na, nb, ne, l[j][i], l[j][i + 1], l[j + 1][i + 1], m, 1,
            ob);
      if (j < B - 1)
        tri(q, t, u, na, ne, nd, l[j][i], l[j + 1][i + 1], l[j + 1][i], m, 1,
            ob);
    }
}
static void puff(V c, float r, int seed, float t) {
  if (r < .05f || !vis(c, r))
    return;
  float d = len(sub(c, C.o));
  if (d < 4)
    return;
  r = fminf(r, d * .30f);
  blob(c, r, .92f, seed, M_PUFF, 20000 + (seed & 8191), d < r * 14 ? 16 : 10,
       d < r * 14 ? 10 : 7, .30f,
       t * (.5f + h01(seed, 3, 3)) * (h01(seed, 4, 3) > .5f ? 1 : -1),
       norm(v3(h01(seed, 5, 3) - .5f, .3f, h01(seed, 6, 3) - .5f)));
}

static void tree(V p, float h, int seed, int ob, int A) {
  for (int k = 0; k < 3; k++) {
    float y0 = h * (.12f + .27f * k), y1 = h * (.55f + .225f * k),
          r = h * (.23f - .055f * k);
    for (int i = 0; i < A; i++) {
      float a = i * 6.2832f / A + seed + k, b = a + 6.2832f / A;
      V q = add(p, v3(cosf(a) * r, y0, sinf(a) * r)),
        s = add(p, v3(cosf(b) * r, y0, sinf(b) * r)), t = add(p, v3(0, y1, 0));
      V n = norm(v3(cosf((a + b) / 2), .45f, sinf((a + b) / 2)));
      tri(q, s, t, n, n, n, q, s, t, M_TREE, 1, ob);
    }
  }
}
static float clearR = 32, clearB = 40;
typedef struct {
  int a, b;
  float x, z;
  uint8_t m;
} Inst;
static Inst *IN;
static int nIN = 0, capIN = 0;
static void inst(int a, float x, float z) {
  if (nIN == capIN) {
    capIN = capIN ? capIN * 2 : 20000;
    IN = realloc(IN, capIN * sizeof(Inst));
  }
  if (nP > a) {
    IN[nIN].a = a;
    IN[nIN].b = nP;
    IN[nIN].x = x;
    IN[nIN].z = z;
    IN[nIN++].m = P[a].m;
  }
}
static void scatter() {
  float x0 = 1e9, x1 = -1e9, z0 = 1e9, z1 = -1e9;
  for (int i = 0; i < nCS; i++) {
    V o = camS[i].o;
    x0 = fminf(x0, o.x);
    x1 = fmaxf(x1, o.x);
    z0 = fminf(z0, o.z);
    z1 = fmaxf(z1, o.z);
  }
#define CELLS(R)                                                               \
  for (int b = fl((z0 - (R)) / c); b <= fl((z1 + (R)) / c); b++)               \
    for (int a = fl((x0 - (R)) / c); a <= fl((x1 + (R)) / c); a++)
  {
    float c = 9, R = 470;
    CELLS(R) {
      float x = (a + h01(a, b, 60)) * c, z = (b + h01(a, b, 61)) * c;
      if (h01(a, b, 62) > .72f)
        continue;
      float dx = fabsf(x - tX(z));
      if (dx < 8 || x < foot(z) - 40)
        continue;
      float pd = path2(x, z);
      if (pd > R)
        continue;
      V p = v3(x, 0, z);
      p.y = Hq(x, z);
      if (p.y > 70 || (z > Z_VA - 300 && z < Z_P2 && p.y < 4) || !visAny(p, 8))
        continue;
      float q = .7f + 1.3f * h01(a, b, 63);
      int k = nP;
      blob(v3(x, p.y + q * .3f, z), q, .8f, a * 31 + b, M_BUSH,
           100 + ((a * 7 + b) & 1023), pd < 150 ? 7 : 5, pd < 150 ? 5 : 4, .5f,
           0, v3(0, 1, 0));
      inst(k, x, z);
    }
  }
  {
    float c = 17, R = 2300;
    CELLS(R) {
      float x = (a + h01(a, b, 64)) * c, z = (b + h01(a, b, 65)) * c;
      float dx = x - tX(z);
      if (dx > -13 && dx < 46)
        continue;
      if (z > 3520 && z < 3610 && fabsf(dx) < 30)
        continue;
      if (n2(x / 75, z / 75, 66) < .44f)
        continue;
      if (z < 2900 || (z > 7900 && x > foot(z) - 60))
        continue;
      if (z > Z_P1 - 60 && z < Z_P1 + 40 && fabsf(dx) < 30)
        continue;
      if (z > Z_TA - 90 && z < Z_TB + 70 && h01(a, b, 68) > .16f)
        continue;
      float pd = path2(x, z);
      if (pd < clearR || pd > R)
        continue;
      V p = v3(x, 0, z);
      p.y = Hq(x, z);
      if (p.y < 8 || p.y > 520 || bowl(x, z) > .3f || !visAny(p, 25))
        continue;
      float e = 4, sl = fabsf(Hq(x + e, z) - Hq(x - e, z)) +
                        fabsf(Hq(x, z + e) - Hq(x, z - e));
      if (sl > 17)
        continue;
      int k = nP;
      tree(p, 9 + 11 * h01(a, b, 67), a + b, 2000 + ((a * 13 + b) & 2047),
           pd < 450 ? 7 : 5);
      inst(k, x, z);
    }
  }
  {
    float c = 75, R = 2400;
    CELLS(R) {
      float x = (a + h01(a, b, 70)) * c, z = (b + h01(a, b, 71)) * c;
      if (n2(x / 260, z / 260, 72) < .52f || fabsf(x - tX(z)) < 26 ||
          (clearB > 300 && x > 0 && x < refO.x + 60) || x < foot(z) - 10)
        continue;
      float pd = path2(x, z);
      if (pd < clearB || pd > R)
        continue;
      V p = v3(x, 0, z);
      p.y = Hq(x, z);
      if (p.y > 60 || !visAny(p, 30))
        continue;
      for (int k = 0; k < 4; k++) {
        float q = 2.5f + 7 * h01(a * 5 + k, b, 73);
        int k0 = nP;
        blob(v3(x + 14 * (h01(a * 5 + k, b, 74) - .5f), p.y + q * .35f + k,
                z + 14 * (h01(a * 5 + k, b, 75) - .5f)),
             q, .85f, a * 97 + b * 5 + k, M_ROCK,
             5000 + ((a * 5 + b * 11 + k) & 639), 8, 6, .45f, 0, v3(0, 1, 0));
        inst(k0, x, z);
      }
    }
  }
}

// ---- the train
#define TL 204.f
static float zN;
static int hasTrain = 1;
static float bankA = 0;
static void prof(float q, float *w, float *yt, float *yb) {
  float u = cl(q / 13.5f, 0, 1);
  *w = 1.68f * powf(fmaxf(1 - powf(1 - u, 2.5f), .0f), .60f) + .05f;
  *yt = .98f + 3.0f * powf(sinf(u * 1.5708f), 1.42f);
  *yb = .40f + .38f * (1 - u) * (1 - u);
}
static float trBlur = 0;
static void hop(float lz, float *dl, float *du, float *ro) {
  *dl = *du = *ro = 0;
  if (quA <= 0)
    return;
  int c = fl(lz / 25.5f);
  float a = quT * 7.5f + c * 1.9f;
  float h = fmaxf(0, sinf(a));
  *du = quA * .85f * h * h;
  *dl = quA * .55f * sinf(a * .63f + c);
  *ro = quA * .17f * sinf(a * .8f + c * .7f);
}
static V tp(float lz, float lx, float ly) {
  float z = zN - lz;
  float dl, du, dr;
  hop(lz, &dl, &du, &dr);
  {
    float cr = cosf(dr), sr = sinf(dr), x = lx * cr - ly * sr,
          y = lx * sr + ly * cr;
    lx = x + dl;
    ly = y + du + 1.5f * fabsf(sr);
  }
  V t = tT(z), r = norm(v3(t.z, 0, -t.x)), u = cross(t, r);
  float a = -(tX(z + 30) + tX(z - 30) - 2 * tX(z)) / 900 * 9 * bankA;
  V r2 = add(mul(r, cosf(a)), mul(u, sinf(a))),
    u2 = sub(mul(u, cosf(a)), mul(r, sinf(a)));
  return add(trk(z, 0, 0), add(mul(r2, lx), mul(u2, ly)));
}
static void train() {
  enum { A = 26 };
  static V p[160][A + 1], l[160][A + 1], n[160][A + 1];
  int ns = 0;
  float zs[160];
  for (int i = 0; i <= 20; i++)
    zs[ns++] = 13.5f * powf(i / 20.f, 1.5f);
  for (float z = 18; z < TL - 15; z += 4.2f)
    zs[ns++] = z;
  for (int i = 20; i >= 0; i--)
    zs[ns++] = TL - 13.5f * powf(i / 20.f, 1.5f);
  for (int s = 0; s < ns; s++) {
    float w, yt, yb;
    prof(fminf(zs[s], TL - zs[s]), &w, &yt, &yb);
    float ym = yb + .40f * (yt - yb);
    for (int i = 0; i <= A; i++) {
      float a = i * 6.2832f / A;
      float c = cosf(a), q = sinf(a);
      float x = w * (c < 0 ? -1 : 1) * powf(fabsf(c), .62f),
            y = q > 0 ? ym + (yt - ym) * powf(q, .80f)
                      : ym - (ym - yb) * powf(-q, .55f);
      l[s][i] = v3(x, y, zs[s]);
      p[s][i] = tp(zs[s], x, y);
    }
  }
  for (int s = 0; s < ns; s++)
    for (int i = 0; i <= A; i++) {
      int s0 = s ? s - 1 : 0, s1 = s < ns - 1 ? s + 1 : s;
      int i0 = i ? i - 1 : A - 1, i1 = i < A ? i + 1 : 1;
      V a = sub(p[s1][i], p[s0][i]), b = sub(p[s][i1], p[s][i0]);
      V m = norm(cross(b, a));
      V c = tp(zs[s], 0, l[s][i].y * .5f + .9f);
      if (dot(m, sub(p[s][i], c)) < 0)
        m = mul(m, -1);
      n[s][i] = m;
    }
  for (int s = 0; s < ns - 1; s++)
    for (int i = 0; i < A; i++) {
      tri(p[s][i], p[s][i + 1], p[s + 1][i + 1], n[s][i], n[s][i + 1],
          n[s + 1][i + 1], l[s][i], l[s][i + 1], l[s + 1][i + 1], M_TRAIN, 2,
          900);
      tri(p[s][i], p[s + 1][i + 1], p[s + 1][i], n[s][i], n[s + 1][i + 1],
          n[s + 1][i], l[s][i], l[s + 1][i + 1], l[s + 1][i], M_TRAIN, 2, 900);
    }
  for (int c = 0; c < 8; c++)
    for (int b = 0; b < 2; b++) {
      float lz = c * 25.5f + (b ? 21 : 4.5f);
      if (c == 0 && !b)
        lz = 8;
      if (c == 7 && b)
        lz = TL - 8;
      V q = tp(lz, 0, .5f);
      if (len(sub(q, C.o)) > 130 || !vis(q, 6))
        continue;
      float dl, du, dr;
      hop(lz, &dl, &du, &dr);
      tbox(zN - lz, dl, .62f + du, 1.15f, .2f, 1.9f, M_DARK, 2, 910);
      for (int e = -1; e <= 1; e += 2) {
        tbox(zN - lz, dl + e * 1.25f, .62f + du + e * dr, .09f, .13f, 1.75f,
             M_DARK, 2, 911);
        for (int k = -1; k <= 1; k += 2) {
          float zz = zN - lz + k * 1.25f;
          V o = trk(zz, dl + e * .98f, .46f + du + e * dr), t = tT(zz),
            u = v3(0, 1, 0), r = norm(cross(u, t));
          int G = 16;
          float rot = -zz / .46f;
          for (int i = 0; i < G; i++) {
            float a = i * 6.2832f / G + rot, bb = a + 6.2832f / G;
            V A0 = add(mul(t, .46f * cosf(a)), mul(u, .46f * sinf(a))),
              B0 = add(mul(t, .46f * cosf(bb)), mul(u, .46f * sinf(bb)));
            V of = mad(o, r, e * .14f);
            V nn = mul(r, e);
            int mt = (i % 8) < 2 ? M_DARK : M_WHEEL;
            tri(of, add(of, A0), add(of, B0), nn, nn, nn, A0, A0, B0, mt, 1,
                912);
            quad(add(of, A0), add(of, B0), add(o, B0), add(o, A0),
                 norm(add(A0, B0)), M_WHEEL, 2, 913);
          }
        }
      }
    }
  V st = pal(C_STEEL, 1);
  for (int c = 2; c <= 5; c += 3) {
    float lz = c * 25.5f + 5;
    V a = tp(lz, 0, 3.95f), b = tp(lz + 1.6f, 0, 4.8f),
      d = tp(lz + .2f, 0, 5.55f);
    line(a, b, .12f, st, 1.2f, 1);
    line(b, d, .12f, st, 1.2f, 1);
    line(tp(lz + .2f, -.9f, 5.55f), tp(lz + .2f, .9f, 5.55f), .1f, st, 1.2f, 1);
  }
}
// colour of the train at a local point
static V trainCol(V l, V N, int t, int *em) {
  float q = fminf(l.z, TL - l.z), ax = fabsf(l.x);
  *em = 0;
  V body = v3(.96f, .97f, 1), c = body;
  float cz = fmodf(l.z, 25.5f);
  int nose = q < 13.5f;
  if (l.y > 3.42f && !nose)
    c = v3(.10f, .24f, .88f);
  if (nose && N.y > .12f && ax < .30f + .088f * q && l.y > 1.35f)
    c = v3(.10f, .24f, .88f);
  if (l.y < .92f)
    c = v3(.20f, .19f, .40f);
  float k = cl((12.8f - q) / 8, 0, 1);
  float yc = 1.62f - .50f * k, hh = .17f + .30f * k * (1 - k) * 2.2f;
  if (q > 4.6f && fabsf(l.y - yc) < hh && N.y < .75f)
    c = k > 0 ? mix(v3(1, .24f, .08f), v3(.98f, .08f, .36f), k)
              : v3(1, .24f, .08f);
  if (q > 12 && l.y > 1.33f && l.y < 1.40f)
    c = v3(.80f, 1, .16f);
  if (q > 13.3f - (l.y - 1.95f) * 2.4f && l.y > 1.98f && l.y < 2.86f) {
    c = v3(.07f, .08f, .26f);
    float w = fmodf(l.z, 2.05f);
    if (trBlur > 0) {
      float g = h01(fl(l.y * 26), fl(l.z / 17 + l.y * 3), 78);
      if (NIGHT > .25f) {
        c = l.y > 2.10f && l.y < 2.74f ? (g < .24f  ? v3(1, .62f, .20f)
                                          : g > .8f ? v3(1, .95f, .62f)
                                                    : v3(1, .80f, .24f))
                                       : v3(.30f, .16f, .40f);
        *em = 1;
      } else
        c = g < .3f ? v3(.30f, .60f, .92f) : v3(.08f, .10f, .32f);
    } else if (cz > 4 && cz < 21.8f && w > .42f && w < 1.75f && l.y > 2.10f &&
               l.y < 2.74f) {
      if (NIGHT > .25f) {
        int d = h01(fl(l.z / 2.05f), l.x > 0, 77) < .14f;
        c = d ? v3(.40f, .22f, .52f) : v3(1, .84f, .22f);
        *em = !d;
      } else {
        c = l.y > 2.50f ? v3(.44f, .74f, .96f) : v3(.10f, .20f, .48f);
        float wz = zN - l.z;
        float g = h01(fl(l.y * 17), fl(wz / 7.5f + l.y * 2), 88);
        if (g > .70f)
          c = mix(c, v3(.86f, .90f, 1), .62f);
        else if (g < .22f)
          c = mix(c, v3(.05f, .07f, .26f), .7f);
      }
    }
  }
  if (trBlur <= 0 && !nose &&
      ((cz > 1.9f && cz < 3.1f) || (cz > 22.6f && cz < 23.8f)) && l.y > .95f &&
      l.y < 3.1f) {
    float e = cz < 10 ? cz - 1.9f : cz - 22.6f;
    if (e < .09f || e > 1.11f || l.y > 3.0f)
      c = v3(.30f, .30f, .58f);
    else if (l.y > 2.0f && l.y < 2.8f && e > .38f && e < .82f)
      c = v3(.07f, .08f, .26f);
    else
      c = body;
  }
  if (trBlur <= 0 && !nose && (cz < .32f || cz > 25.2f))
    c = v3(.14f, .12f, .30f);
  if (nose && q > 5.4f && q < 9.4f && ax < .40f + .10f * (q - 4) &&
      N.y > .25f && l.y > 1.9f) {
    c = v3(.06f, .09f, .28f);
    if (l.x > .1f && l.x < .42f)
      c = v3(.36f, .80f, 1);
  }
  if (q > 1.3f && q < 2.9f && ax > .42f && l.y > 1.12f + .05f * q &&
      l.y < 1.50f + .06f * q && N.y < .9f) {
    c = l.z < TL / 2 ? v3(1, .98f, .74f) : v3(1, .08f, .14f);
    *em = 1;
  }
  return c;
}

// ---- fixed structures
static float T0 = 0;
static float collapse0 = 1e9; // tail z reference for collapse
static float tailAt(float z, float t, float z0, float v) {
  return t - (z - (z0 - TL)) / v;
} // time since the tail passed z
static float shZ0, shV, shT;
static void structures() {
  curMv = 1;
  float cz = C.o.z;
  // rails, sleepers
  for (float z = floorf((cz - 420) / 6) * 6; z < cz + (cz > 12000 ? 2600 : 900);
       z += 6) {
    if (!vis(trk(z, 0, 0), 12))
      continue;
    if (z > Z_TA - 1 && z < Z_TB && collapse0 < 1e8 &&
        tailAt(z, shT, shZ0, shV) > .15f)
      continue;
    for (int e = -1; e <= 1; e += 2)
      tbox(z + 3, e * .75f, -.09f, .045f, .09f, 3.06f, M_RAIL, 2, 50);
  }
  if (len(camV) < 60)
    for (float z = floorf((cz - 110) / 1.2f) * 1.2f; z < cz + 190; z += 1.2f) {
      if (onbridge(z) || !vis(trk(z, 0, 0), 3))
        continue;
      tbox(z, 0, -.30f, 1.3f, .12f, .16f, M_SLP, 0, 51);
    }
  // catenary
  V st = pal(C_STEEL, 2),
    wr = NIGHT > .5f ? v3(.10f, .07f, .26f) : v3(.20f, .10f, .36f);
  for (float z = floorf((cz - 900) / 50) * 50; z < cz + 1800; z += 50) {
    if (z > Z_P1 - 20 && z < Z_P2 + 20)
      continue;
    int gal = z > Z_GA - 20 && z < Z_GB + 20;
    if (z > Z_TA - 1 && z < Z_TB && collapse0 < 1e8 &&
        tailAt(z, shT, shZ0, shV) > .1f)
      continue;
    V b = trk(z, -3.9f, -.5f), t = trk(z, -3.9f, 8);
    if (!vis(b, 70))
      continue;
    if (!gal) {
      line(b, t, .26f, st, 1.1f, 1);
      line(trk(z, -3.9f, 7.4f), trk(z, .2f, 6.9f), .12f, st, .8f, 1);
      line(trk(z, -3.9f, 6.0f), trk(z, .2f, 5.7f), .12f, st, .8f, 1);
      line(trk(z, -3.9f, 6.0f), trk(z, -.6f, 6.95f), .09f, st, .6f, 1);
    }
    for (int k = 0; k < 5; k++) {
      float a = k / 5.f, c = (k + 1) / 5.f;
      V A = trk(z + a * 50, .2f, 5.6f), B = trk(z + c * 50, .2f, 5.6f);
      line(A, B, .05f, wr, .8f, .9f);
      V D = trk(z + a * 50, .2f, 6.9f - 3.6f * a * (1 - a)),
        E = trk(z + c * 50, .2f, 6.9f - 3.6f * c * (1 - c));
      line(D, E, .05f, wr, .8f, .9f);
      if (k)
        line(A, D, .03f, wr, .4f, .8f);
    }
  }
  // concrete arch viaduct
  {
    float sp = 40;
    int n = (Z_VB - Z_VA) / sp;
    for (int i = 0; i < n; i++) {
      float z0 = Z_VA + i * sp, z1 = z0 + sp;
      if (!vis(trk(z0 + 20, 0, -40), 90))
        continue;
      int ob = 300 + i;
      for (int k = 0; k < 4; k++) {
        float z = z0 + 5 + k * 10;
        tbox(z, 0, -1.0f, 4.6f, .5f, 5.05f, M_CONC, 2, ob);
        for (int e = -1; e <= 1; e += 2)
          tbox(z, e * 4.5f, .1f, .16f, .65f, 5.05f, M_CONC, 2, ob);
      }
      for (int e = 0; e < 2; e++) {
        float z = e ? z1 : z0;
        if (e && i < n - 1)
          continue;
        V b = trk(z, 0, 0);
        float g = Hq(b.x, b.z) - 6;
        float top = tY(z) - 12;
        if (top > g) {
          float hgt = (top - g) / 2;
          V t = tT(z), r = norm(v3(t.z, 0, -t.x));
          V o = v3(b.x, (top + g) / 2, b.z);
          obox(o, mul(r, 3.1f), v3(0, hgt, 0), mul(t, 2.6f), M_CONC, 1, ob);
          obox(add(o, v3(0, hgt, 0)), mul(r, 3.9f), v3(0, .8f, 0), mul(t, 3.4f),
               M_CONC, 0, ob);
        }
      }
      int m = 10;
      for (int k = 0; k < m; k++) {
        float a = (float)k / m, b = (float)(k + 1) / m;
        float za = z0 + a * sp, zb = z0 + b * sp;
        float ya = -12 + 9.6f * sqrtf(1 - (2 * a - 1) * (2 * a - 1)),
              yb = -12 + 9.6f * sqrtf(1 - (2 * b - 1) * (2 * b - 1));
        for (int e = -1; e <= 1; e += 2) {
          V n = mul(norm(v3(tT(za).z, 0, -tT(za).x)), e);
          quad(trk(za, e * 3.1f, ya), trk(zb, e * 3.1f, yb),
               trk(zb, e * 3.1f, -1.4f), trk(za, e * 3.1f, -1.4f), n, M_CONC, 2,
               ob);
        }
        quad(trk(za, -3.1f, ya), trk(zb, -3.1f, yb), trk(zb, 3.1f, yb),
             trk(za, 3.1f, ya), norm(v3(0, -1, (a < .5f ? 1 : -1) * .5f)),
             M_CONC, 0, ob);
      }
    }
  }
  // steel trestle, falls behind the tail
  {
    float sp = 26;
    int n = (Z_TB - Z_TA) / sp;
    for (int i = 0; i < n; i++) {
      float z0 = Z_TA + i * sp, zc = z0 + sp / 2;
      if (!vis(trk(zc, 0, -40), 110))
        continue;
      float tf = collapse0 < 1e8 ? tailAt(z0 + sp, shT, shZ0, shV) - .12f -
                                       .18f * h01(i, 1, 90)
                                 : -1;
      float f = tf > 0 ? tf : 0;
      float dy = -.5f * 14 * f * f,
            ro = f * (.55f + .5f * h01(i, 2, 90)) *
                 (h01(i, 3, 90) > .35f ? 1 : -1),
            ro2 = f * .5f * (h01(i, 4, 90) - .5f);
      if (dy < -170)
        continue;
      V t = tT(zc), r = norm(v3(t.z, 0, -t.x)), u = v3(0, 1, 0);
      V t2 = add(mul(t, cosf(ro)), mul(u, sinf(ro))),
        u2 = sub(mul(u, cosf(ro)), mul(t, sinf(ro)));
      V r2 = add(mul(r, cosf(ro2)), mul(u2, sinf(ro2)));
      u2 = cross(t2, r2);
      V o = add(trk(zc, 0, -1.1f),
                v3(r.x * 8 * f * (h01(i, 5, 90) - .3f), dy, -3 * f));
      int ob = 400 + i;
      obox(o, mul(r2, 3.2f), mul(u2, .45f), mul(t2, sp / 2 + .05f), M_CONC, 2,
           ob);
      for (int e = -1; e <= 1; e += 2) {
        V s = mad(o, r2, e * 2.8f);
        obox(mad(s, u2, -4.6f), mul(r2, .22f), mul(u2, .28f), mul(t2, sp / 2),
             M_STEEL, 2, ob);
        for (int k = 0; k < 4; k++) {
          float a = -sp / 2 + k * sp / 4, b = a + sp / 4;
          V A = mad(mad(s, t2, a), u2, k & 1 ? -4.6f : 0),
            B = mad(mad(s, t2, b), u2, k & 1 ? 0 : -4.6f);
          V D = mul(sub(B, A), .5f);
          V nn = norm(cross(D, r2));
          obox(mul(add(A, B), .5f), mul(r2, .16f), mul(nn, .16f), D, M_STEEL, 2,
               ob);
        }
      }
      // tower at z0
      if (i) {
        V b = trk(z0, 0, 0);
        float g = Hq(b.x, b.z) - 3, top = tY(z0) - 6;
        if (top > g + 4) {
          float tq = f > 0 ? fmaxf(0, f - .12f) : 0;
          float lean = tq * tq * .5f * (h01(i, 6, 90) > .5f ? 1 : -1);
          float sink = -5 * tq * tq;
          int ns = fmaxf(2, (top - g) / 22);
#define TW(e, k, y)                                                            \
  add(v3(b.x, g + sink, b.z),                                                  \
      add(mul(r,                                                               \
              (e) * mx(2.6f, 2.6f + (top - g) * .13f, 1 - (y) / (top - g)) +   \
                  sinf(lean) * (y)),                                           \
          add(mul(t, (k) * 2.0f + sinf(lean * .7f) * (y) * .5f),               \
              v3(0, (y) * cosf(lean), 0))))
          for (int e = -1; e <= 1; e += 2)
            for (int k = -1; k <= 1; k += 2) {
              V A = TW(e, k, 0), B = TW(e, k, top - g);
              V D = mul(sub(B, A), .5f);
              obox(mul(add(A, B), .5f), mul(r, .55f), mul(t, .55f), D, M_STEEL,
                   1, ob + 40);
            }
          for (int j = 0; j < ns; j++) {
            float ya = (top - g) * j / ns, yb = (top - g) * (j + 1) / ns;
            for (int k = -1; k <= 1; k += 2) {
              V c = pal(C_STEEL, 1);
              if (j & 1)
                line(TW(-1, k, ya), TW(1, k, yb), .34f, c, 1, 1);
              else
                line(TW(1, k, ya), TW(-1, k, yb), .34f, c, 1, 1);
              line(TW(-1, k, yb), TW(1, k, yb), .36f, c, 1, 1);
            }
          }
        }
      }
    }
  }
  // snow gallery
  for (float z = Z_GA; z < Z_GB; z += 10) {
    if (!vis(trk(z + 5, 0, 3), 30))
      continue;
    int ob = 600 + (int)((z - Z_GA) / 10);
    tbox(z + 5, -.6f, 8.1f, 6.2f, .55f, 5.05f, M_CONC, 2, ob);
    tbox(z + 5, -6.2f, 3.4f, .6f, 4.4f, 5.05f, M_CONC, 2, ob);
    tbox(z + 5, 5.4f, 7.3f, .5f, .8f, 5.05f, M_CONC, 2, ob);
    tbox(z + 5, 5.2f, -.1f, .5f, .5f, 5.05f, M_CONC, 2, ob);
    tbox(z + 1, 5.2f, 3.5f, .45f, 3.9f, .55f, M_CONC, 1, ob);
    V a = trk(z + 5, -3.5f, 9.2f);
    blob(add(a, v3(-2, 0, 0)), 4.6f, .32f, (int)z, M_PUFF, ob, 9, 6, .3f, 0,
         v3(0, 1, 0));
  }
  // tunnel portals: ring + wing walls + dark tube
  for (int k = 0; k < 3; k++) {
    float z0 = k == 2 ? 3557.f : k ? Z_P2 : Z_P1, dir = k ? -1 : 1;
    if (!vis(trk(z0, 0, 4), 40))
      continue;
    int ob = 700 + k;
    int G = 16;
    float R = 5.6f;
    V nf = mul(tT(z0), -dir);
#define PV(a, rr) v3(cosf(a) * (rr), fmaxf(-1, 2.2f + sinf(a) * (rr)), 0)
    for (int i = 0; i < G; i++) {
      float a = -.45f + i * (3.1416f + .9f) / G,
            b = -.45f + (i + 1) * (3.1416f + .9f) / G;
      V p = PV(a, R), q = PV(b, R), P2 = PV(a, R + 1.5f), Q2 = PV(b, R + 1.5f);
      float zf = z0 - dir * 8.5f;
      quad(trk(zf, p.x, p.y), trk(zf, q.x, q.y), trk(zf, Q2.x, Q2.y),
           trk(zf, P2.x, P2.y), nf, M_CONC, 0, ob);
      V no = norm(v3(cosf((a + b) / 2), sinf((a + b) / 2), 0));
      quad(trk(zf, P2.x, P2.y), trk(zf, Q2.x, Q2.y),
           trk(z0 + dir * 8, Q2.x, Q2.y), trk(z0 + dir * 8, P2.x, P2.y), no,
           M_CONC, 2, ob);
      for (int s = 0; s < 4; s++) {
        float za = zf + dir * s * 13, zb = za + dir * 13;
        quad(trk(za, p.x, p.y), trk(zb, p.x, p.y), trk(zb, q.x, q.y),
             trk(za, q.x, q.y), mul(no, -1), s ? M_DARK : M_TUN, 2, ob);
      }
      // wing wall: from ring out to a rectangle
      float zw = z0 - dir * 5;
      V e1 = PV(a, R + .4f), e2 = PV(b, R + .4f);
      float ka = 17 / fmaxf(fabsf(cosf(a)) * 1.0f, fabsf(sinf(a)) * 1.45f),
            kb = 17 / fmaxf(fabsf(cosf(b)), fabsf(sinf(b)) * 1.45f);
      V o1 = PV(a, ka), o2 = PV(b, kb);
      quad(trk(zw, e1.x, e1.y), trk(zw, e2.x, e2.y), trk(zw, o2.x, o2.y),
           trk(zw, o1.x, o1.y), nf, M_CONC, 1, ob);
    }
    tbox(z0 - dir * 5, 0, 14.4f, 18, .8f, 1.4f, M_CONC, 0, ob);
    if (k < 2)
      tbox(z0 + dir * 4, 0, 13.6f, 17, .5f, 9.5f, M_CONC, 0, ob);
    else
      for (int e = -1; e <= 1; e += 2)
        tbox(z0 + 4, e * 12.4f, 5.5f, 5.4f, 8.4f, 8.6f, M_CONC, 1, ob);
  }
}
static void tunnel() {
  int G = 18;
  for (float z = fmaxf(Z_P1, floorf((C.o.z - 260) / 4) * 4);
       z < fminf(Z_P2, C.o.z + 900); z += 4) {
    int ring = ((int)(z / 4) % 9) == 0;
    float R = 5.5f;
    for (int i = 0; i < G; i++) {
      float a = -.5f + i * (3.1416f + 1.f) / G,
            b = -.5f + (i + 1) * (3.1416f + 1.f) / G;
      V p = v3(cosf(a) * R, 2.1f + sinf(a) * R, 0),
        q = v3(cosf(b) * R, 2.1f + sinf(b) * R, 0);
      V no = mul(norm(v3(cosf((a + b) / 2), sinf((a + b) / 2), 0)), -1);
      quad(trk(z, p.x, p.y), trk(z + 4, p.x, p.y), trk(z + 4, q.x, q.y),
           trk(z, q.x, q.y), no, ring && i > 1 && i < G - 2 ? M_LAMP : M_TUN, 2,
           ((int)(z / 4)) & 4095);
    }
    quad(trk(z, -5.6f, -.5f), trk(z + 4, -5.6f, -.5f), trk(z + 4, 5.6f, -.5f),
         trk(z, 5.6f, -.5f), v3(0, 1, 0), M_DARK, 2, 800);
  }
}

// ---- falcon
typedef struct {
  float ph, amp, fold, spread, yaw, pitch, asym, lag;
} Wing;
static Wing WG = {0, .7f, 0, .3f, 0, 0, 0, 0};
static V Bo, Br, Bu, Bf;
static V BP(V a) {
  return add(Bo, add(mul(Br, a.x), add(mul(Bu, a.y), mul(Bf, a.z))));
}

static void bq(V a, V b, V c, V d, V na, V nb, V nc, V nd, V la, V lb, V lc,
               V ld, int ob) { // quad, kept only when it faces the lens
  V n = add(add(na, nb), add(nc, nd));
  V m = mul(add(add(a, b), add(c, d)), .25f);
  if (dot(n, sub(C.o, m)) < -.25f * len(sub(C.o, m)))
    return;
  tri(a, b, c, na, nb, nc, la, lb, lc, M_BIRD, 2, ob);
  tri(a, c, d, na, nc, nd, la, lc, ld, M_BIRD, 2, ob);
}
static float crv(const float *k, int n, float t) {
  float u = cl(t, 0, 1) * (n - 1);
  int i = (int)u;
  if (i > n - 2)
    i = n - 2;
  float f = u - i;
  float a = k[i ? i - 1 : 0], b = k[i], c = k[i + 1],
        d = k[i + 2 < n ? i + 2 : n - 1];
  return b + .5f * f *
                 (c - a +
                  f * (2 * a - 5 * b + 4 * c - d + f * (3 * (b - c) + d - a)));
}
#define LG 24
static void loft(V p[][LG + 1], V l[][LG + 1], V *cen, int nr, int ob) {
  static V n[48][LG + 1];
  for (int q = 0; q < nr; q++)
    for (int i = 0; i <= LG; i++) {
      int q0 = q ? q - 1 : 0, q1 = q < nr - 1 ? q + 1 : q,
          i0 = i ? i - 1 : LG - 1, i1 = i < LG ? i + 1 : 1;
      V m = norm(cross(sub(p[q][i1], p[q][i0]), sub(p[q1][i], p[q0][i])));
      if (dot(m, sub(p[q][i], cen[q])) < 0)
        m = mul(m, -1);
      n[q][i] = m;
    }
  for (int q = 0; q < nr - 1; q++)
    for (int i = 0; i < LG; i++)
      bq(p[q][i], p[q][i + 1], p[q + 1][i + 1], p[q + 1][i], n[q][i],
         n[q][i + 1], n[q + 1][i + 1], n[q + 1][i], l[q][i], l[q][i + 1],
         l[q + 1][i + 1], l[q + 1][i], ob);
}
static V rotY(V a, float t) {
  float c = cosf(t), q = sinf(t);
  return v3(a.x * c + a.z * q, a.y, -a.x * q + a.z * c);
}
static void falcon(V o, V dir, float sc, float bank) {
  V f = norm(dir), r = norm(cross(v3(0, 1, 0), f)), u = cross(f, r);
  V r2 = add(mul(r, cosf(bank)), mul(u, sinf(bank)));
  u = sub(mul(u, cosf(bank)), mul(r, sinf(bank)));
  r = r2;
  float cp = cosf(WG.pitch), sp = sinf(WG.pitch);
  V f2 = add(mul(f, cp), mul(u, sp));
  u = sub(mul(u, cp), mul(f, sp));
  f = f2;
  Bo = o;
  Br = mul(r, sc);
  Bu = mul(u, sc);
  Bf = mul(f, sc);
  static V p[48][LG + 1], l[48][LG + 1], cen[48];
  float cy = cosf(WG.yaw), bk = .5f - .5f * cy;
  V hc = v3(sinf(WG.yaw) * .050f, .070f + .030f * bk, .400f - .050f * bk);
  // ---- one skin from tail root through chest and neck into the skull
  {
    static const float kz[10] = {-.62f, -.54f, -.44f, -.32f, -.19f,
                                 -.06f, .06f,  .16f,  .235f, .29f},
                       ky[10] = {.012f,  .010f,  .004f,  -.006f, -.018f,
                                 -.026f, -.024f, -.010f, .010f,  .030f},
                       kr[10] = {.020f, .044f, .070f, .097f, .121f,
                                 .136f, .138f, .126f, .110f, .098f};
    int nr = 0;
    for (int q = 0; q < 24; q++, nr++) {
      float t = q / 23.f;
      float z = crv(kz, 10, t), y = crv(ky, 10, t), R = crv(kr, 10, t);
      V c = v3(0, y, z);
      cen[nr] = BP(c);
      for (int i = 0; i <= LG; i++) {
        float a = i * 6.28319f / LG;
        float C1 = cosf(a), S1 = sinf(a);
        p[nr][i] = BP(add(c, v3(C1 * R * (1 - .06f * S1),
                                S1 * R * (S1 < 0 ? 1.05f : .90f), 0)));
        l[nr][i] = v3(C1, S1, z);
      }
    }
    V b0 = v3(0, .030f, .29f), b1 = v3(0, .055f, .345f);
    for (int q = 1; q <= 9; q++, nr++) {
      float w = q / 9.f, iw = 1 - w;
      V c = add(add(mul(b0, iw * iw), mul(b1, 2 * w * iw)), mul(hc, w * w));
      float R = mx(.098f, .077f, ss(0, 1, w)), tw = WG.yaw * ss(.0f, 1, w);
      cen[nr] = BP(c);
      for (int i = 0; i <= LG; i++) {
        float a = i * 6.28319f / LG;
        float C1 = cosf(a), S1 = sinf(a);
        p[nr][i] = BP(add(c, rotY(v3(C1 * R, S1 * R * .95f, 0), tw)));
        l[nr][i] = v3(C1, S1, .29f + .11f * w);
      }
    }
    loft(p, l, cen, nr, 951);
  }
#define HD(a, b, c) BP(add(hc, rotY(v3(a, b, c), WG.yaw)))
  // ---- skull: flat crown, brow, tapering to the beak
  {
    int nr = 19;
    for (int q = 0; q < nr; q++) {
      float th = q * 3.14159f / (nr - 1);
      float qz = cosf(th), R = fmaxf(sinf(th), .001f);
      cen[q] = HD(0, 0, 0);
      for (int i = 0; i <= LG; i++) {
        float a = i * 6.28319f / LG;
        float X = cosf(a) * R, Y = sinf(a) * R;
        float fr = qz > 0 ? qz * qz : 0;
        float x = X * .083f * (1 - .36f * fr),
              y = Y * (Y > 0 ? .076f : .074f) * (1 - .30f * fr) - .016f * fr,
              z = qz * (qz > 0 ? .112f : .088f);
        float br = expf(-((z - .052f) * (z - .052f) / .0006f +
                          (y - .034f) * (y - .034f) / .00016f));
        x += (X > 0 ? 1 : -1) * .0085f * br * fabsf(X);
        p[q][i] = HD(x, y, z);
        l[q][i] = v3(x / .08f, y / .08f, z / .08f);
      }
    }
    loft(p, l, cen, nr, 952);
  }
  // ---- hooked beak with cere
  {
    int nr = 12;
    for (int q = 0; q < nr; q++) {
      float t = q / (nr - 1.f);
      float R = mx(.036f, .002f, powf(t, 1.35f));
      float z = .078f + .074f * sinf(t * 1.50f),
            y = -.006f - .058f * t * t * t - .006f * t;
      float an = 1.25f * t * t;
      V c = v3(0, y, z);
      cen[q] = HD(0, y, z);
      for (int i = 0; i <= LG; i++) {
        float a = i * 6.28319f / LG;
        float X = cosf(a) * R * .72f,
              Y = sinf(a) * R * (sinf(a) < 0 ? .80f : .95f);
        p[q][i] = HD(X, y + Y * cosf(an), z + Y * sinf(an));
        l[q][i] = v3(cosf(a), sinf(a), t);
      }
    }
    loft(p, l, cen, nr, 955);
  }
  // ---- eyes: yellow ring, large dark eye, one glint
  for (int e = -1; e <= 1; e += 2) {
    V n0 = norm(v3(e * .90f, .10f, .40f)), t1 = norm(cross(v3(0, 1, 0), n0)),
      t2 = cross(n0, t1);
    V ec = v3(e * .0655f, .014f, .048f);
    V N = norm(sub(HD(n0.x, n0.y, n0.z), HD(0, 0, 0)));
    static const float rr[4] = {.0255f, .0200f, .0140f, .0001f},
                       hh[4] = {.000f, .0035f, .0050f, .0058f};
    for (int q = 0; q < 3; q++)
      for (int i = 0; i < 14; i++) {
        float a0 = i * .448799f, a1 = a0 + .448799f;
#define EY(q_, a_)                                                             \
  ({                                                                           \
    V w = add(ec, add(mul(n0, hh[q_] + .002f),                                 \
                      add(mul(t1, cosf(a_) * rr[q_]),                          \
                          mul(t2, sinf(a_) * rr[q_] * .93f))));                \
    HD(w.x, w.y, w.z);                                                         \
  })
        V l0 = v3(q, 0, 0);
        bq(EY(q, a0), EY(q, a1), EY(q + 1, a1), EY(q + 1, a0), N, N, N, N, l0,
           l0, l0, l0, 956);
      }
    V gc =
        add(ec, add(mul(n0, .0088f), add(mul(t1, e * .005f), mul(t2, .0085f))));
    V gl2 = v3(9, 0, 0);
    V A = HD(gc.x, gc.y + .0042f, gc.z),
      B = HD(gc.x + t1.x * .004f, gc.y, gc.z + t1.z * .004f),
      D = HD(gc.x, gc.y - .0038f, gc.z),
      E = HD(gc.x - t1.x * .004f, gc.y, gc.z - t1.z * .004f);
    bq(A, B, D, E, N, N, N, N, gl2, gl2, gl2, gl2, 956);
  }
  // ---- wings: one continuous feathered surface over shoulder, elbow, wrist
  // and hand
  enum { NF = 22, SB = 5, NS_ = NF * SB, NV = 10 };
  static V top[NS_ + 1][NV + 1], bot[NS_ + 1][NV + 1], nn_[NS_ + 1][NV + 1],
      lw[NS_ + 1][NV + 1];
  for (int e = -1; e <= 1; e += 2) {
    float ph = WG.ph + (e > 0 ? WG.asym : 0), A = WG.amp;
    float up = cl(cosf(ph), -1, 1);
    float fold = cl(WG.fold + .42f * A * powf(.5f + .5f * up, 1.6f), 0, 1);
    float t1 = A * 1.05f * sinf(ph) + .12f,
          t2 = A * 1.05f * sinf(ph - .50f) - .02f,
          t3 = A * 1.12f * sinf(ph - 1.00f) - .10f * A;
    float s1 = .30f + .75f * fold, s2 = .42f + .55f * fold,
          s3 = .10f + 1.05f * fold;
#define WD(t_, sw) v3(e *cosf(t_) * cosf(sw), sinf(t_) * cosf(sw), sinf(sw))
    V p0 = v3(e * .070f, .040f, .200f), p1 = mad(p0, WD(t1, -s1), .21f),
      p2 = mad(p1, WD(t2, s2), .30f), p3 = mad(p2, WD(t3, -s3), .19f);
    V pc = add(mul(add(p0, p2), .5f),
               v3(0, .5f * (p1.y - .5f * (p0.y + p2.y)), .030f));
    pc.x = .5f * (pc.x + p1.x);
    float bend = .50f * A * cosf(ph - 1.3f) + WG.lag;
    for (int a = 0; a <= NS_; a++) {
      float q = (float)a / NS_, fi = q * NF;
      const float K = .53f;
      float g = q < K ? q / K : 1, h = q < K ? 0 : (q - K) / (1 - K);
      V R;
      if (q < K)
        R = add(add(mul(p0, (1 - g) * (1 - g)), mul(pc, 2 * g * (1 - g))),
                mul(p2, g * g));
      else {
        V cc = add(p2, mul(sub(p2, pc), .10f));
        float ih = 1 - h;
        R = add(add(mul(p2, ih * ih), mul(mix(cc, p3, .45f), 2 * h * ih)),
                mul(p3, h * h));
      }
      float tt = q < K ? mx(t1, t2, ss(.1f, 1, g)) : mx(t2, t3, ss(0, .55f, h));
      V U = v3(-e * sinf(tt), cosf(tt), 0), OUT = v3(e * cosf(tt), sinf(tt), 0);
      float an = q < K ? mx(.02f, .34f, powf(g, 1.6f))
                       : mx(.34f, 1.47f, powf(h, .88f));
      an *= 1 - .62f * fold * (q < K ? .5f : .5f + .5f * ss(0, .4f, h));
      float swp = q < K ? 0 : .55f * fold * h;
      (void)swp;
      V D = norm(add(mul(OUT, sinf(an)), v3(0, 0, -cosf(an))));
      float L = q < K ? mx(.43f, .47f, g) : .47f + .30f * powf(h, 1.15f);
      float ff = fi - fl(fi);
      if (a == NS_)
        ff = 1;
      float ed = (2 * ff - 1);
      ed *= ed;
      ed *= ed;
      float notch = q < K ? .030f : mx(.030f, .105f, ss(.35f, 1, h));
      L *= 1 - notch * ed;
      for (int b = 0; b <= NV; b++) {
        float v = powf((float)b / NV, 1.25f);
        float thk = (.026f * (1 - .72f * q)) *
                    (v < .10f ? sqrtf(v / .10f) : powf((1 - v) / .90f, 1.7f));
        float cam = .040f * 4 * v * (1 - v) * (1 - .6f * q);
        V P_ = mad(mad(R, D, L * v), U,
                   cam * L * 1.3f -
                       bend * (q < K ? .18f : .18f + .62f * h) * L * v * v);
        top[a][b] = BP(mad(P_, U, thk));
        bot[a][b] = BP(mad(P_, U, -thk * .55f));
        lw[a][b] = v3(v, fi, h);
      }
    }
    for (int side = 0; side < 2; side++) {
      V(*G)[NV + 1] = side ? bot : top;
      for (int a = 0; a <= NS_; a++)
        for (int b = 0; b <= NV; b++) {
          int a0 = a > 2 ? a - 3 : 0, a1 = a < NS_ - 2 ? a + 3 : NS_,
              b0 = b ? b - 1 : 0, b1 = b < NV ? b + 1 : NV;
          V m = norm(cross(sub(G[a1][b], G[a0][b]), sub(G[a][b1], G[a][b0])));
          nn_[a][b] = mul(m, (e > 0 ? 1.f : -1.f) * (side ? -1 : 1));
        }
      float sg = 0;
      {
        V c1 = nn_[NS_ / 3][NV / 2];
        sg = dot(c1, u) * (side ? -1 : 1);
        V U2 = v3(-e * sinf(t2), cosf(t2), 0);
        V w = norm(add(mul(r, U2.x), add(mul(u, U2.y), mul(f, U2.z))));
        sg = dot(c1, w) * (side ? -1 : 1);
      }
      if (sg < 0)
        for (int a = 0; a <= NS_; a++)
          for (int b = 0; b <= NV; b++)
            nn_[a][b] = mul(nn_[a][b], -1);
      for (int a = 0; a < NS_; a++)
        for (int b = 0; b < NV; b++) {
          V fn =
              norm(cross(sub(G[a + 1][b], G[a][b]), sub(G[a][b + 1], G[a][b])));
          if (dot(fn, nn_[a][b]) < 0)
            fn = mul(fn, -1);
          if (dot(fn, sub(C.o, G[a][b])) <= 0)
            continue;
          V la = lw[a][b], lb = lw[a + 1][b], lc = lw[a + 1][b + 1],
            ld = lw[a][b + 1];
          tri(G[a][b], G[a + 1][b], G[a + 1][b + 1], nn_[a][b], nn_[a + 1][b],
              nn_[a + 1][b + 1], la, lb, lc, M_BIRD, 2, side ? 954 : 953);
          tri(G[a][b], G[a + 1][b + 1], G[a][b + 1], nn_[a][b],
              nn_[a + 1][b + 1], nn_[a][b + 1], la, lc, ld, M_BIRD, 2,
              side ? 954 : 953);
        }
    }
  }
  // ---- tail: twelve feathers in one fan
  {
    enum { TF = 12, TS = TF * 4, TV = 6 };
    static V g[TS + 1][TV + 1], lt[TS + 1][TV + 1];
    float sprd = mx(.09f, .58f, WG.spread),
          bob = .07f * sinf(WG.ph - 1.5f) * WG.amp;
    for (int a = 0; a <= TS; a++) {
      float q = 2.f * a / TS - 1, fi = (float)a / 4;
      float ff = fi - fl(fi);
      float ed = (2 * ff - 1);
      ed *= ed;
      float an = q * sprd, L = (.43f - .045f * q * q) * (1 - .020f * ed);
      for (int b = 0; b <= TV; b++) {
        float v = (float)b / TV;
        g[a][b] = BP(v3(q * .038f + sinf(an) * L * v,
                        .012f - .016f * q * q - bob * v * v,
                        -.52f - cosf(an) * L * v));
        lt[a][b] = v3(v, fi, 0);
      }
    }
    for (int a = 0; a < TS; a++)
      for (int b = 0; b < TV; b++) {
        V n = norm(cross(sub(g[a + 1][b], g[a][b]), sub(g[a][b + 1], g[a][b])));
        if (dot(n, u) < 0)
          n = mul(n, -1);
        int bt = dot(n, sub(C.o, g[a][b])) < 0;
        if (bt)
          n = mul(n, -1);
        tri(g[a][b], g[a + 1][b], g[a + 1][b + 1], n, n, n, lt[a][b],
            lt[a + 1][b], lt[a + 1][b + 1], M_BIRD, 2, bt ? 958 : 957);
        tri(g[a][b], g[a + 1][b + 1], g[a][b + 1], n, n, n, lt[a][b],
            lt[a + 1][b + 1], lt[a][b + 1], M_BIRD, 2, bt ? 958 : 957);
      }
  }
  // ---- feet tucked under the tail
  for (int e = -1; e <= 1; e += 2) {
    int nr = 7;
    for (int q = 0; q < nr; q++) {
      float t = q / (nr - 1.f);
      float R = .019f * sqrtf(fmaxf(0, 1 - powf(fabsf(2 * t - 1), 3))) + .001f;
      V c = v3(e * (.036f - .006f * t), -.078f + .030f * t, -.36f - .17f * t);
      cen[q] = BP(c);
      for (int i = 0; i <= LG; i++) {
        float a = i * 6.28319f / LG;
        p[q][i] = BP(add(c, v3(cosf(a) * R, sinf(a) * R, 0)));
        l[q][i] = v3(t, 0, 0);
      }
    }
    loft(p, l, cen, nr, 959);
  }
}
// living flight: bursts of flapping, glides, wobble, gusts that knock it off
// line
static float gustT = -9, flutter = 0;
static float sw(float t, float f, float p) {
  return .60f * sinf(6.2832f * f * t + p) +
         .40f * sinf(6.2832f * f * 1.618f * t + p * 2.3f + 1);
}
static float gs(float x, float w) { return expf(-(x / w) * (x / w)); }
static void flight(float t, V *p, float *bank, float rate, float wob) {
  rate = 6.6f + .21f * rate; // about 1.4 to 1.7 beats a second
  float k = t - gustT, g = gs(k - .25f, .34f), g2 = gs(k - .95f, .55f);
  float a = rate * t + .55f * sinf(1.7f * t + .6f) +
            1.6f * tanhf((k - .9f) / .6f) * (gustT > -5);
  float gl_ =
      ss(-.05f, .95f,
         sw(t, .17f, 1.1f)); // long, eased changes between flapping and gliding
  a += .24f * sinf(a + .5f); // quicker downstroke, softer recovery
  WG.ph = a;
  WG.amp = mx(.80f, .13f, gl_ * (1 - g2)) + .20f * g2 + .05f * sw(t, .4f, 2) +
           .12f * flutter;
  WG.fold = cl(.12f + .12f * gl_ + .42f * g + .04f * sw(t, .3f, 3), 0, 1);
  WG.spread =
      cl(.34f + .16f * sw(t, .25f, 4) + .45f * g2 + .4f * flutter, 0, 1);
  WG.pitch = .06f * sw(t, .28f, 5) - .30f * g + .30f * g2 + .22f * flutter;
  WG.asym = .07f * sw(t, .33f, 6) + .28f * g;
  WG.lag = .10f;
#define TX_(q) (wob * (.95f * sw((q), .21f, .4f) + .10f * sw((q), .62f, 2.2f)))
  float w1 = 6.2832f * .21f;
  float ax = -wob * .95f *
             (.60f * w1 * w1 * sinf(w1 * t + .4f) +
              .40f * w1 * w1 * 2.618f * sinf(w1 * 1.618f * t + 1.92f));
  *p = add(*p, v3(TX_(t) + 1.1f * g - .2f * g2,
                  wob * .55f * sw(t, .19f, 3.1f) - 1.1f * g2 + .3f * g -
                      .085f * WG.amp * sinf(a - 1.2f),
                  wob * .8f * sw(t, .13f, 5) - 1.3f * g));
  *bank += cl(-ax * .13f, -.6f, .6f) + .62f * g - .22f * g2;
}

// ------------------------------------------------ raster
static float *zb;
static uint32_t *idb;
static uint8_t *grp;
static V *col;
static void rtri(V *q, uint32_t id) {
  float x[3], y[3], w[3];
  for (int i = 0; i < 3; i++) {
    w[i] = 1 / q[i].z;
    x[i] = C.cx + q[i].x * C.f * w[i];
    y[i] = C.cy - q[i].y * C.f * w[i];
  }
  float A = (x[1] - x[0]) * (y[2] - y[0]) - (x[2] - x[0]) * (y[1] - y[0]);
  if (fabsf(A) < 1e-6f)
    return;
  float ax = fminf(x[0], fminf(x[1], x[2])),
        Mx = fmaxf(x[0], fmaxf(x[1], x[2])),
        my = fminf(y[0], fminf(y[1], y[2])),
        My = fmaxf(y[0], fmaxf(y[1], y[2]));
  if (Mx < 0 || My < 0 || ax > W || my > H)
    return;
  int y0 = (int)ceilf(fmaxf(my, 0) - .5f),
      y1 = (int)floorf(fminf(My, H - .01f) - .5f);
  if (y0 < 0)
    y0 = 0;
  float iA = 1 / A;
  float gx = ((w[1] - w[0]) * (y[2] - y[0]) - (w[2] - w[0]) * (y[1] - y[0])) *
             iA,
        gy = ((w[2] - w[0]) * (x[1] - x[0]) - (w[1] - w[0]) * (x[2] - x[0])) *
             iA;
  for (int Y = y0; Y <= y1; Y++) {
    float py = Y + .5f, lo = 1e9, hi = -1e9;
    for (int i = 0; i < 3; i++) {
      int j = (i + 1) % 3;
      float a = y[i], c = y[j];
      if ((a <= py && c > py) || (c <= py && a > py)) {
        float X = x[i] + (py - a) / (c - a) * (x[j] - x[i]);
        if (X < lo)
          lo = X;
        if (X > hi)
          hi = X;
      }
    }
    if (hi < lo)
      continue;
    int X0 = (int)ceilf(fmaxf(lo, 0) - .5f),
        X1 = (int)ceilf(fminf(hi, W) - .5f) - 1;
    if (X0 < 0)
      X0 = 0;
    float z = w[0] + gx * (X0 + .5f - x[0]) + gy * (py - y[0]);
    float *zp = zb + (size_t)Y * W;
    uint32_t *ip = idb + (size_t)Y * W;
    for (int X = X0; X <= X1; X++, z += gx)
      if (z > zp[X]) {
        zp[X] = z;
        ip[X] = id;
      }
  }
}
#define NEAR .25f
static void raster() {
  memset(zb, 0, 4ul * W * H);
  memset(idb, 0, 4ul * W * H);
  float tx = C.cx / C.f, ty = C.cy / C.f;
  for (int i = 0; i < nP; i++) {
    Prim *p = &P[i];
    if (p->m == M_SKY)
      continue;
    V q[4], c[3];
    int in = 0;
    for (int k = 0; k < 3; k++) {
      c[k] = tocam(p->p[k]);
      in += c[k].z > NEAR;
    }
    if (!in)
      continue;
    if ((c[0].x > c[0].z * tx && c[1].x > c[1].z * tx &&
         c[2].x > c[2].z * tx) ||
        (-c[0].x > c[0].z * tx && -c[1].x > c[1].z * tx &&
         -c[2].x > c[2].z * tx) ||
        (c[0].y > c[0].z * ty && c[1].y > c[1].z * ty &&
         c[2].y > c[2].z * ty) ||
        (-c[0].y > c[0].z * ty && -c[1].y > c[1].z * ty &&
         -c[2].y > c[2].z * ty))
      continue;
    if (in == 3) {
      rtri(c, i + 1);
      continue;
    }
    int n = 0;
    for (int k = 0; k < 3; k++) {
      V a = c[k], d = c[(k + 1) % 3];
      if (a.z > NEAR)
        q[n++] = a;
      if ((a.z > NEAR) != (d.z > NEAR)) {
        float t = (NEAR - a.z) / (d.z - a.z);
        V m = mix(a, d, t);
        m.z = NEAR;
        q[n++] = m;
      }
    }
    rtri(q, i + 1);
    if (n == 4) {
      V r[3] = {q[0], q[2], q[3]};
      rtri(r, i + 1);
    }
  }
}
// moving shadow map around a focus
#define SM 2048
#define SB_ 4096
static float *smB;
static V bSR, bSU, bc;
static float bse = 900;
static int bon = 0;
static float shNl = .5f;
static float *sm;
static V SR, SU, smc;
static float sme = 230;
static int smon = 1;
static float *smT;
static int smN = SM;
static void smproj(V p, float *x, float *y, float *d) {
  V q = sub(p, smc);
  *x = (dot(q, SR) / sme + 1) * smN * .5f;
  *y = (dot(q, SU) / sme + 1) * smN * .5f;
  *d = dot(q, SUN_);
}
static void smtri(V a, V b, V c) {
  float x[3], y[3], d[3];
  smproj(a, x, y, d);
  smproj(b, x + 1, y + 1, d + 1);
  smproj(c, x + 2, y + 2, d + 2);
  float Mx = fmaxf(x[0], fmaxf(x[1], x[2])),
        ax = fminf(x[0], fminf(x[1], x[2])),
        My = fmaxf(y[0], fmaxf(y[1], y[2])),
        my = fminf(y[0], fminf(y[1], y[2]));
  if (Mx < 0 || My < 0 || ax >= smN || my >= smN)
    return;
  float A = (x[1] - x[0]) * (y[2] - y[0]) - (x[2] - x[0]) * (y[1] - y[0]);
  if (fabsf(A) < 1e-6f)
    return;
  for (int Y = fmaxf(0, my); Y <= My && Y < smN; Y++)
    for (int X = fmaxf(0, ax); X <= Mx && X < smN; X++) {
      float px = X + .5f, py = Y + .5f,
            w1 =
                ((px - x[0]) * (y[2] - y[0]) - (x[2] - x[0]) * (py - y[0])) / A,
            w2 =
                ((x[1] - x[0]) * (py - y[0]) - (px - x[0]) * (y[1] - y[0])) / A;
      if (w1 < -.01f || w2 < -.01f || w1 + w2 > 1.01f)
        continue;
      float D = d[0] + w1 * (d[1] - d[0]) + w2 * (d[2] - d[0]);
      float *q = &smT[(size_t)Y * smN + X];
      if (D > *q)
        *q = D;
    }
}
static int dynStruct = 0;
static void smaxes(V foc) {
  SR = norm(cross(v3(0, 1, 0), SUN_));
  SU = norm(cross(SUN_, SR));
  if (SU.y < 0)
    SU = mul(SU, -1);
  float tx = 2 * sme / smN;
  float a = floorf(dot(foc, SR) / tx) * tx, b = floorf(dot(foc, SU) / tx) * tx;
  smc = add(add(mul(SR, a), mul(SU, b)), mul(SUN_, dot(foc, SUN_)));
  for (size_t i = 0; i < (size_t)smN * smN; i++)
    smT[i] = -1e9;
}
static void smlines(float R, V foc) {
  for (int i = 0; i < nL; i++)
    if (L[i].w > .2f && L[i].al >= 1) {
      V s_ = mul(norm(cross(sub(L[i].b, L[i].a), SUN_)), L[i].w * .5f + .1f);
      if (len(sub(L[i].a, foc)) > R)
        continue;
      smtri(add(L[i].a, s_), sub(L[i].a, s_), add(L[i].b, s_));
      smtri(sub(L[i].a, s_), sub(L[i].b, s_), add(L[i].b, s_));
    }
}
static void shadowmap(V foc) {
  smT = sm;
  smN = SM;
  smaxes(foc);
  for (int i = nStat; i < nP; i++) {
    Prim *p = &P[i];
    if (p->m == M_SKY)
      continue;
    if (!dynStruct && p->m != M_TRAIN && !(p->ob >= 900 && p->ob <= 999))
      continue;
    if (fabsf(p->p[0].x - foc.x) > sme * 2.4f ||
        fabsf(p->p[0].z - foc.z) > sme * 2)
      continue;
    smtri(p->p[0], p->p[1], p->p[2]);
  }
  if (dynStruct)
    smlines(sme * 2, foc);
}
static void shadowbig(V foc) {
  float k = sme;
  sme = bse;
  smT = smB;
  smN = SB_;
  smaxes(foc);
  bSR = SR;
  bSU = SU;
  bc = smc;
  for (int i = 0; i < nP; i++) {
    Prim *p = &P[i];
    if (p->m == M_SKY)
      continue;
    smtri(p->p[0], p->p[1], p->p[2]);
  }
  smlines(bse * 2, foc);
  sme = k;
  smT = sm;
  smN = SM;
  bon = 1;
}
static int shadowed(V p, float bias) {
  if (!smon)
    return 0;
  float x, y, d;
  if (bon) {
    V q = sub(p, bc);
    x = (dot(q, bSR) / bse + 1) * SB_ * .5f;
    y = (dot(q, bSU) / bse + 1) * SB_ * .5f;
    d = dot(q, SUN_);
    if (x > 1 && y > 1 && x < SB_ - 1 && y < SB_ - 1 &&
        smB[(size_t)y * SB_ + (size_t)x] >
            d + bias + .9f * bse / SB_ * 2 / fmaxf(shNl, .12f))
      return 1;
  }
  smproj(p, &x, &y, &d);
  if (x < 1 || y < 1 || x >= SM - 1 || y >= SM - 1)
    return 0;
  return sm[(int)y * SM + (int)x] > d + bias;
}

// ------------------------------------------------ ink
static int boil, tunl = 0;
static float headl = 0;
static int hlSoft = 0, hlOcc = 0;
static float mvT = 0;
static V headP, headD;
static float st(float s, float t, float nib, float ln, int seed, float *tc,
                float *jit, int *gap) {
  float a = t / nib + .10f * sinf(s / (nib * 8) + seed);
  int r = fl(a);
  float f = a - r;
  float hr = h01(r, seed, 3);
  float b = s / (nib * ln) + hr * 9 + (f - .5f) * (f - .5f) * 1.6f / ln;
  int g = fl(b);
  float e = b - g;
  float l = .95f + .10f * h01(r, g, seed);
  if (f < .09f)
    l *= 1.06f;
  else if (f < .17f)
    l *= .93f;
  *gap = (f > .90f && h01(r, g, seed + 2) < .15f && e > .1f && e < .85f);
  l *= 1 + .05f * (h01((int)(f * 9), r, seed + 5) - .5f);
  *tc = ((r + .5f) - a) * nib;
  *jit = (h01(r, g, seed + 9) - .5f) * nib;
  return l;
}
static inline void warp(int x, int y, int *X, int *Y) {
  static int k = 0;
  if (!k)
    k = (int)(4 / S * 4096);
  int u = ((long)x * k) >> 12, v = ((long)y * k) >> 12;
  int o = boil * 692;
  float a = NT(gl, u * 3 + o, v * 3 + 37) * .85f + NT(gm, u + o, v + 91) * .4f,
        b = NT(gl, u * 3 + 211, v * 3 + o) * .85f + NT(gm, u + 77, v + o) * .4f;
  int p = x + (int)(a * S * .55f), q = y + (int)(b * S * .55f);
  *X = p < 0 ? 0 : p >= W ? W - 1 : p;
  *Y = q < 0 ? 0 : q >= H ? H - 1 : q;
}
static float dn(V d, float k, int s) {
  return n2(d.x * k + d.y * k * .7f + 31, d.z * k - d.y * k * .5f + 17, s);
}
static int starson = 1;
static float sunR = .045f;
static int cloudson = 1;
static V skyCol(V d, float jit) {
  float el = asinf(cl(d.y, -1, 1));
  float e = el + jit * .5f + .05f * (dn(d, 3, 84) - .5f);
  static const float th[6] = {.035f, .085f, .16f, .27f, .42f, .62f};
  int b = 0;
  while (b < 6 && e > th[b])
    b++;
  V c = viv(mix(SKY[La][b], SKY[Lb][b], Lf));
  float sd = acosf(cl(dot(d, SUN_), -1, 1)) + jit * .6f;
  float day = 1 - NIGHT;
  if (day > .5f) {
    if (sd < .10f)
      c = v3(1, .97f, .62f);
    else if (sd < .20f)
      c = v3(1, .86f, .25f);
    else if (sd < .34f)
      c = v3(1, .70f, .14f);
    else if (sd < .46f)
      c = LK > 1.5f ? v3(1, .86f, .46f) : v3(1, .50f, .30f);
  } else if (sd < .12f)
    c = mix(c, v3(.62f, .66f, 1), .75f);
  else if (sd < .22f)
    c = mix(c, v3(.45f, .45f, .95f), .45f);
  float u = dn(v3(d.x, 0, d.z), 2.2f, 81);
  float q =
      n2((e * 8 + u * 1.9f + d.x * 1.2f) * 1.7f, d.z * 1.3f + d.x * 1.5f + 9,
         82) *
          .62f +
      n2((e * 9 + u * 1.6f + d.x * 1.2f) * 4.6f, d.z * 2.f + 4, 83) * .38f +
      jit * .4f;
  if (cloudson && q > .62f && e > .04f && sd > .12f) {
    V cc = day > .5f ? (LK > 1.5f ? v3(1, .98f, .92f) : v3(1, .72f, .62f))
                     : v3(.44f, .36f, .88f);
    V c2 = day > .5f ? (LK > 1.5f ? v3(.80f, .90f, 1) : v3(1, .50f, .60f))
                     : v3(.32f, .26f, .80f);
    c = q > .70f ? cc : c2;
  }
  return c;
}
#define SKN 36
#define SKG 9
static float skyst(float s, float t, float nib, float *tc, float *jit,
                   int *gap) {
  float P_ = 6.2832f * .98511f;
  float a = t / nib + .10f * sinf(s / P_ * 6.2832f * 4);
  int R = fl(a);
  float f = a - R;
  int r = ((R % SKN) + SKN) % SKN;
  float hr = h01(r, 5, 3),
        b = s / P_ * SKG + hr * 9 +
            (nib * SKG / P_) * ((h01(r, 6, 3) - .5f) * 1.4f * (f - .5f) +
                                1.3f * (f - .5f) * (f - .5f));
  int G = fl(b);
  float e = b - G;
  int g = ((G % SKG) + SKG) % SKG;
  float l = .96f + .08f * h01(r, g, 5);
  if (f < .08f)
    l *= 1.05f;
  else if (f < .16f)
    l *= .94f;
  *gap = f > .91f && h01(r, g, 8) < .14f && e > .15f && e < .75f;
  l *= 1 + .05f * (h01((int)(f * 9), r, 10) - .5f);
  *tc = ((R + .5f) - a) * nib;
  *jit = (h01(r, g, 14) - .5f) * nib;
  return l;
}
static inline float zc(int k) {
  return k ? (Z_TA + Z_TB) / 2 : (Z_VA + Z_VB) / 2;
}
static int tclass(V p, V N) {
  float dx = fabsf(p.x - tX(p.z));
  if (dx < 3.6f && fabsf(p.y - tY(p.z)) < 1.6f)
    return C_BALL;
  float d = foot(p.z) - p.x;
  for (int k = 0; k < 2; k++)
    if (fabsf(p.z - gorgeC(p.x, k)) < (k ? 11 : 16) &&
        p.y < 12 + fmaxf(0, (d - 190) * .45f))
      return C_RIVER;
  float sn = n2(p.x / 85, p.z / 85, 58) - .5f +
             .6f * (n2(p.x / 24, p.z / 24, 59) - .5f);
  if (bowl(p.x, p.z) > .45f + .3f * (n2(p.x / 18, p.z / 18, 97) - .5f))
    return C_SNOW;
  if (d < 30 && p.y < 42)
    return n2(p.x / 58, p.z / 90, 57) > .42f ? C_SAGE : C_SCRUB;
  float q = (p.y - 330) / 420 + (N.y - .70f) * 2.6f + sn * .9f +
            (p.z > 4100 && p.z < 7000 ? .55f : 0);
  if (q > 0 && N.y > .36f)
    return C_SNOW;
  if (p.y < 330 && N.y > .72f && sn > -.05f)
    return C_SCRUB;
  return C_ROCK;
}
static inline int tone(float nl, int sh, float y, float jn) {
  if (y < sunline + jn * 70)
    return nl > .45f ? 1 : 2;
  if (sh)
    return 2;
  return nl > .36f ? 0 : nl > .06f ? 1 : 2;
}
static int avPassed(float x, float z);
static float avT = 0;
static int avOn = 0;
static V shade(int m, V Pw, V l, V N, float dist, int ob, int sh, float nl,
               float jn, int *nohaze) {
  V c;
  int t =
      tone(nl, sh,
           Pw.y - (sunline > 0 ? 260 * (n2(Pw.x / 210, Pw.z / 210, 93) - .5f) +
                                     90 * (n2(Pw.x / 50, Pw.z / 50, 94) - .5f)
                               : 0),
           jn);
  *nohaze = 0;
  int em = 0;
  switch (m) {
  case M_TERR: {
    int k = tclass(Pw, N);
    if (avOn && k != C_RIVER && avPassed(Pw.x, Pw.z)) {
      t = nl > .30f ? 0 : nl > -.05f ? 1 : 2;
      c = pal(C_SNOW, t);
      float g = n2(Pw.x / 9, Pw.z / 6, 107) * .6f +
                n2(Pw.x / 3.5f, Pw.z / 3, 108) * .4f;
      if (g > .56f)
        c = mix(c, pal(C_SNOW, t < 2 ? t + 1 : 2), .6f);
      break;
    }
    c = pal(k, t);
    if (k == C_ROCK && n2(Pw.y / 26 + Pw.x / 90, Pw.z / 60, 68) > .66f)
      c = mix(c, pal(C_ROCK, t < 2 ? t + 1 : 2), .55f);
    if (k == C_ROCK && dist < 650) {
      float g = n2(Pw.x / 11 + Pw.y / 19, Pw.z / 11 - Pw.y / 23, 98);
      if (g > .64f)
        c = mix(c, pal(C_ROCK, t < 2 ? t + 1 : 2), .8f);
      else if (g < .27f && Pw.z > 4000 && N.y > .45f)
        c = pal(C_SNOW, t);
      else if (g < .36f)
        c = mul(c, 1.10f);
    }
    if (k == C_ROCK && dist < 170 && Pw.z > Z_P1 - 120 && Pw.z < Z_P2 + 120) {
      float g = n2(Pw.x / 4.2f + Pw.y / 7, Pw.z / 4.2f - Pw.y / 6, 103);
      if (g > .62f)
        c = mix(c, pal(C_ROCK, 2), .55f);
      else if (g < .30f)
        c = pal(C_SNOW, t);
    }
    if (k == C_SNOW && t == 2 && dist < 260 &&
        n2(Pw.x / 19, Pw.z / 6 + Pw.x / 30, 104) > .60f)
      c = mix(c, pal(C_SNOW, 1), .35f);
    if (k == C_SNOW && dist < 420 &&
        n2(Pw.x / 7 + Pw.y / 3, Pw.z / 26, 99) > .70f)
      c = mix(c, pal(C_SNOW, t < 2 ? t + 1 : 2), .45f);
    if (k == C_SAGE && n2(Pw.x / 14, Pw.z / 22, 69) > .62f)
      c = mix(c, pal(C_BUSH, t), .7f);
    break;
  }
  case M_TRAIN:
    c = trainCol(l, N, t, &em);
    if (!em)
      c = mv(c, tmul(t));
    else
      *nohaze = 1;
    break;
  case M_CONC:
    c = pal(C_CONC, t);
    break;
  case M_STEEL:
    c = mix(pal(C_STEEL, t), mv(v3(1, .30f, .20f), tmul(t)), .55f);
    break;
  case M_RAIL:
    c = N.y > .5f ? pal(C_STEEL, 0) : pal(C_STEEL, 2);
    break;
  case M_SLP:
    c = pal(C_CONC, t < 1 ? 1 : t);
    break;
  case M_PUFF:
    t = nl > .30f ? 0 : nl > -.12f ? 1 : 2;
    if (Pw.y < sunline)
      t = t < 2 ? t + 1 : 2;
    c = pal(C_PUFF, t);
    break;
  case M_TREE:
    c = pal(C_TREE, t);
    if (N.y > .3f && h01(ob, 1, 1) > .5f && Pw.z < 7000)
      c = mix(c, pal(C_SNOW, t), .0f);
    break;
  case M_BUSH:
    c = pal(C_BUSH, t);
    if (h01(ob, 2, 1) > .6f)
      c = mix(c, pal(C_SAGE, t), .8f);
    break;
  case M_ROCK:
    c = pal(C_ROCK, t);
    if (N.y > .8f && Pw.z > 4100)
      c = pal(C_SNOW, t);
    break;
  case M_SLAB:
    c = pal(C_SNOW, t);
    if (N.y < .35f)
      c = mix(c, pal(C_PUFF, 2), .6f);
    break;
  case M_BIRD: {
    V sl = v3(.27f, .31f, .56f), sl2 = v3(.36f, .41f, .68f),
      pe = v3(.58f, .64f, .90f), dk = v3(.11f, .11f, .27f),
      cr = v3(1, .95f, .84f), br = v3(.25f, .20f, .38f), ye = v3(1, .78f, .08f);
    float bs = dist / C.f / fmaxf(len(Br), .1f);
    float d1 = 1 - ss(.007f, .020f, bs), d2 = 1 - ss(.0035f, .010f, bs);
    if (ob == 951) {
      float jn2 = .16f * (n2(l.z * 34, l.x * 5 + 9, 71) - .5f) +
                  .10f * (n2(l.z * 90, l.x * 14, 72) - .5f);
      float nk = ss(.20f, .31f, l.z);
      if (l.y + jn2 > mx(.10f, .34f, nk)) {
        c = mix(sl, dk, .75f * nk);
        if (l.z < .24f) {
          float a = atan2f(l.x, l.y) * 3.2f, zz = l.z * 17;
          int rw = fl(zz);
          float cx = a + .5f * (rw & 1);
          float X = cx - fl(cx) - .5f, Y = zz - rw;
          float q = hypotf(X * 1.5f, 1 - Y);
          c = mix(c,
                  q > .62f && q < .86f ? pe
                                       : (h01(fl(cx), rw, 73) < .4f ? sl2 : c),
                  .8f * d1);
        }
      } else {
        c = cr;
        if (l.z < .17f) {
          float w =
              l.z * 23 + .35f * sinf(l.x * 7) + .5f * n2(l.x * 9, l.z * 8, 74);
          float b = w - fl(w);
          float th = .40f * (1 - ss(.02f, .17f, l.z));
          if (b < th)
            c = mix(mix(cr, br, .38f), br, d1);
          else if (d1 < 1)
            c = mix(mix(cr, br, .30f * (1 - ss(.02f, .17f, l.z))), cr, d1);
        } else if (h01(fl(l.z * 60), fl(l.x * 11 + 4), 75) < .10f * d2 &&
                   l.z < .27f)
          c = br;
      }
    } else if (ob == 952) {
      float jn2 = .10f * (n2(l.x * 9 + l.z * 7, l.y * 13, 76) - .5f);
      float X = fabsf(l.x), Y = l.y + jn2, Z = l.z + jn2;
      c = cr;
      int hood = Y > .02f || Z < -.72f;
      float mc = .30f - .10f * Y,
            mw = mx(.34f, .13f, ss(-.05f, -.86f, -(-Y) * 1.f < 0 ? Y : Y));
      mw = mx(.20f, .44f, ss(-.90f, .05f, Y));
      int malar = X > .36f && Y <= .05f && Y > -.86f && fabsf(Z - mc) < mw;
      if (hood || malar)
        c = dk;
      if (hood && Y > .45f)
        c = mix(dk, sl, .55f);
      if (hood && Z > .95f && Y < .40f)
        c = mix(dk, v3(.70f, .72f, .90f), .45f);
    } else if (ob == 955) {
      c = l.z < .30f   ? ye
          : l.z < .62f ? v3(.52f, .62f, .92f)
                       : v3(.16f, .17f, .36f);
      if (l.z < .30f && l.z > .12f && fabsf(l.y - .35f) < .22f &&
          fabsf(l.x) > .72f)
        c = br;
      if (l.z > .30f && l.y < -.80f)
        c = v3(.14f, .13f, .30f);
    } else if (ob == 956) {
      c = l.x < .5f ? ye : l.x < 8 ? v3(.09f, .06f, .16f) : v3(1, 1, .96f);
      if (l.x > 8) {
        c = v3(1, 1, .96f);
        break;
      }
    } else if (ob == 953) {
      float v = l.x, q = l.y - fl(l.y);
      int id_ = fl(l.y);
      c = mix(sl, dk, .60f * ss(.55f, 1, v) + .25f * l.z);
      if (v < .52f) {
        float zz = v * 13;
        int rw = fl(zz);
        float cx = l.y * 1.15f + .5f * (rw & 1);
        float X = cx - fl(cx) - .5f, Y = zz - rw;
        float e_ = hypotf(X * 1.45f, Y);
        V b = h01(fl(cx), rw, 77) < .45f ? sl2 : sl;
        if (e_ > .66f && e_ < .90f)
          b = pe;
        c = mix(mix(sl, sl2, .4f), b, .85f * d1);
        if (v < .06f)
          c = sl2;
      } else {
        float bb = v * 15;
        if (bb - fl(bb) < .36f)
          c = mix(c, sl2, .45f * d1);
        if (fabsf(q - .45f) < .045f)
          c = mix(c, dk, .8f * d1);
        if (q < .10f || v > .972f)
          c = mix(c, pe, .75f * d1);
      }
      (void)id_;
    } else if (ob == 954) {
      float v = l.x, q = l.y - fl(l.y);
      int id_ = fl(l.y);
      V gr = mix(cr, v3(.72f, .68f, .80f), .55f * ss(.30f, .9f, v));
      c = gr;
      V avg = mix(gr, br, .42f);
      if (v < .42f) {
        float zz = v * 20;
        int rw = fl(zz);
        float cx = l.y * 2.3f + .5f * (rw & 1);
        float X = cx - fl(cx);
        if (X < .52f && zz - rw < .62f)
          c = br;
        if (v < .045f)
          c = cr;
      } else {
        float bb = v * 17 + .45f * (id_ & 1);
        if (bb - fl(bb) < .46f && q > .10f && q < .90f)
          c = mix(br, sl, .35f);
        if (q < .07f)
          c = mix(c, br, .6f);
      }
      c = mix(avg, c, d1);
      float tp2 = ss(.80f, 1, v) * (.45f + .55f * l.z);
      c = mix(c, dk, .80f * tp2);
    } else if (ob == 957 || ob == 958) {
      float v = l.x, q = l.y - fl(l.y);
      float bb = v * 9;
      int bar = bb - fl(bb) < .52f;
      V g1 = ob == 957 ? sl2 : mix(cr, v3(.70f, .66f, .78f), .35f),
        g2 = ob == 957 ? dk : br;
      c = mix(mix(g1, g2, .5f), bar ? g2 : g1, mx(.35f, 1, d1));
      if (v > .955f)
        c = cr;
      if (q < .07f)
        c = mix(c, dk, .6f * d1);
      if (v > .80f && v <= .955f)
        c = mix(c, g2, .8f);
    } else
      c = ye;
    float lk = ss(-.35f, .75f, nl);
    V tm = lk < .5f ? mix(tmul(2), tmul(1), lk * 2)
                    : mix(tmul(1), tmul(0), lk * 2 - 1);
    c = mv(c, mix(tm, v3(1, 1, 1), .22f + .38f * NIGHT));
    break;
  }
  case M_TUN:
    c = t < 2 ? v3(.42f, .16f, .66f) : v3(.24f, .12f, .54f);
    if (h01(ob, 5, 1) > .6f)
      c = v3(.30f, .14f, .62f);
    *nohaze = 1;
    break;
  case M_LAMP:
    c = mix(v3(.52f, .20f, .70f), v3(1, .80f, .16f), ss(9, 34, dist));
    *nohaze = 1;
    break;
  case M_DARK:
    c = v3(.10f, .06f, .26f);
    break;
  case M_WHEEL:
    c = t < 2 ? v3(.62f, .64f, .92f) : v3(.34f, .32f, .68f);
    break;
  default:
    c = v3(1, 0, 1);
  }
  if (headl > 0 && m != M_TRAIN && m != M_LAMP) {
    V q = sub(Pw, headP);
    float dd = len(q);
    float ca = dot(q, headD) / (dd + .01f);
    if (ca > .90f && dd < 310) {
      if (m != M_BIRD && dot(N, q) > 0)
        ca = 0;
      else if (hlOcc) {
        for (int k = 1; k < 14; k++) {
          V w = mad(headP, q, k / 14.f);
          if (fabsf(w.x - tX(w.z)) < 5.2f && w.y < tY(w.z) + 8)
            continue;
          if (Hq(w.x, w.z) > w.y + .8f) {
            ca = 0;
            break;
          }
        }
      }
    }
    if (hlSoft) {
      float g = ss(.915f, .985f, ca + .016f * jn) *
                (1 - ss(12, 300, dd + 26 * jn)) * (dd > 1);
      g = floorf(g * 9 + .5f + jn * .8f) / 9.f;
      if (g > 0)
        c = mix(c, add(mul(c, 1.1f), v3(.50f, .42f, .06f)),
                headl * .92f * cl(g, 0, 1));
    } else if (ca > .955f + .012f * jn +
                        .030f * n2(Pw.x / 2.2f, Pw.z / 26, 97) &&
               dd < 150 && dd > 1)
      c = mix(c, add(mul(c, 1.1f), v3(.50f, .42f, .06f)),
              headl * (dd < 70 ? .85f : .5f));
    float z = zN - Pw.z;
    if (z > -14 && z < TL + 12 && m != M_BIRD && NIGHT > .3f) {
      float w = fabsf(Pw.x - tX(Pw.z));
      if (w < 10.5f && w > 1.6f && fabsf(Pw.y - tY(Pw.z)) < 2.5f) {
        float g = (1 - ss(1.8f, 10.5f,
                          w + .9f * (n2(Pw.z / 21, w * 2.1f, 79) - .5f) +
                              1.6f * jn)) *
                  ss(-14, 16, z) * (1 - ss(TL - 14, TL + 12, z));
        g = (int)(g * 5 + .5f) / 5.f;
        c = mix(c, v3(1, .66f, .22f), .46f * g * headl);
      }
    }
  }
  float hz =
      tunl || *nohaze
          ? 0
          : ss(900, 9000, m == M_TRAIN ? dist : len(sub(Pw, refO))) * .62f;
  if (m == M_PUFF)
    hz *= .5f;
  if (hz > 0) {
    hz = (int)(hz * 7 + .5f) / 7.f;
    c = mix(c, mix(HAZE[La], HAZE[Lb], Lf), hz);
  }
  return c;
}
static inline void bary(Prim *p, V q, V *N, V *l) {
  V a = sub(p->p[1], p->p[0]), b = sub(p->p[2], p->p[0]), c = sub(q, p->p[0]);
  float aa = dot(a, a), ab = dot(a, b), bb = dot(b, b), ca = dot(c, a),
        cb = dot(c, b);
  float d = aa * bb - ab * ab + 1e-12f;
  float u = (bb * ca - ab * cb) / d, v = (aa * cb - ab * ca) / d;
  *N =
      norm(add(mul(p->n[0], 1 - u - v), add(mul(p->n[1], u), mul(p->n[2], v))));
  *l = add(mul(p->l[0], 1 - u - v), add(mul(p->l[1], u), mul(p->l[2], v)));
}
static float smearK;
static V smearD;
static inline V surf(uint32_t id, V Pw, float depth) {
  Prim *p = &P[id - 1];
  V N, l;
  bary(p, Pw, &N, &l);
  int m = p->m;
  int smooth =
      m == M_TERR || m == M_PUFF || m == M_BUSH || m == M_ROCK || m == M_TREE;
  int dyn = m == M_PUFF || m == M_TRAIN || m == M_ROCK;
  if (dot(N, sub(C.o, Pw)) < 0 && m != M_TERR)
    N = mul(N, -1);
  V As, At, Q = dyn ? l : Pw;
  float nibp = 15, ln = 9;
  float cur = depth / C.f * S;
  int mov = m == M_TRAIN || m == M_PUFF || m == M_SLAB || m == M_DARK ||
            m == M_WHEEL || (m == M_ROCK && p->ob >= 5700);
  float px = mov ? cur : m == M_TERR ? l.x : pxrAt(Pw);
  float sd_ = px / S * refF;
  if (mov)
    sd_ = depth;
  float det = mov ? 1 : ss(.08f, .30f, px / cur);
  int trkc = 0;
  float qs = 0, qt = 0;
  if (m == M_TRAIN) {
    As = v3(0, 0, 1);
    At = v3(.45f, 1, 0);
    nibp = 13;
    ln = 16;
  } else if (m == M_PUFF) {
    As = v3(.8f, .2f, .55f);
    At = v3(-.25f, 1, .4f);
    nibp = 20;
    ln = 4;
  } else if (m == M_TERR && (smearK > 0 && sd_ < 90)) {
    trkc = 1;
    As = v3(0, 0, 1);
    At = v3(1, 0, 0);
    nibp = 11;
    ln = 22;
  } else if (m == M_TERR && fabsf(Pw.x - tX(Pw.z)) < 4) {
    trkc = 1;
    As = v3(0, 0, 1);
    At = v3(1, 0, 0);
    nibp = 9;
    ln = 5;
  } else if (smooth) {
    As = v3(.30f, .88f, .36f);
    At = v3(.8f, -.1f, -.6f);
    nibp = m == M_TERR ? 19 : 9;
    ln = 5;
  } else {
    As = p->ax == 0 ? v3(1, 0, 0) : p->ax == 1 ? v3(0, 1, 0) : tT(Pw.z);
    if (fabsf(dot(As, N)) > .7f)
      As = p->ax == 2 ? v3(1, 0, 0) : v3(0, 0, 1);
    At = norm(cross(N, As));
    As = cross(At, N);
  }
  if (trkc) {
    qs = Pw.z;
    qt = Pw.x - tX(Pw.z) + .7f * Pw.y;
  } else {
    qs = dot(Q, As);
    qt = dot(Q, At);
  }
  float lg = log2f(px * nibp);
  int k = fl(lg);
  float fr = ss(.7f, 1.f, lg - k);
  V o = {0, 0, 0};
  for (int q = 0; q < 2; q++) {
    float w = q ? fr : 1 - fr;
    if (w <= 0)
      continue;
    float nib = ldexpf(1, k + q), tc, j;
    int gap;
    float lo = st(qs, qt, nib, ln, m * 7 + k + q + (p->ob & 15), &tc, &j, &gap);
    lo = mx(1, lo, det);
    if (det < .6f)
      gap = 0;
    j *= det;
    tc *= det;
    V R = add(mul(At, tc * .85f), mul(As, j * .9f));
    V l2 = l;
    V P2 = Pw;
    if (m != M_TRAIN && m != M_LAMP)
      P2 = add(Pw, R);
    float jn = j / nib;
    float nl = dot(N, SUN_) + (smooth ? jn * .16f : 0);
    int sh = 0;
    if (m != M_LAMP && m != M_TUN && !tunl)
      shNl = nl;
    sh = nl > 0 && shadowed(mad(P2, N, .35f + (m == M_TERR ? nib * .30f : 0)),
                            m == M_TERR ? .9f + nib * .9f : .55f);
    int nh;
    V c = shade(m, P2, l2, N, sd_, p->ob, sh,
                tunl ? dot(N, v3(.3f, .8f, .5f)) : nl, jn, &nh);
    if (gap && !nh)
      c = mix(c, mix(UNDER[La], UNDER[Lb], Lf),
              m == M_TRAIN                 ? .25f
              : m == M_TERR || m == M_SLAB ? 0.f
                                           : .7f);
    c = mul(c, lo);
    o = add(o, mul(c, w));
  }
  return o;
}
static void stroke(float cx, float cy, float dx, float dy, float ln, float wid,
                   V D, float al, int g, float iz, int seed) {
  float l = ln * .5f, w = wid * .5f;
  float ex = fabsf(dx) * l + fabsf(dy) * w * 1.3f + 2,
        ey = fabsf(dy) * l + fabsf(dx) * w * 1.3f + 2;
  int x0 = cx - ex, x1 = cx + ex, y0 = cy - ey, y1 = cy + ey;
  if (x0 < 0)
    x0 = 0;
  if (y0 < 0)
    y0 = 0;
  if (x1 >= W)
    x1 = W - 1;
  if (y1 >= H)
    y1 = H - 1;
  float bow = (h01(seed, 1, 111) - .5f) * .14f / l;
  int jx = (int)((h01(seed, 3, 111) - .5f) * 6 * S),
      jy = (int)((h01(seed, 4, 111) - .5f) * 6 * S);
  for (int y = y0; y <= y1; y++)
    for (int x = x0; x <= x1; x++) {
      float a = x - cx, b = y - cy;
      float u = a * dx + b * dy, v = -a * dy + b * dx;
      v -= bow * (u * u - l * l * .4f);
      float ov = fabsf(v) / w;
      float c = fminf(w - fabsf(v), l - fabsf(u) - w * .7f * ov * ov) + .5f;
      if (c <= 0)
        continue;
      if (c > 1)
        c = 1;
      if (g >= 0) {
        int X = x + jx, Y = y + jy;
        X = X < 0 ? 0 : X >= W ? W - 1 : X;
        Y = Y < 0 ? 0 : Y >= H ? H - 1 : Y;
        size_t i = (size_t)Y * W + X;
        if (grp[i] != g)
          continue;
        float r = zb[i] / iz;
        if (r < .6f || r > 1.7f)
          continue;
      }
      size_t o = (size_t)y * W + x;
      if (g >= 0 && grp[o] != g && grp[o] != M_SKY)
        continue;
      float s = 1 +
                .07f * (h01((int)((v + w) / (wid * .14f)), seed, 112) - .5f) +
                (w - fabsf(v) < 1.4f * S ? (v < 0 ? .05f : -.06f) : 0);
      col[o] = mix(col[o], mul(D, s), c * al);
    }
}
static V camp;
typedef struct {
  V p, n;
  float s, al, pr;
  int seed, k;
} Mark;
static Mark *MK;
static int nMK = 0, capMK = 0;
static float pxrLo(float x, float z, float rad) {
  float b = 1e9;
  for (int i = 0; i < nCS; i++) {
    float d = 0;
    if (i < nCS - 1) {
      float ax = camS[i].o.x, az = camS[i].o.z, ex = camS[i + 1].o.x - ax,
            ez = camS[i + 1].o.z - az, l = ex * ex + ez * ez,
            u = l > 1e-4f ? cl(((x - ax) * ex + (z - az) * ez) / l, 0, 1) : 0;
      d = hypotf(x - ax - ex * u, z - az - ez * u);
    } else
      d = hypotf(x - camS[i].o.x, z - camS[i].o.z);
    d = fmaxf(d - rad, 4) / camS[i].f;
    if (d < b)
      b = d;
  }
  return b * S;
}
static void node(float x, float z, float s, int lv, int ix, int iz) {
  if (!visAny(v3(x, camS[0].o.y > 500 ? 500 : 250, z),
              s * .71f + (s < 800 ? 420 : 700)))
    return;
  float TT = 25;
  if (s / pxrLo(x, z, s * .71f) > TT * 2 && s > 1.3f) {
    float q = s / 4;
    for (int k = 0; k < 4; k++)
      node(x + ((k & 1) ? q : -q), z + ((k & 2) ? q : -q), s / 2, lv + 1,
           ix * 2 + (k & 1), iz * 2 + (k >> 1));
  }
  if (s / pxrLo(x, z, s) < TT)
    return;
  float jx = x + (h01(ix, iz, lv + 200) - .5f) * s * .95f,
        jz = z + (h01(ix, iz, lv + 300) - .5f) * s * .95f;
  V P0 = v3(jx, Hq(jx, jz), jz);
  float pr = pxrAt(P0), sp = s / pr;
  if (sp < TT || sp > TT * 4)
    return;
  float al = ss(TT, TT * 1.4f, sp) * ss(TT * 4, TT * 2.9f, sp);
  if (al < .05f || fabsf(jx - tX(jz)) < 4.5f || !visAny(P0, s * .3f))
    return;
  float e = fmaxf(s * .25f, 2);
  V N = norm(v3(-(Hq(jx + e, jz) - Hq(jx - e, jz)) / (2 * e), 1,
                -(Hq(jx, jz + e) - Hq(jx, jz - e)) / (2 * e)));
  if (nMK == capMK) {
    capMK = capMK ? capMK * 2 : 100000;
    MK = realloc(MK, capMK * sizeof(Mark));
  }
  Mark q = {P0, N, s, al, pr, (int)hu(ix, iz, lv), tclass(P0, N)};
  MK[nMK++] = q;
}
static void marks() {
  for (int i = 0; i < nMK; i++) {
    Mark *q = &MK[i];
    V P0 = q->p, N = q->n;
    V p = tocam(P0);
    if (p.z < 2.5f)
      continue;
    float cur = p.z / C.f * S;
    float rt = q->pr / cur;
    float fa = ss(.09f, .26f, rt);
    if (fa <= 0)
      continue;
    if (rt > 1.25f)
      rt = 1.25f;
    float sx = C.cx + p.x * C.f / p.z, sy = C.cy - p.y * C.f / p.z;
    if (sx < -130 * S || sy < -130 * S || sx > W + 130 * S || sy > H + 130 * S)
      continue;
    V vw = norm(sub(C.o, P0));
    if (dot(N, vw) < 0)
      continue;
    int ax = cl(sx, 0, W - 1), ay = cl(sy, 0, H - 1);
    float zr = zb[(size_t)ay * W + ax] * p.z;
    if (zr > 1.6f && grp[(size_t)ay * W + ax] == M_TERR)
      continue;
    int seed = q->seed, k = q->k;
    float jn = h01(seed, 5, 6) - .5f;
    float nl = dot(N, SUN_) + jn * .14f;
    shNl = nl;
    int sh = shadowed(add(P0, v3(0, 1.2f + q->s * .03f, 0)), .6f + q->s * .10f);
    int nh;
    float sd_ = q->pr / S * refF;
    V D = shade(M_TERR, P0, P0, N, sd_, 1, sh, nl, jn, &nh);
    int pas = avOn && avPassed(P0.x, P0.z);
    float hv = h01(seed, 6, 6);
    if (!pas) {
      if (hv < .22f)
        D = mix(D, pal(k, cl(tone(nl, sh, P0.y, jn) + 1, 0, 2)), .45f);
      else if (hv > .93f && k != C_BALL)
        D = mix(D, mix(UNDER[La], UNDER[Lb], Lf), .22f);
      else if (hv > .70f)
        D = mul(D, 1.08f);
    }
    V sl;
    float lm = 3.2f;
    if (smearK > 0 && sd_ < 90) {
      sl = tT(P0.z);
      lm = 9;
    } else if (k == C_SAGE || k == C_SCRUB) {
      sl = v3(jn * .8f, 1, jn * .5f);
      lm = 1.7f;
    } else if (k == C_RIVER) {
      sl = v3(1, .0f, .2f);
      lm = 4;
    } else
      sl = v3(N.x * N.y, -(1 - N.y * N.y) - .05f, N.z * N.y);
    sl = norm(sl);
    V p2 = tocam(mad(P0, sl, q->s * .3f));
    if (p2.z < 1.5f)
      continue;
    float ex = C.cx + p2.x * C.f / p2.z - sx,
          ey = C.cy - p2.y * C.f / p2.z - sy;
    float ll = sqrtf(ex * ex + ey * ey) + 1e-3f;
    float fo = cl(dot(N, vw) * 1.7f, .35f, 1);
    stroke(sx, sy, ex / ll, ey / ll,
           cl(ll * lm, 13 * S * rt, (lm > 8 ? 260 : 74) * S * rt),
           fmaxf(9 * S * fo * rt, 1.2f), D, q->al * .95f * fa, M_TERR, 1 / p.z,
           seed);
  }
}
static void drawline(V a, V b, float w, float mp, V c, float alp, int taper) {
  V p = tocam(a), q = tocam(b);
  if (p.z < NEAR && q.z < NEAR)
    return;
  if (p.z < NEAR)
    p = mix(p, q, (NEAR - p.z) / (q.z - p.z));
  if (q.z < NEAR)
    q = mix(q, p, (NEAR - q.z) / (p.z - q.z));
  float x0 = C.cx + p.x * C.f / p.z, y0 = C.cy - p.y * C.f / p.z,
        x1 = C.cx + q.x * C.f / q.z, y1 = C.cy - q.y * C.f / q.z, i0 = 1 / p.z,
        i1 = 1 / q.z;
  float w0 = w * C.f * i0, w1 = w * C.f * i1,
        M = fminf(fmaxf(w0, w1) * .5f, 90 * S) + 1.5f * S;
  float ax = fminf(x0, x1) - M, Mx = fmaxf(x0, x1) + M, my = fminf(y0, y1) - M,
        My = fmaxf(y0, y1) + M;
  if (Mx < 0 || My < 0 || ax >= W || my >= H)
    return;
  int X0 = fmaxf(ax, 0), X1 = fminf(Mx, W - 1), Y0 = fmaxf(my, 0),
      Y1 = fminf(My, H - 1);
  float dx = x1 - x0, dy = y1 - y0, l2 = dx * dx + dy * dy + 1e-6f,
        ll = sqrtf(l2), il = 1 / ll;
  for (int Y = Y0; Y <= Y1; Y++) {
    int A = X0, B = X1;
    if (fabsf(dy) > 1e-3f) {
      float t = (Y - y0) / dy * dx + x0, hw = M * ll / fabsf(dy);
      if (t - hw > A)
        A = t - hw;
      if (t + hw < B)
        B = t + hw;
    }
    for (int X = A; X <= B; X++) {
      float u = ((X - x0) * dx + (Y - y0) * dy) / l2;
      if (u < 0 || u > 1) {
        float o = (u < 0 ? -u : u - 1) * ll;
        if (o > .7f)
          continue;
        u = cl(u, 0, 1);
      }
      float v = ((X - x0) * dy - (Y - y0) * dx) * il;
      float wp = mx(w0, w1, u), al = 1, mn = mp * S;
      if (wp < mn) {
        al = cl(wp / mn, .3f, 1);
        wp = mn;
      }
      if (wp > 180 * S)
        wp = 180 * S;
      if (taper)
        wp *= powf(fmaxf(sinf(u * 3.1416f), 0), .7f);
      float c1 = wp * .5f - fabsf(v) + .5f;
      if (c1 <= 0)
        continue;
      if (c1 > 1)
        c1 = 1;
      size_t i = (size_t)Y * W + X;
      float iz = mx(i0, i1, u);
      if (iz < zb[i] * .9985f * (1 - fminf(2.2f * iz, .3f)))
        continue;
      V cc = c;
      if (wp > 5 * S && !taper && alp > .98f &&
          v * (dx + dy > 0 ? 1 : -1) > wp * .12f)
        cc = mul(c, .72f);
      col[i] = mix(col[i], cc, c1 * al * alp);
    }
  }
}
static void disc(V p, float r, V c, float mp) {
  V q = tocam(p);
  if (q.z < NEAR)
    return;
  float x = C.cx + q.x * C.f / q.z, y = C.cy - q.y * C.f / q.z,
        R = fmaxf(r * C.f / q.z, mp * S);
  if (R > W)
    return;
  for (int Y = fmaxf(0, y - R - 1); Y <= y + R + 1 && Y < H; Y++)
    for (int X = fmaxf(0, x - R - 1); X <= x + R + 1 && X < W; X++) {
      float d = hypotf(X - x, Y - y);
      float w = R * (1 + .10f * NT(gl, X * 2, Y * 2)) - d + .5f;
      if (w <= 0)
        continue;
      size_t i = (size_t)Y * W + X;
      if (1 / q.z < zb[i] * .985f)
        continue;
      col[i] = mix(col[i], c, w > 1 ? 1 : w);
    }
}
static void wipe(float a, V c, int rev, int seed) {
  if (a <= 0)
    return;
  float ca = cosf(-.32f), sa = sinf(-.32f);
  float nib = 62 * S, Lx = W * 1.25f;
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++) {
      float u = x * ca + y * sa + H * .34f, v = -x * sa + y * ca;
      float k = v / nib;
      int r = fl(k);
      float f = k - r;
      float lag = h01(r, seed, 120) * .45f;
      float e = cl((a * 1.55f - lag), 0, 1.1f) * Lx -
                nib * 1.6f * (f - .5f) * (f - .5f) * 2;
      if ((r & 1) && 0)
        u = Lx - u;
      int on = rev ? u > Lx - e : u < e;
      if (!on)
        continue;
      float s = .97f + .06f * h01(r, seed, 121);
      if (f < .08f)
        s *= 1.04f;
      else if (f < .15f)
        s *= .94f;
      s *= 1 + .04f * (h01((int)(f * 9), r, 122) - .5f);
      col[(size_t)y * W + x] = mul(c, s);
    }
}
static V *tmpc = 0;
static float *vb = 0;
static void worldBlur(float dt) {
  size_t n = (size_t)W * H;
  if (!tmpc) {
    tmpc = malloc(sizeof(V) * n);
    vb = malloc(8 * n);
  }
  V vc = v3(dot(camV, C.R), dot(camV, C.U), dot(camV, C.F));
  float cap = 95 * S;
  int T = (int)(14 * S);
  if (T < 6)
    T = 6;
  int tw = W / T + 1, th = H / T + 1;
  static float *tv = 0;
  if (!tv)
    tv = malloc(8 * tw * th);
  memset(tv, 0, 8 * tw * th);
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++) {
      size_t i = (size_t)y * W + x;
      float *v = vb + 2 * i;
      v[0] = v[1] = 0;
      uint32_t id = idb[i];
      if (!id)
        continue;
      Prim *p = &P[id - 1];
      int m = p->m;
      if ((p->ob >= 900 && p->ob <= 999) || m == M_TRAIN || m == M_BIRD ||
          m == M_PUFF || m == M_SLAB || (m == M_ROCK && p->ob >= 5900))
        continue;
      float z = 1 / zb[i];
      V c0 = v3((x - C.cx) / C.f * z, -(y - C.cy) / C.f * z, z);
      V a = mad(c0, vc, -dt * .5f), b = mad(c0, vc, dt * .5f);
      if (a.z < .4f)
        a.z = .4f;
      if (b.z < .4f)
        b.z = .4f;
      float vx = (a.x / a.z - b.x / b.z) * C.f,
            vy = -(a.y / a.z - b.y / b.z) * C.f;
      float l = hypotf(vx, vy);
      if (l > cap) {
        vx *= cap / l;
        vy *= cap / l;
        l = cap;
      }
      v[0] = vx;
      v[1] = vy;
      float *q = tv + 2 * ((y / T) * tw + x / T);
      if (l > hypotf(q[0], q[1])) {
        q[0] = vx;
        q[1] = vy;
      }
    }
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++) {
      size_t i = (size_t)y * W + x;
      tmpc[i] = col[i];
      uint32_t id = idb[i];
      if (id) {
        Prim *p = &P[id - 1];
        if ((p->ob >= 900 && p->ob <= 999) || p->m == M_TRAIN ||
            p->m == M_BIRD || p->m == M_PUFF || p->m == M_SLAB)
          continue;
      }
      float bx = 0, by = 0, bl = 0;
      int tx = x / T, ty = y / T;
      for (int j = -2; j <= 2; j++)
        for (int k = -2; k <= 2; k++) {
          int a = tx + k, b = ty + j;
          if (a < 0 || b < 0 || a >= tw || b >= th)
            continue;
          float *q = tv + 2 * (b * tw + a);
          float l = hypotf(q[0], q[1]);
          if (l > bl) {
            bl = l;
            bx = q[0];
            by = q[1];
          }
        }
      if (bl < 2)
        continue;
      float own = hypotf(vb[2 * i], vb[2 * i + 1]);
      float ux = bx, uy = by;
      if (own > bl * .35f) {
        ux = vb[2 * i];
        uy = vb[2 * i + 1];
      }
      float L_ = hypotf(ux, uy);
      int N = (int)(L_ / (1.6f * S)) + 3;
      if (N > 26)
        N = 26;
      float jt = h01(x, y, 310) - .5f;
      V sum = col[i];
      float w = 1;
      for (int k = 0; k < N; k++) {
        float f = (k + .5f + jt) / N - .5f;
        int X = x + (int)(ux * f), Y = y + (int)(uy * f);
        if (X < 0 || Y < 0 || X >= W || Y >= H)
          continue;
        size_t o = (size_t)Y * W + X;
        float d = fabsf(f) * L_;
        float so = hypotf(vb[2 * o], vb[2 * o + 1]);
        int g = grp[o];
        if (g == M_TRAIN || g == M_BIRD)
          continue;
        int near = zb[o] > zb[i] * 1.02f;
        float ww = near ? (so * .5f >= d ? 1 : 0) : (own * .5f >= d ? 1 : 0);
        if (ww > 0) {
          sum = add(sum, col[o]);
          w += 1;
        }
      }
      tmpc[i] = mul(sum, 1 / w);
    }
  memcpy(col, tmpc, sizeof(V) * n);
}
static void impact(V lo, V hi, V md) {
  for (size_t i = 0; i < (size_t)W * H; i++) {
    float l = .3f * col[i].x + .55f * col[i].y + .15f * col[i].z;
    col[i] = l > .62f ? hi : l > .40f ? md : lo;
  }
}

// ------------------------------------------------ direction
typedef struct {
  float dur;
  int id, fps;
  const char *name;
} Shot;
static const int BIRD12[] = {-1};
static int birdy(int id) {
  for (int i = 0; BIRD12[i] >= 0; i++)
    if (BIRD12[i] == id)
      return 1;
  return 0;
}
static const Shot SH[] = {{6, 0, 24, "Night, the range"},
                          {4.5, 1, 24, "Low pass"},
                          {5.5, 2, 24, "Alongside"},
                          {2.25, 3, 12, "Wheels"},
                          {6.5, 4, 24, "Viaduct"},
                          {3.25, 5, 12, "Nose to nose"},
                          {4, 6, 24, "First light"},
                          {4.5, 20, 24, "The ground shakes, snow sifts"},
                          {4.5, 21, 12, "Track ripples"},
                          {1.5, 22, 12, "Wheel leaves the rail"},
                          {4, 23, 12, "The slab lets go"},
                          {6, 7, 12, "Avalanche runs"},
                          {5.5, 8, 12, "Converging"},
                          {6, 9, 12, "Looking back"},
                          {5, 10, 12, "Slope after slope"},
                          {3.25f, 11, 12, "Driver's view"},
                          {3.666667f, 12, 12, "Snow gallery"},
                          {4.333334f, 13, 12, "Trestle collapse"},
                          {2.0f, 14, 12, "From the gorge"},
                          {3.583334f, 15, 12, "Into the tunnel"},
                          {5.5, 16, 12, "Tunnel"},
                          {3.5f, 17, 12, "Burst into sunrise"},
                          {6, 18, 24, "Racing the sun"},
                          {5.5, 19, 24, "Open valley"},
                          {13, 25, 24, "Gone"}};
#define NS 25
static int mode = 4;
static uint8_t *outb = 0;
static int noshake = 0;
static void look(V o, V at, float fov, float roll, float shake, float t) {
  if (noshake)
    shake = 0;
  V sk = v3(0, 0, 0);
  if (shake > 0) {
    float a = t * 24;
    int i = fl(a);
    float f = a - i;
    for (int k = 0; k < 3; k++) {
      float q = mx(h01(i, k, 130), h01(i + 1, k, 130), f) - .5f;
      if (k == 0)
        sk.x = q;
      else if (k == 1)
        sk.y = q;
      else
        sk.z = q;
    }
    sk = mul(sk, shake);
  }
  C.o = o;
  V F = norm(sub(at, o));
  C.F = F;
  C.R = norm(cross(v3(0, 1, 0), F));
  C.U = cross(F, C.R);
  C.F = norm(add(F, add(mul(C.R, sk.x * .05f), mul(C.U, sk.y * .05f))));
  C.R = norm(cross(v3(0, 1, 0), C.F));
  C.U = cross(C.F, C.R);
  roll += sk.z * .04f;
  V R = add(mul(C.R, cosf(roll)), mul(C.U, -sinf(roll))),
    U = add(mul(C.U, cosf(roll)), mul(C.R, sinf(roll)));
  C.R = R;
  C.U = U;
  C.cx = W / 2;
  C.cy = H / 2;
  C.f = H / 2 / tanf(fov * .00872665f);
}
static float airA;
static V airC;
static int airN;
typedef struct {
  V c;
  float r, den, rot;
  int seed;
} Pf;
static Pf PF[60000];
static int nPF = 0;
static void powder(V c, float r_, float den, int seed, float rot) {
  den *= ss(.9f, 2.6f, len(sub(c, C.o)) / fmaxf(r_, .1f));
  if (den < .02f || r_ < .15f || nPF >= 60000 || !vis(c, r_ * 1.3f))
    return;
  Pf q = {c, r_, den, rot, seed};
  PF[nPF++] = q;
}
typedef struct {
  float w, nx, ny, nz, tau, z, b;
  int id;
} Pb;
static Pb *pb = 0;
static float *pzm;
static void renderPowder() {
  if (!nPF)
    return;
  int hw = W / 2, hh = H / 2;
  if (!pb) {
    pb = malloc(sizeof(Pb) * hw * hh);
    pzm = malloc(4ul * hw * hh);
  }
  for (int i = 0; i < hw * hh; i++)
    pzm[i] = 1e9;
  memset(pb, 0, sizeof(Pb) * hw * hh);
  static float sx_[60000], sy_[60000], sr_[60000];
  for (int pass = 0; pass < 2; pass++)
    for (int i = 0; i < nPF; i++) {
      Pf *p = &PF[i];
      V q = tocam(p->c);
      float r_ = p->r, L_ = len(q);
      if (L_ < r_ * 1.2f)
        r_ = L_ / 1.2f;
      if (q.z < r_ * .5f + .4f)
        continue;
      float R = r_ * C.f / q.z * .5f, cx = (C.cx + q.x * C.f / q.z) * .5f,
            cy = (C.cy - q.y * C.f / q.z) * .5f;
      sx_[i] = cx * 2;
      sy_[i] = cy * 2;
      sr_[i] = R * 2;
      if (R < .4f)
        continue;
      float R2 = R * 1.35f;
      int x0 = fmaxf(0, cx - R2), x1 = fminf(hw - 1, cx + R2),
          y0 = fmaxf(0, cy - R2), y1 = fminf(hh - 1, cy + R2);
      float cr = cosf(p->rot), sr = sinf(p->rot);
      int ox = (p->seed * 977) & 4095, oy = (p->seed * 1657) & 4095;
      for (int y = y0; y <= y1; y++)
        for (int x = x0; x <= x1; x++) {
          float u = (x - cx) / R, v = (cy - y) / R, d2 = u * u + v * v;
          if (d2 > 1.8f)
            continue;
          float a = u * cr - v * sr, b = u * sr + v * cr;
          int gx = (int)(a * 330) + ox + 4096, gy = (int)(b * 330) + oy + 4096,
              fx = (int)(a * 120) + oy + 4096, fy = (int)(b * 120) + ox + 4096;
          float g0 = NT(gl, gx, gy), f0 = NT(gm, fx, fy);
          float rad = 1 + .13f * g0 + .07f * f0;
          float h2 = rad * rad - d2;
          if (h2 <= 0)
            continue;
          float h = sqrtf(h2);
          size_t o = (size_t)y * hw + x;
          float zn = q.z - h * r_;
          if (!pass) {
            if (p->den > .12f && zn < pzm[o])
              pzm[o] = zn;
            continue;
          }
          Pb *k = &pb[o];
          k->tau += p->den * h * h2 / (h2 + .10f) * 1.5f;
          float am = (zn - pzm[o]) / (.42f * r_ + 1.5f);
          if (am > 4)
            continue;
          if (am < 0)
            am = 0;
          float w = 1 - am * .25f;
          w *= w;
          w *= w;
          w *= fminf(1, p->den * 1.6f) * h;
          float gu = NT(gl, gx + 24, gy) - g0, gv = NT(gl, gx, gy + 24) - g0,
                fu = NT(gm, fx + 8, fy) - f0, fv = NT(gm, fx, fy + 8) - f0;
          float da = -1.5f * gu - .55f * fu, db = -1.5f * gv - .55f * fv;
          float nx = u + (da * cr + db * sr), ny = v + (-da * sr + db * cr);
          k->w += w;
          k->nx += w * nx;
          k->ny += w * ny;
          k->nz -= w * h;
          k->z += w * zn;
          if (w > k->b) {
            k->b = w;
            k->id = i;
          }
        }
    }
  V c0 = pal(C_PUFF, 0), c1 = mix(c0, pal(C_PUFF, 1), .42f),
    c2 = mix(pal(C_PUFF, 0), pal(C_PUFF, 1), .85f),
    c3 = mix(pal(C_PUFF, 1), pal(C_PUFF, 2), .55f);
  V hzc = mix(HAZE[La], HAZE[Lb], Lf);
  const float ca = cosf(.30f), sa = sinf(.30f);
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++) {
      float hx = x * .5f - .25f, hy = y * .5f - .25f;
      int X = cl(hx, 0, hw - 2), Y = cl(hy, 0, hh - 2);
      float fx = cl(hx - X, 0, 1), fy = cl(hy - Y, 0, 1);
      Pb *a = &pb[(size_t)Y * hw + X], *b = a + 1, *c = a + hw, *d = c + 1;
      float wa = (1 - fx) * (1 - fy), wb = fx * (1 - fy), wc = (1 - fx) * fy,
            wd = fx * fy;
      float w = a->w * wa + b->w * wb + c->w * wc + d->w * wd;
      if (w < 1e-4f)
        continue;
#define BL(F) (a->F * wa + b->F * wb + c->F * wc + d->F * wd)
      float z = BL(z) / w, tau = BL(tau);
      size_t o = (size_t)y * W + x;
      float zs = zb[o] > 0 ? 1 / zb[o] : 1e9f;
      float dz = zs - z;
      if (dz <= 0)
        continue;
      float so = ss(0, fmaxf(3, z * .035f), dz);
      V n = v3(BL(nx) / w, BL(ny) / w, BL(nz) / w);
      n = norm(add(mul(C.R, n.x), add(mul(C.U, n.y), mul(C.F, n.z))));
      Pb *t = fx < .5f ? (fy < .5f ? a : c) : (fy < .5f ? b : d);
      if (t->w <= 0)
        t = a->w > 0 ? a : b->w > 0 ? b : c->w > 0 ? c : d;
      int id = t->id;
      float px = (x - sx_[id]) / S, py = (y - sy_[id]) / S;
      float s1 = px * ca - py * sa, s2 = px * sa + py * ca;
      float jag = NT(gm, (int)(s1 * .55f) + PF[id].seed * 91 + 8192,
                     (int)(s2 * 3.4f) + PF[id].seed * 37 + 8192);
      float al = (1 - expf(-1.9f * tau)) * so;
      float a2 = al + .10f * jag;
      float body = ss(.40f, .52f, a2);
      float nl = .74f * dot(n, SUN_) + .30f * n.y + .085f * jag +
                 .30f * (h01(PF[id].seed, 8, 410) - .5f);
      V cc = nl > .50f ? c0 : nl > .26f ? c1 : nl > -.06f ? c2 : c3;
      float hz = ss(900, 9000, z) * .35f;
      cc = mix(cc, hzc, hz);
      if (body < 1) {
        float du =
            a2 > .10f ? ss(.10f, .40f, a2) * (jag > -.35f ? .62f : .30f) : 0;
        col[o] = mix(col[o], mix(c0, c1, .5f), du * (1 - body));
      }
      if (body > 0)
        col[o] = mix(col[o], cc, body);
      if (body > .6f) {
        zb[o] = 1 / z;
        grp[o] = M_PUFF;
        idb[o] = 0;
      }
    }
}
// ---- one physical event. mode 1: the first slope. mode 2: the fracture runs
// along the range beside the train, and each slope falls straight down across
// the line
static float avT0, avV, avVs = 64, avZlo = -1e9, avF0, avFv, avFa, avFt;
static int avBig = 0;
static float avJ(float z) {
  return 30 * (n2(z / 46, 3, 401) - .5f) + 14 * (n2(z / 14, 5, 402) - .5f);
}
static float slF(float t) {
  float k = fmaxf(0, t - avFt);
  return avF0 + avFv * k + .5f * avFa * k * k;
}
static float slLag(float z) {
  float d = (z - 5010.f) / 255;
  return 78 * d * d - avJ(z * 1.3f) * .8f;
}
static float wvF(float z, float t) {
  float lag = z < avZlo + 90 ? (avZlo + 90 - z) * .035f : 0;
  return avVs * (t - (z - avT0) / avV - .20f - lag) + avJ(z);
} // metres past the rails (negative: still above them)
static float wvTop(float z) {
  return avBig && fabsf(z - 5010.f) < 235 ? -1240
                                          : -640 - 60 * n2(z / 60, 9, 403);
}
static int avPassed(float x, float z) {
  if (avOn == 1) {
    if (fabsf(z - 5010.f) > 255 || x < (-1372.f) + 16)
      return 0;
    return x - (-1372.f) < slF(avT) - slLag(z);
  }
  if (z < avZlo)
    return 0;
  float l = x - tX(z);
  return l > wvTop(z) && l < wvF(z, avT);
}
static float aground(float x, float z) {
  float g = Hq(x, z);
  if (z > Z_GA - 2 && z < Z_GB + 2 && fabsf(x - tX(z)) < 7.5f)
    g = fmaxf(g, tY(z) + 8.7f);
  return g;
}
static void dust(float x, float z, float a, float vs, int sd, float big) {
  if (a <= 0 || a > 9)
    return;
  float h1 = h01(sd, 1, 410), h2 = h01(sd, 2, 410), h3 = h01(sd, 3, 410);
  float k = 1 - expf(-a / 1.5f);
  x += vs * .62f * 1.5f * k + (h3 - .5f) * 12;
  z += (h01(sd, 4, 410) - .5f) * 14 + 3 * sinf(a * .9f + sd) * k;
  V p = v3(x, 60, z);
  if (!vis(v3(x, Hq(x, z) + 20, z), 75 * big))
    return;
  float g = aground(x, z);
  float deep = fmaxf(0, tY(z) - g - 12) * (1 - ss(40, 130, fabsf(x - tX(z))));
  float r_ = (4.5f + 8.5f * h1) * (.38f + 1.55f * (1 - expf(-a / 1.15f))) *
             big * (1 + deep / 150);
  float up = (5 + 33 * h2 * h2) * (1 - expf(-a / 1.7f)) * big +
             deep * h2 * .95f * (1 - expf(-a / .7f));
  p.y = g + r_ * .30f + up;
  float den = (1.15f - .35f * h2) * ss(0, .16f, a) * expf(-a / 3.4f);
  powder(p, r_, den, sd, .35f * a * (h3 > .5f ? 1 : -1));
}
// blocks ride in the toe: same direction and speed as the snow, rolling, never
// thrown about
static void block(float x, float z, float trav, int sd, float rr, float t) {
  float g = aground(x, z);
  float hop = fabsf(sinf(trav / (9 + 7 * h01(sd, 5, 411)) + sd)) * rr * .35f;
  V p = v3(x, g + rr * .55f + hop, z);
  if (!vis(p, rr * 2))
    return;
  blob(p, rr, .86f, sd, M_SLAB, 5900 + (sd & 63), 9, 6, .5f,
       -trav / (rr * 1.3f), v3(0, 0, 1));
}
static void slide(float t, int n) {
  avOn = 1;
  avT = t;
  float F = slF(t), V_ = avFv + avFa * fmaxf(0, t - avFt);
  for (int c = -17; c <= 17; c++) {
    float z = 5010.f + c * 15;
    float lg = slLag(z);
    for (int i = 0; i < 34; i++) {
      int g = fl((F - lg) / 16) - i;
      float d = g * 16 + 16 * h01(c, g, 412);
      if (d < avF0 - lg * .2f - (avFa > 0 ? 0 : 330))
        continue;
      float tb;
      float q = d + lg - avF0;
      if (avFa > 0)
        tb = avFt +
             (q > 0 ? (-avFv + sqrtf(avFv * avFv + 2 * avFa * q)) / avFa : 0);
      else
        tb = avFt + q / avFv;
      dust((-1372.f) + d, z, t - tb, fminf(V_, 80), (c + 40) * 4099 + g, 1.30f);
    }
  }
  for (int i = 0; i < n; i++) {
    float z = 5010.f + (h01(i, 1, 413) - .5f) * 430;
    float off = 2 + 26 * h01(i, 2, 413) * h01(i, 2, 413);
    float d = F - slLag(z) - off;
    if (d < avF0 - 20)
      continue;
    block((-1372.f) + d, z, d, i * 7 + 3,
          1.2f + 4.2f * powf(h01(i, 3, 413), 2.5f), t);
  }
}
static void wave(float z0, float v, float t) {
  avOn = 2;
  avT = t;
  avT0 = z0 - TL;
  avV = v;
  float tail = avT0 + v * t;
  for (int c = fl(fmaxf(tail - 620, avZlo) / 15); c <= fl((tail + 960) / 15);
       c++) {
    float z = c * 15 + 7;
    float top = wvTop(z);
    float f = wvF(z, t);
    if (f < top)
      continue;
    int g1 = fl(fminf(f, 330) / 17);
    for (int g = g1; g >= fl(top / 17) && g > g1 - 34; g--) {
      float l = g * 17 + 17 * h01(c, g, 414);
      float a = (f - l) / avVs;
      dust(tX(z) + l, z, a, avVs, c * 4099 + g + 300, 1.12f);
    }
    if ((c & 1) == 0) {
      int s_ = c * 13 + 5;
      float l = f - 2 - 14 * h01(c, 2, 415);
      if (l > top + 8 && l < 320) {
        float rr = 1.0f + 3.4f * powf(h01(c, 3, 415), 2.5f);
        block(tX(z) + l, z + 6 * (h01(c, 4, 415) - .5f), l - top, s_, rr, t);
      }
    }
  }
}
static void cloudTrack(float front, float t, float spread, float hgt, int n,
                       int seed) {
  n = n * 17 / 10;
  for (int i = 0; i < n; i++) {
    float dp = fmodf(h01(i, 1, seed) * 430 + t * 46, 430);
    float lift = h01(i, 4, seed);
    float bk = ss(0, 150, dp);
    float r = (8 + 30 * h01(i, 2, seed)) * (.30f + .70f * bk);
    float a = t * 2.4f + i;
    float lat = (h01(i, 3, seed) - .5f) * 2 * spread * 1.75f *
                (.40f + .60f * ss(0, 150, dp));
    float pile = hgt * 2.9f * powf(lift, .8f) * ss(4, 170, dp);
    float lean =
        .34f * pile * (1 - ss(120, 330, dp)); // crest hangs over its own foot
    V p = trk(front - dp + lean + 4 * sinf(a), lat, 0);
    float g = fmaxf(Hq(p.x, p.z), tY(p.z) - 14);
    p.y = g + r * .45f + pile + 3.5f * cosf(a);
    puff(p, r, i + seed * 1000, t);
  }
}
static void chunk(V p, float rr, int s, float t) {
  rr = fminf(rr, len(sub(p, C.o)) * .10f);
  blob(p, rr, .9f, s + 77, (s & 3) ? M_SLAB : M_ROCK, 5900 + (s & 255), 9, 6,
       .5f, -t * 5 - s, norm(v3(1, .2f * (h01(s, 8, 8) - .5f), .1f)));
}
// lumps leave the cloud face faster than it moves, arc ahead, hit the snow, and
// get swallowed again
static void ejecta(float t, float f0, float vf, float spread, int n, int seed) {
  for (int i = 0; i < n; i++) {
    float per = 1.5f + .9f * h01(i, 1, seed);
    float a = t / per + h01(i, 2, seed);
    int c = fl(a);
    float k = (a - c) * per;
    int id = i * 31 + c * 7;
    float vr = 20 + 30 * h01(id, 3, seed), vy = 8 + 9 * h01(id, 4, seed),
          lat = (h01(id, 5, seed) - .5f) * 2 * spread;
    if (fabsf(lat) < 5.5f)
      lat += lat < 0 ? -5.5f : 5.5f;
    float y0 = 5 + 9 * h01(id, 6, seed);
    float tl = (vy + sqrtf(vy * vy + 2 * 19 * y0)) / 19;
    float fr = f0 + vf * t;
    float zr, y;
    V p;
    if (k < tl) {
      zr = -12 + vr * k;
      p = trk(fr + zr, lat, 0);
      y = y0 + vy * k - 9.5f * k * k;
    } else {
      float q = k - tl;
      zr = -12 + vr * tl + (vr * .25f - 26) * q;
      p = trk(fr + zr, lat, 0);
      y = fabsf(sinf(q * 7)) * 2.2f * expf(-q * 2);
    }
    float rr = .8f + 3.2f * powf(h01(id, 7, seed), 2);
    float g = fmaxf(Hq(p.x, p.z), tY(p.z) - 14);
    p.y = g + y + rr * .6f;
    if (!vis(p, 6))
      continue;
    chunk(p, rr, id & 1023, t);
    for (int j = 1; j < 4; j++) {
      V q = trk(fr + zr - j * (1.6f + rr), lat, 0);
      q.y = p.y - (k < tl ? (vy - 19 * k) * .045f * j : 0);
      puff(q, rr * (.95f - .2f * j), id + j * 50, t);
    }
    if (k > tl && k - tl < .5f)
      for (int j = 0; j < 5; j++) {
        float q = k - tl;
        V b = trk(fr + zr - 2 + 7 * q * (h01(id, j, 190) - .2f),
                  lat + (h01(id, j, 191) - .5f) * 9 * q * 2, 0);
        b.y = g + 3.5f * q * h01(id, j, 192) * 2;
        puff(b, (1 + 2.2f * q * 3) * (1 - q), id + j * 9 + 400, t);
      }
  }
}
// one big block thrown over the train from behind; lands beside the line ahead
// and bursts
static void bolt(float zl, float tl, float lat, float rr, float t, int s,
                 float v) {
  float k = tl - t;
  if (k > 2.3f || (zl > Z_GA - 24 && zl < Z_GB + 24))
    return;
  V L_ = trk(zl, lat, 0);
  L_.y = fmaxf(Hq(L_.x, L_.z), tY(zl) - 10);
  if (k > 0) {
    float vz = v + 58 + 16 * h01(s, 1, 8);
    float z = zl - vz * k;
    V p = trk(z, lat * mx(1, .35f, k / 2.3f), 0);
    p.y = mx(L_.y, p.y + 16, cl(k / 2.3f, 0, 1)) + k * (27 - k * 11);
    chunk(p, rr, s, t);
    for (int j = 1; j < 5; j++) {
      float kk = k + j * .022f;
      V q = trk(zl - vz * kk, lat * mx(1, .35f, kk / 2.3f), 0);
      q.y = mx(L_.y, q.y + 16, cl(kk / 2.3f, 0, 1)) + kk * (27 - kk * 11);
      puff(q, rr * (.85f - .17f * j), s + j * 17, t);
    }
  } else {
    k = -k;
    for (int j = 0; j < 26; j++) {
      float a = h01(s, j, 9) * 6.28f, q = 1 - expf(-k * 3.2f);
      V p = mad(L_, v3(cosf(a), .25f + 1.1f * h01(s, j, 10), sinf(a) + .5f),
                rr * (1.5f + q * 6 * h01(s, j, 11)));
      p.y -= k * k * 2;
      puff(p, rr * (.30f + q * .8f * h01(s, j, 12)) * (1 - ss(.7f, 1.5f, k)),
           s * 3 + j, t);
    }
    for (int j = 0; j < 9; j++) {
      float a = h01(s, j, 13) * 6.28f;
      V d = v3(cosf(a) * 9, 11 * h01(s, j, 14) + 4, sinf(a) * 9 + 16);
      V p = add(L_, v3(d.x * k, d.y * k - 9.5f * k * k, d.z * k));
      if (p.y > L_.y - .5f)
        chunk(p, rr * (.15f + .25f * h01(s, j, 15)), s + j, t);
    }
  }
}
static float chX0 = -1372, chZ = 5010;
static void slide2(float q, float t, int n, float zo, float sc, int sd) {
  if (q < 20)
    return;
  float x1 = tX(chZ);
  for (int i = 0; i < n; i++) {
    float h = h01(i, 1, sd);
    float up = h01(i, 4, sd);
    float f = 1 - powf(h, 1.45f) * .97f;
    float d = q * f;
    float x =
        chX0 - 20 + d + .20f * 175 * sc * up * ss(120, 480, d) * (f > .7f);
    if (x > x1 + 130)
      x = x1 + 130;
    float w = (105 + .20f * d) * sc;
    float r = (10 + 44 * h01(i, 2, sd)) * ss(0, 190, d) *
              (.45f + .55f * ss(0, .30f, 1 - f + .06f)) *
              (1 + .45f * ss(450, 1300, d)) * sc;
    float a = t * 2.2f + i;
    float z = chZ + zo + (h01(i, 3, sd) - .5f) * 2 * w + 22 * sinf(d / 170);
    if (hasTrain && z > zN - TL - 34 - r) {
      float lim = tX(z) - 26 - r * .95f - 26 * h01(i, 9, sd) - 30 * up;
      if (x > lim)
        x = lim;
    }
    float ed = 2 * h01(i, 3, sd) - 1;
    ed *= ed;
    float y = Hq(x, z);
    puff(v3(x + 5 * sinf(a),
            y + r * .4f + 5 * cosf(a) +
                (1 - f * .50f) * 235 * sc * powf(up, .85f) * ss(90, 480, d) *
                    (1 - .80f * ed),
            z),
         r, i + sd * 37, t);
  }
}
static void slideCloud(float q, float t, int n) {
  slide2(q, t, n * 12 / 10, 0, 1, 160);
  slide2(q - 90, t + 3, n * 4 / 10, -330, .72f, 161);
  slide2(q - 150, t + 5, n * 4 / 10, 325, .70f, 162);
}

static float hmax(float x, float z, float R, float clr) {
  double a = 0;
  int c = 0;
  for (int k = -4; k <= 4; k++)
    for (int m = -4; m <= 4; m++) {
      float h = Hq(x + k * R / 4, z + m * R / 4);
      if (h < 1)
        h = 1;
      a += pow(h / 1000., 10);
      c++;
    }
  return 1000 * pow(a / c, .1) + clr;
}
static V hn(float x, float z, float e) {
  return norm(
      v3(Hq(x - e, z) - Hq(x + e, z), 2 * e, Hq(x, z - e) - Hq(x, z + e)));
}
#define SLX(row) (chX0 + 20 + (row) * 30)
static float chW(float d) { return 22 * sinf(d / 170); }
// the fracture: follows the slope, opens as the slab lets go
static void crackline(float k, float open) {
  int n = 60;
  V pr;
  int have = 0;
  for (int i = 0; i <= n; i++) {
    float a = (float)i / n;
    if (fabsf(a - .42f) > k * .62f) {
      have = 0;
      continue;
    }
    float z = chZ - 235 + 470 * a + 7 * (h01(i, 2, 140) - .5f),
          x = chX0 + 30 - 16 * sinf(a * 3.1416f) + 9 * (h01(i, 1, 140) - .5f) +
              5 * sinf(a * 31);
    float y = Hq(x, z) + 2.2f;
    V p = v3(x, y, z);
    if (have) {
      float w = (3.4f + open * 15) * sinf(a * 3.1416f) + .8f;
      line(pr, p, w + 2.6f, pal(C_PUFF, 0), 2.2f, .99f);
      line(add(pr, v3(1.5f, .6f, 0)), add(p, v3(1.5f, .6f, 0)), w,
           v3(.20f, .10f, .50f), 2, 1);
    }
    pr = p;
    have = 1;
  }
}
// loose snow sifting downhill before anything breaks
static void sift(float t, int n) {
  for (int i = 0; i < n; i++) {
    float t0 = h01(i, 1, 141) * 2.4f, k = t - t0;
    if (k < 0)
      continue;
    float z = chZ - 165 + 330 * h01(i, 2, 141),
          x = chX0 - 10 + 90 * h01(i, 3, 141) * h01(i, 4, 141);
    float dist = k * (16 + 20 * h01(i, 5, 141)) + 4 * k * k;
    V p = v3(x, Hq(x, z), z);
    V pt[34];
    int m = 0;
    float st_ = 5;
    for (float d = 0; d < dist && m < 33; d += st_) {
      pt[m++] = add(p, v3(0, 1.3f, 0));
      V g = hn(p.x, p.z, 5);
      V dn_ = norm(v3(g.x + .12f * (h01(i, m, 142) - .5f) + .05f, 0,
                      g.z + .25f * (h01(i, m, 143) - .5f)));
      p = mad(p, dn_, st_ * .8f);
      p.y = Hq(p.x, p.z);
    }
    for (int j = 1; j < m; j++) {
      float w = (.7f + 2.0f * (float)j / m) * (.6f + .8f * h01(i, 6, 141));
      line(add(pt[j - 1], v3(.4f, -.5f, .8f)), add(pt[j], v3(.4f, -.5f, .8f)),
           w * 1.25f, pal(C_PUFF, 2), 1, .97f);
      line(pt[j - 1], pt[j], w, pal(C_PUFF, 0), 1.3f, .97f);
    }
    if (m > 1) {
      for (int j = 0; j < 5; j++) {
        V q = pt[m - 1 - (j < m ? j / 2 : 0)];
        powder(
            add(q, v3((h01(i, j, 144) - .5f) * 4, 1.5f + 2.2f * h01(i, j, 145),
                      (h01(i, j, 146) - .5f) * 6)),
            (1.8f + 3.2f * h01(i, j, 147)) * fminf(1, k), .55f, i * 7 + j, k);
      }
      for (int j = 0; j < 7; j++) {
        float q = fmodf(t * 1.8f + h01(i, j, 148), 1);
        V b = add(pt[m - 1], v3(q * 9, 3.2f * q * (1.3f - q) * 2 + .4f,
                                (h01(i, j, 149) - .5f) * 8));
        line(b, add(b, v3(.9f, -.2f, 0)), .28f, pal(C_PUFF, 0), 1.4f, .99f);
      }
    }
  }
}
// the slab itself: plates that slide together, then break apart and turn to
// powder
static void slab(float t) {
  for (int rw = 0; rw < 9; rw++)
    for (int c = -2; c < 13; c++) {
      int s = rw * 15 + c + 2;
      float t0 =
          .10f * fabsf(c - 4.5f) + .05f * (8 - rw) + .25f * h01(s, 1, 150);
      float k = t - t0;
      if (k < 0)
        k = 0;
      float d = .5f * (16.5f + 3 * h01(s, 2, 150)) * k * k;
      float x = SLX(rw) + 15 + d, z = chZ - 170 + c * 34 +
                                      (chW(d) - 0) * ss(0, 120, d) +
                                      8 * (h01(s, 3, 150) - .5f) * k;
      float br = ss(12, 90, d);
      V n = hn(x, z, 14);
      V p = v3(x, Hq(x, z), z);
      p = mad(p, n, 1.0f + br * 1.6f * fabsf(sinf(k * 3 + s)));
      V t1 = norm(cross(n, v3(0, 0, 1)));
      if (t1.x < 0)
        t1 = mul(t1, -1);
      V t2 = cross(n, t1);
      float a = br * (h01(s, 4, 150) - .5f) * 2.2f * k,
            b = br * .34f * sinf(k * 2.4f + s);
      V e1 = add(mul(t1, cosf(a)), mul(t2, sinf(a))), e2 = cross(n, e1);
      V e3 = add(mul(n, cosf(b)), mul(e1, sinf(b)));
      e1 = cross(e2, e3);
      if (dot(e1, t1) < 0)
        e1 = mul(e1, -1);
      float sh = 1 - .62f * ss(40, 260, d);
      obox(p, mul(e1, 15.4f * sh), mul(e3, 6.5f),
           mul(e2, 17.4f * sh * (.9f + .1f * h01(s, 5, 150))), M_SLAB, 2,
           6200 + s);
      if (d > 2)
        for (int j = 0; j < 5; j++) {
          float g = ss(2, 95, d);
          float a = fmodf(k * .8f + h01(s, j, 151), 1);
          V w =
              v3(x - 10 * a - d * .10f * a, 0, z + (h01(s, j, 152) - .5f) * 34);
          float rr =
              (2.0f + 15 * g) * (.45f + .8f * a) * (.6f + .6f * h01(s, j, 153));
          w.y = Hq(w.x, w.z) + rr * .4f + g * 20 * a * h01(s, j, 154);
          powder(w, rr, (.25f + .75f * g) * sinf(a * 3.1416f), s * 7 + j,
                 k * .5f);
        }
    }
}
static void runners(float q, float t, int n) {
  n = n * 22 / 10;
  for (int i = 0; i < n; i++) {
    float a = t * (1.0f + .5f * h01(i, 1, 155)) + h01(i, 2, 155);
    float k = a - fl(a);
    float d = q - 18 + 75 * k;
    float z = chZ + (h01(i, 3, 155) - .5f) * 2 * (100 + .18f * q) + chW(d),
          x = chX0 + d;
    if (hasTrain && z > zN - TL - 22 && x > tX(z) - 13)
      continue;
    float rr = 2.0f + 7.5f * powf(h01(i, 4, 155), 2);
    float y = Hq(x, z) + rr * .6f + 15 * k * (1 - k) * 4 * h01(i, 5, 155);
    chunk(v3(x, y, z), rr, i + 300, t);
    puff(v3(x - rr * 1.8f, y, z), rr * .9f, i + 90, t);
    puff(v3(x - rr * 3.2f, y, z + 1), rr * .7f, i + 190, t);
  }
}
static void focusLines(float a, V c, float fx, float fy, int seed) {
  if (a <= 0)
    return;
  float R = hypotf(W, H) * .5f;
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++) {
      float dx = x - fx * W, dy = y - fy * H;
      float r_ = hypotf(dx, dy) / R;
      if (r_ < .42f)
        continue;
      float an = (atan2f(dy, dx) / 6.28319f + .5f) * 150;
      int b = fl(an);
      if (b >= 150)
        b = 0;
      float h = h01(b, seed, 220);
      if (h > .62f * a)
        continue;
      float r0 = .50f + .42f * h01(b, seed, 221);
      float w = (r_ - r0) * (.45f + .7f * h01(b, seed, 222));
      if (fabsf(an - fl(an) - .5f) < w)
        col[(size_t)y * W + x] = mix(col[(size_t)y * W + x], c, .94f);
    }
}
static void glint(V p, float a, float rot) {
  if (a <= 0)
    return;
  V q = tocam(p);
  float cx = C.cx + q.x * C.f / q.z, cy = C.cy - q.y * C.f / q.z;
  V warm = v3(1, .95f, .66f), wh = v3(1, 1, .96f);
  float aa = cl(a, 0, 1);
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++) {
      size_t i = (size_t)y * W + x;
      float dx = (x - cx) / S, dy = (y - cy) / S;
      float R = hypotf(dx, dy);
      int g = grp[i];
      V c = col[i];
      // spill, in stroke-edged steps that follow the marks already there
      float jag;
      if (g == M_SKY) {
        float al = dx * .985f + dy * .17f, ac = dy * .985f - dx * .17f;
        int rw = fl(ac / 21);
        jag = 150 * (h01(rw, fl(al / 170 + h01(rw, 1, 230) * 5), 231) - .5f);
      } else
        jag = 34 * NT(gl, (int)(x * 4 / S), (int)(y * 9 / S)) +
              16 * NT(gm, (int)(x * 2 / S), (int)(y * 5 / S));
      float b = (R * (dy > 0 ? 1.25f : 1) + jag) / (.25f + .75f * aa);
      float lv = b < 120   ? .88f
                 : b < 235 ? .60f
                 : b < 390 ? .36f
                 : b < 600 ? .17f
                           : 0;
      if (g != M_SKY)
        lv *= .80f;
      if (lv > 0)
        c = mix(c, warm, lv * aa);
      if (dy > 0 && g != M_SKY) {
        float fall = 1 - ss(0, 560, dy); // light running back down the track
        if (g == M_RAIL)
          c = mix(c, wh, .95f * aa * fall);
        else {
          float w = 7 + dy * .30f;
          if (fabsf(dx + dy * .02f) < w) {
            float st_ = h01(fl(dy / (3 + dy * .030f)), fl(dx / (5 + dy * .05f)),
                            233 + boil);
            if (st_ > .50f)
              c = mix(c, warm, .62f * aa * fall * (1 - fabsf(dx) / w * .6f));
          }
        }
      }
      // four points, tallest upright; dry brush at the tips
      if (R > 1) {
        float an = atan2f(-dy, dx) - rot;
        float k = roundf(an / 1.5708f);
        float th = an - k * 1.5708f;
        float al = R * cosf(th), v = R * sinf(th);
        float wa = k * 1.5708f + rot;
        float up = sinf(wa);
        float ln = mx(430, up > 0 ? 760 : 470, up * up) * (.20f + .80f * aa);
        float tt = al / ln;
        if (tt < 1) {
          float w = (23 * powf(1 - tt, 3.1f) + 3.0f * (1 - tt) + .5f) *
                    (.35f + .65f * aa);
          float e = cl((w - fabsf(v)) * S + .5f, 0, 1);
          if (e > 0) {
            float dry = tt > .42f ? (h01(fl(v * .9f), fl(al / 46), 234 + boil) >
                                             (tt - .42f) * 1.05f
                                         ? 1
                                         : .25f)
                                  : 1;
            c = mix(c, mix(wh, warm, tt * .9f), e * dry * (1 - .45f * tt));
          }
        }
        float an2 = an - .7854f;
        float k2 = roundf(an2 / 1.5708f), t2 = an2 - k2 * 1.5708f;
        float a2 = R * cosf(t2), v2 = R * sinf(t2), l2 = 165 * aa,
              q2 = a2 / (l2 + .01f);
        if (q2 < 1) {
          float w = 7.5f * powf(1 - q2, 2.2f) * aa;
          float e = cl((w - fabsf(v2)) * S + .5f, 0, 1);
          c = mix(c, warm, e * .85f * (1 - q2 * .6f));
        }
      }
      float cr = 19 * aa + 2.5f * NT(gl, x * 2, y * 2);
      if (R < cr)
        c = wh;
      col[i] = c;
    }
}
static int bfr = 0;
static int bpass = 0, hasB = 0;
static V bpC, bdC;
static float bfs, bfb;
static Wing bWG;
static int dry = 0;
static void frame(int s, float D, float t, int fr, int fps);
static void frame(int s, float D, float t, int fr, int fps) {
  float u = t / D;
  float v = 108;
  nP = nStat;
  nL = 0;
  nPF = 0;
  avOn = 0;
  avZlo = -1e9;
  avBig = 0;
  dynStruct = 0;
  boil = (fps < 24 ? fr / 4 : fr / 3) % 4;
  tunl = 0;
  hasTrain = 1;
  headl = 0;
  hlSoft = s == 1;
  hlOcc = s == 4;
  smearK = 0;
  sunline = -1e9;
  bankA = 1;
  smon = 1;
  sme = 230;
  airA = 0;
  clearR = 18;
  clearB = 40;
  collapse0 = 1e9;
  starson = 1;
  cloudson = 1;
  camV = v3(0, 0, 0);
  V MOON = norm(v3(.50f, .56f, -.42f)), DAWN = norm(v3(.90f, .20f, -.22f)),
    GOLD = norm(v3(.86f, .30f, .38f));
  SUN_ = MOON;
  float wA = 0;
  V wC = {1, .98f, .92f};
  int wR = 0;
  int imp = 0;
  V foc;
  V o, at;
  int fal = 0;
  float fT0 = 0, fR = 15, fW = 1, fY = .10f * sinf(1.3f * t + .5f);
  gustT = -9;
  flutter = 0;
  quA = 0;
  quT = t;
  trBlur = 0;
  float punch = 0, foc_ = 0;
  V fcol = {1, 1, .95f};
  float gA = 0, gR = 0;
  V gP = {0, 0, 0};
  V fp, fd;
  float ff = 0, fs = 2, fb = 0, ft = 0;
  float e = .5f - .5f * cosf(u * 3.14159f);
  float zv = 0; // camera follows the train at this speed
#define NOSE(z0, sp)                                                           \
  zN = (z0) + (sp) * t;                                                        \
  shZ0 = (z0);                                                                 \
  shV = (sp);                                                                  \
  shT = t;
  trBlur = (s == 0 || s == 4 || s == 8 || s == 12 || s == 13 || s == 14 ||
            s == 17 || s == 15)
               ? 1
               : 0;
  switch (s) {
  case 0:
    setlook(0);
    NOSE(1290, v);
    clearB = 330;
    o = v3(mx(330, 300, e), mx(19, 27, e), mx(1350, 1430, e));
    at = v3(-2500, mx(1000, 880, e), 2480);
    look(o, at, mx(50, 53, e), 0, 0, t);
    headl = 1;
    foc = trk(zN - 100, 0, 0);
    sme = 330;
    fal = 1;
    fp = add(o, v3(-9.5f - 1.1f * t, 2.0f + .55f * t, -10 + 4.2f * t));
    fd = norm(v3(-.22f, .10f, 1));
    fs = 2.3f;
    fR = 13;
    gustT = 3.2f;
    break;
  case 1:
    setlook(0);
    {
      float z0 = 1665;
      NOSE(z0, v);
      trBlur = 1;
      float zc_ = 2035;
      o = trk(zc_, 3.9f, .75f);
      float dz = zN - zc_;
      float h = ss(-24, 70, dz);
      V a = trk(fminf(zN, zc_ - 8), 0, 2);
      V b = trk(fmaxf(zN - 70, zc_ + 40), 0, 3);
      at = mix(a, b, h);
      if (h > 0 && h < 1) {
        float an = h * 3.1416f;
        at = add(o, v3(-sinf(an) * 20, 1.2f, -cosf(an) * 20));
      }
      look(o, at, mx(36, 66, ss(-300, 0, dz)), mx(0, .07f, h),
           dz > -110 && dz < TL + 20 ? 2.0f * ss(-110, 0, dz) : .1f, t);
      headl = 1;
      foc = o;
      airA = dz > -20 ? .8f : 0;
      airC = v3(.62f, .72f, 1);
      airN = 60;
    }
    break;
  case 2:
    setlook(.05f);
    NOSE(2060, v);
    {
      float lz = mx(128, 2, e);
      o = trk(zN - lz, mx(15, 10.0f, u), mx(3.6f, 3.2f, u));
      at = trk(zN - lz + mx(8, 24, e), -1, mx(3.6f, 3.3f, u));
      look(o, at, 52, -.03f + .03f * vn(t * .7f, 30), .45f, t);
      zv = v;
      headl = 1;
      foc = o;
      airA = .7f;
      airC = v3(.55f, .66f, 1);
      airN = 60;
      fal = 1;
      float k = ss(.05f, .55f, u);
      fp = trk(zN - lz + mx(1.0f, 5.2f, k) + 1.0f * ss(.55f, 1, u),
               mx(13.5f, 7.6f, k), mx(5.6f, 4.1f, k));
      fd = tT(zN);
      fs = 1.45f;
      fR = 16;
      gustT = 4.2f;
      fW = .8f;
      fY = .9f * ss(.58f, .68f, u) * (1 - ss(.80f, .90f, u));
    }
    break;
  case 3:
    setlook(.1f);
    NOSE(2816, v);
    {
      float lz = mx(33.6f, 32.0f, u);
      o = trk(zN - lz, 2.45f, mx(.42f, .62f, u));
      at = trk(zN - lz + 3.2f, 1.15f, .62f);
      look(o, at, 66, .10f, 1.5f, t);
      zv = v;
      punch = .25f;
      headl = 1;
      foc = o;
      airA = .6f;
      airC = v3(.66f, .60f, 1);
      airN = 60;
    }
    break;
  case 4:
    setlook(mx(.25f, .55f, u));
    NOSE(3300, v);
    SUN_ = norm(mix(MOON, DAWN, .35f));
    {
      float a = mx(-.35f, .95f, e);
      float zc_ = 3830;
      V c = trk(zc_, 0, 0);
      o = add(c, v3(cosf(a) * mx(235, 185, e), mx(-88, 62, e),
                    -sinf(a) * 260 + mx(60, 120, e)));
      at = add(trk(mx(3720, zN - 90, ss(0, .7f, u)), 0, 0),
               v3(0, mx(6, -6, u), 0));
      look(o, at, mx(58, 48, u), mx(.10f, -.04f, u), 0, t);
      headl = .8f;
      foc = trk(zN - 90, 0, 0);
      sme = 300;
    }
    break;
  case 5:
    setlook(.66f);
    NOSE(4300, v);
    SUN_ = norm(mix(MOON, DAWN, .6f));
    {
      o = trk(zN + mx(19, 5.2f, e), mx(4.6f, -2.9f, e), mx(3.6f, 1.35f, e));
      at = trk(zN - mx(6, 7, e), 0, 2.0f);
      look(o, at, mx(44, 58, u), mx(.02f, -.13f, u), 1.0f, t);
      zv = v;
      punch = .30f;
      headl = .7f;
      foc = trk(zN - 40, 0, 0);
      airA = .8f;
      airC = v3(.80f, .62f, 1);
      airN = 80;
    }
    break;
  case 6:
    setlook(.98f);
    SUN_ = DAWN;
    hasTrain = 0;
    sunline = mx(1550, 560, ss(0, .85f, u));
    smon = 0;
    {
      o = v3(mx(160, 60, e), mx(760, 820, e), mx(4420, 4490, e));
      at = v3(-1560, mx(1120, 1040, e), 5030);
      look(o, at, mx(46, 34, e), 0, 0, t);
      foc = at;
      fal = 1;
      fp = add(o, v3(-17 - 3 * t, mx(-2.4f, 2.5f, u), mx(-6, 15, u)));
      fd = norm(v3(-.25f, .12f, 1));
      fR = 12;
      fs = 2.6f;
    }
    break;
  case 7:
    setlook(1);
    SUN_ = DAWN;
    hasTrain = 0;
    smon = 0;
    {
      clearR = 150;
      avF0 = 380;
      avFv = 78;
      avFa = 0;
      avFt = 0;
      float q = slF(t);
      punch = .2f;
      float x = chX0 + q;
      float zz = chZ + 22 * sinf(q / 170);
      V f = v3(x, Hq(x, zz), zz);
      o = v3(x + mx(330, 265, u), 0, chZ - mx(95, 20, e));
      {
        double a = 0;
        int c = 0;
        for (int k = -4; k <= 4; k++)
          for (int m = -4; m <= 4; m++) {
            float h = Hq(o.x + k * 32, o.z + m * 32);
            if (h < 1)
              h = 1;
            a += pow(h / 1000., 10);
            c++;
          }
        o.y = 1000 * pow(a / c, .1) + mx(34, 22, u);
        float g = 0;
        for (int k = 1; k < 8; k++) {
          float w = k / 9.f;
          float h = Hq(mx(o.x, f.x, w), mx(o.z, f.z, w)) - (f.y + 15) * w;
          h /= (1 - w);
          if (h > g)
            g = h;
        }
        (void)g;
      }
      at = add(f, v3(-90, mx(34, 40, u), 0));
      look(o, at, 62, mx(-.06f, .12f, u), 1.5f, t);
      foc = f;
      slide(t, 46);
    }
    break;
  case 8:
    setlook(1);
    SUN_ = DAWN;
    NOSE(4650, v);
    {
      clearR = 130;
      o = v3(mx(262, 212, e), mx(186, 163, e), mx(5180, 5215, e));
      at = v3(tX(4990) - mx(110, 0, e), mx(205, 158, e), mx(4930, 5060, e));
      look(o, at, mx(64, 56, e), 0, .5f + u, t);
      foc = trk(zN - 60, 0, 0);
      sme = 420;
      avZlo = 4790;
      avBig = 1;
      wave(4650, v, t);
    }
    break;
  case 9:
    setlook(1.05f);
    SUN_ = DAWN;
    NOSE(4640, v);
    {
      o = trk(zN - mx(105, 158, e), mx(3.4f, 4.4f, e), mx(5.6f, 6.4f, e));
      at = trk(zN - mx(210, 235, e), mx(-2, 1, u), mx(6, 10, u));
      look(o, at, 60, .07f * sinf(t * 1.3f), 1.5f + u, t);
      zv = v;
      foc = trk(zN - 90, 0, 0);
      wave(4640, v, t);
      punch = .25f;
      airA = .6f;
      airC = v3(1, .90f, .80f);
      airN = 60;
      fal = 1;
      fp = trk(zN - mx(128, 166, e), -3.2f, 9.2f);
      fd = tT(zN);
      fs = 1.5f;
      fR = 19;
      gustT = 2.7f;
      fW = 1.5f;
      fY = 1.9f * ss(.50f, .66f, u) * (1 - ss(.76f, .94f, u));
    }
    break;
  case 10:
    setlook(1.1f);
    SUN_ = DAWN;
    NOSE(4660, v);
    {
      o = trk(zN + mx(-34, 14, e), mx(19, 13, e), mx(-1.0f, 2.8f, e));
      at = trk(zN - mx(26, 7, e), 0, mx(5.5f, 3, e));
      look(o, at, mx(62, 56, u), mx(.17f, -.10f, e), 1.3f, t);
      zv = v;
      foc = trk(zN - 40, 0, 0);
      punch = .22f;
      airA = .8f;
      airC = v3(1, .92f, .80f);
      airN = 70;
      wave(4660, v, t);
    }
    break;
  case 11:
    setlook(1.12f);
    SUN_ = DAWN;
    NOSE(5300, v);
    {
      o = trk(zN + .6f, 0, 2.55f);
      at = trk(zN + 70, 0, 2.4f + 1.5f * (1 - u));
      look(o, at, mx(62, 78, u),
           (tX(zN + 60) - 2 * tX(zN + 30) + tX(zN)) * .05f, 1.1f, t);
      zv = v;
      hasTrain = 0;
      foc = trk(zN + 90, 0, 0);
      airA = 1;
      airC = v3(1, .92f, .82f);
      airN = 110;
      fal = 1;
      fp = trk(zN + 9, mx(2.4f, 1.0f, e), 4.3f - 1.0f * ss(.22f, .52f, u));
      fd = tT(zN + 9);
      fs = 1.15f;
      fR = 20;
      gustT = 1.0f;
      fW = .8f;
      wave(5300, v, t);
      punch = .2f;
    }
    break;
  case 12:
    setlook(1.15f);
    SUN_ = DAWN;
    NOSE(5651, v);
    {
      o = trk(mx(5770, 5800, u), mx(58, 50, u), mx(7, 12, u));
      at = trk(cl(zN - mx(60, 175, ss(.1f, .8f, u)), 5600, 5860), -1,
               mx(7, 20, u));
      look(o, at, 58, mx(-.06f, .05f, u), mx(.4f, 2.2f, ss(.35f, .6f, u)), t);
      foc = trk(5740, 0, 0);
      wave(5651, v, t);
    }
    break;
  case 13:
    setlook(1.2f);
    SUN_ = DAWN;
    NOSE(6047, v);
    collapse0 = 0;
    {
      clearR = 95;
      o = trk(mx(6270, 6400, e), mx(112, 74, e), mx(-26, 2, e));
      at = trk(cl(zN - TL + mx(95, -20, ss(0, .6f, u)), 6120, 6390), 0,
               mx(-16, -30, u));
      punch = .2f;
      look(o, at, mx(60, 56, u), mx(.08f, -.10f, u), .8f + .7f * u, t);
      foc = trk(cl(zN - 120, 6100, 6500), 0, -20);
      sme = 260;
      dynStruct = 1;
      wave(6047, v, t);
    }
    break;
  case 14:
    setlook(1.2f);
    SUN_ = DAWN;
    NOSE(6515, v);
    punch = .2f;
    collapse0 = 0;
    {
      clearR = 60;
      V b = trk(6352, 92, 0);
      o = v3(b.x, tY(6352) + mx(-26, 5, u), b.z);
      at = trk(mx(6362, 6440, ss(0, 1, u)), 0, mx(-12, -8, u));
      look(o, at, 70, mx(-.10f, .16f, u), .6f + 1.6f * u, t);
      foc = trk(6330, 0, -20);
      for (int i = 0; i < 26; i++) {
        float t0 = .05f + 1.5f * h01(i, 1, 192);
        float k = t - t0;
        if (k < 0)
          continue;
        V p = trk(6330 + 140 * (t0 / 1.55f) + 30 * (h01(i, 2, 192) - .5f),
                  6 + 46 * h01(i, 3, 192) * fminf(1, .35f + k * .6f),
                  -3 + 3 * k - 8 * k * k);
        float r = .7f + 2.0f * powf(h01(i, 4, 192), 2);
        if (p.y < Hq(p.x, p.z) + r)
          continue;
        V a = norm(v3(sinf(k * 3 + i), .4f, cosf(k * 2.4f + i)));
        V c = norm(cross(a, v3(.3f, 1, 0)));
        int st_ = h01(i, 5, 192) < .55f;
        if (st_)
          obox(p, mul(a, r * 4.2f), mul(c, .28f), mul(cross(a, c), .28f),
               M_STEEL, 0, 480 + i % 16);
        else
          obox(p, mul(a, r * 1.5f), mul(c, r * .35f), mul(cross(a, c), r * .9f),
               M_CONC, 0, 480 + i % 16);
      }
      dynStruct = 1;
      wave(6515, v, t);
    }
    break;
  case 15:
    setlook(1.25f);
    SUN_ = DAWN;
    NOSE(6731, v);
    punch = .2f;
    {
      float a = ss(.50f, .80f, u);
      o = trk(mx(6666, 6652, u), mx(12, 16, u), mx(10, 6.0f, u));
      at = trk(fminf(mx(zN + 30, 6716, ss(.05f, .35f, u)), 6716), 0,
               mx(4, 5, u));
      at = mix(at, trk(6612, -3, 24), a * .62f);
      look(o, at, mx(60, 64, u), mx(-.07f, .06f, u), 1 + a * 1.6f, t);
      zv = 0;
      foc = trk(6640, 0, 0);
      wave(6621, v, t);
      airA = .4f;
      airC = v3(1, .94f, .84f);
      airN = 50;
    }
    break;
  case 16:
    setlook(2);
    SUN_ = GOLD;
    tunl = 1;
    smon = 0;
    NOSE(6800, v);
    {
      float k = ss(.42f, .56f, u);
      V a =
          trk(zN + mx(13, 5.5f, ss(0, .42f, u)),
              mx(-2.4f, 2.6f, ss(0, .42f, u)), mx(1.2f, 3.2f, ss(0, .42f, u)));
      if (u < .48f) {
        o = a;
        at = trk(zN - 8, 0, 2.2f);
        look(o, at, 72, mx(.22f, -.25f, u / .48f), 1.2f, t);
      } else {
        float z = mx(7372, 7682, (u - .48f) / .52f);
        zN = z - 6;
        hasTrain = 0;
        o = trk(z, 0, 2.7f);
        at = trk(z + 60, 0, 2.6f);
        look(o, at, mx(84, 60, ss(.48f, 1, u)), .35f * (1 - ss(.48f, .75f, u)),
             1.0f, t);
        fal = 1;
        fp = trk(z + 7, .3f, 3.5f);
        fd = v3(0, 0, 1);
        fs = 1.05f;
        fR = 19;
        fW = .7f;
        gustT = 3.7f;
      }
      zv = 80;
      foc = o;
      airA = 1;
      airC = u < .48f ? v3(1, .36f, .60f) : v3(1, .82f, .20f);
      airN = 110;
      wA = u < .5f ? 1 - t * 2.6f : (u - .93f) * 15;
      wC = u < .5f ? v3(1, .95f, .90f) : v3(1, .98f, .86f);
      wR = u < .5f;
    }
    break;
  case 17:
    setlook(1.92f);
    SUN_ = GOLD;
    NOSE(7702, v);
    {
      float w = ss(7770, 7930, zN);
      o = trk(7812, mx(12, 9, u), mx(1.5f, 2.4f, u));
      float an = w * 2.95f;
      V a = trk(7706, 0, 5);
      at = mix(a, trk(fmaxf(zN - 6, 7706), 0, 3), ss(7712, 7790, zN));
      if (w > 0) {
        V d = sub(at, o);
        at = w < 1 ? add(o, v3(-sinf(an) * 24 + 0 * d.x, mx(1.6f, 2.2f, w),
                               -cosf(an) * 24))
                   : trk(7950, 0, 3);
        if (w >= 1)
          at = add(o, v3(-sinf(2.95f) * 24, 2.2f, -cosf(2.95f) * 24));
      }
      look(o, at, mx(44, 64, w), mx(.05f, -.07f, w),
           zN > 7640 && zN < 7930 ? 2.2f : .5f, t);
      foc = trk(7745, 0, 0);
      float q = t - .02f;
      if (q > 0) {
        for (int i = 0; i < 90; i++) {
          float a_ = h01(i, 3, 194) * 6.28f,
                k = 1 - expf(-q * (1.6f + h01(i, 1, 194)));
          V p = trk(7704 + k * (8 + 30 * h01(i, 4, 194)),
                    cosf(a_) * (4 + k * 17 * h01(i, 5, 194)),
                    2.5f + fabsf(sinf(a_)) * (3 + k * 12) + k * 3);
          float zl = zN - 4;
          if (p.z > zl)
            p.z = zl;
          p.y = fmaxf(p.y, Hq(p.x, p.z) + 1);
          powder(p, (2 + 5 * h01(i, 2, 194)) * (.4f + 1.1f * k),
                 1.1f * expf(-q / 1.1f), i + 1500, q * .6f);
        }
      }
      foc_ = q > 0 && q < .42f ? 1 - q * 2 : 0;
      fcol = v3(1, 1, .95f);
      fal = 1;
      float k = t + .12f;
      fp = trk(7706 + 34 * k, mx(1, 5.2f, ss(0, 1.6f, k)), 6 + 1.1f * k);
      fd = norm(v3(.10f, .12f, 1));
      fs = 1.7f;
      fR = 17;
      gustT = .45f;
      fT0 = 0;
    }
    break;
  case 18:
    setlook(2);
    SUN_ = GOLD;
    NOSE(8900, v);
    {
      float lz = mx(12, 66, e);
      o = trk(zN - lz, mx(-15, -11, e), mx(2.0f, 3.6f, e));
      at = trk(zN - lz + mx(9, 5, u), 6, mx(4.6f, 5.6f, u));
      look(o, at, mx(58, 62, u), mx(-.05f, .04f, u), .4f, t);
      zv = v;
      foc = trk(zN - lz, 0, 0);
      airA = .6f;
      airC = v3(1, .98f, .88f);
      airN = 70;
      fal = 1;
      fp =
          trk(zN - lz + mx(2, 6.5f, u), mx(-8.5f, -6.5f, u), mx(5.2f, 6.2f, u));
      fd = tT(zN);
      fs = 1.25f;
      fR = 13;
      fW = 1.1f;
      gustT = 3.6f;
    }
    break;
  case 19:
    setlook(2);
    SUN_ = GOLD;
    NOSE(9560, v);
    clearB = 310;
    {
      o = v3(mx(70, 215, e), mx(12, 44, e), mx(9660, 10120, u));
      at = mix(trk(zN - 60, 0, 8), add(trk(zN - 100, 0, 0), v3(-300, 105, 60)),
               e);
      look(o, at, mx(50, 54, u), 0, .15f, t);
      foc = trk(zN - 90, 0, 0);
      sme = 330;
      fal = 1;
      fp = add(
          o, add(mul(C.F, mx(13, 17, u)),
                 add(mul(C.R, mx(-7, 6.5f, u)), mul(C.U, mx(4.6f, 2.6f, u)))));
      fd = norm(add(tT(zN), mul(C.R, .25f)));
      fs = 1.6f;
      fR = 11;
      fW = 1.0f;
    }
    break;
  case 20:
    setlook(1);
    SUN_ = DAWN;
    hasTrain = 0;
    smon = 0;
    {
      float q = ss(.10f, .42f, u);
      V c = v3(chX0 + 34, 0, chZ);
      c.y = Hq(c.x, c.z);
      o = v3(chX0 + mx(265, 215, e), 0, chZ - mx(150, 105, e));
      o.y = hmax(o.x, o.z, 40, mx(70, 50, e));
      at = add(c, v3(mx(10, 34, e), mx(16, -14, e), mx(24, 8, e)));
      look(o, at, mx(54, 46, e), .02f * vn(t * 3, 31) * q, 2.6f * q, t);
      foc = c;
      sift(t - .7f, 34);
      crackline(ss(.62f, .98f, u), 0);
      if (t > 1) {
        for (int i = 0; i < 7; i++) {
          float k = .16f * (t - 1) * (t - 1) * (.5f + h01(i, 1, 156));
          float x = chX0 + 10 + 130 * k, z = chZ - 120 + 240 * h01(i, 2, 156);
          float rr = .5f + 1.1f * h01(i, 3, 156);
          chunk(v3(x, Hq(x, z) + rr * .6f, z), rr, i * 4 + 801, t);
        }
      }
    }
    break;
  case 21:
    setlook(1.02f);
    SUN_ = DAWN;
    NOSE(4330, v);
    {
      quT = t;
      quA = ss(.25f, 1.1f, t) * (1 - .35f * ss(3.6f, 4.5f, t)) * 1.75f;
      o = trk(zN + mx(24, 7, e), mx(7.5f, 5.4f, e), mx(3.8f, 1.7f, e));
      at = trk(zN - mx(12, 20, e), 0, mx(2.2f, 2.4f, e));
      {
        float q = quA;
        quA = 0;
        o = trk(zN + mx(20, 9, e), mx(8.0f, 7.2f, e), mx(4.4f, 2.2f, e));
        at = trk(zN - mx(12, 18, e), 0, 2.3f);
        quA = q;
      }
      look(o, at, mx(50, 58, u),
           mx(-.05f, .12f, u) + .05f * quA * sinf(t * 13) * .6f, 1.4f * quA, t);
      zv = v;
      headl = .4f;
      foc = trk(zN - 40, 0, 0);
      airA = .7f;
      airC = v3(1, .88f, .78f);
      airN = 60;
      punch = .2f;
      fal = 1;
      {
        float q = quA;
        quA = 0;
        fp = trk(zN - 9 + 5 * ss(.6f, 4.2f, t), 3.4f,
                 6.2f + 2.8f * ss(.8f, 3.4f, t));
        quA = q;
      }
      fd = norm(add(tT(zN), v3(0, .25f * ss(1.2f, 2, t), 0)));
      fs = 1.3f;
      fR = 19;
      gustT = 1.0f;
      fW = 1.6f;
      flutter = ss(.7f, 1.7f, t) * (1 - ss(2.4f, 3.8f, t));
      foc_ = t > 1.0f && t < 1.35f ? .9f : 0;
      for (int i = 0; i < 40; i++) {
        float k = fmodf(t * 1.9f + h01(i, 1, 157), 1);
        V p =
            trk(zN + 30 - 90 * h01(i, 2, 157), (h01(i, 3, 157) - .5f) * 16, 0);
        p.y =
            Hq(p.x, p.z) + quA * 1.6f * k * (1 - k) * 4 * h01(i, 4, 157) * .6f;
        if (fabsf(p.x - tX(p.z)) < 2.3f)
          continue;
        blob(p, .10f + .18f * h01(i, 5, 157), 1, i, M_ROCK, 5800 + i, 6, 4, .5f,
             k * 6, v3(1, 0, 0));
      }
    }
    break;
  case 22:
    setlook(1.02f);
    SUN_ = DAWN;
    NOSE(4820, v);
    {
      float q = t / D;
      quT = t + .35f;
      float lz = 30.0f;
      V a = trk(zN - lz, 2.35f, .50f), b = trk(zN - lz + 3.1f, 1.0f, .75f);
      quA = 1.05f * (1 - ss(.72f, .80f, q));
      o = a;
      at = b;
      look(o, at, 64, mx(.14f, .02f, q), 3.0f, t);
      zv = v;
      foc = o;
      airA = .6f;
      airC = v3(1, .88f, .78f);
      airN = 60;
      foc_ = q > .70f && q < .95f ? 1 : 0;
      fcol = v3(1, .96f, .70f);
      imp = q > .70f && q < .76f;
    }
    break;
  case 23:
    setlook(1);
    SUN_ = DAWN;
    hasTrain = 0;
    smon = 0;
    {
      o = v3(chX0 + mx(290, 440, e), 0, chZ - mx(140, 205, e));
      o.y = hmax(o.x, o.z, 40, mx(54, 92, e));
      V c = v3(chX0 + mx(34, 150, ss(.1f, 1, u)), 0, chZ + 10);
      c.y = Hq(c.x, c.z);
      at = add(c, v3(0, 10, 0));
      look(o, at, mx(46, 60, e), mx(.0f, -.07f, u), mx(1.6f, 3.0f, u), t);
      foc = c;
      crackline(1, cl(t * 1.1f, 0, 2.2f));
      slab(t - .35f);
      avF0 = 290;
      avFv = 0;
      avFa = 16.5f;
      avFt = .35f;
      slide(t, 26);
      avOn = 0;
      sift(4, 20);
      imp = t > .29f && t < .36f;
    }
    break;
  case 24:
    setlook(1.08f);
    SUN_ = DAWN;
    NOSE(5080, v);
    {
      float zz = zN - 168;
      V bp = trk(zz, 2.7f, 7.6f);
      o = trk(zz + mx(3.1f, 1.9f, e), mx(4.0f, 3.4f, e), mx(8.1f, 7.85f, e));
      at = add(bp, v3(0, .05f, 0));
      at = mix(at, trk(zz + .5f, 2.7f, 7.65f), .8f);
      look(o, at, mx(42, 34, e), -.08f, .35f, t);
      zv = v;
      foc = trk(zz, 0, 0);
      cloudTrack(zN - TL + 4, t, 60, 40, 460, 11);
      ejecta(t, 5080 - TL + 4, v, 44, 36, 21);
      fal = 1;
      float up = ss(.74f, 1.05f, u);
      fp = add(bp, v3(.6f * up, 2.6f * up * up, 3.5f * up * up));
      fd = norm(add(tT(zz), v3(0, .7f * up, 0)));
      fs = 1.0f;
      fR = 19;
      fW = .12f;
      fT0 = .4f;
      flutter = .7f * ss(.45f, .6f, u);
      {
        float lk = ss(.10f, .38f, u) * (1 - ss(.54f, .78f, u)),
              lb = ss(.18f, .50f, u) * (1 - ss(.60f, .90f, u));
        fY = -1.95f * lk;
        fd = norm(add(fd, mul(norm(cross(v3(0, 1, 0), tT(zz))), -.38f * lb)));
        fb += .30f * lb;
      }
      airA = .5f;
      airC = v3(1, .90f, .82f);
      airN = 50;
      punch = .3f;
      foc_ = u > .64f && u < .80f ? .8f : 0;
    }
    break;
  case 25:
    setlook(1.86f);
    SUN_ = norm(v3(.27f, .105f, 1));
    {
      float T1 = 10.6f;
      float q = cl(t / T1, 0, .9985f);
      float Lg = -logf(1 - q);
      float dd = 9 + 34 * Lg + 17 * Lg * Lg * Lg + .9f * powf(Lg, 4.4f);
      float zc = 12700;
      {
        int n = (int)(t * 24);
        for (int i = 0; i < n; i++)
          zc += v / 24 * (1 - .93f * ss(.42f, .95f, i / 24.f / T1));
      }
      zN = zc + dd + TL;
      shZ0 = zN;
      shT = 0;
      shV = v;
      hasTrain = t < T1 - .12f;
      float h = mx(3.4f, 4.9f, ss(.1f, .9f, t / T1));
      o = trk(zc, mx(3.0f, .9f, ss(0, .6f, t / T1)), h);
      at = trk(zc + 300, mx(-2, 4, ss(0, .7f, t / T1)),
               mx(3.0f, 17, ss(0, .8f, t / T1)));
      look(o, at, mx(62, 46, ss(.1f, .95f, t / T1)),
           mx(.05f, 0, ss(0, .4f, t / T1)), .5f * (1 - ss(.2f, .7f, t / T1)),
           t);
      zv = v * (1 - ss(.42f, .80f, t / T1));
      foc = trk(zc + 70, 0, 0);
      airA = .55f * (1 - ss(.35f, .7f, t / T1));
      airC = v3(1, .95f, .80f);
      airN = 60;
      fal = t < 8.4f;
      float k = ss(.40f, .74f, t / T1);
      fp = trk(zc + mx(6.2f, 15, k), mx(5.6f, 17, k * k),
               mx(4.3f, 14, k * k) + h - 3.4f);
      fd = norm(v3(.75f * k, .28f * k, 1));
      fb = -.6f * k;
      fs = 1.05f;
      fR = 14;
      fW = .7f;
      gustT = 2.6f;
      float g = t - (T1 - .42f);
      gA = g < 0 ? 0
                 : (g < .26f   ? 1.10f * ss(0, .26f, g)
                    : g < .42f ? mx(1.10f, 1, ss(.26f, .42f, g))
                               : 1 - ss(.42f, 1.45f, g));
      gR = -.55f + 1.25f * ss(-.1f, 1.5f, g);
      gP = trk(zN - TL, 0, 3.4f);
    }
    break;
  }
  {
    float g = Hq(C.o.x, C.o.z);
    if (s != 16 && C.o.y < g + .7f)
      C.o.y = g + .7f;
  }
  fal = 0;
  if (bpass)
    return;
  if (punch > 0) {
    C.f *= 1 - punch * expf(-t * 7);
  }
  camp = C.o;
  if (zv > 40) {
    smearK = 1;
    smearD = tT(C.o.z);
    camV = mul(smearD, zv);
    mvT = fps == 12 ? 1 / 34.f : 1 / 44.f;
  } else
    mvT = 0;
  if (headl > 0) {
    headP = trk(zN - 1, 0, 1.5f);
    headD = norm(add(tT(zN), v3(0, -.012f, 0)));
  }
  if (tunl) {
    tunnel();
    for (float z = floorf((C.o.z - 60) / 6) * 6; z < C.o.z + 300; z += 6)
      for (int e2 = -1; e2 <= 1; e2 += 2)
        tbox(z + 3, e2 * .75f, -.09f, .045f, .09f, 3.06f, M_RAIL, 2, 50);
    if (C.o.z > 7300) {
      tunl = 1;
    }
  } else {
    if (s == 15)
      for (int k = 0; k < 12; k++) {
        float z = Z_P1 + 6 + k * 8;
        tbox(z, -6.4f, 3, .4f, 6, 4.2f, M_DARK, 2, 905);
        tbox(z, 6.4f, 3, .4f, 6, 4.2f, M_DARK, 2, 905);
        tbox(z, 0, -1.3f, 6.6f, .3f, 4.2f, M_DARK, 2, 905);
        if (k == 11)
          tbox(z, 0, 4, 6.6f, 6, .4f, M_DARK, 0, 905);
      }
    if (avOn) {
      for (int i = 0; i < nIN; i++) {
        int hid = avPassed(IN[i].x, IN[i].z);
        int m = hid ? M_SKY : IN[i].m;
        if (P[IN[i].a].m != m)
          for (int k = IN[i].a; k < IN[i].b; k++)
            P[k].m = m;
      }
    }
    structures();
    curMv = 0;
  }
  if (hasTrain)
    train();
  // slab fracture
  // drawing passes
  if (dry)
    return;
  if (smon)
    shadowmap(foc);
  raster();
  size_t n = (size_t)W * H;
  for (size_t i = 0; i < n; i++)
    grp[i] = idb[i] ? P[idb[i] - 1].m : M_SKY;
  int rr = (int)(2.4f * S);
  float sl = SKN * .030f / 6.2832f;
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++) {
      int X, Y;
      warp(x, y, &X, &Y);
      size_t i = (size_t)Y * W + X, o2 = (size_t)y * W + x;
      uint32_t id = idb[i];
      V d = ray(X, Y), c;
      if (mode == 1) {
        int xb = x + (int)S < W ? x + (int)S : x,
            yb = y + (int)S < H ? y + (int)S : y;
        uint32_t a = idb[o2];
        c = v3(.975f, .972f, .962f);
        if (a != idb[(size_t)y * W + xb] || a != idb[(size_t)yb * W + x]) {
          int m = grp[o2];
          c = m == M_TRAIN  ? v3(.95f, .25f, .12f)
              : m == M_TERR ? v3(.12f, .50f, .60f)
              : m == M_PUFF ? v3(.72f, .66f, .95f)
                            : v3(.45f, .30f, .80f);
        } else if (a) {
          float q = dot(P[a - 1].n[0], SUN_);
          if (q < .2f)
            c = v3(.90f, .87f, .98f);
        }
        col[o2] = c;
        continue;
      }
      if (!id) {
        V q = norm(d);
        if (tunl) {
          col[o2] = q.y > .04f + .02f * NT(gl, x, y) ? v3(1, .99f, .90f)
                                                     : v3(1, .90f, .46f);
          continue;
        }
        float az = atan2f(q.x, q.z), el = asinf(q.y);
        const float nb = .030f;
        float s_ = az * .98511f + el * sl, t_ = el * .98511f - az * sl, tc, j;
        int gap;
        float l = skyst(s_, t_, nb, &tc, &j, &gap);
        float qq = tc / nb, t2 = t_ + tc * .92f,
              s2 = s_ + j * 3.2f + tc * (j / nb) * 1.3f +
                   qq * qq * nb * 2.6f * (j > 0 ? 1 : -1);
        float e2 = fmaxf(t2 * .98511f + s2 * sl, .002f),
              a2 = s2 * .98511f - t2 * sl;
        V dd = v3(sinf(a2) * cosf(e2), sinf(e2), cosf(a2) * cosf(e2));
        float sd = acosf(cl(dot(q, SUN_), -1, 1));
        if (sd < sunR + .001f * NT(gm, (int)(x * 2 / S), (int)(y * 2 / S)))
          c = NIGHT > .5f ? v3(.93f, .95f, 1) : v3(1, 1, .93f);
        else {
          c = skyCol(dd, j * .35f);
          if (gap)
            c = mix(c, mix(UNDER[La], UNDER[Lb], Lf), .30f);
          c = mul(c, l);
        }
        if (NIGHT > .35f) {
          float su = az * 70, sv = el * 70;
          int a = fl(su), b = fl(sv);
          float h = h01(a, b, 150);
          if (h < .20f && el > .05f) {
            float dx = su - a - .2f - .6f * h01(a, b, 151),
                  dy = sv - b - .2f - .6f * h01(a, b, 152);
            float r = .045f + .10f * powf(h01(a, b, 153), 5);
            if (dx * dx + dy * dy < r * r)
              c = mix(c, v3(1, .98f, .92f), cl((NIGHT - .35f) * 4, 0, 1));
          }
        }
      } else {
        float dz = 1 / zb[i];
        V Pw = mad(C.o, d, dz);
        c = surf(id, Pw, dz);
        int m = grp[i];
        float z = zb[i];
        int xa = X - rr < 0 ? 0 : X - rr, xb = X + rr >= W ? W - 1 : X + rr,
            ya = Y - rr < 0 ? 0 : Y - rr, yb = Y + rr >= H ? H - 1 : Y + rr;
        size_t q[4] = {(size_t)Y * W + xa, (size_t)Y * W + xb,
                       (size_t)ya * W + X, (size_t)yb * W + X};
        int e2 = 0;
        for (int k = 0; k < 4; k++) {
          if (grp[q[k]] != m || zb[q[k]] < z * (m == M_TERR ? .80f : .94f))
            e2 |= 2;
          else if (m != M_TERR && m != M_TRAIN && m != M_PUFF && m != M_LAMP &&
                   m != M_TUN &&
                   dot(P[idb[i] - 1].n[0], P[idb[q[k]] - 1].n[0]) < .7f)
            e2 |= 1;
        }
        if (m != M_LAMP && m != M_RAIL) {
          if (e2 & 2)
            c = mul(c, m == M_PUFF ? .90f : .80f);
          else if (e2 & 1)
            c = mul(c, .90f);
        }
      }
      col[o2] = c;
    }
  if (mode > 2) {
    if (!tunl)
      marks();
    if (mvT > 0 && mode > 3)
      worldBlur(mvT);
    renderPowder();
    for (int i = 0; i < nL; i++) {
      V dd = norm(sub(L[i].b, L[i].a));
      int tp_ = L[i].al < 1 && L[i].al > .98f;
      if (mvT > 0 && mode > 3 && L[i].mv && fabsf(dot(dd, smearD)) < .9f) {
        V o = mul(camV, mvT);
        V c0 = tocam(L[i].a);
        float zz = fmaxf(c0.z, 1.2f);
        V c1 = v3(dot(o, C.R), dot(o, C.U), 0);
        float disp = hypotf(c1.x, c1.y) * C.f / zz,
              wp = fmaxf(L[i].w * C.f / zz, L[i].mp * S);
        int nq = (int)(disp / (wp * .45f)) + 2;
        if (nq > 64)
          nq = 64;
        float av =
            cl(1 - powf(1 - fminf(.85f, 1.25f * wp / (disp + wp)),
                        1.f / fmaxf(1, nq * fminf(1, wp / (disp + .01f)))),
               .012f, .9f);
        for (int q = 0; q < nq; q++) {
          V e = mul(o, (q + .5f) / nq - .5f);
          drawline(add(L[i].a, e), add(L[i].b, e), L[i].w, L[i].mp, L[i].c, av,
                   0);
        }
      } else
        drawline(L[i].a, L[i].b, L[i].w, L[i].mp, L[i].c, L[i].al, tp_);
    }
  }
  if (mode > 3) {
    // air strokes: streaks fixed in the world, the camera flies past them
    if (airA > 0 && (s == 3 || s == 16)) {
      V tt = tT(C.o.z);
      float rad = tunl ? 4.6f : 24;
      int cc = fl(C.o.z / 12);
      for (int c = -3; c < 14; c++)
        for (int i = 0; i < airN / 9; i++) {
          int k = cc + c;
          float a = h01(k, i, 200) * 6.2832f,
                r = rad * (.28f + .72f * h01(k, i, 201));
          V q = trk(C.o.z, 0, 0);
          V p = v3(tX((k + .5f) * 12) + (C.o.x - q.x) + cosf(a) * r * 1.5f,
                   C.o.y + tY((k + .5f) * 12) - tY(C.o.z) + sinf(a) * r * .7f,
                   (k + h01(k, i, 202)) * 12);
          if (!tunl && p.y < Hq(p.x, p.z) + .5f)
            continue;
          if (fabsf(p.x - tX(p.z)) < 2.2f && p.y < tY(p.z) + 5 && !tunl)
            continue;
          float ln = 16 + 26 * h01(k, i, 203);
          drawline(p, mad(p, tT(p.z), ln), .016f + .022f * h01(k, i, 204), 1.0f,
                   airC, airA * .5f, 1);
        }
    }
    if (s == 3 || s == 1 || s == 21 || s == 22) {
      for (int w = 0; w < 4; w++) {
        float lz = (w < 2 ? 30 : 46.5f) + (w & 1 ? 1.25f : -1.25f);
        if (s == 1)
          lz += 25.5f * (w);
        if (s == 21)
          lz = 8 + w * 12.5f;
        if (s == 22 && fmodf(quT * 7.5f + 1.9f, 6.283f) < 3.14f && w < 2)
          continue;
        V b = trk(zN - lz, 1.0f, .02f);
        for (int i = 0; i < (s == 3 || s == 22 ? 46 : s == 21 ? 34 : 16); i++) {
          float k = fmodf(h01(i, w, 210) + t * (2.6f + h01(i, w, 211)), 1);
          V d = v3((h01(i, w, 212) - .25f) * 2.6f * k,
                   (1.9f * k - 1.9f * k * k) * h01(i, w, 213) * 1.6f,
                   -k * 6.5f * (.4f + h01(i, w, 214)));
          V p = add(b, d);
          V q = add(b, add(mul(d, 1.16f), v3(0, -.05f * k, -.25f)));
          drawline(p, q, .016f * (1.2f - k), 1.5f,
                   k < .3f    ? v3(1, 1, .80f)
                   : k < .65f ? v3(1, .80f, .14f)
                              : v3(1, .36f, .10f),
                   1, 1);
        }
      }
    }
    // headlight star
    if (headl > 0 && hasTrain && NIGHT > .2f) {
      V w = v3(1, .99f, .86f), yl = v3(1, .82f, .20f);
      for (int e = -1; e <= 1; e += 2) {
        V p = mad(tp(2.1f, e * .60f, 1.34f), tT(zN), .12f);
        V q = tocam(p);
        if (q.z < 1)
          continue;
        float fc = dot(norm(sub(C.o, p)), tT(zN));
        if (s == 0 ? e < 0 : fc < .10f)
          continue;
        p = mad(p, norm(sub(C.o, p)), fminf(2.2f, q.z * .03f));
        q = tocam(p);
        float vis_ = s == 0 ? 1 : ss(.10f, .45f, fc);
        {
          V rt = norm(cross(v3(0, 1, 0), tT(zN)));
          float side = dot(sub(C.o, trk(zN, 0, 0)), rt);
          if (s != 0 && side * e < 0)
            vis_ *= ss(.62f, .86f, fc);
          if (vis_ < .02f)
            continue;
        }
        float X = C.cx + q.x * C.f / q.z, Y = C.cy - q.y * C.f / q.z;
        if (X < 0 || Y < 0 || X >= W || Y >= H ||
            1 / q.z < zb[(size_t)Y * W + (int)X] * (1 - fminf(.6f / q.z, .05f)))
          continue;
        float rd = fmaxf(.15f, q.z * .0042f) * vis_,
              arm = (.55f + q.z * .034f) * vis_;
        for (int k = 0; k < 2; k++) {
          V c = k ? w : yl;
          float m = k ? .6f : 1;
          disc(p, rd * m, c, k ? 1.3f : 2.0f);
          drawline(mad(p, C.R, -arm * m), mad(p, C.R, arm * m), rd * .62f * m,
                   1.4f, c, 1, 1);
          drawline(mad(p, C.U, -arm * .62f * m), mad(p, C.U, arm * .62f * m),
                   rd * .5f * m, 1.2f, c, 1, 1);
        }
      }
    }
  }
  if (gA > 0)
    glint(gP, gA, gR);
  if (imp)
    impact(v3(.12f, .06f, .42f), v3(1, .95f, .80f), v3(1, .26f, .36f));
  if (mode > 3) {
    focusLines(foc_, fcol, .5f, .5f, fr / 2);
  }
  // paper tooth
  int kk = (int)(4 * 4096 / S);
  int ob = boil * 1244;
  if (!outb)
    outb = malloc(n * 3);
  uint8_t *out = outb;
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++) {
      size_t i = (size_t)y * W + x;
      int a = ((long)x * kk) >> 12, b = ((long)y * kk) >> 12;
      float g = 1 + .016f * NT(gf, a * 2 + ob, b * 2) +
                .016f * NT(gm, a + ob, b) + .012f * NT(gl, a, b);
      out[i * 3] = cl(col[i].x * g, 0, 1) * 255 + .5f;
      out[i * 3 + 1] = cl(col[i].y * g, 0, 1) * 255 + .5f;
      out[i * 3 + 2] = cl(col[i].z * g, 0, 1) * 255 + .5f;
    }
  fwrite(out, 3, n, stdout);
  fflush(stdout);
}
static int curS = -1;
static void prep(int s) {
  curS = s;
  int id = SH[s].id;
  float D = SH[s].dur;
  nStat = nP = 0;
  nIN = nMK = 0;
  bon = 0;
  nCS = 0;
  noshake = 1;
  bpass = 1;
  Cam tmp[NCS];
  for (int i = 0; i < NCS; i++) {
    frame(id, D, D * i / (NCS - 1.f) * .999f, 0, SH[s].fps);
    tmp[i] = C;
  }
  frame(id, D, D * .5f, 0, SH[s].fps);
  bpass = 0;
  noshake = 0;
  nCS = NCS;
  memcpy(camS, tmp, sizeof tmp);
  refO = tmp[NCS / 2].o;
  refF = 0;
  for (int i = 0; i < NCS; i++)
    refF += tmp[i].f / NCS;
  int st_ = id == 13 || id == 14, sm_ = smon;
  float zv_ = len(sub(tmp[NCS - 1].o, tmp[0].o));
  nP = nL = 0;
  if (tunl)
    return;
  terrain();
  scatter();
  nStat = nP;
  C = tmp[NCS / 2];
  if (sm_) {
    float c0 = collapse0;
    V ce = mul(add(tmp[0].o, tmp[NCS - 1].o), .5f);
    V f = v3(C.F.x, 0, C.F.z);
    f = norm(f);
    ce = mad(ce, f, zv_ > 200 ? 260 : 430);
    ce.y = Hq(ce.x, ce.z) * .5f;
    if (!st_) {
      visAll = 1;
      collapse0 = 1e9;
      structures();
      visAll = 0;
      collapse0 = c0;
    }
    shadowbig(ce);
  }
  nP = nStat;
  nL = 0;
  node(0, 6144, 32768, 0, 0, 0);
  fprintf(stderr, "shot %d: prims %d marks %d inst %d\n", id, nStat, nMK, nIN);
}
int main(int c,
         char **v) { // t w h mode  (then) start end step | -s shot:frac ...
  W = atoi(v[1]);
  H = atoi(v[2]);
  S = H / 1080.f;
  mode = atoi(v[3]);
  gf = malloc(NB * NB);
  gm = malloc(NB * NB);
  gl = malloc(NB * NB);
  mknoise(gf, 8, 1);
  mknoise(gm, 32, 2);
  mknoise(gl, 256, 3);
  size_t n = (size_t)W * H;
  zb = malloc(4 * n);
  idb = malloc(4 * n);
  grp = malloc(n);
  col = malloc(sizeof(V) * n);
  sm = malloc(4ul * SM * SM);
  smT = sm;
  smB = malloc(4ul * SB_ * SB_);
  int st0[NS + 1];
  st0[0] = 0;
  for (int i = 0; i < NS; i++)
    st0[i + 1] = st0[i] + (int)(SH[i].dur * 24 + .5f);
  if (!strcmp(v[4], "-n")) {
    for (int i = 0; i < NS; i++)
      printf("%d\t%d\t%d\t%s\n", st0[i], st0[i + 1], SH[i].fps, SH[i].name);
    return 0;
  }
  if (!strcmp(v[4], "-s")) {
    for (int i = 5; i < c; i++) {
      int q = 0;
      float f;
      sscanf(v[i], "%d:%f", &q, &f);
      int s = 0;
      while (s < NS - 1 && SH[s].id != q)
        s++;
      int k = f * SH[s].dur * 24, kb = k;
      if (SH[s].fps == 12)
        k &= ~1;
      if (curS != s)
        prep(s);
      frame(SH[s].id, SH[s].dur, k / 24.f, st0[s] + k, SH[s].fps);
    }
    return 0;
  }
  int last = -1;
  dry = getenv("BLOG") != 0;
  for (int f = atoi(v[4]); f < atoi(v[5]); f++) {
    int s = 0;
    while (f >= st0[s + 1])
      s++;
    int k = f - st0[s], kb = k;
    if (SH[s].fps == 12)
      k &= ~1;
    int id = SH[s].id;
    if (!birdy(id) && st0[s] + k == last) {
      if (!dry)
        fwrite(outb, 3, n, stdout);
      continue;
    }
    last = st0[s] + k;
    if (curS != s)
      prep(s);
    frame(id, SH[s].dur, k / 24.f, last, SH[s].fps);
  }
  return 0;
}
